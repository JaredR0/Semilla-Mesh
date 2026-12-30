/* =====================================================================
 *  storage.h  —  LittleFS + MicroSD 32GB (Servidor de Respaldo) + NVS
 *
 *  Si este nodo tiene un modulo lector MicroSD conectado al bus SPI
 *  (SCK=12, MISO=13, MOSI=11, CS=10 en ESP32-S3), se autodetecta y
 *  opera como "Nodo Servidor / Hub de Respaldo":
 *    - Guarda todas las cuentas (carnet + nombre + passHash)
 *    - Guarda todo el historial de mensajes globales y privados (DM)
 *    - Guarda telemetria masiva en /semilla/telemetry.csv
 *    - Sincroniza automaticamente a cualquier nodo que se caiga y regrese
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

typedef struct {
  uint8_t  nodeIdOverride;
  char     nodeName[NODE_NAME_LEN];
  uint8_t  policyFlags;
  uint16_t schedStartMin;
  uint16_t schedEndMin;
  char     adminPass[24];
  char     viewerPass[24];
  bool     requireLogin;
} NodeConfig;

typedef struct __attribute__((packed)) {
  char     carnet[CARNET_LEN];
  char     name[NODE_NAME_LEN];
  uint32_t passHash;
  uint8_t  active;
  uint8_t  perms;                    // UPERM_* | UPERM_EXPLICIT_BIT
} UserAccount;

typedef struct __attribute__((packed)) {
  uint8_t  originId;
  uint16_t bootId;
  uint16_t msgId;
  uint32_t epoch;                    // 0 si no habia reloj sincronizado
  char     fromCarnet[CARNET_LEN];
  char     toCarnet[CARNET_LEN];     // "" = chat general, "<carnet>" = DM privado
  char     senderName[NODE_NAME_LEN];
  char     text[CHAT_TEXT_LEN];
  uint8_t  isSos;
  uint8_t  reserved;
} SavedMessage;

typedef struct __attribute__((packed)) {
  uint8_t  nodeId;
  uint8_t  isOffline;                // 1 = detectado caido, guardando delta en SD
  uint16_t lastMsgIdx;               // ultimo indice de msgs.bin que tenia este nodo
  uint16_t offlineAtIdx;             // indice exacto al momento de detectar la caida
  uint8_t  lastUserCount;            // cuentas conocidas antes de caer
  uint8_t  reserved;
} NodeSyncCursor;

bool     storageBegin();

// Estado de la MicroSD 32 GB (Nodo Servidor)
bool     storageHasSd();
uint32_t storageSdTotalMB();
uint32_t storageSdUsedMB();

// Store-and-forward + CSV
bool     storageBuffer(const StorageRecord &rec);
bool     storagePop(StorageRecord &out);
uint32_t storagePending();
void     storageLogCsv(const StorageRecord &rec);
bool     storageReadCsvToClient(void *webServerPtr);
uint32_t storageFreeBytes();

// Base de datos de cuentas de usuario (Carnet + Nombre + Clave + Permisos)
uint32_t storageHashPass(const char *pass);
bool     storageUpsertUser(const char *carnet, const char *name, uint32_t passHash,
                           bool allowOverwrite, uint8_t perms = UPERM_DEFAULT);
bool     storageSetUserPerms(const char *carnet, uint8_t perms, UserAccount *outUpdated = nullptr);
bool     storageDeleteUser(const char *carnet);
bool     storageAuthUser(const char *carnet, const char *pass, UserAccount &outUser);
bool     storageFindUser(const char *carnet, UserAccount &outUser);
uint8_t  storageListUsers(UserAccount *outArr, uint8_t maxCount);
uint8_t  storageUserCount();

// Respaldo persistente de mensajes (Globales y Privados DM) y cursores delta SD
uint32_t storageMsgHash(const char *fromCarnet, const char *toCarnet, const char *text);
void     storageAppendMessage(const SavedMessage &m);
uint16_t storageSavedMsgCount();
uint8_t  storageLoadRecentMessages(SavedMessage *outArr, uint8_t maxCount);
bool     storageReadMessageAt(uint16_t index, SavedMessage &out);
void     storageClearMessages();
uint16_t storageDeleteMessagesByCarnet(const char *carnet);
bool     storageDeleteMessageByHash(const char *fromCarnet, uint32_t msgHash);
bool     storageGetCursor(uint8_t nodeId, NodeSyncCursor &out);
void     storageUpdateCursor(const NodeSyncCursor &cur, bool persistNow = false);

// Configuracion NVS
void     storageLoadConfig(NodeConfig &cfg, const char *fallbackName);
void     storageSaveConfig(const NodeConfig &cfg);
