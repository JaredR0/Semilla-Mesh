/* =====================================================================
 *  sensors.h  —  Capa de adquisicion (con correcciones + modo demo)
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

void     sensorsBegin();
void     sensorsRead(TelemetryPayload &out, uint8_t nodeId);
void     sensorsPollFast();      // llamar cada ~50 ms (evita desborde UART PM)
uint16_t readBatteryMv();

// Modo simulacion (toggleable en vivo desde el Dashboard web)
void     sensorsSetSimMode(bool enabled);
bool     sensorsGetSimMode();
