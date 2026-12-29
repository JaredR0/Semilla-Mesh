/* =====================================================================
 *  Semilla_v2_ESPNOW.ino — Firmware v3.3
 *  ESP-NOW QoS + AES-256-GCM + Bluetooth BLE + MicroSD Hub + Cuentas/DM
 *  Universidad Rafael Landivar — Evolucion Post-CONESCAPAN 2026
 * ---------------------------------------------------------------------
 *  ORDEN CRITICO DE COEXISTENCIA EN ESP32-S3:
 *    1. Wi-Fi SoftAP (canal fijo MESH_WIFI_CHANNEL)
 *    2. ESP-NOW (mismo canal, WIFI_PS_MIN_MODEM)
 *    3. Bluetooth BLE GATT Server ("Semilla-<ID>", sin cambiar Wi-Fi!)
 * ===================================================================== */

#include "config.h"
#include "packet.h"
#include "transport.h"
#include "storage.h"
#include "i2c_plugplay.h"
#include "sensors.h"
#include "chat.h"
#include "mesh_net.h"
#include "web_ui.h"
#include "ble_bridge.h"

static QueueHandle_t qTelemetry = nullptr;

/* =====================================================================
 *  CORE 1 — TAREA DE SENSORES + RE-ESCANEO I2C PLUG-AND-PLAY
 * ===================================================================== */
void TaskSensors(void *pv) {
  (void)pv;
  uint32_t lastSample  = 0;
  uint32_t lastI2cScan = 0;

  vTaskDelay(pdMS_TO_TICKS(1500));

  for (;;) {
    sensorsPollFast();

    uint32_t now = millis();
#if ENABLE_I2C_PLUGPLAY
    if (now - lastI2cScan >= I2C_RESCAN_PERIOD_MS) {
      lastI2cScan = now;
      i2cPlugPlayScan();
    }
#else
    (void)lastI2cScan;
#endif

    if (lastSample == 0 || (now - lastSample) >= TELEMETRY_PERIOD_MS) {
      lastSample = now;
      TelemetryPayload tel;
      sensorsRead(tel, meshMyId());
      if (qTelemetry) xQueueOverwrite(qTelemetry, &tel);
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

/* =====================================================================
 *  CORE 0 — TAREA DE RED (Malla Descentralizada + QoS + Sync SD)
 * ===================================================================== */
void TaskNetwork(void *pv) {
  (void)pv;
  TelemetryPayload tel;
  uint32_t nextStatus = millis() + STATUS_PERIOD_MS;

  for (;;) {
    meshTick();

    if (qTelemetry && xQueueReceive(qTelemetry, &tel, 0) == pdTRUE) {
      meshPublishTelemetry(tel);
    }

    if (millis() >= nextStatus) {
      nextStatus = millis() + STATUS_PERIOD_MS;
      MeshStats st;
      meshGetStats(st);
      uint32_t tot = st.txOk + st.txFail;
      float pdr = tot ? (100.0f * st.txOk / tot) : 100.0f;

      LoraStatus ls;
      transportGetLoraStatus(ls);
      if (ls.detected) {
        Serial.printf("[STAT] N#%u | Vec=%u Tot=%u | RSSI=%ddBm | PDR=%.1f%% | "
                      "LoRa=OK(tx=%lu rx=%lu %ddBm) | BLE=%s | SD=%s | Usr=%u Msg=%u | Heap=%u\n",
                      meshMyId(), st.directNeighbors, st.totalNodes,
                      (int)st.avgRssi, pdr,
                      (unsigned long)ls.txCount, (unsigned long)ls.rxCount, (int)ls.lastRssi,
                      bleBridgeConnected() ? "CONN" : "ADV",
                      storageHasSd() ? "HUB-32G" : "NO",
                      storageUserCount(), storageSavedMsgCount(),
                      (unsigned)ESP.getFreeHeap());
      } else {
        Serial.printf("[STAT] N#%u | Vec=%u Tot=%u | RSSI=%ddBm | PDR=%.1f%% | "
                      "LoRa=NO | BLE=%s | SD=%s | Usr=%u Msg=%u | Heap=%u\n",
                      meshMyId(), st.directNeighbors, st.totalNodes,
                      (int)st.avgRssi, pdr,
                      bleBridgeConnected() ? "CONN" : "ADV",
                      storageHasSd() ? "HUB-32G" : "NO",
                      storageUserCount(), storageSavedMsgCount(),
                      (unsigned)ESP.getFreeHeap());
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

/* =====================================================================
 *  CORE 0 — TAREA API (HTTP Wi-Fi + Puente Bluetooth BLE)
 * ===================================================================== */
void TaskWeb(void *pv) {
  (void)pv;
  for (;;) {
    webHandle();
    bleBridgeHandle();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

/* =====================================================================
 *  SETUP
 * ===================================================================== */
void setup() {
  Serial.begin(115200);
  delay(1200);

  Serial.println("\n=============================================================");
  Serial.println("  SEMILLA v3.3 — ESP-NOW QoS + AES-256-GCM + BLE + MicroSD Hub");
  Serial.printf("  Placa: %s | Canal: %u | BLE: %s | I2C-PnP: %s\n",
                BOARD_NAME, MESH_WIFI_CHANNEL,
                ENABLE_BLE_BRIDGE ? "ON" : "OFF",
                ENABLE_I2C_PLUGPLAY ? "ON" : "OFF");
  Serial.println("=============================================================");

  storageBegin();
  sensorsBegin();
  chatBegin();

  // 1. Identidad + SoftAP Wi-Fi (canal fijo)
  meshInitIdentity();
  webBegin();

  // 2. ESP-NOW (sobre el mismo canal)
  if (!meshBegin()) {
    Serial.println("[FATAL] No se pudo iniciar ESP-NOW. Reiniciando en 5 s...");
    delay(5000);
    ESP.restart();
  }

  // 3. Bluetooth BLE (SIEMPRE despues de Wi-Fi y ESP-NOW para coexistencia limpia!)
  String bleName = String(AP_SSID_PREFIX) + String(meshMyId());
  bleBridgeBegin(bleName.c_str(), webBleRpcDispatch);

  qTelemetry = xQueueCreate(1, sizeof(TelemetryPayload));

  xTaskCreatePinnedToCore(TaskSensors, "sensors", 6144, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(TaskNetwork, "network", 8192, NULL, 3, NULL, 0);
  xTaskCreatePinnedToCore(TaskWeb,     "api_ble", 10240, NULL, 1, NULL, 0);

  Serial.println("[SYS] Listo! Conecta por Bluetooth BLE o Wi-Fi Semilla-X.\n");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
