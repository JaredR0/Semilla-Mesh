/* =====================================================================
 *  i2c_plugplay.cpp  —  Escaneo Automatico TCA9548A + Lectura Modular I2C
 *
 *  Desactivado por defecto en config.h (#define ENABLE_I2C_PLUGPLAY 0).
 *  Cuando lo pongas en 1, el ESP32-S3 detecta automaticamente el multiplexor
 *  TCA9548A (0x70) — o escanea el bus directo si no esta puesto — y lee
 *  AHT20, BME280/BMP280, MPU6050, RTC, ADS1115 y Arduino Nano (Semilla-Bus).
 * ===================================================================== */
#include "config.h"
#include "i2c_plugplay.h"

#if ENABLE_I2C_PLUGPLAY

#include <Wire.h>
#include <math.h>
#include <time.h>

static uint8_t g_i2cMask     = 0;
static bool    g_hasMux      = false;

static int8_t  g_ahtCh       = -2;  // -2 = no detectado, -1 = bus directo, 0..7 = canal TCA9548A
static uint8_t g_bmeAddr     = 0;
static int8_t  g_bmeCh       = -2;
static bool    g_bmeHasHum   = false;
static uint8_t g_mpuAddr     = 0;
static int8_t  g_mpuCh       = -2;
static uint8_t g_rtcAddr     = 0;   // 0x51 = PCF8563, 0x68 = DS3231
static int8_t  g_rtcCh       = -2;
static int8_t  g_adsCh[4]    = {-2, -2, -2, -2};              // 0x48..0x4B
static int8_t  g_sbCh[8]     = {-2, -2, -2, -2, -2, -2, -2, -2}; // 0x20..0x27

// Coeficientes de calibracion de fabrica del BME280 / BMP280
static struct {
  bool     loaded;
  uint16_t T1;  int16_t T2, T3;
  uint16_t P1;  int16_t P2, P3, P4, P5, P6, P7, P8, P9;
  uint8_t  H1, H3; int16_t H2, H4, H5; int8_t H6;
} g_bmeCal = {};

static bool i2cProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}

static void tcaSelect(int8_t ch) {
  if (!g_hasMux) return;
  Wire.beginTransmission(TCA9548A_ADDR);
  Wire.write((ch >= 0 && ch < 8) ? (uint8_t)(1U << ch) : 0x00);
  Wire.endTransmission();
}

static uint8_t i2cReadReg8(uint8_t addr, uint8_t reg) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFF;
  if (Wire.requestFrom(addr, (uint8_t)1, (uint8_t)true) != 1) return 0xFF;
  return Wire.read();
}

static bool i2cReadBytes(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, len, (uint8_t)true) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

static void i2cWriteReg8(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
static uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

/* --- Calibracion y lectura directa BME280 / BMP280 ------------------- */
static bool bmeLoadCalibration(uint8_t addr) {
  uint8_t c[26];
  if (!i2cReadBytes(addr, 0x88, c, 26)) return false;
  g_bmeCal.T1 = (uint16_t)c[0]  | ((uint16_t)c[1] << 8);
  g_bmeCal.T2 = (int16_t)((uint16_t)c[2]  | ((uint16_t)c[3] << 8));
  g_bmeCal.T3 = (int16_t)((uint16_t)c[4]  | ((uint16_t)c[5] << 8));
  g_bmeCal.P1 = (uint16_t)c[6]  | ((uint16_t)c[7] << 8);
  g_bmeCal.P2 = (int16_t)((uint16_t)c[8]  | ((uint16_t)c[9] << 8));
  g_bmeCal.P3 = (int16_t)((uint16_t)c[10] | ((uint16_t)c[11] << 8));
  g_bmeCal.P4 = (int16_t)((uint16_t)c[12] | ((uint16_t)c[13] << 8));
  g_bmeCal.P5 = (int16_t)((uint16_t)c[14] | ((uint16_t)c[15] << 8));
  g_bmeCal.P6 = (int16_t)((uint16_t)c[16] | ((uint16_t)c[17] << 8));
  g_bmeCal.P7 = (int16_t)((uint16_t)c[18] | ((uint16_t)c[19] << 8));
  g_bmeCal.P8 = (int16_t)((uint16_t)c[20] | ((uint16_t)c[21] << 8));
  g_bmeCal.P9 = (int16_t)((uint16_t)c[22] | ((uint16_t)c[23] << 8));
  g_bmeCal.H1 = c[25];

  uint8_t chipId = i2cReadReg8(addr, 0xD0);
  g_bmeHasHum = (chipId == 0x60); // 0x60 = BME280, 0x58 = BMP280
  if (g_bmeHasHum) {
    uint8_t h[7];
    if (!i2cReadBytes(addr, 0xE1, h, 7)) return false;
    g_bmeCal.H2 = (int16_t)((uint16_t)h[0] | ((uint16_t)h[1] << 8));
    g_bmeCal.H3 = h[2];
    g_bmeCal.H4 = (int16_t)(((int16_t)h[3] << 4) | (h[4] & 0x0F));
    g_bmeCal.H5 = (int16_t)(((int16_t)h[5] << 4) | (h[4] >> 4));
    g_bmeCal.H6 = (int8_t)h[6];
  }
  g_bmeCal.loaded = true;
  return true;
}

static bool bmeReadForced(uint8_t addr, float &tempC, float &presHpa, float &humPct) {
  if (!g_bmeCal.loaded && !bmeLoadCalibration(addr)) return false;
  if (g_bmeHasHum) i2cWriteReg8(addr, 0xF2, 0x01); // ctrl_hum x1
  i2cWriteReg8(addr, 0xF4, 0x25);                  // temp x1, pres x1, forced mode
  vTaskDelay(pdMS_TO_TICKS(12));

  uint8_t d[8];
  if (!i2cReadBytes(addr, 0xF7, d, g_bmeHasHum ? 8 : 6)) return false;
  int32_t adcP = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
  int32_t adcT = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);
  if (adcT == 0x80000 || adcP == 0x80000) return false;

  int32_t var1 = ((((adcT >> 3) - ((int32_t)g_bmeCal.T1 << 1))) * ((int32_t)g_bmeCal.T2)) >> 11;
  int32_t var2 = (((((adcT >> 4) - ((int32_t)g_bmeCal.T1)) * ((adcT >> 4) - ((int32_t)g_bmeCal.T1))) >> 12) *
                  ((int32_t)g_bmeCal.T3)) >> 14;
  int32_t tFine = var1 + var2;
  tempC = ((tFine * 5 + 128) >> 8) / 100.0f;

  int64_t p1 = (int64_t)tFine - 128000;
  int64_t p2 = p1 * p1 * (int64_t)g_bmeCal.P6;
  p2 = p2 + ((p1 * (int64_t)g_bmeCal.P5) << 17);
  p2 = p2 + (((int64_t)g_bmeCal.P4) << 35);
  p1 = ((p1 * p1 * (int64_t)g_bmeCal.P3) >> 8) + ((p1 * (int64_t)g_bmeCal.P2) << 12);
  p1 = (((((int64_t)1) << 47) + p1)) * ((int64_t)g_bmeCal.P1) >> 33;
  if (p1 == 0) return false;
  int64_t p = 1048576 - adcP;
  p = (((p << 31) - p2) * 3125) / p1;
  p1 = (((int64_t)g_bmeCal.P9) * (p >> 13) * (p >> 13)) >> 25;
  p2 = (((int64_t)g_bmeCal.P8) * p) >> 19;
  p = ((p + p1 + p2) >> 8) + (((int64_t)g_bmeCal.P7) << 4);
  presHpa = (float)p / 25600.0f;

  humPct = 0.0f;
  if (g_bmeHasHum) {
    int32_t adcH = ((int32_t)d[6] << 8) | d[7];
    int32_t h = tFine - 76800;
    h = (((((adcH << 14) - (((int32_t)g_bmeCal.H4) << 20) - (((int32_t)g_bmeCal.H5) * h)) + 16384) >> 15) *
         (((((((h * ((int32_t)g_bmeCal.H6)) >> 10) * (((h * ((int32_t)g_bmeCal.H3)) >> 11) + 32768)) >> 10) + 2097152) *
           ((int32_t)g_bmeCal.H2) + 8192) >> 14));
    h = h - (((((h >> 15) * (h >> 15)) >> 7) * ((int32_t)g_bmeCal.H1)) >> 4);
    if (h < 0) h = 0;
    if (h > 419430400) h = 419430400;
    humPct = (float)(h >> 12) / 1024.0f;
  }
  return true;
}

/* --- Lectura generica ADS1115 (canal 0..3, rango +-4.096V -> 0.125 mV/LSB) */
static float ads1115ReadMv(uint8_t addr, uint8_t ch) {
  if (ch > 3) return 0.0f;
  uint16_t mux = (uint16_t)(4 + ch) << 12;
  uint16_t cfg = 0x8000 | mux | 0x0200 | 0x0100 | 0x0080 | 0x0003;

  Wire.beginTransmission(addr);
  Wire.write(0x01);
  Wire.write((uint8_t)(cfg >> 8));
  Wire.write((uint8_t)(cfg & 0xFF));
  if (Wire.endTransmission() != 0) return 0.0f;

  vTaskDelay(pdMS_TO_TICKS(10));

  Wire.beginTransmission(addr);
  Wire.write(0x00);
  if (Wire.endTransmission(false) != 0) return 0.0f;
  if (Wire.requestFrom(addr, (uint8_t)2, (uint8_t)true) != 2) return 0.0f;
  int16_t raw = ((int16_t)Wire.read() << 8) | Wire.read();
  if (raw < 0) raw = 0;
  return raw * 0.125f;
}

/* --- Escaneo de un bus activo (directo ch=-1 o canal ch=0..7 del TCA9548A) */
static void scanSingleBus(int8_t ch, uint8_t &mask) {
  // 1. AHT20 / AHT10 (0x38)
  if (g_ahtCh == -2 && i2cProbe(0x38)) {
    g_ahtCh = ch;
    mask |= I2C_DEV_AHT20;
    Wire.beginTransmission(0x38);
    Wire.write(0xBE); Wire.write(0x08); Wire.write(0x00);
    Wire.endTransmission();
  }

  // 2. BME280 / BMP280 (0x76 o 0x77; ignorar 0x70 que es el propio TCA9548A)
  if (g_bmeAddr == 0) {
    if (i2cProbe(0x76))      { g_bmeAddr = 0x76; g_bmeCh = ch; g_bmeCal.loaded = false; bmeLoadCalibration(0x76); mask |= I2C_DEV_BME280; }
    else if (i2cProbe(0x77)) { g_bmeAddr = 0x77; g_bmeCh = ch; g_bmeCal.loaded = false; bmeLoadCalibration(0x77); mask |= I2C_DEV_BME280; }
  }

  // 3. RTC PCF8563 (0x51), MPU-6050 (0x68/0x69) y DS3231 (0x68)
  if (g_rtcAddr == 0 && i2cProbe(0x51)) {
    g_rtcAddr = 0x51; g_rtcCh = ch;
    mask |= I2C_DEV_RTC;
  }
  if (g_mpuAddr == 0 && i2cProbe(0x69)) {
    uint8_t who = i2cReadReg8(0x69, 0x75);
    if (who == 0x68 || who == 0x70 || who == 0x71 || who == 0x73) {
      g_mpuAddr = 0x69; g_mpuCh = ch;
      mask |= I2C_DEV_MPU6050;
      i2cWriteReg8(0x69, 0x6B, 0x00);
    }
  }
  if (i2cProbe(0x68)) {
    uint8_t who = i2cReadReg8(0x68, 0x75);
    if (g_mpuAddr == 0 && (who == 0x68 || who == 0x70 || who == 0x71 || who == 0x73)) {
      g_mpuAddr = 0x68; g_mpuCh = ch;
      mask |= I2C_DEV_MPU6050;
      i2cWriteReg8(0x68, 0x6B, 0x00);
    } else if (g_rtcAddr == 0) {
      g_rtcAddr = 0x68; g_rtcCh = ch; // DS3231
      mask |= I2C_DEV_RTC;
    }
  }

  // 4. ADS1115 (0x48..0x4B)
  for (uint8_t i = 0; i < 4; i++) {
    if (g_adsCh[i] == -2 && i2cProbe(0x48 + i)) {
      g_adsCh[i] = ch;
      mask |= I2C_DEV_ADS1115;
    }
  }

  // 5. Esclavos inteligentes "Semilla-Bus" (Arduino Nano 5V en 0x20..0x27)
  for (uint8_t i = 0; i < 8; i++) {
    if (g_sbCh[i] == -2 && i2cProbe(0x20 + i)) {
      g_sbCh[i] = ch;
      mask |= I2C_DEV_SEMILLA_BUS;
    }
  }
}

/* ------------------------------------------------------------------ */
void i2cPlugPlayBegin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  i2cPlugPlayScan();
}

void i2cPlugPlayScan() {
  uint8_t mask = 0;
  g_ahtCh   = -2;
  g_bmeAddr = 0; g_bmeCh = -2;
  g_mpuAddr = 0; g_mpuCh = -2;
  g_rtcAddr = 0; g_rtcCh = -2;
  for (int i = 0; i < 4; i++) g_adsCh[i] = -2;
  for (int i = 0; i < 8; i++) g_sbCh[i]  = -2;

  g_hasMux = i2cProbe(TCA9548A_ADDR);
  if (g_hasMux) {
    for (int8_t ch = 0; ch < 8; ch++) {
      tcaSelect(ch);
      scanSingleBus(ch, mask);
    }
    tcaSelect(-1); // dejar canales cerrados en reposo
  } else {
    scanSingleBus(-1, mask);
  }

  if (mask != g_i2cMask) {
    g_i2cMask = mask;
    Serial.printf("[I2C-PnP] MUX=%s | mask=0x%02X (BME=0x%02X MPU=0x%02X RTC=0x%02X)\n",
                  g_hasMux ? "TCA9548A(0x70)" : "DIRECTO",
                  g_i2cMask, g_bmeAddr, g_mpuAddr, g_rtcAddr);
  }
}

/* ------------------------------------------------------------------ */
void i2cPlugPlayRead(TelemetryPayload &out) {
  // 1. BME280 / BMP280 (0x76 o 0x77)
  if (g_bmeAddr != 0) {
    tcaSelect(g_bmeCh);
    float t = 0, p = 0, h = 0;
    if (bmeReadForced(g_bmeAddr, t, p, h) && t > -45.0f && t < 95.0f) {
      out.temp_c100 = (int16_t)(t * 100.0f);
      if (p > 300.0f && p < 1200.0f) out.pres_hpa10 = (uint16_t)(p * 10.0f);
      if (g_bmeHasHum && h >= 0.0f && h <= 100.0f) out.hum_x100 = (uint16_t)(h * 100.0f);
      out.sensorFlags |= FLAG_BME_OK;
    }
  }

  // 2. AHT20 (0x38 — sobreescribe temp/hum con mayor precision de humedad)
  if (g_ahtCh != -2) {
    tcaSelect(g_ahtCh);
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
          out.temp_c100    = (int16_t)(((float)rawT * 200.0f / 1048576.0f - 50.0f) * 100.0f);
          out.hum_x100     = (uint16_t)(((float)rawH * 100.0f / 1048576.0f) * 100.0f);
          out.sensorFlags |= FLAG_BME_OK;
        }
      }
    }
  }

  // 3. MPU-6050/6500/9250 (vibracion RMS)
  if (g_mpuAddr != 0) {
    tcaSelect(g_mpuCh);
    const uint8_t N = 32;
    float mags[N], sum = 0;
    for (uint8_t i = 0; i < N; i++) {
      uint8_t d[6];
      if (i2cReadBytes(g_mpuAddr, 0x3B, d, 6)) {
        int16_t ax = ((int16_t)d[0] << 8) | d[1];
        int16_t ay = ((int16_t)d[2] << 8) | d[3];
        int16_t az = ((int16_t)d[4] << 8) | d[5];
        mags[i] = sqrtf((float)ax * ax + (float)ay * ay + (float)az * az) / 16384.0f;
      } else {
        mags[i] = 1.0f;
      }
      sum += mags[i];
      vTaskDelay(pdMS_TO_TICKS(2));
    }
    float mean = sum / N, acc = 0;
    for (uint8_t i = 0; i < N; i++) { float df = mags[i] - mean; acc += df * df; }
    out.vib_mg       = (uint16_t)(sqrtf(acc / N) * 1000.0f);
    out.sensorFlags |= FLAG_MPU_OK;
  }

  // 4. Modulos analogicos via ADS1115 (0x48=Aire/UV, 0x49=Agua pH)
  if (g_adsCh[0] != -2) {
    tcaSelect(g_adsCh[0]);
    out.mq135_raw = (uint16_t)ads1115ReadMv(0x48, 0);
    float uvMv = ads1115ReadMv(0x48, 1);
    float uv   = (uvMv - ML8511_MV_AT_ZERO) / ML8511_MV_PER_MWCM;
    if (uv < 0) uv = 0;
    out.uv_x100 = (uint16_t)(uv * 100.0f);
    out.sensorFlags |= FLAG_UV_OK;
  }
  if (g_adsCh[1] != -2) {
    tcaSelect(g_adsCh[1]);
    float phMv = ads1115ReadMv(0x49, 0);
    float m  = (6.86f - 4.00f) / (PH_MV_AT_686 - PH_MV_AT_400);
    float b  = 4.00f - m * PH_MV_AT_400;
    float ph = constrain(m * phMv + b, 0.0f, 14.0f);
    out.ph_x100 = (uint16_t)(ph * 100.0f);
    out.sensorFlags |= FLAG_PH_OK;
  }

  // 5. Esclavos "Semilla-Bus" (Arduino Nano 5V en 0x20..0x27, trama 8 bytes Little-Endian)
  for (uint8_t i = 0; i < 8; i++) {
    if (g_sbCh[i] == -2) continue;
    tcaSelect(g_sbCh[i]);
    uint8_t addr = 0x20 + i;
    if (Wire.requestFrom(addr, (uint8_t)8, (uint8_t)true) == 8) {
      uint8_t buf[8], x = 0;
      for (int k = 0; k < 8; k++) { buf[k] = Wire.read(); if (k < 7) x ^= buf[k]; }
      // Validar magic 'S' (0x53), checksum XOR y bit0 READY en statusFlags (buf[6])
      if (buf[0] == MESH_MAGIC && x == buf[7] && (buf[6] & 0x01)) {
        int16_t  s1 = (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8));
        int16_t  s2 = (int16_t)((uint16_t)buf[4] | ((uint16_t)buf[5] << 8));
        uint16_t v1 = (s1 > 0) ? (uint16_t)s1 : 0;
        uint16_t v2 = (s2 > 0) ? (uint16_t)s2 : 0;
        switch (buf[1]) {
          case SB_SOIL_OR_TH:
            out.hum_x100 = v1;
            if (s2 != 0) out.temp_c100 = s2;
            out.sensorFlags |= FLAG_BME_OK;
            break;
          case SB_PRESSURE:  out.pres_hpa10 = v1; out.sensorFlags |= FLAG_BME_OK; break;
          case SB_AIR_MQ:    out.mq135_raw  = v1; break;
          case SB_AIR_PM:    out.pm25 = v1; out.pm10 = v2; out.sensorFlags |= FLAG_PM_OK; break;
          case SB_WATER_PH:  out.ph_x100 = v1; out.sensorFlags |= FLAG_PH_OK; break;
          case SB_UV_LIGHT:  out.uv_x100 = v1; out.sensorFlags |= FLAG_UV_OK; break;
          case SB_ELEC_AC:   out.vrms_x10 = v1; out.irms_x100 = v2; out.sensorFlags |= FLAG_ELEC_OK; break;
          case SB_VIB_HALL:  out.vib_mg = v1; out.sensorFlags |= FLAG_MPU_OK; break;
          default: break;
        }
      }
    }
  }

  tcaSelect(-1);
}

uint8_t i2cPlugPlayDetectedMask() { return g_i2cMask; }

/* --- Lectura/Escritura de RTC I2C (DS3231 0x68 o PCF8563 0x51) ------- */
bool i2cRtcGetTime(uint32_t &unixEpochOut) {
  if (g_rtcAddr == 0) return false;
  tcaSelect(g_rtcCh);
  uint8_t regStart = (g_rtcAddr == 0x51) ? 0x02 : 0x00;
  uint8_t r[7];
  bool ok = i2cReadBytes(g_rtcAddr, regStart, r, 7);
  tcaSelect(-1);
  if (!ok) return false;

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

  tcaSelect(g_rtcCh);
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
  bool ok = (Wire.endTransmission() == 0);
  tcaSelect(-1);
  return ok;
}

#else  /* ENABLE_I2C_PLUGPLAY == 0 (stubs ligeros para modo solo-red) */

void    i2cPlugPlayBegin()                 {}
void    i2cPlugPlayScan()                  {}
void    i2cPlugPlayRead(TelemetryPayload &out) { (void)out; }
uint8_t i2cPlugPlayDetectedMask()          { return 0; }
bool    i2cRtcGetTime(uint32_t &out)       { (void)out; return false; }
bool    i2cRtcSetTime(uint32_t ep)         { (void)ep; return false; }

#endif
