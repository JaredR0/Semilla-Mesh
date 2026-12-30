/* =====================================================================
 *  chat.h  —  Mensajeria Global + Privada (DM) Thread-Safe + Respaldo SD
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

#define CHAT_HISTORY     36

enum MsgDeliveryState : uint8_t {
  MSG_RECEIVED  = 0,
  MSG_SENDING   = 1,
  MSG_IN_MESH   = 2,
  MSG_DELIVERED = 3,
  MSG_FAILED    = 4
};

typedef struct {
  uint32_t         uid;
  uint8_t          from;
  uint16_t         bootId;
  uint16_t         msgId;
  char             fromCarnet[CARNET_LEN];
  char             toCarnet[CARNET_LEN];     // "" = chat general | "<carnet>" = DM privado
  char             senderName[NODE_NAME_LEN];
  char             text[CHAT_TEXT_LEN];
  uint32_t         rxMillis;
  uint8_t          hops;
  int8_t           rssi;
  bool             isSos;
  bool             isSync;
  MsgDeliveryState state;
  uint8_t          ackCount;
} ChatEntry;

void     chatBegin();

bool     chatAdd(uint8_t from, uint16_t bootId, uint16_t msgId,
                 const char *fromCarnet, const char *toCarnet,
                 const char *senderName, const char *text,
                 bool isSos, bool isSync, uint8_t hops, int8_t rssi,
                 MsgDeliveryState initState, bool persistToDisk = true);

void     chatMarkState(uint8_t from, uint16_t bootId, uint16_t msgId,
                       MsgDeliveryState newState, bool incrementAck);

uint8_t  chatSnapshot(ChatEntry *outArr, uint8_t maxCount);
uint32_t chatLatestUid();
bool     chatFindByUid(uint32_t uid, ChatEntry &out);
void     chatClearAll();
uint16_t chatDeleteByCarnet(const char *carnet);
bool     chatDeleteByHash(const char *fromCarnet, uint32_t msgHash);
