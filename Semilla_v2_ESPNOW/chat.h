/* =====================================================================
 *  chat.h  —  Mensajeria de emergencia Thread-Safe con estados QoS
 *
 *  Mejoras respecto a Fase I:
 *    - Protegido con mutex FreeRTOS (cero race conditions)
 *    - Mensajes hasta 159 caracteres + bandera SOS (QOS_CRITICAL)
 *    - Deduplicacion por ventana circular (from, bootId, msgId):
 *      ya NO descarta mensajes cuando un nodo se reinicia
 *    - Seguimiento de estado QoS: Enviando / En malla / Entregado / Fallo
 *    - Campo dstId (0xFF = global) ya listo para chats privados futuros
 *    - Correlativo local uid para que el badge de no leidos nunca se trabe
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

#define CHAT_HISTORY     24

enum MsgDeliveryState : uint8_t {
  MSG_RECEIVED  = 0,   // recibido de otro nodo
  MSG_SENDING   = 1,   // en cola / reintentando
  MSG_IN_MESH   = 2,   // eco de vecino detectado (passive ACK)
  MSG_DELIVERED = 3,   // ACK explicito recibido de al menos 1 nodo
  MSG_FAILED    = 4    // agoto reintentos sin ningun vecino/ACK
};

typedef struct {
  uint32_t         uid;                       // monotónico local (badge UI)
  uint8_t          from;                      // originId
  uint8_t          dstId;                     // 0xFF = todos (futuro: privado)
  uint16_t         bootId;                    // sesion del remitente
  uint16_t         msgId;                     // seq del mensaje
  char             senderName[NODE_NAME_LEN]; // alias legible
  char             text[CHAT_TEXT_LEN];       // contenido
  uint32_t         rxMillis;                  // timestamp local
  uint8_t          hops;                      // saltos recorridos
  int8_t           rssi;                      // RSSI de llegada
  bool             isSos;                     // alerta critica
  MsgDeliveryState state;                     // estado QoS
  uint8_t          ackCount;                  // nodos unicos que confirmaron
} ChatEntry;

void    chatBegin();

// Agrega mensaje (propio o remoto). Devuelve false si ya fue visto.
bool    chatAdd(uint8_t from, uint8_t dstId, uint16_t bootId, uint16_t msgId,
                const char *senderName, const char *text, bool isSos,
                uint8_t hops, int8_t rssi, MsgDeliveryState initState);

// Actualiza el estado QoS de un mensaje propio (cuando llega ACK o eco)
void    chatMarkState(uint8_t from, uint16_t bootId, uint16_t msgId,
                      MsgDeliveryState newState, bool incrementAck);

// Copia snapshot thread-safe del historial (0 = mas reciente)
uint8_t chatSnapshot(ChatEntry *outArr, uint8_t maxCount);
uint32_t chatLatestUid();
