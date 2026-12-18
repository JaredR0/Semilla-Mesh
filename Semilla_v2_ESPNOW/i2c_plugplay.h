/* =====================================================================
 *  i2c_plugplay.h  —  Arquitectura Plug-and-Play I2C para Sensores (v3.3)
 *
 *  ESTADO ACTUAL: ACTIVO POR DEFECTO (ENABLE_I2C_PLUGPLAY = 1 en config.h).
 *  Seguro en nodos sin sensores conectados (escaneo hot-plug cada 10 s sin
 *  bloquear ESP-NOW/BLE/SD_MMC ni saturar el Monitor Serial).
 *
 *  SOPORTE AUTOMATICO CON Y SIN MULTIPLEXOR TCA9548A (0x70):
 *    - Si detecta el TCA9548A (0x70), recorre automaticamente sus 8 canales
 *      (CH0 = Arduino Nano 5V via traductor BSS138; CH1..CH7 = sensores 3.3V).
 *    - Si NO hay TCA9548A conectado, escanea directamente el bus I2C primario
 *      (SDA=GPIO 15, SCL=GPIO 16).
 *
 *  DISPOSITIVOS RECONOCIDOS AUTOMATICAMENTE:
 *    1) Sensores I2C nativos (3.3 V):
 *       - 0x38      : AHT20 / AHT10 (Temperatura + Humedad)
 *       - 0x76/0x77 : BME280 / BMP280 (Presion + Temperatura + Humedad)
 *       - 0x68/0x69 : MPU-6050/6500/9250 (Vibracion RMS, validando WHO_AM_I)
 *       - 0x51/0x68 : Modulo Reloj RTC (PCF8563 en 0x51 o DS3231 en 0x68)
 *
 *    2) Conversores ADC I2C ADS1115 (0x48..0x4B):
 *       - 0x48 : Aire/UV (CH0=MQ135, CH1=ML8511)
 *       - 0x49 : Agua    (CH0=pH PH4502C)
 *
 *    3) Esclavos inteligentes "Semilla-Bus" (Arduino Nano 5V en 0x20..0x27):
 *       Trama estandar de 8 bytes Little-Endian estilo IEEE 1451.4 TEDS:
 *         [0]=0x53('S'), [1]=sensorType, [2..3]=val1 (int16 LE),
 *         [4..5]=val2 (int16 LE), [6]=statusFlags (bit0=READY), [7]=XOR(0..6).
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

// Codigos de sensor del protocolo "Semilla-Bus" (direcciones 0x20..0x27)
enum SemillaBusSensorType : uint8_t {
  SB_SOIL_OR_TH = 1,  // val1=hum_x100 (suelo o ambiente %), val2=temp_c100 (opcional)
  SB_PRESSURE   = 2,  // val1=pres_hpa10
  SB_AIR_MQ     = 3,  // val1=mq_mv (gases serie MQ en mV)
  SB_AIR_PM     = 4,  // val1=pm25, val2=pm10
  SB_WATER_PH   = 5,  // val1=ph_x100
  SB_UV_LIGHT   = 6,  // val1=uv_x100
  SB_ELEC_AC    = 7,  // val1=vrms_x10, val2=irms_x100
  SB_VIB_HALL   = 8   // val1=vib_mg (vibracion o pulso Hall)
};

void    i2cPlugPlayBegin();
void    i2cPlugPlayScan();                    // re-escaneo hot-plug
void    i2cPlugPlayRead(TelemetryPayload &out);
uint8_t i2cPlugPlayDetectedMask();            // bitmask I2C_DEV_*

// Soporte de modulo reloj RTC por I2C (para horarios programados offline)
bool    i2cRtcGetTime(uint32_t &unixEpochOut);
bool    i2cRtcSetTime(uint32_t unixEpoch);
