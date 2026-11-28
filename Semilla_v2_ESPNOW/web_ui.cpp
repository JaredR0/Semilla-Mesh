/* =====================================================================
 *  web_ui.cpp  —  Servidor API REST JSON + Auth (Admin / Usuario) + CORS
 *
 *  Elimina por completo el HTML embebido del ESP32-S3. La App externa
 *  (Web/PWA o Android APK) consume esta API en http://192.168.4.1:
 *
 *    GET  /                -> Descubrimiento basico (id, nombre, version)
 *    POST /api/login       -> Autenticacion (u, p) -> token + rol
 *    POST /api/logout      -> Cierra sesion
 *    GET  /api/state       -> Estado completo (nodos, sensores, QoS, chat, politicas)
 *    POST /api/msg         -> Enviar chat / SOS (respeta POL_CHAT_TX!)
 *    POST /api/ping        -> Lanzar Ping multi-salto
 *    POST /api/time        -> Sincronizar reloj (epoch, tz) en toda la malla
 *    GET  /api/csv         -> Descargar CSV historico
 *
 *    --- SOLO MODO ADMINISTRADOR (rol = admin) ---
 *    POST /api/admin/node  -> Configurar ESTE o CUALQUIER nodo remoto (ID,
 *                             nombre, permisos RX/TX/Relay/Tel/Sim, horario, reboot)
 *    POST /api/admin/auth  -> Cambiar claves de Admin/Usuario y login obligatorio
 * ===================================================================== */
#include "config.h"
#include "web_ui.h"
#include "mesh_net.h"
#include "chat.h"
#include "sensors.h"
#include "storage.h"
#include "transport.h"
#include "i2c_plugplay.h"
#include "app_bundle.h"

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

static WebServer server(WEB_PORT);
#if ENABLE_CAPTIVE_PORTAL
static DNSServer dnsServer;
#endif

static const char ICON_SVG[] PROGMEM =
  "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 128 128'>"
  "<rect width='128' height='128' rx='28' fill='#080d16'/>"
  "<circle cx='64' cy='64' r='36' fill='#38bdf8'/>"
  "<text x='64' y='77' text-anchor='middle' fill='#04121f' font-family='sans-serif' font-weight='900' font-size='44'>S</text>"
  "</svg>";

/* --- Gestor ligero de sesiones en RAM (hasta 6 tokens activos) ------- */
#define MAX_SESSIONS     6
#define SESSION_TTL_MS   (2UL * 3600UL * 1000UL) // 2 horas

enum AuthRole : uint8_t {
  ROLE_NONE   = 0,
  ROLE_VIEWER = 1,
  ROLE_ADMIN  = 2
};

typedef struct {
  bool     active;
  char     token[33];
  char     user[20];
  AuthRole role;
  uint32_t expiresMs;
} SessionSlot;

static SessionSlot g_sessions[MAX_SESSIONS];

static void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Auth-Token, Authorization");
  server.sendHeader("Access-Control-Allow-Private-Network", "true");
}

static void sendJson(int code, const String &body) {
  sendCorsHeaders();
  server.send(code, "application/json", body);
}

static void handleOptions() {
  sendCorsHeaders();
  server.send(204, "text/plain", "");
}

static void appendJsonEscaped(String &j, const char *s) {
  j += '"';
  if (s) {
    for (const char *c = s; *c; c++) {
      if (*c == '"' || *c == '\\') j += '\\';
      else if (*c == '\n') { j += "\\n"; continue; }
      else if (*c == '\r') continue;
      if ((uint8_t)*c >= 32) j += *c;
    }
  }
  j += '"';
}

static String extractToken() {
  if (server.hasHeader("X-Auth-Token")) {
    return server.header("X-Auth-Token");
  }
  if (server.hasHeader("Authorization")) {
    String a = server.header("Authorization");
    if (a.startsWith("Bearer ")) return a.substring(7);
  }
  if (server.hasArg("token")) {
    return server.arg("token");
  }
  return "";
}

/* Detecta si la peticion proviene de un telefono (iPhone/Android) o de PC */
static bool isMobileClient() {
  if (!server.hasHeader("User-Agent")) return false;
  String ua = server.header("User-Agent");
  return (ua.indexOf("iPhone")     >= 0 ||
          ua.indexOf("iPad")       >= 0 ||
          ua.indexOf("Android")    >= 0 ||
          ua.indexOf("Mobile")     >= 0 ||
          ua.indexOf("SemillaApp") >= 0);
}

static AuthRole currentRole() {
  String tok = extractToken();
  uint32_t now = millis();
  if (tok.length() > 0) {
    for (int i = 0; i < MAX_SESSIONS; i++) {
      if (g_sessions[i].active &&
          (int32_t)(g_sessions[i].expiresMs - now) > 0 &&
          tok.equals(g_sessions[i].token)) {
        return g_sessions[i].role;
      }
    }
  }
  NodeConfig cfg;
  meshGetConfig(cfg);
  if (!cfg.requireLogin) return ROLE_VIEWER;
  return ROLE_NONE;
}

static bool requireRole(AuthRole minRole) {
  AuthRole r = currentRole();
  if (r >= minRole) return true;
  if (r == ROLE_NONE) {
    sendJson(401, "{\"error\":\"Autenticacion requerida\"}");
  } else {
    sendJson(403, "{\"error\":\"Requiere Modo Administrador\"}");
  }
  return false;
}

static String createSession(const char *user, AuthRole role) {
  int slot = 0;
  uint32_t now = millis();
  for (int i = 0; i < MAX_SESSIONS; i++) {
    if (!g_sessions[i].active || (int32_t)(g_sessions[i].expiresMs - now) <= 0) {
      slot = i;
      break;
    }
  }
  SessionSlot &s = g_sessions[slot];
  s.active    = true;
  s.role      = role;
  s.expiresMs = now + SESSION_TTL_MS;
  strncpy(s.user, user, sizeof(s.user) - 1);
  s.user[sizeof(s.user) - 1] = '\0';
  snprintf(s.token, sizeof(s.token), "%08lX%08lX%08lX%08lX",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  return String(s.token);
}

/* --- GET / (sirve Semilla App v2.2 comprimida GZIP — 100% sin internet) */
static void handleRoot() {
  sendCorsHeaders();
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8",
                reinterpret_cast<const char *>(APP_BUNDLE_GZ),
                APP_BUNDLE_GZ_LEN);
}

static void handleIcon() {
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send_P(200, "image/svg+xml", ICON_SVG);
}

static void handleCaptiveRedirect() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

/* --- GET /api/info (descubrimiento JSON sin credenciales) ------------ */
static void handleInfo() {
  NodeConfig cfg;
  meshGetConfig(cfg);
  char name[NODE_NAME_LEN];
  meshGetMyName(name, sizeof(name));

  bool mobile = isMobileClient();
  String j = "{\"app\":\"Semilla Mesh API\",\"version\":\"2.3\"";
  j += ",\"id\":" + String(meshMyId());
  j += ",\"name\":"; appendJsonEscaped(j, name);
  j += ",\"radio\":"; appendJsonEscaped(j, transportName());
  j += ",\"ch\":" + String(transportChannel());
  j += ",\"requireLogin\":" + String(cfg.requireLogin ? "true" : "false");
  j += ",\"isMobile\":" + String(mobile ? "true" : "false");
  j += ",\"adminMobileOnly\":" + String(ADMIN_MOBILE_ONLY ? "true" : "false");
  j += "}";
  sendJson(200, j);
}

/* --- POST /api/login ------------------------------------------------- */
static void handleLogin() {
  String u = server.hasArg("u") ? server.arg("u") : "";
  String p = server.hasArg("p") ? server.arg("p") : "";
  u.trim();

  NodeConfig cfg;
  meshGetConfig(cfg);

  bool mobile = isMobileClient();
  AuthRole role = ROLE_NONE;
  if (u.equalsIgnoreCase(DEFAULT_ADMIN_USER) && p.equals(cfg.adminPass)) {
#if ADMIN_MOBILE_ONLY
    if (!mobile) {
      sendJson(403, "{\"ok\":false,\"error\":\"Modo Administrador exclusivo de telefono en Fase I. En computadora ingresa como 'usuario' para ver el Dashboard.\"}");
      return;
    }
#endif
    role = ROLE_ADMIN;
  } else if (u.equalsIgnoreCase(DEFAULT_VIEWER_USER) && p.equals(cfg.viewerPass)) {
    role = ROLE_VIEWER;
  }

  if (role == ROLE_NONE) {
    sendJson(401, "{\"ok\":false,\"error\":\"Usuario o contrasena incorrectos\"}");
    return;
  }

  String tok = createSession(u.c_str(), role);
  String j = "{\"ok\":true,\"token\":\"";
  j += tok;
  j += "\",\"role\":\"";
  j += (role == ROLE_ADMIN ? "admin" : "viewer");
  j += "\",\"desktopMonitor\":";
  j += (!mobile ? "true" : "false");
  j += ",\"user\":";
  appendJsonEscaped(j, u.c_str());
  j += ",\"nodeId\":" + String(meshMyId()) + "}";
  sendJson(200, j);
}

static void handleLogout() {
  String tok = extractToken();
  for (int i = 0; i < MAX_SESSIONS; i++) {
    if (g_sessions[i].active && tok.equals(g_sessions[i].token)) {
      g_sessions[i].active = false;
    }
  }
  sendJson(200, "{\"ok\":true}");
}

/* --- Helper telemetria JSON ------------------------------------------ */
static void appendTelJson(String &j, const TelemetryPayload &d) {
  j += "{";
  j += "\"up\":"    + String(d.uptime_s);
  j += ",\"temp\":" + String(d.temp_c100 / 100.0f, 2);
  j += ",\"hum\":"  + String(d.hum_x100 / 100.0f, 1);
  j += ",\"pres\":" + String(d.pres_hpa10 / 10.0f, 1);
  j += ",\"vib\":"  + String(d.vib_mg);
  j += ",\"pm25\":" + String(d.pm25);
  j += ",\"pm10\":" + String(d.pm10);
  j += ",\"vrms\":" + String(d.vrms_x10 / 10.0f, 1);
  j += ",\"irms\":" + String(d.irms_x100 / 100.0f, 2);
  j += ",\"uv\":"   + String(d.uv_x100 / 100.0f, 2);
  j += ",\"ph\":"   + String(d.ph_x100 / 100.0f, 2);
  j += ",\"mq\":"   + String(d.mq135_raw);
  j += ",\"vbat\":" + String((uint32_t)d.vbat_x50 * 50);
  j += ",\"flags\":" + String(d.sensorFlags);
  j += ",\"sim\":"  + String(d.simulated);
  j += "}";
}

/* --- GET /api/state (estado completo para la App) -------------------- */
static void handleState() {
  if (!requireRole(ROLE_VIEWER)) return;

  AuthRole role = currentRole();
  NodeConfig cfg;
  meshGetConfig(cfg);

  MeshStats st;
  meshGetStats(st);

  TelemetryPayload localTel = {};
  int16_t localHist[NODE_HIST_LEN] = {0};
  uint8_t localHistCnt = 0;
  meshGetLocalTelemetry(localTel, localHist, &localHistCnt);

  char myMac[20];
  meshGetMacStr(myMac, sizeof(myMac));

  static NodeRecord nodesSnap[MAX_MESH_NODES];
  uint8_t nodeCount = meshSnapshotNodes(nodesSnap, MAX_MESH_NODES);

  static ChatEntry chatSnap[CHAT_HISTORY];
  uint8_t chatCnt = chatSnapshot(chatSnap, CHAT_HISTORY);

  static PingResult pingSnap[MAX_MESH_NODES];
  uint16_t lastPingId = 0;
  uint8_t pingCnt = meshSnapshotPings(pingSnap, MAX_MESH_NODES, &lastPingId);

  uint32_t totalPhy = st.txOk + st.txFail;
  float pdr = (totalPhy > 0) ? (100.0f * st.txOk / totalPhy) : 100.0f;
  uint32_t now = millis();

  String j;
  j.reserve(4608);
  j += "{";
  j += "\"id\":"            + String(meshMyId());
  j += ",\"name\":";        appendJsonEscaped(j, cfg.nodeName);
  j += ",\"mac\":";         appendJsonEscaped(j, myMac);
  j += ",\"role\":\"";      j += (role == ROLE_ADMIN ? "admin" : "viewer"); j += "\"";
  j += ",\"requireLogin\":" + String(cfg.requireLogin ? "true" : "false");
  j += ",\"radio\":";       appendJsonEscaped(j, transportName());
  j += ",\"ch\":"           + String(transportChannel());
  j += ",\"up\":"           + String(now / 1000UL);
  j += ",\"heap\":"         + String(ESP.getFreeHeap());
  j += ",\"freeFs\":"       + String(storageFreeBytes());
  j += ",\"pending\":"      + String(storagePending());
  j += ",\"sim\":"          + String(sensorsGetSimMode() ? "true" : "false");
  j += ",\"policy\":"       + String(cfg.policyFlags);
  j += ",\"schedStart\":"   + String(cfg.schedStartMin);
  j += ",\"schedEnd\":"     + String(cfg.schedEndMin);
  j += ",\"schedActive\":"  + String(meshIsScheduleActive() ? "true" : "false");
  j += ",\"hasTime\":"      + String(meshHasValidTime() ? "true" : "false");
  j += ",\"epoch\":"        + String(meshNowEpoch());
  j += ",\"tz\":"           + String(meshTzOffsetMin());
  j += ",\"i2cMask\":"      + String(i2cPlugPlayDetectedMask());
  j += ",\"i2cEnabled\":"   + String(ENABLE_I2C_PLUGPLAY ? "true" : "false");
  j += ",\"latestUid\":"    + String(chatLatestUid());

  j += ",\"qos\":{";
  j += "\"pdr\":"       + String(pdr, 1);
  j += ",\"txOk\":"     + String(st.txOk);
  j += ",\"txFail\":"   + String(st.txFail);
  j += ",\"txCrit\":"   + String(st.txByQos[QOS_CRITICAL]);
  j += ",\"txHigh\":"   + String(st.txByQos[QOS_HIGH]);
  j += ",\"txNorm\":"   + String(st.txByQos[QOS_NORMAL]);
  j += ",\"rxCrit\":"   + String(st.rxByQos[QOS_CRITICAL]);
  j += ",\"rxHigh\":"   + String(st.rxByQos[QOS_HIGH]);
  j += ",\"rxNorm\":"   + String(st.rxByQos[QOS_NORMAL]);
  j += ",\"relayed\":"  + String(st.relayed);
  j += ",\"dups\":"     + String(st.dupDropped);
  j += ",\"ackTx\":"    + String(st.acksSent);
  j += ",\"ackRx\":"    + String(st.acksReceived);
  j += ",\"retries\":"  + String(st.retries);
  j += ",\"buf\":"      + String(st.buffered);
  j += ",\"rep\":"      + String(st.replayed);
  j += ",\"direct\":"   + String(st.directNeighbors);
  j += ",\"total\":"    + String(st.totalNodes);
  j += ",\"avgRssi\":"  + String((int)st.avgRssi);
  j += "}";

  j += ",\"local\":";
  appendTelJson(j, localTel);
  j += ",\"localHist\":[";
  for (uint8_t i = 0; i < localHistCnt; i++) {
    if (i) j += ",";
    j += String(localHist[i] / 100.0f, 1);
  }
  j += "]";

  j += ",\"nodes\":[";
  for (uint8_t i = 0; i < nodeCount; i++) {
    const NodeRecord &n = nodesSnap[i];
    if (i) j += ",";
    uint32_t ageMs = now - n.lastSeenMs;
    bool directNow = (n.directSeenMs > 0) && ((now - n.directSeenMs) < NODE_OFFLINE_MS);
    const char *stStr = (ageMs < NODE_DEGRADED_MS) ? "online"
                      : (ageMs < NODE_OFFLINE_MS)  ? "degraded" : "offline";

    j += "{";
    j += "\"id\":"          + String(n.nodeId);
    j += ",\"name\":";      appendJsonEscaped(j, n.name);
    j += ",\"st\":\"";      j += stStr; j += "\"";
    j += ",\"age\":"        + String(ageMs / 1000UL);
    j += ",\"rssi\":"       + String((int)(directNow ? n.directRssi : n.rssi));
    j += ",\"hops\":"       + String(directNow ? 0 : n.hops);
    j += ",\"via\":"        + String(n.viaNodeId);
    j += ",\"direct\":"     + String(directNow ? "true" : "false");
    j += ",\"nbrs\":"       + String(n.neighborCount);
    j += ",\"pdr\":"        + String(n.txPdr_x10 / 10.0f, 1);
    j += ",\"up\":"         + String(n.uptime_s);
    j += ",\"vbat\":"       + String((uint32_t)n.vbat_x50 * 50);
    j += ",\"policy\":"     + String(n.policyFlags);
    j += ",\"i2cMask\":"    + String(n.i2cMask);
    j += ",\"schedStart\":" + String(n.schedStartMin);
    j += ",\"schedEnd\":"   + String(n.schedEndMin);
    j += ",\"schedActive\":" + String(n.scheduleActive ? "true" : "false");
    j += ",\"hasRtc\":"     + String(n.hasRtc ? "true" : "false");
    j += ",\"hasTel\":"     + String(n.hasTelemetry ? "true" : "false");
    j += ",\"links\":[";
    bool firstL = true;
    for (uint8_t k = 0; k < TOPO_MAX_LINKS; k++) {
      if (n.linkIds[k] == 0) continue;
      if (!firstL) j += ",";
      j += "{\"to\":" + String(n.linkIds[k]) + ",\"r\":" + String((int)n.linkRssi[k]) + "}";
      firstL = false;
    }
    j += "]";
    j += ",\"tel\":";
    appendTelJson(j, n.tel);
    j += ",\"hist\":[";
    for (uint8_t k = 0; k < n.histCount; k++) {
      if (k) j += ",";
      j += String(n.histTemp[k] / 100.0f, 1);
    }
    j += "]";
    j += "}";
  }
  j += "]";

  j += ",\"pingId\":" + String(lastPingId);
  j += ",\"pings\":[";
  for (uint8_t i = 0; i < pingCnt; i++) {
    if (i) j += ",";
    j += "{\"id\":"   + String(pingSnap[i].nodeId);
    j += ",\"name\":"; appendJsonEscaped(j, pingSnap[i].name);
    j += ",\"rtt\":"  + String(pingSnap[i].rttMs);
    j += ",\"hops\":" + String(pingSnap[i].hops);
    j += ",\"rssi\":" + String((int)pingSnap[i].rssi) + "}";
  }
  j += "]";

  j += ",\"chat\":[";
  for (uint8_t i = 0; i < chatCnt; i++) {
    const ChatEntry &c = chatSnap[i];
    if (i) j += ",";
    j += "{\"uid\":"  + String(c.uid);
    j += ",\"from\":" + String(c.from);
    j += ",\"name\":"; appendJsonEscaped(j, c.senderName);
    j += ",\"age\":"  + String((now - c.rxMillis) / 1000UL);
    j += ",\"hops\":" + String(c.hops);
    j += ",\"rssi\":" + String((int)c.rssi);
    j += ",\"sos\":"  + String(c.isSos ? "true" : "false");
    j += ",\"st\":"   + String((uint8_t)c.state);
    j += ",\"acks\":" + String(c.ackCount);
    j += ",\"t\":";   appendJsonEscaped(j, c.text);
    j += "}";
  }
  j += "]";

  j += "}";
  sendJson(200, j);
}

/* --- POST /api/msg --------------------------------------------------- */
static void handleMsg() {
  if (!requireRole(ROLE_VIEWER)) return;

  NodeConfig cfg;
  meshGetConfig(cfg);
  if (!(cfg.policyFlags & POL_CHAT_TX)) {
    sendJson(403, "{\"error\":\"Este nodo esta en modo solo lectura (envio deshabilitado por el Administrador)\"}");
    return;
  }

  String txt = server.hasArg("t") ? server.arg("t") : "";
  txt.trim();
  if (!txt.length()) {
    sendJson(400, "{\"error\":\"Mensaje vacio\"}");
    return;
  }
  bool isSos = server.hasArg("sos") && server.arg("sos") == "1";
  meshSendChat(txt.c_str(), isSos, MESH_DST_BROADCAST);
  sendJson(200, "{\"ok\":true}");
}

/* --- POST /api/ping -------------------------------------------------- */
static void handlePing() {
  if (!requireRole(ROLE_VIEWER)) return;
  uint16_t pid = meshTriggerPing();
  sendJson(200, "{\"ok\":true,\"pingId\":" + String(pid) + "}");
}

/* --- Modo Instalacion / Site-Survey RF en vivo ----------------------- */
static void handleInstallStart() {
  if (!requireRole(ROLE_VIEWER)) return;
  meshInstallSetActive(true);
  sendJson(200, "{\"ok\":true,\"active\":true}");
}

static void handleInstallStop() {
  if (!requireRole(ROLE_VIEWER)) return;
  meshInstallSetActive(false);
  sendJson(200, "{\"ok\":true,\"active\":false}");
}

static void handleInstallGet() {
  if (!requireRole(ROLE_VIEWER)) return;
  meshInstallTouch();
  InstallReport r;
  meshInstallGetReport(r);

  String j;
  j.reserve(384);
  j += "{\"active\":";     j += (r.active ? "true" : "false");
  j += ",\"samples\":"     + String(r.samples);
  j += ",\"replies\":"     + String(r.replies);
  j += ",\"pdrPct\":"      + String(r.pdrPct);
  j += ",\"lastRssi\":"    + String((int)r.lastRssi);
  j += ",\"avgRssi\":"     + String((int)r.avgRssi);
  j += ",\"jitterDb\":"    + String(r.jitterDb);
  j += ",\"avgRttMs\":"    + String(r.avgRttMs);
  j += ",\"anchorId\":"    + String(r.anchorId);
  j += ",\"anchorName\":"; appendJsonEscaped(j, r.anchorName);
  j += ",\"anchorHops\":"  + String(r.anchorHops);
  j += ",\"score\":"       + String(r.score);
  j += ",\"verdict\":"     + String(r.verdict);
  j += ",\"hist\":[";
  for (uint8_t i = 0; i < r.histCount; i++) {
    if (i) j += ",";
    j += String((int)r.rssiHist[i]);
  }
  j += "]}";
  sendJson(200, j);
}

/* --- POST /api/time (sincroniza hora de la App a toda la malla) ------ */
static void handleTime() {
  if (!requireRole(ROLE_VIEWER)) return;
  if (!server.hasArg("epoch")) {
    sendJson(400, "{\"error\":\"falta epoch\"}");
    return;
  }
  uint32_t ep = strtoul(server.arg("epoch").c_str(), nullptr, 10);
  int16_t  tz = server.hasArg("tz") ? (int16_t)server.arg("tz").toInt() : -360;
  bool ok = meshSyncTime(ep, tz, true);
  sendJson(ok ? 200 : 400, ok ? "{\"ok\":true}" : "{\"error\":\"epoch invalido\"}");
}

/* --- POST /api/admin/node (MODO ADMINISTRADOR: controla cualquier nodo) */
static void handleAdminNode() {
  if (!requireRole(ROLE_ADMIN)) return;

  uint8_t targetId = server.hasArg("targetId") ? (uint8_t)server.arg("targetId").toInt() : 0;

  AdminCmdPayload cmd = {};
  cmd.adminSecret = MESH_ADMIN_SECRET;

  if (server.hasArg("newId")) {
    int nid = server.arg("newId").toInt();
    if (nid >= 1 && nid <= 250) {
      cmd.cmdMask  |= ACMD_SET_ID;
      cmd.newNodeId = (uint8_t)nid;
    }
  }
  if (server.hasArg("name")) {
    String nm = server.arg("name");
    nm.trim();
    if (nm.length() > 0) {
      cmd.cmdMask |= ACMD_SET_NAME;
      strncpy(cmd.newName, nm.c_str(), NODE_NAME_LEN - 1);
    }
  }
  if (server.hasArg("policy")) {
    cmd.cmdMask    |= ACMD_SET_POLICY;
    cmd.policyFlags = (uint8_t)server.arg("policy").toInt();
  }
  if (server.hasArg("schedStart") && server.hasArg("schedEnd")) {
    int s = server.arg("schedStart").toInt();
    int e = server.arg("schedEnd").toInt();
    if (s >= 0 && s < 1440 && e >= 0 && e < 1440) {
      cmd.cmdMask      |= ACMD_SET_SCHEDULE;
      cmd.schedStartMin = (uint16_t)s;
      cmd.schedEndMin   = (uint16_t)e;
    }
  }
  if (server.hasArg("reboot") && server.arg("reboot") == "1") {
    cmd.cmdMask |= ACMD_REBOOT;
  }

  if (cmd.cmdMask == 0) {
    sendJson(400, "{\"error\":\"Sin cambios especificados\"}");
    return;
  }

  bool ok = meshSendAdminCmd(targetId, cmd);
  sendJson(ok ? 200 : 500, ok ? "{\"ok\":true,\"queued\":true}" : "{\"error\":\"Cola llena\"}");
}

/* --- POST /api/admin/auth (credenciales y acceso obligatorio) -------- */
static void handleAdminAuth() {
  if (!requireRole(ROLE_ADMIN)) return;

  NodeConfig cfg;
  meshGetConfig(cfg);

  String ap  = server.hasArg("adminPass")    ? server.arg("adminPass")    : "";
  String vp  = server.hasArg("viewerPass")   ? server.arg("viewerPass")   : "";
  bool   req = server.hasArg("requireLogin") ? (server.arg("requireLogin") == "1") : cfg.requireLogin;

  meshUpdateAuthConfig(ap.length() >= 4 ? ap.c_str() : nullptr,
                       vp.length() >= 4 ? vp.c_str() : nullptr,
                       req);
  sendJson(200, "{\"ok\":true}");
}

/* --- GET /api/csv ---------------------------------------------------- */
static void handleCsv() {
  if (!requireRole(ROLE_VIEWER)) return;
  sendCorsHeaders();
  if (!storageReadCsvToClient(&server)) {
    sendJson(404, "{\"error\":\"Sin datos CSV todavia\"}");
  }
}

/* ------------------------------------------------------------------ */
void webBegin() {
  memset(g_sessions, 0, sizeof(g_sessions));

  String ssid = String(AP_SSID_PREFIX) + String(meshMyId());
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssid.c_str(), AP_PASSWORD, MESH_WIFI_CHANNEL);

  // Recoger headers de autenticacion + User-Agent (distingue movil vs PC)
  const char *hdrKeys[] = {"X-Auth-Token", "Authorization", "User-Agent"};
  server.collectHeaders(hdrKeys, 3);

#if ENABLE_CAPTIVE_PORTAL
  dnsServer.start(53, "*", WiFi.softAPIP());
#endif

  server.on("/",                  HTTP_GET,  handleRoot);
  server.on("/index.html",        HTTP_GET,  handleRoot);
  server.on("/monitor",           HTTP_GET,  handleRoot);
  server.on("/icon.svg",          HTTP_GET,  handleIcon);
  server.on("/api/info",          HTTP_GET,  handleInfo);
  server.on("/api/login",         HTTP_POST, handleLogin);
  server.on("/api/logout",        HTTP_POST, handleLogout);
  server.on("/api/state",         HTTP_GET,  handleState);
  server.on("/api/msg",           HTTP_POST, handleMsg);
  server.on("/api/ping",          HTTP_POST, handlePing);
  server.on("/api/install/start", HTTP_POST, handleInstallStart);
  server.on("/api/install/stop",  HTTP_POST, handleInstallStop);
  server.on("/api/install",       HTTP_GET,  handleInstallGet);
  server.on("/api/time",          HTTP_POST, handleTime);
  server.on("/api/csv",           HTTP_GET,  handleCsv);
  server.on("/api/admin/node",    HTTP_POST, handleAdminNode);
  server.on("/api/admin/auth",    HTTP_POST, handleAdminAuth);

  // Portal Cautivo para iPhone (iOS) y Android — sin internet!
  server.on("/generate_204",        handleCaptiveRedirect);
  server.on("/hotspot-detect.html", handleCaptiveRedirect);
  server.on("/fwlink",              handleCaptiveRedirect);

  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) { handleOptions(); return; }
    if (server.uri().startsWith("/api/")) {
      sendJson(404, "{\"error\":\"Endpoint no encontrado\"}");
    } else {
      handleCaptiveRedirect();
    }
  });

  server.begin();
  Serial.printf("[API] SoftAP \"%s\" (pass: %s) | Canal %u -> http://%s/\n",
                ssid.c_str(), AP_PASSWORD, MESH_WIFI_CHANNEL,
                WiFi.softAPIP().toString().c_str());
  Serial.printf("[API] Login inicial -> Admin: %s/%s | Usuario: %s/%s\n",
                DEFAULT_ADMIN_USER, DEFAULT_ADMIN_PASS,
                DEFAULT_VIEWER_USER, DEFAULT_VIEWER_PASS);
}

void webHandle() {
#if ENABLE_CAPTIVE_PORTAL
  dnsServer.processNextRequest();
#endif
  server.handleClient();
}
