/* =====================================================================
 *  i2c_plugplay.cpp  —  Escaneo Automatico + Lectura Modular I2C
 *
 *  Desactivado por defecto en config.h (#define ENABLE_I2C_PLUGPLAY 0).
 *  Cuando lo pongas en 1, el ESP32 detecta automaticamente los modulos
 *  conectados al bus I2C sin recompilar por nodo.
 * ===================================================================== */
#include "config.h"
#include "i2c_plugplay.h"

#if ENABLE_I2C_PLUGPLAY

#include <Wire.h>
#include <math.h>
#include <time.h>

// Codigos de sensor del protocolo propio "Semilla-Bus" (direcciones 0x20..0x27)
enum SemillaBusSensorType : uint8_t {
  SB_TEMP_HUM  = 1,   // val1=temp_x100, val2=hum_x100
  SB_PRESSURE  = 2,   // val1=pres_hpa10
  SB_AIR_MQ135 = 3,   // val1=mq_mv
  SB_AIR_PM    = 4,   // val1=pm25, val2=pm10
  SB_WATER_PH  = 5,   // val1=ph_x100
  SB_UV_INDEX  = 6,   // val1=uv_x100
  SB_ELEC_AC   = 7,   // val1=vrms_x10, val2=irms_x100
  SB_VIBRATION = 8    // val1=vib_mg
};

static uint8_t g_i2cMask    = 0;
static uint8_t g_bmeAddr    = 0;
static uint8_t g_mpuAddr    = 0;
static uint8_t g_rtcAddr    = 0;   // 0x51 = PCF8563, 0x68 = DS3231
static bool    g_adsFound[4] = {false, false, false, false}; // 0x48..0x4B
static bool    g_sbFound[8]  = {false};                      // 0x20..0x27

static bool i2cProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}

static uint8_t i2cReadReg8(uint8_t addr, uint8_t reg) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFF;
  if (Wire.requestFrom(addr, (uint8_t)1, (uint8_t)true) != 1) return 0xFF;
  return Wire.read();
}

static uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
static uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

/* --- Lectura generica ADS1115 (canal 0..3, rango +-4.096V -> 0.125 mV/LSB) --- */
static float ads1115ReadMv(uint8_t addr, uint8_t ch) {
  if (ch > 3) return 0.0f;
  uint16_t mux = (uint16_t)(4 + ch) << 12; // single-ended AIN0..AIN3
  uint16_t cfg = 0x8000 | mux | 0x0200 | 0x0100 | 0x0080 | 0x0003;
  // OS=1 (start), PGA=+-4.096V (0x0200), MODE=single (0x0100), DR=128SPS

  Wire.beginTransmission(addr);
  Wire.write(0x01); // Config reg
  Wire.write((uint8_t)(cfg >> 8));
  Wire.write((uint8_t)(cfg & 0xFF));
  if (Wire.endTransmission() != 0) return 0.0f;

  vTaskDelay(pdMS_TO_TICKS(10));

  Wire.beginTransmission(addr);
  Wire.write(0x00); // Conversion reg
  if (Wire.endTransmission(false) != 0) return 0.0f;
  if (Wire.requestFrom(addr, (uint8_t)2, (uint8_t)true) != 2) return 0.0f;
  int16_t raw = ((int16_t)Wire.read() << 8) | Wire.read();
  if (raw < 0) raw = 0;
  return raw * 0.125f;
}

/* ------------------------------------------------------------------ */
void i2cPlugPlayBegin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  i2cPlugPlayScan();
}

void i2cPlugPlayScan() {
  uint8_t mask = 0;
  g_bmeAddr = 0;
  g_mpuAddr = 0;
  g_rtcAddr = 0;
  memset(g_adsFound, 0, sizeof(g_adsFound));
  memset(g_sbFound,  0, sizeof(g_sbFound));

  // 1. AHT20 / AHT10 (0x38)
  if (i2cProbe(0x38)) {
    mask |= I2C_DEV_AHT20;
    Wire.beginTransmission(0x38);
    Wire.write(0xBE); Wire.write(0x08); Wire.write(0x00);
    Wire.endTransmission();
  }

  // 2. BME280 / BMP280 (0x76 o 0x77)
  if (i2cProbe(0x76))      { g_bmeAddr = 0x76; mask |= I2C_DEV_BME280; }
  else if (i2cProbe(0x77)) { g_bmeAddr = 0x77; mask |= I2C_DEV_BME280; }

  // 3. Distinguir MPU-6050 (WHO_AM_I en 0x75) vs RTC DS3231 en 0x68, y PCF8563 en 0x51
  if (i2cProbe(0x51)) {
    g_rtcAddr = 0x51;  // PCF8563 (sin conflicto con MPU-6050!)
    mask |= I2C_DEV_RTC;
  }
  if (i2cProbe(0x69)) {
    uint8_t who = i2cReadReg8(0x69, 0x75);
    if (who == 0x68 || who == 0x70 || who == 0x71 || who == 0x73) {
      g_mpuAddr = 0x69;
      mask |= I2C_DEV_MPU6050;
    }
  }
  if (i2cProbe(0x68)) {
    uint8_t who = i2cReadReg8(0x68, 0x75);
    if (who == 0x68 || who == 0x70 || who == 0x71 || who == 0x73) {
      g_mpuAddr = 0x68;
      mask |= I2C_DEV_MPU6050;
      Wire.beginTransmission(0x68);
      Wire.write(0x6B); Wire.write(0x00); // despertar MPU
      Wire.endTransmission();
    } else if (g_rtcAddr == 0) {
      g_rtcAddr = 0x68; // DS3231
      mask |= I2C_DEV_RTC;
    }
  }

  // 4. Modulos ADS1115 (0x48..0x4B) para sensores analogicos plug-and-play
  for (uint8_t i = 0; i < 4; i++) {
    if (i2cProbe(0x48 + i)) {
      g_adsFound[i] = true;
      mask |= I2C_DEV_ADS1115;
    }
  }

  // 5. Placas inteligentes "Semilla-Bus" (0x20..0x27)
  for (uint8_t i = 0; i < 8; i++) {
    if (i2cProbe(0x20 + i)) {
      g_sbFound[i] = true;
      mask |= I2C_DEV_SEMILLA_BUS;
    }
  }

  if (mask != g_i2cMask) {
    g_i2cMask = mask;
    Serial.printf("[I2C-PnP] Dispositivos detectados: mask=0x%02X (BME=0x%02X MPU=0x%02X RTC=0x%02X)\n",
                  g_i2cMask, g_bmeAddr, g_mpuAddr, g_rtcAddr);
  }
}

/* ------------------------------------------------------------------ */
void i2cPlugPlayRead(TelemetryPayload &out) {
  // 1. AHT20 (0x38)
  if (g_i2cMask & I2C_DEV_AHT20) {
    Wire.beginTransmission(0x38);
    Wire.write(0xAC); Wire.write(0x33); Wire.write(0x00);
    if (Wire.endTransmission() == 0) {
      vTaskDelay(pdMS_TO_TICKS(85));
      if (Wire.requestFrom((uint8_t)0x38, (uint8_t)6) == 6) {
        uint8_t d[6];
        for (int i = 0; i < 6; i++) d[i] = Wire.read();
        if (!(d[0] & 0x80)) {
          uint32_t rawH = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
          uint32_t rawT = (((uint32_t)d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];
          float hum  = (float)rawH * 100.0f / 1048576.0f;
          float temp = (float)rawT * 200.0f / 1048576.0f - 50.0f;
          out.temp_c100    = (int16_t)(temp * 100.0f);
          out.hum_x100     = (uint16_t)(hum * 100.0f);
          out.sensorFlags |= FLAG_BME_OK;
        }
      }
    }
  }

  // 2. MPU-6050/6500/9250 (vibracion RMS)
  if (g_mpuAddr != 0) {
    const uint8_t N = 32;
    float mags[N], sum = 0;
    for (uint8_t i = 0; i < N; i++) {
      Wire.beginTransmission(g_mpuAddr);
      Wire.write(0x3B);
      Wire.endTransmission(false);
      if (Wire.requestFrom(g_mpuAddr, (uint8_t)6, (uint8_t)true) == 6) {
        int16_t ax = (Wire.read() << 8) | Wire.read();
        int16_t ay = (Wire.read() << 8) | Wire.read();
        int16_t az = (Wire.read() << 8) | Wire.read();
        mags[i] = sqrtf((float)ax*ax + (float)ay*ay + (float)az*az) / 16384.0f;
        sum += mags[i];
      }
      vTaskDelay(pdMS_TO_TICKS(2));
    }
    float mean = sum / N, acc = 0;
    for (uint8_t i = 0; i < N; i++) { float d = mags[i] - mean; acc += d * d; }
    out.vib_mg       = (uint16_t)(sqrtf(acc / N) * 1000.0f);
    out.sensorFlags |= FLAG_MPU_OK;
  }

  // 3. Modulos analogicos via ADS1115 (0x48=Aire/UV/Bat, 0x49=Agua pH)
  if (g_adsFound[0]) { // 0x48: MQ135 + ML8511 + Bateria
    out.mq135_raw = (uint16_t)ads1115ReadMv(0x48, 0);
    float uvMv = ads1115ReadMv(0x48, 1);
    float uv   = (uvMv - ML8511_MV_AT_ZERO) / ML8511_MV_PER_MWCM;
    if (uv < 0) uv = 0;
    out.uv_x100 = (uint16_t)(uv * 100.0f);
    out.sensorFlags |= FLAG_UV_OK;
  }
  if (g_adsFound[1]) { // 0x49: PH4502C
    float phMv = ads1115ReadMv(0x49, 0);
    float m  = (6.86f - 4.00f) / (PH_MV_AT_686 - PH_MV_AT_400);
    float b  = 4.00f - m * PH_MV_AT_400;
    float ph = constrain(m * phMv + b, 0.0f, 14.0f);
    out.ph_x100 = (uint16_t)(ph * 100.0f);
    out.sensorFlags |= FLAG_PH_OK;
  }

  // 4. Placas inteligentes "Semilla-Bus" (0x20..0x27, trama 8 bytes TEDS)
  for (uint8_t i = 0; i < 8; i++) {
    if (!g_sbFound[i]) continue;
    uint8_t addr = 0x20 + i;
    if (Wire.requestFrom(addr, (uint8_t)8, (uint8_t)true) == 8) {
      uint8_t buf[8];
      uint8_t x = 0;
      for (int k = 0; k < 8; k++) { buf[k] = Wire.read(); if (k < 7) x ^= buf[k]; }
      if (buf[0] == MESH_MAGIC && x == buf[7]) {
        uint16_t v1 = ((uint16_t)buf[2] << 8) | buf[3];
        uint16_t v2 = ((uint16_t)buf[4] << 8) | buf[5];
        switch (buf[1]) {
          case SB_TEMP_HUM:  out.temp_c100 = (int16_t)v1; out.hum_x100 = v2; out.sensorFlags |= FLAG_BME_OK; break;
          case SB_PRESSURE:  out.pres_hpa10 = v1; out.sensorFlags |= FLAG_BME_OK; break;
          case SB_AIR_MQ135: out.mq135_raw  = v1; break;
          case SB_AIR_PM:    out.pm25 = v1; out.pm10 = v2; out.sensorFlags |= FLAG_PM_OK; break;
          case SB_WATER_PH:  out.ph_x100 = v1; out.sensorFlags |= FLAG_PH_OK; break;
          case SB_UV_INDEX:  out.uv_x100 = v1; out.sensorFlags |= FLAG_UV_OK; break;
          case SB_ELEC_AC:   out.vrms_x10 = v1; out.irms_x100 = v2; out.sensorFlags |= FLAG_ELEC_OK; break;
          case SB_VIBRATION: out.vib_mg = v1; out.sensorFlags |= FLAG_MPU_OK; break;
          default: break;
        }
      }
    }
  }
}

uint8_t i2cPlugPlayDetectedMask() { return g_i2cMask; }

/* --- Lectura/Escritura de RTC I2C (DS3231 0x68 o PCF8563 0x51) ------- */
bool i2cRtcGetTime(uint32_t &unixEpochOut) {
  if (g_rtcAddr == 0) return false;
  uint8_t regStart = (g_rtcAddr == 0x51) ? 0x02 : 0x00;
  Wire.beginTransmission(g_rtcAddr);
  Wire.write(regStart);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(g_rtcAddr, (uint8_t)7, (uint8_t)true) != 7) return false;

  uint8_t r[7];
  for (int i = 0; i < 7; i++) r[i] = Wire.read();

  struct tm t = {};
  if (g_rtcAddr == 0x51) { // PCF8563
    t.tm_sec  = bcd2dec(r[0] & 0x7F);
    t.tm_min  = bcd2dec(r[1] & 0x7F);
    t.tm_hour = bcd2dec(r[2] & 0x3F);
    t.tm_mday = bcd2dec(r[3] & 0x3F);
    t.tm_mon  = bcd2dec(r[5] & 0x1F) - 1;
    t.tm_year = bcd2dec(r[6]) + 100;
  } else { // DS3231
    t.tm_sec  = bcd2dec(r[0] & 0x7F);
    t.tm_min  = bcd2dec(r[1] & 0x7F);
    t.tm_hour = bcd2dec(r[2] & 0x3F);
    t.tm_mday = bcd2dec(r[4] & 0x3F);
    t.tm_mon  = bcd2dec(r[5] & 0x1F) - 1;
    t.tm_year = bcd2dec(r[6]) + 100;
  }
  time_t ep = mktime(&t);
  if (ep < 1700000000L) return false;
  unixEpochOut = (uint32_t)ep;
  return true;
}

bool i2cRtcSetTime(uint32_t unixEpoch) {
  if (g_rtcAddr == 0) return false;
  time_t ep = (time_t)unixEpoch;
  struct tm t;
  gmtime_r(&ep, &t);

  Wire.beginTransmission(g_rtcAddr);
  if (g_rtcAddr == 0x51) { // PCF8563
    Wire.write(0x02);
    Wire.write(dec2bcd(t.tm_sec));
    Wire.write(dec2bcd(t.tm_min));
    Wire.write(dec2bcd(t.tm_hour));
    Wire.write(dec2bcd(t.tm_mday));
    Wire.write(dec2bcd(t.tm_wday));
    Wire.write(dec2bcd(t.tm_mon + 1));
    Wire.write(dec2bcd((t.tm_year >= 100) ? (t.tm_year - 100) : 0));
  } else { // DS3231
    Wire.write(0x00);
    Wire.write(dec2bcd(t.tm_sec));
    Wire.write(dec2bcd(t.tm_min));
    Wire.write(dec2bcd(t.tm_hour));
    Wire.write(dec2bcd(t.tm_wday + 1));
    Wire.write(dec2bcd(t.tm_mday));
    Wire.write(dec2bcd(t.tm_mon + 1));
    Wire.write(dec2bcd((t.tm_year >= 100) ? (t.tm_year - 100) : 0));
  }
  return (Wire.endTransmission() == 0);
}

#else  /* ENABLE_I2C_PLUGPLAY == 0 (stubs ligeros para modo solo-red) */

void    i2cPlugPlayBegin()                 {}
void    i2cPlugPlayScan()                  {}
void    i2cPlugPlayRead(TelemetryPayload &out) { (void)out; }
uint8_t i2cPlugPlayDetectedMask()          { return 0; }
bool    i2cRtcGetTime(uint32_t &out)       { (void)out; return false; }
bool    i2cRtcSetTime(uint32_t ep)         { (void)ep; return false; }

#endif
