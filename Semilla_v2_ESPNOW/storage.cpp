/* =====================================================================
 *  storage.cpp  —  LittleFS Thread-Safe + NVS Preferences (Semilla v2.1)
 * ===================================================================== */
#include "config.h"
#include "storage.h"

#include <LittleFS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static SemaphoreHandle_t muxFS   = nullptr;
static bool              fsOk    = false;
static uint32_t          headIdx = 0;
static uint32_t          tailIdx = 0;

static bool lockFS(TickType_t ticks = pdMS_TO_TICKS(250)) {
  if (!muxFS) return false;
  return xSemaphoreTake(muxFS, ticks) == pdTRUE;
}

static void unlockFS() {
  if (muxFS) xSemaphoreGive(muxFS);
}

static void saveHeadUnlocked() {
  File f = LittleFS.open(HEAD_FILE, "w");
  if (f) {
    f.write((uint8_t *)&headIdx, sizeof(headIdx));
    f.close();
  }
}

static void loadHeadUnlocked() {
  File f = LittleFS.open(HEAD_FILE, "r");
  if (f && f.size() == sizeof(headIdx)) {
    f.read((uint8_t *)&headIdx, sizeof(headIdx));
  }
  if (f) f.close();
}

/* ------------------------------------------------------------------ */
bool storageBegin() {
  if (!muxFS) muxFS = xSemaphoreCreateMutex();
  if (!lockFS(pdMS_TO_TICKS(1000))) return false;

  if (!LittleFS.begin(true)) {
    Serial.println("[FS] ERROR: no se pudo montar LittleFS");
    fsOk = false;
    unlockFS();
    return false;
  }
  fsOk = true;

#if FORMAT_ON_BOOT
  LittleFS.remove(BUFFER_FILE);
  LittleFS.remove(HEAD_FILE);
  LittleFS.remove(LOG_FILE);
  headIdx = tailIdx = 0;
  Serial.println("[FS] FORMATEADO (pon FORMAT_ON_BOOT en 0 tras verificar)");
#endif

  loadHeadUnlocked();
  File f = LittleFS.open(BUFFER_FILE, "r");
  tailIdx = f ? (f.size() / sizeof(StorageRecord)) : 0;
  if (f) f.close();
  if (headIdx > tailIdx) headIdx = tailIdx;

  uint32_t pend  = (tailIdx > headIdx) ? (tailIdx - headIdx) : 0;
  uint32_t freeB = LittleFS.totalBytes() - LittleFS.usedBytes();
  unlockFS();

  Serial.printf("[FS] LittleFS listo | Pendientes=%lu | Libre=%lu B\n",
                (unsigned long)pend, (unsigned long)freeB);
  return true;
}

/* ------------------------------------------------------------------ */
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
  if (w == sizeof(StorageRecord)) {
    tailIdx++;
    unlockFS();
    return true;
  }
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

void storageLogCsv(const StorageRecord &rec) {
  if (!fsOk || !lockFS()) return;

  if (LittleFS.exists(LOG_FILE)) {
    File chk = LittleFS.open(LOG_FILE, "r");
    bool tooBig = (chk && chk.size() > 524288UL);
    if (chk) chk.close();
    if (tooBig) LittleFS.remove(LOG_FILE);
  }

  bool nuevo = !LittleFS.exists(LOG_FILE);
  File f = LittleFS.open(LOG_FILE, "a");
  if (!f) { unlockFS(); return; }

  if (nuevo) {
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
  f.close();
  unlockFS();
}

bool storageReadCsvToClient(void *webServerPtr) {
  WebServer *srv = static_cast<WebServer *>(webServerPtr);
  if (!srv || !fsOk || !lockFS(pdMS_TO_TICKS(1000))) return false;

  File f = LittleFS.open(LOG_FILE, "r");
  if (!f) { unlockFS(); return false; }
  srv->sendHeader("Content-Disposition", "attachment; filename=semilla_v2.csv");
  srv->streamFile(f, "text/csv");
  f.close();
  unlockFS();
  return true;
}

/* ------------------------------------------------------------------ *
 *  Configuracion persistente NVS (Preferences)
 * ------------------------------------------------------------------ */
void storageLoadConfig(NodeConfig &cfg, const char *fallbackName) {
  memset(&cfg, 0, sizeof(cfg));
  cfg.nodeIdOverride = 0;
  cfg.policyFlags    = POL_DEFAULT | (SIMULATE_SENSORS_BOOT ? POL_SIM_MODE : 0);
  cfg.schedStartMin  = 7 * 60;    // 07:00
  cfg.schedEndMin    = 19 * 60;   // 19:00
  cfg.requireLogin   = (DEFAULT_REQUIRE_LOGIN != 0);
  strncpy(cfg.nodeName,   fallbackName,        sizeof(cfg.nodeName) - 1);
  strncpy(cfg.adminPass,  DEFAULT_ADMIN_PASS,  sizeof(cfg.adminPass) - 1);
  strncpy(cfg.viewerPass, DEFAULT_VIEWER_PASS, sizeof(cfg.viewerPass) - 1);

  Preferences p;
  if (p.begin("semilla2", true)) {
    cfg.nodeIdOverride = p.getUChar("nid", 0);
    cfg.policyFlags    = p.getUChar("pol", cfg.policyFlags);
    cfg.schedStartMin  = p.getUShort("sStart", cfg.schedStartMin);
    cfg.schedEndMin    = p.getUShort("sEnd",   cfg.schedEndMin);
    cfg.requireLogin   = p.getBool("reqLog",   cfg.requireLogin);

    String n = p.getString("name", "");
    if (n.length() > 0) {
      strncpy(cfg.nodeName, n.c_str(), sizeof(cfg.nodeName) - 1);
      cfg.nodeName[sizeof(cfg.nodeName) - 1] = '\0';
    }
    String ap = p.getString("apass", "");
    if (ap.length() > 0) {
      strncpy(cfg.adminPass, ap.c_str(), sizeof(cfg.adminPass) - 1);
      cfg.adminPass[sizeof(cfg.adminPass) - 1] = '\0';
    }
    String vp = p.getString("vpass", "");
    if (vp.length() > 0) {
      strncpy(cfg.viewerPass, vp.c_str(), sizeof(cfg.viewerPass) - 1);
      cfg.viewerPass[sizeof(cfg.viewerPass) - 1] = '\0';
    }
    p.end();
  }
}

void storageSaveConfig(const NodeConfig &cfg) {
  Preferences p;
  if (p.begin("semilla2", false)) {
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
