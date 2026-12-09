/* =====================================================================
 *  ble_bridge.cpp  —  Servidor GATT BLE (Coexistencia con Wi-Fi/ESP-NOW)
 * ===================================================================== */
#include "config.h"
#include "ble_bridge.h"

#if ENABLE_BLE_BRIDGE

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#define SEMILLA_BLE_SVC_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define SEMILLA_BLE_RX_UUID  "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define SEMILLA_BLE_TX_UUID  "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

#define BLE_CHUNK_BYTES      180
#define BLE_MAX_REQ_LEN      384

typedef struct {
  char line[BLE_MAX_REQ_LEN];
} BleReqItem;

static BLEServer         *g_server    = nullptr;
static BLECharacteristic *g_txChar    = nullptr;
static BleRpcHandler      g_handler   = nullptr;
static QueueHandle_t      g_qBleReq   = nullptr;
static volatile bool      g_connected = false;
static volatile bool      g_needAdv   = false;
static String             g_rxAccum   = "";

class SemillaServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    (void)pServer;
    g_connected = true;
    g_rxAccum   = "";
    Serial.println("[BLE] Cliente conectado (sin cambiar Wi-Fi!)");
  }
  void onDisconnect(BLEServer *pServer) override {
    (void)pServer;
    g_connected = false;
    g_rxAccum   = "";
    g_needAdv   = true;
    Serial.println("[BLE] Cliente desconectado -> reanudando publicidad");
  }
};

class SemillaRxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) override {
    // getData() + getLength() funciona igual en arduino-esp32 v2.x y v3.x
    size_t len = pChar->getLength();
    const uint8_t *raw = pChar->getData();
    if (!raw || len == 0) return;

    for (size_t i = 0; i < len; i++) {
      char c = (char)raw[i];
      if (c == '\r') continue;
      if (c == '\n') {
        if (g_rxAccum.length() > 0 && g_qBleReq) {
          BleReqItem item;
          strncpy(item.line, g_rxAccum.c_str(), BLE_MAX_REQ_LEN - 1);
          item.line[BLE_MAX_REQ_LEN - 1] = '\0';
          xQueueSend(g_qBleReq, &item, 0);
        }
        g_rxAccum = "";
      } else if (g_rxAccum.length() < BLE_MAX_REQ_LEN - 2) {
        g_rxAccum += c;
      }
    }
  }
};

static void sendChunkedNotify(const String &payload) {
  if (!g_connected || !g_txChar) return;
  size_t total = payload.length();
  size_t off = 0;
  while (off < total && g_connected) {
    size_t n = total - off;
    if (n > BLE_CHUNK_BYTES) n = BLE_CHUNK_BYTES;
    g_txChar->setValue((uint8_t *)(payload.c_str() + off), n);
    g_txChar->notify();
    off += n;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void bleBridgeBegin(const char *deviceName, BleRpcHandler handler) {
  g_handler = handler;
  if (!g_qBleReq) g_qBleReq = xQueueCreate(6, sizeof(BleReqItem));

  BLEDevice::init(deviceName);
  BLEDevice::setMTU(512);

  g_server = BLEDevice::createServer();
  g_server->setCallbacks(new SemillaServerCallbacks());

  BLEService *svc = g_server->createService(SEMILLA_BLE_SVC_UUID);

  g_txChar = svc->createCharacteristic(
      SEMILLA_BLE_TX_UUID,
      BLECharacteristic::PROPERTY_NOTIFY);
  g_txChar->addDescriptor(new BLE2902());

  BLECharacteristic *rxChar = svc->createCharacteristic(
      SEMILLA_BLE_RX_UUID,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rxChar->setCallbacks(new SemillaRxCallbacks());

  svc->start();

  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(SEMILLA_BLE_SVC_UUID);
  adv->setScanResponse(true);
  adv->setMinPreferred(0x06);  // mejora latencia en iPhone / iOS
  adv->setMinPreferred(0x12);
  BLEDevice::startAdvertising();

  Serial.printf("[BLE] Servidor GATT \"%s\" activo (UUID %s)\n",
                deviceName, SEMILLA_BLE_SVC_UUID);
}

void bleBridgeHandle() {
  if (g_needAdv) {
    g_needAdv = false;
    vTaskDelay(pdMS_TO_TICKS(120));
    BLEDevice::startAdvertising();
  }

  BleReqItem item;
  if (g_qBleReq && xQueueReceive(g_qBleReq, &item, 0) == pdTRUE) {
    String line(item.line);
    // Formato: REQ|<reqId>|<path>|<token>|<body...>
    if (!line.startsWith("REQ|") || !g_handler) return;

    int p1 = line.indexOf('|', 4);
    int p2 = (p1 > 0) ? line.indexOf('|', p1 + 1) : -1;
    int p3 = (p2 > 0) ? line.indexOf('|', p2 + 1) : -1;
    if (p1 < 0 || p2 < 0 || p3 < 0) return;

    String reqId = line.substring(4, p1);
    String path  = line.substring(p1 + 1, p2);
    String tok   = line.substring(p2 + 1, p3);
    String body  = line.substring(p3 + 1);

    int code = 200;
    String jsonResp = g_handler(path, tok, body, code);

    String out;
    out.reserve(jsonResp.length() + 24);
    out += "RES|";
    out += reqId;
    out += "|";
    out += String(code);
    out += "|";
    out += jsonResp;
    out += "\n";

    sendChunkedNotify(out);
  }
}

bool bleBridgeConnected() { return g_connected; }

#else

void bleBridgeBegin(const char *deviceName, BleRpcHandler handler) {
  (void)deviceName; (void)handler;
}
void bleBridgeHandle() {}
bool bleBridgeConnected() { return false; }

#endif
