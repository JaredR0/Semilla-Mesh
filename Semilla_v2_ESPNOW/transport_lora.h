/* =====================================================================
 *  transport_lora.h  —  Driver nativo Semtech SX1276 915 MHz (sin librerias)
 *  Usa SPI FSPI dedicado en ESP32-S3 (GPIO 9..14) + LED RGB (GPIO 48)
 * ===================================================================== */
#pragma once
#include "transport.h"

bool loraBegin(TransportRxCallback rxCb);
bool loraIsReady();
bool loraEnqueueTx(const uint8_t *data, size_t len);
void loraTick();
void loraGetStatus(LoraStatus &out);
