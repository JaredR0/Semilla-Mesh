/* =====================================================================
 *  storage.h  —  Data Logger autonomo (store-and-forward)
 *
 *  Usa LittleFS sobre la flash interna del ESP32-S3 N16R8 (16 MB).
 *  Se prefiere flash interna sobre microSD porque:
 *    - No compite con el nRF24 por el bus SPI
 *    - No consume pines adicionales
 *    - No hay tarjeta que se desmonte por vibracion o humedad
 *
 *  Esto respalda la afirmacion del paper: la Semilla opera "ciega a
 *  internet", almacena localmente durante un corte, y reenvia en rafaga
 *  cuando la malla se restablece.
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

bool storageBegin();

/* Encola un paquete que no se pudo transmitir. */
bool storageBuffer(const SemillaPacket &pkt);

/* Extrae el paquete mas antiguo pendiente. false si no hay nada. */
bool storagePop(SemillaPacket &out);

/* Cantidad de paquetes pendientes de reenvio. */
uint32_t storagePending();

/* Registro historico en CSV (para las graficas del paper). */
void storageLogCsv(const SemillaPacket &pkt);

/* Bytes libres en el sistema de archivos. */
uint32_t storageFreeBytes();
