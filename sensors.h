/* =====================================================================
 *  sensors.h  —  Capa de adquisicion
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

/* Inicializa todos los sensores habilitados en config.h.
   Se ejecuta una sola vez desde setup(). */
void sensorsBegin();

/* Llena un SemillaPacket con la lectura actual de todos los sensores.
   ATENCION: esta funcion BLOQUEA ~0.5 s por el muestreo RMS de AC.
   Por eso vive en una tarea anclada al Core 1, separada de la radio.
   Ese es exactamente el argumento de "codigo bloqueante" del paper. */
void sensorsRead(SemillaPacket &pkt);

/* Lectura de bateria en mV (util para el presupuesto energetico). */
uint16_t readBatteryMv();

/* Alimenta el parser UART del sensor de particulas.
   Debe llamarse con frecuencia desde la tarea de sensores. */
void pmPoll();
