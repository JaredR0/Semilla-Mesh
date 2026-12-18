/* =====================================================================
 *  i2c_plugplay.cpp  —  Escaneo Automatico TCA9548A + Lectura Modular I2C
 *
 *  Activo por defecto en config.h (#define ENABLE_I2C_PLUGPLAY 1).
 *  Seguro en nodos sin sensores conectados (sin bloqueos ni spam Serial).
 *  Detecta automaticamente el multiplexor TCA9548A (0x70) — o escanea el
 *  bus directo si no esta puesto — y lee AHT20, BME280/BMP280, MPU6050,
 *  RTC, ADS1115 y esclavos Arduino Nano 5V (Semilla-Bus 0x20..0x27).
 * ===================================================================== */
#include "config.h"
#include "i2c_plugplay.h"

#if ENABLE_I2C_PLUGPLAY

#include <Wire.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static SemaphoreHandle_t g_i2cMux = nullptr;
static volatile uint8_t  g_i2cMask = 0;
static bool              g_hasMux  = false;
static bool              g_firstScan = true;
static bool              g_busStuck  = false;
static uint32_t          g_lastStuckWarnMs = 0;

static int8_t  g_ahtCh       = -2;  // -2 = no detectado, -1 = bus directo, 0..7 = canal TCA9548A
static uint8_t g_bmeAddr     = 0;
static int8_t  g_bmeCh       = -2;
static bool    g_bmeHasHum   = false;
static uint8_t g_mpuAddr     = 0;
static int8_t  g_mpuCh       = -2;
static uint8_t g_rtcAddr     = 0;   // 0x51 = PCF8563, 0x68 = DS3231
static int8_t  g_rtcCh       = -2;
static int8_t  g_adsCh[4]    = {-2, -2, -2, -2};               // 0x48..0x4B
static int8_t  g_sbCh[8]     = {-2, -2, -2, -2, -2, -2, -2, -2}; // 0x20..0x27

// Estado de diagnostico por esclavo Semilla-Bus (evita spam en Serial)
static uint8_t g_sbErrCode[8]    = {0};
static uint8_t g_sbErrCnt[8]     = {0};
static uint8_t g_sbLoggedType[8] = {0};

// Coeficientes de calibracion de fabrica del BME280 / BMP280
typedef struct {
  bool     loaded;
  bool     hasHum;
  uint16_t T1;  int16_t T2, T3;
  uint16_t P1;  int16_t P2, P3, P4, P5, P6, P7, P8, P9;
  uint8_t  H1, H3; int16_t H2, H4, H5; int8_t H6;
} BmeCalData;

static BmeCalData g_bmeCal = {};

static bool lockI2c(TickType_t ticks = pdMS_TO_TICKS(150)) {
  if (!g_i2cMux) return true;
  return xSemaphoreTake(g_i2cMux, ticks) == pdTRUE;
}

static void unlockI2c() {
  if (g_i2cMux) xSemaphoreGive(g_i2cMux);
}

static const char *fmtCh(int8_t ch, char buf[10]) {
  if (ch < 0) return "DIRECTO";
  snprintf(buf, 10, "CH%d", (int)ch);
  return buf;
}

/* --- Verificacion fisica de lineas SDA/SCL (detecta cortos a GND) ---- */
static bool i2cBusLinesHealthy() {
  int sda = digitalRead(PIN_I2C_SDA);
  int scl = digitalRead(PIN_I2C_SCL);
  if (sda == LOW || scl == LOW) {
    uint32_t now = millis();
    if (!g_busStuck || (now - g_lastStuckWarnMs) >= 30000UL) {
      Serial.printf("[I2C-DIAG] ALERTA: SDA o SCL pegado a GND! "
                    "(SDA=GPIO%d:%d, SCL=GPIO%d:%d) Revisa cableado / pull-ups 4.7k\n",
                    PIN_I2C_SDA, sda, PIN_I2C_SCL, scl);
      g_lastStuckWarnMs = now;
    }
    g_busStuck = true;
    return false;
  }
  if (g_busStuck) {
    Serial.println("[I2C-DIAG] Bus I2C recuperado (SDA=1, SCL=1) — re-escaneando...");
    g_busStuck = false;
  }
  return true;
}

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
  if (Wire.requestFrom(addr, len, (uint8_t)true) != len) {
    while (Wire.available()) Wire.read();
    return false;
  }
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

static bool i2cWriteReg8(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission() == 0);
}

static uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
static uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

/* --- Calibracion y lectura directa BME280 / BMP280 ------------------- */
static bool bmeLoadCalibration(uint8_t addr) {
  uint8_t chipId = i2cReadReg8(addr, 0xD0);
  // 0x60 = BME280; 0x58 (y muestras 0x56/0x57) = BMP280
  if (chipId != 0x60 && chipId != 0x58 && chipId != 0x56 && chipId != 0x57) {
    return false;
  }

  uint8_t c[26];
  if (!i2cReadBytes(addr, 0x88, c, 26)) return false;

  BmeCalData cal = {};
  cal.T1 = (uint16_t)c[0]  | ((uint16_t)c[1] << 8);
  cal.T2 = (int16_t)((uint16_t)c[2]  | ((uint16_t)c[3] << 8));
  cal.T3 = (int16_t)((uint16_t)c[4]  | ((uint16_t)c[5] << 8));
  cal.P1 = (uint16_t)c[6]  | ((uint16_t)c[7] << 8);
  cal.P2 = (int16_t)((uint16_t)c[8]  | ((uint16_t)c[9] << 8));
  cal.P3 = (int16_t)((uint16_t)c[10] | ((uint16_t)c[11] << 8));
  cal.P4 = (int16_t)((uint16_t)c[12] | ((uint16_t)c[13] << 8));
  cal.P5 = (int16_t)((uint16_t)c[14] | ((uint16_t)c[15] << 8));
  cal.P6 = (int16_t)((uint16_t)c[16] | ((uint16_t)c[17] << 8));
  cal.P7 = (int16_t)((uint16_t)c[18] | ((uint16_t)c[19] << 8));
  cal.P8 = (int16_t)((uint16_t)c[20] | ((uint16_t)c[21] << 8));
  cal.P9 = (int16_t)((uint16_t)c[22] | ((uint16_t)c[23] << 8));
  cal.H1 = c[25];

  cal.hasHum = (chipId == 0x60);
  if (cal.hasHum) {
    uint8_t h[7];
    if (!i2cReadBytes(addr, 0xE1, h, 7)) return false;
    cal.H2 = (int16_t)((uint16_t)h[0] | ((uint16_t)h[1] << 8));
    cal.H3 = h[2];
    // Datasheet Bosch BME280: dig_H4 y dig_H5 son enteros con signo de 12 bits (sign-extended)
    cal.H4 = (int16_t)(((uint16_t)(int16_t)(int8_t)h[3] << 4) | (h[4] & 0x0F));
    cal.H5 = (int16_t)(((uint16_t)(int16_t)(int8_t)h[5] << 4) | (h[4] >> 4));
    cal.H6 = (int8_t)h[6];
  }
  cal.loaded = true;
  g_bmeCal = cal;
  g_bmeHasHum = cal.hasHum;
  return true;
}

static bool bmeReadForced(uint8_t addr, float &tempC, float &presHpa,
                          float &humPct, bool &humValid) {
  humValid = false;
  if (!g_bmeCal.loaded && !bmeLoadCalibration(addr)) return false;
  if (g_bmeHasHum) {
    if (!i2cWriteReg8(addr, 0xF2, 0x01)) return false; // ctrl_hum x1
  }
  if (!i2cWriteReg8(addr, 0xF4, 0x25)) return false;   // temp x1, pres x1, forced mode
  vTaskDelay(pdMS_TO_TICKS(15));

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
    if (adcH != 0x8000) {
      int32_t h = tFine - 76800;
      h = (((((adcH << 14) - (((int32_t)g_bmeCal.H4) << 20) - (((int32_t)g_bmeCal.H5) * h)) + 16384) >> 15) *
           (((((((h * ((int32_t)g_bmeCal.H6)) >> 10) * (((h * ((int32_t)g_bmeCal.H3)) >> 11) + 32768)) >> 10) + 2097152) *
             ((int32_t)g_bmeCal.H2) + 8192) >> 14));
      h = h - (((((h >> 15) * (h >> 15)) >> 7) * ((int32_t)g_bmeCal.H1)) >> 4);
      if (h < 0) h = 0;
      if (h > 419430400) h = 419430400;
      humPct = (float)(h >> 12) / 1024.0f;
      humValid = true;
    }
  }
  return true;
}

/* --- Lectura generica ADS1115 (canal 0..3, rango +-4.096V -> 0.125 mV/LSB) */
static bool ads1115ReadMv(uint8_t addr, uint8_t ch, float &outMv) {
  outMv = 0.0f;
  if (ch > 3) return false;
  uint16_t mux = (uint16_t)(4 + ch) << 12;
  uint16_t cfg = 0x8000 | mux | 0x0200 | 0x0100 | 0x0080 | 0x0003;

  Wire.beginTransmission(addr);
  Wire.write(0x01);
  Wire.write((uint8_t)(cfg >> 8));
  Wire.write((uint8_t)(cfg & 0xFF));
  if (Wire.endTransmission() != 0) return false;

  vTaskDelay(pdMS_TO_TICKS(10));

  Wire.beginTransmission(addr);
  Wire.write(0x00);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, (uint8_t)2, (uint8_t)true) != 2) {
    while (Wire.available()) Wire.read();
    return false;
  }
  int16_t raw = ((int16_t)Wire.read() << 8) | Wire.read();
  if (raw < 0) raw = 0;
  outMv = raw * 0.125f;
  return true;
}

/* --- Escaneo de un bus activo (directo ch=-1 o canal ch=0..7 del TCA9548A) */
static void scanSingleBus(int8_t ch, uint8_t &mask) {
  // 1. AHT20 / AHT10 (0x38)
  if (g_ahtCh == -2 && i2cProbe(0x38)) {
    g_ahtCh = ch;
    mask |= I2C_DEV_AHT20;
    // Solo inicializar calibracion si el bit CAL (bit3) del byte de estado es 0
    uint8_t st = 0;
    if (Wire.requestFrom((uint8_t)0x38, (uint8_t)1, (uint8_t)true) == 1) {
      st = Wire.read();
    }
    if ((st & 0x08) == 0) {
      Wire.beginTransmission(0x38);
      Wire.write(0xBE); Wire.write(0x08); Wire.write(0x00);
      Wire.endTransmission();
    }
  }

  // 2. BME280 / BMP280 (0x76 o 0x77; validando ChipID 0x60/0x58)
  if (g_bmeAddr == 0) {
    if (i2cProbe(0x76) && bmeLoadCalibration(0x76)) {
      g_bmeAddr = 0x76; g_bmeCh = ch; mask |= I2C_DEV_BME280;
    } else if (i2cProbe(0x77) && bmeLoadCalibration(0x77)) {
      g_bmeAddr = 0x77; g_bmeCh = ch; mask |= I2C_DEV_BME280;
    }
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

static bool shouldLogSbErr(uint8_t idx, uint8_t errCode) {
  if (g_sbErrCode[idx] != errCode) {
    g_sbErrCode[idx] = errCode;
    g_sbErrCnt[idx]  = 1;
    return true;
  }
  if (g_sbErrCnt[idx] < 250) g_sbErrCnt[idx]++;
  return (g_sbErrCnt[idx] <= 2) || ((g_sbErrCnt[idx] % 5) == 0);
}

/* ------------------------------------------------------------------ */
void i2cPlugPlayBegin() {
  if (!g_i2cMux) g_i2cMux = xSemaphoreCreateMutex();

  // Pull-ups internos antes de inicializar Wire: garantiza SDA/SCL=HIGH
  // en nodos sin sensores conectados (sin pines flotantes ni falsas alertas)
  pinMode(PIN_I2C_SDA, INPUT_PULLUP);
  pinMode(PIN_I2C_SCL, INPUT_PULLUP);
  delay(2);

  // Recuperacion de bus si un esclavo quedo reteniendo SDA tras reinicio
  if (digitalRead(PIN_I2C_SDA) == LOW && digitalRead(PIN_I2C_SCL) == HIGH) {
    for (uint8_t i = 0; i < 9 && digitalRead(PIN_I2C_SDA) == LOW; i++) {
      pinMode(PIN_I2C_SCL, OUTPUT);
      digitalWrite(PIN_I2C_SCL, LOW);
      delayMicroseconds(6);
      pinMode(PIN_I2C_SCL, INPUT_PULLUP);
      delayMicroseconds(6);
    }
  }

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(40); // Evita congelar TaskSensors ante cables sueltos o cortos
  i2cPlugPlayScan();
}

void i2cPlugPlayScan() {
  if (!lockI2c(pdMS_TO_TICKS(200))) return;

  bool    prevHasMux   = g_hasMux;
  int8_t  prevAhtCh    = g_ahtCh;
  uint8_t prevBmeAddr  = g_bmeAddr;
  int8_t  prevBmeCh    = g_bmeCh;
  bool    prevBmeHum   = g_bmeHasHum;
  uint8_t prevMpuAddr  = g_mpuAddr;
  int8_t  prevMpuCh    = g_mpuCh;
  uint8_t prevRtcAddr  = g_rtcAddr;
  int8_t  prevRtcCh    = g_rtcCh;
  int8_t  prevAdsCh[4];
  int8_t  prevSbCh[8];
  memcpy(prevAdsCh, g_adsCh, sizeof(prevAdsCh));
  memcpy(prevSbCh,  g_sbCh,  sizeof(prevSbCh));

  uint8_t mask = 0;
  g_ahtCh   = -2;
  g_bmeAddr = 0; g_bmeCh = -2;
  g_mpuAddr = 0; g_mpuCh = -2;
  g_rtcAddr = 0; g_rtcCh = -2;
  for (int i = 0; i < 4; i++) g_adsCh[i] = -2;
  for (int i = 0; i < 8; i++) g_sbCh[i]  = -2;

  bool healthy = i2cBusLinesHealthy();
  if (!healthy) {
    g_hasMux = false;
    g_bmeCal.loaded = false;
    g_i2cMask = 0;
    g_firstScan = false;
    unlockI2c();
    return;
  }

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
  if (g_bmeAddr == 0) g_bmeCal.loaded = false;

  // Reportar solo cambios reales en dispositivos o canales (cero spam en reposo)
  bool changed = (g_hasMux != prevHasMux) || (mask != g_i2cMask) ||
                 (g_ahtCh != prevAhtCh) ||
                 (g_bmeAddr != prevBmeAddr) || (g_bmeCh != prevBmeCh) ||
                 (g_mpuAddr != prevMpuAddr) || (g_mpuCh != prevMpuCh) ||
                 (g_rtcAddr != prevRtcAddr) || (g_rtcCh != prevRtcCh) ||
                 (memcmp(g_adsCh, prevAdsCh, sizeof(prevAdsCh)) != 0) ||
                 (memcmp(g_sbCh,  prevSbCh,  sizeof(prevSbCh))  != 0);

  g_i2cMask = mask;

  if (changed) {
    char cBuf[10];
    if (g_hasMux && !prevHasMux) {
      Serial.printf("[I2C-PnP] + DETECTADO: Multiplexor TCA9548A @ 0x%02X\n", TCA9548A_ADDR);
    } else if (!g_hasMux && prevHasMux) {
      Serial.printf("[I2C-PnP] - PERDIDO: Multiplexor TCA9548A @ 0x%02X\n", TCA9548A_ADDR);
    }

    if (g_ahtCh != prevAhtCh) {
      if (g_ahtCh != -2) Serial.printf("[I2C-PnP] + DETECTADO: AHT20 @ 0x38 en %s\n", fmtCh(g_ahtCh, cBuf));
      else               Serial.printf("[I2C-PnP] - PERDIDO: AHT20 @ 0x38 (estaba en %s)\n", fmtCh(prevAhtCh, cBuf));
    }
    if (g_bmeAddr != prevBmeAddr || g_bmeCh != prevBmeCh) {
      if (g_bmeAddr != 0) Serial.printf("[I2C-PnP] + DETECTADO: %s @ 0x%02X en %s\n",
                                        g_bmeHasHum ? "BME280" : "BMP280", g_bmeAddr, fmtCh(g_bmeCh, cBuf));
      else                Serial.printf("[I2C-PnP] - PERDIDO: %s @ 0x%02X (estaba en %s)\n",
                                        prevBmeHum ? "BME280" : "BMP280", prevBmeAddr, fmtCh(prevBmeCh, cBuf));
    }
    if (g_mpuAddr != prevMpuAddr || g_mpuCh != prevMpuCh) {
      if (g_mpuAddr != 0) Serial.printf("[I2C-PnP] + DETECTADO: MPU6050 @ 0x%02X en %s\n", g_mpuAddr, fmtCh(g_mpuCh, cBuf));
      else                Serial.printf("[I2C-PnP] - PERDIDO: MPU6050 @ 0x%02X (estaba en %s)\n", prevMpuAddr, fmtCh(prevMpuCh, cBuf));
    }
    if (g_rtcAddr != prevRtcAddr || g_rtcCh != prevRtcCh) {
      if (g_rtcAddr != 0) Serial.printf("[I2C-PnP] + DETECTADO: RTC %s @ 0x%02X en %s\n",
                                        (g_rtcAddr == 0x51) ? "PCF8563" : "DS3231", g_rtcAddr, fmtCh(g_rtcCh, cBuf));
      else                Serial.printf("[I2C-PnP] - PERDIDO: RTC @ 0x%02X (estaba en %s)\n", prevRtcAddr, fmtCh(prevRtcCh, cBuf));
    }
    for (uint8_t i = 0; i < 4; i++) {
      if (g_adsCh[i] != prevAdsCh[i]) {
        if (g_adsCh[i] != -2) Serial.printf("[I2C-PnP] + DETECTADO: ADS1115 @ 0x%02X en %s\n", 0x48 + i, fmtCh(g_adsCh[i], cBuf));
        else                  Serial.printf("[I2C-PnP] - PERDIDO: ADS1115 @ 0x%02X (estaba en %s)\n", 0x48 + i, fmtCh(prevAdsCh[i], cBuf));
      }
    }
    for (uint8_t i = 0; i < 8; i++) {
      if (g_sbCh[i] != prevSbCh[i]) {
        g_sbErrCode[i] = 0;
        g_sbErrCnt[i]  = 0;
        g_sbLoggedType[i] = 0;
        if (g_sbCh[i] != -2) Serial.printf("[I2C-PnP] + DETECTADO: Semilla-Bus @ 0x%02X en %s\n", 0x20 + i, fmtCh(g_sbCh[i], cBuf));
        else                 Serial.printf("[I2C-PnP] - PERDIDO: Semilla-Bus @ 0x%02X (estaba en %s)\n", 0x20 + i, fmtCh(prevSbCh[i], cBuf));
      }
    }

    Serial.printf("[I2C-PnP] Bus=%s | mask=0x%02X (BME=0x%02X MPU=0x%02X RTC=0x%02X)\n",
                  g_hasMux ? "TCA9548A(0x70)" : "DIRECTO",
                  (unsigned)g_i2cMask, g_bmeAddr, g_mpuAddr, g_rtcAddr);
  } else if (g_firstScan) {
    Serial.printf("[I2C-PnP] Bus listo (SDA=%d, SCL=%d, 100kHz, timeout=40ms) — "
                  "sin sensores conectados (hot-plug cada %lus)\n",
                  PIN_I2C_SDA, PIN_I2C_SCL, (unsigned long)(I2C_RESCAN_PERIOD_MS / 1000UL));
  }

  g_firstScan = false;
  unlockI2c();
}

/* ------------------------------------------------------------------ */
void i2cPlugPlayRead(TelemetryPayload &out) {
  if (g_i2cMask == 0) return; // Camino rapido (<1 us) cuando no hay sensores conectados
  if (!lockI2c(pdMS_TO_TICKS(200))) return;

  if (!i2cBusLinesHealthy()) {
    unlockI2c();
    return;
  }

  // 1. BME280 / BMP280 (0x76 o 0x77)
  if (g_bmeAddr != 0) {
    tcaSelect(g_bmeCh);
    float t = 0, p = 0, h = 0;
    bool humValid = false;
    if (bmeReadForced(g_bmeAddr, t, p, h, humValid) && t > -45.0f && t < 95.0f) {
      out.temp_c100 = (int16_t)(t * 100.0f);
      if (p > 300.0f && p < 1200.0f) out.pres_hpa10 = (uint16_t)(p * 10.0f);
      if (humValid && h >= 0.0f && h <= 100.0f) out.hum_x100 = (uint16_t)(h * 100.0f);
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
      if (Wire.requestFrom((uint8_t)0x38, (uint8_t)6, (uint8_t)true) == 6) {
        uint8_t d[6];
        for (int i = 0; i < 6; i++) d[i] = Wire.read();
        if (!(d[0] & 0x80)) {
          uint32_t rawH = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
          uint32_t rawT = (((uint32_t)d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];
          out.temp_c100    = (int16_t)(((float)rawT * 200.0f / 1048576.0f - 50.0f) * 100.0f);
          out.hum_x100     = (uint16_t)(((float)rawH * 100.0f / 1048576.0f) * 100.0f);
          out.sensorFlags |= FLAG_BME_OK;
        }
      } else {
        while (Wire.available()) Wire.read();
      }
    }
  }

  // 3. MPU-6050/6500/9250 (vibracion RMS — aborta rapido si se suelta el cable)
  if (g_mpuAddr != 0) {
    tcaSelect(g_mpuCh);
    const uint8_t N = 32;
    float mags[N], sum = 0.0f;
    uint8_t okCnt = 0, consecFail = 0;
    for (uint8_t i = 0; i < N; i++) {
      uint8_t d[6];
      if (i2cReadBytes(g_mpuAddr, 0x3B, d, 6)) {
        int16_t ax = ((int16_t)d[0] << 8) | d[1];
        int16_t ay = ((int16_t)d[2] << 8) | d[3];
        int16_t az = ((int16_t)d[4] << 8) | d[5];
        float m = sqrtf((float)ax * ax + (float)ay * ay + (float)az * az) / 16384.0f;
        mags[okCnt++] = m;
        sum += m;
        consecFail = 0;
      } else {
        if (++consecFail >= 3) break;
      }
      vTaskDelay(pdMS_TO_TICKS(2));
    }
    if (okCnt >= (N / 2)) {
      float mean = sum / okCnt, acc = 0.0f;
      for (uint8_t i = 0; i < okCnt; i++) { float df = mags[i] - mean; acc += df * df; }
      out.vib_mg       = (uint16_t)(sqrtf(acc / okCnt) * 1000.0f);
      out.sensorFlags |= FLAG_MPU_OK;
    }
  }

  // 4. Modulos analogicos via ADS1115 (0x48=Aire/UV, 0x49=Agua pH)
  if (g_adsCh[0] != -2) {
    tcaSelect(g_adsCh[0]);
    float mqMv = 0.0f, uvMv = 0.0f;
    if (ads1115ReadMv(0x48, 0, mqMv)) {
      out.mq135_raw = (uint16_t)mqMv;
    }
    if (ads1115ReadMv(0x48, 1, uvMv)) {
      float uv = (uvMv - ML8511_MV_AT_ZERO) / ML8511_MV_PER_MWCM;
      if (uv < 0) uv = 0;
      out.uv_x100 = (uint16_t)(uv * 100.0f);
      out.sensorFlags |= FLAG_UV_OK;
    }
  }
  if (g_adsCh[1] != -2) {
    tcaSelect(g_adsCh[1]);
    float phMv = 0.0f;
    if (ads1115ReadMv(0x49, 0, phMv)) {
      float m  = (6.86f - 4.00f) / (PH_MV_AT_686 - PH_MV_AT_400);
      float b  = 4.00f - m * PH_MV_AT_400;
      float ph = constrain(m * phMv + b, 0.0f, 14.0f);
      out.ph_x100 = (uint16_t)(ph * 100.0f);
      out.sensorFlags |= FLAG_PH_OK;
    }
  }

  // 5. Esclavos "Semilla-Bus" (Arduino Nano 5V en 0x20..0x27, trama 8 bytes Little-Endian)
  char chBuf[10];
  for (uint8_t i = 0; i < 8; i++) {
    if (g_sbCh[i] == -2) continue;
    tcaSelect(g_sbCh[i]);
    uint8_t addr = 0x20 + i;
    uint8_t got = Wire.requestFrom(addr, (uint8_t)8, (uint8_t)true);
    if (got != 8) {
      while (Wire.available()) Wire.read();
      if (shouldLogSbErr(i, 1)) {
        Serial.printf("[I2C-PnP] WARN Semilla-Bus 0x%02X (%s): recibidos %u/8 bytes (revisa cableado/pull-ups)\n",
                      addr, fmtCh(g_sbCh[i], chBuf), got);
      }
      continue;
    }

    uint8_t buf[8], x = 0;
    for (int k = 0; k < 8; k++) { buf[k] = Wire.read(); if (k < 7) x ^= buf[k]; }

    // Validar magic 'S' (0x53), checksum XOR y bit0 READY en statusFlags (buf[6])
    if (buf[0] != MESH_MAGIC) {
      if (shouldLogSbErr(i, 2)) {
        Serial.printf("[I2C-PnP] WARN Semilla-Bus 0x%02X (%s): trama descartada por magic=0x%02X "
                      "(esperado 0x53 'S') raw=[%02X %02X %02X %02X %02X %02X %02X %02X]\n",
                      addr, fmtCh(g_sbCh[i], chBuf), buf[0],
                      buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7]);
      }
      continue;
    }
    if (x != buf[7]) {
      if (shouldLogSbErr(i, 3)) {
        Serial.printf("[I2C-PnP] WARN Semilla-Bus 0x%02X (%s): trama descartada por XOR invalido "
                      "(calc=0x%02X rx=0x%02X)\n",
                      addr, fmtCh(g_sbCh[i], chBuf), x, buf[7]);
      }
      continue;
    }
    if (!(buf[6] & 0x01)) {
      if (shouldLogSbErr(i, 4)) {
        Serial.printf("[I2C-PnP] INFO Semilla-Bus 0x%02X (%s): trama descartada porque READY=0 "
                      "(flags=0x%02X, type=%u)\n",
                      addr, fmtCh(g_sbCh[i], chBuf), buf[6], buf[1]);
      }
      continue;
    }

    g_sbErrCode[i] = 0;
    g_sbErrCnt[i]  = 0;

    int16_t  s1 = (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8));
    int16_t  s2 = (int16_t)((uint16_t)buf[4] | ((uint16_t)buf[5] << 8));
    uint16_t v1 = (s1 > 0) ? (uint16_t)s1 : 0;
    uint16_t v2 = (s2 > 0) ? (uint16_t)s2 : 0;

    if (g_sbLoggedType[i] != buf[1]) {
      g_sbLoggedType[i] = buf[1];
      Serial.printf("[I2C-PnP] Semilla-Bus 0x%02X (%s) OK -> type=%u val1=%d val2=%d flags=0x%02X\n",
                    addr, fmtCh(g_sbCh[i], chBuf), buf[1], (int)s1, (int)s2, buf[6]);
    }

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

  tcaSelect(-1);
  unlockI2c();
}

uint8_t i2cPlugPlayDetectedMask() { return g_i2cMask; }

/* --- Lectura/Escritura de RTC I2C (DS3231 0x68 o PCF8563 0x51) ------- */
bool i2cRtcGetTime(uint32_t &unixEpochOut) {
  if (g_rtcAddr == 0) return false;
  if (!lockI2c(pdMS_TO_TICKS(150))) return false;
  if (g_rtcAddr == 0 || !i2cBusLinesHealthy()) { unlockI2c(); return false; }

  tcaSelect(g_rtcCh);
  uint8_t regStart = (g_rtcAddr == 0x51) ? 0x02 : 0x00;
  uint8_t r[7];
  bool ok = i2cReadBytes(g_rtcAddr, regStart, r, 7);
  tcaSelect(-1);
  uint8_t rtcAddrSnap = g_rtcAddr;
  unlockI2c();
  if (!ok) return false;

  struct tm t = {};
  if (rtcAddrSnap == 0x51) { // PCF8563
    if (r[0] & 0x80) return false; // Bit VL=1 -> integridad de reloj perdida
    t.tm_sec  = bcd2dec(r[0] & 0x7F);
    t.tm_min  = bcd2dec(r[1] & 0x7F);
    t.tm_hour = bcd2dec(r[2] & 0x3F);
    t.tm_mday = bcd2dec(r[3] & 0x3F);
    t.tm_mon  = bcd2dec(r[5] & 0x1F) - 1;
    t.tm_year = bcd2dec(r[6]) + 100;
  } else { // DS3231
    t.tm_sec  = bcd2dec(r[0] & 0x7F);
    t.tm_min  = bcd2dec(r[1] & 0x7F);
    if (r[2] & 0x40) { // Modo 12h
      uint8_t h12 = bcd2dec(r[2] & 0x1F);
      bool pm = (r[2] & 0x20) != 0;
      t.tm_hour = pm ? ((h12 % 12) + 12) : (h12 % 12);
    } else {           // Modo 24h
      t.tm_hour = bcd2dec(r[2] & 0x3F);
    }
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
  if (!lockI2c(pdMS_TO_TICKS(150))) return false;
  if (g_rtcAddr == 0 || !i2cBusLinesHealthy()) { unlockI2c(); return false; }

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
  unlockI2c();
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
