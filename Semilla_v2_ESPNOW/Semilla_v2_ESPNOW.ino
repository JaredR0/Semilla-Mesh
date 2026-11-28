/* =====================================================================
 *  Semilla_v2_ESPNOW.ino — Firmware v2.1 (API Pura + Admin Remoto + I2C PnP)
 *  Red Ciberfisica Descentralizada de Micro-Nodos — Semilla
 *  Universidad Rafael Landivar — Evolucion Post-CONESCAPAN 2026
 * ---------------------------------------------------------------------
 *  ARQUITECTURA:
 *    - Radio: ESP-NOW nativo (0 cables SPI, RSSI real dBm), capa modular
 *      transport.h lista para migrar a LoRa SX1262 en la siguiente fase.
 *    - Malla Peer-to-Peer QoS (sin maestro unico): todos ven a todos.
 *    - Modo Administrador Remoto sobre la malla (QOS_CRITICAL + ACK):
 *      desde la App en un solo nodo puedes asignar IDs, nombres, permisos
 *      (RX/TX/Solo lectura/Repetidor/Telemetria) y horarios a TODA la red.
 *    - Sin HTML embebido: el ESP32 sirve una API REST JSON rapida con
 *      autenticacion (Admin / Usuario) para la App externa (Semilla_App).
 *    - Plug-and-Play I2C implementado en i2c_plugplay.cpp y desactivado
 *      por defecto (ENABLE_I2C_PLUGPLAY = 0) para pruebas puras de red.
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

static QueueHandle_t qTelemetry = nullptr;

/* =====================================================================
 *  CORE 1 — TAREA DE SENSORES + RE-ESCANEO I2C PLUG-AND-PLAY
 * ===================================================================== */
void TaskSensors(void *pv) {
  (void)pv;
  uint32_t lastSample = 0;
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
 *  CORE 0 — TAREA DE RED (Malla Descentralizada + QoS + Admin Remoto)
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

      Serial.printf("[STAT] N#%u | Vecinos=%u Total=%u | RSSI=%ddBm | "
                    "PDR=%.1f%% | QoS(C:%lu H:%lu N:%lu) | Relay=%lu | "
                    "ACK(%lu/%lu) | Heap=%u\n",
                    meshMyId(), st.directNeighbors, st.totalNodes,
                    (int)st.avgRssi, pdr,
                    (unsigned long)st.txByQos[QOS_CRITICAL],
                    (unsigned long)st.txByQos[QOS_HIGH],
                    (unsigned long)st.txByQos[QOS_NORMAL],
                    (unsigned long)st.relayed,
                    (unsigned long)st.acksReceived,
                    (unsigned long)st.acksSent,
                    (unsigned)ESP.getFreeHeap());
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

/* =====================================================================
 *  CORE 0 — TAREA API REST (Capa Fog para Semilla_App)
 * ===================================================================== */
void TaskWeb(void *pv) {
  (void)pv;
  for (;;) {
    webHandle();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

/* =====================================================================
 *  SETUP
 * ===================================================================== */
void setup() {
  Serial.begin(115200);
  delay(1200);

  Serial.println("\n=======================================================");
  Serial.println("  SEMILLA v2.1 — ESP-NOW QoS Mesh + API + Admin Remoto");
  Serial.printf("  Placa: %s | Canal: %u | Max TTL: %u | I2C-PnP: %s\n",
                BOARD_NAME, MESH_WIFI_CHANNEL, MESH_MAX_TTL,
                ENABLE_I2C_PLUGPLAY ? "ON" : "OFF (solo red)");
  Serial.println("=======================================================");

  storageBegin();
  sensorsBegin();
  chatBegin();

  // Identidad (NVS o auto-MAC) -> SoftAP en canal fijo -> ESP-NOW mismo canal
  meshInitIdentity();
  webBegin();

  if (!meshBegin()) {
    Serial.println("[FATAL] No se pudo iniciar ESP-NOW. Reiniciando en 5 s...");
    delay(5000);
    ESP.restart();
  }

  qTelemetry = xQueueCreate(1, sizeof(TelemetryPayload));

  xTaskCreatePinnedToCore(TaskSensors, "sensors", 6144, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(TaskNetwork, "network", 8192, NULL, 3, NULL, 0);
  xTaskCreatePinnedToCore(TaskWeb,     "api",     8192, NULL, 1, NULL, 0);

  Serial.println("[SYS] Listo. Conecta Semilla_App al Wi-Fi del nodo.\n");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
