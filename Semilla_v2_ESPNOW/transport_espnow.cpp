/* =====================================================================
 *  transport_espnow.cpp  —  Backend ESP-NOW para ESP32-S3 / ESP32
 *
 *  Disenado para coexistir limpiamente con SoftAP (Capa Fog):
 *    - Usa WIFI_AP_STA con canal fijo compartido (MESH_WIFI_CHANNEL)
 *    - Desactiva ahorro energetico Wi-Fi (WIFI_PS_NONE) para no perder
 *      tramas broadcast mientras el servidor web atiende clientes
 *    - Compatible con arduino-esp32 v2.x, v3.0..3.2 y v3.3+ (IDF 5.5+)
 *    - Captura RSSI real en dBm de cada trama recibida
 * ===================================================================== */
#include "config.h"
#include "transport.h"
#include "transport_lora.h"

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>

static const uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static TransportRxCallback g_rxCb     = nullptr;
static TransportTxCallback g_txCb     = nullptr;
static uint8_t             g_channel  = MESH_WIFI_CHANNEL;
static bool                g_ready    = false;

/* --- Callback RX compatible con ESP-IDF 4.x (v2) y 5.x (v3.x) -------- */
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void onEspNowRecv(const esp_now_recv_info_t *info,
                         const uint8_t *data, int len) {
  if (!g_rxCb || !info || !data || len <= 0) return;
  int8_t rssi = (info->rx_ctrl) ? (int8_t)info->rx_ctrl->rssi : -127;
  g_rxCb(info->src_addr, data, (size_t)len, rssi);
}
#else
static void onEspNowRecv(const uint8_t *mac, const uint8_t *data, int len) {
  if (!g_rxCb || !mac || !data || len <= 0) return;
  g_rxCb(mac, data, (size_t)len, -70);
}
#endif

/* --- Callback TX compatible con IDF <= 5.4 y IDF >= 5.5 (v3.3+) ------ */
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
static void onEspNowSent(const wifi_tx_info_t *tx_info,
                         esp_now_send_status_t status) {
  (void)tx_info;
  if (g_txCb) g_txCb(status == ESP_NOW_SEND_SUCCESS);
}
#else
static void onEspNowSent(const uint8_t *mac, esp_now_send_status_t status) {
  (void)mac;
  if (g_txCb) g_txCb(status == ESP_NOW_SEND_SUCCESS);
}
#endif

/* ------------------------------------------------------------------ */
bool transportBegin(uint8_t channel,
                    TransportRxCallback rxCb,
                    TransportTxCallback txCb) {
  g_rxCb    = rxCb;
  g_txCb    = txCb;
  g_channel = channel;

  // WIFI_AP_STA permite SoftAP (respaldo Safari iOS) + ESP-NOW simultaneos.
  // IMPORTANTE: cuando BLE esta activo, ESP-IDF exige WIFI_PS_MIN_MODEM
  // para que el coex manager reparta la antena 2.4GHz entre Wi-Fi y BLE.
  WiFi.mode(WIFI_AP_STA);
#if ENABLE_BLE_BRIDGE
  esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
#else
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
#endif

  // Fijar canal primario antes de inicializar ESP-NOW
  esp_wifi_set_channel(g_channel, WIFI_SECOND_CHAN_NONE);

  // Maxima potencia TX para mejor alcance y penetracion de paredes
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  if (esp_now_init() != ESP_OK) {
    Serial.println("[RADIO] ERROR: esp_now_init() fallo");
    return false;
  }

  esp_now_register_recv_cb(onEspNowRecv);
  esp_now_register_send_cb(onEspNowSent);

  // Registrar peer de broadcast (sin cifrado para permitir malla abierta)
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST_MAC, 6);
  peer.channel = g_channel;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_is_peer_exist(BROADCAST_MAC)) {
    esp_now_del_peer(BROADCAST_MAC);
  }
  esp_err_t err = esp_now_add_peer(&peer);
  if (err != ESP_OK) {
    Serial.printf("[RADIO] ERROR: esp_now_add_peer fallo (%d)\n", (int)err);
    return false;
  }

  // En IDF 5.2+ podemos configurar tasa robusta (1 Mbps largo alcance 802.11b)
  // solo para el peer broadcast sin afectar la velocidad ni compatibilidad del SoftAP.
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 2, 0)
  esp_now_rate_config_t rateCfg = {};
  rateCfg.phymode = WIFI_PHY_MODE_11B;
  rateCfg.rate    = WIFI_PHY_RATE_1M_L;
  rateCfg.ersu    = false;
  rateCfg.dcm     = false;
  esp_now_set_peer_rate_config(BROADCAST_MAC, &rateCfg);
#endif

  g_ready = true;
  uint8_t mac[6];
  transportGetMac(mac);
  Serial.printf("[RADIO] ESP-NOW listo | Canal=%u | MAC=%02X:%02X:%02X:%02X:%02X:%02X\n",
                g_channel, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  // Auto-detectar radio LoRa SX1276 915 MHz en FSPI (GPIO 9..14) para modo hibrido
  loraBegin(g_rxCb);
  return true;
}

/* ------------------------------------------------------------------ */
bool transportBroadcast(const uint8_t *data, size_t len) {
  if (!g_ready || !data || len == 0 || len > 250) return false;
  esp_err_t err = esp_now_send(BROADCAST_MAC, data, len);
  bool loraOk = loraIsReady() ? loraEnqueueTx(data, len) : false;
  return (err == ESP_OK) || loraOk;
}

/* ------------------------------------------------------------------ */
void transportTick() {
  loraTick();
}

void transportGetLoraStatus(LoraStatus &out) {
  loraGetStatus(out);
}

/* ------------------------------------------------------------------ */
void transportGetMac(uint8_t outMac[6]) {
  esp_wifi_get_mac(WIFI_IF_STA, outMac);
}

const char *transportName() {
  return loraIsReady() ? "ESP-NOW + LoRa 915MHz" : "ESP-NOW 2.4G";
}
uint8_t     transportChannel() { return g_channel; }
