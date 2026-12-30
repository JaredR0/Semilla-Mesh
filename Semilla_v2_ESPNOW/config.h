/* =====================================================================
 *  config.h  —  Configuracion general — Semilla v3.3
 *  ESP-NOW QoS + Cifrado AES-256-GCM + BLE + MicroSD Hub + Validaciones
 *  Universidad Rafael Landivar — Evolucion Post-CONESCAPAN 2026
 * ===================================================================== */
#pragma once

/* ---------------------------------------------------------------------
 * 1. IDENTIDAD INICIAL (Zero-Config: graba el MISMO codigo en todos)
 * ------------------------------------------------------------------- */
#define NODE_ID                 0      // 0 = auto desde MAC (editable en Admin)
#define NODE_NAME_DEFAULT       ""     // "" -> "Semilla-<ID>"

/* ---------------------------------------------------------------------
 * 2. SEGURIDAD, CIFRADO INALAMBRICO Y VALIDACIONES (v3.3)
 *    - Cifrado de malla: AES-256-GCM + Token TRNG unico por cada paquete
 *    - Modo Administrador: usuario "Admin", contrasena "Landivar2026"
 *    - Carnet: estrictamente numerico (max 7 digitos)
 *    - Nombre: solo letras y espacios
 *    - Anti fuerza bruta: bloqueo temporal tras 5 intentos fallidos
 *    - Actualizacion OTA protegida por clave Admin
 * ------------------------------------------------------------------- */
#define ENABLE_MESH_CRYPTO      1
#define MESH_NET_PSK            "Semilla-URL-CONESCAPAN-2026-AES256#v33"
#define CARNET_MAX_DIGITS       7
#define LOGIN_MAX_FAILS         5
#define LOGIN_LOCKOUT_MS        30000UL
#define ENABLE_ADMIN_OTA        1

#define DEFAULT_ADMIN_USER      "Admin"
#define DEFAULT_ADMIN_PASS      "Landivar2026"
#define DEFAULT_VIEWER_USER     "usuario"
#define DEFAULT_VIEWER_PASS     "Landivar2026"
#define DEFAULT_REQUIRE_LOGIN   1

// Fase I: 1 = Modo Administrador reservado al telefono (iPhone/Android).
// Las computadoras solo ven el Dashboard como viewer.
#define ADMIN_MOBILE_ONLY       1

// Secreto compartido de malla para comandos administrativos remotos
#define MESH_ADMIN_SECRET       0x53454D33UL

/* ---------------------------------------------------------------------
 * 3. BLUETOOTH BLE + TRANSPORTE ESP-NOW (Coexistencia nativa ESP32-S3)
 *    - ENABLE_BLE_BRIDGE 1: la App se conecta directo por Bluetooth BLE
 *      sin desconectar tu telefono del Wi-Fi de casa ni de tus datos!
 *    - SoftAP se mantiene en paralelo como respaldo 100% sin internet
 *      para Safari en iPhone (http://192.168.4.1).
 * ------------------------------------------------------------------- */
#define ENABLE_BLE_BRIDGE       1
#define TRANSPORT_ESPNOW        1
#define ENABLE_LORA_HYBRID      1      // 1 = Auto-detecta SX1276 915MHz en FSPI (GPIO 9..14) y opera en modo hibrido con ESP-NOW
#define LORA_FREQ_HZ            915000000UL  // Banda ISM 915 MHz (Guatemala / Region 2)
#define LORA_SYNC_WORD          0x53         // 'S' = palabra de sincronizacion privada Semilla (ignora LoRaWAN 0x34)
#define LORA_TX_POWER_DBM       17           // +17 dBm en PA_BOOST (excelente alcance sin picos bruscos en 3.3V)
#define ENABLE_LORA_LED         1      // 1 = LED RGB integrado (GPIO 48) indica estado y trafico LoRa
#define MESH_WIFI_CHANNEL       6
#define MESH_MAX_TTL            4
#define MAX_MESH_NODES          16

// QoS: reintentos y ventana de ACK
#define QOS_CHAT_RETRIES        3
#define QOS_SOS_RETRIES         4
#define QOS_ACK_TIMEOUT_MS      450UL

/* ---------------------------------------------------------------------
 * 4. CAPA FOG — Access Point local (respaldo offline para Safari iOS)
 * ------------------------------------------------------------------- */
#define AP_SSID_PREFIX          "Semilla-"
#define AP_PASSWORD             "landivar2026"
#define WEB_PORT                80
#define ENABLE_CAPTIVE_PORTAL   1

/* ---------------------------------------------------------------------
 * 5. NODO SERVIDOR MICROSD (Auto-detectado al arrancar en ranura SD_MMC)
 *    En ESP32-S3 N16R8 usa la ranura MicroSD integrada SD_MMC 1-bit
 *    (CMD=38, CLK=39, D0=40), dejando libre el bus FSPI (10/11/12/13)
 *    para el radio LoRa SX1276 915 MHz sin colisiones de pines.
 * ------------------------------------------------------------------- */
#define ENABLE_SD_SERVER        1
#define ENABLE_SD_SPI_FALLBACK  0      // 0 = protege NSS(10) del SX1276; 1 = solo si usas lector SD SPI externo sin LoRa
#define MAX_USERS_CACHE         48
#define MAX_SAVED_MSGS_FS       60     // respaldo en LittleFS (sin SD)
#define SYNC_BATCH_MSGS         15     // mensajes recientes enviados al resincronizar

/* ---------------------------------------------------------------------
 * 6. SENSORES — PLUG-AND-PLAY I2C ACTIVO (TCA9548A + Arduino Nano)
 *    Seguro incluso sin sensores conectados: no bloquea ni spamea Serial,
 *    re-escanea hot-plug cada 10 s y detecta cables sueltos/cortos I2C.
 * ------------------------------------------------------------------- */
#ifndef ENABLE_I2C_PLUGPLAY
#define ENABLE_I2C_PLUGPLAY     1      // 1 = Plug-and-Play I2C activo (0 = desactivar bus I2C)
#endif
#define TCA9548A_ADDR           0x70   // Multiplexor I2C de 8 canales (A0=A1=A2=GND)

//#define HAS_AHT20
//#define HAS_BME280
//#define HAS_MPU6050
//#define HAS_H8300B
//#define HAS_ZMPT101B
//#define HAS_ACS712
//#define HAS_ML8511
//#define HAS_PH4502C
//#define HAS_MQ135
#define HAS_VBAT_SENSOR                // Auto-detecta divisor 100k+100k en GPIO 5 (0 si pin al aire)

/* ---------------------------------------------------------------------
 * 7. TEMPORIZACION Y ALMACENAMIENTO
 * ------------------------------------------------------------------- */
#define BEACON_PERIOD_MS        4000UL
#define TELEMETRY_PERIOD_MS     6000UL
#define STATUS_PERIOD_MS        8000UL
#define I2C_RESCAN_PERIOD_MS    10000UL
#define NODE_DEGRADED_MS        20000UL
#define NODE_OFFLINE_MS         45000UL
#define FORMAT_ON_BOOT          0
#define VERBOSE_MESH            0

#define BUFFER_FILE             "/buffer.bin"
#define LOG_FILE                "/datalog.csv"
#define HEAD_FILE               "/head.idx"
#define USERS_FILE              "/users.bin"
#define MSGS_FILE               "/msgs.bin"
#define SD_DIR                  "/semilla"
#define SD_USERS_FILE           "/semilla/users.bin"
#define SD_MSGS_FILE            "/semilla/msgs.bin"
#define SD_LOG_FILE             "/semilla/telemetry.csv"
#define SD_CURSORS_FILE         "/semilla/cursors.bin"
#define MAX_SYNC_CURSORS        32
#define MAX_BUFFERED_PKTS       500

/* ---------------------------------------------------------------------
 * 8. PINOUT (ESP32-S3 / ESP32 clasico)
 * ------------------------------------------------------------------- */
#if CONFIG_IDF_TARGET_ESP32
  #define PIN_SD_SCK            18
  #define PIN_SD_MISO           19
  #define PIN_SD_MOSI           23
  #define PIN_SD_CS              5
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
  /* ESP32-S3 (N16R8) — Ranura MicroSD INTEGRADA (SD_MMC 1-bit) + Bus FSPI exclusivo LoRa SX1276 */
  #define PIN_SDMMC_CMD         38
  #define PIN_SDMMC_CLK         39
  #define PIN_SDMMC_D0          40
  #define PIN_LORA_NSS          10
  #define PIN_LORA_MOSI         11
  #define PIN_LORA_SCK          12
  #define PIN_LORA_MISO         13
  #define PIN_LORA_RST          14
  #define PIN_LORA_DIO0          9
  #define PIN_SD_SCK            12
  #define PIN_SD_MISO           13
  #define PIN_SD_MOSI           11
  #define PIN_SD_CS             10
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
 * 9. CALIBRACION DE SENSORES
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
