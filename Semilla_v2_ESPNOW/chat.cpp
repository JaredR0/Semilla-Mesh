/* =====================================================================
 *  chat.cpp  —  Mensajeria de emergencia Thread-Safe + Estados QoS
 * ===================================================================== */
#include "config.h"
#include "chat.h"
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#define CHAT_DEDUP_SIZE 48

typedef struct {
  uint8_t  from;
  uint16_t bootId;
  uint16_t msgId;
  bool     used;
} ChatDedupKey;

static SemaphoreHandle_t muxChat = nullptr;
static ChatEntry         hist[CHAT_HISTORY];
static uint8_t           histCount = 0;
static uint32_t          nextUid   = 1;

static ChatDedupKey      dedup[CHAT_DEDUP_SIZE];
static uint8_t           dedupPos  = 0;

/* ------------------------------------------------------------------ */
void chatBegin() {
  if (!muxChat) muxChat = xSemaphoreCreateMutex();
  if (xSemaphoreTake(muxChat, pdMS_TO_TICKS(200)) == pdTRUE) {
    histCount = 0;
    nextUid   = 1;
    dedupPos  = 0;
    memset(hist,  0, sizeof(hist));
    memset(dedup, 0, sizeof(dedup));
    xSemaphoreGive(muxChat);
  }
}

/* ------------------------------------------------------------------ */
bool chatAdd(uint8_t from, uint8_t dstId, uint16_t bootId, uint16_t msgId,
             const char *senderName, const char *text, bool isSos,
             uint8_t hops, int8_t rssi, MsgDeliveryState initState) {
  if (!muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(150)) != pdTRUE) {
    return false;
  }

  // Deduplicacion por ventana circular (from + bootId + msgId)
  for (uint8_t i = 0; i < CHAT_DEDUP_SIZE; i++) {
    if (dedup[i].used &&
        dedup[i].from   == from &&
        dedup[i].bootId == bootId &&
        dedup[i].msgId  == msgId) {
      xSemaphoreGive(muxChat);
      return false;
    }
  }

  dedup[dedupPos].from   = from;
  dedup[dedupPos].bootId = bootId;
  dedup[dedupPos].msgId  = msgId;
  dedup[dedupPos].used   = true;
  dedupPos = (dedupPos + 1) % CHAT_DEDUP_SIZE;

  // Desplazar para mantener indice 0 = mas reciente
  for (int8_t i = CHAT_HISTORY - 1; i > 0; i--) {
    hist[i] = hist[i - 1];
  }

  ChatEntry &e = hist[0];
  memset(&e, 0, sizeof(e));
  e.uid      = nextUid++;
  e.from     = from;
  e.dstId    = dstId;
  e.bootId   = bootId;
  e.msgId    = msgId;
  e.rxMillis = millis();
  e.hops     = hops;
  e.rssi     = rssi;
  e.isSos    = isSos;
  e.state    = initState;
  e.ackCount = 0;

  if (senderName && senderName[0]) {
    strncpy(e.senderName, senderName, NODE_NAME_LEN - 1);
  } else {
    snprintf(e.senderName, NODE_NAME_LEN, "Semilla-%u", from);
  }
  e.senderName[NODE_NAME_LEN - 1] = '\0';

  if (text) {
    strncpy(e.text, text, CHAT_TEXT_LEN - 1);
  }
  e.text[CHAT_TEXT_LEN - 1] = '\0';

  if (histCount < CHAT_HISTORY) histCount++;

  xSemaphoreGive(muxChat);

  Serial.printf("[CHAT]%s N%u (%s) #%u [hops=%u %ddBm]: \"%s\"\n",
                isSos ? " [SOS]" : "", from, e.senderName, msgId,
                hops, (int)rssi, e.text);
  return true;
}

/* ------------------------------------------------------------------ */
void chatMarkState(uint8_t from, uint16_t bootId, uint16_t msgId,
                   MsgDeliveryState newState, bool incrementAck) {
  if (!muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(100)) != pdTRUE) return;

  for (uint8_t i = 0; i < histCount; i++) {
    if (hist[i].from == from && hist[i].bootId == bootId && hist[i].msgId == msgId) {
      if (incrementAck && hist[i].ackCount < 250) {
        hist[i].ackCount++;
      }
      // Nunca degradar DELIVERED a IN_MESH ni a FAILED
      if (hist[i].state == MSG_DELIVERED) {
        break;
      }
      if (hist[i].state == MSG_IN_MESH && newState == MSG_FAILED) {
        break;
      }
      hist[i].state = newState;
      break;
    }
  }
  xSemaphoreGive(muxChat);
}

/* ------------------------------------------------------------------ */
uint8_t chatSnapshot(ChatEntry *outArr, uint8_t maxCount) {
  if (!outArr || maxCount == 0 || !muxChat) return 0;
  if (xSemaphoreTake(muxChat, pdMS_TO_TICKS(100)) != pdTRUE) return 0;

  uint8_t n = (histCount < maxCount) ? histCount : maxCount;
  for (uint8_t i = 0; i < n; i++) {
    outArr[i] = hist[i];
  }
  xSemaphoreGive(muxChat);
  return n;
}

uint32_t chatLatestUid() {
  if (!muxChat || xSemaphoreTake(muxChat, pdMS_TO_TICKS(50)) != pdTRUE) return 0;
  uint32_t u = (histCount > 0) ? hist[0].uid : 0;
  xSemaphoreGive(muxChat);
  return u;
}
