/* =====================================================================
 *  mesh_net.h  —  Capa de malla nRF24L01+
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

/* Inicializa radio y malla. Devuelve false si el nRF24 no responde
   (casi siempre es falta de desacoplo o cableado SPI invertido). */
bool meshBegin();

/* Debe llamarse muy seguido desde la tarea de red (Core 0).
   Mantiene el enrutamiento y, en el maestro, reparte direcciones. */
void meshUpdate();

/* Intenta enviar un paquete al maestro. false => guardar en buffer. */
bool meshSend(const SemillaPacket &pkt);

/* Recepcion antigua, solo telemetria. Se conserva por compatibilidad. */
bool meshReceive(SemillaPacket &out);

/* ---------------------------------------------------------------------
 *  MENSAJERIA DE EMERGENCIA
 * ------------------------------------------------------------------- */

/* Tipo de trama devuelta por meshReceiveAny(). */
enum RxKind { RX_NADA = 0, RX_TELEMETRIA, RX_MENSAJE };

/* Recepcion unificada: distingue telemetria de mensajes.
   La llaman TODOS los nodos, no solo el maestro, porque el chat
   necesita que cada semilla reciba. */
RxKind meshReceiveAny(SemillaPacket &tel, MsgPacket &msg);

/* Envia un mensaje al maestro (nodeID 0). */
bool meshSendMessage(const MsgPacket &m);

/* Solo el maestro: reenvia un mensaje a un nodo concreto. */
bool meshSendMessageTo(const MsgPacket &m, uint8_t nodeId);

/* Solo el maestro: recorrido de la tabla DHCP para difundir mensajes. */
uint8_t meshNodeCount();
uint8_t meshNodeIdAt(uint8_t i);

/* Metricas de enlace acumuladas. */
LinkStats &meshStats();

/* Reintento de asociacion si se perdio la direccion en la malla. */
bool meshRenew();

/* true si el nodo tiene direccion valida en la malla. */
bool meshConnected();

/* ---------------------------------------------------------------------
 *  DIAGNOSTICO
 * ------------------------------------------------------------------- */

/* Direccion octal en el arbol de la malla.
   04444 = MESH_DEFAULT_ADDRESS = nunca se asigno direccion.
   Un digito  (05)   = enlace directo al maestro.
   Dos digitos (015) = un salto intermedio -> evidencia de multi-hop. */
uint16_t meshAddress();

/* Lee los registros REALES del chip y los compara con lo configurado.
   Detecta reseteos silenciosos de la radio (canal que vuelve a 255,
   sintoma tipico de caida de tension durante la transmision).
   Si encuentra el canal mal, lo reprograma y lo avisa. */
void meshRadioReport();

/* Solo en el maestro: imprime la tabla DHCP y avisa cuando cambia.
   Si un nodo aparece aqui pero el nodo se cree desconectado, el
   problema esta en el camino de vuelta, no en la peticion. */
void meshDhcpReport();
