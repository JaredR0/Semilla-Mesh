/* =====================================================================
 *  web_ui.cpp  —  API REST Unificada (HTTP Wi-Fi + Bluetooth BLE) v3.3
 *
 *  Endpoints (funcionan IDENTICOS por HTTP Wi-Fi y por Bluetooth BLE!):
 *    GET  /                  -> App Semilla v3.0 comprimida GZIP (respaldo Safari iOS)
 *    GET  /api/info          -> Descubrimiento basico
 *    POST /api/register      -> Crear cuenta (carnet, name, p) + replica a malla/SD
 *    POST /api/login         -> Admin/Landivar2026 | Carnet+clave | usuario/Landivar2026
 *    POST /api/logout        -> Cerrar sesion
 *    GET  /api/state         -> Estado completo (nodos, sensores, SD Hub, usuarios, DM, QoS)
 *    POST /api/msg           -> Chat Global o Mensaje Privado DM (t, to, sos)
 *    POST /api/sync          -> Solicitar sincronizacion con Nodo Servidor MicroSD
 *    POST /api/ping          -> Lanzar Ping multi-salto
 *    POST /api/install/start -> Iniciar sonda RF Site-Survey
 *    POST /api/install/stop  -> Detener sonda RF
 *    GET  /api/install       -> Reporte en vivo de instalacion
 *    POST /api/time          -> Sincronizar reloj a toda la malla
 *    GET  /api/csv           -> Descargar CSV historico
 *    POST /api/admin/node    -> Configuracion remota de cualquier nodo (solo Admin)
 *    POST /api/admin/auth    -> Seguridad y contrasenas (solo Admin)
 * ===================================================================== */
#include "config.h"
#include "web_ui.h"
#include "mesh_net.h"
#include "chat.h"
#include "sensors.h"
#include "storage.h"
#include "transport.h"
#include "i2c_plugplay.h"
#include "ble_bridge.h"
#include "app_bundle.h"

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Update.h>

static uint8_t  g_loginFails      = 0;
static uint32_t g_loginLockUntil  = 0;
static bool     g_otaAuthorized   = false;

static bool isValidCarnetDigits(const String &s) {
  if (s.length() < 4 || s.length() > CARNET_MAX_DIGITS) return false;
  for (size_t i = 0; i < s.length(); i++) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  return true;
}

static bool isValidLettersName(const String &s) {
  if (s.length() < 2 || s.length() >= NODE_NAME_LEN) return false;
  bool hasLetter = false;
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = (uint8_t)s[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
      hasLetter = true;
    } else if (c == ' ') {
      continue;
    } else if (c == 0xC3 && i + 1 < s.length()) {
      // UTF-8 vocales acentuadas y eñe (áéíóúñÁÉÍÓÚÑüÜ)
      uint8_t n = (uint8_t)s[i + 1];
      if (n >= 0x80 && n <= 0xBF) { hasLetter = true; i++; }
      else return false;
    } else {
      return false;
    }
  }
  return hasLetter;
}

static WebServer server(WEB_PORT);
#if ENABLE_CAPTIVE_PORTAL
static DNSServer dnsServer;
#endif

static const char ICON_SVG[] PROGMEM =
  "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 128 128'>"
  "<rect width='128' height='128' rx='28' fill='#070b14'/>"
  "<circle cx='64' cy='64' r='36' fill='#38bdf8'/>"
  "<text x='64' y='77' text-anchor='middle' fill='#04121f' font-family='sans-serif' font-weight='900' font-size='44'>S</text>"
  "</svg>";

/* --- Sesiones activas en RAM ----------------------------------------- */
#define MAX_SESSIONS     8
#define SESSION_TTL_MS   (4UL * 3600UL * 1000UL)

enum AuthRole : uint8_t {
  ROLE_NONE   = 0,
  ROLE_VIEWER = 1,   // Monitor PC o invitado
  ROLE_USER   = 2,   // Estudiante con Carnet + Nombre (chat global + DM)
  ROLE_ADMIN  = 3    // Administrador (Admin / Landivar2026)
};

typedef struct {
  bool     active;
  char     token[33];
  char     carnet[CARNET_LEN];
  char     displayName[NODE_NAME_LEN];
  AuthRole role;
  bool     desktopOnly;
  uint32_t expiresMs;
} SessionSlot;

static SessionSlot g_sessions[MAX_SESSIONS];

/* --- Helpers URL-decode y parser de form-urlencoded (para BLE y HTTP) */
static String urlDecode(const String &src) {
  String out;
  out.reserve(src.length());
  for (size_t i = 0; i < src.length(); i++) {
    char c = src[i];
    if (c == '+') {
      out += ' ';
    } else if (c == '%' && i + 2 < src.length()) {
      auto hex = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
        return 0;
      };
      char dec = (char)((hex(src[i + 1]) << 4) | hex(src[i + 2]));
      out += dec;
      i += 2;
    } else {
      out += c;
    }
  }
  return out;
}

static bool getFormParam(const String &body, const char *key, String &outVal) {
  String prefix = String(key) + "=";
  int start = 0;
  while (start <= (int)body.length()) {
    int amp = body.indexOf('&', start);
    String pair = (amp < 0) ? body.substring(start) : body.substring(start, amp);
    if (pair.startsWith(prefix)) {
      outVal = urlDecode(pair.substring(prefix.length()));
      return true;
    }
    if (amp < 0) break;
    start = amp + 1;
  }
  return false;
}

static String httpBodyFromServer() {
  String b;
  int n = server.args();
  for (int i = 0; i < n; i++) {
    if (server.argName(i) == "plain") continue;
    if (b.length()) b += '&';
    b += server.argName(i);
    b += '=';
    // Re-encode basico para preservar '&' y '='
    String v = server.arg(i);
    for (size_t k = 0; k < v.length(); k++) {
      char c = v[k];
      if (c == '&')      b += "%26";
      else if (c == '=') b += "%3D";
      else if (c == '%') b += "%25";
      else if (c == '+') b += "%2B";
      else               b += c;
    }
  }
  return b;
}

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

static String extractHttpToken() {
  if (server.hasHeader("X-Auth-Token")) return server.header("X-Auth-Token");
  if (server.hasHeader("Authorization")) {
    String a = server.header("Authorization");
    if (a.startsWith("Bearer ")) return a.substring(7);
  }
  if (server.hasArg("token")) return server.arg("token");
  return "";
}

static bool isHttpMobileClient() {
  if (!server.hasHeader("User-Agent")) return false;
  String ua = server.header("User-Agent");
  return (ua.indexOf("iPhone")     >= 0 ||
          ua.indexOf("iPad")       >= 0 ||
          ua.indexOf("Android")    >= 0 ||
          ua.indexOf("Mobile")     >= 0 ||
          ua.indexOf("SemillaApp") >= 0);
}

static SessionSlot *findSession(const String &tok) {
  if (!tok.length()) return nullptr;
  uint32_t now = millis();
  for (int i = 0; i < MAX_SESSIONS; i++) {
    if (g_sessions[i].active &&
        (int32_t)(g_sessions[i].expiresMs - now) > 0 &&
        tok.equals(g_sessions[i].token)) {
      return &g_sessions[i];
    }
  }
  return nullptr;
}

static String createSession(const char *carnet, const char *displayName,
                            AuthRole role, bool desktopOnly) {
  int slot = 0;
  uint32_t now = millis();
  for (int i = 0; i < MAX_SESSIONS; i++) {
    if (!g_sessions[i].active || (int32_t)(g_sessions[i].expiresMs - now) <= 0) {
      slot = i;
      break;
    }
  }
  SessionSlot &s = g_sessions[slot];
  memset(&s, 0, sizeof(s));
  s.active      = true;
  s.role        = role;
  s.desktopOnly = desktopOnly;
  s.expiresMs   = now + SESSION_TTL_MS;
  strncpy(s.carnet,      carnet,      CARNET_LEN - 1);
  strncpy(s.displayName, displayName, NODE_NAME_LEN - 1);
  snprintf(s.token, sizeof(s.token), "%08lX%08lX%08lX%08lX",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  return String(s.token);
}

static void revokeUserSessions(const char *carnet) {
  if (!carnet || !carnet[0]) return;
  for (int i = 0; i < MAX_SESSIONS; i++) {
    if (g_sessions[i].active && strcasecmp(g_sessions[i].carnet, carnet) == 0) {
      g_sessions[i].active = false;
    }
  }
}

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

/* =====================================================================
 *  DESPACHADOR UNIFICADO (SIRVE TANTO HTTP WI-FI COMO BLUETOOTH BLE)
 * ===================================================================== */
static String dispatchApi(const String &path, const String &tok,
                          const String &body, bool isMobile, int &code) {
  code = 200;

  /* --- /api/info ----------------------------------------------------- */
  if (path == "/api/info") {
    NodeConfig cfg;
    meshGetConfig(cfg);
    char name[NODE_NAME_LEN];
    meshGetMyName(name, sizeof(name));
    LoraStatus ls;
    transportGetLoraStatus(ls);
    String j = "{\"app\":\"Semilla Mesh API\",\"version\":\"3.3\"";
    j += ",\"id\":"              + String(meshMyId());
    j += ",\"name\":";           appendJsonEscaped(j, name);
    j += ",\"radio\":";          appendJsonEscaped(j, transportName());
    j += ",\"loraOk\":"          + String(ls.detected ? "true" : "false");
    j += ",\"crypto\":\"AES-256-GCM\"";
    j += ",\"ch\":"              + String(transportChannel());
    j += ",\"ble\":"             + String(ENABLE_BLE_BRIDGE ? "true" : "false");
    j += ",\"hasSd\":"           + String(storageHasSd() ? "true" : "false");
    j += ",\"sdHubId\":"         + String(meshSdHubNodeId());
    j += ",\"requireLogin\":"    + String(cfg.requireLogin ? "true" : "false");
    j += ",\"isMobile\":"        + String(isMobile ? "true" : "false");
    j += ",\"adminMobileOnly\":" + String(ADMIN_MOBILE_ONLY ? "true" : "false");
    j += "}";
    return j;
  }

  /* --- /api/register (crear cuenta: carnet 4-7 digitos + nombre letras) */
  if (path == "/api/register") {
    String carnet, name, pass;
    getFormParam(body, "carnet", carnet);
    getFormParam(body, "name",   name);
    getFormParam(body, "p",      pass);
    carnet.trim(); name.trim();

    if (!isValidCarnetDigits(carnet)) {
      code = 400;
      return "{\"ok\":false,\"error\":\"El carnet solo permite numeros (entre 4 y 7 digitos).\"}";
    }
    if (!isValidLettersName(name)) {
      code = 400;
      return "{\"ok\":false,\"error\":\"El nombre solo permite letras y espacios (2 a 15 caracteres).\"}";
    }
    if (pass.length() < 4) {
      code = 400;
      return "{\"ok\":false,\"error\":\"La contrasena debe tener al menos 4 caracteres.\"}";
    }
    if (carnet.equalsIgnoreCase(DEFAULT_ADMIN_USER) || carnet.equalsIgnoreCase(DEFAULT_VIEWER_USER)) {
      code = 400;
      return "{\"ok\":false,\"error\":\"Ese identificador esta reservado por el sistema.\"}";
    }

    // Validacion estricta de cuenta duplicada
    UserAccount dupCheck;
    if (storageFindUser(carnet.c_str(), dupCheck)) {
      code = 409;
      return "{\"ok\":false,\"error\":\"Esta cuenta ya ha sido creada. Inicia sesion con tu carnet y contrasena.\"}";
    }

    uint32_t ph = storageHashPass(pass.c_str());
    if (!storageUpsertUser(carnet.c_str(), name.c_str(), ph, false)) {
      code = 409;
      return "{\"ok\":false,\"error\":\"Esta cuenta ya ha sido creada. Inicia sesion con tu carnet y contrasena.\"}";
    }

    // Replicar cuenta nueva a toda la malla y al Nodo Servidor MicroSD
    meshBroadcastUser(carnet.c_str(), name.c_str(), ph);

    String newTok = createSession(carnet.c_str(), name.c_str(), ROLE_USER, !isMobile);
    String j = "{\"ok\":true,\"token\":\""; j += newTok;
    j += "\",\"role\":\"user\",\"carnet\":"; appendJsonEscaped(j, carnet.c_str());
    j += ",\"name\":"; appendJsonEscaped(j, name.c_str());
    j += ",\"perms\":" + String((int)UPERM_DEFAULT);
    j += ",\"desktopMonitor\":"; j += (!isMobile ? "true" : "false");
    j += ",\"nodeId\":" + String(meshMyId()) + "}";
    return j;
  }

  /* --- /api/login (Admin/Landivar2026 | Carnet+Clave | usuario) ------ */
  if (path == "/api/login") {
    uint32_t nowMs = millis();
    if (g_loginLockUntil != 0 && (int32_t)(g_loginLockUntil - nowMs) > 0) {
      uint32_t rem = (g_loginLockUntil - nowMs + 999) / 1000UL;
      code = 429;
      return "{\"ok\":false,\"error\":\"Demasiados intentos fallidos. Espera " + String(rem) + "s por seguridad.\"}";
    }

    String u, p, optName;
    getFormParam(body, "u", u);
    getFormParam(body, "p", p);
    getFormParam(body, "name", optName);
    u.trim(); optName.trim();

    auto regFail = [&]() {
      g_loginFails++;
      if (g_loginFails >= LOGIN_MAX_FAILS) {
        g_loginFails = 0;
        g_loginLockUntil = millis() + LOGIN_LOCKOUT_MS;
      }
    };

    NodeConfig cfg;
    meshGetConfig(cfg);

    // 1. Modo Administrador (Admin / Landivar2026)
    if (u.equalsIgnoreCase(DEFAULT_ADMIN_USER)) {
      if (!p.equals(cfg.adminPass)) {
        regFail();
        code = 401;
        return "{\"ok\":false,\"error\":\"Contrasena de Administrador incorrecta.\"}";
      }
#if ADMIN_MOBILE_ONLY
      if (!isMobile) {
        code = 403;
        return "{\"ok\":false,\"error\":\"Modo Administrador reservado al telefono en Fase I. En computadora ingresa como 'usuario' o con tu carnet.\"}";
      }
#endif
      g_loginFails = 0; g_loginLockUntil = 0;
      String newTok = createSession("Admin", "Admin", ROLE_ADMIN, false);
      String j = "{\"ok\":true,\"token\":\""; j += newTok;
      j += "\",\"role\":\"admin\",\"carnet\":\"Admin\",\"name\":\"Admin\",\"desktopMonitor\":false,\"nodeId\":";
      j += String(meshMyId()) + "}";
      return j;
    }

    // 2. Acceso Monitor Viewer (usuario / Landivar2026)
    if (u.equalsIgnoreCase(DEFAULT_VIEWER_USER)) {
      if (!p.equals(cfg.viewerPass)) {
        regFail();
        code = 401;
        return "{\"ok\":false,\"error\":\"Contrasena de usuario incorrecta.\"}";
      }
      g_loginFails = 0; g_loginLockUntil = 0;
      String newTok = createSession("viewer", "Monitor", ROLE_VIEWER, !isMobile);
      String j = "{\"ok\":true,\"token\":\""; j += newTok;
      j += "\",\"role\":\"viewer\",\"carnet\":\"viewer\",\"name\":\"Monitor\",\"desktopMonitor\":";
      j += (!isMobile ? "true" : "false");
      j += ",\"nodeId\":" + String(meshMyId()) + "}";
      return j;
    }

    // 3. Cuenta de Estudiante (Carnet numerico max 7 digitos + Contrasena)
    if (!isValidCarnetDigits(u)) {
      code = 400;
      return "{\"ok\":false,\"error\":\"El carnet solo debe contener numeros (maximo 7 digitos).\"}";
    }
    if (optName.length() > 0 && !isValidLettersName(optName)) {
      code = 400;
      return "{\"ok\":false,\"error\":\"El nombre solo debe contener letras y espacios.\"}";
    }

    UserAccount ua;
    if (storageAuthUser(u.c_str(), p.c_str(), ua)) {
      g_loginFails = 0; g_loginLockUntil = 0;
      uint8_t curP = (ua.perms & UPERM_EXPLICIT_BIT) ? (ua.perms & 0x0F) : UPERM_DEFAULT;
      if (optName.length() >= 2 && optName.length() < NODE_NAME_LEN && !optName.equals(ua.name)) {
        storageUpsertUser(ua.carnet, optName.c_str(), ua.passHash, true, curP);
        meshBroadcastUser(ua.carnet, optName.c_str(), ua.passHash, curP, true);
        strncpy(ua.name, optName.c_str(), NODE_NAME_LEN - 1);
      }
      String newTok = createSession(ua.carnet, ua.name, ROLE_USER, !isMobile);
      String j = "{\"ok\":true,\"token\":\""; j += newTok;
      j += "\",\"role\":\"user\",\"carnet\":"; appendJsonEscaped(j, ua.carnet);
      j += ",\"name\":"; appendJsonEscaped(j, ua.name);
      j += ",\"perms\":" + String(curP);
      j += ",\"desktopMonitor\":"; j += (!isMobile ? "true" : "false");
      j += ",\"nodeId\":" + String(meshMyId()) + "}";
      return j;
    }

    regFail();
    UserAccount existsCheck;
    if (storageFindUser(u.c_str(), existsCheck)) {
      code = 401;
      return "{\"ok\":false,\"error\":\"Contrasena incorrecta para ese carnet.\"}";
    }
    code = 401;
    return "{\"ok\":false,\"error\":\"Carnet no registrado. Usa 'Cuenta' para registrarte o 'Instalar' para sincronizar.\"}";
  }

  /* --- /api/logout --------------------------------------------------- */
  if (path == "/api/logout") {
    SessionSlot *s = findSession(tok);
    if (s) s->active = false;
    return "{\"ok\":true}";
  }

  /* --- Pre-Login: Modo Instalacion RF y Sincronizacion con la Malla -- */
  if (path == "/api/sync") {
    meshRequestHubSync();
    return "{\"ok\":true}";
  }
  if (path == "/api/install/start") {
    meshInstallSetActive(true);
    meshRequestHubSync();
    return "{\"ok\":true,\"active\":true}";
  }
  if (path == "/api/install/stop") {
    meshInstallSetActive(false);
    return "{\"ok\":true,\"active\":false}";
  }
  if (path == "/api/install") {
    meshInstallTouch();
    InstallReport r;
    meshInstallGetReport(r);
    MeshStats st;
    meshGetStats(st);
    String j;
    j.reserve(460);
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
    j += ",\"nodeId\":"      + String(meshMyId());
    j += ",\"nodeCount\":"   + String((int)st.totalNodes + 1);
    j += ",\"directNbrs\":"  + String(st.directNeighbors);
    j += ",\"localSd\":"     + String(storageHasSd() ? "true" : "false");
    j += ",\"sdHubId\":"     + String(meshSdHubNodeId());
    j += ",\"synced\":"      + String(meshIsSynced() ? "true" : "false");
    j += ",\"userCount\":"   + String(storageUserCount());
    j += ",\"savedMsgs\":"   + String(storageSavedMsgCount());
    {
      LoraStatus ls;
      transportGetLoraStatus(ls);
      j += ",\"loraOk\":";   j += (ls.detected ? "true" : "false");
      j += ",\"loraRssi\":"  + String((int)ls.lastRssi);
      j += ",\"loraSnr\":"   + String((int)ls.lastSnr);
      j += ",\"loraRx\":"    + String((unsigned long)ls.rxCount);
    }
    j += ",\"hist\":[";
    for (uint8_t i = 0; i < r.histCount; i++) {
      if (i) j += ",";
      j += String((int)r.rssiHist[i]);
    }
    j += "]}";
    return j;
  }

  /* --- Verificacion de sesion para el resto de endpoints ------------- */
  SessionSlot *sess = findSession(tok);
  AuthRole role = sess ? sess->role : ROLE_NONE;
  if (role == ROLE_NONE) {
    NodeConfig cfg;
    meshGetConfig(cfg);
    if (!cfg.requireLogin) role = ROLE_VIEWER;
  }
  if (role == ROLE_NONE) {
    code = 401;
    return "{\"error\":\"Autenticacion requerida\"}";
  }

  const char *myCarnet = sess ? sess->carnet      : "viewer";
  const char *myDisp   = sess ? sess->displayName : "Monitor";

  // Permisos efectivos del usuario (en vivo: si Admin borro la cuenta -> 401 inmediato)
  uint8_t myPerms = UPERM_DEFAULT;
  if (role == ROLE_USER) {
    UserAccount curU;
    if (!storageFindUser(myCarnet, curU)) {
      if (sess) sess->active = false;
      code = 401;
      return "{\"error\":\"Tu cuenta fue eliminada por el Administrador.\"}";
    }
    myPerms = (curU.perms & UPERM_EXPLICIT_BIT) ? (curU.perms & 0x0F) : UPERM_DEFAULT;
  } else if (role == ROLE_VIEWER) {
    myPerms = UPERM_SENSORS | UPERM_CHAT_GEN;
  }

  /* --- /api/state ---------------------------------------------------- */
  if (path == "/api/state") {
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

    static UserAccount usersSnap[MAX_USERS_CACHE];
    uint8_t userCnt = storageListUsers(usersSnap, MAX_USERS_CACHE);

    uint32_t totalPhy = st.txOk + st.txFail;
    float pdr = (totalPhy > 0) ? (100.0f * st.txOk / totalPhy) : 100.0f;
    uint32_t now = millis();

    String j;
    j.reserve(5400);
    j += "{";
    j += "\"id\":"            + String(meshMyId());
    j += ",\"name\":";        appendJsonEscaped(j, cfg.nodeName);
    j += ",\"mac\":";         appendJsonEscaped(j, myMac);
    j += ",\"role\":\"";      j += (role == ROLE_ADMIN ? "admin" : role == ROLE_USER ? "user" : "viewer"); j += "\"";
    j += ",\"me\":{\"carnet\":"; appendJsonEscaped(j, myCarnet);
    j += ",\"name\":";           appendJsonEscaped(j, myDisp);
    j += ",\"perms\":"           + String(myPerms);
    j += "}";
    j += ",\"myPerms\":"         + String(myPerms);
    j += ",\"requireLogin\":" + String(cfg.requireLogin ? "true" : "false");
    j += ",\"radio\":";       appendJsonEscaped(j, transportName());
    j += ",\"ch\":"           + String(transportChannel());
    {
      LoraStatus ls;
      transportGetLoraStatus(ls);
      int32_t loraAge = (ls.rxCount > 0 && ls.lastRxMs > 0) ? (int32_t)((now - ls.lastRxMs) / 1000UL) : -1;
      j += ",\"lora\":{\"ok\":"; j += (ls.detected ? "true" : "false");
      j += ",\"ver\":"         + String(ls.regVersion);
      j += ",\"tx\":"          + String((unsigned long)ls.txCount);
      j += ",\"rx\":"          + String((unsigned long)ls.rxCount);
      j += ",\"crcErr\":"      + String((unsigned long)ls.crcErrCount);
      j += ",\"rssi\":"        + String((int)ls.lastRssi);
      j += ",\"snr\":"         + String((int)ls.lastSnr);
      j += ",\"age\":"         + String((long)loraAge);
      j += "}";
    }
    j += ",\"bleOn\":"        + String(ENABLE_BLE_BRIDGE ? "true" : "false");
    j += ",\"bleConn\":"      + String(bleBridgeConnected() ? "true" : "false");
    j += ",\"up\":"           + String(now / 1000UL);
    j += ",\"heap\":"         + String(ESP.getFreeHeap());
    j += ",\"freeFs\":"       + String(storageFreeBytes());
    j += ",\"pending\":"      + String(storagePending());
    j += ",\"policy\":"       + String(cfg.policyFlags);
    j += ",\"schedStart\":"   + String(cfg.schedStartMin);
    j += ",\"schedEnd\":"     + String(cfg.schedEndMin);
    j += ",\"schedActive\":"  + String(meshIsScheduleActive() ? "true" : "false");
    j += ",\"hasTime\":"      + String(meshHasValidTime() ? "true" : "false");
    j += ",\"epoch\":"        + String(meshNowEpoch());
    j += ",\"tz\":"           + String(meshTzOffsetMin());
    j += ",\"i2cMask\":"      + String(i2cPlugPlayDetectedMask());
    j += ",\"latestUid\":"    + String(chatLatestUid());

    // Estado del Nodo Servidor MicroSD 32 GB
    j += ",\"sdHub\":{";
    j += "\"localSd\":"   + String(storageHasSd() ? "true" : "false");
    j += ",\"hubId\":"    + String(meshSdHubNodeId());
    j += ",\"totalMB\":"  + String(storageSdTotalMB());
    j += ",\"usedMB\":"   + String(storageSdUsedMB());
    j += ",\"savedMsgs\":" + String(storageSavedMsgCount());
    j += ",\"users\":"    + String(userCnt);
    j += "}";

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
    j += ",\"authFail\":" + String(st.authFailed);
    j += ",\"crypto\":\"" + String(ENABLE_MESH_CRYPTO ? "AES-256-GCM" : "OFF") + "\"";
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
      j += "\"id\":"           + String(n.nodeId);
      j += ",\"name\":";       appendJsonEscaped(j, n.name);
      j += ",\"st\":\"";       j += stStr; j += "\"";
      j += ",\"age\":"         + String(ageMs / 1000UL);
      j += ",\"rssi\":"        + String((int)(directNow ? n.directRssi : n.rssi));
      j += ",\"hops\":"        + String(directNow ? 0 : n.hops);
      j += ",\"via\":"         + String(n.viaNodeId);
      j += ",\"direct\":"      + String(directNow ? "true" : "false");
      j += ",\"nbrs\":"        + String(n.neighborCount);
      j += ",\"pdr\":"         + String(n.txPdr_x10 / 10.0f, 1);
      j += ",\"up\":"          + String(n.uptime_s);
      j += ",\"vbat\":"        + String((uint32_t)n.vbat_x50 * 50);
      j += ",\"policy\":"      + String(n.policyFlags);
      j += ",\"i2cMask\":"     + String(n.i2cMask);
      j += ",\"schedStart\":"  + String(n.schedStartMin);
      j += ",\"schedEnd\":"    + String(n.schedEndMin);
      j += ",\"schedActive\":" + String(n.scheduleActive ? "true" : "false");
      j += ",\"hasRtc\":"      + String(n.hasRtc ? "true" : "false");
      j += ",\"hasSd\":"       + String(n.hasSdHub ? "true" : "false");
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

    // Directorio de cuentas registradas (con permisos para Admin y DM)
    j += ",\"users\":[";
    for (uint8_t i = 0; i < userCnt; i++) {
      uint8_t up = (usersSnap[i].perms & UPERM_EXPLICIT_BIT) ? (usersSnap[i].perms & 0x0F) : UPERM_DEFAULT;
      if (i) j += ",";
      j += "{\"carnet\":"; appendJsonEscaped(j, usersSnap[i].carnet);
      j += ",\"name\":";   appendJsonEscaped(j, usersSnap[i].name);
      j += ",\"perms\":"   + String(up);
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

    // Mensajes filtrados por privacidad y permisos individuales del usuario
    j += ",\"chat\":[";
    bool firstC = true;
    for (uint8_t i = 0; i < chatCnt; i++) {
      const ChatEntry &c = chatSnap[i];
      bool isDm = (c.toCarnet[0] != '\0');
      if (isDm) {
        if (role != ROLE_ADMIN && !(myPerms & UPERM_CHAT_DM)) continue;
        bool involved = (strcasecmp(c.fromCarnet, myCarnet) == 0 ||
                         strcasecmp(c.toCarnet,   myCarnet) == 0);
        if (!involved) continue;
      } else {
        if (role != ROLE_ADMIN && !(myPerms & UPERM_CHAT_GEN)) continue;
      }
      if (!firstC) j += ",";
      firstC = false;
      j += "{\"uid\":"    + String(c.uid);
      j += ",\"from\":"   + String(c.from);
      j += ",\"fc\":";    appendJsonEscaped(j, c.fromCarnet);
      j += ",\"tc\":";    appendJsonEscaped(j, c.toCarnet);
      j += ",\"name\":";  appendJsonEscaped(j, c.senderName);
      j += ",\"age\":"    + String((now - c.rxMillis) / 1000UL);
      j += ",\"hops\":"   + String(c.hops);
      j += ",\"rssi\":"   + String((int)c.rssi);
      j += ",\"sos\":"    + String(c.isSos ? "true" : "false");
      j += ",\"sync\":"   + String(c.isSync ? "true" : "false");
      j += ",\"st\":"     + String((uint8_t)c.state);
      j += ",\"acks\":"   + String(c.ackCount);
      j += ",\"t\":";     appendJsonEscaped(j, c.text);
      j += "}";
    }
    j += "]";

    j += "}";
    return j;
  }

  /* --- /api/msg (Chat General o Mensaje Privado DM) ------------------ */
  if (path == "/api/msg") {
    NodeConfig cfg;
    meshGetConfig(cfg);
    if (!(cfg.policyFlags & POL_CHAT_TX)) {
      code = 403;
      return "{\"error\":\"Este nodo esta en modo solo lectura (envio deshabilitado por el Administrador)\"}";
    }
    String txt, toCarnet, sosStr;
    getFormParam(body, "t",   txt);
    getFormParam(body, "to",  toCarnet);
    getFormParam(body, "sos", sosStr);
    txt.trim(); toCarnet.trim();
    if (!txt.length()) { code = 400; return "{\"error\":\"Mensaje vacio\"}"; }

    if (role != ROLE_ADMIN) {
      if (!(myPerms & UPERM_CHAT_TX)) {
        code = 403;
        return "{\"error\":\"Tu cuenta esta en modo solo lectura (sin permiso para enviar mensajes).\"}";
      }
      if (toCarnet.length() > 0 && !(myPerms & UPERM_CHAT_DM)) {
        code = 403;
        return "{\"error\":\"Tu cuenta no tiene permiso para mensajes privados (DM).\"}";
      }
      if (toCarnet.length() == 0 && !(myPerms & UPERM_CHAT_GEN)) {
        code = 403;
        return "{\"error\":\"Tu cuenta no tiene acceso al chat general.\"}";
      }
    }

    bool isSos = (sosStr == "1");
    meshSendChat(myCarnet, toCarnet.c_str(), myDisp, txt.c_str(), isSos);
    return "{\"ok\":true}";
  }

  /* --- /api/ping ----------------------------------------------------- */
  if (path == "/api/ping") {
    uint16_t pid = meshTriggerPing();
    return "{\"ok\":true,\"pingId\":" + String(pid) + "}";
  }

  /* --- /api/time ----------------------------------------------------- */
  if (path == "/api/time") {
    String epStr, tzStr;
    if (!getFormParam(body, "epoch", epStr)) { code = 400; return "{\"error\":\"falta epoch\"}"; }
    uint32_t ep = strtoul(epStr.c_str(), nullptr, 10);
    int16_t  tz = getFormParam(body, "tz", tzStr) ? (int16_t)tzStr.toInt() : -360;
    bool ok = meshSyncTime(ep, tz, true);
    code = ok ? 200 : 400;
    return ok ? "{\"ok\":true}" : "{\"error\":\"epoch invalido\"}";
  }

  /* --- Endpoints exclusivos de MODO ADMINISTRADOR -------------------- */
  if (path == "/api/admin/node") {
    if (role < ROLE_ADMIN) { code = 403; return "{\"error\":\"Requiere Modo Administrador\"}"; }
    String v;
    uint8_t targetId = getFormParam(body, "targetId", v) ? (uint8_t)v.toInt() : 0;

    AdminCmdPayload cmd = {};
    cmd.adminSecret = MESH_ADMIN_SECRET;

    if (getFormParam(body, "newId", v)) {
      int nid = v.toInt();
      if (nid >= 1 && nid <= 250) { cmd.cmdMask |= ACMD_SET_ID; cmd.newNodeId = (uint8_t)nid; }
    }
    if (getFormParam(body, "name", v)) {
      v.trim();
      if (v.length() > 0) { cmd.cmdMask |= ACMD_SET_NAME; strncpy(cmd.newName, v.c_str(), NODE_NAME_LEN - 1); }
    }
    if (getFormParam(body, "policy", v)) {
      cmd.cmdMask |= ACMD_SET_POLICY; cmd.policyFlags = (uint8_t)v.toInt();
    }
    String s1, s2;
    if (getFormParam(body, "schedStart", s1) && getFormParam(body, "schedEnd", s2)) {
      int a = s1.toInt(), b = s2.toInt();
      if (a >= 0 && a < 1440 && b >= 0 && b < 1440) {
        cmd.cmdMask |= ACMD_SET_SCHEDULE; cmd.schedStartMin = (uint16_t)a; cmd.schedEndMin = (uint16_t)b;
      }
    }
    if (getFormParam(body, "reboot", v) && v == "1") cmd.cmdMask |= ACMD_REBOOT;

    if (cmd.cmdMask == 0) { code = 400; return "{\"error\":\"Sin cambios especificados\"}"; }
    bool ok = meshSendAdminCmd(targetId, cmd);
    code = ok ? 200 : 500;
    return ok ? "{\"ok\":true,\"queued\":true}" : "{\"error\":\"Cola llena\"}";
  }

  if (path == "/api/admin/auth") {
    if (role < ROLE_ADMIN) { code = 403; return "{\"error\":\"Requiere Modo Administrador\"}"; }
    NodeConfig cfg;
    meshGetConfig(cfg);
    String ap, vp, req;
    getFormParam(body, "adminPass",    ap);
    getFormParam(body, "viewerPass",   vp);
    bool rLog = getFormParam(body, "requireLogin", req) ? (req == "1") : cfg.requireLogin;
    meshUpdateAuthConfig(ap.length() >= 4 ? ap.c_str() : nullptr,
                         vp.length() >= 4 ? vp.c_str() : nullptr,
                         rLog);
    return "{\"ok\":true}";
  }

  /* --- /api/admin/user (Permisos individuales o Borrar cuenta) ------- */
  if (path == "/api/admin/user") {
    if (role < ROLE_ADMIN) { code = 403; return "{\"error\":\"Requiere Modo Administrador\"}"; }
    String carnet, delStr, permsStr;
    getFormParam(body, "carnet", carnet);
    getFormParam(body, "delete", delStr);
    getFormParam(body, "perms",  permsStr);
    carnet.trim();
    if (!carnet.length()) { code = 400; return "{\"error\":\"Falta carnet\"}"; }

    if (delStr == "1") {
      if (!storageDeleteUser(carnet.c_str())) {
        code = 404;
        return "{\"error\":\"Cuenta no encontrada\"}";
      }
      revokeUserSessions(carnet.c_str());
      meshBroadcastUser(carnet.c_str(), "", 0, 0, false);
      return "{\"ok\":true,\"deleted\":true}";
    }

    uint8_t perms = (uint8_t)(permsStr.toInt() & 0x0F);
    UserAccount updated;
    if (!storageSetUserPerms(carnet.c_str(), perms, &updated)) {
      code = 404;
      return "{\"error\":\"Cuenta no encontrada\"}";
    }
    meshBroadcastUser(updated.carnet, updated.name, updated.passHash, perms, true);
    return "{\"ok\":true,\"perms\":" + String(perms) + "}";
  }

  /* --- /api/admin/chat (Vaciar chat a 0, borrar por usuario o 1 msg) - */
  if (path == "/api/admin/chat") {
    if (role < ROLE_ADMIN) { code = 403; return "{\"error\":\"Requiere Modo Administrador\"}"; }
    String action, carnet, uidStr;
    getFormParam(body, "action", action);
    getFormParam(body, "carnet", carnet);
    getFormParam(body, "uid",    uidStr);
    action.trim();
    carnet.trim();

    AdminCmdPayload cmd = {};
    cmd.adminSecret = MESH_ADMIN_SECRET;

    if (action == "clear") {
      cmd.cmdMask = ACMD_CLEAR_CHAT;
      meshSendAdminCmd(MESH_DST_BROADCAST, cmd);
      return "{\"ok\":true,\"action\":\"clear\"}";
    }
    if (action == "user") {
      if (!carnet.length()) { code = 400; return "{\"error\":\"Falta carnet\"}"; }
      cmd.cmdMask = ACMD_DEL_USER_MSGS;
      strncpy(cmd.newName, carnet.c_str(), NODE_NAME_LEN - 1);
      meshSendAdminCmd(MESH_DST_BROADCAST, cmd);
      return "{\"ok\":true,\"action\":\"user\"}";
    }
    if (action == "one") {
      uint32_t uid = strtoul(uidStr.c_str(), nullptr, 10);
      ChatEntry entry = {};
      if (!uid || !chatFindByUid(uid, entry)) {
        code = 404;
        return "{\"error\":\"Mensaje no encontrado\"}";
      }
      uint32_t h = storageMsgHash(entry.fromCarnet, entry.toCarnet, entry.text);
      cmd.cmdMask       = ACMD_DEL_ONE_MSG;
      cmd.newNodeId     = entry.from;
      cmd.schedStartMin = (uint16_t)(h & 0xFFFFU);
      cmd.schedEndMin   = (uint16_t)((h >> 16) & 0xFFFFU);
      strncpy(cmd.newName, entry.fromCarnet, NODE_NAME_LEN - 1);
      meshSendAdminCmd(MESH_DST_BROADCAST, cmd);
      return "{\"ok\":true,\"action\":\"one\"}";
    }
    code = 400;
    return "{\"error\":\"Accion invalida (usa clear, user o one)\"}";
  }

  code = 404;
  return "{\"error\":\"Endpoint no encontrado\"}";
}

/* --- Entrada desde Bluetooth BLE (siempre movil/directo) ------------- */
String webBleRpcDispatch(const String &path, const String &token,
                         const String &body, int &outCode) {
  return dispatchApi(path, token, body, true, outCode);
}

/* --- Wrappers HTTP (Wi-Fi SoftAP) ------------------------------------ */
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

static void handleApiRoute(const char *route) {
  int code = 200;
  String resp = dispatchApi(route, extractHttpToken(), httpBodyFromServer(),
                            isHttpMobileClient(), code);
  sendJson(code, resp);
}

static void handleCsv() {
  SessionSlot *s = findSession(extractHttpToken());
  NodeConfig cfg; meshGetConfig(cfg);
  if (!s && cfg.requireLogin) { sendJson(401, "{\"error\":\"Autenticacion requerida\"}"); return; }
  sendCorsHeaders();
  if (!storageReadCsvToClient(&server)) sendJson(404, "{\"error\":\"Sin datos CSV todavia\"}");
}

#if ENABLE_ADMIN_OTA
static void handleOtaDone() {
  if (!g_otaAuthorized) {
    sendJson(403, "{\"ok\":false,\"error\":\"Actualizacion rechazada: requiere sesion Admin y contrasena valida.\"}");
    return;
  }
  bool ok = !Update.hasError();
  g_otaAuthorized = false;
  sendJson(ok ? 200 : 500, ok ? "{\"ok\":true,\"rebooting\":true}" : "{\"ok\":false,\"error\":\"Error al escribir firmware\"}");
  if (ok) { delay(600); ESP.restart(); }
}

static void handleOtaUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    g_otaAuthorized = false;
    SessionSlot *s = findSession(extractHttpToken());
    NodeConfig cfg; meshGetConfig(cfg);
    String pass = server.arg("pass");
    if (!s || s->role < ROLE_ADMIN || !pass.equals(cfg.adminPass)) {
      Serial.println("[OTA] BLOQUEADO: intento de carga sin credenciales Admin validas");
      return;
    }
    g_otaAuthorized = true;
    Serial.printf("[OTA] Autorizado por Admin: %s\n", up.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
      g_otaAuthorized = false;
    }
  } else if (up.status == UPLOAD_FILE_WRITE && g_otaAuthorized) {
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      Update.printError(Serial);
      g_otaAuthorized = false;
    }
  } else if (up.status == UPLOAD_FILE_END && g_otaAuthorized) {
    if (!Update.end(true)) {
      Update.printError(Serial);
      g_otaAuthorized = false;
    } else {
      Serial.printf("[OTA] Firmware escrito OK (%u bytes)\n", (unsigned)up.totalSize);
    }
  }
}
#endif

/* ------------------------------------------------------------------ */
void webBegin() {
  memset(g_sessions, 0, sizeof(g_sessions));

  String ssid = String(AP_SSID_PREFIX) + String(meshMyId());
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssid.c_str(), AP_PASSWORD, MESH_WIFI_CHANNEL);

  const char *hdrKeys[] = {"X-Auth-Token", "Authorization", "User-Agent"};
  server.collectHeaders(hdrKeys, 3);

#if ENABLE_CAPTIVE_PORTAL
  dnsServer.start(53, "*", WiFi.softAPIP());
#endif

  server.on("/",                      HTTP_GET,  handleRoot);
  server.on("/index.html",            HTTP_GET,  handleRoot);
  server.on("/monitor",               HTTP_GET,  handleRoot);
  server.on("/icon.svg",              HTTP_GET,  handleIcon);
  server.on("/apple-touch-icon.png",  HTTP_GET,  []() {
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.send_P(200, "image/png", reinterpret_cast<const char *>(APP_ICON_PNG), APP_ICON_PNG_LEN);
  });
  server.on("/api/info",          HTTP_GET,  []() { handleApiRoute("/api/info"); });
  server.on("/api/register",      HTTP_POST, []() { handleApiRoute("/api/register"); });
  server.on("/api/login",         HTTP_POST, []() { handleApiRoute("/api/login"); });
  server.on("/api/logout",        HTTP_POST, []() { handleApiRoute("/api/logout"); });
  server.on("/api/state",         HTTP_GET,  []() { handleApiRoute("/api/state"); });
  server.on("/api/msg",           HTTP_POST, []() { handleApiRoute("/api/msg"); });
  server.on("/api/sync",          HTTP_POST, []() { handleApiRoute("/api/sync"); });
  server.on("/api/ping",          HTTP_POST, []() { handleApiRoute("/api/ping"); });
  server.on("/api/install/start", HTTP_POST, []() { handleApiRoute("/api/install/start"); });
  server.on("/api/install/stop",  HTTP_POST, []() { handleApiRoute("/api/install/stop"); });
  server.on("/api/install",       HTTP_GET,  []() { handleApiRoute("/api/install"); });
  server.on("/api/time",          HTTP_POST, []() { handleApiRoute("/api/time"); });
  server.on("/api/admin/node",    HTTP_POST, []() { handleApiRoute("/api/admin/node"); });
  server.on("/api/admin/auth",    HTTP_POST, []() { handleApiRoute("/api/admin/auth"); });
  server.on("/api/admin/user",    HTTP_POST, []() { handleApiRoute("/api/admin/user"); });
  server.on("/api/admin/chat",    HTTP_POST, []() { handleApiRoute("/api/admin/chat"); });
  server.on("/api/csv",           HTTP_GET,  handleCsv);
#if ENABLE_ADMIN_OTA
  server.on("/api/admin/ota",     HTTP_POST, handleOtaDone, handleOtaUpload);
#endif

  server.on("/generate_204",        handleCaptiveRedirect);
  server.on("/hotspot-detect.html", handleCaptiveRedirect);
  server.on("/fwlink",              handleCaptiveRedirect);

  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) { handleOptions(); return; }
    if (server.uri().startsWith("/api/")) sendJson(404, "{\"error\":\"Endpoint no encontrado\"}");
    else handleCaptiveRedirect();
  });

  server.begin();
  Serial.printf("[API] SoftAP \"%s\" (pass: %s) | Canal %u -> http://%s/\n",
                ssid.c_str(), AP_PASSWORD, MESH_WIFI_CHANNEL,
                WiFi.softAPIP().toString().c_str());
  Serial.printf("[API] Admin: %s / %s | Estudiantes: registro por Carnet + Nombre\n",
                DEFAULT_ADMIN_USER, DEFAULT_ADMIN_PASS);
}

void webHandle() {
#if ENABLE_CAPTIVE_PORTAL
  dnsServer.processNextRequest();
#endif
  server.handleClient();
}
