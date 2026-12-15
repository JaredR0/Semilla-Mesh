/* =====================================================================
 *  sensors.h  —  Capa de adquisicion fisica de sensores (v3.3, sin simulador)
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

void     sensorsBegin();
void     sensorsRead(TelemetryPayload &out, uint8_t nodeId);
void     sensorsPollFast();      // llamar cada ~50 ms (evita desborde UART PM)
uint16_t readBatteryMv();
