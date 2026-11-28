/* =====================================================================
 *  Semilla_FaseI.ino
 *  Red de Micro-Nodos para Monitoreo Ambiental y Comunicacion de Emergencia
 *  Fase I — Universidad Rafael Landivar — CONESCAPAN 2026
 * ---------------------------------------------------------------------
 *  ARQUITECTURA FreeRTOS DE DOBLE NUCLEO
 *
 *  El paper sostiene que el problema del "codigo bloqueante" se resuelve
 *  separando adquisicion y comunicaciones en nucleos distintos. Aqui esta
 *  implementado literalmente:
 *
 *    CORE 1  ->  TaskSensors   Lectura de sensores. BLOQUEA ~0.5 s
 *                              haciendo el muestreo RMS de 60 Hz.
 *
 *    CORE 0  ->  TaskNetwork   mesh.update() cada 20 ms. Si esto se
 *                              retrasa, la malla pierde paquetes.
 *                TaskWeb       Servidor HTTP de la capa Fog.
 *
 *  Las tareas se comunican por una cola de FreeRTOS, no por variables
 *  globales, para evitar condiciones de carrera entre nucleos.
 *
 *  Si todo corriera en un solo loop(), el muestreo AC dejaria la radio
 *  sorda medio segundo en cada ciclo. Ese es el argumento del paper y
 *  se puede demostrar experimentalmente comentando el anclaje de nucleo.
 * ===================================================================== */

#include "config.h"
#include "packet.h"
#include "sensors.h"
#include "mesh_net.h"
#include "storage.h"
#include "web_ui.h"
#include "chat.h"

static QueueHandle_t   qTelemetry;   // TaskSensors -> TaskNetwork
static QueueHandle_t   qMensajes;    // TaskWeb     -> TaskNetwork
static SemaphoreHandle_t muxRadio;   // protege el acceso SPI al nRF24
static uint16_t        seqCounter = 0;

/* =====================================================================
 *  TAREA DE SENSORES  —  Core 1
 * ===================================================================== */
void TaskSensors(void *pv) {
  SemillaPacket pkt;
  TickType_t lastWake = xTaskGetTickCount();

  for (;;) {
    memset(&pkt, 0, sizeof(pkt));
    pkt.uptime_s = millis() / 1000UL;
    pkt.seq      = seqCounter++;

    uint32_t t0 = millis();
    sensorsRead(pkt);                       // <- aqui se bloquea
    uint32_t dt = millis() - t0;

    Serial.printf("[SENS] seq=%u  T=%.2fC  HR=%.1f%%  MQ=%umV  "
                  "Vrms=%.1f  Irms=%.3f  bat=%umV  (%lu ms)\n",
                  pkt.seq, pkt.temp_c100 / 100.0f,
                  pkt.hum_x100 / 100.0f, pkt.mq135_raw,
                  pkt.vrms_x10 / 10.0f, pkt.irms_x100 / 100.0f,
                  (unsigned)pkt.vbat_x50 * 50,
                  (unsigned long)dt);

    webSetLocal(pkt);
    storageLogCsv(pkt);

    // Encolar sin bloquear: si la cola esta llena, se descarta
    if (xQueueSend(qTelemetry, &pkt, 0) != pdTRUE) {
      Serial.println("[SENS] Cola llena, paquete descartado");
    }

    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
  }
}

/* =====================================================================
 *  TAREA DE RED  —  Core 0
 *
 *  Tres responsabilidades:
 *    1. Mantener viva la malla (mesh.update muy frecuente)
 *    2. Transmitir telemetria nueva; si falla, guardarla en flash
 *    3. Drenar el buffer cuando la malla vuelve  (store-and-forward)
 * ===================================================================== */
void TaskNetwork(void *pv) {
  SemillaPacket pkt;
  uint32_t lastFlush  = 0;
  uint32_t nextStatus = 0;
  uint32_t nextRadio  = 0;

  /* --- Estado del relevo de chat (solo maestro) ---
   * El maestro reenvia cada mensaje a un nodo por iteracion, en vez
   * de recorrer la tabla entera dentro del mutex. Meter delays con
   * el mutex tomado deja meshUpdate() sin correr y tumba la malla:
   * es la misma falla que costo horas con el buffer.              */
  MsgPacket relayMsg;
  bool      relayOn  = false;
  uint8_t   relayIdx = 0;
  uint8_t   relayTry = 0;

  for (;;) {
    /* --- 1. Mantenimiento de la malla --- */
    if (xSemaphoreTake(muxRadio, pdMS_TO_TICKS(50)) == pdTRUE) {
      meshUpdate();
      meshDhcpReport();          // diagnostico: tabla de direcciones

      /* --- Recepcion: la hacen TODOS los nodos ---
       * La telemetria solo interesa al maestro, pero los mensajes de
       * chat los debe recibir cualquier semilla. Por eso el bucle ya
       * no vive dentro de un #if.                                   */
      SemillaPacket rx;
      MsgPacket     rxMsg;
      uint8_t       guard = 0;
      RxKind        kind;

      while ((kind = meshReceiveAny(rx, rxMsg)) != RX_NADA && ++guard < 8) {

        if (kind == RX_TELEMETRIA) {
#if NODE_ID == 0
          Serial.printf("[GW] N%u seq=%u T=%.2fC PM2.5=%u Vrms=%.1f %s\n",
                        rx.nodeId, rx.seq, rx.temp_c100 / 100.0f,
                        rx.pm25, rx.vrms_x10 / 10.0f,
                        (rx.flags & FLAG_REPLAYED) ? "[diferido]" : "");
          webSetRemote(rx);
          storageLogCsv(rx);
#endif
        }

        else if (kind == RX_MENSAJE) {
          if (chatAdd(rxMsg)) {
#if NODE_ID == 0
            /* Se marca para relevo; el envio real ocurre mas abajo,
               fuera del mutex y a razon de un nodo por iteracion. */
            relayMsg = rxMsg;
            relayOn  = true;
            relayIdx = 0;
            relayTry = 0;
#endif
          }
        }
      }
      xSemaphoreGive(muxRadio);
    }

    /* --- 2. Transmitir lo nuevo --- */
    if (xQueueReceive(qTelemetry, &pkt, 0) == pdTRUE) {
      bool sent = false;
      if (xSemaphoreTake(muxRadio, pdMS_TO_TICKS(200)) == pdTRUE) {
        sent = meshSend(pkt);
        xSemaphoreGive(muxRadio);
      }
      if (!sent) {
        storageBuffer(pkt);
        meshStats().buffered++;
        Serial.printf("[NET] Sin malla -> almacenado (%u pendientes)\n",
                      storagePending());
      }
    }

    /* --- 3. Drenar el buffer al reconectar --- */
    if (meshConnected() && storagePending() > 0 &&
        millis() - lastFlush > 500) {
      lastFlush = millis();

      for (uint8_t i = 0; i < FLUSH_BATCH; i++) {
        SemillaPacket old;
        if (!storagePop(old)) break;

        bool ok = false;
        if (xSemaphoreTake(muxRadio, pdMS_TO_TICKS(200)) == pdTRUE) {
          ok = meshSend(old);
          xSemaphoreGive(muxRadio);
        }
        if (!ok) { storageBuffer(old); break; }   // devolver y reintentar luego

        meshStats().replayed++;
        vTaskDelay(pdMS_TO_TICKS(20));
      }
      Serial.printf("[NET] Reenvio diferido, quedan %u\n", storagePending());
    }

    /* --- 3b. Enviar mensajes propios del chat --------------------
     * La pagina web encola aqui; el envio real ocurre en esta tarea
     * para que solo un hilo toque la radio.                        */
    {
      MsgPacket out;
      if (xQueueReceive(qMensajes, &out, 0) == pdTRUE) {
#if NODE_ID == 0
        /* El maestro no envia aqui: marca el mensaje para difundirlo
           nodo por nodo en el bloque de relevo.                    */
        relayMsg = out;
        relayOn  = true;
        relayIdx = 0;
        relayTry = 0;
        Serial.printf("[CHAT] difundiendo propio #%u a %u nodos\n",
                      out.msgId, meshNodeCount());
#else
        bool ok = false;
        if (xSemaphoreTake(muxRadio, pdMS_TO_TICKS(300)) == pdTRUE) {
          ok = meshSendMessage(out);      // la semilla envia al maestro
          xSemaphoreGive(muxRadio);
        }
        Serial.printf("[CHAT] envio propio #%u: %s\n",
                      out.msgId, ok ? "OK" : "FALLO");
#endif
      }
    }

    /* --- 3c. Relevo del chat: UN destino por iteracion ------------
     * Con PDR de 60-75% un solo intento pierde uno de cada tres
     * mensajes, asi que se reintenta hasta 3 veces por nodo. Y como
     * cada iteracion vuelve a llamar meshUpdate(), la malla nunca
     * queda desatendida.                                          */
#if NODE_ID == 0
    if (relayOn) {
      if (relayIdx >= meshNodeCount()) {
        relayOn = false;
      } else {
        uint8_t destino = meshNodeIdAt(relayIdx);
        bool salta = (destino == 0 || destino == relayMsg.from);
        bool ok    = false;

        if (!salta && xSemaphoreTake(muxRadio, pdMS_TO_TICKS(200)) == pdTRUE) {
          ok = meshSendMessageTo(relayMsg, destino);
          xSemaphoreGive(muxRadio);
        }

        if (salta || ok || ++relayTry >= 3) {
          relayIdx++;
          relayTry = 0;
        }
      }
    }
#endif

    /* --- 4. Verificacion periodica de la radio ------------------
     * Detecta si el chip se reinicio solo y volvio al canal 255.
     * Es una falla silenciosa: todo parece normal pero el nodo
     * quedo en otra frecuencia y nunca vuelve a escuchar.        */
    if (millis() >= nextRadio) {
      nextRadio = millis() + RADIO_CHECK_MS;
      if (xSemaphoreTake(muxRadio, pdMS_TO_TICKS(100)) == pdTRUE) {
        meshRadioReport();
        xSemaphoreGive(muxRadio);
      }
    }

    /* --- 5. Reporte de estado ----------------------------------- */
    if (millis() >= nextStatus) {
      nextStatus = millis() + STATUS_PERIOD_MS;
      LinkStats &s = meshStats();
      float pdr = (s.txAttempts > 0)
                  ? (100.0f * s.txSuccess / s.txAttempts) : 0.0f;
      Serial.printf("[STAT] malla=%-2s addr=0%-5o PDR=%5.1f%%  txOK=%lu "
                    "txFail=%lu  ARC=%u  pend=%u  heap=%u\n",
                    s.meshConnected ? "SI" : "NO",
                    meshAddress(), pdr,
                    (unsigned long)s.txSuccess,
                    (unsigned long)s.txFailed,
                    s.lastARC, storagePending(),
                    (unsigned)ESP.getFreeHeap());
    }

    vTaskDelay(pdMS_TO_TICKS(MESH_UPDATE_MS));
  }
}

/* =====================================================================
 *  TAREA WEB  —  Core 0
 * ===================================================================== */
void TaskWeb(void *pv) {
  for (;;) {
    webHandle();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

/* =====================================================================
 *  SETUP
 * ===================================================================== */
void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n=============================================");
  Serial.println(" SEMILLA — Fase I");
  Serial.printf(" Nodo: %s (ID %u)\n", NODE_NAME, NODE_ID);
  Serial.printf(" Payload: %u bytes\n", sizeof(SemillaPacket));
#if NODE_ID == 0
  Serial.println(" Rol: MAESTRO / GATEWAY");
#else
  Serial.println(" Rol: SEMILLA");
#endif
  Serial.printf(" Canal: %u   Buffer max: %u paquetes\n",
                NRF_CHANNEL, MAX_BUFFERED_PKTS);
  Serial.println("=============================================\n");

  storageBegin();
  sensorsBegin();

  muxRadio   = xSemaphoreCreateMutex();
  qTelemetry = xQueueCreate(8, sizeof(SemillaPacket));
  qMensajes  = xQueueCreate(4, sizeof(MsgPacket));
  chatBegin();

  if (!meshBegin()) {
    Serial.println("[FATAL] Radio no inicializada. Se reinicia en 10 s.");
    delay(10000);
    ESP.restart();
  }

  webBegin();
  webSetMsgQueue(qMensajes);   // la pagina encola, la red transmite

  /* --- Anclaje explicito de tareas a cada nucleo --- */
  xTaskCreatePinnedToCore(TaskSensors, "sensors", 8192, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(TaskNetwork, "network", 8192, NULL, 3, NULL, 0);
  xTaskCreatePinnedToCore(TaskWeb,     "web",     8192, NULL, 1, NULL, 0);

  Serial.println("[SYS] Tareas activas. Core1=sensores  Core0=red+web\n");
}

/* El loop de Arduino queda vacio a proposito: todo el trabajo vive en
   tareas de FreeRTOS con prioridad y nucleo asignados explicitamente. */
void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
