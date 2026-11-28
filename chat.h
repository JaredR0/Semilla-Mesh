/* =====================================================================
 *  chat.h  —  Mensajeria de emergencia sobre la malla
 *
 *  El titulo del articulo promete "Comunicacion de Emergencia" y el
 *  resumen afirma que la red dota a los estudiantes de conectividad
 *  resiliente. Este modulo es lo que sostiene esa afirmacion: permite
 *  intercambiar mensajes de texto entre nodos sin internet, sin
 *  router y sin infraestructura comercial, con los mismos saltos que
 *  usa la telemetria.
 *
 *  El historial vive en RAM, no en flash: un chat de emergencia debe
 *  ser rapido y no desgastar la memoria no volatil, que esta
 *  reservada para el data logger.
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

#define CHAT_HISTORY   12    // mensajes conservados en RAM
#define CHAT_MAX_NODES  8

typedef struct {
  uint8_t  from;
  uint16_t msgId;
  char     text[MSG_TEXT_LEN];
  uint32_t rxMillis;         // momento de recepcion, para mostrar antiguedad
} ChatEntry;

void chatBegin();

/* Inserta un mensaje en el historial.
   Devuelve false si es duplicado: en una malla el mismo mensaje puede
   llegar por mas de un camino, y sin este filtro se veria repetido. */
bool chatAdd(const MsgPacket &m);

/* Prepara un mensaje propio para enviar. Recorta el texto a la
   longitud util y asigna el correlativo. */
void chatCompose(MsgPacket &out, const char *texto);

uint8_t          chatCount();
const ChatEntry *chatGet(uint8_t i);   // 0 = mas reciente
