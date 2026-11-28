/* =====================================================================
 *  storage.h  —  LittleFS (Thread-Safe) + Configuracion NVS completa
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

typedef struct {
  uint8_t  nodeIdOverride;      // 0 = usar MAC/config.h, 1..250 = asignado por Admin
  char     nodeName[NODE_NAME_LEN];
  uint8_t  policyFlags;         // POL_*
  uint16_t schedStartMin;       // 0..1439 (ej. 07:00 = 420)
  uint16_t schedEndMin;         // 0..1439 (ej. 19:00 = 1140)
  char     adminPass[24];
  char     viewerPass[24];
  bool     requireLogin;
} NodeConfig;

bool     storageBegin();

// Store-and-forward + CSV
bool     storageBuffer(const StorageRecord &rec);
bool     storagePop(StorageRecord &out);
uint32_t storagePending();
void     storageLogCsv(const StorageRecord &rec);
bool     storageReadCsvToClient(void *webServerPtr);
uint32_t storageFreeBytes();

// Configuracion persistente en NVS (Preferences)
void     storageLoadConfig(NodeConfig &cfg, const char *fallbackName);
void     storageSaveConfig(const NodeConfig &cfg);
