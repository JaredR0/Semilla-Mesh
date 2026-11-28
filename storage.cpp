/* =====================================================================
 *  storage.cpp  —  Data Logger autonomo
 *
 *  El buffer es una cola FIFO en un archivo binario. Se mantiene un
 *  indice de lectura en un archivo aparte para no reescribir todo el
 *  buffer en cada extraccion (la flash tiene ciclos de borrado finitos).
 *  Cuando la cola se vacia, ambos archivos se truncan.
 * ===================================================================== */
#include "config.h"
#include "storage.h"
#include <LittleFS.h>

static bool     fsOk    = false;
static uint32_t headIdx = 0;      // paquetes ya consumidos
static uint32_t tailIdx = 0;      // paquetes escritos

static void saveHead() {
  File f = LittleFS.open(HEAD_FILE, "w");
  if (f) { f.write((uint8_t *)&headIdx, sizeof(headIdx)); f.close(); }
}

static void loadHead() {
  File f = LittleFS.open(HEAD_FILE, "r");
  if (f && f.size() == sizeof(headIdx)) {
    f.read((uint8_t *)&headIdx, sizeof(headIdx));
  }
  if (f) f.close();
}

/* ------------------------------------------------------------------ */
bool storageBegin() {
  // true => formatea si el montaje falla (primer arranque)
  if (!LittleFS.begin(true)) {
    Serial.println("[FS] ERROR: no se pudo montar LittleFS");
    fsOk = false;
    return false;
  }
  fsOk = true;

#if FORMAT_ON_BOOT
  /* Borrado controlado: limpia los datos sin tocar la tabla de
     particiones. Mucho mas seguro que "Erase All Flash".          */
  LittleFS.remove(BUFFER_FILE);
  LittleFS.remove(HEAD_FILE);
  LittleFS.remove(LOG_FILE);
  headIdx = 0;
  tailIdx = 0;
  Serial.println("[FS] ================================================");
  Serial.println("[FS] FORMATEADO: buffer, indice y CSV borrados");
  Serial.println("[FS] >>> Pon FORMAT_ON_BOOT en 0 y vuelve a grabar <<<");
  Serial.println("[FS] ================================================");
#endif

  loadHead();

  File f = LittleFS.open(BUFFER_FILE, "r");
  tailIdx = f ? (f.size() / sizeof(SemillaPacket)) : 0;
  if (f) f.close();

  if (headIdx > tailIdx) headIdx = tailIdx;   // consistencia

  Serial.printf("[FS] LittleFS montado. Pendientes: %u  Libre: %u B\n",
                storagePending(), storageFreeBytes());
  return true;
}

/* ------------------------------------------------------------------ */
uint32_t storageFreeBytes() {
  if (!fsOk) return 0;
  return LittleFS.totalBytes() - LittleFS.usedBytes();
}

/* ------------------------------------------------------------------ */
uint32_t storagePending() {
  return (tailIdx > headIdx) ? (tailIdx - headIdx) : 0;
}

/* ------------------------------------------------------------------ */
bool storageBuffer(const SemillaPacket &pkt) {
  if (!fsOk) return false;

  if (storagePending() >= MAX_BUFFERED_PKTS) {
    Serial.println("[FS] Buffer lleno: se descarta el paquete mas nuevo");
    return false;
  }

  File f = LittleFS.open(BUFFER_FILE, "a");
  if (!f) return false;
  f.write((const uint8_t *)&pkt, sizeof(SemillaPacket));
  f.close();
  tailIdx++;
  return true;
}

/* ------------------------------------------------------------------ */
bool storagePop(SemillaPacket &out) {
  if (!fsOk || storagePending() == 0) return false;

  File f = LittleFS.open(BUFFER_FILE, "r");
  if (!f) return false;

  if (!f.seek(headIdx * sizeof(SemillaPacket))) { f.close(); return false; }
  size_t n = f.read((uint8_t *)&out, sizeof(SemillaPacket));
  f.close();

  if (n != sizeof(SemillaPacket)) return false;

  headIdx++;
  saveHead();

  // Cola vacia: se recupera el espacio de una sola vez
  if (headIdx >= tailIdx) {
    LittleFS.remove(BUFFER_FILE);
    LittleFS.remove(HEAD_FILE);
    headIdx = tailIdx = 0;
    Serial.println("[FS] Buffer drenado por completo");
  }

  out.flags |= FLAG_REPLAYED;   // marca de paquete diferido
  return true;
}

/* ------------------------------------------------------------------ */
void storageLogCsv(const SemillaPacket &pkt) {
  if (!fsOk) return;

  bool nuevo = !LittleFS.exists(LOG_FILE);
  File f = LittleFS.open(LOG_FILE, "a");
  if (!f) return;

  if (nuevo) {
    f.println("uptime_s,node,seq,temp_C,hum_pct,pres_hPa,vib_mg,"
              "pm25,pm10,vrms_V,irms_A,uv,pH,mq135_mV,vbat_mV,flags");
  }

  f.printf("%lu,%u,%u,%.2f,%.2f,%.1f,%u,%u,%u,%.1f,%.3f,%.2f,%.2f,%u,%u,0x%02X\n",
           (unsigned long)pkt.uptime_s, pkt.nodeId, pkt.seq,
           pkt.temp_c100 / 100.0f, pkt.hum_x100 / 100.0f,
           pkt.pres_hpa10 / 10.0f, pkt.vib_mg,
           pkt.pm25, pkt.pm10,
           pkt.vrms_x10 / 10.0f, pkt.irms_x100 / 100.0f,
           pkt.uv_x100 / 100.0f, pkt.ph_x100 / 100.0f,
           pkt.mq135_raw, (unsigned)pkt.vbat_x50 * 50, pkt.flags);
  f.close();
}
