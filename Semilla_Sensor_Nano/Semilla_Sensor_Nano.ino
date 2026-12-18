/* ============================================================================
 *  Semilla_Sensor_Nano.ino  —  Esclavo Inteligente I2C "Semilla-Bus" (v3.3)
 *  Proyecto: Red de Micro-Nodos Semilla — Universidad Rafael Landivar
 *  Hardware: Arduino Nano 5V / Arduino Pro Mini 5V (ATmega328P @ 16 MHz)
 *  Dependencias: SOLO librerias estandar de Arduino IDE (<Wire.h>)
 *
 *  COMPATIBILIDAD BIT A BIT CON ESP32-S3 (Semilla_v2_ESPNOW/i2c_plugplay.cpp):
 *    - Bus I2C 100 kHz a traves de TCA9548A CH0 (3.3V) <-> BSS138 <-> Nano (5V)
 *    - Direccion I2C: 0x20..0x27 (seleccionable por jumpers en D6, D7, D8)
 *    - Trama fija de 8 bytes Little-Endian estilo IEEE 1451.4 TEDS:
 *        byte[0]    = 0x53 ('S', MESH_MAGIC)
 *        byte[1]    = sensorType (enum SemillaBusSensorType: 1..8)
 *        byte[2..3] = val1 (int16_t Little-Endian)
 *        byte[4..5] = val2 (int16_t Little-Endian)
 *        byte[6]    = statusFlags (bit0=READY, bit1=WARMING_UP, bit2=ALERT)
 *        byte[7]    = checksumXor (byte[0] ^ byte[1] ^ ... ^ byte[6])
 *
 *  ADVERTENCIA ELECTRICA:
 *    Los pines A4 (SDA) y A5 (SCL) del ATmega328P trabajan a 5.0 V.
 *    NUNCA los conectes directo al ESP32-S3 ni al TCA9548A (3.3 V) sin pasar
 *    por el traductor bidireccional MOSFET BSS138 (LV=3.3V, HV=5.0V, GND comun).
 * ============================================================================ */

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

/* ============================================================================
 *  1. SELECCION DE PERFIL DE SENSOR (CAMBIA SOLO UNA LINEA)
 * ============================================================================ */
#define PROFILE_SOIL_MOISTURE  1  // Humedad de suelo analogica en A0 (0..100.00 %)
#define PROFILE_GAS_MQ         2  // Gas serie MQ-135 / MQ-2 en A0 (mV sobre 5000 mV)
#define PROFILE_WATER_PH       3  // Sensor de pH PH4502C en A0 (calibracion 2 puntos)
#define PROFILE_UV_LIGHT       4  // Sensor UV ML8511 / luz analogica en A0 (mW/cm2)
#define PROFILE_HALL_VIB       5  // Efecto Hall o vibracion en A0 (analog) y D2 (pulsos)
#define PROFILE_ULTRASONIC     6  // Ultrasonico HC-SR04 (TRIG=D4, ECHO=D5, timeout 25ms)
#define PROFILE_LOOPBACK_TEST  7  // Prueba de banco: A0 crudo 0..5000 mV como SB_AIR_MQ

// ---> ELIGE AQUI TU PERFIL ACTIVO <---
#ifndef SENSOR_PROFILE
#define SENSOR_PROFILE  PROFILE_LOOPBACK_TEST
#endif

/* ============================================================================
 *  2. DIRECCION I2C Y PINOUT DEL ARDUINO NANO / PRO MINI 5V
 * ============================================================================ */
#define SB_BASE_ADDR           0x20  // Rango valido del maestro ESP32-S3: 0x20..0x27
#define FIXED_I2C_ADDR         0     // 0 = auto por jumpers D6/D7/D8; o fuerza 0x20..0x27

// Pines de seleccion de direccion I2C (INPUT_PULLUP: abiertos=0x20, puente a GND suma bit)
#define PIN_ADDR_BIT0          6     // D6 -> +1 (0x21)
#define PIN_ADDR_BIT1          7     // D7 -> +2 (0x22)
#define PIN_ADDR_BIT2          8     // D8 -> +4 (0x24)

// Pines de sensores
#define PIN_SENSOR_ANALOG      A0    // Entrada analogica principal (0..5.0 V, ADC 10-bit)
#define PIN_SENSOR_DIGITAL     2     // D2 (INT0): pulsos digitales Hall / vibracion SW-420
#define PIN_US_TRIG            4     // D4: Trigger HC-SR04
#define PIN_US_ECHO            5     // D5: Echo HC-SR04

// Referencia analogica real de tu riel 5V (mide con multimetro entre 5V y GND para afinar)
#define ADC_VREF_MV            5000UL

/* ============================================================================
 *  3. PARAMETROS DE CALIBRACION POR PERFIL
 * ============================================================================ */
// --- PROFILE_SOIL_MOISTURE ---
#define SOIL_RAW_DRY             850    // Lectura ADC (0..1023) en aire seco -> 0.00 %
#define SOIL_RAW_WET             350    // Lectura ADC (0..1023) en agua      -> 100.00 %
#define SOIL_ALERT_DRY_PCT_X100  2000   // Alerta si humedad < 20.00 %

// --- PROFILE_GAS_MQ (MQ-135 / MQ-2) ---
#define MQ_WARMUP_MS             20000UL // 20 s de precalentamiento del calefactor
#define MQ_READY_DURING_WARMUP   1       // 1 = READY inmediato para laboratorio; 0 = esperar 20 s
#define MQ_ALERT_MV              2500    // Alerta si voltaje supera 2500 mV

// --- PROFILE_WATER_PH (PH4502C, identico a Semilla_v2_ESPNOW/config.h) ---
#define PH_MV_AT_400             2030.0f // mV medidos en buffer pH 4.00
#define PH_MV_AT_686             1500.0f // mV medidos en buffer pH 6.86
#define PH_ALERT_LOW_X100        600     // Alerta si pH < 6.00
#define PH_ALERT_HIGH_X100       850     // Alerta si pH > 8.50

// --- PROFILE_UV_LIGHT (ML8511, identico a Semilla_v2_ESPNOW/config.h) ---
#define ML8511_MV_AT_ZERO        1000.0f // Voltaje de salida a 0 mW/cm2 (tipico ~1.0 V)
#define ML8511_MV_PER_MWCM       150.0f  // Pendiente tipica (mV por cada 1 mW/cm2)
#define UV_ALERT_X100            800     // Alerta si UV >= 8.00 mW/cm2

// --- PROFILE_HALL_VIB (Hall lineal 49E/KY-024 o vibracion analogica/SW-420) ---
#define HALL_USE_DIGITAL_ONLY    0       // 0 = combina desviacion A0 + pulsos D2; 1 = solo D2
#define HALL_ZERO_MV             2500    // Reposo sensor Hall lineal (2500 mV); usa 0 para piezo
#define HALL_PULSE_WEIGHT_MG     250     // Incremento en "mg" por cada pulso detectado en D2
#define HALL_VIB_ALERT_MG        800     // Umbral para activar bit ALERT

// --- PROFILE_ULTRASONIC (HC-SR04) ---
#define US_TIMEOUT_US            25000UL // Max ~4.25 m; nunca bloquea el bucle
#define US_REPORT_AS_TANK_PCT    0       // 0 = reporta distancia en mm (SB_VIB_HALL); 1 = % nivel (SB_SOIL_OR_TH)
#define US_TANK_EMPTY_MM         1000    // Distancia con tanque vacio (0 %) si US_REPORT_AS_TANK_PCT=1
#define US_TANK_FULL_MM          100     // Distancia con tanque lleno (100 %) si US_REPORT_AS_TANK_PCT=1
#define US_ALERT_NEAR_MM         150     // Alerta si objeto mas cerca de 150 mm

/* ============================================================================
 *  4. PROTOCOLO SEMILLA-BUS (IDENTICO A Semilla_v2_ESPNOW/i2c_plugplay.h)
 * ============================================================================ */
#define MESH_MAGIC               0x53    // 'S' de Semilla
#define SB_FRAME_LEN             8

enum SemillaBusSensorType : uint8_t {
  SB_SOIL_OR_TH = 1,  // val1=hum_x100 (suelo o ambiente %), val2=temp_c100 (0 si no hay temp)
  SB_PRESSURE   = 2,  // val1=pres_hpa10
  SB_AIR_MQ     = 3,  // val1=mq_mv (gases serie MQ en mV)
  SB_AIR_PM     = 4,  // val1=pm25, val2=pm10
  SB_WATER_PH   = 5,  // val1=ph_x100
  SB_UV_LIGHT   = 6,  // val1=uv_x100
  SB_ELEC_AC    = 7,  // val1=vrms_x10, val2=irms_x100
  SB_VIB_HALL   = 8   // val1=vib_mg (vibracion, pulso Hall o distancia mm)
};

// Bits de statusFlags (byte[6])
#define SB_FLAG_READY            0x01    // bit0: OBLIGATORIO en 1 para que ESP32-S3 acepte el dato
#define SB_FLAG_WARMING_UP       0x02    // bit1: sensor en fase de precalentamiento
#define SB_FLAG_ALERT            0x04    // bit2: umbral de alerta superado o fallo de eco

/* ============================================================================
 *  5. TEMPORIZACION Y ESTADO COMPARTIDO CON ISR (VOLATILE + DOBLE BUFFER)
 * ============================================================================ */
#define SAMPLE_PERIOD_MS         100UL   // Actualizacion de lectura y trama cada 100 ms
#define SERIAL_REPORT_MS         2000UL  // Reporte diagnostico en Monitor Serial cada 2 s
#define LED_BLINK_MS             60UL    // Duracion del destello en D13 al responder al ESP32-S3

static uint8_t  g_i2cAddr = SB_BASE_ADDR;
static uint8_t  g_addrOffset = 0;

// Buffer de transmision I2C: SIEMPRE contiene una trama completa y valida de 8 bytes.
// Solo el bucle principal escribe (bajo noInterrupts/interrupts); la ISR solo lee.
static volatile uint8_t  g_txFrame[SB_FRAME_LEN] = {
  MESH_MAGIC, SB_AIR_MQ, 0, 0, 0, 0, 0, (uint8_t)(MESH_MAGIC ^ SB_AIR_MQ)
};
static volatile uint32_t g_pollCount       = 0;
static volatile bool     g_ledPulsePending = false;

#if (SENSOR_PROFILE == PROFILE_HALL_VIB)
static volatile uint16_t g_digPulseCount   = 0;
#endif

// Ultimos valores fisicos para impresion legible en Serial (solo contexto loop)
static int16_t  g_lastVal1   = 0;
static int16_t  g_lastVal2   = 0;
#if (SENSOR_PROFILE != PROFILE_ULTRASONIC)
static uint16_t g_lastRawAdc = 0;
static uint16_t g_lastMv     = 0;
#else
static uint16_t g_lastDistMm = 0;
static bool     g_lastEchoOk = false;
#endif

static uint32_t g_lastSampleMs = 0;
static uint32_t g_lastReportMs = 0;
static uint32_t g_ledOffAtMs   = 0;
static bool     g_ledActive    = false;

/* ============================================================================
 *  6. FUNCIONES AUXILIARES DE HARDWARE (ADC SAR 10-BIT Y DIRECCION I2C)
 * ============================================================================ */

#if (SENSOR_PROFILE != PROFILE_ULTRASONIC)
// Lee el ADC SAR de 10 bits con oversampling de 16 muestras, descartando la
// primera lectura tras cambiar el multiplexor interno del ATmega328P.
static uint16_t readAdcOversampled16(uint8_t pin) {
  (void)analogRead(pin);
  delayMicroseconds(100);

  uint32_t acc = 0;
  for (uint8_t i = 0; i < 16; i++) {
    acc += (uint16_t)analogRead(pin);
    delayMicroseconds(100);
  }
  return (uint16_t)((acc + 8UL) >> 4); // Promedio redondeado (0..1023)
}

// Convierte cuenta ADC (0..1023) a milivoltios (4.883 mV/LSB a 5.00 V)
static uint16_t adcRawToMv(uint16_t raw) {
  return (uint16_t)(((uint32_t)raw * ADC_VREF_MV + 512UL) / 1024UL);
}
#endif

// Lee jumpers fisicos D6, D7, D8 con INPUT_PULLUP (abiertos=0 -> 0x20; a GND -> 0x21..0x27)
static uint8_t detectSlaveAddress() {
  pinMode(PIN_ADDR_BIT0, INPUT_PULLUP);
  pinMode(PIN_ADDR_BIT1, INPUT_PULLUP);
  pinMode(PIN_ADDR_BIT2, INPUT_PULLUP);
  delay(2);

  uint8_t offset = 0;
  if (digitalRead(PIN_ADDR_BIT0) == LOW) offset |= 0x01;
  if (digitalRead(PIN_ADDR_BIT1) == LOW) offset |= 0x02;
  if (digitalRead(PIN_ADDR_BIT2) == LOW) offset |= 0x04;
  g_addrOffset = offset;

#if (FIXED_I2C_ADDR >= 0x20 && FIXED_I2C_ADDR <= 0x27)
  return (uint8_t)FIXED_I2C_ADDR;
#else
  return (uint8_t)(SB_BASE_ADDR + offset);
#endif
}

// Construye la trama de 8 bytes Little-Endian con checksum XOR y la publica
// de forma 100% atomica en el doble buffer g_txFrame[].
static void publishSemillaFrame(uint8_t sensorType, int16_t val1, int16_t val2, uint8_t statusFlags) {
  uint8_t nextFrame[SB_FRAME_LEN];
  uint16_t u1 = (uint16_t)val1;
  uint16_t u2 = (uint16_t)val2;

  nextFrame[0] = MESH_MAGIC;
  nextFrame[1] = sensorType;
  nextFrame[2] = (uint8_t)(u1 & 0xFF);
  nextFrame[3] = (uint8_t)((u1 >> 8) & 0xFF);
  nextFrame[4] = (uint8_t)(u2 & 0xFF);
  nextFrame[5] = (uint8_t)((u2 >> 8) & 0xFF);
  nextFrame[6] = statusFlags;

  uint8_t cs = 0;
  for (uint8_t i = 0; i < 7; i++) {
    cs ^= nextFrame[i];
  }
  nextFrame[7] = cs;

  // Copia atomica protegida contra interrupcion TWI en AVR de 8 bits
  noInterrupts();
  for (uint8_t i = 0; i < SB_FRAME_LEN; i++) {
    g_txFrame[i] = nextFrame[i];
  }
  interrupts();

  g_lastVal1 = val1;
  g_lastVal2 = val2;
}

/* ============================================================================
 *  7. RUTINAS DE INTERRUPCION (ISR) — ESTRICTAMENTE NO BLOQUEANTES
 *     NUNCA llamar analogRead(), Serial ni delay() dentro de estas funciones.
 * ============================================================================ */
void onI2CRequest() {
  uint8_t snap[SB_FRAME_LEN];
  for (uint8_t i = 0; i < SB_FRAME_LEN; i++) {
    snap[i] = g_txFrame[i];
  }
  Wire.write(snap, SB_FRAME_LEN);
  g_pollCount++;
  g_ledPulsePending = true;
}

void onI2CReceive(int numBytes) {
  // Drena bytes si el maestro envia un sondeo o escritura inesperada
  (void)numBytes;
  while (Wire.available() > 0) {
    (void)Wire.read();
  }
}

#if (SENSOR_PROFILE == PROFILE_HALL_VIB)
void onDigitalPulseISR() {
  if (g_digPulseCount < 60000U) {
    g_digPulseCount++;
  }
}
#endif

/* ============================================================================
 *  8. ADQUISICION DEL PERFIL ACTIVO
 * ============================================================================ */
#if (SENSOR_PROFILE == PROFILE_ULTRASONIC)
// Mediana de 3 valores para eliminar rebotes espurios del HC-SR04
static uint16_t median3(uint16_t a, uint16_t b, uint16_t c) {
  if (a > b) { uint16_t t = a; a = b; b = t; }
  if (b > c) { uint16_t t = b; b = c; c = t; }
  if (a > b) { uint16_t t = a; a = b; b = t; }
  return b;
}

static uint16_t g_usHist[3] = {0, 0, 0};
static uint8_t  g_usHistCount = 0;
static uint8_t  g_usHistIdx   = 0;
#endif

static void sampleActiveSensor() {
#if (SENSOR_PROFILE == PROFILE_SOIL_MOISTURE)
  uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
  g_lastRawAdc = raw;
  g_lastMv     = adcRawToMv(raw);

  int32_t num = (int32_t)raw - (int32_t)SOIL_RAW_DRY;
  int32_t den = (int32_t)SOIL_RAW_WET - (int32_t)SOIL_RAW_DRY;
  int32_t pct_x100 = 0;
  if (den != 0) {
    pct_x100 = (num * 10000L) / den;
  }
  if (pct_x100 < 0L)     pct_x100 = 0L;
  if (pct_x100 > 10000L) pct_x100 = 10000L;

  int16_t val1 = (int16_t)pct_x100;
  int16_t val2 = 0; // IMPORTANTE: 0 evita sobrescribir temp_c100 en ESP32-S3
  uint8_t flags = SB_FLAG_READY;
  if (val1 < SOIL_ALERT_DRY_PCT_X100) flags |= SB_FLAG_ALERT;
  publishSemillaFrame(SB_SOIL_OR_TH, val1, val2, flags);

#elif (SENSOR_PROFILE == PROFILE_GAS_MQ)
  uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
  uint16_t mv  = adcRawToMv(raw);
  g_lastRawAdc = raw;
  g_lastMv     = mv;

  bool warming = (millis() < MQ_WARMUP_MS);
  uint8_t flags = 0;
  if (warming) {
    flags |= SB_FLAG_WARMING_UP;
  #if MQ_READY_DURING_WARMUP
    flags |= SB_FLAG_READY;
  #endif
  } else {
    flags |= SB_FLAG_READY;
  }
  if (mv >= MQ_ALERT_MV) flags |= SB_FLAG_ALERT;

  publishSemillaFrame(SB_AIR_MQ, (int16_t)mv, (int16_t)raw, flags);

#elif (SENSOR_PROFILE == PROFILE_WATER_PH)
  uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
  uint16_t mv  = adcRawToMv(raw);
  g_lastRawAdc = raw;
  g_lastMv     = mv;

  float m  = (6.86f - 4.00f) / (PH_MV_AT_686 - PH_MV_AT_400);
  float b  = 4.00f - m * PH_MV_AT_400;
  float ph = m * (float)mv + b;
  if (ph < 0.0f)  ph = 0.0f;
  if (ph > 14.0f) ph = 14.0f;

  int16_t ph_x100 = (int16_t)(ph * 100.0f + 0.5f);
  uint8_t flags = SB_FLAG_READY;
  if (ph_x100 < PH_ALERT_LOW_X100 || ph_x100 > PH_ALERT_HIGH_X100) {
    flags |= SB_FLAG_ALERT;
  }
  publishSemillaFrame(SB_WATER_PH, ph_x100, (int16_t)mv, flags);

#elif (SENSOR_PROFILE == PROFILE_UV_LIGHT)
  uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
  uint16_t mv  = adcRawToMv(raw);
  g_lastRawAdc = raw;
  g_lastMv     = mv;

  float uv = ((float)mv - ML8511_MV_AT_ZERO) / ML8511_MV_PER_MWCM;
  if (uv < 0.0f)   uv = 0.0f;
  if (uv > 300.0f) uv = 300.0f;

  int16_t uv_x100 = (int16_t)(uv * 100.0f + 0.5f);
  uint8_t flags = SB_FLAG_READY;
  if (uv_x100 >= UV_ALERT_X100) flags |= SB_FLAG_ALERT;
  publishSemillaFrame(SB_UV_LIGHT, uv_x100, (int16_t)mv, flags);

#elif (SENSOR_PROFILE == PROFILE_HALL_VIB)
  uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
  uint16_t mv  = adcRawToMv(raw);
  g_lastRawAdc = raw;
  g_lastMv     = mv;

  // Extraer y reiniciar contador de pulsos de D2 de forma atomica
  uint16_t pulses = 0;
  noInterrupts();
  pulses = g_digPulseCount;
  g_digPulseCount = 0;
  interrupts();

  int32_t analogIntensity = 0;
#if !HALL_USE_DIGITAL_ONLY
  analogIntensity = (int32_t)mv - (int32_t)HALL_ZERO_MV;
  if (analogIntensity < 0) analogIntensity = -analogIntensity;
#endif
  int32_t totalMg = analogIntensity + ((int32_t)pulses * (int32_t)HALL_PULSE_WEIGHT_MG);
  if (totalMg > 32767L) totalMg = 32767L;

  int16_t val1 = (int16_t)totalMg;
  int16_t val2 = (pulses > 32767U) ? 32767 : (int16_t)pulses;
  uint8_t flags = SB_FLAG_READY;
  if (val1 >= HALL_VIB_ALERT_MG || pulses > 0) flags |= SB_FLAG_ALERT;
  publishSemillaFrame(SB_VIB_HALL, val1, val2, flags);

#elif (SENSOR_PROFILE == PROFILE_ULTRASONIC)
  // Pulso de disparo limpio de 10 us en TRIG=D4
  digitalWrite(PIN_US_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_US_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_US_TRIG, LOW);

  // Lectura con timeout corto (25 ms) para nunca bloquear el sistema
  unsigned long durUs = pulseIn(PIN_US_ECHO, HIGH, US_TIMEOUT_US);
  if (durUs == 0UL) {
    g_lastEchoOk = false;
    g_lastDistMm = 0;
  #if US_REPORT_AS_TANK_PCT
    publishSemillaFrame(SB_SOIL_OR_TH, 0, 0, SB_FLAG_ALERT);
  #else
    publishSemillaFrame(SB_VIB_HALL, 0, 0, SB_FLAG_ALERT);
  #endif
    return;
  }

  g_lastEchoOk = true;
  uint16_t distMm = (uint16_t)((durUs * 343UL) / 2000UL);
  g_usHist[g_usHistIdx] = distMm;
  g_usHistIdx = (uint8_t)((g_usHistIdx + 1) % 3);
  if (g_usHistCount < 3) g_usHistCount++;

  uint16_t filteredMm = (g_usHistCount == 3)
                          ? median3(g_usHist[0], g_usHist[1], g_usHist[2])
                          : distMm;
  g_lastDistMm = filteredMm;

  uint8_t flags = SB_FLAG_READY;
  if (filteredMm <= US_ALERT_NEAR_MM) flags |= SB_FLAG_ALERT;

  #if US_REPORT_AS_TANK_PCT
    int32_t num = (int32_t)filteredMm - (int32_t)US_TANK_EMPTY_MM;
    int32_t den = (int32_t)US_TANK_FULL_MM - (int32_t)US_TANK_EMPTY_MM;
    int32_t pct_x100 = (den != 0) ? ((num * 10000L) / den) : 0L;
    if (pct_x100 < 0L)     pct_x100 = 0L;
    if (pct_x100 > 10000L) pct_x100 = 10000L;
    publishSemillaFrame(SB_SOIL_OR_TH, (int16_t)pct_x100, 0, flags);
  #else
    // Reporta distancia en mm via SB_VIB_HALL (compatible con i2c_plugplay.cpp)
    int16_t dMm = (filteredMm > 32767U) ? 32767 : (int16_t)filteredMm;
    int16_t dCm = (int16_t)(filteredMm / 10U);
    publishSemillaFrame(SB_VIB_HALL, dMm, dCm, flags);
  #endif

#elif (SENSOR_PROFILE == PROFILE_LOOPBACK_TEST)
  uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
  uint16_t mv  = adcRawToMv(raw);
  g_lastRawAdc = raw;
  g_lastMv     = mv;
  publishSemillaFrame(SB_AIR_MQ, (int16_t)mv, (int16_t)raw, SB_FLAG_READY);

#else
  #error "SENSOR_PROFILE invalido. Selecciona uno de PROFILE_SOIL_MOISTURE..PROFILE_LOOPBACK_TEST."
#endif
}

/* ============================================================================
 *  9. DIAGNOSTICO VISUAL (LED D13) Y SERIAL (115200 BAUDIOS)
 * ============================================================================ */
static void printHexByte(uint8_t b) {
  if (b < 0x10) Serial.print('0');
  Serial.print(b, HEX);
}

static void printProfileName() {
#if (SENSOR_PROFILE == PROFILE_SOIL_MOISTURE)
  Serial.print(F("PROFILE_SOIL_MOISTURE (SB_SOIL_OR_TH=1)"));
#elif (SENSOR_PROFILE == PROFILE_GAS_MQ)
  Serial.print(F("PROFILE_GAS_MQ (SB_AIR_MQ=3)"));
#elif (SENSOR_PROFILE == PROFILE_WATER_PH)
  Serial.print(F("PROFILE_WATER_PH (SB_WATER_PH=5)"));
#elif (SENSOR_PROFILE == PROFILE_UV_LIGHT)
  Serial.print(F("PROFILE_UV_LIGHT (SB_UV_LIGHT=6)"));
#elif (SENSOR_PROFILE == PROFILE_HALL_VIB)
  Serial.print(F("PROFILE_HALL_VIB (SB_VIB_HALL=8)"));
#elif (SENSOR_PROFILE == PROFILE_ULTRASONIC)
  #if US_REPORT_AS_TANK_PCT
    Serial.print(F("PROFILE_ULTRASONIC_TANK (SB_SOIL_OR_TH=1)"));
  #else
    Serial.print(F("PROFILE_ULTRASONIC_MM (SB_VIB_HALL=8)"));
  #endif
#elif (SENSOR_PROFILE == PROFILE_LOOPBACK_TEST)
  Serial.print(F("PROFILE_LOOPBACK_TEST (SB_AIR_MQ=3)"));
#endif
}

static void printPhysicalReading() {
#if (SENSOR_PROFILE == PROFILE_SOIL_MOISTURE)
  Serial.print(F("Suelo="));
  Serial.print((float)g_lastVal1 / 100.0f, 2);
  Serial.print(F("% (raw="));
  Serial.print(g_lastRawAdc);
  Serial.print(F(", "));
  Serial.print(g_lastMv);
  Serial.print(F("mV)"));
#elif (SENSOR_PROFILE == PROFILE_GAS_MQ)
  Serial.print(F("GasMQ="));
  Serial.print(g_lastVal1);
  Serial.print(F("mV (raw="));
  Serial.print(g_lastRawAdc);
  Serial.print(')');
#elif (SENSOR_PROFILE == PROFILE_WATER_PH)
  Serial.print(F("pH="));
  Serial.print((float)g_lastVal1 / 100.0f, 2);
  Serial.print(F(" ("));
  Serial.print(g_lastMv);
  Serial.print(F("mV)"));
#elif (SENSOR_PROFILE == PROFILE_UV_LIGHT)
  Serial.print(F("UV="));
  Serial.print((float)g_lastVal1 / 100.0f, 2);
  Serial.print(F("mW/cm2 ("));
  Serial.print(g_lastMv);
  Serial.print(F("mV)"));
#elif (SENSOR_PROFILE == PROFILE_HALL_VIB)
  Serial.print(F("Hall/Vib="));
  Serial.print(g_lastVal1);
  Serial.print(F("mg (pulsos="));
  Serial.print(g_lastVal2);
  Serial.print(F(", A0="));
  Serial.print(g_lastMv);
  Serial.print(F("mV)"));
#elif (SENSOR_PROFILE == PROFILE_ULTRASONIC)
  if (!g_lastEchoOk) {
    Serial.print(F("HC-SR04=SIN_ECO (timeout 25ms)"));
  } else {
    Serial.print(F("HC-SR04="));
    Serial.print(g_lastDistMm);
    Serial.print(F("mm ("));
    Serial.print((float)g_lastDistMm / 10.0f, 1);
    Serial.print(F("cm)"));
  }
#elif (SENSOR_PROFILE == PROFILE_LOOPBACK_TEST)
  Serial.print(F("Loopback A0="));
  Serial.print(g_lastVal1);
  Serial.print(F("mV (raw="));
  Serial.print(g_lastRawAdc);
  Serial.print(')');
#endif
}

static void printDiagnosticReport() {
  uint8_t  frameCopy[SB_FRAME_LEN];
  uint32_t polls = 0;

  noInterrupts();
  for (uint8_t i = 0; i < SB_FRAME_LEN; i++) {
    frameCopy[i] = g_txFrame[i];
  }
  polls = g_pollCount;
  interrupts();

  Serial.print(F("[Semilla-Bus 0x"));
  printHexByte(g_i2cAddr);
  Serial.print(F("] "));
  printPhysicalReading();
  Serial.print(F(" | Flags=0x"));
  printHexByte(frameCopy[6]);
  Serial.print(F(" ("));
  Serial.print((frameCopy[6] & SB_FLAG_READY)      ? F("RDY")  : F("---"));
  if (frameCopy[6] & SB_FLAG_WARMING_UP) Serial.print(F("+WARM"));
  if (frameCopy[6] & SB_FLAG_ALERT)      Serial.print(F("+ALRT"));
  Serial.print(F(") | Polls ESP32="));
  Serial.print(polls);
  Serial.print(F(" | Trama[8]: "));
  for (uint8_t i = 0; i < SB_FRAME_LEN; i++) {
    printHexByte(frameCopy[i]);
    if (i < SB_FRAME_LEN - 1) Serial.print(' ');
  }
  Serial.println();

  if (polls == 0UL) {
    Serial.println(F("  [!] Esperando consultas I2C del ESP32-S3 -> revisa A4(SDA), A5(SCL), BSS138 LV/HV y GND comun!"));
  }
}

static void serviceLed(uint32_t nowMs) {
  bool trigger = false;
  noInterrupts();
  if (g_ledPulsePending) {
    g_ledPulsePending = false;
    trigger = true;
  }
  interrupts();

  if (trigger) {
    digitalWrite(LED_BUILTIN, HIGH);
    g_ledOffAtMs = nowMs + LED_BLINK_MS;
    g_ledActive  = true;
  } else if (g_ledActive && (int32_t)(nowMs - g_ledOffAtMs) >= 0) {
    digitalWrite(LED_BUILTIN, LOW);
    g_ledActive = false;
  }
}

/* ============================================================================
 *  10. SETUP Y LOOP PRINCIPAL
 * ============================================================================ */
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  // Doble destello rapido al arrancar para confirmar alimentacion 5V
  for (uint8_t i = 0; i < 2; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(80);
    digitalWrite(LED_BUILTIN, LOW);
    delay(80);
  }

  Serial.begin(115200);
  delay(50);

  // Configurar pines especificos del perfil activo
#if (SENSOR_PROFILE == PROFILE_ULTRASONIC)
  pinMode(PIN_US_TRIG, OUTPUT);
  digitalWrite(PIN_US_TRIG, LOW);
  pinMode(PIN_US_ECHO, INPUT);
#elif (SENSOR_PROFILE == PROFILE_HALL_VIB)
  pinMode(PIN_SENSOR_DIGITAL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR_DIGITAL), onDigitalPulseISR, FALLING);
#endif

  // 1) Detectar direccion I2C (0x20..0x27) desde jumpers D6, D7, D8
  g_i2cAddr = detectSlaveAddress();

  // 2) Tomar primera muestra valida ANTES de abrir el bus I2C esclavo
  sampleActiveSensor();

  // 3) Inicializar bus I2C esclavo (A4=SDA, A5=SCL)
  Wire.begin(g_i2cAddr);
  Wire.onRequest(onI2CRequest);
  Wire.onReceive(onI2CReceive);

  Serial.println();
  Serial.println(F("============================================================"));
  Serial.println(F("  SEMILLA-BUS v3.3 — Esclavo I2C 5V (ATmega328P Nano/ProMini)"));
  Serial.println(F("============================================================"));
  Serial.print(F("  Perfil activo : "));
  printProfileName();
  Serial.println();
  Serial.print(F("  Direccion I2C : 0x"));
  printHexByte(g_i2cAddr);
  Serial.print(F(" (offset jumpers D6/D7/D8 = +"));
  Serial.print(g_addrOffset);
  Serial.println(')');
  Serial.println(F("  Bus I2C Nano  : A4=SDA, A5=SCL -> BSS138 (HV 5V <-> LV 3.3V)"));
  Serial.println(F("  LED D13       : Parpadea en cada lectura exitosa del ESP32-S3"));
  Serial.println(F("============================================================"));

  g_lastSampleMs = millis();
  g_lastReportMs = millis();
  printDiagnosticReport();
}

void loop() {
  uint32_t now = millis();

  // 1) Atender destello no-bloqueante de LED D13 por actividad I2C
  serviceLed(now);

  // 2) Actualizar medicion del sensor y publicar trama atomica cada 100 ms
  if ((uint32_t)(now - g_lastSampleMs) >= SAMPLE_PERIOD_MS) {
    g_lastSampleMs = now;
    sampleActiveSensor();
  }

  // 3) Imprimir telemetria diagnostica en Monitor Serial cada 2 s
  if ((uint32_t)(now - g_lastReportMs) >= SERIAL_REPORT_MS) {
    g_lastReportMs = now;
    printDiagnosticReport();
  }
}
