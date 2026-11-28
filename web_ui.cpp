/* =====================================================================
 *  web_ui.cpp  —  Capa Fog
 * ===================================================================== */
#include "config.h"
#include "web_ui.h"
#include "mesh_net.h"
#include "storage.h"
#include "chat.h"

#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

#define MAX_NODES 8

static WebServer     server(WEB_PORT);
static SemillaPacket localPkt;
static SemillaPacket remotePkt[MAX_NODES];
static uint32_t      remoteAge[MAX_NODES];
static bool          remoteSeen[MAX_NODES];
static QueueHandle_t qMsgOut = NULL;

/* ------------------------------------------------------------------ */
void webSetLocal(const SemillaPacket &pkt) { localPkt = pkt; }

void webSetMsgQueue(QueueHandle_t q) { qMsgOut = q; }

void webSetRemote(const SemillaPacket &pkt) {
  if (pkt.nodeId >= MAX_NODES) return;
  remotePkt[pkt.nodeId]  = pkt;
  remoteAge[pkt.nodeId]  = millis();
  remoteSeen[pkt.nodeId] = true;
}

/* ------------------------------------------------------------------ */
static void appendPacketJson(String &j, const SemillaPacket &p, uint32_t ageMs) {
  j += "{";
  j += "\"node\":"   + String(p.nodeId);
  j += ",\"seq\":"   + String(p.seq);
  j += ",\"up\":"    + String(p.uptime_s);
  j += ",\"age\":"   + String(ageMs / 1000);
  j += ",\"temp\":"  + String(p.temp_c100 / 100.0f, 2);
  j += ",\"hum\":"   + String(p.hum_x100 / 100.0f, 2);
  j += ",\"pres\":"  + String(p.pres_hpa10 / 10.0f, 1);
  j += ",\"vib\":"   + String(p.vib_mg);
  j += ",\"pm25\":"  + String(p.pm25);
  j += ",\"pm10\":"  + String(p.pm10);
  j += ",\"vrms\":"  + String(p.vrms_x10 / 10.0f, 1);
  j += ",\"irms\":"  + String(p.irms_x100 / 100.0f, 3);
  j += ",\"uv\":"    + String(p.uv_x100 / 100.0f, 2);
  j += ",\"ph\":"    + String(p.ph_x100 / 100.0f, 2);
  j += ",\"mq\":"    + String(p.mq135_raw);
  j += ",\"vbat\":"  + String((uint32_t)p.vbat_x50 * 50);
  j += ",\"flags\":" + String(p.flags);
  j += "}";
}

/* ------------------------------------------------------------------ */
static void handleApi() {
  LinkStats &s = meshStats();

  String j = "{";
  j += "\"name\":\"" NODE_NAME "\"";
  j += ",\"id\":"        + String(NODE_ID);
  j += ",\"connected\":" + String(s.meshConnected ? "true" : "false");
  j += ",\"txOk\":"      + String(s.txSuccess);
  j += ",\"txFail\":"    + String(s.txFailed);
  j += ",\"arc\":"       + String(s.lastARC);
  j += ",\"pending\":"   + String(storagePending());
  j += ",\"replayed\":"  + String(s.replayed);
  j += ",\"freeFs\":"    + String(storageFreeBytes());
  j += ",\"heap\":"      + String(ESP.getFreeHeap());

  // PDR: metrica clave para el presupuesto de enlace
  float pdr = (s.txAttempts > 0)
              ? (100.0f * s.txSuccess / s.txAttempts) : 0.0f;
  j += ",\"pdr\":" + String(pdr, 1);

  j += ",\"local\":";
  appendPacketJson(j, localPkt, 0);

  j += ",\"nodes\":[";
  bool first = true;
  for (uint8_t i = 0; i < MAX_NODES; i++) {
    if (!remoteSeen[i]) continue;
    if (!first) j += ",";
    appendPacketJson(j, remotePkt[i], millis() - remoteAge[i]);
    first = false;
  }
  j += "]";

  /* Historial del chat, mas reciente primero */
  j += ",\"chat\":[";
  for (uint8_t i = 0; i < chatCount(); i++) {
    const ChatEntry *e = chatGet(i);
    if (!e) break;
    if (i) j += ",";
    j += "{\"from\":"  + String(e->from);
    j += ",\"id\":"    + String(e->msgId);
    j += ",\"age\":"   + String((millis() - e->rxMillis) / 1000);
    j += ",\"t\":\"";
    for (const char *c = e->text; *c; c++) {          // escape JSON
      if (*c == '"' || *c == '\\') j += '\\';
      if ((uint8_t)*c >= 32) j += *c;
    }
    j += "\"}";
  }
  j += "]}";

  server.send(200, "application/json", j);
}

/* ------------------------------------------------------------------ */
static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="es"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Semilla</title><style>
:root{--bg:#0f1419;--card:#1a2029;--line:#2a333f;--tx:#e6edf3;--dim:#7d8590;--ok:#3fb950;--bad:#f85149;--warn:#d29922;--ac:#58a6ff}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--tx);font:14px/1.5 system-ui,sans-serif;padding:14px;padding-bottom:20px}
h1{font-size:17px;margin-bottom:2px}
.sub{color:var(--dim);font-size:12px;margin-bottom:12px}
.tabs{display:flex;gap:6px;margin-bottom:12px;background:var(--card);padding:4px;border-radius:9px;border:1px solid var(--line)}
.tab{flex:1;text-align:center;padding:9px;border-radius:6px;font-size:13px;font-weight:600;color:var(--dim);cursor:pointer;user-select:none}
.tab.act{background:var(--ac);color:#04121f}
.badge{display:inline-block;min-width:17px;padding:0 5px;margin-left:5px;border-radius:9px;background:var(--bad);color:#fff;font-size:10px;line-height:16px}
.tab.act .badge{background:#04121f;color:var(--ac)}
.vista{display:none}.vista.act{display:block}
.card{background:var(--card);border:1px solid var(--line);border-radius:9px;padding:13px;margin-bottom:11px}
.card h2{font-size:13px;color:var(--ac);margin-bottom:9px;font-weight:600}
.g{display:grid;grid-template-columns:repeat(auto-fit,minmax(88px,1fr));gap:9px}
.m .v{font-size:19px;font-weight:600}
.m .u{font-size:10px;color:var(--dim);text-transform:uppercase;letter-spacing:.4px}
.pill{display:inline-block;padding:2px 8px;border-radius:20px;font-size:11px;font-weight:600}
.on{background:rgba(63,185,80,.15);color:var(--ok)}
.off{background:rgba(248,81,73,.15);color:var(--bad)}
.nodo{border:1px solid var(--line);border-radius:8px;padding:10px;margin-bottom:8px;background:rgba(255,255,255,.02)}
.nh{display:flex;justify-content:space-between;align-items:center;margin-bottom:7px}
.nid{font-weight:700;font-size:14px;color:var(--ac)}
.edad{font-size:11px;color:var(--dim)}
.viejo{color:var(--warn)}.muyviejo{color:var(--bad)}
.chips{display:flex;flex-wrap:wrap;gap:6px}
.chip{background:rgba(88,166,255,.10);border:1px solid rgba(88,166,255,.25);border-radius:5px;padding:3px 8px;font-size:12px}
.chip b{font-weight:600}
.vacio{text-align:center;color:var(--dim);padding:16px;font-size:12px}
#msgs{min-height:200px;max-height:52vh;overflow-y:auto;margin-bottom:10px}
.msg{padding:8px 10px;border-radius:8px;margin-bottom:7px;background:rgba(255,255,255,.03);border-left:3px solid var(--ac)}
.msg.mio{border-left-color:var(--ok);background:rgba(63,185,80,.07)}
.mh{display:flex;justify-content:space-between;font-size:11px;color:var(--dim);margin-bottom:3px}
.mt{font-size:14px;word-break:break-word}
.fila{display:flex;gap:7px}
#txt{flex:1;background:#0d1117;border:1px solid var(--line);border-radius:7px;padding:10px;color:var(--tx);font:15px system-ui;min-width:0}
#txt:focus{outline:none;border-color:var(--ac)}
#env{background:var(--ac);border:0;border-radius:7px;padding:10px 18px;color:#04121f;font-weight:700;font-size:14px}
#env:disabled{opacity:.4}
#cnt{font-size:11px;color:var(--dim);text-align:right;margin-top:5px}
</style></head><body>
<h1 id="nm">Semilla</h1><div class="sub" id="st">Conectando...</div>

<div class="tabs">
  <div class="tab act" id="tPanel">Panel</div>
  <div class="tab" id="tChat">Mensajes<span class="badge" id="bdg" style="display:none">0</span></div>
</div>

<div class="vista act" id="vPanel">
  <div class="card"><h2>Enlace de malla</h2><div class="g" id="lk"></div></div>
  <div class="card"><h2>Lectura local</h2><div class="g" id="lc"></div></div>
  <div class="card"><h2>Nodos en la red</h2><div id="nodos"></div></div>
</div>

<div class="vista" id="vChat">
  <div class="card"><h2>Mensajes de emergencia</h2>
    <div id="msgs"></div>
    <div class="fila">
      <input id="txt" maxlength="20" placeholder="Escribe un mensaje..." autocomplete="off">
      <button id="env">Enviar</button>
    </div>
    <div id="cnt">20 caracteres restantes</div>
  </div>
</div>

<script>
const M=(v,u)=>`<div class="m"><div class="v">${v}</div><div class="u">${u}</div></div>`;
const C=(et,v)=>`<span class="chip">${et} <b>${v}</b></span>`;
let miId=-1, vistos=0, enChat=false;

/* Bits de validez definidos en packet.h. Solo se muestran los sensores
   que el nodo reporta como validos, asi la vista se adapta sola a lo
   que cada semilla lleva conectado.                                  */
const F_BME=1,F_MPU=2,F_PM=4,F_ELEC=8,F_PH=16,F_UV=32;

function tab(chat){
  enChat=chat;
  tPanel.classList.toggle('act',!chat); tChat.classList.toggle('act',chat);
  vPanel.classList.toggle('act',!chat); vChat.classList.toggle('act',chat);
  if(chat){ bdg.style.display='none'; }
}
tPanel.onclick=()=>tab(false);
tChat.onclick =()=>tab(true);

function tarjeta(n){
  let c=[];
  if(n.flags&F_BME){c.push(C('T',n.temp+' &deg;C'));if(n.hum>0)c.push(C('HR',n.hum+' %'));if(n.pres>0)c.push(C('P',n.pres+' hPa'));}
  if(n.flags&F_MPU) c.push(C('Vib',n.vib+' mg'));
  if(n.flags&F_PM){ c.push(C('PM2.5',n.pm25));c.push(C('PM10',n.pm10));}
  if(n.flags&F_ELEC){c.push(C('Vrms',n.vrms+' V'));c.push(C('Irms',n.irms+' A'));}
  if(n.flags&F_PH)  c.push(C('pH',n.ph));
  if(n.flags&F_UV)  c.push(C('UV',n.uv));
  if(n.mq>0)        c.push(C('MQ135',n.mq+' mV'));
  c.push(C('Bat',n.vbat+' mV'));c.push(C('seq',n.seq));
  if(!c.length)c=[C('','sin sensores')];
  const cl=n.age>60?'edad muyviejo':n.age>20?'edad viejo':'edad';
  return `<div class="nodo"><div class="nh">
    <span class="nid">Nodo ${n.node}</span>
    <span class="${cl}">hace ${n.age}s</span></div>
    <div class="chips">${c.join('')}</div></div>`;
}

function esc(t){return t.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');}

function pintaChat(ch){
  if(!ch.length){msgs.innerHTML='<div class="vacio">Sin mensajes todavia.<br>Escribe abajo para enviar a toda la malla.</div>';return;}
  msgs.innerHTML=ch.map(m=>{
    const mio=(m.from===miId)?' mio':'';
    return `<div class="msg${mio}"><div class="mh">
      <span>Nodo ${m.from}</span><span>hace ${m.age}s</span></div>
      <div class="mt">${esc(m.t)}</div></div>`;
  }).join('');
  if(!enChat && ch.length>vistos){
    bdg.textContent=ch.length-vistos; bdg.style.display='inline-block';
  }
  if(enChat) vistos=ch.length;
}

async function go(){
 try{
  const r=await fetch('/api'),d=await r.json();
  miId=d.id;
  nm.textContent=d.name;
  st.innerHTML=`ID ${d.id} &middot; <span class="pill ${d.connected?'on':'off'}">${d.connected?'EN MALLA':'AISLADO'}</span>`;
  lk.innerHTML=M(d.pdr+'%','PDR')+M(d.txOk,'TX OK')+M(d.txFail,'TX Fall')+
    M(d.arc,'Retx')+M(d.pending,'En buffer')+M((d.heap/1024|0)+'K','Heap');
  const l=d.local;
  lc.innerHTML=M(l.temp,'&deg;C')+M(l.hum,'% HR')+M(l.pres,'hPa')+M(l.vib,'mg')+
    M(l.pm25,'PM2.5')+M(l.pm10,'PM10')+M(l.vrms,'Vrms')+M(l.irms,'Arms')+
    M(l.uv,'UV')+M(l.ph,'pH')+M(l.mq,'MQ135 mV')+M(l.vbat,'mV bat');
  nodos.innerHTML=d.nodes.length
    ? d.nodes.map(tarjeta).join('')
    : '<div class="vacio">Sin nodos remotos.<br>Solo el gateway (ID 0) recibe telemetria de las demas semillas.</div>';
  pintaChat(d.chat||[]);
 }catch(e){st.textContent='Sin conexion con la semilla';}
}

txt.addEventListener('input',()=>{cnt.textContent=(20-txt.value.length)+' caracteres restantes';});
async function enviar(){
  const t=txt.value.trim();
  if(!t)return;
  env.disabled=true;
  try{
    await fetch('/msg',{method:'POST',
      headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:'t='+encodeURIComponent(t)});
    txt.value=''; cnt.textContent='20 caracteres restantes';
    go();
  }catch(e){}
  env.disabled=false;
}
env.onclick=enviar;
txt.addEventListener('keydown',e=>{if(e.key==='Enter')enviar();});

go();setInterval(go,3000);
</script></body></html>)HTML";

/* ------------------------------------------------------------------ *
 *  Envio de mensajes.
 *  El handler NO toca la radio: compone el paquete, lo agrega al
 *  historial local y lo encola. La tarea de red hace la transmision,
 *  de modo que un solo hilo accede al nRF24.
 * ------------------------------------------------------------------ */
static void handleMsg() {
  if (!server.hasArg("t")) {
    server.send(400, "text/plain", "falta texto");
    return;
  }
  String txt = server.arg("t");
  txt.trim();
  if (!txt.length()) {
    server.send(400, "text/plain", "vacio");
    return;
  }

  MsgPacket m;
  chatCompose(m, txt.c_str());
  chatAdd(m);                                  // eco local inmediato

  if (qMsgOut) xQueueSend(qMsgOut, &m, 0);

  server.send(200, "text/plain", "ok");
}

/* ------------------------------------------------------------------ */
static void handleRoot() { server.send_P(200, "text/html", PAGE); }

/* Descarga del CSV historico para las graficas del paper */
static void handleCsv() {
  File f = LittleFS.open(LOG_FILE, "r");
  if (!f) { server.send(404, "text/plain", "sin datos"); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=semilla.csv");
  server.streamFile(f, "text/csv");
  f.close();
}

/* ------------------------------------------------------------------ */
void webBegin() {
  memset(remoteSeen, 0, sizeof(remoteSeen));
  memset(&localPkt, 0, sizeof(localPkt));

  String ssid = String(AP_SSID_PREFIX) + String(NODE_ID);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid.c_str(), AP_PASSWORD);

  server.on("/",    handleRoot);
  server.on("/api", handleApi);
  server.on("/csv", handleCsv);
  server.on("/msg", HTTP_POST, handleMsg);
  server.begin();

  Serial.printf("[WEB] AP \"%s\"  ->  http://%s/\n",
                ssid.c_str(), WiFi.softAPIP().toString().c_str());
}

void webHandle() { server.handleClient(); }
