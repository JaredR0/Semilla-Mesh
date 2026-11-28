/* =====================================================================
 *  sensors.cpp  —  Capa de adquisicion Semilla v2
 *
 *  Correcciones sobre Fase I:
 *    1. Auto-deteccion BME280 (0x60) vs BMP280 (0x58): lee humedad si es BME280.
 *    2. Direccion I2C real reportada en Serial (0x76 vs 0x77).
 *    3. measureRmsMv() usa analogReadMilliVolts() calibrado de eFuse.
 *    4. sensorsPollFast() drena el UART del H8300B cada 50 ms (sin desborde).
 *    5. Modo simulacion opcional (toggle desde Web) para probar el Dashboard
 *       y las graficas antes de conectar sensores fisicos.
 * ===================================================================== */
#include "config.h"
#include "sensors.h"
#include "i2c_plugplay.h"
#include <Wire.h>
#include <math.h>

static volatile bool g_simMode = (SIMULATE_SENSORS_BOOT != 0);

#ifdef HAS_BME280
  #include <Adafruit_BME280.h>
  static Adafruit_BME280 bme;
  static bool    bmeOk   = false;
  static uint8_t bmeAddr = 0;
  static bool    bmeHasHum = false;
#endif

#ifdef HAS_AHT20
  #define AHT_ADDR        0x38
  #define AHT_CMD_INIT    0xBE
  #define AHT_CMD_MEASURE 0xAC
  static bool ahtOk = false;
#endif

#ifdef HAS_MPU6050
  #define MPU_ADDR        0x68
  #define MPU_PWR_MGMT1   0x6B
  #define MPU_ACCEL_X     0x3B
  #define MPU_WHO_AM_I    0x75
  static bool mpuOk = false;
#endif

#ifdef HAS_H8300B
  static HardwareSerial pmSerial(2);
  static uint16_t pm25Last = 0, pm10Last = 0;
  static bool     pmOk     = false;
  static uint8_t  pmBuf[32];
  static uint8_t  pmIdx    = 0;
#endif

void sensorsSetSimMode(bool enabled) { g_simMode = enabled; }
bool sensorsGetSimMode()             { return g_simMode; }

/* --- Utilidades ADC -------------------------------------------------- */
static void adcSetup(int pin) {
  if (pin < 0) return;
  analogSetPinAttenuation(pin, ADC_11db);
}

static uint32_t adcAvgMv(int pin, uint8_t n = 16) {
  uint32_t acc = 0;
  for (uint8_t i = 0; i < n; i++) {
    acc += analogReadMilliVolts(pin);
    delayMicroseconds(200);
  }
  return acc / n;
}

#if defined(HAS_ZMPT101B)
static float measureRmsCounts(int pin) {
  static int16_t buf[AC_SAMPLES];
  int32_t sum = 0;
  uint32_t t0 = micros();
  for (uint16_t i = 0; i < AC_SAMPLES; i++) {
    buf[i] = analogRead(pin);
    sum += buf[i];
    while ((micros() - t0) < (uint32_t)(i + 1) * AC_SAMPLE_US) {}
  }
  float mean = (float)sum / AC_SAMPLES;
  float acc  = 0.0f;
  for (uint16_t i = 0; i < AC_SAMPLES; i++) {
    float d = (float)buf[i] - mean;
    acc += d * d;
  }
  return sqrtf(acc / AC_SAMPLES);
}
#endif

#if defined(HAS_ACS712)
// Corregido: usa analogReadMilliVolts() calibrado en eFuse
static float measureRmsMv(int pin) {
  static uint16_t buf[AC_SAMPLES];
  uint32_t sum = 0;
  uint32_t t0  = micros();
  for (uint16_t i = 0; i < AC_SAMPLES; i++) {
    buf[i] = analogReadMilliVolts(pin);
    sum += buf[i];
    while ((micros() - t0) < (uint32_t)(i + 1) * AC_SAMPLE_US) {}
  }
  float mean = (float)sum / AC_SAMPLES;
  float acc  = 0.0f;
  for (uint16_t i = 0; i < AC_SAMPLES; i++) {
    float d = (float)buf[i] - mean;
    acc += d * d;
  }
  return sqrtf(acc / AC_SAMPLES);
}
#endif

/* --- Parser UART frecuente (H8300B / PMS) ---------------------------- */
void sensorsPollFast() {
#ifdef HAS_H8300B
  while (pmSerial.available()) {
    uint8_t b = pmSerial.read();
    if (pmIdx == 0 && b != 0x42) continue;
    if (pmIdx == 1 && b != 0x4D) { pmIdx = 0; continue; }
    pmBuf[pmIdx++] = b;
    if (pmIdx >= 32) {
      pmIdx = 0;
      uint16_t sum = 0;
      for (uint8_t i = 0; i < 30; i++) sum += pmBuf[i];
      uint16_t cks = ((uint16_t)pmBuf[30] << 8) | pmBuf[31];
      if (sum == cks) {
        pm25Last = ((uint16_t)pmBuf[12] << 8) | pmBuf[13];
        pm10Last = ((uint16_t)pmBuf[14] << 8) | pmBuf[15];
        pmOk = true;
      }
    }
  }
#endif
}

/* --- Driver AHT20 ---------------------------------------------------- */
#ifdef HAS_AHT20
static bool ahtBegin() {
  delay(40);
  Wire.beginTransmission(AHT_ADDR);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(AHT_ADDR);
  Wire.write(AHT_CMD_INIT);
  Wire.write(0x08);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  delay(10);
  return true;
}

static bool ahtRead(float &tempC, float &humRel) {
  Wire.beginTransmission(AHT_ADDR);
  Wire.write(AHT_CMD_MEASURE);
  Wire.write(0x33);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  vTaskDelay(pdMS_TO_TICKS(85));
  if (Wire.requestFrom(AHT_ADDR, 6) != 6) return false;
  uint8_t d[6];
  for (uint8_t i = 0; i < 6; i++) d[i] = Wire.read();
  if (d[0] & 0x80) return false;
  uint32_t rawH = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
  uint32_t rawT = (((uint32_t)d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];
  humRel = (float)rawH * 100.0f / 1048576.0f;
  tempC  = (float)rawT * 200.0f / 1048576.0f - 50.0f;
  return true;
}
#endif

/* ------------------------------------------------------------------ */
void sensorsBegin() {
  analogReadResolution(12);

#ifdef HAS_VBAT_SENSOR
  adcSetup(PIN_ADC_VBAT);
#endif
#ifdef HAS_ZMPT101B
  adcSetup(PIN_ADC_VOLTAGE);
#endif
#ifdef HAS_ACS712
  adcSetup(PIN_ADC_CURRENT);
#endif
#ifdef HAS_ML8511
  adcSetup(PIN_ADC_UV);
#endif
#ifdef HAS_PH4502C
  adcSetup(PIN_ADC_PH);
#endif
#ifdef HAS_MQ135
  adcSetup(PIN_ADC_MQ135);
#endif

#if defined(HAS_BME280) || defined(HAS_MPU6050) || defined(HAS_AHT20)
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
#endif

#ifdef HAS_AHT20
  ahtOk = ahtBegin();
  Serial.printf("[SENS] AHT20 (0x38): %s\n", ahtOk ? "OK" : "FALLO");
#endif

#ifdef HAS_BME280
  if (bme.begin(0x76))      { bmeOk = true; bmeAddr = 0x76; }
  else if (bme.begin(0x77)) { bmeOk = true; bmeAddr = 0x77; }
  if (bmeOk) {
    bmeHasHum = (bme.sensorID() == 0x60);  // 0x60 = BME280, 0x58 = BMP280
    bme.setSampling(Adafruit_BME280::MODE_FORCED,
                    Adafruit_BME280::SAMPLING_X1,
                    Adafruit_BME280::SAMPLING_X1,
                    bmeHasHum ? Adafruit_BME280::SAMPLING_X1 : Adafruit_BME280::SAMPLING_NONE,
                    Adafruit_BME280::FILTER_OFF);
  }
  Serial.printf("[SENS] %s (0x%02X): %s\n",
                bmeHasHum ? "BME280" : "BMP280", bmeAddr, bmeOk ? "OK" : "FALLO");
#endif

#ifdef HAS_MPU6050
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(MPU_PWR_MGMT1);
  Wire.write(0x00);
  mpuOk = (Wire.endTransmission() == 0);
  if (mpuOk) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(MPU_WHO_AM_I);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 1, true);
    uint8_t who = Wire.available() ? Wire.read() : 0x00;
    if (who == 0x00 || who == 0xFF) mpuOk = false;
    Serial.printf("[SENS] MPU (0x%02X): %s\n", who, mpuOk ? "OK" : "FALLO");
  }
#endif

#ifdef HAS_H8300B
  pmSerial.begin(9600, SERIAL_8N1, PIN_PM_RX, PIN_PM_TX);
  Serial.println("[SENS] H8300B UART iniciado");
#endif

  // Modulo I2C Plug-and-Play (desactivado cuando ENABLE_I2C_PLUGPLAY == 0)
  i2cPlugPlayBegin();

  Serial.printf("[SENS] Capa de sensores lista (modo demo=%s, I2C-PnP=%s)\n",
                g_simMode ? "SI" : "NO",
                ENABLE_I2C_PLUGPLAY ? "ACTIVO" : "COMENTADO/OFF");
}

/* ------------------------------------------------------------------ */
uint16_t readBatteryMv() {
#ifdef HAS_VBAT_SENSOR
  return (uint16_t)(adcAvgMv(PIN_ADC_VBAT) * VBAT_DIVIDER);
#else
  return g_simMode ? 3950 : 0;
#endif
}

/* ------------------------------------------------------------------ *
 *  Generador de telemetria demo (realista para Ciudad de Guatemala)
 *  Permite probar el Dashboard, graficas y alertas sin sensores fisicos.
 * ------------------------------------------------------------------ */
static void fillSimulatedTelemetry(TelemetryPayload &out, uint8_t nodeId) {
  float t = millis() / 1000.0f;
  float phase = (float)(nodeId % 17) * 0.7f;

  float temp = 22.5f + (nodeId % 5) * 0.6f + 1.4f * sinf(t * 0.04f + phase);
  float hum  = 60.0f + (nodeId % 4) * 2.5f + 4.0f * cosf(t * 0.03f + phase);
  float pres = 852.0f + 0.8f * sinf(t * 0.01f + phase); // ~1500 msnm Guatemala
  float vrms = 120.5f + 2.2f * sinf(t * 0.09f + phase);
  float irms = 0.65f  + 0.25f * fabsf(sinf(t * 0.07f + phase));
  float ph   = 7.10f  + 0.18f * sinf(t * 0.02f + phase);
  float uv   = 3.20f  + 1.50f * fabsf(sinf(t * 0.025f + phase));

  out.temp_c100   = (int16_t)(temp * 100.0f);
  out.hum_x100    = (uint16_t)(hum  * 100.0f);
  out.pres_hpa10  = (uint16_t)(pres * 10.0f);
  out.vib_mg      = (uint16_t)(8 + (int)(12.0f * fabsf(sinf(t * 0.35f + phase))));
  out.pm25        = (uint16_t)(14 + (nodeId % 7) + (int)(5.0f * fabsf(sinf(t * 0.05f + phase))));
  out.pm10        = out.pm25 + 9;
  out.vrms_x10    = (uint16_t)(vrms * 10.0f);
  out.irms_x100   = (uint16_t)(irms * 100.0f);
  out.uv_x100     = (uint16_t)(uv   * 100.0f);
  out.ph_x100     = (uint16_t)(ph   * 100.0f);
  out.mq135_raw   = (uint16_t)(420 + (nodeId % 5) * 35 + (int)(40.0f * sinf(t * 0.06f + phase)));
  out.vbat_x50    = (uint8_t)(3950 / 50);
  out.sensorFlags = FLAG_BME_OK | FLAG_MPU_OK | FLAG_PM_OK | FLAG_ELEC_OK | FLAG_PH_OK | FLAG_UV_OK;
  out.simulated   = 1;
}

/* ------------------------------------------------------------------ */
void sensorsRead(TelemetryPayload &out, uint8_t nodeId) {
  memset(&out, 0, sizeof(out));
  out.uptime_s   = millis() / 1000UL;
  uint32_t heapK = ESP.getFreeHeap() / 1024UL;
  out.freeHeapKB = (uint8_t)(heapK > 255 ? 255 : heapK);

  if (g_simMode) {
    fillSimulatedTelemetry(out, nodeId);
    return;
  }

  out.simulated = 0;

  // Lectura automatica de placas conectadas por I2C Plug-and-Play
  i2cPlugPlayRead(out);

#ifdef HAS_AHT20
  if (ahtOk) {
    float t, h;
    if (ahtRead(t, h) && t > -50.0f && t < 100.0f) {
      out.temp_c100   = (int16_t)(t * 100.0f);
      out.hum_x100    = (uint16_t)(h * 100.0f);
      out.sensorFlags |= FLAG_BME_OK;
    }
  }
#endif

#ifdef HAS_BME280
  if (bmeOk) {
    bme.takeForcedMeasurement();
    float t = bme.readTemperature();
    float p = bme.readPressure() / 100.0f;
    float h = bmeHasHum ? bme.readHumidity() : 0.0f;
    if (!isnan(t) && t > -50.0f && t < 100.0f) {
    #ifndef HAS_AHT20
      out.temp_c100 = (int16_t)(t * 100.0f);
      if (bmeHasHum && !isnan(h) && h >= 0.0f && h <= 100.0f) {
        out.hum_x100 = (uint16_t)(h * 100.0f);
      }
    #endif
      out.sensorFlags |= FLAG_BME_OK;
      if (!isnan(p) && p > 300.0f && p < 1200.0f) {
        out.pres_hpa10 = (uint16_t)(p * 10.0f);
      }
    }
  }
#endif

#ifdef HAS_MPU6050
  if (mpuOk) {
    const uint8_t N = 64;
    float mags[N], sum = 0;
    for (uint8_t i = 0; i < N; i++) {
      Wire.beginTransmission(MPU_ADDR);
      Wire.write(MPU_ACCEL_X);
      Wire.endTransmission(false);
      Wire.requestFrom(MPU_ADDR, 6, true);
      int16_t ax = (Wire.read() << 8) | Wire.read();
      int16_t ay = (Wire.read() << 8) | Wire.read();
      int16_t az = (Wire.read() << 8) | Wire.read();
      mags[i] = sqrtf((float)ax*ax + (float)ay*ay + (float)az*az) / 16384.0f;
      sum += mags[i];
      vTaskDelay(pdMS_TO_TICKS(2));
    }
    float mean = sum / N, acc = 0;
    for (uint8_t i = 0; i < N; i++) { float d = mags[i] - mean; acc += d * d; }
    out.vib_mg = (uint16_t)(sqrtf(acc / N) * 1000.0f);
    out.sensorFlags |= FLAG_MPU_OK;
  }
#endif

#ifdef HAS_H8300B
  sensorsPollFast();
  if (pmOk) {
    out.pm25 = pm25Last;
    out.pm10 = pm10Last;
    out.sensorFlags |= FLAG_PM_OK;
  }
#endif

#ifdef HAS_ZMPT101B
  {
    float rmsCounts = measureRmsCounts(PIN_ADC_VOLTAGE);
    float vrms = (rmsCounts > ZMPT_NOISE_FLOOR) ? rmsCounts * ZMPT_CAL : 0.0f;
    out.vrms_x10 = (uint16_t)(vrms * 10.0f);
    out.sensorFlags |= FLAG_ELEC_OK;
  }
#endif

#ifdef HAS_ACS712
  {
    float rmsMv = measureRmsMv(PIN_ADC_CURRENT);
    float irms  = (rmsMv > ACS712_NOISE_FLOOR) ? rmsMv / ACS712_MV_PER_AMP : 0.0f;
    out.irms_x100 = (uint16_t)(irms * 100.0f);
    out.sensorFlags |= FLAG_ELEC_OK;
  }
#endif

#ifdef HAS_ML8511
  {
    float mv = (float)adcAvgMv(PIN_ADC_UV);
    float mw = (mv - ML8511_MV_AT_ZERO) / ML8511_MV_PER_MWCM;
    if (mw < 0) mw = 0;
    out.uv_x100 = (uint16_t)(mw * 100.0f);
    out.sensorFlags |= FLAG_UV_OK;
  }
#endif

#ifdef HAS_PH4502C
  {
    float mv = (float)adcAvgMv(PIN_ADC_PH, 32);
    float m  = (6.86f - 4.00f) / (PH_MV_AT_686 - PH_MV_AT_400);
    float b  = 4.00f - m * PH_MV_AT_400;
    float ph = constrain(m * mv + b, 0.0f, 14.0f);
    out.ph_x100 = (uint16_t)(ph * 100.0f);
    out.sensorFlags |= FLAG_PH_OK;
  }
#endif

#ifdef HAS_MQ135
  out.mq135_raw = (uint16_t)adcAvgMv(PIN_ADC_MQ135);
#endif

#ifdef HAS_VBAT_SENSOR
  uint16_t vbat = readBatteryMv();
  out.vbat_x50 = (uint8_t)constrain(vbat / 50, 0, 255);
  if (vbat > 500 && vbat < VBAT_MIN_MV) out.sensorFlags |= FLAG_LOWBAT;
#endif
}
