/* =====================================================================
 *  chat.cpp  —  Mensajeria Global + Privada (DM) + Persistencia SD/FS
 * ===================================================================== */
#include "config.h"
#include "chat.h"
#include "storage.h"
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#define CHAT_DEDUP_SIZE 64

typedef struct {
  uint8_t  from;
  uint16_t bootId;
  uint16_t msgId;
  bool     used;
} ChatDedupKey;

static SemaphoreHandle_t muxChat   = nullptr;
static ChatEntry         hist[CHAT_HISTORY];
static uint8_t           histCount = 0;
static uint32_t          nextUid   = 1;

static ChatDedupKey      dedup[CHAT_DEDUP_SIZE];
static uint8_t           dedupPos  = 0;

/* ------------------------------------------------------------------ */
void chatBegin() {
  if (!muxChat) muxChat = xSemaphoreCreateMutex();
  if (xSemaphoreTake(muxChat, pdMS_TO_TICKS(300)) == pdTRUE) {
    histCount = 0;
    nextUid   = 1;
    dedupPos  = 0;
    memset(hist,  0, sizeof(hist));
    memset(dedup, 0, sizeof(dedup));
    xSemaphoreGive(muxChat);
  }

  // Cargar historial persistido en MicroSD 32GB o LittleFS al arrancar
  static SavedMessage saved[CHAT_HISTORY];
  uint8_t n = storageLoadRecentMessages(saved, CHAT_HISTORY);
  for (uint8_t i = 0; i < n; i++) {
    chatAdd(saved[i].originId, saved[i].bootId, saved[i].msgId,
            saved[i].fromCarnet, saved[i].toCarnet,
            saved[i].senderName, saved[i].text,
            saved[i].isSos != 0, true, 0, 0, MSG_RECEIVED, false);
  }
  if (n > 0) {
    Serial.printf("[CHAT] Cargados %u mensajes desde respaldo %s\n",
                  n, storageHasSd() ? "MicroSD" : "LittleFS");
  }
}

/* ------------------------------------------------------------------ */
bool chatAdd(uint8_t from, uint16_t bootId, uint16_t msgId,
             const char *fromCarnet, const char *toCarnet,
             const char *senderName, const char *text,
             bool isSos, bool isSync, uint8_t hops, int8_t rssi,
             MsgDeliveryState initState, bool persistToDisk) {
  if (!muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(150)) != pdTRUE) {
    return false;
  }

  for (uint8_t i = 0; i < CHAT_DEDUP_SIZE; i++) {
    if (dedup[i].used &&
        dedup[i].from   == from &&
        dedup[i].bootId == bootId &&
        dedup[i].msgId  == msgId) {
      xSemaphoreGive(muxChat);
      return false;
    }
  }

  // En mensajes recuperados desde SD Hub (isSync), evitar duplicados visibles
  // aunque el paquete viaje reenviado con nuevo encabezado de transporte multi-salto
  if (isSync && text && text[0]) {
    const char *fc = (fromCarnet && fromCarnet[0]) ? fromCarnet : "";
    const char *tc = (toCarnet && toCarnet[0])     ? toCarnet   : "";
    for (uint8_t i = 0; i < histCount; i++) {
      if (strcmp(hist[i].text, text) == 0 &&
          strcasecmp(hist[i].fromCarnet, fc) == 0 &&
          strcasecmp(hist[i].toCarnet, tc) == 0) {
        xSemaphoreGive(muxChat);
        return false;
      }
    }
  }

  dedup[dedupPos].from   = from;
  dedup[dedupPos].bootId = bootId;
  dedup[dedupPos].msgId  = msgId;
  dedup[dedupPos].used   = true;
  dedupPos = (dedupPos + 1) % CHAT_DEDUP_SIZE;

  for (int8_t i = CHAT_HISTORY - 1; i > 0; i--) {
    hist[i] = hist[i - 1];
  }

  ChatEntry &e = hist[0];
  memset(&e, 0, sizeof(e));
  e.uid      = nextUid++;
  e.from     = from;
  e.bootId   = bootId;
  e.msgId    = msgId;
  e.rxMillis = millis();
  e.hops     = hops;
  e.rssi     = rssi;
  e.isSos    = isSos;
  e.isSync   = isSync;
  e.state    = initState;
  e.ackCount = 0;

  if (fromCarnet && fromCarnet[0]) strncpy(e.fromCarnet, fromCarnet, CARNET_LEN - 1);
  else snprintf(e.fromCarnet, CARNET_LEN, "N%u", from);

  if (toCarnet && toCarnet[0]) strncpy(e.toCarnet, toCarnet, CARNET_LEN - 1);
  else e.toCarnet[0] = '\0';

  if (senderName && senderName[0]) strncpy(e.senderName, senderName, NODE_NAME_LEN - 1);
  else snprintf(e.senderName, NODE_NAME_LEN, "Semilla-%u", from);

  if (text) strncpy(e.text, text, CHAT_TEXT_LEN - 1);

  if (histCount < CHAT_HISTORY) histCount++;

  ChatEntry copyForDisk = e;
  xSemaphoreGive(muxChat);

  if (persistToDisk) {
    SavedMessage sm = {};
    sm.originId = copyForDisk.from;
    sm.bootId   = copyForDisk.bootId;
    sm.msgId    = copyForDisk.msgId;
    strncpy(sm.fromCarnet, copyForDisk.fromCarnet, CARNET_LEN - 1);
    strncpy(sm.toCarnet,   copyForDisk.toCarnet,   CARNET_LEN - 1);
    strncpy(sm.senderName, copyForDisk.senderName, NODE_NAME_LEN - 1);
    strncpy(sm.text,       copyForDisk.text,       CHAT_TEXT_LEN - 1);
    sm.isSos = copyForDisk.isSos ? 1 : 0;
    storageAppendMessage(sm);
  }

  Serial.printf("[CHAT]%s %s(%s)->%s #%u: \"%s\"\n",
                isSos ? " [SOS]" : "",
                copyForDisk.senderName, copyForDisk.fromCarnet,
                copyForDisk.toCarnet[0] ? copyForDisk.toCarnet : "TODOS",
                msgId, copyForDisk.text);
  return true;
}

/* ------------------------------------------------------------------ */
void chatMarkState(uint8_t from, uint16_t bootId, uint16_t msgId,
                   MsgDeliveryState newState, bool incrementAck) {
  if (!muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(100)) != pdTRUE) return;
  for (uint8_t i = 0; i < histCount; i++) {
    if (hist[i].from == from && hist[i].bootId == bootId && hist[i].msgId == msgId) {
      if (incrementAck && hist[i].ackCount < 250) hist[i].ackCount++;
      if (hist[i].state == MSG_DELIVERED) break;
      if (hist[i].state == MSG_IN_MESH && newState == MSG_FAILED) break;
      hist[i].state = newState;
      break;
    }
  }
  xSemaphoreGive(muxChat);
}

uint8_t chatSnapshot(ChatEntry *outArr, uint8_t maxCount) {
  if (!outArr || maxCount == 0 || !muxChat) return 0;
  if (xSemaphoreTake(muxChat, pdMS_TO_TICKS(100)) != pdTRUE) return 0;
  uint8_t n = (histCount < maxCount) ? histCount : maxCount;
  for (uint8_t i = 0; i < n; i++) outArr[i] = hist[i];
  xSemaphoreGive(muxChat);
  return n;
}

uint32_t chatLatestUid() {
  if (!muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(50)) != pdTRUE) return 0;
  uint32_t u = (histCount > 0) ? hist[0].uid : 0;
  xSemaphoreGive(muxChat);
  return u;
}

bool chatFindByUid(uint32_t uid, ChatEntry &out) {
  if (uid == 0 || !muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(100)) != pdTRUE) return false;
  bool found = false;
  for (uint8_t i = 0; i < histCount; i++) {
    if (hist[i].uid == uid) {
      out = hist[i];
      found = true;
      break;
    }
  }
  xSemaphoreGive(muxChat);
  return found;
}

void chatClearAll() {
  if (muxChat && xSemaphoreTake(muxChat, pdMS_TO_TICKS(200)) == pdTRUE) {
    histCount = 0;
    dedupPos  = 0;
    memset(hist,  0, sizeof(hist));
    memset(dedup, 0, sizeof(dedup));
    xSemaphoreGive(muxChat);
  }
  storageClearMessages();
  Serial.println("[CHAT] Todos los mensajes fueron eliminados (reinicio a 0)");
}

uint16_t chatDeleteByCarnet(const char *carnet) {
  if (!carnet || !carnet[0]) return 0;
  uint16_t ramRemoved = 0;
  if (muxChat && xSemaphoreTake(muxChat, pdMS_TO_TICKS(200)) == pdTRUE) {
    uint8_t dst = 0;
    for (uint8_t i = 0; i < histCount; i++) {
      if (strcasecmp(hist[i].fromCarnet, carnet) == 0) {
        ramRemoved++;
      } else {
        if (dst != i) hist[dst] = hist[i];
        dst++;
      }
    }
    for (uint8_t i = dst; i < histCount; i++) memset(&hist[i], 0, sizeof(ChatEntry));
    histCount = dst;
    xSemaphoreGive(muxChat);
  }
  uint16_t diskRemoved = storageDeleteMessagesByCarnet(carnet);
  Serial.printf("[CHAT] Borrados mensajes de %s (RAM=%u, Disco=%u)\n",
                carnet, (unsigned)ramRemoved, (unsigned)diskRemoved);
  return (ramRemoved > diskRemoved) ? ramRemoved : diskRemoved;
}

bool chatDeleteByHash(const char *fromCarnet, uint32_t msgHash) {
  if (msgHash == 0) return false;
  bool ramRemoved = false;
  if (muxChat && xSemaphoreTake(muxChat, pdMS_TO_TICKS(200)) == pdTRUE) {
    uint8_t dst = 0;
    for (uint8_t i = 0; i < histCount; i++) {
      bool matchCarnet = (!fromCarnet || !fromCarnet[0] ||
                          strcasecmp(hist[i].fromCarnet, fromCarnet) == 0);
      if (matchCarnet && storageMsgHash(hist[i].fromCarnet, hist[i].toCarnet, hist[i].text) == msgHash) {
        ramRemoved = true;
      } else {
        if (dst != i) hist[dst] = hist[i];
        dst++;
      }
    }
    for (uint8_t i = dst; i < histCount; i++) memset(&hist[i], 0, sizeof(ChatEntry));
    histCount = dst;
    xSemaphoreGive(muxChat);
  }
  bool diskRemoved = storageDeleteMessageByHash(fromCarnet, msgHash);
  Serial.printf("[CHAT] Borrado mensaje puntual (carnet=%s hash=0x%08lX RAM=%d Disco=%d)\n",
                (fromCarnet && fromCarnet[0]) ? fromCarnet : "*",
                (unsigned long)msgHash, (int)ramRemoved, (int)diskRemoved);
  return ramRemoved || diskRemoved;
}
