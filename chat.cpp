/* =====================================================================
 *  chat.cpp  —  Mensajeria de emergencia sobre la malla
 * ===================================================================== */
#include "config.h"
#include "chat.h"
#include <string.h>

static ChatEntry hist[CHAT_HISTORY];
static uint8_t   histCount = 0;

/* Ultimo msgId visto de cada nodo. Sirve para descartar duplicados:
   en una malla el mismo mensaje puede llegar por dos rutas.        */
static uint16_t lastSeen[CHAT_MAX_NODES];
static bool     seenValid[CHAT_MAX_NODES];

static uint16_t myNextId = 1;

/* ------------------------------------------------------------------ */
void chatBegin() {
  histCount = 0;
  memset(lastSeen,  0, sizeof(lastSeen));
  memset(seenValid, 0, sizeof(seenValid));
  memset(hist,      0, sizeof(hist));
}

/* ------------------------------------------------------------------ */
bool chatAdd(const MsgPacket &m) {
  // Filtro de duplicados
  if (m.from < CHAT_MAX_NODES) {
    if (seenValid[m.from] && lastSeen[m.from] == m.msgId) return false;
    lastSeen[m.from]  = m.msgId;
    seenValid[m.from] = true;
  }

  // Desplazar para dejar el mas reciente en la posicion 0
  for (int8_t i = CHAT_HISTORY - 1; i > 0; i--) hist[i] = hist[i - 1];

  hist[0].from     = m.from;
  hist[0].msgId    = m.msgId;
  hist[0].rxMillis = millis();
  strncpy(hist[0].text, m.text, MSG_TEXT_LEN - 1);
  hist[0].text[MSG_TEXT_LEN - 1] = '\0';

  if (histCount < CHAT_HISTORY) histCount++;

  Serial.printf("[CHAT] N%u #%u: \"%s\"\n",
                hist[0].from, hist[0].msgId, hist[0].text);
  return true;
}

/* ------------------------------------------------------------------ */
void chatCompose(MsgPacket &out, const char *texto) {
  memset(&out, 0, sizeof(out));
  out.from  = NODE_ID;
  out.msgId = myNextId++;
  strncpy(out.text, texto, MSG_TEXT_LEN - 1);
  out.text[MSG_TEXT_LEN - 1] = '\0';
}

/* ------------------------------------------------------------------ */
uint8_t chatCount() { return histCount; }

const ChatEntry *chatGet(uint8_t i) {
  if (i >= histCount) return nullptr;
  return &hist[i];
}
