/* =====================================================================
 *  app.js — Semilla App v2.2
 *  100% Compatible iPhone (servida offline por ESP32) + Android + Web
 *  Incluye Asistente de Instalacion en Campo (Site-Survey RF en vivo)
 * ===================================================================== */
(() => {
  const $ = id => document.getElementById(id);

  const GITHUB_REPO_DEFAULT = 'https://github.com/JaredR0/Semilla-Mesh';

  const POL_RX     = 0x01;
  const POL_TX     = 0x02;
  const POL_RELAY  = 0x04;
  const POL_TEL    = 0x08;
  const POL_ALWAYS = 0x10;
  const POL_SIM    = 0x20;

  // Detecta si la App fue servida directamente desde el ESP32 (ej. http://192.168.4.1)
  const IS_LOCAL_ESP = (location.protocol === 'http:' &&
                        (location.hostname.startsWith('192.168.') ||
                         location.hostname.startsWith('10.') ||
                         location.hostname.startsWith('172.')));

  const HAS_NATIVE_WIFI = !!(window.Capacitor && window.Capacitor.Plugins && window.Capacitor.Plugins.SemillaWifi);
  const IS_MOBILE = /iPhone|iPad|Android|Mobile/i.test(navigator.userAgent) || HAS_NATIVE_WIFI;
  const IS_DESKTOP = !IS_MOBILE;

  let baseUrl   = IS_LOCAL_ESP ? location.origin : (localStorage.getItem('semilla_host') || 'http://192.168.4.1');
  let token     = localStorage.getItem('semilla_token') || '';
  let userRole  = localStorage.getItem('semilla_role') || '';
  let desktopMonitorMode = false;
  let simMode   = false;
  let curTab    = 'dash';
  let selNode   = 'local';
  let lastData  = null;
  let seenUid   = 0;
  let pollTimer = null;
  let instTimer = null;
  let instRunning = false;
  let audioGuide  = false;
  let audioCtx    = null;
  let adminLoadedTarget = null;
  let deployLog   = JSON.parse(localStorage.getItem('semilla_deploy_log') || '[]');

  $('inpHost').value = baseUrl;

  if (HAS_NATIVE_WIFI) {
    $('androidAutoBox').classList.remove('hidden');
  }

  if (IS_LOCAL_ESP) {
    $('localBadge').classList.remove('hidden');
    $('hostField').classList.add('hidden');
  } else if (location.protocol === 'https:') {
    $('httpsWarn').classList.remove('hidden');
  }

  // En Computadora (puerta trasera controlada de Fase I): pre-llenar usuario viewer
  if (IS_DESKTOP) {
    $('desktopBadge').classList.remove('hidden');
    $('inpUser').value = 'usuario';
    $('inpPass').value = '';
    $('inpPass').placeholder = 'Contrasena de usuario (landivar2026)';
  }

  // Conexion automatica Wi-Fi en Android APK (sin escribir IP ni entrar a Ajustes)
  $('btnAutoWifi').onclick = async () => {
    if (!HAS_NATIVE_WIFI) return;
    const ok = confirm('Mientras estes dentro de Semilla no tendras internet, ya que te conectaras directo al Wi-Fi local de los nodos (Semilla-*). ¿Deseas continuar?');
    if (!ok) return;
    $('btnAutoWifi').disabled = true;
    $('btnAutoWifi').textContent = 'Buscando red Semilla-*...';
    showAuthErr('');
    try {
      const res = await window.Capacitor.Plugins.SemillaWifi.connect({ prefix: 'Semilla-', password: 'landivar2026' });
      if (res && res.connected) {
        baseUrl = 'http://192.168.4.1';
        $('inpHost').value = baseUrl;
        $('btnAutoWifi').textContent = 'Conectado a Semilla! Ingresa tus credenciales';
        $('btnAutoWifi').classList.remove('pri');
        $('btnAutoWifi').classList.add('act');
      } else {
        showAuthErr((res && res.message) || 'No se encontro ningun nodo Semilla encendido cerca.');
        $('btnAutoWifi').textContent = 'Reintentar Conexion Automatica';
      }
    } catch (e) {
      showAuthErr('No se pudo conectar automaticamente al Wi-Fi Semilla-*.');
      $('btnAutoWifi').textContent = 'Reintentar Conexion Automatica';
    }
    $('btnAutoWifi').disabled = false;
  };

  if ('serviceWorker' in navigator && (location.protocol === 'https:' || location.hostname === 'localhost')) {
    navigator.serviceWorker.register('./sw.js').catch(() => {});
  }

  /* --- Helpers API --------------------------------------------------- */
  async function apiGet(path) {
    if (simMode) {
      if (path === '/api/install') return window.SemillaSim.getInstall();
      return window.SemillaSim.getState();
    }
    const res = await fetch(baseUrl + path, {
      headers: token ? { 'X-Auth-Token': token } : {}
    });
    if (res.status === 401) { doLogout('Sesion expirada. Inicia sesion de nuevo.'); throw new Error('401'); }
    return res.json();
  }

  async function apiPost(path, params) {
    if (simMode) {
      if (path === '/api/login')         return window.SemillaSim.login(params.u, params.p);
      if (path === '/api/msg')           return window.SemillaSim.sendMsg(params.t, params.sos === '1');
      if (path === '/api/ping')          return window.SemillaSim.ping();
      if (path === '/api/admin/node')    return window.SemillaSim.adminNode(params);
      if (path === '/api/admin/auth')    return window.SemillaSim.adminAuth(params);
      if (path === '/api/install/start') return window.SemillaSim.installStart();
      if (path === '/api/install/stop')  return window.SemillaSim.installStop();
      return { ok: true };
    }
    const body = new URLSearchParams(params).toString();
    const headers = { 'Content-Type': 'application/x-www-form-urlencoded' };
    if (token) headers['X-Auth-Token'] = token;
    const res = await fetch(baseUrl + path, { method: 'POST', headers, body });
    const data = await res.json().catch(() => ({ error: 'Error HTTP ' + res.status }));
    if (res.status === 401 && path !== '/api/login') doLogout('Sesion expirada.');
    if (!res.ok && !data.error) data.error = 'Error HTTP ' + res.status;
    return data;
  }

  function showAuthErr(msg) {
    const el = $('authErr');
    if (!msg) { el.classList.add('hidden'); return; }
    el.textContent = msg;
    el.classList.remove('hidden');
  }

  function showAdmFeedback(msg, isErr = false) {
    const el = $('admFeedback');
    el.textContent = msg;
    el.className = 'alert ' + (isErr ? 'err' : 'ok');
    el.classList.remove('hidden');
    setTimeout(() => el.classList.add('hidden'), 4500);
  }

  /* --- Audio Guia (Web Audio API — 100% offline en iPhone) ----------- */
  function playGuideBeep(verdict) {
    if (!audioGuide) return;
    try {
      if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
      if (audioCtx.state === 'suspended') audioCtx.resume();
      const osc = audioCtx.createOscillator();
      const g   = audioCtx.createGain();
      const freq = verdict === 3 ? 980 : verdict === 2 ? 780 : verdict === 1 ? 460 : 210;
      const dur  = verdict === 0 ? 0.22 : 0.08;
      osc.type = verdict === 0 ? 'sawtooth' : 'sine';
      osc.frequency.value = freq;
      g.gain.setValueAtTime(0.08, audioCtx.currentTime);
      g.gain.exponentialRampToValueAtTime(0.001, audioCtx.currentTime + dur);
      osc.connect(g); g.connect(audioCtx.destination);
      osc.start(); osc.stop(audioCtx.currentTime + dur);
    } catch (e) {}
  }

  /* --- Autenticacion y Navegacion ------------------------------------ */
  async function enterApp(roleName, isDesktopMonitor = false) {
    userRole = roleName;
    desktopMonitorMode = isDesktopMonitor;
    $('authScreen').classList.add('hidden');
    $('appScreen').classList.remove('hidden');

    const isAdm = (roleName === 'admin') && !desktopMonitorMode;
    $('rolePill').classList.toggle('hidden', !isAdm && !desktopMonitorMode);
    if (desktopMonitorMode) {
      $('rolePill').textContent = 'Monitor PC (Solo Dashboard)';
      $('rolePill').className = 'pill info';
    } else if (isAdm) {
      $('rolePill').textContent = 'Modo Admin';
      $('rolePill').className = 'pill adm';
    }

    // En Monitor PC (puerta trasera Fase I): SOLO muestra Dashboard (sin configuracion ni admin)
    $('tAdmin').classList.toggle('hidden', !isAdm);
    $('tInstall').classList.toggle('hidden', desktopMonitorMode);
    $('tNet').classList.toggle('hidden', desktopMonitorMode);
    $('tChat').classList.toggle('hidden', desktopMonitorMode);

    $('instProvisionCard').classList.toggle('hidden', !isAdm);
    $('simDistBox').classList.toggle('hidden', !simMode);
    renderDeployLog();
    setTab('dash');

    const ep = Math.floor(Date.now() / 1000);
    const tz = -new Date().getTimezoneOffset();
    apiPost('/api/time', { epoch: ep, tz }).catch(() => {});

    await poll();
    if (pollTimer) clearInterval(pollTimer);
    pollTimer = setInterval(poll, 2500);
  }

  function stopInstallProbe() {
    if (instTimer) { clearInterval(instTimer); instTimer = null; }
    if (instRunning) {
      instRunning = false;
      apiPost('/api/install/stop', {}).catch(() => {});
    }
    $('btnInstToggle').textContent = 'Iniciar Medicion en Vivo';
    $('btnInstToggle').classList.remove('sos');
    $('btnInstToggle').classList.add('pri');
  }

  function doLogout(msg = '') {
    stopInstallProbe();
    if (pollTimer) { clearInterval(pollTimer); pollTimer = null; }
    if (!simMode && token) apiPost('/api/logout', {}).catch(() => {});
    if (HAS_NATIVE_WIFI) window.Capacitor.Plugins.SemillaWifi.disconnect().catch(() => {});
    token = '';
    userRole = '';
    simMode = false;
    lastData = null;
    adminLoadedTarget = null;
    localStorage.removeItem('semilla_token');
    localStorage.removeItem('semilla_role');
    $('appScreen').classList.add('hidden');
    $('authScreen').classList.remove('hidden');
    showAuthErr(msg);
  }

  $('btnLogin').onclick = async () => {
    showAuthErr('');
    simMode = false;
    baseUrl = IS_LOCAL_ESP ? location.origin : $('inpHost').value.trim().replace(/\/+$/, '');
    if (!IS_LOCAL_ESP) localStorage.setItem('semilla_host', baseUrl);
    $('btnLogin').disabled = true;
    $('btnLogin').textContent = 'Conectando...';
    try {
      const r = await apiPost('/api/login', { u: $('inpUser').value.trim(), p: $('inpPass').value });
      if (r.ok && r.token) {
        token = r.token;
        localStorage.setItem('semilla_token', token);
        localStorage.setItem('semilla_role', r.role);
        await enterApp(r.role, !!r.desktopMonitor || IS_DESKTOP);
      } else {
        showAuthErr(r.error || 'No se pudo iniciar sesion.');
      }
    } catch (e) {
      const hint = location.protocol === 'https:'
        ? ' En iPhone conectate al Wi-Fi Semilla-X y abre http://192.168.4.1 directo en Safari (100% sin internet).'
        : ' Verifica que tu Wi-Fi este conectado a Semilla-X.';
      showAuthErr('No se pudo conectar a ' + baseUrl + '.' + hint);
    }
    $('btnLogin').disabled = false;
    $('btnLogin').textContent = 'Conectar e Iniciar Sesion';
  };

  $('btnSimMode').onclick = async () => {
    showAuthErr('');
    simMode = true;
    token = 'SIM_ADMIN';
    await enterApp('admin');
  };

  $('btnLogout').onclick = () => doLogout('');

  function setTab(t) {
    if (curTab === 'install' && t !== 'install') stopInstallProbe();
    curTab = t;
    const map = { dash: 'Dash', install: 'Install', net: 'Net', chat: 'Chat', admin: 'Admin' };
    Object.entries(map).forEach(([k, suf]) => {
      const on = (k === t);
      $('t' + suf).classList.toggle('act', on);
      $('v' + suf).classList.toggle('hidden', !on);
    });
    if (t === 'chat' && lastData) {
      seenUid = lastData.latestUid || seenUid;
      $('bdg').classList.add('hidden');
    }
    if (t === 'admin' && lastData) populateAdminForm();
    if (t === 'install' && lastData) {
      const nextId = Math.max(1, (lastData.nodes ? lastData.nodes.length : 0) + 1);
      if (!$('instNewId').value) $('instNewId').value = nextId;
      if (!$('instNewName').value) $('instNewName').value = `Nodo ${nextId}`;
    }
  }
  $('tDash').onclick    = () => setTab('dash');
  $('tInstall').onclick = () => setTab('install');
  $('tNet').onclick     = () => setTab('net');
  $('tChat').onclick    = () => setTab('chat');
  $('tAdmin').onclick   = () => setTab('admin');

  /* --- Render Helpers ------------------------------------------------ */
  const esc = s => String(s || '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  const fmtUp = s => { const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sc = s % 60; return h ? `${h}h ${m}m` : `${m}m ${sc}s`; };
  const minToTime = m => `${String(Math.floor(m / 60)).padStart(2, '0')}:${String(m % 60).padStart(2, '0')}`;
  const timeToMin = s => { const [h, m] = (s || '07:00').split(':').map(Number); return (h || 0) * 60 + (m || 0); };
  const rssiPct = r => r <= -100 ? 0 : r >= -45 ? 100 : Math.round((r + 100) * 100 / 55);
  const kpi = (v, l, s = '') => `<div class="kpi"><div class="v">${v}</div><div class="l">${l}</div>${s ? `<div class="s">${s}</div>` : ''}</div>`;

  function sigBars(r) {
    const n = r > -60 ? 4 : r > -72 ? 3 : r > -84 ? 2 : r > -95 ? 1 : 0;
    const cls = n >= 3 ? '' : n === 2 ? ' mid' : ' low';
    return `<div class="sig${cls}">${[5, 8, 11, 13].map((h, i) => `<i style="height:${h}px" class="${i < n ? 'on' : ''}"></i>`).join('')}</div>`;
  }

  function sCard(title, val, unit, pct, color, sub = '') {
    const p = Math.max(0, Math.min(100, pct));
    return `<div class="scard"><div class="st"><span>${title}</span><span>${sub}</span></div>
      <div class="sv">${val}<span class="su">${unit}</span></div>
      <div class="bar"><i style="width:${p}%;background:${color}"></i></div></div>`;
  }

  function decodeI2c(mask) {
    const list = [];
    if (mask & 0x01) list.push('AHT20');
    if (mask & 0x02) list.push('BME280');
    if (mask & 0x04) list.push('MPU6050');
    if (mask & 0x08) list.push('RTC');
    if (mask & 0x10) list.push('ADS1115');
    if (mask & 0x20) list.push('Semilla-Bus');
    return list;
  }

  function policyChips(pol, schedStart, schedEnd) {
    const out = [];
    if (!(pol & POL_RX)) out.push('<span class="chip warn">Sin chat RX</span>');
    else if (!(pol & POL_TX)) out.push('<span class="chip warn">Solo lectura</span>');
    if (!(pol & POL_RELAY)) out.push('<span class="chip warn">No repetidor</span>');
    if (!(pol & POL_ALWAYS)) out.push(`<span class="chip warn">Horario ${minToTime(schedStart)}-${minToTime(schedEnd)}</span>`);
    return out.join('');
  }

  /* --- MODO INSTALACION / SITE-SURVEY RF EN VIVO --------------------- */
  let lastInstReport = null;

  function renderInstallReport(r) {
    lastInstReport = r;
    const verdicts = [
      { cls: 'v0', col: '#ef4444', title: 'SIN ENLACE / DEMASIADO LEJOS',
        adv: 'Enlace insuficiente o cortado. Acercate hacia el ultimo nodo instalado o coloca un nodo repetidor intermedio.' },
      { cls: 'v1', col: '#f59e0b', title: 'ZONA LIMITE / INESTABLE',
        adv: 'Aqui el nodo puede conectarse y desconectarse al pasar personas o cerrar puertas. Retrocede 3 a 10 metros hasta ver verde.' },
      { cls: 'v2', col: '#22c55e', title: 'PUNTO OPTIMO PARA INSTALAR',
        adv: 'Enlace fiel, estable y con buen aprovechamiento de alcance. Puedes fijar este nodo aqui con seguridad.' },
      { cls: 'v3', col: '#38bdf8', title: 'SENAL EXCELENTE (MUY CERCA)',
        adv: 'Senal sobrada. Si quieres cubrir mayor distancia, puedes seguir alejandote despacio hasta ver zona OPTIMA.' }
    ];
    const v = verdicts[r.verdict] || verdicts[0];

    $('instBanner').className = 'instBanner ' + v.cls;
    $('instScore').textContent = r.score + '%';
    $('instScore').style.color = v.col;
    $('instBar').style.width = r.score + '%';
    $('instBar').style.background = v.col;
    $('instVerdict').textContent = v.title;
    $('instVerdict').style.color = v.col;
    $('instAdvice').textContent = v.adv;

    const rssiTxt = r.avgRssi > -120 ? (r.avgRssi + ' dBm') : 'Sin senal';
    const margin  = r.avgRssi > -120 ? (r.avgRssi - (-90)) + ' dB margen' : 'Fuera de rango';
    const hopTxt  = r.anchorId ? (r.anchorHops === 0 ? 'Enlace directo' : `${r.anchorHops} salto(s)`) : 'Sin vecinos';

    $('instKpis').innerHTML =
      kpi(rssiTxt, 'Senal Promedio', margin) +
      kpi(r.pdrPct + '%', 'Fidelidad PDR', `${r.replies}/${r.samples} sondeos OK`) +
      kpi('±' + r.jitterDb + ' dB', 'Estabilidad', r.jitterDb <= 8 ? 'Muy estable' : r.jitterDb <= 15 ? 'Moderada' : 'Rebotando') +
      kpi(r.replies ? r.avgRttMs + ' ms' : '--', 'Latencia RTT', `${esc(r.anchorName)} · ${hopTxt}`);

    // Grafica SVG de senal RF en vivo (-105 dBm a -40 dBm)
    const hist = r.hist || [];
    const yOf = dbm => {
      const clamped = Math.max(-105, Math.min(-40, dbm));
      return 102 - ((clamped + 105) / 65) * 92;
    };
    const y62 = yOf(-62).toFixed(1), y76 = yOf(-76).toFixed(1), y85 = yOf(-85).toFixed(1);
    let svg = `
      <rect x="0" y="0" width="360" height="${y62}" fill="rgba(56,189,248,0.08)"/>
      <rect x="0" y="${y62}" width="360" height="${y76 - y62}" fill="rgba(34,197,94,0.10)"/>
      <rect x="0" y="${y76}" width="360" height="${y85 - y76}" fill="rgba(245,158,11,0.09)"/>
      <rect x="0" y="${y85}" width="360" height="${110 - y85}" fill="rgba(239,68,68,0.09)"/>
      <line x1="0" y1="${y62}" x2="360" y2="${y62}" stroke="#38bdf8" stroke-dasharray="4,4" stroke-width="1" opacity="0.6"/>
      <line x1="0" y1="${y76}" x2="360" y2="${y76}" stroke="#22c55e" stroke-dasharray="4,4" stroke-width="1" opacity="0.7"/>
      <line x1="0" y1="${y85}" x2="360" y2="${y85}" stroke="#ef4444" stroke-dasharray="4,4" stroke-width="1" opacity="0.7"/>
      <text x="6" y="${Number(y62) - 3}" fill="#38bdf8" font-size="9">-62 dBm</text>
      <text x="6" y="${Number(y76) - 3}" fill="#4ade80" font-size="9">-76 dBm (Optimo)</text>
      <text x="6" y="${Number(y85) - 3}" fill="#f87171" font-size="9">-85 dBm (Corte)</text>`;

    if (hist.length >= 2) {
      const pts = hist.map((val, i) => `${((i / Math.max(1, hist.length - 1)) * 344 + 8).toFixed(1)},${yOf(val).toFixed(1)}`).join(' ');
      svg += `<polyline points="${pts}" fill="none" stroke="${v.col}" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>`;
      const lastX = 352, lastY = yOf(hist[hist.length - 1]).toFixed(1);
      svg += `<circle cx="${lastX}" cy="${lastY}" r="4.5" fill="${v.col}"/>`;
    } else {
      svg += `<text x="180" y="60" text-anchor="middle" fill="#8a9bb5" font-size="11">Recolectando sondeos RF...</text>`;
    }
    $('rfSvg').innerHTML = svg;
    playGuideBeep(r.verdict);
  }

  async function pollInstall() {
    if (!instRunning) return;
    try {
      const r = await apiGet('/api/install');
      renderInstallReport(r);
    } catch (e) {}
  }

  $('btnInstToggle').onclick = async () => {
    if (instRunning) {
      stopInstallProbe();
      return;
    }
    instRunning = true;
    $('btnInstToggle').textContent = 'Detener Medicion';
    $('btnInstToggle').classList.remove('pri');
    $('btnInstToggle').classList.add('sos');
    await apiPost('/api/install/start', {}).catch(() => {});
    await pollInstall();
    instTimer = setInterval(pollInstall, 700);
  };

  $('btnAudioGuide').onclick = () => {
    audioGuide = !audioGuide;
    $('btnAudioGuide').textContent = 'Audio Guia: ' + (audioGuide ? 'ON' : 'OFF');
    $('btnAudioGuide').classList.toggle('act', audioGuide);
    if (audioGuide) playGuideBeep(2);
  };

  $('simDistSlider').oninput = e => {
    const m = e.target.value;
    $('simDistLbl').textContent = m + ' m';
    window.SemillaSim.setSimDist(m);
  };

  function renderDeployLog() {
    if (!deployLog.length) {
      $('instLogArea').innerHTML = '<div class="empty">Aun no has fijado nodos en esta sesion.</div>';
      return;
    }
    $('instLogArea').innerHTML = `<table class="tbl"><thead><tr><th>Nodo</th><th>Ancla</th><th>Senal</th><th>PDR</th><th>Estado</th></tr></thead><tbody>` +
      deployLog.map(x => `<tr><td><b>${esc(x.name)}</b> (#${x.id})</td><td>${esc(x.anchor)}</td><td>${x.rssi} dBm</td><td>${x.pdr}%</td><td>${esc(x.verdict)}</td></tr>`).join('') +
      `</tbody></table>`;
  }

  $('btnInstFixNode').onclick = async () => {
    const nid = $('instNewId').value;
    const nm  = $('instNewName').value.trim().slice(0, 15);
    if (!nid || !nm) { alert('Indica el numero de nodo y su nombre/ubicacion.'); return; }
    $('btnInstFixNode').disabled = true;
    const r = await apiPost('/api/admin/node', { targetId: '0', newId: nid, name: nm });
    $('btnInstFixNode').disabled = false;
    if (r.ok) {
      const rep = lastInstReport || { avgRssi: -127, pdrPct: 100, anchorName: 'Base', verdict: 2 };
      const vNames = ['Sin enlace', 'Limite', 'Optimo', 'Excelente'];
      deployLog.unshift({
        id: nid, name: nm,
        anchor: rep.anchorId ? `${rep.anchorName} (#${rep.anchorId})` : 'Base inicial',
        rssi: rep.avgRssi > -120 ? rep.avgRssi : '--',
        pdr: rep.samples ? rep.pdrPct : 100,
        verdict: rep.samples ? (vNames[rep.verdict] || 'OK') : 'Base'
      });
      localStorage.setItem('semilla_deploy_log', JSON.stringify(deployLog.slice(0, 20)));
      renderDeployLog();
      const msgEl = $('instSavedMsg');
      msgEl.innerHTML = `<b>Nodo #${nid} (${esc(nm)}) fijado y guardado en NVS.</b> Ahora enciende el siguiente ESP32-S3, conectate a su Wi-Fi y continua caminando.`;
      msgEl.classList.remove('hidden');
      $('instNewId').value = Number(nid) + 1;
      $('instNewName').value = `Nodo ${Number(nid) + 1}`;
      setTimeout(poll, 700);
    } else {
      alert(r.error || 'Error guardando configuracion.');
    }
  };

  $('btnClearLog').onclick = () => {
    deployLog = [];
    localStorage.removeItem('semilla_deploy_log');
    renderDeployLog();
  };

  /* --- Render Dashboard ---------------------------------------------- */
  function renderSensors(d) {
    let pills = `<button class="nsel ${selNode === 'local' ? 'act' : ''}" onclick="window._pickNode('local')">Este nodo (${esc(d.name)})</button>`;
    d.nodes.forEach(n => {
      pills += `<button class="nsel ${selNode === n.id ? 'act' : ''}" onclick="window._pickNode(${n.id})">${esc(n.name)} (#${n.id})</button>`;
    });
    $('nodePills').innerHTML = pills;

    let tel = d.local, hist = d.localHist || [], label = d.name, i2c = d.i2cMask || 0;
    if (selNode !== 'local') {
      const fn = d.nodes.find(x => x.id === selNode);
      if (fn) { tel = fn.tel; hist = fn.hist || []; label = fn.name; i2c = fn.i2cMask || 0; }
      else selNode = 'local';
    }

    const f = tel.flags || 0, cards = [];
    if (f & 1) {
      cards.push(sCard('Temperatura', tel.temp.toFixed(1), '&deg;C', (tel.temp / 50) * 100, '#38bdf8', tel.sim ? 'DEMO' : 'I2C'));
      if (tel.hum > 0) cards.push(sCard('Humedad', tel.hum.toFixed(1), '%', tel.hum, '#22d3ee'));
      if (tel.pres > 0) cards.push(sCard('Presion', tel.pres.toFixed(1), 'hPa', ((tel.pres - 700) / 400) * 100, '#818cf8'));
    }
    if (f & 8) {
      const vc = (tel.vrms >= 110 && tel.vrms <= 127) ? '#22c55e' : '#f59e0b';
      cards.push(sCard('Voltaje AC', tel.vrms.toFixed(1), 'Vrms', (tel.vrms / 150) * 100, vc, '60 Hz'));
      cards.push(sCard('Corriente AC', tel.irms.toFixed(2), 'Arms', (tel.irms / 5) * 100, '#f59e0b'));
    }
    if (f & 4) {
      const pc = tel.pm25 < 25 ? '#22c55e' : tel.pm25 < 50 ? '#f59e0b' : '#ef4444';
      cards.push(sCard('PM2.5', tel.pm25, '&mu;g/m&sup3;', (tel.pm25 / 100) * 100, pc, 'PM10: ' + tel.pm10));
    }
    if (f & 2) cards.push(sCard('Vibracion', tel.vib, 'mg', (tel.vib / 100) * 100, '#a855f7'));
    if (f & 16) cards.push(sCard('pH Agua', tel.ph.toFixed(2), 'pH', (tel.ph / 14) * 100, '#10b981', tel.ph >= 6.5 && tel.ph <= 8.5 ? 'Optimo' : 'Alerta'));
    if (f & 32) cards.push(sCard('Indice UV', tel.uv.toFixed(1), 'mW/cm&sup2;', (tel.uv / 11) * 100, '#f97316'));
    if (tel.mq > 0) cards.push(sCard('Gases MQ135', tel.mq, 'mV', (tel.mq / 2500) * 100, '#eab308'));
    if (tel.vbat > 0) cards.push(sCard('Bateria', (tel.vbat / 1000).toFixed(2), 'V', ((tel.vbat - 3200) / 1000) * 100, tel.vbat > 3500 ? '#22c55e' : '#ef4444'));

    const i2cList = decodeI2c(i2c);
    const i2cBar = i2cList.length ? `<div class="chips" style="margin-bottom:10px"><span class="chip hop">I2C Plug&amp;Play: <b>${i2cList.join(', ')}</b></span></div>` : '';

    if (!cards.length) {
      $('sensArea').innerHTML = i2cBar + `<div class="empty"><b>${esc(label)}</b> esta en modo solo-red (sin sensores fisicos).<br>Usa la pestana <b>Instalar</b> para desplegar tus nodos o activa <b>Modo Demo</b> en <b>Admin</b>.</div>`;
      $('sparkBox').classList.add('hidden');
    } else {
      $('sensArea').innerHTML = i2cBar + `<div class="sgrid">${cards.join('')}</div>`;
      renderSpark(hist, label);
    }
  }

  function renderSpark(arr, label) {
    if (!arr || arr.length < 2) { $('sparkBox').classList.add('hidden'); return; }
    $('sparkBox').classList.remove('hidden');
    const mn = Math.min(...arr), mx = Math.max(...arr), sp = Math.max(0.5, mx - mn);
    $('sparkTitle').textContent = 'Tendencia Temperatura — ' + label;
    $('sparkRange').textContent = `Min ${mn.toFixed(1)}°C · Max ${mx.toFixed(1)}°C`;
    const pts = arr.map((v, i) => `${((i / (arr.length - 1)) * 312 + 4).toFixed(1)},${(56 - ((v - mn) / sp) * 46).toFixed(1)}`).join(' ');
    $('sparkSvg').innerHTML = `<defs><linearGradient id="sg" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#38bdf8" stop-opacity="0.38"/><stop offset="100%" stop-color="#38bdf8" stop-opacity="0"/></linearGradient></defs>
      <polygon points="4,60 ${pts} 316,60" fill="url(#sg)"/>
      <polyline points="${pts}" fill="none" stroke="#38bdf8" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/>`;
  }

  window._pickNode = id => { selNode = id; if (lastData) renderSensors(lastData); };

  function renderNodes(d) {
    $('nCnt').textContent = `${d.nodes.length} remoto(s) + este nodo`;
    if (!d.nodes.length) {
      $('nodesGrid').innerHTML = `<div class="empty">Aun no se detectan otros nodos.<br>Enciende otro ESP32-S3 con el mismo firmware en el canal ${d.ch} y se enlazaran solos.</div>`;
      return;
    }
    $('nodesGrid').innerHTML = d.nodes.map(n => {
      const hopTxt = n.direct ? 'Directo' : `${n.hops} salto(s) via #${n.via}`;
      const t = n.tel, f = t.flags || 0, ch = [];
      ch.push(`<span class="chip hop">${hopTxt}</span>`);
      ch.push(`<span class="chip"><b>${n.rssi}</b> dBm</span>`);
      if (f & 1) ch.push(`<span class="chip">T <b>${t.temp.toFixed(1)}&deg;C</b></span>`);
      if (f & 8) ch.push(`<span class="chip">AC <b>${t.vrms.toFixed(0)}V</b></span>`);
      if (f & 4) ch.push(`<span class="chip">PM2.5 <b>${t.pm25}</b></span>`);
      ch.push(policyChips(n.policy, n.schedStart, n.schedEnd));
      return `<div class="ncard ${selNode === n.id ? 'sel' : ''}" onclick="window._pickNode(${n.id})">
        <div class="nh">
          <div class="nid"><span class="led ${n.st}"></span>${esc(n.name)} <span style="color:var(--dim);font-weight:500">#${n.id}</span></div>
          <div style="display:flex;align-items:center;gap:7px">${sigBars(n.rssi)}<span style="font-size:11px;color:var(--dim)">${n.age}s</span></div>
        </div>
        <div class="chips">${ch.join('')}</div>
      </div>`;
    }).join('');
  }

  /* --- Render Topologia & QoS ---------------------------------------- */
  function renderTopo(d) {
    const W = 600, H = 270, cx = W / 2, cy = H / 2, pos = {};
    pos[d.id] = { x: cx, y: cy, name: d.name, me: true, st: 'online' };
    const directs = d.nodes.filter(n => n.direct);
    const multis  = d.nodes.filter(n => !n.direct);
    directs.forEach((n, i) => {
      const a = (i / Math.max(1, directs.length)) * Math.PI * 2 - Math.PI / 2;
      pos[n.id] = { x: cx + Math.cos(a) * 145, y: cy + Math.sin(a) * 84, name: n.name, st: n.st, rssi: n.rssi };
    });
    multis.forEach((n, i) => {
      const a = (i / Math.max(1, multis.length)) * Math.PI * 2 - Math.PI / 4;
      pos[n.id] = { x: cx + Math.cos(a) * 245, y: cy + Math.sin(a) * 108, name: n.name, st: n.st, rssi: n.rssi, via: n.via };
    });

    let edges = '', drawn = new Set();
    const addEdge = (a, b, rssi, dashed) => {
      const key = a < b ? `${a}-${b}` : `${b}-${a}`;
      if (drawn.has(key) || !pos[a] || !pos[b]) return;
      drawn.add(key);
      const col = rssi > -65 ? '#22c55e' : rssi > -80 ? '#f59e0b' : '#ef4444';
      const mx = (pos[a].x + pos[b].x) / 2, my = (pos[a].y + pos[b].y) / 2;
      edges += `<line x1="${pos[a].x}" y1="${pos[a].y}" x2="${pos[b].x}" y2="${pos[b].y}" stroke="${col}" stroke-width="${dashed ? 2 : 2.6}" ${dashed ? 'stroke-dasharray="5,4"' : ''} opacity="0.85"/>`;
      if (rssi > -120) {
        edges += `<rect x="${mx - 23}" y="${my - 9}" width="46" height="16" rx="4" fill="#080d16" opacity="0.88"/>
          <text x="${mx}" y="${my + 3}" text-anchor="middle" fill="${col}" font-size="10" font-weight="700">${rssi}dBm</text>`;
      }
    };
    d.nodes.forEach(n => {
      if (n.direct) addEdge(d.id, n.id, n.rssi, false);
      else if (pos[n.via]) addEdge(n.via, n.id, n.rssi, true);
      (n.links || []).forEach(l => { if (pos[l.to]) addEdge(n.id, l.to, l.r, false); });
    });

    let dots = '';
    Object.entries(pos).forEach(([id, p]) => {
      const col = p.me ? '#38bdf8' : p.st === 'online' ? '#22c55e' : p.st === 'degraded' ? '#f59e0b' : '#ef4444';
      dots += `<g>
        <circle cx="${p.x}" cy="${p.y}" r="${p.me ? 22 : 17}" fill="#131e30" stroke="${col}" stroke-width="${p.me ? 3.2 : 2.4}"/>
        <text x="${p.x}" y="${p.y + 4}" text-anchor="middle" fill="#eef5ff" font-size="11" font-weight="700">#${id}</text>
        <text x="${p.x}" y="${p.y + (p.me ? 35 : 30)}" text-anchor="middle" fill="#94a3b8" font-size="10">${esc(p.name)}</text>
      </g>`;
    });
    $('topoSvg').innerHTML = edges + dots;
  }

  function renderQos(d) {
    const q = d.qos;
    $('qosGrid').innerHTML = `
      <div class="qbox q0"><div class="qt">QoS 0 · Critico (SOS / Admin)</div><div class="qv">TX ${q.txCrit} / RX ${q.rxCrit}</div><div class="s" style="font-size:11px;color:var(--dim)">Prioridad maxima · 4 reintentos + ACK</div></div>
      <div class="qbox q1"><div class="qt">QoS 1 · Alto (Chat / ACK / Ping)</div><div class="qv">TX ${q.txHigh} / RX ${q.rxHigh}</div><div class="s" style="font-size:11px;color:var(--dim)">3 reintentos + Passive/Explicit ACK</div></div>
      <div class="qbox q2"><div class="qt">QoS 2 · Normal (Telemetria)</div><div class="qv">TX ${q.txNorm} / RX ${q.rxNorm}</div><div class="s" style="font-size:11px;color:var(--dim)">Best-effort + Store-and-forward</div></div>`;
    $('qosKpis').innerHTML =
      kpi(q.pdr + '%', 'PDR Fisico', `${q.txOk} OK / ${q.txFail} Fail`) +
      kpi(q.relayed, 'Reenviados', 'Multi-hop activo') +
      kpi(`${q.ackRx}/${q.ackTx}`, 'ACKs RX/TX', 'Confirmacion QoS') +
      kpi(q.retries, 'Reintentos', 'Recuperacion perdidas') +
      kpi(q.dups, 'Duplicados', 'Anti-tormenta') +
      kpi(d.pending, 'En Buffer', `Reenviados: ${q.rep}`);

    if (d.pings && d.pings.length) {
      $('pingArea').innerHTML = `<table class="tbl"><thead><tr><th>Nodo</th><th>Latencia RTT</th><th>Saltos</th><th>Senal</th></tr></thead><tbody>` +
        d.pings.map(p => `<tr><td><b>${esc(p.name)}</b> (#${p.id})</td><td><b>${p.rtt} ms</b></td><td>${p.hops === 0 ? 'Directo' : p.hops + ' salto(s)'}</td><td>${p.rssi} dBm</td></tr>`).join('') +
        `</tbody></table>`;
    }
  }

  /* --- Render Chat --------------------------------------------------- */
  function renderChat(d) {
    const canRx = (d.policy & POL_RX) !== 0;
    const canTx = (d.policy & POL_TX) !== 0;
    const blk = $('chatBlocked');

    if (!canRx && !canTx) {
      blk.textContent = 'Chat deshabilitado en este nodo por el Administrador.';
      blk.classList.remove('hidden');
      $('chatBar').classList.add('hidden');
    } else if (!canTx) {
      blk.textContent = 'Modo SOLO LECTURA configurado por el Administrador: puedes leer mensajes pero no enviar desde este nodo.';
      blk.classList.remove('hidden');
      $('chatBar').classList.add('hidden');
    } else {
      blk.classList.add('hidden');
      $('chatBar').classList.remove('hidden');
    }

    const ch = d.chat || [];
    if (!ch.length) {
      $('msgs').innerHTML = '<div class="empty">Sin mensajes todavia.</div>';
      return;
    }
    const ordered = [...ch].reverse();
    $('msgs').innerHTML = ordered.map(m => {
      const mio = (m.from === d.id);
      const cls = `msg${mio ? ' mio' : ''}${m.sos ? ' sos' : ''}`;
      let stHtml = '';
      if (mio) {
        if (m.st === 1) stHtml = '<span>&#9203; Enviando...</span>';
        else if (m.st === 2) stHtml = '<span class="st-m">&#10003; En malla</span>';
        else if (m.st === 3) stHtml = `<span class="st-ok">&#10003;&#10003; Entregado (${m.acks})</span>`;
        else if (m.st === 4) stHtml = '<span class="st-f">&#10007; Sin vecinos</span>';
      } else {
        stHtml = `<span>${m.hops === 0 ? 'Directo' : m.hops + ' salto(s)'} &middot; ${m.rssi} dBm</span>`;
      }
      return `<div class="${cls}">
        <div class="mh"><b>${m.sos ? '🚨 SOS · ' : ''}${esc(m.name)} (#${m.from})</b><span>hace ${m.age}s</span></div>
        <div class="mt">${esc(m.t)}</div>
        <div class="mf"><span>#${m.uid}</span>${stHtml}</div>
      </div>`;
    }).join('');

    if (curTab !== 'chat' && d.latestUid > seenUid) {
      const diff = ch.filter(x => x.uid > seenUid && x.from !== d.id).length;
      if (diff > 0) { $('bdg').textContent = diff; $('bdg').classList.remove('hidden'); }
    }
    if (curTab === 'chat') { seenUid = d.latestUid || seenUid; $('bdg').classList.add('hidden'); }
  }

  /* --- Panel Administrador Remoto ------------------------------------ */
  function populateAdminTargets(d) {
    const sel = $('admTarget');
    const prev = sel.value || '0';
    let opts = `<option value="0">Este nodo — ${esc(d.name)} (#${d.id})</option>`;
    d.nodes.forEach(n => {
      opts += `<option value="${n.id}">${esc(n.name)} (#${n.id}) — ${n.direct ? 'Directo' : n.hops + ' saltos'}</option>`;
    });
    opts += `<option value="255">Toda la red (Broadcast a todos los nodos)</option>`;
    sel.innerHTML = opts;
    if ([...sel.options].some(o => o.value === prev)) sel.value = prev;
  }

  function populateAdminForm() {
    if (!lastData) return;
    const tVal = $('admTarget').value || '0';
    adminLoadedTarget = tVal;
    const isBcast = (tVal === '255');
    $('admNewId').disabled = isBcast;
    $('admName').disabled  = isBcast;

    let src = lastData;
    if (tVal !== '0' && !isBcast) {
      const found = lastData.nodes.find(x => String(x.id) === tVal);
      if (found) src = found;
    }

    $('admNewId').value    = isBcast ? '' : src.id;
    $('admName').value     = isBcast ? '' : src.name;
    $('polRx').checked     = (src.policy & POL_RX) !== 0;
    $('polTx').checked     = (src.policy & POL_TX) !== 0;
    $('polRelay').checked  = (src.policy & POL_RELAY) !== 0;
    $('polTel').checked    = (src.policy & POL_TEL) !== 0;
    $('polSim').checked    = (src.policy & POL_SIM) !== 0;
    $('polAlways').checked = (src.policy & POL_ALWAYS) !== 0;
    $('admStart').value    = minToTime(src.schedStart ?? 420);
    $('admEnd').value      = minToTime(src.schedEnd ?? 1140);
    $('schedBox').classList.toggle('hidden', $('polAlways').checked);
    $('secReqLogin').checked = !!lastData.requireLogin;
  }

  $('admTarget').onchange = () => populateAdminForm();
  $('polAlways').onchange = () => $('schedBox').classList.toggle('hidden', $('polAlways').checked);

  $('btnApplyNode').onclick = async () => {
    const tVal = $('admTarget').value;
    let pol = 0;
    if ($('polRx').checked)     pol |= POL_RX;
    if ($('polTx').checked)     pol |= POL_TX;
    if ($('polRelay').checked)  pol |= POL_RELAY;
    if ($('polTel').checked)    pol |= POL_TEL;
    if ($('polAlways').checked) pol |= POL_ALWAYS;
    if ($('polSim').checked)    pol |= POL_SIM;

    const params = {
      targetId: tVal,
      policy: String(pol),
      schedStart: String(timeToMin($('admStart').value)),
      schedEnd: String(timeToMin($('admEnd').value))
    };
    if (tVal !== '255') {
      if ($('admNewId').value) params.newId = $('admNewId').value;
      if ($('admName').value.trim()) params.name = $('admName').value.trim().slice(0, 15);
    }
    $('btnApplyNode').disabled = true;
    const r = await apiPost('/api/admin/node', params);
    $('btnApplyNode').disabled = false;
    if (r.ok) {
      showAdmFeedback('Comando administrativo enviado por la malla (QoS Critico).');
      setTimeout(poll, 700);
    } else {
      showAdmFeedback(r.error || 'Error al aplicar cambios.', true);
    }
  };

  $('btnRebootNode').onclick = async () => {
    const tVal = $('admTarget').value;
    if (!confirm('¿Reiniciar remotamente el nodo seleccionado?')) return;
    const r = await apiPost('/api/admin/node', { targetId: tVal, reboot: '1' });
    showAdmFeedback(r.ok ? 'Orden de reinicio enviada.' : (r.error || 'Error'), !r.ok);
  };

  $('btnSyncTime').onclick = async () => {
    const ep = Math.floor(Date.now() / 1000);
    const tz = -new Date().getTimezoneOffset();
    const r = await apiPost('/api/time', { epoch: ep, tz });
    showAdmFeedback(r.ok ? 'Hora sincronizada y difundida a toda la malla.' : 'Error al sincronizar hora.', !r.ok);
  };

  $('btnSaveAuth').onclick = async () => {
    const params = { requireLogin: $('secReqLogin').checked ? '1' : '0' };
    if ($('secAdminPass').value.length >= 4) params.adminPass = $('secAdminPass').value;
    if ($('secUserPass').value.length >= 4)  params.viewerPass = $('secUserPass').value;
    const r = await apiPost('/api/admin/auth', params);
    $('secAdminPass').value = '';
    $('secUserPass').value = '';
    showAdmFeedback(r.ok ? 'Configuracion de seguridad guardada en NVS.' : (r.error || 'Error'), !r.ok);
  };

  /* --- Polling principal --------------------------------------------- */
  async function poll() {
    try {
      const d = await apiGet('/api/state');
      lastData = d;
      $('nm').textContent = d.name;
      $('idLbl').textContent = `ID #${d.id} · ${d.mac.slice(-5)}`;
      $('radPill').textContent = `${d.radio} · Ch ${d.ch}`;
      $('upLbl').textContent = `Activo: ${fmtUp(d.up)}` + (d.hasTime ? ' · Reloj OK' : ' · Sin reloj');

      const inMesh = d.qos.direct > 0 || d.qos.total > 0;
      $('stPill').className = 'pill ' + (inMesh ? 'on' : 'wait');
      $('stTxt').textContent = inMesh ? `EN MALLA · ${d.qos.total} nodo(s)` : 'BUSCANDO NODOS';

      $('kpis').innerHTML =
        kpi(d.qos.total + 1, 'Nodos en Red', `${d.qos.direct} vecino(s) directo(s)`) +
        kpi(d.qos.avgRssi > -120 ? d.qos.avgRssi + ' dBm' : '--', 'Senal Media', d.qos.avgRssi > -120 ? rssiPct(d.qos.avgRssi) + '% calidad' : 'Sin vecinos') +
        kpi(d.qos.pdr + '%', 'PDR Radio', `${d.qos.relayed} reenviados`) +
        kpi((d.heap / 1024 | 0) + ' KB', 'RAM Libre', `Flash ${(d.freeFs / 1024 | 0)} KB`);

      renderSensors(d);
      renderNodes(d);
      renderTopo(d);
      renderQos(d);
      renderChat(d);

      if (userRole === 'admin') {
        populateAdminTargets(d);
        if (adminLoadedTarget === null) populateAdminForm();
      }
    } catch (e) {
      $('stPill').className = 'pill wait';
      $('stTxt').textContent = 'Sin conexion con el nodo';
    }
  }

  /* --- Acciones Chat / Ping / CSV / QR ------------------------------- */
  $('txt').addEventListener('input', () => { $('cnt').textContent = (159 - $('txt').value.length) + ' restantes'; });

  async function sendChat(sos) {
    const t = $('txt').value.trim();
    if (!t && !sos) return;
    $('btnSend').disabled = $('btnSos').disabled = true;
    const r = await apiPost('/api/msg', { t: t || 'ALERTA SOS DE EMERGENCIA', sos: sos ? '1' : '0' });
    $('btnSend').disabled = $('btnSos').disabled = false;
    if (r.error) { alert(r.error); return; }
    $('txt').value = '';
    $('cnt').textContent = '159 restantes';
    await poll();
    $('msgs').scrollTop = $('msgs').scrollHeight;
  }
  $('btnSend').onclick = () => sendChat(false);
  $('btnSos').onclick  = () => sendChat(true);
  $('txt').addEventListener('keydown', e => { if (e.key === 'Enter') sendChat(false); });

  $('btnPing').onclick = async () => {
    $('btnPing').disabled = true;
    $('btnPing').textContent = 'Enviando...';
    $('pingArea').innerHTML = '<div class="empty">Esperando respuestas PONG de toda la malla...</div>';
    await apiPost('/api/ping', {}).catch(() => {});
    setTimeout(async () => { await poll(); $('btnPing').disabled = false; $('btnPing').textContent = 'Lanzar Ping'; }, 900);
  };

  $('btnCsv').onclick = () => {
    if (simMode) { alert('En modo simulador no hay flash fisica; conecta un ESP32-S3 para descargar su CSV real.'); return; }
    window.open(baseUrl + '/api/csv?token=' + encodeURIComponent(token), '_blank');
  };

  /* --- Modal Guia iPhone & Generador QR (Wi-Fi + APK) ---------------- */
  function getApkUrl() {
    if (location.hostname.endsWith('.github.io')) {
      const user = location.hostname.replace('.github.io', '');
      const repo = location.pathname.split('/').filter(Boolean)[0] || 'Semilla-Mesh';
      return `https://github.com/${user}/${repo}/releases/latest/download/Semilla-App.apk`;
    }
    return GITHUB_REPO_DEFAULT + '/releases/latest/download/Semilla-App.apk';
  }

  function setQrImage(payload, caption) {
    $('qrImg').src = 'https://api.qrserver.com/v1/create-qr-code/?size=220x220&data=' + encodeURIComponent(payload);
    $('qrCaption').textContent = caption;
  }

  function showWifiQr() {
    const ssid = ($('qrSsidInp').value.trim() || 'Semilla-1');
    const wifiPayload = `WIFI:T:WPA;S:${ssid};P:landivar2026;;`;
    setQrImage(wifiPayload, `QR Wi-Fi directo para iPhone/Android (${ssid})`);
  }

  function showApkQr() {
    const apkUrl = getApkUrl();
    setQrImage(apkUrl, 'QR de descarga directa: Semilla-App.apk (Android con Auto-WiFi)');
  }

  function openQrModal() {
    $('qrOnlineBox').classList.toggle('hidden', IS_LOCAL_ESP);
    if (!IS_LOCAL_ESP) {
      $('apkLink').href = getApkUrl();
      $('webLink').href = location.href.split('#')[0];
      if (lastData && lastData.id) $('qrSsidInp').value = `Semilla-${lastData.id}`;
      showWifiQr();
    }
    $('qrModal').classList.remove('hidden');
  }
  $('btnGenWifiQr').onclick = showWifiQr;
  $('btnGenApkQr').onclick  = showApkQr;
  $('btnQr').onclick = openQrModal;
  $('btnOpenQrLogin').onclick = openQrModal;
  $('btnCloseQr').onclick = () => $('qrModal').classList.add('hidden');
})();
