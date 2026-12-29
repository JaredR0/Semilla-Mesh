/* =====================================================================
 *  transport_lora.cpp  —  Driver nativo Semtech SX1276 915 MHz (Zero-Lib)
 *
 *  Especificacion verificada con Semtech SX1276/77/78/79 Rev. 7:
 *    - Bus FSPI dedicado en ESP32-S3:
 *        NSS=10, MOSI=11, SCK=12, MISO=13, RST=14, DIO0=9
 *        (SD_MMC integrada usa GPIO 38/39/40 -> 0 colisiones de pines)
 *    - Auto-deteccion por hardware: lee RegVersion (0x42) == 0x12.
 *      Si no hay SX1276 conectado, el nodo sigue 100% en ESP-NOW 2.4 GHz.
 *    - Parametros RF (Banda ISM 915 MHz Guatemala):
 *        Frecuencia: 915.0 MHz | BW: 125 kHz | SF7 | CR 4/5 | CRC ON
 *        SyncWord: 0x53 (privado Semilla) | PA_BOOST +17 dBm | OCP 140 mA
 *    - TX/RX 100% no bloqueante con cola de 4 paquetes para no frenar
 *      nunca a TaskNetwork ni a ESP-NOW.
 *    - Indicador visual en LED RGB integrado (GPIO 48 / RGB_BUILTIN):
 *        Verde (latido suave) = LoRa 915 MHz activo y escuchando
 *        Azul (destello)      = Paquete transmitido por LoRa (TX)
 *        Cian (destello)      = Paquete valido recibido por LoRa (RX)
 *        Ambar (latido suave) = Sin modulo LoRa (operando solo ESP-NOW)
 * ===================================================================== */
#include "config.h"
#include "transport_lora.h"

#include <SPI.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

/* --- Registros SX1276 en modo LoRa ----------------------------------- */
#define REG_FIFO                  0x00
#define REG_OP_MODE               0x01
#define REG_FRF_MSB               0x06
#define REG_FRF_MID               0x07
#define REG_FRF_LSB               0x08
#define REG_PA_CONFIG             0x09
#define REG_OCP                   0x0B
#define REG_LNA                   0x0C
#define REG_FIFO_ADDR_PTR         0x0D
#define REG_FIFO_TX_BASE_ADDR     0x0E
#define REG_FIFO_RX_BASE_ADDR     0x0F
#define REG_FIFO_RX_CURRENT_ADDR  0x10
#define REG_IRQ_FLAGS_MASK        0x11
#define REG_IRQ_FLAGS             0x12
#define REG_RX_NB_BYTES           0x13
#define REG_PKT_SNR_VALUE         0x19
#define REG_PKT_RSSI_VALUE        0x1A
#define REG_MODEM_CONFIG_1        0x1D
#define REG_MODEM_CONFIG_2        0x1E
#define REG_PREAMBLE_MSB          0x20
#define REG_PREAMBLE_LSB          0x21
#define REG_PAYLOAD_LENGTH        0x22
#define REG_MODEM_CONFIG_3        0x26
#define REG_SYNC_WORD             0x39
#define REG_DIO_MAPPING_1         0x40
#define REG_VERSION               0x42
#define REG_PA_DAC                0x4D

#define MODE_LONG_RANGE_MODE      0x80
#define MODE_SLEEP                0x00
#define MODE_STDBY                0x01
#define MODE_TX                   0x03
#define MODE_RX_CONTINUOUS        0x05

#define IRQ_TX_DONE_MASK          0x08
#define IRQ_PAYLOAD_CRC_ERROR     0x20
#define IRQ_RX_DONE_MASK          0x40

#define LORA_TX_QUEUE_SIZE        4
#define LORA_TX_TIMEOUT_MS        650UL

/* --- Estado interno -------------------------------------------------- */
typedef struct {
  uint8_t  data[250];
  uint16_t len;
} LoraTxItem;

static const uint8_t LORA_SRC_MAC[6] = {0x91, 0x50, 0x12, 0x76, 0x00, 0x01};
static portMUX_TYPE  g_statMux       = portMUX_INITIALIZER_UNLOCKED;

static TransportRxCallback g_rxCb    = nullptr;
static LoraStatus          g_st      = {false, 0x00, 0, 0, 0, -127, 0, 0};

#if ENABLE_LORA_HYBRID && defined(PIN_LORA_NSS)
static SPIClass            g_spi(FSPI);
static const SPISettings   g_spiCfg(4000000, MSBFIRST, SPI_MODE0);
static LoraTxItem          g_txQ[LORA_TX_QUEUE_SIZE];
static uint8_t             g_txHead        = 0;
static uint8_t             g_txTail        = 0;
static uint8_t             g_txCountQ      = 0;
static bool                g_txBusy        = false;
static uint32_t            g_txStartMs     = 0;
static uint32_t            g_nextTxAllowMs = 0;
static uint32_t            g_lastIrqPollMs = 0;
#endif

/* --- Control LED RGB integrado (GPIO 48 / RGB_BUILTIN) --------------- */
static uint32_t g_ledRxUntilMs = 0;
static uint32_t g_ledTxUntilMs = 0;
static uint8_t  g_lastLedR     = 255;
static uint8_t  g_lastLedG     = 255;
static uint8_t  g_lastLedB     = 255;

static void setStatusLed(uint8_t r, uint8_t g, uint8_t b) {
#if ENABLE_LORA_LED && defined(RGB_BUILTIN)
  if (r == g_lastLedR && g == g_lastLedG && b == g_lastLedB) return;
  g_lastLedR = r;
  g_lastLedG = g;
  g_lastLedB = b;
  rgbLedWrite(RGB_BUILTIN, r, g, b);
#else
  (void)r; (void)g; (void)b;
#endif
}

static void updateStatusLed(uint32_t now) {
#if ENABLE_LORA_LED && defined(RGB_BUILTIN)
  if ((int32_t)(g_ledRxUntilMs - now) > 0) {
    // Cian brillante: paquete LoRa 915 MHz recibido!
    setStatusLed(0, 48, 56);
    return;
  }
  if ((int32_t)(g_ledTxUntilMs - now) > 0) {
    // Azul brillante: paquete LoRa 915 MHz transmitido
    setStatusLed(0, 10, 56);
    return;
  }
  if (g_st.detected) {
    // LoRa OK: latido verde suave cada 2.5 s (y verde tenue fijo entre latidos)
    uint32_t phase = now % 2500UL;
    if (phase < 180UL) setStatusLed(0, 26, 0);
    else               setStatusLed(0, 3, 0);
  } else {
    // Sin LoRa (solo ESP-NOW): latido ambar breve cada 3.0 s
    uint32_t phase = now % 3000UL;
    if (phase < 140UL) setStatusLed(20, 10, 0);
    else               setStatusLed(0, 0, 0);
  }
#else
  (void)now;
#endif
}

#if ENABLE_LORA_HYBRID && defined(PIN_LORA_NSS)
/* --- Helpers SPI de bajo nivel --------------------------------------- */
static uint8_t readReg(uint8_t addr) {
  g_spi.beginTransaction(g_spiCfg);
  digitalWrite(PIN_LORA_NSS, LOW);
  g_spi.transfer(addr & 0x7F);
  uint8_t val = g_spi.transfer(0x00);
  digitalWrite(PIN_LORA_NSS, HIGH);
  g_spi.endTransaction();
  return val;
}

static void writeReg(uint8_t addr, uint8_t val) {
  g_spi.beginTransaction(g_spiCfg);
  digitalWrite(PIN_LORA_NSS, LOW);
  g_spi.transfer(addr | 0x80);
  g_spi.transfer(val);
  digitalWrite(PIN_LORA_NSS, HIGH);
  g_spi.endTransaction();
}

static void writeFifoBurst(const uint8_t *buf, size_t len) {
  g_spi.beginTransaction(g_spiCfg);
  digitalWrite(PIN_LORA_NSS, LOW);
  g_spi.transfer(REG_FIFO | 0x80);
  for (size_t i = 0; i < len; i++) {
    g_spi.transfer(buf[i]);
  }
  digitalWrite(PIN_LORA_NSS, HIGH);
  g_spi.endTransaction();
}

static void readFifoBurst(uint8_t *buf, size_t len) {
  g_spi.beginTransaction(g_spiCfg);
  digitalWrite(PIN_LORA_NSS, LOW);
  g_spi.transfer(REG_FIFO & 0x7F);
  for (size_t i = 0; i < len; i++) {
    buf[i] = g_spi.transfer(0x00);
  }
  digitalWrite(PIN_LORA_NSS, HIGH);
  g_spi.endTransaction();
}

static void enterRxContinuous() {
  writeReg(REG_IRQ_FLAGS, 0xFF);
  writeReg(REG_DIO_MAPPING_1, 0x00);  // DIO0 = RxDone
  writeReg(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_RX_CONTINUOUS);
}

static void startTxPacket(const LoraTxItem &item) {
  writeReg(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_STDBY);
  writeReg(REG_FIFO_ADDR_PTR, 0x00);
  writeFifoBurst(item.data, item.len);
  writeReg(REG_PAYLOAD_LENGTH, (uint8_t)item.len);
  writeReg(REG_IRQ_FLAGS, 0xFF);
  writeReg(REG_DIO_MAPPING_1, 0x40);  // DIO0 = TxDone
  writeReg(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_TX);

  uint32_t now = millis();
  g_txBusy       = true;
  g_txStartMs    = now;
  g_ledTxUntilMs = now + 120UL;

  portENTER_CRITICAL(&g_statMux);
  g_st.txCount++;
  portEXIT_CRITICAL(&g_statMux);
}
#endif

/* ------------------------------------------------------------------ */
bool loraBegin(TransportRxCallback rxCb) {
  g_rxCb = rxCb;

  portENTER_CRITICAL(&g_statMux);
  memset(&g_st, 0, sizeof(g_st));
  g_st.lastRssi = -127;
  portEXIT_CRITICAL(&g_statMux);

#if ENABLE_LORA_HYBRID && defined(PIN_LORA_NSS)
  pinMode(PIN_LORA_NSS, OUTPUT);
  digitalWrite(PIN_LORA_NSS, HIGH);
  pinMode(PIN_LORA_RST, OUTPUT);
  pinMode(PIN_LORA_DIO0, INPUT);

  // Secuencia de reset por hardware (SX1276 datasheet §7.2.2: >=100us LOW, >=5ms espera)
  digitalWrite(PIN_LORA_RST, LOW);
  delay(10);
  digitalWrite(PIN_LORA_RST, HIGH);
  delay(12);

  g_spi.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS);

  uint8_t ver = 0x00;
  for (int attempt = 0; attempt < 3; attempt++) {
    ver = readReg(REG_VERSION);
    if (ver == 0x12) break;
    delay(5);
  }

  portENTER_CRITICAL(&g_statMux);
  g_st.regVersion = ver;
  portEXIT_CRITICAL(&g_statMux);

  if (ver != 0x12) {
    Serial.printf("[LORA] SX1276 no detectado (RegVersion=0x%02X, esperado 0x12) -> solo ESP-NOW 2.4GHz\n",
                  ver);
    // 2 destellos ambar al arrancar para indicar modo solo ESP-NOW
    for (int i = 0; i < 2; i++) {
      setStatusLed(32, 16, 0); delay(90);
      setStatusLed(0, 0, 0);   delay(90);
    }
    return false;
  }

  // 1. Sleep -> habilitar modo LoRa (bit 7 solo editable en Sleep) -> Standby
  writeReg(REG_OP_MODE, MODE_SLEEP);
  delay(2);
  writeReg(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_SLEEP);
  delay(2);
  writeReg(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_STDBY);

  // 2. Frecuencia portadora (915.0 MHz -> FRF = 0xE4C000)
  uint64_t frf = ((uint64_t)LORA_FREQ_HZ << 19) / 32000000ULL;
  writeReg(REG_FRF_MSB, (uint8_t)(frf >> 16));
  writeReg(REG_FRF_MID, (uint8_t)(frf >> 8));
  writeReg(REG_FRF_LSB, (uint8_t)(frf));

  // 3. Base FIFO completa (256 B compartidos entre TX y RX en half-duplex)
  writeReg(REG_FIFO_TX_BASE_ADDR, 0x00);
  writeReg(REG_FIFO_RX_BASE_ADDR, 0x00);

  // 4. LNA maxima ganancia + boost HF (915 MHz) y AGC automatico
  writeReg(REG_LNA, 0x23);
  writeReg(REG_MODEM_CONFIG_3, 0x04);  // AgcAutoOn=1, LowDataRateOptimize=0 (SF7/BW125)

  // 5. Modulacion: BW=125kHz, CR=4/5, Explicit Header, SF7, CRC ON, Preamble=8
  writeReg(REG_MODEM_CONFIG_1, 0x72);
  writeReg(REG_MODEM_CONFIG_2, 0x74);
  writeReg(REG_PREAMBLE_MSB,   0x00);
  writeReg(REG_PREAMBLE_LSB,   0x08);
  writeReg(REG_SYNC_WORD,      LORA_SYNC_WORD);

  // 6. Potencia PA_BOOST +17 dBm con OCP 140 mA (sin picos extremos de +20 dBm)
  int pwr = constrain((int)LORA_TX_POWER_DBM, 2, 17);
  writeReg(REG_PA_DAC,    0x84);
  writeReg(REG_OCP,       0x31);  // OcpOn=1, OcpTrim=17 -> Imax = -30 + 10*17 = 140 mA
  writeReg(REG_PA_CONFIG, (uint8_t)(0x80 | 0x70 | (pwr - 2)));

  // 7. Habilitar IRQs y entrar en escucha continua (RX_CONT)
  writeReg(REG_IRQ_FLAGS_MASK, 0x00);
  enterRxContinuous();

  g_txHead = g_txTail = g_txCountQ = 0;
  g_txBusy = false;
  g_nextTxAllowMs = millis() + 100UL;

  portENTER_CRITICAL(&g_statMux);
  g_st.detected = true;
  portEXIT_CRITICAL(&g_statMux);

  Serial.printf("[LORA] SX1276 915MHz ACTIVO! RegVersion=0x%02X | %.1f MHz | SF7 BW125 | +%d dBm | Sync=0x%02X\n",
                ver, (float)LORA_FREQ_HZ / 1000000.0f, pwr, (unsigned)LORA_SYNC_WORD);

  // 3 destellos verdes al arrancar para confirmar visualmente LoRa OK (incluso en bateria!)
  for (int i = 0; i < 3; i++) {
    setStatusLed(0, 48, 0); delay(90);
    setStatusLed(0, 0, 0);  delay(80);
  }
  return true;
#else
  Serial.println("[LORA] Deshabilitado por configuracion -> solo ESP-NOW 2.4GHz");
  return false;
#endif
}

/* ------------------------------------------------------------------ */
bool loraIsReady() {
  return g_st.detected;
}

/* ------------------------------------------------------------------ */
bool loraEnqueueTx(const uint8_t *data, size_t len) {
#if ENABLE_LORA_HYBRID && defined(PIN_LORA_NSS)
  if (!g_st.detected || !data || len == 0 || len > 250) return false;
  if (g_txCountQ >= LORA_TX_QUEUE_SIZE) return false;

  LoraTxItem &slot = g_txQ[g_txTail];
  memcpy(slot.data, data, len);
  slot.len = (uint16_t)len;
  g_txTail = (g_txTail + 1) % LORA_TX_QUEUE_SIZE;
  g_txCountQ++;
  return true;
#else
  (void)data; (void)len;
  return false;
#endif
}

/* ------------------------------------------------------------------ */
void loraTick() {
  uint32_t now = millis();

#if ENABLE_LORA_HYBRID && defined(PIN_LORA_NSS)
  if (g_st.detected) {
    // 1. Verificar fin de transmision en curso (no bloqueante)
    if (g_txBusy) {
      bool dioHigh = (digitalRead(PIN_LORA_DIO0) == HIGH);
      bool timedOut = (now - g_txStartMs) >= LORA_TX_TIMEOUT_MS;
      if (dioHigh || timedOut || (now - g_lastIrqPollMs >= 20UL)) {
        g_lastIrqPollMs = now;
        uint8_t irq = readReg(REG_IRQ_FLAGS);
        if ((irq & IRQ_TX_DONE_MASK) || timedOut) {
          enterRxContinuous();
          g_txBusy = false;
          // Ventana breve de escucha (30..70 ms) antes del siguiente TX para evitar colisiones
          g_nextTxAllowMs = now + 30UL + (esp_random() % 40UL);
        }
      }
    } else {
      // 2. Verificar paquetes entrantes (DIO0=HIGH o sondeo cada 40 ms por seguridad)
      if (digitalRead(PIN_LORA_DIO0) == HIGH || (now - g_lastIrqPollMs >= 40UL)) {
        g_lastIrqPollMs = now;
        uint8_t irq = readReg(REG_IRQ_FLAGS);
        if (irq & IRQ_RX_DONE_MASK) {
          writeReg(REG_IRQ_FLAGS, 0xFF);
          if (irq & IRQ_PAYLOAD_CRC_ERROR) {
            portENTER_CRITICAL(&g_statMux);
            g_st.crcErrCount++;
            portEXIT_CRITICAL(&g_statMux);
          } else {
            uint8_t rxLen  = readReg(REG_RX_NB_BYTES);
            uint8_t rxAddr = readReg(REG_FIFO_RX_CURRENT_ADDR);
            if (rxLen >= 16 && rxLen <= 250) {
              uint8_t buf[250];
              writeReg(REG_FIFO_ADDR_PTR, rxAddr);
              readFifoBurst(buf, rxLen);

              int8_t  rawSnr  = (int8_t)readReg(REG_PKT_SNR_VALUE);
              int8_t  snrDb   = rawSnr / 4;
              uint8_t rawRssi = readReg(REG_PKT_RSSI_VALUE);
              // SX1276 §5.5.5 HF port (915 MHz): RSSI = -157 + raw (+ snr si snr < 0)
              int16_t rssiDbm = -157 + (int16_t)rawRssi + ((snrDb < 0) ? (int16_t)snrDb : 0);

              portENTER_CRITICAL(&g_statMux);
              g_st.rxCount++;
              g_st.lastRssi = rssiDbm;
              g_st.lastSnr  = snrDb;
              g_st.lastRxMs = now;
              portEXIT_CRITICAL(&g_statMux);

              g_ledRxUntilMs = now + 220UL;

              if (g_rxCb) {
                int8_t rssiClamped = (int8_t)constrain((int)rssiDbm, -126, -10);
                g_rxCb(LORA_SRC_MAC, buf, rxLen, rssiClamped);
              }
            }
          }
        }
      }

      // 3. Si hay paquetes pendientes en cola TX y paso la ventana de escucha, transmitir
      if (g_txCountQ > 0 && (int32_t)(now - g_nextTxAllowMs) >= 0) {
        LoraTxItem item = g_txQ[g_txHead];
        g_txHead = (g_txHead + 1) % LORA_TX_QUEUE_SIZE;
        g_txCountQ--;
        startTxPacket(item);
      }
    }
  }
#endif

  // 4. Actualizar LED RGB integrado (solo envia RMT cuando cambia el color)
  updateStatusLed(now);
}

/* ------------------------------------------------------------------ */
void loraGetStatus(LoraStatus &out) {
  portENTER_CRITICAL(&g_statMux);
  out = g_st;
  portEXIT_CRITICAL(&g_statMux);
}
