/* =====================================================================
 *  config.h  —  Configuracion general — Semilla v2.1 (ESP-NOW QoS Mesh)
 *  Universidad Rafael Landivar — Evolucion Post-CONESCAPAN 2026
 *
 *  ZERO-CONFIG + ADMINISTRACION REMOTA:
 *    Graba EXACTAMENTE el mismo firmware en todos tus ESP32-S3.
 *    Cada placa toma un ID unico inicial de su MAC y luego, desde el
 *    Modo Administrador de la App, puedes asignarles ID (1, 2, 3...),
 *    nombre, permisos (RX/TX/Solo lectura/Repetidor), horarios y claves
 *    sin volver a conectar ningun cable USB.
 * ===================================================================== */
#pragma once

/* ---------------------------------------------------------------------
 * 1. IDENTIDAD INICIAL (editable remotamente desde la App y guardada en NVS)
 * ------------------------------------------------------------------- */
#define NODE_ID                 0      // 0 = auto desde MAC (o override en NVS)
#define NODE_NAME_DEFAULT       ""     // "" -> "Semilla-<ID>"

/* ---------------------------------------------------------------------
 * 2. SEGURIDAD Y AUTENTICACION (API REST + Modo Administrador)
 *    Credenciales por defecto al primer arranque (editables en la App
 *    y guardadas en memoria NVS).
 * ------------------------------------------------------------------- */
#define DEFAULT_ADMIN_USER      "admin"
#define DEFAULT_ADMIN_PASS      "semilla2026"
#define DEFAULT_VIEWER_USER     "usuario"
#define DEFAULT_VIEWER_PASS     "landivar2026"
#define DEFAULT_REQUIRE_LOGIN   1      // 1 = nadie ve datos sin autenticarse

// Fase I: 1 = Modo Administrador solo desde telefono (iPhone/Android).
// Las computadoras entran unicamente como "usuario" (solo Dashboard).
// Ponlo en 0 en Fase II si quieres habilitar configuracion desde PC.
#define ADMIN_MOBILE_ONLY       1

// Clave compartida de malla para validar comandos administrativos remotos
#define MESH_ADMIN_SECRET       0x53454D32UL

/* ---------------------------------------------------------------------
 * 3. TRANSPORTE Y MALLA DESCENTRALIZADA (ESP-NOW)
 *    Arquitectura modular: hoy usa ESP-NOW (0 cables).
 *    Manana se enchufa LoRa SX1262 mediante transport.h sin cambiar la app.
 * ------------------------------------------------------------------- */
#define TRANSPORT_ESPNOW        1
#define MESH_WIFI_CHANNEL       6      // Canal unico compartido SoftAP + ESP-NOW
#define MESH_MAX_TTL            4      // Maximo de saltos multi-hop
#define MAX_MESH_NODES          16

// QoS: reintentos y ventana de ACK para Chat (QOS_HIGH) y SOS/Admin (QOS_CRITICAL)
#define QOS_CHAT_RETRIES        3
#define QOS_SOS_RETRIES         4
#define QOS_ACK_TIMEOUT_MS      450UL

/* ---------------------------------------------------------------------
 * 4. CAPA FOG — Access Point local (API REST pura para la App)
 * ------------------------------------------------------------------- */
#define AP_SSID_PREFIX          "Semilla-"
#define AP_PASSWORD             "landivar2026"
#define WEB_PORT                80
#define ENABLE_CAPTIVE_PORTAL   1      // Abre la App automaticamente en iPhone/Android sin internet

/* ---------------------------------------------------------------------
 * 5. SENSORES — MODO SOLO-RED + PLUG-AND-PLAY I2C (COMENTADO/LISTO)
 *
 *  Ahorita todo esta en 0 para probar exclusivamente la red ESP-NOW.
 *  Cuando conectes tus placas modulares de sensores por I2C, cambia
 *  ENABLE_I2C_PLUGPLAY a 1 (o descomenta sensores individuales).
 * ------------------------------------------------------------------- */
#define SIMULATE_SENSORS_BOOT   0      // Tambien activable desde la App

// >>> PLUG-AND-PLAY I2C AUTOMATICO (dejar en 0 mientras pruebas solo red) <<<
// Cuando pongas 1, el ESP32 escanea el bus I2C al arrancar y cada 15 s,
// detectando automaticamente sensores nativos (AHT20, BME280/BMP280,
// MPU6050, RTC DS3231/PCF8563), modulos analogicos via ADS1115 (0x48-0x4B)
// y placas inteligentes "Semilla-Bus" (0x20-0x27) sin tocar el codigo!
#define ENABLE_I2C_PLUGPLAY     0

// Sensores clasicos directos (solo si no usas el bus I2C Plug-and-Play):
//#define HAS_AHT20
//#define HAS_BME280
//#define HAS_MPU6050
//#define HAS_H8300B
//#define HAS_ZMPT101B
//#define HAS_ACS712
//#define HAS_ML8511
//#define HAS_PH4502C
//#define HAS_MQ135
//#define HAS_VBAT_SENSOR

/* ---------------------------------------------------------------------
 * 6. TEMPORIZACION Y DIAGNOSTICO
 * ------------------------------------------------------------------- */
#define BEACON_PERIOD_MS        4000UL
#define TELEMETRY_PERIOD_MS     6000UL
#define STATUS_PERIOD_MS        8000UL
#define I2C_RESCAN_PERIOD_MS    15000UL
#define NODE_DEGRADED_MS        20000UL
#define NODE_OFFLINE_MS         45000UL
#define FORMAT_ON_BOOT          0
#define VERBOSE_MESH            0

/* ---------------------------------------------------------------------
 * 7. ALMACENAMIENTO (LittleFS store-and-forward + CSV)
 * ------------------------------------------------------------------- */
#define BUFFER_FILE             "/buffer.bin"
#define LOG_FILE                "/datalog.csv"
#define HEAD_FILE               "/head.idx"
#define MAX_BUFFERED_PKTS       500

/* ---------------------------------------------------------------------
 * 8. PINOUT — Solo ADC1 para analogicos (ADC2 incompatible con Wi-Fi)
 *    Al quitar nRF24 quedan libres GPIO 11,12,13,17,18 en ESP32-S3
 *    (listos para conectar LoRa SX1262 por SPI en la siguiente fase).
 * ------------------------------------------------------------------- */
#if CONFIG_IDF_TARGET_ESP32
  #define PIN_I2C_SDA           21
  #define PIN_I2C_SCL           22
  #define PIN_PM_RX             16
  #define PIN_PM_TX             -1
  #define PIN_ADC_VOLTAGE       36
  #define PIN_ADC_CURRENT       39
  #define PIN_ADC_UV            34
  #define PIN_ADC_PH            35
  #define PIN_ADC_VBAT          32
  #define PIN_ADC_MQ135         33
  #define BOARD_NAME            "ESP32"
#else
  #define PIN_I2C_SDA           15
  #define PIN_I2C_SCL           16
  #define PIN_PM_RX             21
  #define PIN_PM_TX             -1
  #define PIN_ADC_VOLTAGE        1
  #define PIN_ADC_CURRENT        2
  #define PIN_ADC_UV             3
  #define PIN_ADC_PH             4
  #define PIN_ADC_VBAT           5
  #define PIN_ADC_MQ135          6
  #define BOARD_NAME            "ESP32-S3"
#endif

/* ---------------------------------------------------------------------
 * 9. CALIBRACION DE SENSORES (ajustar segun divisores fisicos)
 * ------------------------------------------------------------------- */
#define ZMPT_CAL                0.6200f
#define ZMPT_NOISE_FLOOR        3.0f
#define ACS712_MV_PER_AMP       123.3f
#define ACS712_NOISE_FLOOR      8.0f
#define AC_SAMPLES              1200
#define AC_SAMPLE_US            167
#define PH_MV_AT_400            2030.0f
#define PH_MV_AT_686            1500.0f
#define ML8511_MV_AT_ZERO       1000.0f
#define ML8511_MV_PER_MWCM      150.0f
#define VBAT_DIVIDER            2.0f
#define VBAT_MIN_MV             3200
