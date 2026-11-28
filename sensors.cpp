/* =====================================================================
 *  sensors.cpp  —  Capa de adquisicion
 * ===================================================================== */
#include "config.h"
#include "sensors.h"
#include <Wire.h>

#ifdef HAS_BME280
  #include <Adafruit_BME280.h>
  static Adafruit_BME280 bme;
  static bool bmeOk = false;
#endif

#ifdef HAS_AHT20
  /* AHT20 / AHT10 — temperatura y humedad, direccion fija 0x38.
     Se maneja por registros directos en vez de con una libreria
     externa: el protocolo son tres comandos y evita una dependencia
     mas que pueda fallar al compilar.                              */
  #define AHT_ADDR        0x38
  #define AHT_CMD_INIT    0xBE
  #define AHT_CMD_MEASURE 0xAC
  #define AHT_CMD_RESET   0xBA
  static bool ahtOk = false;
#endif

#ifdef HAS_MPU6050
  /* Compatible con MPU-6050, MPU-6500 y MPU-9250: los tres comparten
     direccion I2C (0x68) y el mismo mapa de registros para el
     acelerometro. El 9250 ademas trae magnetometro, que no se usa.  */
  #define MPU_ADDR      0x68
  #define MPU_PWR_MGMT1 0x6B
  #define MPU_ACCEL_X   0x3B
  #define MPU_WHO_AM_I  0x75
  static bool mpuOk = false;
#endif

#ifdef HAS_H8300B
  static HardwareSerial pmSerial(2);
  static uint16_t pm25Last = 0, pm10Last = 0;
  static bool pmOk = false;
#endif

/* =====================================================================
 *  UTILIDADES ADC
 *  analogReadMilliVolts() aplica la curva de calibracion de fabrica
 *  grabada en el eFuse del chip. Es mucho mas exacto que analogRead()
 *  crudo, que en el ESP32 tiene una no-linealidad notoria.
 * ===================================================================== */
static void adcSetup(int pin) {
  if (pin < 0) return;
  analogSetPinAttenuation(pin, ADC_11db);   // rango util ~0-3.1 V
}

static uint32_t adcAvgMv(int pin, uint8_t n = 16) {
  uint32_t acc = 0;
  for (uint8_t i = 0; i < n; i++) {
    acc += analogReadMilliVolts(pin);
    delayMicroseconds(200);
  }
  return acc / n;
}

/* =====================================================================
 *  MEDICION RMS DE SENALES AC
 *
 *  Metodo: se toman AC_SAMPLES muestras a intervalo fijo, se calcula la
 *  media (offset DC introducido por la red de polarizacion) y luego el
 *  valor eficaz de las desviaciones respecto de esa media.
 *
 *      Vrms = sqrt( (1/N) * SUM( (x[i] - x_medio)^2 ) )
 *
 *  Se usa media movil del propio bloque en vez de una constante fija
 *  para que la deriva termica del divisor no falsee la lectura.
 * ===================================================================== */
static float measureRmsCounts(int pin) {
  static int16_t buf[AC_SAMPLES];
  int32_t sum = 0;

  uint32_t t0 = micros();
  for (uint16_t i = 0; i < AC_SAMPLES; i++) {
    buf[i] = analogRead(pin);
    sum += buf[i];
    while ((micros() - t0) < (uint32_t)(i + 1) * AC_SAMPLE_US) { /* espera */ }
  }

  float mean = (float)sum / AC_SAMPLES;
  float acc  = 0.0f;
  for (uint16_t i = 0; i < AC_SAMPLES; i++) {
    float d = (float)buf[i] - mean;
    acc += d * d;
  }
  return sqrtf(acc / AC_SAMPLES);
}

/* Igual que el anterior pero devolviendo milivoltios calibrados. */
static float measureRmsMv(int pin) {
  float counts = measureRmsCounts(pin);
  // Conversion aproximada: 12 bits sobre ~3100 mV con atenuacion 11 dB
  return counts * (3100.0f / 4095.0f);
}

/* =====================================================================
 *  PARSER DEL SENSOR DE PARTICULAS (H8300B)
 *
 *  IMPORTANTE: se asume la trama de 32 bytes tipo PMSx003, que es la
 *  que usan la mayoria de sensores laser chinos:
 *      0x42 0x4D <len_hi> <len_lo> <data...> <cksum_hi> <cksum_lo>
 *
 *  >>> VERIFICAR CONTRA LA HOJA DE DATOS DEL H8300B <<<
 *  Si la trama no coincide, activar DEBUG_PM_RAW para volcar los bytes
 *  crudos al monitor serial y ajustar los offsets.
 * ===================================================================== */
//#define DEBUG_PM_RAW

#ifdef HAS_H8300B
static uint8_t  pmBuf[32];
static uint8_t  pmIdx = 0;

void pmPoll() {
  while (pmSerial.available()) {
    uint8_t b = pmSerial.read();

  #ifdef DEBUG_PM_RAW
    Serial.printf("%02X ", b);
  #endif

    // Sincronizacion con la cabecera
    if (pmIdx == 0 && b != 0x42) continue;
    if (pmIdx == 1 && b != 0x4D) { pmIdx = 0; continue; }

    pmBuf[pmIdx++] = b;

    if (pmIdx >= 32) {
      pmIdx = 0;

      // Verificacion de checksum
      uint16_t sum = 0;
      for (uint8_t i = 0; i < 30; i++) sum += pmBuf[i];
      uint16_t cks = ((uint16_t)pmBuf[30] << 8) | pmBuf[31];

      if (sum == cks) {
        // Concentraciones en ambiente (bytes 10-13)
        pm25Last = ((uint16_t)pmBuf[12] << 8) | pmBuf[13];
        pm10Last = ((uint16_t)pmBuf[14] << 8) | pmBuf[15];
        pmOk = true;
      }
    }
  }
}
#else
void pmPoll() { }
#endif

/* =====================================================================
 *  DRIVER AHT20 / AHT10
 *
 *  Secuencia: comando de calibracion al arrancar, y para cada lectura
 *  un comando de medida seguido de 80 ms de espera y 6 bytes de datos.
 *  Humedad y temperatura vienen empaquetadas en 20 bits cada una.
 * ===================================================================== */
#ifdef HAS_AHT20
static bool ahtBegin() {
  delay(40);                       // el chip necesita 20-40 ms tras el arranque

  Wire.beginTransmission(AHT_ADDR);
  if (Wire.endTransmission() != 0) return false;   // no contesta

  Wire.beginTransmission(AHT_ADDR);
  Wire.write(AHT_CMD_INIT);
  Wire.write(0x08);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;

  delay(10);
  return true;
}

/* Devuelve false si la lectura no es valida. BLOQUEA ~85 ms. */
static bool ahtRead(float &tempC, float &humRel) {
  Wire.beginTransmission(AHT_ADDR);
  Wire.write(AHT_CMD_MEASURE);
  Wire.write(0x33);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;

  delay(85);                       // tiempo de conversion del sensor

  if (Wire.requestFrom(AHT_ADDR, 6) != 6) return false;

  uint8_t d[6];
  for (uint8_t i = 0; i < 6; i++) d[i] = Wire.read();

  if (d[0] & 0x80) return false;   // bit de ocupado: aun no termino

  uint32_t rawH = ((uint32_t)d[1] << 12) |
                  ((uint32_t)d[2] << 4)  |
                  ((uint32_t)d[3] >> 4);
  uint32_t rawT = (((uint32_t)d[3] & 0x0F) << 16) |
                  ((uint32_t)d[4] << 8) |
                   (uint32_t)d[5];

  humRel = (float)rawH * 100.0f  / 1048576.0f;
  tempC  = (float)rawT * 200.0f  / 1048576.0f - 50.0f;
  return true;
}
#endif

/* =====================================================================
 *  INICIALIZACION
 * ===================================================================== */
void sensorsBegin() {
  analogReadResolution(12);

  adcSetup(PIN_ADC_VBAT);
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
  Wire.setClock(100000);      // 100 kHz: mas tolerante a cables largos
#endif

#ifdef HAS_AHT20
  ahtOk = ahtBegin();
  Serial.printf("[SENS] AHT20 (0x38): %s\n", ahtOk ? "OK" : "FALLO");
#endif

#ifdef HAS_BME280
  /* Compatible con BME280 y BMP280: mismo bus, mismas direcciones
     (0x76 / 0x77) y misma libreria. La unica diferencia es que el
     BMP280 NO tiene sensor de humedad. Ver sensorsRead().          */
  bmeOk = bme.begin(0x76) || bme.begin(0x77);
  if (bmeOk) {
    // Modo forzado: el sensor duerme entre lecturas -> menor consumo
    bme.setSampling(Adafruit_BME280::MODE_FORCED,
                    Adafruit_BME280::SAMPLING_X1,   // temperatura
                    Adafruit_BME280::SAMPLING_X1,   // presion
                    Adafruit_BME280::SAMPLING_X1,   // humedad
                    Adafruit_BME280::FILTER_OFF);
  }
  Serial.printf("[SENS] BMP/BME280: %s  (dir 0x%02X)\n",
                bmeOk ? "OK" : "FALLO", bme.sensorID() ? 0x76 : 0x00);
#endif

#ifdef HAS_MPU6050
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(MPU_PWR_MGMT1);
  Wire.write(0x00);                    // despertar
  mpuOk = (Wire.endTransmission() == 0);

  if (mpuOk) {
    /* WHO_AM_I identifica la variante exacta. Sirve para confirmar
       que el chip responde de verdad y no solo que alguien contesta
       en esa direccion del bus.                                     */
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(MPU_WHO_AM_I);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 1, true);
    uint8_t who = Wire.available() ? Wire.read() : 0x00;

    const char *modelo = (who == 0x68) ? "MPU-6050"
                       : (who == 0x70) ? "MPU-6500"
                       : (who == 0x71) ? "MPU-9250"
                       : (who == 0x73) ? "MPU-9255"
                       : "desconocido";
    Serial.printf("[SENS] MPU: OK  modelo=%s (WHO_AM_I=0x%02X)\n",
                  modelo, who);
    if (who == 0x00 || who == 0xFF) {
      Serial.println("[SENS] !! WHO_AM_I invalido: el chip no contesta bien.");
      mpuOk = false;
    }
  } else {
    Serial.println("[SENS] MPU: FALLO (sin respuesta en 0x68)");
  }
#endif

#ifdef HAS_H8300B
  pmSerial.begin(9600, SERIAL_8N1, PIN_PM_RX, PIN_PM_TX);
  Serial.println("[SENS] H8300B UART iniciado");
#endif
}

/* =====================================================================
 *  LECTURA DE BATERIA
 * ===================================================================== */
uint16_t readBatteryMv() {
  return (uint16_t)(adcAvgMv(PIN_ADC_VBAT) * VBAT_DIVIDER);
}

/* =====================================================================
 *  LECTURA COMPLETA
 * ===================================================================== */
void sensorsRead(SemillaPacket &pkt) {
  pkt.version = PKT_VERSION;
  pkt.nodeId  = NODE_ID;
  pkt.flags   = 0;

  // Valores por defecto (sensor ausente o fallido)
  pkt.temp_c100  = 0;
  pkt.hum_x100   = 0;
  pkt.pres_hpa10 = 0;
  pkt.vib_mg     = 0;
  pkt.pm25       = 0;
  pkt.pm10       = 0;
  pkt.vrms_x10   = 0;
  pkt.irms_x100  = 0;
  pkt.uv_x100    = 0;
  pkt.ph_x100    = 0;
  pkt.mq135_raw  = 0;

  /* ---- AHT20: temperatura y humedad ----
   * Si ambos sensores estan presentes, el AHT20 manda en temperatura y
   * humedad, y el BMP280 aporta solo la presion. Es lo correcto: el
   * AHT20 es el sensor dedicado a esas dos variables.               */
#ifdef HAS_AHT20
  if (ahtOk) {
    float t, h;
    if (ahtRead(t, h)) {
      if (t > -50.0f && t < 100.0f) {
        pkt.temp_c100 = (int16_t)(t * 100.0f);
        pkt.hum_x100  = (uint16_t)(h * 100.0f);
        pkt.flags    |= FLAG_BME_OK;
      }
    }
  }
#endif

  /* ---- BMP280 / BME280 ---- */
#ifdef HAS_BME280
  if (bmeOk) {
    bme.takeForcedMeasurement();
    float t = bme.readTemperature();
    float p = bme.readPressure() / 100.0f;

    /* HUMEDAD: el BMP280 no la mide. La libreria Adafruit_BME280 lee
       un registro que en ese chip no existe y devuelve un valor sin
       sentido, asi que se reporta 0 y no se marca como valida.
       Temperatura y presion si son correctas en ambos sensores, y la
       temperatura es lo que necesita la compensacion de Arrhenius.  */
    float h = 0.0f;

    if (!isnan(t) && t > -50.0f && t < 100.0f) {
    #ifndef HAS_AHT20
      // Sin AHT20, el BMP es la unica fuente de temperatura
      pkt.temp_c100  = (int16_t)(t * 100.0f);
      pkt.hum_x100   = (uint16_t)(h * 100.0f);
    #endif
      pkt.flags     |= FLAG_BME_OK;

      // La presion solo se acepta si cae en un rango fisico plausible
      if (!isnan(p) && p > 300.0f && p < 1200.0f) {
        pkt.pres_hpa10 = (uint16_t)(p * 10.0f);
      }
    }
  }
#endif

  /* ---- MPU6050: magnitud de vibracion ----
   * Se toman 64 muestras rapidas del modulo del vector aceleracion y se
   * reporta la desviacion RMS respecto de la media. La media incluye la
   * gravedad, asi que restarla deja solo la componente vibratoria.      */
#ifdef HAS_MPU6050
  if (mpuOk) {
    const uint8_t N = 64;
    float mags[N];
    float sum = 0;
    for (uint8_t i = 0; i < N; i++) {
      Wire.beginTransmission(MPU_ADDR);
      Wire.write(MPU_ACCEL_X);
      Wire.endTransmission(false);
      Wire.requestFrom(MPU_ADDR, 6, true);
      int16_t ax = (Wire.read() << 8) | Wire.read();
      int16_t ay = (Wire.read() << 8) | Wire.read();
      int16_t az = (Wire.read() << 8) | Wire.read();
      // +-2g -> 16384 LSB/g
      float m = sqrtf((float)ax*ax + (float)ay*ay + (float)az*az) / 16384.0f;
      mags[i] = m;
      sum += m;
      delay(2);
    }
    float mean = sum / N;
    float acc  = 0;
    for (uint8_t i = 0; i < N; i++) {
      float d = mags[i] - mean;
      acc += d * d;
    }
    float rms_g = sqrtf(acc / N);
    pkt.vib_mg = (uint16_t)(rms_g * 1000.0f);   // en mili-g
    pkt.flags |= FLAG_MPU_OK;
  }
#endif

  /* ---- Particulas ---- */
#ifdef HAS_H8300B
  pmPoll();
  if (pmOk) {
    pkt.pm25   = pm25Last;
    pkt.pm10   = pm10Last;
    pkt.flags |= FLAG_PM_OK;
  }
#endif

  /* ---- Voltaje AC (ZMPT101B) ---- */
#ifdef HAS_ZMPT101B
  {
    float rmsCounts = measureRmsCounts(PIN_ADC_VOLTAGE);
    float vrms = (rmsCounts > ZMPT_NOISE_FLOOR)
                 ? rmsCounts * ZMPT_CAL : 0.0f;
    pkt.vrms_x10 = (uint16_t)(vrms * 10.0f);
    pkt.flags   |= FLAG_ELEC_OK;
    Serial.printf("[ELEC] adcRms=%.1f -> Vrms=%.1f V\n", rmsCounts, vrms);
  }
#endif

  /* ---- Corriente AC (ACS712) ---- */
#ifdef HAS_ACS712
  {
    float rmsMv = measureRmsMv(PIN_ADC_CURRENT);
    float irms  = (rmsMv > ACS712_NOISE_FLOOR)
                  ? rmsMv / ACS712_MV_PER_AMP : 0.0f;
    pkt.irms_x100 = (uint16_t)(irms * 100.0f);
    pkt.flags    |= FLAG_ELEC_OK;
    Serial.printf("[ELEC] rms=%.1f mV -> Irms=%.3f A\n", rmsMv, irms);
  }
#endif

  /* ---- UV (ML8511) ---- */
#ifdef HAS_ML8511
  {
    float mv = (float)adcAvgMv(PIN_ADC_UV);
    float mw = (mv - ML8511_MV_AT_ZERO) / ML8511_MV_PER_MWCM;
    if (mw < 0) mw = 0;
    pkt.uv_x100 = (uint16_t)(mw * 100.0f);
    pkt.flags  |= FLAG_UV_OK;
  }
#endif

  /* ---- pH (PH4502C) ----
   * Recta de dos puntos a partir de los buffers de calibracion:
   *     pH = m * mV + b     con   m = (6.86 - 4.00) / (mV686 - mV400)   */
#ifdef HAS_PH4502C
  {
    float mv = (float)adcAvgMv(PIN_ADC_PH, 32);
    float m  = (6.86f - 4.00f) / (PH_MV_AT_686 - PH_MV_AT_400);
    float b  = 4.00f - m * PH_MV_AT_400;
    float ph = m * mv + b;
    if (ph < 0) ph = 0;
    if (ph > 14) ph = 14;
    pkt.ph_x100 = (uint16_t)(ph * 100.0f);
    pkt.flags  |= FLAG_PH_OK;
  }
#endif

  /* ---- MQ-135 (gases, valor crudo) ----
   * NOTA: el MQ-135 mide gases (NH3, NOx, benceno, humo), NO particulas.
   * Se reporta en mV sin convertir a ppm porque una conversion valida
   * exigiria calibracion en aire limpio y compensacion de humedad.     */
#ifdef HAS_MQ135
  pkt.mq135_raw = (uint16_t)adcAvgMv(PIN_ADC_MQ135);
#endif

  /* ---- Bateria ---- */
  uint16_t vbat = readBatteryMv();
  pkt.vbat_x50 = (uint8_t)constrain(vbat / 50, 0, 255);
  if (vbat < VBAT_MIN_MV) pkt.flags |= FLAG_LOWBAT;
}
