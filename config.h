/* =====================================================================
 *  config.h  —  Configuracion por nodo
 *  Red de Micro-Nodos "Semillas" — Fase I
 *  Universidad Rafael Landivar — CONESCAPAN 2026
 *
 *  >>> ESTE ES EL UNICO ARCHIVO QUE CAMBIA ENTRE NODO Y NODO <<<
 *  Cambia NODE_ID y descomenta los sensores que lleva cada semilla.
 * ===================================================================== */
#pragma once

/* ---------------------------------------------------------------------
 * 1. IDENTIDAD DEL NODO
 *    NODE_ID 0  = Gateway / maestro de la malla (obligatorio, solo uno)
 *    NODE_ID 1..4 = Semillas
 * ------------------------------------------------------------------- */
#define NODE_ID            4
#define NODE_NAME          "Semilla-N5-Repetidor"


/* ---------------------------------------------------------------------
 * 1b. HERRAMIENTAS DE DIAGNOSTICO Y MANTENIMIENTO
 *
 *  FORMAT_ON_BOOT
 *     Pon 1 UNA VEZ para borrar buffer, indice y CSV de la flash.
 *     Graba, confirma "[FS] FORMATEADO" en el serial, vuelve a 0
 *     y vuelve a grabar. Sirve para arrancar limpio sin tener que
 *     usar "Erase All Flash", que tambien borra la tabla de
 *     particiones y puede dejar la placa sin arrancar.
 *
 *  VERBOSE_MESH
 *     1 = imprime cada paso del enlace: solicitud de direccion,
 *     respuesta del maestro, alta en la tabla DHCP, tramas
 *     recibidas y estado real de los registros de la radio.
 *     Ponlo en 0 cuando la malla ya sea estable.
 *
 *  EXPERIMENTO PARA AISLAR EL ALMACENAMIENTO
 *     Poniendo MAX_BUFFERED_PKTS en 0 (seccion 8) el buffer queda
 *     desactivado: storageBuffer() siempre devuelve false, nunca se
 *     escribe en flash y el bloque de drenaje jamas se ejecuta. Los
 *     paquetes no enviados se pierden, a proposito. Si con eso el
 *     enlace se mantiene estable, el culpable es el almacenamiento.
 * ------------------------------------------------------------------- */
#define FORMAT_ON_BOOT     0
#define VERBOSE_MESH       1

/* ---------------------------------------------------------------------
 * 2. SENSORES PRESENTES EN ESTE NODO
 *    Comenta la linea si el nodo NO lleva ese sensor.
 *
 *    N1 (ID 0): BME280, MPU6050            -> Gateway
 *    N2 (ID 1): BME280, ZMPT101B, ACS712   -> Electrico
 *    N3 (ID 2): BME280, H8300B, MQ135, ML8511
 *    N4 (ID 3): BME280, PH4502C, MQ135
 *    N5 (ID 4): (ninguno)                  -> Repetidor puro
 * ------------------------------------------------------------------- */
//#define HAS_AHT20          // AHT20/AHT10 en 0x38 - temperatura + humedad
//#define HAS_BME280       // BMP280/BME280 en 0x76 o 0x77 - presion
//#define HAS_MPU6050
//#define HAS_H8300B
//#define HAS_ZMPT101B
//#define HAS_ACS712
//#define HAS_ML8511
//#define HAS_PH4502C
//#define HAS_MQ135

/* ---------------------------------------------------------------------
 * 3. PINOUT — SE ELIGE SOLO SEGUN LA PLACA
 *
 *  El proyecto admite dos familias y el compilador toma el mapa
 *  correcto sin que haya que tocar nada:
 *
 *    ESP32-S3 (N16R8)  -> los nodos que ya estan armados
 *    ESP32 clasico     -> NodeMCU-32 / DevKit v1 con WROOM-32
 *
 *  NO SON INTERCAMBIABLES. En el ESP32 clasico:
 *    - Los GPIO 6 a 11 estan cableados a la flash interna del chip.
 *      Usarlos cuelga la placa, y el pinout del S3 usa el 11.
 *    - El ADC1 vive en los GPIO 32 a 39, no en el 1 a 10.
 *    - Los GPIO 34, 35, 36 y 39 son solo de entrada, lo que va
 *      perfecto para lecturas analogicas.
 *
 *  Regla comun a las dos: solo se usa ADC1. El ADC2 queda
 *  inutilizable cuando el WiFi esta activo.
 * ------------------------------------------------------------------- */

#if CONFIG_IDF_TARGET_ESP32

  /* =========== ESP32 CLASICO  (NodeMCU-32, DevKit v1) =========== */

  // --- SPI VSPI para el nRF24L01+ ---
  #define PIN_SPI_SCK        18
  #define PIN_SPI_MISO       19
  #define PIN_SPI_MOSI       23
  #define PIN_NRF_CSN         5
  #define PIN_NRF_CE          4

  // --- I2C ---
  #define PIN_I2C_SDA        21
  #define PIN_I2C_SCL        22

  // --- UART2 (H8300B) ---
  #define PIN_PM_RX          16     // <- TX del sensor
  #define PIN_PM_TX          -1

  // --- ADC1: GPIO 32-39 ---
  #define PIN_ADC_VOLTAGE    36     // ZMPT101B   (serigrafia SVP / SUP)
  #define PIN_ADC_CURRENT    39     // ACS712     (serigrafia SVN / SUN)
  #define PIN_ADC_UV         34     // ML8511
  #define PIN_ADC_PH         35     // PH4502C
  #define PIN_ADC_VBAT       32     // divisor de bateria
  #define PIN_ADC_MQ135      33     // MQ-135

  #define PIN_NOMBRE         "ESP32 clasico"

#else

  /* ================== ESP32-S3  (N16R8) ================== */
  /* Evitar: 19/20 (USB), 26-32 (flash), 33-37 (PSRAM), 0/45/46. */

  // --- SPI (nRF24L01+) ---
  #define PIN_SPI_SCK        12
  #define PIN_SPI_MISO       13
  #define PIN_SPI_MOSI       11
  #define PIN_NRF_CSN        17
  #define PIN_NRF_CE         18

  // --- I2C ---
  #define PIN_I2C_SDA        15
  #define PIN_I2C_SCL        16

  // --- UART2 (H8300B) ---
  #define PIN_PM_RX          21     // <- TX del H8300B (3.3V, sin divisor)
  #define PIN_PM_TX          -1

  // --- ADC1: GPIO 1-10 ---
  #define PIN_ADC_VOLTAGE     1     // ZMPT101B
  #define PIN_ADC_CURRENT     2     // ACS712 (con divisor)
  #define PIN_ADC_UV          3     // ML8511
  #define PIN_ADC_PH          4     // PH4502C (con divisor)
  #define PIN_ADC_VBAT        5     // divisor de bateria
  #define PIN_ADC_MQ135       6     // MQ-135 (con divisor)

  #define PIN_NOMBRE         "ESP32-S3"

#endif

/* ---------------------------------------------------------------------
 * 4. RADIO nRF24L01+
 * ------------------------------------------------------------------- */
#define NRF_CHANNEL        90        // 2490 MHz — fuera del WiFi 2.4G tipico
#define NRF_DATA_RATE      RF24_250KBPS   // maximo alcance
#define NRF_PA_LEVEL       RF24_PA_MAX    // PA+LNA -> requiere buen desacoplo

/* ---------------------------------------------------------------------
 * 5. TEMPORIZACION
 * ------------------------------------------------------------------- */
#define SAMPLE_PERIOD_MS   10000UL   // periodo de muestreo de sensores
#define MESH_UPDATE_MS     20UL      // refresco de la malla
#define WEB_PORT           80
#define STATUS_PERIOD_MS   5000UL   // reporte [STAT] al serial
#define RADIO_CHECK_MS     15000UL  // verificacion de registros de la radio

/* ---------------------------------------------------------------------
 * 6. CALIBRACION  <<< AJUSTAR CON MEDICIONES REALES >>>
 * ------------------------------------------------------------------- */

// --- ZMPT101B ---------------------------------------------------------
// Procedimiento: medir Vrms real con multimetro, leer adcRms del serial,
// y calcular  ZMPT_CAL = Vrms_real / adcRms_medido
#define ZMPT_CAL           0.6200f
#define ZMPT_NOISE_FLOOR   3.0f      // conteos ADC RMS por debajo -> 0 V

// --- ACS712-5A --------------------------------------------------------
// Sensibilidad nominal 185 mV/A. Con divisor 10k/20k (factor 0.667):
//   123.3 mV/A referidos al ADC del ESP32.
#define ACS712_MV_PER_AMP  123.3f
#define ACS712_NOISE_FLOOR 8.0f      // mV RMS por debajo -> 0 A

// --- Medicion AC (60 Hz Guatemala) -----------------------------------
#define AC_SAMPLES         1200      // ~12 ciclos a 60 Hz
#define AC_SAMPLE_US       167       // ~6 kHz de muestreo

// --- PH4502C ----------------------------------------------------------
// Calibrar con buffers 4.00 y 6.86: anotar mV en cada uno.
#define PH_MV_AT_400       2030.0f
#define PH_MV_AT_686       1500.0f

// --- ML8511 -----------------------------------------------------------
#define ML8511_MV_AT_ZERO  1000.0f
#define ML8511_MV_PER_MWCM 150.0f

// --- Divisor de bateria (100k / 100k -> factor 2.0) -------------------
#define VBAT_DIVIDER       2.0f
#define VBAT_MIN_MV        3200      // corte por bateria baja
#define VBAT_MAX_MV        4200

/* ---------------------------------------------------------------------
 * 7. CAPA FOG — Access Point local
 * ------------------------------------------------------------------- */
#define AP_SSID_PREFIX     "Semilla-"
#define AP_PASSWORD        "landivar2026"   // minimo 8 caracteres

/* ---------------------------------------------------------------------
 * 8. ALMACENAMIENTO (store-and-forward)
 * ------------------------------------------------------------------- */
#define BUFFER_FILE        "/buffer.bin"
#define LOG_FILE           "/datalog.csv"
#define HEAD_FILE          "/head.idx"
#define MAX_BUFFERED_PKTS  500       // ~15 KB en flash interna
#define FLUSH_BATCH        10        // paquetes por rafaga al reconectar