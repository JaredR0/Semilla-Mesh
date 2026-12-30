/* =====================================================================
 *  storage.cpp  —  LittleFS + MicroSD 32GB (Servidor) + Usuarios/DM + NVS
 * ===================================================================== */
#include "config.h"
#include "storage.h"

#include <LittleFS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>
#if defined(PIN_SDMMC_CLK) && defined(SOC_SDMMC_HOST_SUPPORTED)
  #include <SD_MMC.h>
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static SemaphoreHandle_t muxFS    = nullptr;
static bool              fsOk     = false;
static bool              sdOk     = false;
static bool              sdUseMmc = false;
static fs::FS           *sdFS     = nullptr;
static uint32_t          headIdx  = 0;
static uint32_t          tailIdx  = 0;
static uint16_t          g_savedMsgCount = 0;

static UserAccount       g_users[MAX_USERS_CACHE];
static uint8_t           g_userCount = 0;

static NodeSyncCursor    g_cursors[MAX_SYNC_CURSORS];
static uint8_t           g_cursorCount = 0;

#if CONFIG_IDF_TARGET_ESP32
  static SPIClass spiSD(VSPI);
#else
  static SPIClass spiSD(FSPI);
#endif

static bool lockFS(TickType_t ticks = pdMS_TO_TICKS(300)) {
  if (!muxFS) return false;
  return xSemaphoreTake(muxFS, ticks) == pdTRUE;
}

static void unlockFS() {
  if (muxFS) xSemaphoreGive(muxFS);
}

/* --- Hash FNV-1a 32-bit para contrasenas ----------------------------- */
uint32_t storageHashPass(const char *pass) {
  uint32_t h = 2166136261UL;
  if (!pass) return h;
  for (const uint8_t *p = (const uint8_t *)pass; *p; p++) {
    h ^= *p;
    h *= 16777619UL;
  }
  return h;
}

static void saveHeadUnlocked() {
  File f = LittleFS.open(HEAD_FILE, "w");
  if (f) { f.write((uint8_t *)&headIdx, sizeof(headIdx)); f.close(); }
}

static void loadHeadUnlocked() {
  File f = LittleFS.open(HEAD_FILE, "r");
  if (f && f.size() == sizeof(headIdx)) f.read((uint8_t *)&headIdx, sizeof(headIdx));
  if (f) f.close();
}

static void loadUsersFromFsUnlocked(fs::FS &fs, const char *path) {
  File f = fs.open(path, "r");
  if (!f) return;
  UserAccount u;
  while (f.read((uint8_t *)&u, sizeof(u)) == sizeof(u)) {
    if (!u.active || !u.carnet[0]) continue;
    u.carnet[CARNET_LEN - 1] = '\0';
    u.name[NODE_NAME_LEN - 1] = '\0';
    if ((u.perms & UPERM_EXPLICIT_BIT) == 0) u.perms = UPERM_DEFAULT | UPERM_EXPLICIT_BIT;
    bool found = false;
    for (uint8_t i = 0; i < g_userCount; i++) {
      if (strcasecmp(g_users[i].carnet, u.carnet) == 0) {
        g_users[i] = u;
        found = true;
        break;
      }
    }
    if (!found && g_userCount < MAX_USERS_CACHE) {
      g_users[g_userCount++] = u;
    }
  }
  f.close();
}

static void persistUsersUnlocked() {
  // Si hay MicroSD activa, guardar exclusivamente en SD para no llenar la flash interna
  if (sdOk && sdFS) {
    if (!sdFS->exists(SD_DIR)) sdFS->mkdir(SD_DIR);
    File f = sdFS->open(SD_USERS_FILE, FILE_WRITE);
    if (f) {
      for (uint8_t i = 0; i < g_userCount; i++) {
        f.write((const uint8_t *)&g_users[i], sizeof(UserAccount));
      }
      f.close();
    }
    return;
  }
  if (fsOk) {
    File f = LittleFS.open(USERS_FILE, "w");
    if (f) {
      for (uint8_t i = 0; i < g_userCount; i++) {
        f.write((const uint8_t *)&g_users[i], sizeof(UserAccount));
      }
      f.close();
    }
  }
}

static void loadCursorsUnlocked() {
  g_cursorCount = 0;
  memset(g_cursors, 0, sizeof(g_cursors));
  if (!sdOk || !sdFS || !sdFS->exists(SD_CURSORS_FILE)) return;
  File f = sdFS->open(SD_CURSORS_FILE, FILE_READ);
  if (!f) return;
  while (g_cursorCount < MAX_SYNC_CURSORS &&
         f.read((uint8_t *)&g_cursors[g_cursorCount], sizeof(NodeSyncCursor)) == sizeof(NodeSyncCursor)) {
    if (g_cursors[g_cursorCount].nodeId != 0) g_cursorCount++;
  }
  f.close();
}

static void persistCursorsUnlocked() {
  if (!sdOk || !sdFS) return;
  if (!sdFS->exists(SD_DIR)) sdFS->mkdir(SD_DIR);
  File f = sdFS->open(SD_CURSORS_FILE, FILE_WRITE);
  if (!f) return;
  for (uint8_t i = 0; i < g_cursorCount; i++) {
    f.write((const uint8_t *)&g_cursors[i], sizeof(NodeSyncCursor));
  }
  f.close();
}

static void copyFileUnlocked(fs::FS &srcFs, const char *srcPath, fs::FS &dstFs, const char *dstPath) {
  File src = srcFs.open(srcPath, FILE_READ);
  if (!src) return;
  File dst = dstFs.open(dstPath, FILE_WRITE);
  if (!dst) { src.close(); return; }
  uint8_t buf[256];
  while (src.available()) {
    size_t n = src.read(buf, sizeof(buf));
    if (n > 0) dst.write(buf, n);
  }
  dst.close();
  src.close();
}

/* ------------------------------------------------------------------ */
bool storageBegin() {
  if (!muxFS) muxFS = xSemaphoreCreateMutex();
  if (!lockFS(pdMS_TO_TICKS(1500))) return false;

  // 1. Montar LittleFS interno
  if (!LittleFS.begin(true)) {
    Serial.println("[FS] ERROR: no se pudo montar LittleFS");
    fsOk = false;
  } else {
    fsOk = true;
  }

#if FORMAT_ON_BOOT
  if (fsOk) {
    LittleFS.remove(BUFFER_FILE);
    LittleFS.remove(HEAD_FILE);
    LittleFS.remove(LOG_FILE);
    LittleFS.remove(USERS_FILE);
    LittleFS.remove(MSGS_FILE);
    headIdx = tailIdx = 0;
    Serial.println("[FS] FORMATEADO");
  }
#endif

  // Mantener desactivado NSS del radio LoRa SX1276 en el bus FSPI si esta soldado
#ifdef PIN_LORA_NSS
  pinMode(PIN_LORA_NSS, OUTPUT);
  digitalWrite(PIN_LORA_NSS, HIGH);
#endif

  // 2. Auto-detectar MicroSD: ranura integrada SD_MMC (38/39/40)
#if ENABLE_SD_SERVER
  sdOk = false;
  sdUseMmc = false;
  sdFS = nullptr;

#if defined(PIN_SDMMC_CLK) && defined(SOC_SDMMC_HOST_SUPPORTED)
  SD_MMC.setPins(PIN_SDMMC_CLK, PIN_SDMMC_CMD, PIN_SDMMC_D0);
  if (SD_MMC.begin("/sdcard", true, true, SDMMC_FREQ_DEFAULT)) {
    if (SD_MMC.cardType() != CARD_NONE) {
      sdOk = true;
      sdUseMmc = true;
      sdFS = &SD_MMC;
      if (!sdFS->exists(SD_DIR)) sdFS->mkdir(SD_DIR);
      Serial.printf("[SD] MICROSD INTEGRADA (SD_MMC 38/39/40) -> SERVIDOR HUB! (%lu MB total)\n",
                    (unsigned long)(SD_MMC.cardSize() / (1024ULL * 1024ULL)));
    }
  }
#endif

#if ENABLE_SD_SPI_FALLBACK
  if (!sdOk) {
    spiSD.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
    if (SD.begin(PIN_SD_CS, spiSD, 10000000UL, "/sd", 5, true)) {
      if (SD.cardType() != CARD_NONE) {
        sdOk = true;
        sdUseMmc = false;
        sdFS = &SD;
        if (!sdFS->exists(SD_DIR)) sdFS->mkdir(SD_DIR);
        Serial.printf("[SD] MICROSD SPI DETECTADA -> SERVIDOR HUB! (%lu MB total)\n",
                      (unsigned long)(SD.cardSize() / (1024ULL * 1024ULL)));
      }
    }
  }
#endif
  if (!sdOk) {
    Serial.println("[SD] Sin MicroSD conectada -> modo Semilla estandar (LittleFS)");
  }
#endif

  // 3. Cargar indices de buffer, usuarios y conteo de mensajes
  if (fsOk) {
    loadHeadUnlocked();
    File f = LittleFS.open(BUFFER_FILE, "r");
    tailIdx = f ? (f.size() / sizeof(StorageRecord)) : 0;
    if (f) f.close();
    if (headIdx > tailIdx) headIdx = tailIdx;
  }

  g_userCount = 0;
  memset(g_users, 0, sizeof(g_users));
  bool hadFsUsers = fsOk && LittleFS.exists(USERS_FILE);
  if (fsOk) loadUsersFromFsUnlocked(LittleFS, USERS_FILE);
  if (sdOk && sdFS) {
    loadUsersFromFsUnlocked(*sdFS, SD_USERS_FILE);
    // Migracion automatica LittleFS -> MicroSD al insertar una SD para liberar flash interna
    if (hadFsUsers && g_userCount > 0) {
      persistUsersUnlocked();
      LittleFS.remove(USERS_FILE);
      Serial.printf("[SD] Migradas %u cuentas de LittleFS -> MicroSD\n", g_userCount);
    }
    if (fsOk && LittleFS.exists(MSGS_FILE)) {
      if (!sdFS->exists(SD_MSGS_FILE)) {
        copyFileUnlocked(LittleFS, MSGS_FILE, *sdFS, SD_MSGS_FILE);
        Serial.println("[SD] Migrado historial de mensajes LittleFS -> MicroSD");
      }
      LittleFS.remove(MSGS_FILE);
    }
    if (fsOk && LittleFS.exists(LOG_FILE)) {
      if (!sdFS->exists(SD_LOG_FILE)) {
        copyFileUnlocked(LittleFS, LOG_FILE, *sdFS, SD_LOG_FILE);
        Serial.println("[SD] Migrado datalog CSV LittleFS -> MicroSD");
      }
      LittleFS.remove(LOG_FILE);
    }
    loadCursorsUnlocked();
  }

  // Contar mensajes respaldados
  g_savedMsgCount = 0;
  if (sdOk && sdFS && sdFS->exists(SD_MSGS_FILE)) {
    File mf = sdFS->open(SD_MSGS_FILE, FILE_READ);
    if (mf) { g_savedMsgCount = (uint16_t)(mf.size() / sizeof(SavedMessage)); mf.close(); }
  } else if (fsOk && LittleFS.exists(MSGS_FILE)) {
    File mf = LittleFS.open(MSGS_FILE, "r");
    if (mf) { g_savedMsgCount = (uint16_t)(mf.size() / sizeof(SavedMessage)); mf.close(); }
  }

  uint32_t freeB = fsOk ? (LittleFS.totalBytes() - LittleFS.usedBytes()) : 0;
  unlockFS();

  Serial.printf("[FS] Listo | SD=%s | Usuarios=%u | Msgs=%u | LibreFS=%lu B\n",
                sdOk ? "SERVIDOR-OK" : "NO", g_userCount, g_savedMsgCount, (unsigned long)freeB);
  return fsOk;
}

/* --- Estado SD ------------------------------------------------------- */
bool storageHasSd() { return sdOk; }

uint32_t storageSdTotalMB() {
  if (!sdOk || !lockFS(pdMS_TO_TICKS(100))) return 0;
  uint64_t bytes = 0;
#if defined(PIN_SDMMC_CLK) && defined(SOC_SDMMC_HOST_SUPPORTED)
  if (sdUseMmc) bytes = SD_MMC.totalBytes();
  else
#endif
  bytes = SD.totalBytes();
  uint32_t mb = (uint32_t)(bytes / (1024ULL * 1024ULL));
  unlockFS();
  return mb;
}

uint32_t storageSdUsedMB() {
  if (!sdOk || !lockFS(pdMS_TO_TICKS(100))) return 0;
  uint64_t bytes = 0;
#if defined(PIN_SDMMC_CLK) && defined(SOC_SDMMC_HOST_SUPPORTED)
  if (sdUseMmc) bytes = SD_MMC.usedBytes();
  else
#endif
  bytes = SD.usedBytes();
  uint32_t mb = (uint32_t)(bytes / (1024ULL * 1024ULL));
  unlockFS();
  return mb;
}

/* --- Buffer & CSV ---------------------------------------------------- */
uint32_t storageFreeBytes() {
  if (!fsOk || !lockFS()) return 0;
  uint32_t freeB = LittleFS.totalBytes() - LittleFS.usedBytes();
  unlockFS();
  return freeB;
}

uint32_t storagePending() {
  if (!lockFS(pdMS_TO_TICKS(50))) return 0;
  uint32_t p = (tailIdx > headIdx) ? (tailIdx - headIdx) : 0;
  unlockFS();
  return p;
}

bool storageBuffer(const StorageRecord &rec) {
  if (!fsOk || !lockFS()) return false;
  if ((tailIdx - headIdx) >= MAX_BUFFERED_PKTS) { unlockFS(); return false; }
  File f = LittleFS.open(BUFFER_FILE, "a");
  if (!f) { unlockFS(); return false; }
  size_t w = f.write((const uint8_t *)&rec, sizeof(StorageRecord));
  f.close();
  if (w == sizeof(StorageRecord)) { tailIdx++; unlockFS(); return true; }
  unlockFS();
  return false;
}

bool storagePop(StorageRecord &out) {
  if (!fsOk || !lockFS()) return false;
  if (tailIdx <= headIdx) { unlockFS(); return false; }
  File f = LittleFS.open(BUFFER_FILE, "r");
  if (!f) { unlockFS(); return false; }
  bool ok = f.seek(headIdx * sizeof(StorageRecord)) &&
            (f.read((uint8_t *)&out, sizeof(StorageRecord)) == sizeof(StorageRecord));
  f.close();
  if (!ok) { unlockFS(); return false; }
  headIdx++;
  saveHeadUnlocked();
  if (headIdx >= tailIdx) {
    LittleFS.remove(BUFFER_FILE);
    LittleFS.remove(HEAD_FILE);
    headIdx = tailIdx = 0;
  }
  out.data.sensorFlags |= FLAG_REPLAYED;
  unlockFS();
  return true;
}

static void writeCsvLine(File &f, bool writeHdr, const StorageRecord &rec) {
  if (writeHdr) {
    f.println("uptime_s,node,seq,rssi_dBm,hops,temp_C,hum_pct,pres_hPa,vib_mg,"
              "pm25,pm10,vrms_V,irms_A,uv,pH,mq135_mV,vbat_mV,sim,flags");
  }
  const TelemetryPayload &d = rec.data;
  f.printf("%lu,%u,%u,%d,%u,%.2f,%.2f,%.1f,%u,%u,%u,%.1f,%.3f,%.2f,%.2f,%u,%u,%u,0x%02X\n",
           (unsigned long)d.uptime_s, rec.nodeId, rec.seq, (int)rec.rssi, rec.hops,
           d.temp_c100 / 100.0f, d.hum_x100 / 100.0f, d.pres_hpa10 / 10.0f,
           d.vib_mg, d.pm25, d.pm10, d.vrms_x10 / 10.0f, d.irms_x100 / 100.0f,
           d.uv_x100 / 100.0f, d.ph_x100 / 100.0f, d.mq135_raw,
           (unsigned)d.vbat_x50 * 50, d.simulated, d.sensorFlags);
}

void storageLogCsv(const StorageRecord &rec) {
  if (!lockFS()) return;

  // Si hay MicroSD activa, escribir SOLO en la MicroSD para no llenar la flash interna
  if (sdOk && sdFS) {
    bool nuevo = !sdFS->exists(SD_LOG_FILE);
    File f = sdFS->open(SD_LOG_FILE, FILE_APPEND);
    if (f) { writeCsvLine(f, nuevo, rec); f.close(); }
    unlockFS();
    return;
  }

  if (fsOk) {
    if (LittleFS.exists(LOG_FILE)) {
      File chk = LittleFS.open(LOG_FILE, "r");
      bool tooBig = (chk && chk.size() > 524288UL);
      if (chk) chk.close();
      if (tooBig) LittleFS.remove(LOG_FILE);
    }
    bool nuevo = !LittleFS.exists(LOG_FILE);
    File f = LittleFS.open(LOG_FILE, "a");
    if (f) { writeCsvLine(f, nuevo, rec); f.close(); }
  }

  unlockFS();
}

bool storageReadCsvToClient(void *webServerPtr) {
  WebServer *srv = static_cast<WebServer *>(webServerPtr);
  if (!srv || !lockFS(pdMS_TO_TICKS(1000))) return false;

  File f;
  if (sdOk && sdFS && sdFS->exists(SD_LOG_FILE)) {
    f = sdFS->open(SD_LOG_FILE, FILE_READ);
  } else if (fsOk) {
    f = LittleFS.open(LOG_FILE, "r");
  }
  if (!f) { unlockFS(); return false; }
  srv->sendHeader("Content-Disposition", "attachment; filename=semilla_v3.csv");
  srv->streamFile(f, "text/csv");
  f.close();
  unlockFS();
  return true;
}

/* --- Base de Datos de Cuentas (Carnet + Nombre + PassHash + Permisos) - */
bool storageUpsertUser(const char *carnet, const char *name, uint32_t passHash,
                       bool allowOverwrite, uint8_t perms) {
  if (!carnet || !carnet[0] || !name || !name[0]) return false;
  if (!lockFS()) return false;

  uint8_t normPerms = (perms & 0x0F) | UPERM_EXPLICIT_BIT;

  for (uint8_t i = 0; i < g_userCount; i++) {
    if (strcasecmp(g_users[i].carnet, carnet) == 0) {
      if (!allowOverwrite && g_users[i].passHash != passHash) {
        unlockFS();
        return false; // carnet ya registrado con otra clave
      }
      strncpy(g_users[i].name, name, NODE_NAME_LEN - 1);
      g_users[i].name[NODE_NAME_LEN - 1] = '\0';
      g_users[i].passHash = passHash;
      g_users[i].active   = 1;
      if (allowOverwrite) g_users[i].perms = normPerms;
      persistUsersUnlocked();
      unlockFS();
      return true;
    }
  }

  if (g_userCount >= MAX_USERS_CACHE) { unlockFS(); return false; }
  UserAccount &u = g_users[g_userCount++];
  memset(&u, 0, sizeof(u));
  strncpy(u.carnet, carnet, CARNET_LEN - 1);
  strncpy(u.name,   name,   NODE_NAME_LEN - 1);
  u.passHash = passHash;
  u.active   = 1;
  u.perms    = normPerms;
  persistUsersUnlocked();
  unlockFS();
  return true;
}

bool storageSetUserPerms(const char *carnet, uint8_t perms, UserAccount *outUpdated) {
  if (!carnet || !carnet[0] || !lockFS()) return false;
  for (uint8_t i = 0; i < g_userCount; i++) {
    if (g_users[i].active && strcasecmp(g_users[i].carnet, carnet) == 0) {
      g_users[i].perms = (perms & 0x0F) | UPERM_EXPLICIT_BIT;
      if (outUpdated) *outUpdated = g_users[i];
      persistUsersUnlocked();
      unlockFS();
      return true;
    }
  }
  unlockFS();
  return false;
}

bool storageDeleteUser(const char *carnet) {
  if (!carnet || !carnet[0] || !lockFS()) return false;
  for (uint8_t i = 0; i < g_userCount; i++) {
    if (strcasecmp(g_users[i].carnet, carnet) == 0) {
      for (uint8_t j = i; j + 1 < g_userCount; j++) {
        g_users[j] = g_users[j + 1];
      }
      g_userCount--;
      memset(&g_users[g_userCount], 0, sizeof(UserAccount));
      persistUsersUnlocked();
      unlockFS();
      return true;
    }
  }
  unlockFS();
  return false;
}

bool storageAuthUser(const char *carnet, const char *pass, UserAccount &outUser) {
  if (!carnet || !carnet[0] || !lockFS()) return false;
  uint32_t h = storageHashPass(pass ? pass : "");
  for (uint8_t i = 0; i < g_userCount; i++) {
    if (g_users[i].active && strcasecmp(g_users[i].carnet, carnet) == 0) {
      if (g_users[i].passHash == h) {
        outUser = g_users[i];
        unlockFS();
        return true;
      }
      unlockFS();
      return false;
    }
  }
  unlockFS();
  return false;
}

bool storageFindUser(const char *carnet, UserAccount &outUser) {
  if (!carnet || !carnet[0] || !lockFS()) return false;
  for (uint8_t i = 0; i < g_userCount; i++) {
    if (g_users[i].active && strcasecmp(g_users[i].carnet, carnet) == 0) {
      outUser = g_users[i];
      unlockFS();
      return true;
    }
  }
  unlockFS();
  return false;
}

uint8_t storageListUsers(UserAccount *outArr, uint8_t maxCount) {
  if (!outArr || maxCount == 0 || !lockFS()) return 0;
  uint8_t n = (g_userCount < maxCount) ? g_userCount : maxCount;
  for (uint8_t i = 0; i < n; i++) outArr[i] = g_users[i];
  unlockFS();
  return n;
}

uint8_t storageUserCount() { return g_userCount; }

/* --- Respaldo Persistente de Mensajes (SD 32GB + LittleFS) ----------- */
uint32_t storageMsgHash(const char *fromCarnet, const char *toCarnet, const char *text) {
  uint32_t h = 2166136261UL;
  auto feed = [&](const char *s, bool lower) {
    if (!s) return;
    while (*s) {
      uint8_t c = (uint8_t)*s++;
      if (lower && c >= 'A' && c <= 'Z') c = (uint8_t)(c - 'A' + 'a');
      h ^= c;
      h *= 16777619UL;
    }
    h ^= 0x1FUL;
    h *= 16777619UL;
  };
  feed(fromCarnet, true);
  feed(toCarnet,   true);
  feed(text,       false);
  return h ? h : 1UL;
}

static uint16_t rewriteMessagesFileUnlocked(fs::FS &fsObj, const char *path,
                                            const char *tmpPath,
                                            const char *filterCarnet,
                                            uint32_t filterHash,
                                            bool byHashOnly,
                                            uint16_t &keptCount) {
  keptCount = 0;
  if (!fsObj.exists(path)) return 0;

  File src = fsObj.open(path, FILE_READ);
  if (!src) return 0;
  File dst = fsObj.open(tmpPath, FILE_WRITE);
  if (!dst) { src.close(); return 0; }

  uint16_t removed = 0;
  SavedMessage m;
  while (src.read((uint8_t *)&m, sizeof(SavedMessage)) == sizeof(SavedMessage)) {
    m.fromCarnet[CARNET_LEN - 1]    = '\0';
    m.toCarnet[CARNET_LEN - 1]      = '\0';
    m.senderName[NODE_NAME_LEN - 1] = '\0';
    m.text[CHAT_TEXT_LEN - 1]       = '\0';

    bool drop = false;
    if (byHashOnly) {
      if ((!filterCarnet || !filterCarnet[0] || strcasecmp(m.fromCarnet, filterCarnet) == 0) &&
          storageMsgHash(m.fromCarnet, m.toCarnet, m.text) == filterHash) {
        drop = true;
      }
    } else if (filterCarnet && filterCarnet[0]) {
      if (strcasecmp(m.fromCarnet, filterCarnet) == 0) drop = true;
    }

    if (drop) {
      removed++;
    } else {
      dst.write((const uint8_t *)&m, sizeof(SavedMessage));
      keptCount++;
    }
  }
  src.close();
  dst.close();

  fsObj.remove(path);
  if (keptCount > 0) {
    fsObj.rename(tmpPath, path);
  } else {
    fsObj.remove(tmpPath);
  }
  return removed;
}

static void clampCursorsAfterDeleteUnlocked(bool resetAll) {
  for (uint8_t i = 0; i < g_cursorCount; i++) {
    if (resetAll) {
      g_cursors[i].isOffline    = 0;
      g_cursors[i].lastMsgIdx   = 0;
      g_cursors[i].offlineAtIdx = 0;
    } else {
      if (g_cursors[i].lastMsgIdx > g_savedMsgCount)   g_cursors[i].lastMsgIdx   = g_savedMsgCount;
      if (g_cursors[i].offlineAtIdx > g_savedMsgCount) g_cursors[i].offlineAtIdx = g_savedMsgCount;
    }
  }
  persistCursorsUnlocked();
}

void storageClearMessages() {
  if (!lockFS()) return;
  if (sdOk && sdFS) {
    if (sdFS->exists(SD_MSGS_FILE)) sdFS->remove(SD_MSGS_FILE);
  }
  if (fsOk) {
    if (LittleFS.exists(MSGS_FILE)) LittleFS.remove(MSGS_FILE);
  }
  g_savedMsgCount = 0;
  clampCursorsAfterDeleteUnlocked(true);
  unlockFS();
}

uint16_t storageDeleteMessagesByCarnet(const char *carnet) {
  if (!carnet || !carnet[0] || !lockFS()) return 0;
  uint16_t removed = 0, kept = 0;
  if (sdOk && sdFS) {
    removed += rewriteMessagesFileUnlocked(*sdFS, SD_MSGS_FILE, "/semilla/msgs.tmp",
                                           carnet, 0, false, kept);
    g_savedMsgCount = kept;
  }
  if (fsOk && LittleFS.exists(MSGS_FILE)) {
    uint16_t fsKept = 0;
    removed += rewriteMessagesFileUnlocked(LittleFS, MSGS_FILE, "/msgs.tmp",
                                           carnet, 0, false, fsKept);
    if (!sdOk) g_savedMsgCount = fsKept;
  }
  clampCursorsAfterDeleteUnlocked(false);
  unlockFS();
  return removed;
}

bool storageDeleteMessageByHash(const char *fromCarnet, uint32_t msgHash) {
  if (msgHash == 0 || !lockFS()) return false;
  uint16_t removed = 0, kept = 0;
  if (sdOk && sdFS) {
    removed += rewriteMessagesFileUnlocked(*sdFS, SD_MSGS_FILE, "/semilla/msgs.tmp",
                                           fromCarnet, msgHash, true, kept);
    g_savedMsgCount = kept;
  }
  if (fsOk && LittleFS.exists(MSGS_FILE)) {
    uint16_t fsKept = 0;
    removed += rewriteMessagesFileUnlocked(LittleFS, MSGS_FILE, "/msgs.tmp",
                                           fromCarnet, msgHash, true, fsKept);
    if (!sdOk) g_savedMsgCount = fsKept;
  }
  clampCursorsAfterDeleteUnlocked(false);
  unlockFS();
  return removed > 0;
}

void storageAppendMessage(const SavedMessage &m) {
  if (!lockFS()) return;

  // Con MicroSD activa, guardar SOLO en SD (historial ilimitado sin desgastar flash interna)
  if (sdOk && sdFS) {
    File f = sdFS->open(SD_MSGS_FILE, FILE_APPEND);
    if (f) {
      f.write((const uint8_t *)&m, sizeof(SavedMessage));
      g_savedMsgCount = (uint16_t)(f.size() / sizeof(SavedMessage));
      f.close();
    }
    unlockFS();
    return;
  }

  if (fsOk) {
    // En LittleFS mantener un respaldo acotado (~MAX_SAVED_MSGS_FS)
    if (LittleFS.exists(MSGS_FILE)) {
      File chk = LittleFS.open(MSGS_FILE, "r");
      size_t cnt = chk ? (chk.size() / sizeof(SavedMessage)) : 0;
      if (chk) chk.close();
      if (cnt >= MAX_SAVED_MSGS_FS * 2) {
        LittleFS.remove(MSGS_FILE);
      }
    }
    File f = LittleFS.open(MSGS_FILE, "a");
    if (f) {
      f.write((const uint8_t *)&m, sizeof(SavedMessage));
      g_savedMsgCount = (uint16_t)(f.size() / sizeof(SavedMessage));
      f.close();
    }
  }

  unlockFS();
}

uint16_t storageSavedMsgCount() { return g_savedMsgCount; }

bool storageReadMessageAt(uint16_t index, SavedMessage &out) {
  if (!lockFS()) return false;
  File f;
  if (sdOk && sdFS && sdFS->exists(SD_MSGS_FILE)) {
    f = sdFS->open(SD_MSGS_FILE, FILE_READ);
  } else if (fsOk && LittleFS.exists(MSGS_FILE)) {
    f = LittleFS.open(MSGS_FILE, "r");
  }
  if (!f) { unlockFS(); return false; }

  size_t total = f.size() / sizeof(SavedMessage);
  bool ok = false;
  if (index < total && f.seek((size_t)index * sizeof(SavedMessage))) {
    ok = (f.read((uint8_t *)&out, sizeof(SavedMessage)) == sizeof(SavedMessage));
    if (ok) {
      out.fromCarnet[CARNET_LEN - 1]   = '\0';
      out.toCarnet[CARNET_LEN - 1]     = '\0';
      out.senderName[NODE_NAME_LEN - 1] = '\0';
      out.text[CHAT_TEXT_LEN - 1]      = '\0';
    }
  }
  f.close();
  unlockFS();
  return ok;
}

bool storageGetCursor(uint8_t nodeId, NodeSyncCursor &out) {
  if (nodeId == 0 || !lockFS(pdMS_TO_TICKS(80))) return false;
  for (uint8_t i = 0; i < g_cursorCount; i++) {
    if (g_cursors[i].nodeId == nodeId) {
      out = g_cursors[i];
      unlockFS();
      return true;
    }
  }
  unlockFS();
  return false;
}

void storageUpdateCursor(const NodeSyncCursor &cur, bool persistNow) {
  if (cur.nodeId == 0 || !lockFS(pdMS_TO_TICKS(150))) return;
  int idx = -1;
  for (uint8_t i = 0; i < g_cursorCount; i++) {
    if (g_cursors[i].nodeId == cur.nodeId) { idx = i; break; }
  }
  if (idx < 0) {
    if (g_cursorCount < MAX_SYNC_CURSORS) idx = g_cursorCount++;
    else idx = MAX_SYNC_CURSORS - 1;
  }
  g_cursors[idx] = cur;
  if (persistNow) persistCursorsUnlocked();
  unlockFS();
}

uint8_t storageLoadRecentMessages(SavedMessage *outArr, uint8_t maxCount) {
  if (!outArr || maxCount == 0 || !lockFS()) return 0;

  File f;
  if (sdOk && sdFS && sdFS->exists(SD_MSGS_FILE)) {
    f = sdFS->open(SD_MSGS_FILE, FILE_READ);
  } else if (fsOk && LittleFS.exists(MSGS_FILE)) {
    f = LittleFS.open(MSGS_FILE, "r");
  }
  if (!f) { unlockFS(); return 0; }

  size_t total = f.size() / sizeof(SavedMessage);
  size_t start = (total > maxCount) ? (total - maxCount) : 0;
  uint8_t loaded = 0;

  if (f.seek(start * sizeof(SavedMessage))) {
    while (loaded < maxCount &&
           f.read((uint8_t *)&outArr[loaded], sizeof(SavedMessage)) == sizeof(SavedMessage)) {
      outArr[loaded].fromCarnet[CARNET_LEN - 1] = '\0';
      outArr[loaded].toCarnet[CARNET_LEN - 1]   = '\0';
      outArr[loaded].senderName[NODE_NAME_LEN - 1] = '\0';
      outArr[loaded].text[CHAT_TEXT_LEN - 1]    = '\0';
      loaded++;
    }
  }
  f.close();
  unlockFS();
  return loaded;
}

/* --- Configuracion NVS ----------------------------------------------- */
void storageLoadConfig(NodeConfig &cfg, const char *fallbackName) {
  memset(&cfg, 0, sizeof(cfg));
  cfg.nodeIdOverride = 0;
  cfg.policyFlags    = POL_DEFAULT;
  cfg.schedStartMin  = 7 * 60;
  cfg.schedEndMin    = 19 * 60;
  cfg.requireLogin   = (DEFAULT_REQUIRE_LOGIN != 0);
  strncpy(cfg.nodeName,   fallbackName,        sizeof(cfg.nodeName) - 1);
  strncpy(cfg.adminPass,  DEFAULT_ADMIN_PASS,  sizeof(cfg.adminPass) - 1);
  strncpy(cfg.viewerPass, DEFAULT_VIEWER_PASS, sizeof(cfg.viewerPass) - 1);

  Preferences p;
  if (p.begin("semilla3", true)) {
    cfg.nodeIdOverride = p.getUChar("nid", 0);
    cfg.policyFlags    = p.getUChar("pol", cfg.policyFlags);
    cfg.schedStartMin  = p.getUShort("sStart", cfg.schedStartMin);
    cfg.schedEndMin    = p.getUShort("sEnd",   cfg.schedEndMin);
    cfg.requireLogin   = p.getBool("reqLog",   cfg.requireLogin);

    String n = p.getString("name", "");
    if (n.length() > 0) strncpy(cfg.nodeName, n.c_str(), sizeof(cfg.nodeName) - 1);
    String ap = p.getString("apass", "");
    if (ap.length() > 0) strncpy(cfg.adminPass, ap.c_str(), sizeof(cfg.adminPass) - 1);
    String vp = p.getString("vpass", "");
    if (vp.length() > 0) strncpy(cfg.viewerPass, vp.c_str(), sizeof(cfg.viewerPass) - 1);
    p.end();
  }
}

void storageSaveConfig(const NodeConfig &cfg) {
  Preferences p;
  if (p.begin("semilla3", false)) {
    p.putUChar("nid",     cfg.nodeIdOverride);
    p.putUChar("pol",     cfg.policyFlags);
    p.putUShort("sStart", cfg.schedStartMin);
    p.putUShort("sEnd",   cfg.schedEndMin);
    p.putBool("reqLog",   cfg.requireLogin);
    p.putString("name",   cfg.nodeName);
    p.putString("apass",  cfg.adminPass);
    p.putString("vpass",  cfg.viewerPass);
    p.end();
  }
}
