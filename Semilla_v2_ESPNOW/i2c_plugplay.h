/* =====================================================================
 *  i2c_plugplay.h  —  Arquitectura Plug-and-Play I2C para Sensores
 *
 *  ESTADO ACTUAL: IMPLEMENTADO Y DESACTIVADO (ENABLE_I2C_PLUGPLAY = 0)
 *  para que hoy puedas probar exclusivamente la red ESP-NOW sin hardware.
 *
 *  COMO FUNCIONA CUANDO CONECTES SENSORES EN CARCASA MODULAR:
 *    Cada placa de sensor se conecta al mismo bus I2C (SDA=15, SCL=16,
 *    3.3V, GND) sin importar en que puerto fisico de la carcasa la pongas.
 *    El ESP32 escanea automaticamente el bus y reconoce:
 *
 *    1) Sensores I2C nativos:
 *       - 0x38      : AHT20 / AHT10 (Temperatura + Humedad)
 *       - 0x76/0x77 : BME280 / BMP280 (Presion + Temp + Humedad auto)
 *       - 0x68/0x69 : MPU-6050/6500/9250 (Vibracion, validando WHO_AM_I)
 *       - 0x68/0x51 : Modulo Reloj RTC (DS3231 en 0x68 si no es MPU,
 *                     o PCF8563 en 0x51 -> RECOMENDADO para evitar choque
 *                     de direccion 0x68 con MPU-6050!)
 *
 *    2) Sensores analogicos convertidos a I2C (chip ADS1115 en 0x48..0x4B):
 *       - 0x48 : Placa Ambiente/Aire (CH0=MQ135, CH1=UV ML8511, CH2=Bat)
 *       - 0x49 : Placa Agua          (CH0=pH PH4502C, CH1=Turbidez/TDS)
 *       - 0x4A : Placa Electrica     (CH0=ZMPT101B, CH1=ACS712)
 *
 *    3) Placas inteligentes "Semilla-Bus" (estilo IEEE 1451 TEDS, 0x20..0x27):
 *       Cada plaquita lleva un micro esclavo I2C barato (ej. ATtiny85/816)
 *       que responde 8 bytes al leerlo:
 *         [0]=0x53('S'), [1]=sensorType, [2..3]=val1_x100, [4..5]=val2_x100,
 *         [6]=flags, [7]=checksum XOR.
 *       El ESP32 lo identifica y empieza a medir automaticamente!
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

void    i2cPlugPlayBegin();
void    i2cPlugPlayScan();                    // re-escaneo hot-plug
void    i2cPlugPlayRead(TelemetryPayload &out);
uint8_t i2cPlugPlayDetectedMask();            // bitmask I2C_DEV_*

// Soporte de modulo reloj RTC por I2C (para horarios programados offline)
bool    i2cRtcGetTime(uint32_t &unixEpochOut);
bool    i2cRtcSetTime(uint32_t unixEpoch);
