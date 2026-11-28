/* =====================================================================
 *  mesh_net.cpp  —  Capa de malla nRF24L01+
 *
 *  Se usa RF24Mesh sobre RF24Network sobre RF24:
 *    - RF24        : driver del transceptor
 *    - RF24Network : enrutamiento en arbol, multi-salto
 *    - RF24Mesh    : asignacion dinamica de direcciones (DHCP)
 *
 *  El nodo con NODE_ID 0 es el maestro: reparte direcciones y recibe
 *  toda la telemetria. Los demas se asocian solos y pueden actuar como
 *  repetidores del trafico de otros, que es justo lo que demuestra N5.
 * ---------------------------------------------------------------------
 *  COMO LEER EL DIAGNOSTICO
 *
 *  El enlace se establece en tres pasos. Cada uno tiene su marca en el
 *  serial, y saber cual falta localiza el problema:
 *
 *    1. El nodo pide direccion       -> [MESH] SOLICITANDO DIRECCION
 *    2. El maestro la asigna         -> [DHCP] +ALTA  ID=n -> addr
 *    3. El nodo recibe la respuesta  -> [MESH] DIRECCION OBTENIDA
 *
 *  Si aparece 1 pero no 2  -> la peticion no llega al maestro.
 *                             Problema de RF: canal, alcance, potencia.
 *  Si aparecen 1 y 2 pero no 3 -> el maestro responde y la respuesta se
 *                             pierde de vuelta. Problema de recepcion en
 *                             el nodo: alimentacion durante TX, o la
 *                             radio se resetea sola.
 *  Si aparecen los tres y luego se cae -> el enlace se establece pero
 *                             algo lo interrumpe despues. Mirar [STAT]
 *                             y el contador de pendientes.
 * ===================================================================== */
#include "config.h"
#include "mesh_net.h"

#include <SPI.h>
#include <RF24.h>
#include <RF24Network.h>
#include <RF24Mesh.h>

/* El ESP32 clasico nombra sus buses HSPI y VSPI; el S3 usa FSPI.
   Se elige el correcto para que el remapeo de pines funcione en ambos. */
#if CONFIG_IDF_TARGET_ESP32
  static SPIClass  spiRadio(VSPI);
#else
  static SPIClass  spiRadio(FSPI);
#endif

static RF24        radio(PIN_NRF_CE, PIN_NRF_CSN);
static RF24Network network(radio);
static RF24Mesh    mesh(radio, network);

static LinkStats   stats     = {0, 0, 0, 0, 0, 0, false};
static uint32_t    lastRenew = 0;

/* ------------------------------------------------------------------ */
bool meshBegin() {
  // Tanto el S3 como el clasico permiten remapear el bus SPI
  spiRadio.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, PIN_NRF_CSN);

  if (!radio.begin(&spiRadio)) {
    Serial.println("[MESH] ERROR: nRF24 no responde.");
    Serial.println("        Revisar: capacitor 100uF en VCC-GND del modulo,");
    Serial.println("        alimentacion a 3.3V (NUNCA 5V), y pines SPI.");
    return false;
  }

  radio.setPALevel(NRF_PA_LEVEL);
  radio.setDataRate(NRF_DATA_RATE);
  radio.setChannel(NRF_CHANNEL);
  radio.setCRCLength(RF24_CRC_16);

  mesh.setNodeID(NODE_ID);
  Serial.printf("[MESH] Placa: %s  (SCK=%u MISO=%u MOSI=%u CSN=%u CE=%u)\n",
                PIN_NOMBRE, PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI,
                PIN_NRF_CSN, PIN_NRF_CE);

#if NODE_ID == 0
  Serial.println("[MESH] Soy el MAESTRO (ID 0). Iniciando malla...");
#else
  Serial.printf("[MESH] Soy SEMILLA (ID %u). Buscando maestro...\n", NODE_ID);
#endif

  uint32_t t0 = millis();
  if (!mesh.begin(NRF_CHANNEL, NRF_DATA_RATE)) {
    Serial.printf("[MESH] Sin maestro tras %lu ms. Se reintentara.\n",
                  (unsigned long)(millis() - t0));
    stats.meshConnected = false;
  } else {
    Serial.printf("[MESH] ASOCIADO en %lu ms. addr=0%o\n",
                  (unsigned long)(millis() - t0), mesh.mesh_address);
    stats.meshConnected = true;
  }

  /* Reafirmar los ajustes DESPUES de mesh.begin(): esa llamada
     reinicializa la radio internamente y puede pisarlos. Si begin()
     aborta por no hallar maestro, el canal puede quedar en 255.     */
  radio.setChannel(NRF_CHANNEL);
  radio.setDataRate(NRF_DATA_RATE);
  radio.setPALevel(NRF_PA_LEVEL);
  radio.setCRCLength(RF24_CRC_16);

  meshRadioReport();
  return true;
}

/* ------------------------------------------------------------------ */
uint16_t meshAddress() { return mesh.mesh_address; }

/* ------------------------------------------------------------------ *
 *  Lectura de los registros REALES del chip.
 *  Sirve para detectar dos fallas silenciosas:
 *   - La radio se resetea sola (caida de tension en TX) y vuelve a
 *     sus valores de fabrica: canal 255, 1 Mbps, PA maximo.
 *   - mesh.begin() aborto antes de programar el canal.
 *  En ambos casos el nodo queda en otra frecuencia que el maestro y
 *  no se escuchan, aunque todo lo demas parezca correcto.
 * ------------------------------------------------------------------ */
void meshRadioReport() {
  bool    chipOk = radio.isChipConnected();
  uint8_t ch     = radio.getChannel();
  /* getDataRate() y getPALevel() devuelven uint8_t en la libreria RF24,
     no los tipos enum. Se comparan contra las constantes, que si
     convierten implicitamente.                                        */
  uint8_t dr     = (uint8_t)radio.getDataRate();
  uint8_t pa     = (uint8_t)radio.getPALevel();

  const char *drs = (dr == (uint8_t)RF24_250KBPS) ? "250K"
                  : (dr == (uint8_t)RF24_1MBPS)   ? "1M" : "2M";
  const char *pas = (pa == (uint8_t)RF24_PA_MIN)  ? "MIN"
                  : (pa == (uint8_t)RF24_PA_LOW)  ? "LOW"
                  : (pa == (uint8_t)RF24_PA_HIGH) ? "HIGH" : "MAX";

  Serial.printf("[RADIO] chip=%s  canal=%u  rate=%s  pa=%s\n",
                chipOk ? "OK" : "NO-RESPONDE", ch, drs, pas);

  if (!chipOk) {
    Serial.println("[RADIO] !! El chip no contesta por SPI.");
    Serial.printf("        Revisar MISO (GPIO %u), VCC a 3V3 y GND comun.\n",
                  PIN_SPI_MISO);
  }
  if (ch != NRF_CHANNEL) {
    Serial.printf("[RADIO] !! CANAL EQUIVOCADO: esperado %u, leido %u.\n",
                  NRF_CHANNEL, ch);
    Serial.println("        La radio se reinicio sola. Reprogramando...");
    radio.setChannel(NRF_CHANNEL);
    radio.setDataRate(NRF_DATA_RATE);
    radio.setPALevel(NRF_PA_LEVEL);
  }
}

/* ------------------------------------------------------------------ *
 *  Tabla DHCP del maestro.
 *  Si un nodo aparece aqui pero el se cree desconectado, entonces el
 *  maestro SI recibio la peticion y SI respondio: el fallo esta en el
 *  camino de vuelta, o sea en la recepcion del nodo.
 * ------------------------------------------------------------------ */
void meshDhcpReport() {
#if NODE_ID == 0
  static uint8_t  prevTop = 255;
  static uint32_t nextFull = 0;

  if (mesh.addrListTop != prevTop) {
    if (prevTop != 255) {
      Serial.printf("[DHCP] *** CAMBIO EN LA TABLA: %u -> %u nodos ***\n",
                    prevTop, mesh.addrListTop);
    }
    for (uint8_t i = 0; i < mesh.addrListTop; i++) {
      Serial.printf("[DHCP] +ALTA  ID=%u -> addr=0%o\n",
                    mesh.addrList[i].nodeID, mesh.addrList[i].address);
    }
    prevTop = mesh.addrListTop;
  }

  if (millis() >= nextFull) {
    nextFull = millis() + 10000;
    if (mesh.addrListTop == 0) {
      Serial.println("[DHCP] Tabla VACIA: ningun nodo ha pedido direccion");
    } else {
      Serial.printf("[DHCP] Tabla (%u):", mesh.addrListTop);
      for (uint8_t i = 0; i < mesh.addrListTop; i++) {
        Serial.printf("  ID%u=0%o", mesh.addrList[i].nodeID,
                      mesh.addrList[i].address);
      }
      Serial.println();
    }
  }
#endif
}

/* ------------------------------------------------------------------ */
void meshUpdate() {
  mesh.update();
#if NODE_ID == 0
  mesh.DHCP();          // solo el maestro reparte direcciones
#endif
}

/* ------------------------------------------------------------------ */
bool meshConnected() { return stats.meshConnected; }

/* ------------------------------------------------------------------ */
bool meshRenew() {
  // No martillar la renovacion: cada 5 s como maximo
  if (millis() - lastRenew < 5000) return stats.meshConnected;
  lastRenew = millis();

#if VERBOSE_MESH
  Serial.println("[MESH] --- SOLICITANDO DIRECCION al maestro ---");
#endif

  uint32_t t0 = millis();
  uint16_t addr = mesh.renewAddress(2000);
  uint32_t dt = millis() - t0;

  if (addr != MESH_DEFAULT_ADDRESS) {
    stats.meshConnected = true;
    Serial.printf("[MESH] >>> DIRECCION OBTENIDA: 0%o  (en %lu ms) <<<\n",
                  addr, (unsigned long)dt);
  } else {
    stats.meshConnected = false;
#if VERBOSE_MESH
    Serial.printf("[MESH] Sin respuesta del maestro (%lu ms). "
                  "Sigue en 04444.\n", (unsigned long)dt);
#endif
  }
  return stats.meshConnected;
}

/* ------------------------------------------------------------------ */
bool meshSend(const SemillaPacket &pkt) {
#if NODE_ID == 0
  return true;                       // el maestro no se envia a si mismo
#else
  stats.txAttempts++;

  if (!mesh.write(&pkt, PKT_TYPE_TELEMETRY, sizeof(SemillaPacket))) {
    // Fallo el envio: puede ser perdida de direccion o congestion
    if (!mesh.checkConnection()) {
      stats.meshConnected = false;
      meshRenew();
    }
    stats.txFailed++;
    return false;
  }

  stats.txSuccess++;
  stats.lastARC = radio.getARC();    // retransmisiones del ultimo envio
#if VERBOSE_MESH
  Serial.printf("[TX] ok  addr=0%o  ARC=%u\n",
                mesh.mesh_address, stats.lastARC);
#endif
  return true;
#endif
}

/* ------------------------------------------------------------------ */
bool meshReceive(SemillaPacket &out) {
  if (!network.available()) return false;

  RF24NetworkHeader header;
  network.peek(header);

  if (header.type == PKT_TYPE_TELEMETRY) {
    network.read(header, &out, sizeof(SemillaPacket));
#if VERBOSE_MESH
    Serial.printf("[RX] telemetria de 0%o\n", header.from_node);
#endif
    return true;
  }

#if VERBOSE_MESH
  Serial.printf("[RX] trama tipo %u de 0%o (descartada)\n",
                header.type, header.from_node);
#endif
  // Tipo desconocido: descartar para no bloquear la cola
  network.read(header, nullptr, 0);
  return false;
}

/* =====================================================================
 *  MENSAJERIA DE EMERGENCIA
 * ===================================================================== */

/* Recepcion unificada. A diferencia de meshReceive(), esta la usan
   todos los nodos: el chat exige que cada semilla pueda recibir.   */
RxKind meshReceiveAny(SemillaPacket &tel, MsgPacket &msg) {
  if (!network.available()) return RX_NADA;

  RF24NetworkHeader header;
  network.peek(header);

  if (header.type == PKT_TYPE_TELEMETRY) {
    network.read(header, &tel, sizeof(SemillaPacket));
    return RX_TELEMETRIA;
  }

  if (header.type == PKT_TYPE_MESSAGE) {
    network.read(header, &msg, sizeof(MsgPacket));
    msg.text[MSG_TEXT_LEN - 1] = '\0';      // seguridad ante trama corrupta
    return RX_MENSAJE;
  }

  /* Tipos 0-127 son de usuario; 128-255 los reserva RF24Network para
     mensajes de sistema. RF24Mesh recibe por esta misma via la
     respuesta de asignacion de direccion (NETWORK_ADDR_RESPONSE,
     tipo 128). Si la consumimos, renewAddress() nunca la ve y el
     nodo se queda en 04444.

     Por eso: los tipos de usuario desconocidos SI se descartan, para
     que no atasquen la cabeza de la cola y bloqueen lo que viene
     detras; los de sistema se dejan intactos para RF24Mesh.        */
  if (header.type < 128) {
    network.read(header, nullptr, 0);
  }
  return RX_NADA;
}

/* ------------------------------------------------------------------ */
bool meshSendMessage(const MsgPacket &m) {
  bool ok = mesh.write(&m, PKT_TYPE_MESSAGE, sizeof(MsgPacket));
  Serial.printf("[CHAT] -> maestro: %s\n", ok ? "entregado" : "FALLO");
  return ok;
}

/* ------------------------------------------------------------------ *
 *  Envio del maestro a un nodo concreto.
 *
 *  No se usa mesh.write(..., nodeID) porque esa funcion, si no
 *  encuentra la direccion, entra en un bucle de reintentos con
 *  delay() bloqueante de hasta 5.5 s. Aqui se resuelve la direccion
 *  una sola vez y se escribe directo por la red, sin bloquear y
 *  dejando traza en el serial de lo que ocurre.
 * ------------------------------------------------------------------ */
bool meshSendMessageTo(const MsgPacket &m, uint8_t nodeId) {
  int16_t addr = mesh.getAddress(nodeId);
  if (addr < 0) {
    Serial.printf("[CHAT] -> N%u SIN DIRECCION (getAddress=%d)\n",
                  nodeId, addr);
    return false;
  }

  RF24NetworkHeader header((uint16_t)addr, PKT_TYPE_MESSAGE);
  bool ok = network.write(header, &m, sizeof(MsgPacket));
  Serial.printf("[CHAT] -> N%u (0%o): %s\n",
                nodeId, (uint16_t)addr, ok ? "entregado" : "FALLO");
  return ok;
}

/* ------------------------------------------------------------------ */
uint8_t meshNodeCount() {
#if NODE_ID == 0
  return mesh.addrListTop;
#else
  return 0;
#endif
}

uint8_t meshNodeIdAt(uint8_t i) {
#if NODE_ID == 0
  if (i >= mesh.addrListTop) return 0;
  return mesh.addrList[i].nodeID;
#else
  (void)i;
  return 0;
#endif
}

/* ------------------------------------------------------------------ */
LinkStats &meshStats() { return stats; }