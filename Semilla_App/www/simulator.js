/* =====================================================================
 *  simulator.js — Simulador local completo de malla Semilla v2.1
 *  Permite probar Dashboard, Topologia, QoS, Chat y Modo Administrador
 *  desde GitHub Pages o sin tener un ESP32-S3 encendido todavia.
 * ===================================================================== */
window.SemillaSim = (() => {
  const POL_DEFAULT = 0x1F; // RX|TX|RELAY|TEL|ALWAYS_ON
  let startMs = Date.now();
  let uid = 3;
  let adminPass = 'semilla2026';
  let viewerPass = 'landivar2026';
  let requireLogin = true;
  let role = 'admin';

  const localNode = {
    id: 1, name: 'Nodo 1 - Base', mac: 'A4:CF:12:91:04:01',
    policy: POL_DEFAULT | 0x20, schedStart: 420, schedEnd: 1140,
    i2cMask: 0x0B, hist: [22.4, 22.6, 22.9, 23.1, 23.0, 23.3]
  };

  const remoteNodes = [
    { id: 2, name: 'Nodo 2 - Lab', rssi: -58, hops: 0, via: 2, direct: true, nbrs: 3, pdr: 98.4, policy: POL_DEFAULT | 0x20, schedStart: 420, schedEnd: 1140, i2cMask: 0x03, links: [{ to: 1, r: -58 }, { to: 3, r: -66 }, { to: 4, r: -72 }], hist: [24.0, 24.2, 24.1, 24.5, 24.4, 24.6] },
    { id: 3, name: 'Nodo 3 - Patio', rssi: -71, hops: 0, via: 3, direct: true, nbrs: 2, pdr: 95.1, policy: POL_DEFAULT | 0x20, schedStart: 360, schedEnd: 1080, i2cMask: 0x11, links: [{ to: 1, r: -71 }, { to: 2, r: -66 }, { to: 4, r: -62 }], hist: [26.2, 26.5, 26.8, 26.6, 26.4, 26.7] },
    { id: 4, name: 'Nodo 4 - Porton', rssi: -79, hops: 1, via: 3, direct: false, nbrs: 2, pdr: 91.8, policy: (POL_DEFAULT & ~0x02) | 0x20, schedStart: 480, schedEnd: 1200, i2cMask: 0x05, links: [{ to: 3, r: -62 }, { to: 2, r: -72 }], hist: [21.8, 21.9, 22.0, 22.2, 22.1, 22.3] }
  ];

  const chat = [
    { uid: 2, from: 3, name: 'Nodo 3 - Patio', age: 42, hops: 0, rssi: -71, sos: false, st: 0, acks: 0, t: 'Enlace ESP-NOW estable detras de 2 paredes de block.' },
    { uid: 1, from: 4, name: 'Nodo 4 - Porton', age: 95, hops: 1, rssi: -79, sos: false, st: 0, acks: 0, t: 'Reportando via multi-salto desde el porton norte.' }
  ];

  let pings = [];
  let pingId = 0;
  let txNorm = 48, txHigh = 9, txCrit = 2, relayed = 19, ackRx = 8, ackTx = 7;
  let instActive = false, simDistM = 32;
  let instHist = [];

  function makeTel(id, sim) {
    const t = (Date.now() - startMs) / 1000;
    if (!sim) return { up: Math.floor(t), temp: 0, hum: 0, pres: 0, vib: 0, pm25: 0, pm10: 0, vrms: 0, irms: 0, uv: 0, ph: 0, mq: 0, vbat: 0, flags: 0, sim: 0 };
    const p = id * 0.9;
    return {
      up: Math.floor(t) + id * 120,
      temp: +(22.5 + id * 0.8 + Math.sin(t * 0.08 + p) * 0.9).toFixed(2),
      hum: +(58 + id * 2 + Math.cos(t * 0.05 + p) * 3).toFixed(1),
      pres: +(852.4 + Math.sin(t * 0.02 + p) * 0.6).toFixed(1),
      vib: Math.round(7 + Math.abs(Math.sin(t * 0.4 + p)) * 12),
      pm25: Math.round(12 + id * 3 + Math.abs(Math.sin(t * 0.06 + p)) * 5),
      pm10: Math.round(21 + id * 3),
      vrms: +(120.4 + Math.sin(t * 0.1 + p) * 1.8).toFixed(1),
      irms: +(0.72 + Math.abs(Math.sin(t * 0.07 + p)) * 0.35).toFixed(2),
      uv: +(3.1 + Math.abs(Math.sin(t * 0.04 + p)) * 1.4).toFixed(2),
      ph: +(7.12 + Math.sin(t * 0.03 + p) * 0.14).toFixed(2),
      mq: Math.round(410 + id * 28 + Math.sin(t * 0.07 + p) * 25),
      vbat: 3950 - id * 45,
      flags: 0x3F,
      sim: 1
    };
  }

  return {
    login(u, p) {
      if (u.toLowerCase() === 'admin' && p === adminPass) { role = 'admin'; return { ok: true, token: 'SIM_ADMIN', role: 'admin', user: 'admin' }; }
      if (u.toLowerCase() === 'usuario' && p === viewerPass) { role = 'viewer'; return { ok: true, token: 'SIM_VIEWER', role: 'viewer', user: 'usuario' }; }
      return { ok: false, error: 'Credenciales incorrectas (Demo: admin/semilla2026 o usuario/landivar2026)' };
    },
    getState() {
      txNorm++;
      const lTel = makeTel(localNode.id, (localNode.policy & 0x20) !== 0);
      if (lTel.flags & 1) { localNode.hist.push(lTel.temp); if (localNode.hist.length > 16) localNode.hist.shift(); }
      const nodes = remoteNodes.map(n => {
        const tel = makeTel(n.id, (n.policy & 0x20) !== 0);
        if (tel.flags & 1) { n.hist.push(tel.temp); if (n.hist.length > 16) n.hist.shift(); }
        return {
          id: n.id, name: n.name, st: 'online', age: Math.floor(Math.random() * 4) + 1,
          rssi: n.rssi + Math.round((Math.random() - 0.5) * 2), hops: n.hops, via: n.via,
          direct: n.direct, nbrs: n.nbrs, pdr: n.pdr, up: tel.up, vbat: tel.vbat,
          policy: n.policy, i2cMask: n.i2cMask, schedStart: n.schedStart, schedEnd: n.schedEnd,
          schedActive: true, hasRtc: true, hasTel: true, links: n.links, tel, hist: n.hist
        };
      });
      return {
        id: localNode.id, name: localNode.name, mac: localNode.mac, role, requireLogin,
        radio: 'SIMULADOR ESP-NOW', ch: 6, up: Math.floor((Date.now() - startMs) / 1000),
        heap: 248000, freeFs: 9200000, pending: 0, sim: (localNode.policy & 0x20) !== 0,
        policy: localNode.policy, schedStart: localNode.schedStart, schedEnd: localNode.schedEnd,
        schedActive: true, hasTime: true, epoch: Math.floor(Date.now() / 1000), tz: -360,
        i2cMask: localNode.i2cMask, i2cEnabled: false, latestUid: uid - 1,
        qos: {
          pdr: 97.6, txOk: txNorm + txHigh + txCrit, txFail: 1,
          txCrit, txHigh, txNorm, rxCrit: 1, rxHigh: 7, rxNorm: txNorm + 18,
          relayed, dups: 14, ackTx, ackRx, retries: 2, buf: 0, rep: 0,
          direct: 2, total: nodes.length, avgRssi: -64
        },
        local: lTel, localHist: localNode.hist, nodes, pingId, pings, chat
      };
    },
    sendMsg(text, isSos) {
      if (!(localNode.policy & 0x02)) return { error: 'Este nodo esta en modo solo lectura (envio deshabilitado por el Administrador)' };
      if (isSos) txCrit++; else txHigh++;
      ackRx += 2;
      chat.unshift({ uid: uid++, from: localNode.id, name: localNode.name, age: 0, hops: 0, rssi: 0, sos: isSos, st: 3, acks: remoteNodes.length, t: text });
      return { ok: true };
    },
    ping() {
      pingId++;
      txHigh++;
      pings = remoteNodes.map(n => ({ id: n.id, name: n.name, rtt: n.hops === 0 ? 11 + n.id * 4 : 34 + n.id * 5, hops: n.hops, rssi: n.rssi }));
      return { ok: true, pingId };
    },
    adminNode(params) {
      if (role !== 'admin') return { error: 'Requiere Modo Administrador' };
      txCrit++;
      const target = Number(params.targetId || 0);
      const applyTo = obj => {
        if (params.newId && target !== 255) obj.id = Number(params.newId);
        if (params.name && target !== 255) obj.name = params.name;
        if (params.policy !== undefined) obj.policy = Number(params.policy);
        if (params.schedStart !== undefined) obj.schedStart = Number(params.schedStart);
        if (params.schedEnd !== undefined) obj.schedEnd = Number(params.schedEnd);
      };
      if (target === 0 || target === localNode.id || target === 255) applyTo(localNode);
      if (target === 255) remoteNodes.forEach(applyTo);
      else {
        const rn = remoteNodes.find(x => x.id === target);
        if (rn) applyTo(rn);
      }
      return { ok: true, queued: true };
    },
    adminAuth(params) {
      if (params.adminPass && params.adminPass.length >= 4) adminPass = params.adminPass;
      if (params.viewerPass && params.viewerPass.length >= 4) viewerPass = params.viewerPass;
      if (params.requireLogin !== undefined) requireLogin = params.requireLogin === '1';
      return { ok: true };
    },
    installStart() { instActive = true; instHist = []; return { ok: true }; },
    installStop()  { instActive = false; return { ok: true }; },
    setSimDist(m)  { simDistM = Math.max(2, Math.min(120, Number(m) || 32)); },
    getInstall() {
      // Simula perdida de trayectoria realista a 2.4 GHz + jitter
      const baseRssi = Math.round(-45 - 28 * Math.log10(Math.max(2, simDistM) / 2));
      const noise = Math.round((Math.random() - 0.5) * (simDistM > 60 ? 9 : 4));
      const curRssi = Math.max(-105, Math.min(-42, baseRssi + noise));
      const dropProb = simDistM < 45 ? 0.03 : simDistM < 72 ? 0.18 : simDistM < 92 ? 0.48 : 0.85;
      const got = Math.random() > dropProb;
      instHist.push(got ? curRssi : -105);
      if (instHist.length > 20) instHist.shift();

      const valid = instHist.filter(x => x > -100);
      const samples = instHist.length;
      const replies = valid.length;
      const pdrPct  = samples ? Math.round((replies * 100) / samples) : 0;
      const avgRssi = replies ? Math.round(valid.reduce((a, b) => a + b, 0) / replies) : -127;
      const jitterDb = replies > 1 ? Math.max(...valid) - Math.min(...valid) : 0;
      const rssiScore = replies ? Math.max(0, Math.min(100, Math.round((avgRssi + 95) * 100 / 45))) : 0;
      const score = replies ? Math.round((rssiScore * 60 + pdrPct * 40) / 100) : 0;
      let verdict = 0;
      if (replies > 0) {
        if (pdrPct < 60 || avgRssi <= -85) verdict = 0;
        else if (pdrPct < 85 || avgRssi <= -77 || jitterDb > 15) verdict = 1;
        else if (pdrPct >= 90 && avgRssi > -62) verdict = 3;
        else verdict = 2;
      }
      return {
        active: instActive, samples, replies, pdrPct,
        lastRssi: got ? curRssi : -105, avgRssi, jitterDb,
        avgRttMs: replies ? (simDistM > 55 ? 29 : 13) : 0,
        anchorId: replies ? 2 : 0, anchorName: replies ? 'Nodo 2 - Lab' : 'Ninguno',
        anchorHops: simDistM > 65 ? 1 : 0,
        score, verdict, hist: instHist, simDistM
      };
    }
  };
})();
