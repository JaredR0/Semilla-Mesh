/* =====================================================================
 *  app.js — Semilla Mesh v3.3
 *  - Pre-Login: Instalar RF + Sincronizacion de Red / SD Hub
 *  - Separacion de Roles: Carnet = solo Sensores + Chat (segun permisos)
 *                         Admin  = Metricas completas + Usuarios/Permisos
 *  - Transporte Dual: Bluetooth BLE + Wi-Fi Local (App Standalone iPhone)
 * ===================================================================== */
(() => {
  const $ = id => document.getElementById(id);

  const GITHUB_REPO_DEFAULT = 'https://github.com/JaredR0/Semilla-Mesh';
  const BLE_SVC = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
  const BLE_RX  = '6e400002-b5a3-f393-e0a9-e50e24dcca9e';
  const BLE_TX  = '6e400003-b5a3-f393-e0a9-e50e24dcca9e';

  const POL_RX = 0x01, POL_TX = 0x02, POL_RELAY = 0x04,
        POL_TEL = 0x08, POL_ALWAYS = 0x10;

  // Permisos individuales por cuenta (espejo de packet.h)
  const UPERM_SENSORS  = 0x01;
  const UPERM_CHAT_GEN = 0x02;
  const UPERM_CHAT_TX  = 0x04;
  const UPERM_CHAT_DM  = 0x08;

  const IS_LOCAL_ESP   = (location.protocol === 'http:' && /^(192\.168\.|10\.|172\.)/.test(location.hostname));
  const HAS_NATIVE_BLE = !!(window.Capacitor && window.Capacitor.Plugins && window.Capacitor.Plugins.SemillaBle);
  const HAS_WEB_BLE    = !!(navigator.bluetooth && navigator.bluetooth.requestDevice);
  const IS_IOS         = /iPhone|iPad|iPod/i.test(navigator.userAgent);
  const IS_STANDALONE  = !!(window.navigator.standalone || window.matchMedia('(display-mode: standalone)').matches);
  const IS_MOBILE      = /iPhone|iPad|Android|Mobile/i.test(navigator.userAgent) || HAS_NATIVE_BLE;
  const IS_DESKTOP     = !IS_MOBILE;

  let baseUrl   = IS_LOCAL_ESP ? location.origin : (localStorage.getItem('semilla_host') || 'http://192.168.4.1');
  let token     = '';
  let userRole  = '';
  let myPerms   = 0x0F;
  let meCarnet  = '';
  let meName    = '';
  let chatMode  = 'all';
  let activeDm  = '';
  let desktopMonitorMode = false;
  let curTab    = 'dash';
  let selNode   = 'local';
  let lastData  = null;
  let seenUid   = 0;
  let pollTimer = null;

  // Site-Survey (compartido entre Pre-Login 'pre' y Admin 'adm')
  let instTimer   = null;
  let instRunning = false;
  let instContext = 'pre'; // 'pre' | 'adm'
  let audioGuide  = false;
  let audioCtx    = null;
  let lastInstReport = null;

  let adminLoadedTarget = null;
  let rfEnv = localStorage.getItem('semilla_rf_env') || 'indoor'; // 'indoor' (n=3.1) | 'open' (n=2.2)
  let deployLog = JSON.parse(localStorage.getItem('semilla_deploy_log') || '[]');

  /* --- Puente Bluetooth BLE ------------------------------------------ */
  let bleConnected  = false;
  let bleDevName    = '';
  let webBleDevice  = null;
  let webBleRxChar  = null;
  let webBleBuf     = '';
  let bleReqCounter = 1;
  const blePending  = new Map();

  function handleBleLine(line) {
    if (!line || !line.startsWith('RES|')) return;
    const p1 = line.indexOf('|', 4);
    const p2 = p1 > 0 ? line.indexOf('|', p1 + 1) : -1;
    if (p1 < 0 || p2 < 0) return;
    const reqId = line.slice(4, p1);
    const code  = Number(line.slice(p1 + 1, p2));
    const jsonS = line.slice(p2 + 1);
    const entry = blePending.get(reqId);
    if (!entry) return;
    clearTimeout(entry.timer);
    blePending.delete(reqId);
    try {
      entry.resolve({ code, data: JSON.parse(jsonS) });
    } catch (e) {
      entry.resolve({ code, data: { error: 'JSON BLE invalido' } });
    }
  }

  if (HAS_NATIVE_BLE) {
    window.Capacitor.Plugins.SemillaBle.addListener('bleLine', ev => handleBleLine(ev.line));
    window.Capacitor.Plugins.SemillaBle.addListener('bleDisconnected', () => {
      bleConnected = false;
      updateBleBanner();
    });
  }

  async function bleRpc(path, params = {}) {
    const reqId = String(bleReqCounter++);
    const body  = new URLSearchParams(params).toString();
    const wire  = `REQ|${reqId}|${path}|${token || ''}|${body}\n`;

    const promise = new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        blePending.delete(reqId);
        reject(new Error('Tiempo de espera BLE agotado'));
      }, 6500);
      blePending.set(reqId, { resolve, reject, timer });
    });

    if (HAS_NATIVE_BLE) {
      await window.Capacitor.Plugins.SemillaBle.write({ data: wire });
    } else if (webBleRxChar) {
      const enc = new TextEncoder().encode(wire);
      for (let off = 0; off < enc.length; off += 180) {
        const chunk = enc.slice(off, off + 180);
        if (webBleRxChar.writeValueWithoutResponse) await webBleRxChar.writeValueWithoutResponse(chunk);
        else await webBleRxChar.writeValue(chunk);
      }
    } else {
      throw new Error('BLE no conectado');
    }

    const res = await promise;
    if (res.code === 401 && path !== '/api/login' && path !== '/api/register') {
      doLogout((res.data && res.data.error) || 'Sesion expirada.');
      throw new Error('401');
    }
    return res.data;
  }

  function probePreLoginRadioInfo() {
    apiGet('/api/info').then(info => {
      if (!info) return;
      const loraOk = !!info.loraOk;
      if (bleConnected) {
        $('bleBadge').textContent = loraOk ? 'BLE + LoRa 915' : 'BLE Activo';
        $('bleDesc').textContent  = loraOk
          ? `Radio activo: ${info.radio || 'ESP-NOW + LoRa 915MHz'}. Tu Wi-Fi e internet siguen activos.`
          : `Radio activo: ${info.radio || 'ESP-NOW 2.4G'}. Puedes Instalar/Sincronizar o iniciar sesion abajo.`;
      } else if (IS_LOCAL_ESP) {
        $('localBadge').innerHTML = loraOk
          ? '<b>Enlace Wi-Fi Local activo · Radio LoRa 915 MHz OK (100% sin internet).</b>'
          : '<b>Enlace Wi-Fi Local activo con el ESP32-S3 (100% sin internet).</b>';
      }
    }).catch(() => {});
  }

  function updateBleBanner() {
    const card = $('bleConnCard');
    if (bleConnected) {
      card.classList.add('ok');
      $('bleTitle').textContent = `Bluetooth enlazado a ${bleDevName}`;
      $('bleBadge').textContent = 'BLE Activo';
      $('bleBadge').className   = 'pill on';
      $('bleDesc').textContent  = 'Listo: tu Wi-Fi e internet siguen activos. Puedes Instalar/Sincronizar o iniciar sesion abajo.';
      $('btnBleConnect').textContent = 'Conectado por Bluetooth';
    } else {
      card.classList.remove('ok');
      $('bleTitle').textContent = 'Conexion directa por Bluetooth (BLE)';
      $('bleBadge').textContent = 'Sin cambiar Wi-Fi';
      $('bleBadge').className   = 'pill ble';
      $('btnBleConnect').textContent = 'Conectar por Bluetooth (BLE)';
    }
  }

  $('btnBleConnect').onclick = async () => {
    showAuthErr('');
    if (!HAS_NATIVE_BLE && !HAS_WEB_BLE) {
      $('bleSafariHint').classList.remove('hidden');
      showAuthErr('Este navegador no soporta Web Bluetooth. En iPhone usa Bluefy para BLE, o agregala a pantalla de inicio desde http://192.168.4.1.');
      return;
    }
    $('btnBleConnect').disabled = true;
    $('btnBleConnect').textContent = 'Buscando nodo Semilla por Bluetooth...';
    try {
      if (HAS_NATIVE_BLE) {
        const res = await window.Capacitor.Plugins.SemillaBle.connect({});
        if (res && res.connected) {
          bleConnected = true;
          bleDevName   = res.name || 'Semilla-BLE';
        } else {
          showAuthErr((res && res.message) || 'No se encontro ningun nodo Semilla cerca por Bluetooth.');
        }
      } else {
        webBleDevice = await navigator.bluetooth.requestDevice({
          filters: [{ services: [BLE_SVC] }, { namePrefix: 'Semilla-' }],
          optionalServices: [BLE_SVC]
        });
        webBleDevice.addEventListener('gattserverdisconnected', () => {
          bleConnected = false;
          updateBleBanner();
        });
        const server = await webBleDevice.gatt.connect();
        const svc    = await server.getPrimaryService(BLE_SVC);
        webBleRxChar = await svc.getCharacteristic(BLE_RX);
        const txChar = await svc.getCharacteristic(BLE_TX);
        await txChar.startNotifications();
        const dec = new TextDecoder();
        txChar.addEventListener('characteristicvaluechanged', ev => {
          webBleBuf += dec.decode(ev.target.value, { stream: true });
          let nl;
          while ((nl = webBleBuf.indexOf('\n')) >= 0) {
            const ln = webBleBuf.slice(0, nl);
            webBleBuf = webBleBuf.slice(nl + 1);
            handleBleLine(ln);
          }
        });
        bleConnected = true;
        bleDevName   = webBleDevice.name || 'Semilla-BLE';
      }
      updateBleBanner();
      if (bleConnected) probePreLoginRadioInfo();
    } catch (e) {
      showAuthErr('Conexion Bluetooth cancelada o no disponible.');
    }
    $('btnBleConnect').disabled = false;
    updateBleBanner();
  };

  /* --- Inicializacion segun entorno ---------------------------------- */
  if (IS_IOS && !IS_STANDALONE && !HAS_WEB_BLE && !localStorage.getItem('semilla_hide_ios_tip')) {
    $('iosInstallCard').classList.remove('hidden');
  }
  $('btnHideIosTip').onclick = () => {
    $('iosInstallCard').classList.add('hidden');
    localStorage.setItem('semilla_hide_ios_tip', '1');
  };

  if (IS_LOCAL_ESP) {
    $('localBadge').classList.remove('hidden');
    $('bleConnCard').classList.add('hidden');
    probePreLoginRadioInfo();
  } else if (!HAS_NATIVE_BLE && !HAS_WEB_BLE) {
    $('bleSafariHint').classList.remove('hidden');
  }
  if (IS_DESKTOP) {
    $('desktopBadge').classList.remove('hidden');
    $('segAdmin').classList.add('hidden');
    $('authSegTabs').classList.add('cols3');
    $('lblLoginCarnet').textContent = 'Carnet (max 7 digitos) o "usuario"';
    $('inpCarnet').removeAttribute('inputmode');
    $('inpCarnet').setAttribute('maxlength', '13');
  }

  /* --- Validaciones en tiempo real: Carnet (solo numeros <=7) y Nombre (solo letras) */
  const cleanDigits = v => String(v || '').replace(/\D/g, '').slice(0, 7);
  const cleanLetters = v => String(v || '').replace(/[^A-Za-z\u00C0-\u00FF ]/g, '').slice(0, 15);
  const isLettersOnly = v => /^[A-Za-z\u00C0-\u00FF ]{2,15}$/.test(v) && /[A-Za-z\u00C0-\u00FF]/.test(v);

  $('regCarnet').addEventListener('input', e => { e.target.value = cleanDigits(e.target.value); });
  $('regName').addEventListener('input',   e => { e.target.value = cleanLetters(e.target.value); });
  $('inpLoginName').addEventListener('input', e => { e.target.value = cleanLetters(e.target.value); });
  if (!IS_DESKTOP) {
    $('inpCarnet').addEventListener('input', e => { e.target.value = cleanDigits(e.target.value); });
  }
  if ('serviceWorker' in navigator && (location.protocol === 'https:' || location.hostname === 'localhost')) {
    navigator.serviceWorker.register('./sw.js').catch(() => {});
  }

  /* --- Tabs de Login (Carnet / Cuenta / Instalar / Admin) ------------ */
  function setAuthMode(m) {
    showAuthErr('');
    if (m !== 'inst' && instRunning && instContext === 'pre') stopInstallProbe();
    ['Login', 'Reg', 'Inst', 'Admin'].forEach(k => {
      const on = (k.toLowerCase() === m);
      $('seg' + k).classList.toggle('act', on);
      $('frm' + k).classList.toggle('hidden', !on);
    });
    if (m === 'inst') refreshPreSyncOnce();
  }
  $('segLogin').onclick = () => setAuthMode('login');
  $('segReg').onclick   = () => setAuthMode('reg');
  $('segInst').onclick  = () => setAuthMode('inst');
  $('segAdmin').onclick = () => setAuthMode('admin');

  /* --- Helpers API Unificados (BLE / HTTP Wi-Fi) --------------------- */
  async function apiGet(path) {
    if (bleConnected) return bleRpc(path, {});
    const res = await fetch(baseUrl + path, { headers: token ? { 'X-Auth-Token': token } : {} });
    if (res.status === 401) {
      const errObj = await res.json().catch(() => ({}));
      doLogout(errObj.error || 'Sesion expirada.');
      throw new Error('401');
    }
    return res.json();
  }

  async function apiPost(path, params) {
    if (bleConnected) return bleRpc(path, params);
    const body = new URLSearchParams(params).toString();
    const headers = { 'Content-Type': 'application/x-www-form-urlencoded' };
    if (token) headers['X-Auth-Token'] = token;
    const res = await fetch(baseUrl + path, { method: 'POST', headers, body });
    const data = await res.json().catch(() => ({ error: 'Error HTTP ' + res.status }));
    if (res.status === 401 && path !== '/api/login' && path !== '/api/register') {
      doLogout(data.error || 'Sesion expirada.');
    }
    if (!res.ok && !data.error) data.error = 'Error HTTP ' + res.status;
    return data;
  }

  function hasNodeLink() {
    return bleConnected || IS_LOCAL_ESP || location.protocol !== 'https:';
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

  /* --- Audio Guia Site-Survey ---------------------------------------- */
  function playGuideBeep(verdict) {
    if (!audioGuide) return;
    try {
      if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
      if (audioCtx.state === 'suspended') audioCtx.resume();
      const osc = audioCtx.createOscillator(), g = audioCtx.createGain();
      osc.type = verdict === 0 ? 'sawtooth' : 'sine';
      osc.frequency.value = verdict === 3 ? 980 : verdict === 2 ? 780 : verdict === 1 ? 460 : 210;
      const dur = verdict === 0 ? 0.22 : 0.08;
      g.gain.setValueAtTime(0.08, audioCtx.currentTime);
      g.gain.exponentialRampToValueAtTime(0.001, audioCtx.currentTime + dur);
      osc.connect(g); g.connect(audioCtx.destination);
      osc.start(); osc.stop(audioCtx.currentTime + dur);
    } catch (e) {}
  }

  /* --- Permisos y Separacion de Vistas (Usuario vs Admin) ------------ */
  function isAdminSession() {
    return (userRole === 'admin') && !desktopMonitorMode;
  }

  function applyRoleAndPermsUI() {
    const isAdm = isAdminSession();

    // Metricas de red, SD Hub, Nodos, Topologia, QoS e Instalar interno: SOLO ADMIN
    $('adminMetricsWrap').classList.toggle('hidden', !isAdm);
    $('idLbl').classList.toggle('hidden', !isAdm);
    $('tDashLbl').textContent = isAdm ? 'Inicio' : 'Sensores';

    $('tAdmin').classList.toggle('hidden', !isAdm);
    $('tInstall').classList.toggle('hidden', !isAdm);
    $('tNet').classList.toggle('hidden', !isAdm);

    const canSens    = isAdm || ((myPerms & UPERM_SENSORS) !== 0);
    const canChatGen = isAdm || ((myPerms & UPERM_CHAT_GEN) !== 0);
    const canChatDm  = isAdm || ((myPerms & UPERM_CHAT_DM) !== 0);
    const canAnyChat = !desktopMonitorMode && (canChatGen || canChatDm);

    $('tDash').classList.toggle('hidden', !isAdm && !canSens);
    $('tChat').classList.toggle('hidden', !canAnyChat);

    // Si el admin le quito acceso a la pestana actual, redirigir a una permitida
    if (curTab === 'chat' && !canAnyChat) setTab('dash');
    if (curTab === 'dash' && !isAdm && !canSens && canAnyChat) setTab('chat');
  }

  /* --- Entrada / Salida ---------------------------------------------- */
  async function enterApp(res) {
    stopInstallProbe();
    userRole = res.role || 'viewer';
    meCarnet = res.carnet || 'viewer';
    meName   = res.name   || meCarnet;
    myPerms  = (userRole === 'admin') ? 0x0F : (typeof res.perms === 'number' ? res.perms : 0x0F);
    desktopMonitorMode = !!res.desktopMonitor && !bleConnected;

    $('authScreen').classList.add('hidden');
    $('appScreen').classList.remove('hidden');
    $('bnav').classList.remove('hidden');

    const isAdm = isAdminSession();
    $('rolePill').classList.toggle('hidden', !isAdm && !desktopMonitorMode);
    if (desktopMonitorMode) {
      $('rolePill').textContent = 'Monitor PC';
      $('rolePill').className = 'pill info';
    } else if (isAdm) {
      $('rolePill').textContent = 'Admin';
      $('rolePill').className = 'pill adm';
    }

    $('linkPill').textContent = bleConnected ? 'BLE' : (IS_STANDALONE ? 'App Local' : 'Wi-Fi');
    $('linkPill').className   = 'pill ' + (bleConnected ? 'ble' : 'on');
    $('meLbl').textContent    = isAdm ? 'Administrador' : `${meName} (${meCarnet})`;

    applyRoleAndPermsUI();
    renderDeployLog();
    setTab('dash');

    const ep = Math.floor(Date.now() / 1000);
    const tz = -new Date().getTimezoneOffset();
    apiPost('/api/time', { epoch: ep, tz }).catch(() => {});

    await poll();
    if (pollTimer) clearInterval(pollTimer);
    pollTimer = setInterval(poll, bleConnected ? 3000 : 2500);
  }

  function stopInstallProbe() {
    if (instTimer) { clearInterval(instTimer); instTimer = null; }
    if (instRunning) {
      instRunning = false;
      apiPost('/api/install/stop', {}).catch(() => {});
    }
    ['btnInstToggle', 'preInstToggle'].forEach(id => {
      const b = $(id);
      if (!b) return;
      b.textContent = (id === 'preInstToggle') ? 'Medir RF' : 'Iniciar Medicion';
      b.classList.remove('sos');
      b.classList.add('pri');
    });
  }

  function doLogout(msg = '') {
    stopInstallProbe();
    if (pollTimer) { clearInterval(pollTimer); pollTimer = null; }
    if (token) apiPost('/api/logout', {}).catch(() => {});
    token = ''; userRole = ''; myPerms = 0x0F; lastData = null; adminLoadedTarget = null; activeDm = ''; chatMode = 'all';
    $('appScreen').classList.add('hidden');
    $('bnav').classList.add('hidden');
    $('authScreen').classList.remove('hidden');
    showAuthErr(msg);
  }

  async function runLogin(u, p, optName = '') {
    showAuthErr('');
    if (!hasNodeLink()) {
      showAuthErr('Primero conecta por Bluetooth (BLE) arriba, o conectate al Wi-Fi Semilla-X y abre http://192.168.4.1.');
      return;
    }
    try {
      const r = await apiPost('/api/login', { u, p, name: optName });
      if (r && r.ok && r.token) {
        token = r.token;
        await enterApp(r);
      } else {
        showAuthErr((r && r.error) || 'No se pudo iniciar sesion.');
      }
    } catch (e) {
      showAuthErr('Sin conexion con el nodo. Enlaza por Bluetooth BLE o Wi-Fi Semilla-X.');
    }
  }

  $('btnLogin').onclick = async () => {
    const u = $('inpCarnet').value.trim();
    const nm = $('inpLoginName').value.trim();
    if (!IS_DESKTOP && !/^\d{4,7}$/.test(u)) {
      showAuthErr('El carnet solo debe contener numeros (4 a 7 digitos).');
      return;
    }
    if (nm && !isLettersOnly(nm)) {
      showAuthErr('El nombre solo debe contener letras y espacios.');
      return;
    }
    $('btnLogin').disabled = true;
    await runLogin(u, $('inpPass').value, nm);
    $('btnLogin').disabled = false;
  };

  $('btnAdminLogin').onclick = async () => {
    $('btnAdminLogin').disabled = true;
    await runLogin($('admUser').value.trim(), $('admPass').value);
    $('btnAdminLogin').disabled = false;
  };

  $('btnRegister').onclick = async () => {
    showAuthErr('');
    if (!hasNodeLink()) {
      showAuthErr('Conecta primero por Bluetooth (BLE) arriba o entra por http://192.168.4.1.');
      return;
    }
    const c = cleanDigits($('regCarnet').value.trim());
    const n = cleanLetters($('regName').value.trim()).trim();
    const p = $('regPass').value;
    $('regCarnet').value = c;
    $('regName').value = n;
    if (!/^\d{4,7}$/.test(c)) {
      showAuthErr('El carnet solo permite numeros (entre 4 y 7 digitos).');
      return;
    }
    if (!isLettersOnly(n)) {
      showAuthErr('El nombre solo permite letras y espacios (sin numeros ni simbolos).');
      return;
    }
    if (p.length < 4) {
      showAuthErr('La contrasena debe tener al menos 4 caracteres.');
      return;
    }
    $('btnRegister').disabled = true;
    try {
      const r = await apiPost('/api/register', { carnet: c, name: n, p });
      if (r && r.ok && r.token) {
        token = r.token;
        await enterApp(r);
      } else {
        showAuthErr((r && r.error) || 'No se pudo crear la cuenta.');
      }
    } catch (e) {
      showAuthErr('Sin conexion con el nodo.');
    }
    $('btnRegister').disabled = false;
  };

  $('btnLogout').onclick = () => doLogout('');

  /* --- Bottom Navigation --------------------------------------------- */
  function setTab(t) {
    if (curTab === 'install' && t !== 'install') stopInstallProbe();
    curTab = t;
    const map = { dash: 'Dash', install: 'Install', net: 'Net', chat: 'Chat', admin: 'Admin' };
    Object.entries(map).forEach(([k, suf]) => {
      const on = (k === t);
      $('t' + suf).classList.toggle('act', on);
      $('v' + suf).classList.toggle('hidden', !on);
    });
    if (t === 'chat' && lastData) { seenUid = lastData.latestUid || seenUid; $('bdg').classList.add('hidden'); }
    if (t === 'admin' && lastData) { populateAdminForm(); renderAdminUsers(lastData); }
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

  /* --- Helpers Render ------------------------------------------------ */
  const esc = s => String(s || '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  const fmtUp = s => { const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sc = s % 60; return h ? `${h}h ${m}m` : `${m}m ${sc}s`; };
  const minToTime = m => `${String(Math.floor(m / 60)).padStart(2, '0')}:${String(m % 60).padStart(2, '0')}`;
  const timeToMin = s => { const [h, m] = (s || '07:00').split(':').map(Number); return (h || 0) * 60 + (m || 0); };
  const rssiPct = (r, isLora = false) => isLora
    ? (r <= -122 ? 0 : r >= -55 ? 100 : Math.round((r + 122) * 100 / 67))
    : (r <= -100 ? 0 : r >= -45 ? 100 : Math.round((r + 100) * 100 / 55));
  const kpi = (v, l, s = '') => `<div class="kpi"><div class="v">${v}</div><div class="l">${l}</div>${s ? `<div class="s">${s}</div>` : ''}</div>`;
  const initials = name => (name || '?').trim().split(/\s+/).slice(0, 2).map(w => w[0]).join('').toUpperCase();
  function vbatPct(mv) {
    if (!mv || mv < 2500) return null;
    const pts = [[4180,100],[4050,88],[3950,75],[3850,58],[3780,42],[3700,22],[3600,10],[3450,4],[3300,0]];
    if (mv >= pts[0][0]) return 100;
    if (mv <= pts[pts.length - 1][0]) return 0;
    for (let i = 0; i < pts.length - 1; i++) {
      const [v1, p1] = pts[i], [v2, p2] = pts[i + 1];
      if (mv <= v1 && mv >= v2) {
        return Math.round(p2 + ((mv - v2) * (p1 - p2)) / (v1 - v2));
      }
    }
    return 0;
  }

  // Estimacion de distancia entre nodos (Modelo Log-Distance Path Loss: d = 10^((P1m - RSSI)/(10*n)))
  function estMeters(rssi) {
    if (rssi === undefined || rssi === null || rssi <= -115) return '--';
    const tx1m = -40; // RSSI calibrado a 1 m (ESP32-S3 +19.5 dBm antena PCB)
    const n = (rfEnv === 'open') ? 2.2 : 3.1; // 2.2 campo abierto | 3.1 interiores/paredes
    const d = Math.pow(10, (tx1m - rssi) / (10 * n));
    if (d < 1) return '<1 m';
    if (d < 10) return `~${d.toFixed(1)} m`;
    return `~${Math.round(d)} m`;
  }

  function updateRfEnvBtn() {
    const b = $('btnRfEnv');
    if (b) b.textContent = (rfEnv === 'open') ? 'Entorno: Abierto' : 'Entorno: Paredes';
  }
  updateRfEnvBtn();
  $('btnRfEnv').onclick = () => {
    rfEnv = (rfEnv === 'open') ? 'indoor' : 'open';
    localStorage.setItem('semilla_rf_env', rfEnv);
    updateRfEnvBtn();
    if (lastData && isAdminSession()) {
      renderNodes(lastData);
      renderTopo(lastData);
      renderQos(lastData);
    }
  };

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

  function policyChips(pol, schedStart, schedEnd) {
    const out = [];
    if (!(pol & POL_RX)) out.push('<span class="chip warn">Sin chat</span>');
    else if (!(pol & POL_TX)) out.push('<span class="chip warn">Solo lectura</span>');
    if (!(pol & POL_RELAY)) out.push('<span class="chip warn">No repetidor</span>');
    if (!(pol & POL_ALWAYS)) out.push(`<span class="chip warn">${minToTime(schedStart)}-${minToTime(schedEnd)}</span>`);
    return out.join('');
  }

  /* --- Render Estado LoRa 915 MHz (Top Pill + Banner Admin) ---------- */
  function renderLoraStatus(d, isAdm) {
    const l = d.lora || null;
    const pill = $('loraPill');
    const pillTxt = $('loraPillTxt');
    if (pill && pillTxt) {
      if (l && l.ok) {
        pill.className = 'pill on';
        pillTxt.textContent = (l.rx > 0) ? `LoRa 915 · RX ${l.rx}` : 'LoRa 915 OK';
      } else if (isAdm) {
        pill.className = 'pill info';
        pillTxt.textContent = 'Solo 2.4G';
      } else {
        pill.classList.add('hidden');
      }
    }
    const bn = $('loraBanner');
    if (!isAdm || !bn) return;
    if (l && l.ok) {
      bn.classList.remove('off');
      $('loraTitle').textContent = 'Radio Hibrido: ESP-NOW + LoRa 915 MHz (SX1276)';
      if (l.rx > 0) {
        const snrStr = (l.snr >= 0 ? '+' : '') + l.snr + ' dB';
        const ageStr = (l.age >= 0) ? ` · hace ${l.age}s` : '';
        $('loraSub').textContent = `TX: ${l.tx} · RX: ${l.rx} · RSSI: ${l.rssi} dBm · SNR: ${snrStr}${ageStr}`;
      } else {
        $('loraSub').textContent = `TX: ${l.tx} · RX: 0 · Escuchando en 915.0 MHz (SF7 BW125 +17 dBm)`;
      }
      $('loraBadge').textContent = (l.rx > 0) ? 'LoRa ENLAZADO' : '915 MHz OK';
      $('loraBadge').className   = 'pill on';
    } else {
      bn.classList.add('off');
      const verHex = l ? ('0x' + Number(l.ver || 0).toString(16).toUpperCase().padStart(2, '0')) : '0x00';
      $('loraTitle').textContent = 'Radio LoRa 915 MHz no detectado';
      $('loraSub').textContent   = `Operando en ESP-NOW 2.4 GHz (RegVersion=${verHex})`;
      $('loraBadge').textContent = 'Solo 2.4G';
      $('loraBadge').className   = 'pill info';
    }
  }

  /* --- Render SD Hub Banner (SOLO ADMIN) ----------------------------- */
  function renderSdBanner(d) {
    const s = d.sdHub || {};
    const bn = $('sdBanner');
    if (s.localSd) {
      bn.classList.remove('off');
      const gb = (s.totalMB / 1024).toFixed(1);
      const pct = s.totalMB > 0 ? Math.max(4, Math.min(100, Math.round((s.usedMB * 100) / s.totalMB))) : 4;
      $('sdTitle').textContent = `Servidor MicroSD en este Nodo (#${d.id})`;
      $('sdSub').textContent   = `${gb} GB FAT32 · ${s.users} cuenta(s) · ${s.savedMsgs} msg(s) respaldados`;
      $('sdPill').textContent  = 'SD Hub OK';
      $('sdPill').className    = 'pill on';
      $('sdBar').style.width   = pct + '%';
    } else if (s.hubId > 0) {
      bn.classList.remove('off');
      $('sdTitle').textContent = `Servidor MicroSD Online en Nodo #${s.hubId}`;
      $('sdSub').textContent   = `${s.users} cuenta(s) sincronizadas · ${s.savedMsgs} msg(s) en respaldo`;
      $('sdPill').textContent  = `Hub #${s.hubId}`;
      $('sdPill').className    = 'pill on';
      $('sdBar').style.width   = '100%';
    } else {
      bn.classList.add('off');
      $('sdTitle').textContent = 'Respaldo Local en Flash (Sin SD Hub)';
      $('sdSub').textContent   = `${s.users} cuenta(s) · Inserta una MicroSD en 1 ESP32-S3 para respaldo masivo`;
      $('sdPill').textContent  = 'Flash';
      $('sdPill').className    = 'pill info';
      $('sdBar').style.width   = '12%';
    }
  }

  /* --- Quick Actions (SOLO ADMIN) ------------------------------------ */
  $('qaSync').onclick = async () => {
    const lbl = $('qaSync').querySelector('span:last-child');
    lbl.textContent = 'Sync...';
    await apiPost('/api/sync', {}).catch(() => {});
    setTimeout(async () => { await poll(); lbl.textContent = 'Sync SD'; }, 900);
  };
  $('qaPing').onclick = async () => { setTab('net'); $('btnPing').click(); };
  $('qaCsv').onclick = () => {
    if (bleConnected) {
      alert('Para descargar el archivo CSV completo conectate por Wi-Fi Local (http://192.168.4.1) o lee la MicroSD.');
      return;
    }
    window.open(baseUrl + '/api/csv?token=' + encodeURIComponent(token), '_blank');
  };
  $('qaQr').onclick = () => openQr();

  /* --- Render Sensores ----------------------------------------------- */
  function renderSensors(d) {
    const isAdm = isAdminSession();
    if (!isAdm && !(myPerms & UPERM_SENSORS)) {
      $('nodePills').innerHTML = '';
      $('sensArea').innerHTML = '<div class="empty">El Administrador deshabilito el acceso al monitor de sensores para tu cuenta.</div>';
      $('sparkBox').classList.add('hidden');
      return;
    }

    let pills = `<button class="nsel ${selNode === 'local' ? 'act' : ''}" onclick="window._pickNode('local')">${esc(d.name)}</button>`;
    d.nodes.forEach(n => {
      pills += `<button class="nsel ${selNode === n.id ? 'act' : ''}" onclick="window._pickNode(${n.id})">${esc(n.name)}</button>`;
    });
    $('nodePills').innerHTML = pills;

    let tel = d.local, hist = d.localHist || [], label = d.name;
    if (selNode !== 'local') {
      const fn = d.nodes.find(x => x.id === selNode);
      if (fn) { tel = fn.tel; hist = fn.hist || []; label = fn.name; }
      else selNode = 'local';
    }

    const f = tel.flags || 0, cards = [];
    const hasTemp = !!(f & 1) && (tel.temp !== 0 || (tel.hum === 0 && tel.pres === 0));
    if (f & 1) {
      if (hasTemp) cards.push(sCard('Temperatura', tel.temp.toFixed(1), '&deg;C', (tel.temp / 50) * 100, '#38bdf8', 'I2C'));
      if (tel.hum > 0) cards.push(sCard('Humedad', tel.hum.toFixed(1), '%', tel.hum, '#22d3ee'));
      if (tel.pres > 0) cards.push(sCard('Presion', tel.pres.toFixed(1), 'hPa', ((tel.pres - 700) / 400) * 100, '#818cf8'));
    }
    if (f & 8) {
      const vc = (tel.vrms >= 110 && tel.vrms <= 127) ? '#10b981' : '#f59e0b';
      cards.push(sCard('Voltaje AC', tel.vrms.toFixed(1), 'Vrms', (tel.vrms / 150) * 100, vc, '60 Hz'));
      cards.push(sCard('Corriente AC', tel.irms.toFixed(2), 'Arms', (tel.irms / 5) * 100, '#f59e0b'));
    }
    if (f & 4) cards.push(sCard('PM2.5', tel.pm25, '&mu;g/m&sup3;', (tel.pm25 / 100) * 100, tel.pm25 < 25 ? '#10b981' : '#f59e0b', 'PM10: ' + tel.pm10));
    if (f & 2) cards.push(sCard('Vibracion', tel.vib, 'mg', (tel.vib / 100) * 100, '#a855f7'));
    if (f & 16) cards.push(sCard('pH Agua', tel.ph.toFixed(2), 'pH', (tel.ph / 14) * 100, '#10b981'));
    if (f & 32) cards.push(sCard('Indice UV', tel.uv.toFixed(1), 'mW/cm&sup2;', (tel.uv / 11) * 100, '#f97316'));
    if (tel.mq > 0) cards.push(sCard('Gases MQ135', tel.mq, 'mV', (tel.mq / 2500) * 100, '#eab308'));
    if (tel.vbat > 0) {
      const bp = vbatPct(tel.vbat);
      const bCol = bp >= 35 ? '#10b981' : bp >= 15 ? '#f59e0b' : '#ef4444';
      cards.push(sCard('Bateria LiPo', bp !== null ? bp : '--', '%', bp || 0, bCol, (tel.vbat / 1000).toFixed(2) + ' V'));
    }

    if (!cards.length) {
      $('sensArea').innerHTML = `<div class="empty"><b>${esc(label)}</b> aun no tiene sensores conectados.</div>`;
      $('sparkBox').classList.add('hidden');
    } else {
      $('sensArea').innerHTML = `<div class="sgrid">${cards.join('')}</div>`;
      if (hasTemp && hist.length >= 2) {
        $('sparkBox').classList.remove('hidden');
        const mn = Math.min(...hist), mx = Math.max(...hist), sp = Math.max(0.5, mx - mn);
        $('sparkTitle').textContent = 'Tendencia Temperatura — ' + label;
        $('sparkRange').textContent = `${mn.toFixed(1)}°C – ${mx.toFixed(1)}°C`;
        const pts = hist.map((v, i) => `${((i / (hist.length - 1)) * 312 + 4).toFixed(1)},${(56 - ((v - mn) / sp) * 46).toFixed(1)}`).join(' ');
        $('sparkSvg').innerHTML = `<defs><linearGradient id="sg" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#10b981" stop-opacity="0.35"/><stop offset="100%" stop-color="#10b981" stop-opacity="0"/></linearGradient></defs><polygon points="4,60 ${pts} 316,60" fill="url(#sg)"/><polyline points="${pts}" fill="none" stroke="#10b981" stroke-width="2.2" stroke-linecap="round"/>`;
      } else $('sparkBox').classList.add('hidden');
    }
  }
  window._pickNode = id => { selNode = id; if (lastData) renderSensors(lastData); };

  function renderNodes(d) {
    $('nCnt').textContent = `${d.nodes.length + 1} en malla`;
    if (!d.nodes.length) {
      $('nodesGrid').innerHTML = `<div class="empty">Enciende otro ESP32-S3 y aparecera aqui automaticamente.</div>`;
      return;
    }
    $('nodesGrid').innerHTML = d.nodes.map(n => {
      const hopTxt = n.direct ? 'Directo' : `${n.hops} salto(s) via #${n.via}`;
      const distTxt = estMeters(n.rssi);
      const ch = [
        `<span class="chip hop">${hopTxt}</span>`,
        `<span class="chip"><b>${n.rssi}</b> dBm</span>`,
        `<span class="chip" style="color:#a7f3d0"><b>${distTxt}</b></span>`
      ];
      if (n.hasSd) ch.push('<span class="chip sd">Servidor SD</span>');
      if (n.vbat > 0) {
        const bp = vbatPct(n.vbat);
        const bc = bp >= 35 ? '#6ee7b7' : bp >= 15 ? '#fcd34d' : '#fda4af';
        ch.push(`<span class="chip" style="color:${bc}"><b>&#128267; ${bp}%</b> (${(n.vbat / 1000).toFixed(2)}V)</span>`);
      }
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

  /* --- Chat Global + Privados DM (Respetando Permisos por Usuario) --- */
  function setChatMode(mode) {
    const isAdm = isAdminSession();
    if (mode === 'dm' && !isAdm && !(myPerms & UPERM_CHAT_DM)) return;
    if (mode === 'all' && !isAdm && !(myPerms & UPERM_CHAT_GEN)) return;
    chatMode = mode;
    $('segChatAll').classList.toggle('act', mode === 'all');
    $('segChatDm').classList.toggle('act', mode === 'dm');
    if (mode === 'all') {
      activeDm = '';
    } else if (!activeDm && lastData && lastData.users) {
      const firstOther = lastData.users.find(u => u.carnet.toLowerCase() !== meCarnet.toLowerCase());
      if (firstOther) activeDm = firstOther.carnet;
    }
    if (lastData) renderChat(lastData);
  }
  $('segChatAll').onclick = () => setChatMode('all');
  $('segChatDm').onclick  = () => setChatMode('dm');

  window._pickDm = carnet => {
    const isAdm = isAdminSession();
    if (carnet && !isAdm && !(myPerms & UPERM_CHAT_DM)) return;
    if (!carnet && !isAdm && !(myPerms & UPERM_CHAT_GEN)) return;
    activeDm = carnet || '';
    chatMode = activeDm ? 'dm' : 'all';
    $('segChatAll').classList.toggle('act', chatMode === 'all');
    $('segChatDm').classList.toggle('act', chatMode === 'dm');
    if (lastData) renderChat(lastData);
  };

  function renderChat(d) {
    const isAdm      = isAdminSession();
    const allowGen   = isAdm || ((myPerms & UPERM_CHAT_GEN) !== 0);
    const allowDm    = isAdm || ((myPerms & UPERM_CHAT_DM) !== 0);
    const allowUserTx= isAdm || ((myPerms & UPERM_CHAT_TX) !== 0);
    const nodeCanRx  = (d.policy & POL_RX) !== 0;
    const nodeCanTx  = (d.policy & POL_TX) !== 0;

    // Ajustar modo activo si Admin quito permiso General o DM
    if (!allowDm && activeDm) { activeDm = ''; chatMode = 'all'; }
    if (!allowGen && allowDm && !activeDm) {
      chatMode = 'dm';
      const fo = (d.users || []).find(u => u.carnet.toLowerCase() !== meCarnet.toLowerCase());
      if (fo) activeDm = fo.carnet;
    }

    $('chatSegWrap').classList.toggle('hidden', !(allowGen && allowDm));
    $('segChatAll').classList.toggle('act', chatMode === 'all');
    $('segChatDm').classList.toggle('act', chatMode === 'dm');

    const blk = $('chatBlocked');
    if (!allowGen && !allowDm) {
      blk.textContent = 'Tu cuenta no tiene permiso de chat. Solo puedes ver Sensores.';
      blk.classList.remove('hidden'); $('chatBar').classList.add('hidden');
      $('dmStrip').innerHTML = ''; $('msgs').innerHTML = '';
      return;
    }
    if (!nodeCanRx && !nodeCanTx) {
      blk.textContent = 'Chat deshabilitado en este nodo por el Administrador.';
      blk.classList.remove('hidden'); $('chatBar').classList.add('hidden');
    } else if (!nodeCanTx || !allowUserTx) {
      blk.textContent = 'Modo SOLO LECTURA (sin permiso para enviar mensajes).';
      blk.classList.remove('hidden'); $('chatBar').classList.add('hidden');
    } else {
      blk.classList.add('hidden'); $('chatBar').classList.remove('hidden');
    }

    // Tira de contactos (solo si tiene DM habilitado)
    const users = (d.users || []).filter(u => u.carnet.toLowerCase() !== meCarnet.toLowerCase());
    if (allowDm) {
      $('dmStrip').classList.remove('hidden');
      let strip = allowGen ? `<div class="dmUser ${activeDm === '' ? 'act' : ''}" onclick="window._pickDm('')">
        <div class="avatar" style="background:linear-gradient(135deg,#10b981,#0ea5e9)">ALL</div>
        <div class="dn">General</div>
        <div class="dc">Malla</div>
      </div>` : '';
      users.forEach(u => {
        const on = (activeDm.toLowerCase() === u.carnet.toLowerCase());
        strip += `<div class="dmUser ${on ? 'act' : ''}" onclick="window._pickDm('${esc(u.carnet)}')">
          <div class="avatar">${esc(initials(u.name))}</div>
          <div class="dn">${esc(u.name)}</div>
          <div class="dc">#${esc(u.carnet)}</div>
        </div>`;
      });
      $('dmStrip').innerHTML = strip;
    } else {
      $('dmStrip').classList.add('hidden');
    }

    if (activeDm) {
      const targetU = users.find(x => x.carnet.toLowerCase() === activeDm.toLowerCase());
      $('chatRoomTitle').textContent = `DM · ${targetU ? targetU.name : activeDm}`;
      $('chatRoomSub').textContent   = `Carnet #${activeDm} · Conversacion privada`;
      $('txt').placeholder = `Mensaje privado para ${targetU ? targetU.name : activeDm}...`;
    } else {
      $('chatRoomTitle').textContent = 'Canal General';
      $('chatRoomSub').textContent   = 'Mensajeria comunitaria Semilla';
      $('txt').placeholder = 'Mensaje para toda la malla...';
    }

    const allCh = d.chat || [];
    const filtered = allCh.filter(m => {
      if (!activeDm) return !m.tc;
      return (m.fc.toLowerCase() === activeDm.toLowerCase() && m.tc.toLowerCase() === meCarnet.toLowerCase()) ||
             (m.fc.toLowerCase() === meCarnet.toLowerCase() && m.tc.toLowerCase() === activeDm.toLowerCase());
    });

    if (!filtered.length) {
      $('msgs').innerHTML = `<div class="empty">${activeDm ? 'Envia el primer mensaje privado a este carnet.' : (chatMode === 'dm' && !users.length ? 'Aun no hay otros carnets registrados en la malla.' : 'Sin mensajes generales todavia.')}</div>`;
    } else {
      const ordered = [...filtered].reverse();
      $('msgs').innerHTML = ordered.map(m => {
        const mio = (m.fc.toLowerCase() === meCarnet.toLowerCase());
        const cls = `msg${mio ? ' mio' : ''}${m.sos ? ' sos' : ''}`;
        let stHtml = '';
        if (mio) {
          if (m.st === 1) stHtml = '<span>&#9203; Enviando...</span>';
          else if (m.st === 2) stHtml = '<span class="st-m">&#10003; En malla</span>';
          else if (m.st === 3) stHtml = `<span class="st-ok">&#10003;&#10003; Entregado (${m.acks})</span>`;
          else if (m.st === 4) stHtml = '<span class="st-f">&#10007; Sin vecinos</span>';
        } else {
          stHtml = `<span>${m.sync ? 'Respaldo' : (m.hops === 0 ? 'Directo' : m.hops + ' salto(s)')}</span>`;
        }
        const delBtn = isAdm
          ? `<button class="btn sm" style="padding:2px 7px;font-size:10px;border-color:rgba(244,63,94,.45);color:#fda4af" onclick="window._delOneMsg(${m.uid}, '${esc(m.name)}')">&#128465;</button>`
          : '';
        return `<div class="${cls}">
          <div class="mh"><b>${m.sos ? '🚨 SOS · ' : ''}${esc(m.name)} (${esc(m.fc)})</b><span style="display:flex;align-items:center;gap:6px">${m.age}s ${delBtn}</span></div>
          <div class="mt">${esc(m.t)}</div>
          <div class="mf"><span>${m.tc ? 'DM Privado' : 'General'}</span>${stHtml}</div>
        </div>`;
      }).join('');
    }

    if (curTab !== 'chat' && d.latestUid > seenUid) {
      const diff = allCh.filter(x => x.uid > seenUid && x.fc.toLowerCase() !== meCarnet.toLowerCase()).length;
      if (diff > 0) { $('bdg').textContent = diff; $('bdg').classList.remove('hidden'); }
    }
    if (curTab === 'chat') { seenUid = d.latestUid || seenUid; $('bdg').classList.add('hidden'); }
  }

  /* --- Topologia & QoS (SOLO ADMIN) ---------------------------------- */
  function renderTopo(d) {
    const W = 600, H = 260, cx = W / 2, cy = H / 2, pos = {};
    pos[d.id] = { x: cx, y: cy, name: d.name, me: true, st: 'online', sd: d.sdHub && d.sdHub.localSd };
    const directs = d.nodes.filter(n => n.direct);
    const multis  = d.nodes.filter(n => !n.direct);
    directs.forEach((n, i) => {
      const a = (i / Math.max(1, directs.length)) * Math.PI * 2 - Math.PI / 2;
      pos[n.id] = { x: cx + Math.cos(a) * 145, y: cy + Math.sin(a) * 82, name: n.name, st: n.st, rssi: n.rssi, sd: n.hasSd };
    });
    multis.forEach((n, i) => {
      const a = (i / Math.max(1, multis.length)) * Math.PI * 2 - Math.PI / 4;
      pos[n.id] = { x: cx + Math.cos(a) * 240, y: cy + Math.sin(a) * 104, name: n.name, st: n.st, rssi: n.rssi, via: n.via, sd: n.hasSd };
    });

    let edges = '', drawn = new Set();
    const addEdge = (a, b, rssi, dashed) => {
      const key = a < b ? `${a}-${b}` : `${b}-${a}`;
      if (drawn.has(key) || !pos[a] || !pos[b]) return;
      drawn.add(key);
      const col = rssi > -65 ? '#10b981' : rssi > -80 ? '#f59e0b' : '#ef4444';
      const mx = (pos[a].x + pos[b].x) / 2, my = (pos[a].y + pos[b].y) / 2;
      edges += `<line x1="${pos[a].x}" y1="${pos[a].y}" x2="${pos[b].x}" y2="${pos[b].y}" stroke="${col}" stroke-width="${dashed ? 2 : 2.6}" ${dashed ? 'stroke-dasharray="5,4"' : ''} opacity="0.85"/>`;
      if (rssi > -120) {
        const lbl = `${rssi}dBm · ${estMeters(rssi)}`;
        edges += `<rect x="${mx - 40}" y="${my - 9}" width="80" height="16" rx="4" fill="#05080f" opacity="0.92"/>
          <text x="${mx}" y="${my + 3}" text-anchor="middle" fill="${col}" font-size="9.5" font-weight="700">${lbl}</text>`;
      }
    };
    d.nodes.forEach(n => {
      if (n.direct) addEdge(d.id, n.id, n.rssi, false);
      else if (pos[n.via]) addEdge(n.via, n.id, n.rssi, true);
      (n.links || []).forEach(l => { if (pos[l.to]) addEdge(n.id, l.to, l.r, false); });
    });

    let dots = '';
    Object.entries(pos).forEach(([id, p]) => {
      const col = p.me ? '#38bdf8' : p.sd ? '#10b981' : p.st === 'online' ? '#22c55e' : p.st === 'degraded' ? '#f59e0b' : '#ef4444';
      dots += `<g><circle cx="${p.x}" cy="${p.y}" r="${p.me ? 22 : 17}" fill="#0c1527" stroke="${col}" stroke-width="${p.me ? 3.2 : 2.4}"/>
        <text x="${p.x}" y="${p.y + 4}" text-anchor="middle" fill="#f1f5f9" font-size="11" font-weight="700">#${id}</text>
        <text x="${p.x}" y="${p.y + (p.me ? 35 : 30)}" text-anchor="middle" fill="#94a3b8" font-size="10">${esc(p.name)}${p.sd ? ' [SD]' : ''}</text></g>`;
    });
    $('topoSvg').innerHTML = edges + dots;
  }

  function renderQos(d) {
    const q = d.qos;
    $('qosGrid').innerHTML = `
      <div class="qbox q0"><div class="qt">QoS 0 · Critico</div><div class="qv">TX ${q.txCrit} / RX ${q.rxCrit}</div></div>
      <div class="qbox q1"><div class="qt">QoS 1 · Chat / DM</div><div class="qv">TX ${q.txHigh} / RX ${q.rxHigh}</div></div>
      <div class="qbox q2"><div class="qt">QoS 2 · Sensores</div><div class="qv">TX ${q.txNorm} / RX ${q.rxNorm}</div></div>`;
    $('qosKpis').innerHTML =
      kpi(q.pdr + '%', 'PDR Fisico', `${q.txOk} OK / ${q.txFail} Fail`) +
      kpi(q.crypto || 'AES-256-GCM', 'Cifrado Red', `${q.authFail || 0} rechazados`) +
      kpi(`${q.ackRx}/${q.ackTx}`, 'ACKs RX/TX', `${q.relayed} relays`) +
      kpi(d.pending, 'Buffer', `Replayed: ${q.rep}`);

    if (d.pings && d.pings.length) {
      $('pingArea').innerHTML = `<table class="tbl"><thead><tr><th>Nodo</th><th>RTT</th><th>Dist. est.</th><th>Senal</th></tr></thead><tbody>` +
        d.pings.map(p => `<tr><td><b>${esc(p.name)}</b> (#${p.id})</td><td><b>${p.rtt} ms</b></td><td><b>${estMeters(p.rssi)}</b></td><td>${p.rssi} dBm</td></tr>`).join('') +
        `</tbody></table>`;
    }
  }

  /* --- Site-Survey Instalacion RF (Pre-Login + Admin unificado) ------ */
  function renderInstallTarget(ctx, r) {
    const pre = (ctx === 'pre');
    const id = (p, a) => $(pre ? p : a);

    const verdicts = [
      { cls: 'v0', col: '#ef4444', title: 'SIN ENLACE / DEMASIADO LEJOS', adv: 'Acercate al ultimo nodo o agrega un repetidor intermedio.' },
      { cls: 'v1', col: '#f59e0b', title: 'ZONA LIMITE / INESTABLE', adv: 'Retrocede 3 a 10 metros hasta ver verde.' },
      { cls: 'v2', col: '#10b981', title: 'PUNTO OPTIMO PARA INSTALAR', adv: 'Enlace fiel y estable. Puedes fijar este nodo aqui.' },
      { cls: 'v3', col: '#38bdf8', title: 'SENAL EXCELENTE (MUY CERCA)', adv: 'Senal sobrada. Puedes alejarte mas para ganar cobertura.' }
    ];
    const v = verdicts[r.verdict] || verdicts[0];
    id('preInstBanner', 'instBanner').className = 'instBanner ' + v.cls;
    const sc = id('preInstScore', 'instScore'); sc.textContent = r.score + '%'; sc.style.color = v.col;
    const br = id('preInstBar', 'instBar'); br.style.width = r.score + '%'; br.style.background = v.col;
    const vd = id('preInstVerdict', 'instVerdict'); vd.textContent = v.title; vd.style.color = v.col;
    id('preInstAdvice', 'instAdvice').textContent = v.adv;

    const isLora = !!r.loraOk;
    const rssiSub = isLora
      ? (r.loraRx > 0 ? `LoRa 915 · SNR ${r.loraSnr >= 0 ? '+' : ''}${r.loraSnr} dB` : 'LoRa 915 MHz')
      : 'ESP-NOW 2.4 GHz';
    id('preInstKpis', 'instKpis').innerHTML =
      kpi(r.avgRssi > -125 ? r.avgRssi + ' dBm' : 'Sin senal', 'RSSI Medio', rssiSub) +
      kpi(r.pdrPct + '%', 'Fidelidad PDR', `${r.replies}/${r.samples}`) +
      kpi('±' + r.jitterDb + ' dB', 'Estabilidad') +
      kpi(r.replies ? r.avgRttMs + ' ms' : '--', 'Latencia RTT', esc(r.anchorName));

    const hist = r.hist || [];
    const scaleLbl = id('preRfScale', 'instRfScale');
    if (scaleLbl) {
      scaleLbl.textContent = isLora ? 'LoRa 915 · -82 / -103 / -114 dBm' : '2.4G · -62 / -76 / -85 dBm';
    }
    const minDb = isLora ? -126 : -105;
    const maxDb = isLora ? -45  : -40;
    const bTop  = isLora ? -82  : -62;
    const bMid  = isLora ? -103 : -76;
    const bLow  = isLora ? -114 : -85;
    const yOf = dbm => 102 - ((Math.max(minDb, Math.min(maxDb, dbm)) - minDb) / (maxDb - minDb)) * 92;
    const yTop = yOf(bTop).toFixed(1), yMid = yOf(bMid).toFixed(1), yLow = yOf(bLow).toFixed(1);
    let svg = `<rect x="0" y="0" width="360" height="${yTop}" fill="rgba(56,189,248,0.08)"/>
      <rect x="0" y="${yTop}" width="360" height="${yMid - yTop}" fill="rgba(16,185,129,0.1)"/>
      <rect x="0" y="${yMid}" width="360" height="${yLow - yMid}" fill="rgba(245,158,11,0.09)"/>
      <rect x="0" y="${yLow}" width="360" height="${110 - yLow}" fill="rgba(239,68,68,0.09)"/>
      <line x1="0" y1="${yTop}" x2="360" y2="${yTop}" stroke="#38bdf8" stroke-dasharray="4,4" opacity="0.6"/>
      <line x1="0" y1="${yMid}" x2="360" y2="${yMid}" stroke="#10b981" stroke-dasharray="4,4" opacity="0.7"/>
      <line x1="0" y1="${yLow}" x2="360" y2="${yLow}" stroke="#ef4444" stroke-dasharray="4,4" opacity="0.7"/>`;
    if (hist.length >= 2) {
      const pts = hist.map((val, i) => `${((i / (hist.length - 1)) * 344 + 8).toFixed(1)},${yOf(val).toFixed(1)}`).join(' ');
      svg += `<polyline points="${pts}" fill="none" stroke="${v.col}" stroke-width="2.6" stroke-linecap="round"/>`;
    }
    id('preRfSvg', 'rfSvg').innerHTML = svg;

    // Actualizar tarjeta de Auto-Sincronizacion Pre-Login (100% automatica al estabilizarse)
    if (pre) {
      const box = $('preSyncBox');
      const stable = (r.verdict >= 2) || (r.replies >= 3 && r.pdrPct >= 80);
      const synced = !!(r.synced || r.localSd || r.userCount > 0 || r.savedMsgs > 0);
      box.classList.toggle('ok', synced || stable);
      if (synced && stable) {
        $('preSyncPill').textContent  = '✔ Sincronizado';
        $('preSyncPill').className    = 'pill on';
        $('preSyncTitle').textContent = 'Sincronizado con la red';
        $('preSyncDesc').textContent  = `Punto estable (${estMeters(r.avgRssi)} de ${esc(r.anchorName)}) · ${r.nodeCount} nodo(s) · ${r.userCount} cuenta(s) listas. Ya puedes entrar con tu Carnet.`;
      } else if (synced) {
        $('preSyncPill').textContent  = '✔ Sincronizado';
        $('preSyncPill').className    = 'pill on';
        $('preSyncTitle').textContent = 'Sincronizado con la red';
        $('preSyncDesc').textContent  = `${r.nodeCount} nodo(s) en red · ${r.userCount} cuenta(s) sincronizadas. Ya puedes iniciar sesion.`;
      } else if (stable) {
        $('preSyncPill').textContent  = 'Sincronizando...';
        $('preSyncPill').className    = 'pill ble';
        $('preSyncTitle').textContent = 'Punto estable alcanzado';
        $('preSyncDesc').textContent  = `Enlace optimo (${estMeters(r.avgRssi)}). Descargando cuentas y respaldo automaticamente...`;
      } else {
        $('preSyncPill').textContent  = 'Esperando enlace';
        $('preSyncPill').className    = 'pill wait';
        $('preSyncTitle').textContent = 'Auto-Sincronizacion en espera';
        $('preSyncDesc').textContent  = 'Camina hasta ver zona verde (OPTIMO) para sincronizar automaticamente con la malla.';
      }
    }
  }

  async function pollInstall() {
    if (!instRunning) return;
    try {
      const r = await apiGet('/api/install');
      lastInstReport = r;
      renderInstallTarget(instContext, r);
      playGuideBeep(r.verdict);
    } catch (e) {}
  }

  async function refreshPreSyncOnce() {
    if (!hasNodeLink()) return;
    try {
      const r = await apiGet('/api/install');
      renderInstallTarget('pre', r);
    } catch (e) {}
  }

  async function toggleInstall(ctx) {
    if (instRunning) { stopInstallProbe(); return; }
    if (!hasNodeLink()) {
      showAuthErr('Conecta primero por Bluetooth (BLE) arriba o entra por Wi-Fi a http://192.168.4.1.');
      return;
    }
    showAuthErr('');
    instContext = ctx;
    instRunning = true;
    const btn = $(ctx === 'pre' ? 'preInstToggle' : 'btnInstToggle');
    btn.textContent = 'Detener';
    btn.classList.replace('pri', 'sos');
    await apiPost('/api/install/start', {}).catch(() => {});
    await pollInstall();
    instTimer = setInterval(pollInstall, bleConnected ? 950 : 750);
  }

  $('preInstToggle').onclick = () => toggleInstall('pre');
  $('btnInstToggle').onclick = () => toggleInstall('adm');

  function toggleAudio() {
    audioGuide = !audioGuide;
    ['preAudioGuide', 'btnAudioGuide'].forEach(id => {
      const b = $(id);
      if (!b) return;
      b.textContent = 'Audio: ' + (audioGuide ? 'ON' : 'OFF');
      b.classList.toggle('act', audioGuide);
    });
    if (audioGuide) playGuideBeep(2);
  }
  $('preAudioGuide').onclick = toggleAudio;
  $('btnAudioGuide').onclick = toggleAudio;

  $('btnPreGoLogin').onclick = () => setAuthMode('login');

  function renderDeployLog() {
    if (!deployLog.length) { $('instLogArea').innerHTML = '<div class="empty">Sin nodos fijados en esta sesion.</div>'; return; }
    $('instLogArea').innerHTML = `<table class="tbl"><thead><tr><th>Nodo</th><th>Ancla</th><th>RSSI</th><th>PDR</th></tr></thead><tbody>` +
      deployLog.map(x => `<tr><td><b>${esc(x.name)}</b> (#${x.id})</td><td>${esc(x.anchor)}</td><td>${x.rssi} dBm</td><td>${x.pdr}%</td></tr>`).join('') + `</tbody></table>`;
  }
  $('btnInstFixNode').onclick = async () => {
    const nid = $('instNewId').value, nm = $('instNewName').value.trim().slice(0, 15);
    if (!nid || !nm) return;
    const r = await apiPost('/api/admin/node', { targetId: '0', newId: nid, name: nm });
    if (r.ok) {
      const rep = lastInstReport || { avgRssi: -127, pdrPct: 100, anchorName: 'Base' };
      deployLog.unshift({ id: nid, name: nm, anchor: rep.anchorId ? `${rep.anchorName} (#${rep.anchorId})` : 'Base', rssi: rep.avgRssi > -125 ? rep.avgRssi : '--', pdr: rep.samples ? rep.pdrPct : 100 });
      localStorage.setItem('semilla_deploy_log', JSON.stringify(deployLog.slice(0, 20)));
      renderDeployLog();
      $('instSavedMsg').textContent = `Nodo #${nid} (${nm}) fijado en NVS.`;
      $('instSavedMsg').classList.remove('hidden');
      setTimeout(poll, 700);
    }
  };
  $('btnClearLog').onclick = () => { deployLog = []; localStorage.removeItem('semilla_deploy_log'); renderDeployLog(); };

  /* --- Gestion de Usuarios y Permisos (SOLO ADMIN) ------------------- */
  function renderAdminUsers(d) {
    const users = d.users || [];
    $('admUserCount').textContent = `${users.length} cuenta(s)`;
    if (!users.length) {
      $('admUsersList').innerHTML = '<div class="empty">Aun no hay cuentas de estudiantes registradas en la red.</div>';
      return;
    }
    const defs = [
      { bit: UPERM_SENSORS,  lbl: 'Sensores' },
      { bit: UPERM_CHAT_GEN, lbl: 'Chat General' },
      { bit: UPERM_CHAT_TX,  lbl: 'Enviar Msgs' },
      { bit: UPERM_CHAT_DM,  lbl: 'Privados DM' }
    ];
    $('admUsersList').innerHTML = users.map(u => {
      const p = (u.perms !== undefined) ? u.perms : 0x0F;
      const chips = defs.map(df => {
        const on = (p & df.bit) !== 0;
        const nextP = on ? (p & ~df.bit) : (p | df.bit);
        return `<button class="pChip ${on ? 'on' : ''}" onclick="window._setUserPerm('${esc(u.carnet)}', ${nextP})">
          <span>${df.lbl}</span><span class="pDot"></span>
        </button>`;
      }).join('');
      return `<div class="uCard">
        <div class="uHead">
          <div class="uInfo">
            <div class="uAv">${esc(initials(u.name))}</div>
            <div>
              <div style="font-weight:700;font-size:13.5px;color:#fff">${esc(u.name)}</div>
              <div style="font-size:11px;color:var(--dim)">Carnet #${esc(u.carnet)}</div>
            </div>
          </div>
          <div style="display:flex;gap:5px">
            <button class="btn sm" onclick="window._delUserMsgs('${esc(u.carnet)}', '${esc(u.name)}')">Borrar msgs</button>
            <button class="btn sm sos" onclick="window._delUser('${esc(u.carnet)}', '${esc(u.name)}')">Borrar</button>
          </div>
        </div>
        <div class="uPerms">${chips}</div>
      </div>`;
    }).join('');
  }

  function renderAdminChatMod(d) {
    const cnt = (d.sdHub && typeof d.sdHub.savedMsgs === 'number') ? d.sdHub.savedMsgs : (d.chat ? d.chat.length : 0);
    if ($('admMsgCount')) $('admMsgCount').textContent = `${cnt} msg(s)`;
    const sel = $('admDelMsgUser');
    if (!sel) return;
    const prev = sel.value;
    const map = new Map();
    (d.users || []).forEach(u => map.set(u.carnet.toLowerCase(), { carnet: u.carnet, name: u.name }));
    (d.chat || []).forEach(m => {
      if (m.fc && !map.has(m.fc.toLowerCase())) map.set(m.fc.toLowerCase(), { carnet: m.fc, name: m.name || m.fc });
    });
    if (!map.size) {
      sel.innerHTML = '<option value="">Sin remitentes</option>';
    } else {
      sel.innerHTML = [...map.values()].map(u => `<option value="${esc(u.carnet)}">${esc(u.name)} (#${esc(u.carnet)})</option>`).join('');
      if ([...sel.options].some(o => o.value === prev)) sel.value = prev;
    }
  }

  window._delOneMsg = async (uid, senderName) => {
    if (!confirm(`¿Eliminar este mensaje de ${senderName} en toda la red y MicroSD?`)) return;
    const r = await apiPost('/api/admin/chat', { action: 'one', uid: String(uid) });
    if (r && r.ok) {
      setTimeout(poll, 350);
    } else {
      alert((r && r.error) || 'No se pudo borrar el mensaje.');
    }
  };

  window._delUserMsgs = async (carnet, name) => {
    if (!confirm(`¿Borrar TODOS los mensajes enviados por ${name} (#${carnet}) en toda la red y MicroSD?`)) return;
    const r = await apiPost('/api/admin/chat', { action: 'user', carnet });
    if (r && r.ok) {
      showAdmFeedback(`Mensajes de ${name} (#${carnet}) eliminados en toda la red.`);
      setTimeout(poll, 400);
    } else {
      showAdmFeedback((r && r.error) || 'No se pudieron borrar los mensajes.', true);
    }
  };

  $('btnDelUserMsgs').onclick = () => {
    const sel = $('admDelMsgUser');
    if (!sel || !sel.value) return;
    const lbl = sel.options[sel.selectedIndex] ? sel.options[sel.selectedIndex].textContent : sel.value;
    window._delUserMsgs(sel.value, lbl.split(' (')[0]);
  };

  $('btnClearAllChat').onclick = async () => {
    if (!confirm('¿Reiniciar TODO el chat a 0 en toda la red y MicroSD? (Las cuentas y sensores NO se borran)')) return;
    const r = await apiPost('/api/admin/chat', { action: 'clear' });
    if (r && r.ok) {
      showAdmFeedback('Chat reiniciado a 0 en toda la red y MicroSD.');
      setTimeout(poll, 450);
    } else {
      showAdmFeedback((r && r.error) || 'No se pudo vaciar el chat.', true);
    }
  };

  window._setUserPerm = async (carnet, newPerms) => {
    const r = await apiPost('/api/admin/user', { carnet, perms: String(newPerms) });
    if (r && r.ok) {
      showAdmFeedback(`Permisos actualizados para #${carnet} en toda la red.`);
      await poll();
    } else {
      showAdmFeedback((r && r.error) || 'No se pudo actualizar permisos.', true);
    }
  };

  window._delUser = async (carnet, name) => {
    if (!confirm(`¿Eliminar permanentemente la cuenta de ${name} (#${carnet}) de toda la red y MicroSD?`)) return;
    const r = await apiPost('/api/admin/user', { carnet, delete: '1' });
    if (r && r.ok) {
      showAdmFeedback(`Cuenta #${carnet} eliminada de toda la red.`);
      await poll();
    } else {
      showAdmFeedback((r && r.error) || 'No se pudo borrar la cuenta.', true);
    }
  };

  /* --- Panel Administrador Remoto (Nodos) ---------------------------- */
  function populateAdminTargets(d) {
    const sel = $('admTarget'), prev = sel.value || '0';
    let opts = `<option value="0">Este nodo — ${esc(d.name)} (#${d.id})</option>`;
    d.nodes.forEach(n => { opts += `<option value="${n.id}">${esc(n.name)} (#${n.id})</option>`; });
    opts += `<option value="255">Toda la red (Broadcast)</option>`;
    sel.innerHTML = opts;
    if ([...sel.options].some(o => o.value === prev)) sel.value = prev;
  }

  function populateAdminForm() {
    if (!lastData) return;
    const tVal = $('admTarget').value || '0'; adminLoadedTarget = tVal;
    const isBcast = (tVal === '255');
    $('admNewId').disabled = isBcast; $('admName').disabled = isBcast;
    let src = lastData;
    if (tVal !== '0' && !isBcast) { const fn = lastData.nodes.find(x => String(x.id) === tVal); if (fn) src = fn; }
    $('admNewId').value = isBcast ? '' : src.id;
    $('admName').value  = isBcast ? '' : src.name;
    $('polRx').checked     = (src.policy & POL_RX) !== 0;
    $('polTx').checked     = (src.policy & POL_TX) !== 0;
    $('polRelay').checked  = (src.policy & POL_RELAY) !== 0;
    $('polTel').checked    = (src.policy & POL_TEL) !== 0;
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
    if ($('polRx').checked) pol |= POL_RX;
    if ($('polTx').checked) pol |= POL_TX;
    if ($('polRelay').checked) pol |= POL_RELAY;
    if ($('polTel').checked) pol |= POL_TEL;
    if ($('polAlways').checked) pol |= POL_ALWAYS;
    const params = { targetId: tVal, policy: String(pol), schedStart: String(timeToMin($('admStart').value)), schedEnd: String(timeToMin($('admEnd').value)) };
    if (tVal !== '255') {
      if ($('admNewId').value) params.newId = $('admNewId').value;
      if ($('admName').value.trim()) params.name = $('admName').value.trim().slice(0, 15);
    }
    const r = await apiPost('/api/admin/node', params);
    showAdmFeedback(r.ok ? 'Configuracion aplicada por la malla (QoS Critico).' : (r.error || 'Error'), !r.ok);
    if (r.ok) setTimeout(poll, 700);
  };
  $('btnRebootNode').onclick = async () => {
    if (!confirm('¿Reiniciar este nodo?')) return;
    const r = await apiPost('/api/admin/node', { targetId: $('admTarget').value, reboot: '1' });
    showAdmFeedback(r.ok ? 'Reinicio enviado.' : (r.error || 'Error'), !r.ok);
  };
  $('btnSyncTime').onclick = async () => {
    const r = await apiPost('/api/time', { epoch: Math.floor(Date.now() / 1000), tz: -new Date().getTimezoneOffset() });
    showAdmFeedback(r.ok ? 'Reloj sincronizado en toda la malla.' : 'Error', !r.ok);
  };
  $('btnSaveAuth').onclick = async () => {
    const p = { requireLogin: $('secReqLogin').checked ? '1' : '0' };
    if ($('secAdminPass').value.length >= 4) p.adminPass = $('secAdminPass').value;
    if ($('secUserPass').value.length >= 4)  p.viewerPass = $('secUserPass').value;
    const r = await apiPost('/api/admin/auth', p);
    $('secAdminPass').value = ''; $('secUserPass').value = '';
    showAdmFeedback(r.ok ? 'Seguridad guardada.' : (r.error || 'Error'), !r.ok);
  };

  $('btnOtaUpload').onclick = async () => {
    if (bleConnected) {
      showAdmFeedback('La actualizacion OTA protegida requiere conexion por Wi-Fi Local (http://192.168.4.1).', true);
      return;
    }
    const pass = $('otaPass').value;
    const file = $('otaFile').files && $('otaFile').files[0];
    if (!pass || !file) {
      showAdmFeedback('Ingresa tu contrasena Admin y selecciona el archivo .bin.', true);
      return;
    }
    $('btnOtaUpload').disabled = true;
    $('btnOtaUpload').textContent = 'Verificando y subiendo...';
    try {
      const fd = new FormData();
      fd.append('firmware', file, file.name);
      const res = await fetch(`${baseUrl}/api/admin/ota?pass=${encodeURIComponent(pass)}`, {
        method: 'POST',
        headers: token ? { 'X-Auth-Token': token } : {},
        body: fd
      });
      const r = await res.json().catch(() => ({ error: 'Error HTTP ' + res.status }));
      if (r.ok) {
        showAdmFeedback('Firmware actualizado con exito. El ESP32-S3 se esta reiniciando...');
        $('otaPass').value = ''; $('otaFile').value = '';
      } else {
        showAdmFeedback(r.error || 'Actualizacion rechazada.', true);
      }
    } catch (e) {
      showAdmFeedback('Error de red al subir el firmware.', true);
    }
    $('btnOtaUpload').disabled = false;
    $('btnOtaUpload').textContent = 'Subir Firmware Protegido';
  };

  /* --- Polling principal --------------------------------------------- */
  async function poll() {
    try {
      const d = await apiGet('/api/state');
      lastData = d;
      if (typeof d.myPerms === 'number') {
        myPerms = d.myPerms;
        applyRoleAndPermsUI();
      }

      const isAdm = isAdminSession();
      $('nm').textContent = d.name;

      const inMesh = d.qos.direct > 0 || d.qos.total > 0;
      $('stPill').className = 'pill ' + (inMesh ? 'on' : 'wait');
      $('stTxt').textContent = isAdm
        ? (inMesh ? `EN MALLA · ${d.qos.total + 1} nodos` : 'BUSCANDO NODOS')
        : (inMesh ? 'En linea' : 'Conectando...');

      renderLoraStatus(d, isAdm);

      const bp = (d.local && d.local.vbat > 0) ? vbatPct(d.local.vbat) : null;
      const batPill = $('batPill');
      if (batPill) {
        if (bp !== null) {
          batPill.className = 'pill ' + (bp >= 30 ? 'on' : 'wait');
          batPill.textContent = `🔋 ${bp}%`;
        } else {
          batPill.classList.add('hidden');
        }
      }

      if (isAdm) {
        $('idLbl').textContent = `ID #${d.id}`;
        $('upLbl').textContent = `Activo ${fmtUp(d.up)}` + (d.hasTime ? ' · Reloj OK' : '');
        const isLora = !!(d.lora && d.lora.ok);
        $('kpis').innerHTML =
          kpi(d.qos.total + 1, 'Nodos Red', `${d.qos.direct} directo(s)`) +
          kpi(d.qos.avgRssi > -125 ? d.qos.avgRssi + ' dBm' : '--', 'Senal Media', d.qos.avgRssi > -125 ? rssiPct(d.qos.avgRssi, isLora) + '%' : 'Sin vecinos') +
          kpi(d.qos.pdr + '%', 'PDR Radio', `${d.qos.relayed} relays`) +
          kpi((d.heap / 1024 | 0) + ' KB', 'RAM Libre', d.bleConn ? 'BLE OK' : 'Wi-Fi');
        renderSdBanner(d);
        renderNodes(d);
        renderTopo(d);
        renderQos(d);
        populateAdminTargets(d);
        if (adminLoadedTarget === null) populateAdminForm();
        renderAdminUsers(d);
        renderAdminChatMod(d);
      }

      renderSensors(d);
      renderChat(d);
    } catch (e) {
      $('stPill').className = 'pill wait';
      $('stTxt').textContent = 'Sin conexion';
    }
  }

  /* --- Acciones Chat / Ping / QR ------------------------------------- */
  $('txt').addEventListener('input', () => { $('cnt').textContent = (149 - $('txt').value.length) + ' restantes'; });
  async function sendChat(sos) {
    const t = $('txt').value.trim();
    if (!t && !sos) return;
    $('btnSend').disabled = $('btnSos').disabled = true;
    const r = await apiPost('/api/msg', { t: t || 'ALERTA SOS DE EMERGENCIA', to: activeDm, sos: sos ? '1' : '0' });
    $('btnSend').disabled = $('btnSos').disabled = false;
    if (r.error) { alert(r.error); return; }
    $('txt').value = ''; $('cnt').textContent = '149 restantes';
    await poll();
    $('msgs').scrollTop = $('msgs').scrollHeight;
  }
  $('btnSend').onclick = () => sendChat(false);
  $('btnSos').onclick  = () => sendChat(true);
  $('txt').addEventListener('keydown', e => { if (e.key === 'Enter') sendChat(false); });

  $('btnPing').onclick = async () => {
    $('btnPing').disabled = true; $('btnPing').textContent = 'Enviando...';
    await apiPost('/api/ping', {}).catch(() => {});
    setTimeout(async () => { await poll(); $('btnPing').disabled = false; $('btnPing').textContent = 'Lanzar Ping'; }, 900);
  };

  function getApkUrl() {
    if (location.hostname.endsWith('.github.io')) {
      const u = location.hostname.replace('.github.io', '');
      const r = location.pathname.split('/').filter(Boolean)[0] || 'Semilla-Mesh';
      return `https://github.com/${u}/${r}/releases/latest/download/Semilla-App.apk`;
    }
    return GITHUB_REPO_DEFAULT + '/releases/latest/download/Semilla-App.apk';
  }
  function showApkQr() {
    const u = getApkUrl();
    $('qrImg').src = 'https://api.qrserver.com/v1/create-qr-code/?size=220x220&data=' + encodeURIComponent(u);
    $('qrCaption').textContent = 'QR descarga APK Android v3.3 (BLE Nativo)';
  }
  function showWifiQr() {
    const ssid = $('qrSsidInp').value.trim() || 'Semilla-1';
    $('qrImg').src = 'https://api.qrserver.com/v1/create-qr-code/?size=220x220&data=' + encodeURIComponent(`WIFI:T:WPA;S:${ssid};P:landivar2026;;`);
    $('qrCaption').textContent = `QR Wi-Fi directo para App Standalone iPhone (${ssid})`;
  }
  function openQr() {
    $('qrOnlineBox').classList.toggle('hidden', IS_LOCAL_ESP);
    if (!IS_LOCAL_ESP) {
      $('apkLink').href = getApkUrl();
      $('webLink').href = location.href.split('#')[0];
      showApkQr();
    }
    $('qrModal').classList.remove('hidden');
  }
  $('btnGenApkQr').onclick  = showApkQr;
  $('btnGenWifiQr').onclick = showWifiQr;
  $('btnOpenQrLogin').onclick = openQr;
  $('btnCloseQr').onclick = () => $('qrModal').classList.add('hidden');
})();
