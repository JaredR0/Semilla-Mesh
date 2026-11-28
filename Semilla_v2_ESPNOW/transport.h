/* =====================================================================
 *  transport.h  —  Interfaz abstracta de capa fisica (Radio)
 *
 *  Desacopla la malla de la tecnologia de radio.
 *  Hoy:    transport_espnow.cpp (ESP-NOW nativo en ESP32-S3)
 *  Manana: transport_lora.cpp   (LoRa SX1262 915 MHz con RadioLib)
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

typedef void (*TransportRxCallback)(const uint8_t *srcMac,
                                    const uint8_t *data,
                                    size_t len,
                                    int8_t rssi);

typedef void (*TransportTxCallback)(bool success);

bool        transportBegin(uint8_t channel,
                           TransportRxCallback rxCb,
                           TransportTxCallback txCb);

bool        transportBroadcast(const uint8_t *data, size_t len);
void        transportGetMac(uint8_t outMac[6]);
const char *transportName();
uint8_t     transportChannel();
