/* =====================================================================
 *  transport.h  —  Interfaz abstracta de capa fisica (Radio Hibrida)
 *
 *  Desacopla la malla de la tecnologia de radio:
 *    - ESP-NOW 2.4 GHz (nativo en ESP32-S3, siempre activo)
 *    - LoRa SX1276 915 MHz (auto-detectado por SPI FSPI GPIO 9..14)
 *  Cuando el SX1276 esta conectado, ambas radios operan en paralelo
 *  como puente transparente sin duplicar mensajes (dedup por seq/bootId).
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

typedef struct {
  bool     detected;     // true si RegVersion == 0x12 (Semtech SX1276)
  uint8_t  regVersion;   // byte crudo leido de RegVersion (0x42) para diagnostico
  uint32_t txCount;      // paquetes transmitidos por LoRa 915 MHz
  uint32_t rxCount;      // paquetes validos (CRC OK) recibidos por LoRa 915 MHz
  uint32_t crcErrCount;  // paquetes descartados por error CRC en 915 MHz
  int16_t  lastRssi;     // ultimo RSSI LoRa en dBm (-127 si aun no hay RX)
  int8_t   lastSnr;      // ultimo SNR LoRa en dB
  uint32_t lastRxMs;     // millis() del ultimo paquete recibido por LoRa
} LoraStatus;

bool        transportBegin(uint8_t channel,
                           TransportRxCallback rxCb,
                           TransportTxCallback txCb);

bool        transportBroadcast(const uint8_t *data, size_t len);
void        transportTick();
void        transportGetMac(uint8_t outMac[6]);
void        transportGetLoraStatus(LoraStatus &out);
const char *transportName();
uint8_t     transportChannel();
