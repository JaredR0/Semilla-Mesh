/* =====================================================================
 *  mesh_net.cpp  —  Malla Descentralizada + QoS + Admin Remoto (v2.1)
 * ===================================================================== */
#include "config.h"
#include "mesh_net.h"
#include "transport.h"
#include "chat.h"
#include "storage.h"
#include "sensors.h"
#include "i2c_plugplay.h"
#include "crypto_mesh.h"

#include <WiFi.h>
#include <esp_wifi.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#define DEDUP_CACHE_SIZE  128
#define FWD_BUF_SIZE      16
#define PENDING_QOS_SIZE  6

/* --- Comandos internos Web/BLE -> TaskNetwork (thread-safe) ---------- */
enum NetCmdType : uint8_t {
  CMD_SEND_CHAT     = 1,
  CMD_SEND_PING     = 2,
  CMD_SEND_BEACON   = 3,
  CMD_SEND_ADMIN    = 4,
  CMD_SEND_TIME     = 5,
  CMD_SEND_USER     = 6,
  CMD_SEND_SYNC_REQ = 7
};

typedef struct {
  NetCmdType      type;
  uint8_t         dstId;
  bool            isSos;
  char            fromCarnet[CARNET_LEN];
  char            toCarnet[CARNET_LEN];
  char            senderName[NODE_NAME_LEN];
  char            text[CHAT_TEXT_LEN];
  AdminCmdPayload adminCmd;
  TimeSyncPayload timeCmd;
  UserSyncPayload userCmd;
} NetCmd;

typedef struct {
  uint8_t  data[250];
  uint16_t len;
  int8_t   rssi;
} RawRxItem;

typedef struct {
  uint8_t  originId;
  uint16_t bootId;
  uint16_t seq;
  uint32_t seenMs;
  bool     used;
} DedupEntry;

typedef struct {
  bool      active;
  uint32_t  sendAtMs;
  MeshFrame frame;
} ForwardSlot;

typedef struct {
  bool      active;
  uint8_t   retriesLeft;
  bool      gotPassiveAck;
  bool      gotExplicitAck;
  uint32_t  nextRetryMs;
  MeshFrame frame;
} PendingQosSlot;

/* --- Estado global --------------------------------------------------- */
static SemaphoreHandle_t muxNet   = nullptr;
static QueueHandle_t     qRxRaw   = nullptr;
static QueueHandle_t     qCmd     = nullptr;
static QueueHandle_t     qTx[3]   = {nullptr, nullptr, nullptr};

static NodeConfig g_cfg;
static uint8_t    g_myId       = 1;
static uint16_t   g_myBootId   = 1;
static uint16_t   g_mySeq      = 1;
static uint8_t    g_myMac[6]   = {0};

static bool       g_timeValid  = false;
static int16_t    g_tzOffset   = -360;  // Guatemala UTC-6 por defecto
static bool       g_rebootPend = false;
static uint32_t   g_rebootAtMs = 0;

static NodeRecord       g_nodes[MAX_MESH_NODES];
static TelemetryPayload g_localTel;
static int16_t          g_localHistTemp[NODE_HIST_LEN];
static uint8_t          g_localHistCount = 0;

static DedupEntry       g_dedup[DEDUP_CACHE_SIZE];
static uint8_t          g_dedupPos = 0;

static ForwardSlot      g_fwd[FWD_BUF_SIZE];
static PendingQosSlot   g_pending[PENDING_QOS_SIZE];

static PingResult       g_pings[MAX_MESH_NODES];
static uint16_t         g_lastPingId = 0;

/* --- Estado de Modo Instalacion / Site-Survey RF en vivo ------------- */
#define INSTALL_PROBE_MS      600UL
#define INSTALL_PROBE_LORA_MS 1100UL
#define INSTALL_IDLE_OFF_MS   25000UL

typedef struct {
  bool     valid;
  bool     gotReply;
  int8_t   rssi;
  uint16_t rttMs;
  uint8_t  anchorId;
  uint8_t  hops;
} InstallSample;

static bool          g_instActive    = false;
static uint32_t      g_instTouchMs   = 0;
static uint32_t      g_instLastTxMs  = 0;
static uint16_t      g_instProbeId   = 0;
static InstallSample g_instWin[INSTALL_WIN_LEN];
static uint8_t       g_instHead      = 0;
static uint8_t       g_instCount     = 0;
static InstallSample g_instCur       = {};
static bool          g_instCurOpen   = false;

static MeshStats        g_stats;
static volatile uint32_t g_phyTxOk   = 0;
static volatile uint32_t g_phyTxFail = 0;

static uint32_t         g_lastBeaconMs = 0;
static uint32_t         g_lastFlushMs  = 0;

/* --- Estado de sincronizacion delta estilo WhatsApp con SD Hub ------- */
#define SYNC_QUEUE_SIZE 4

typedef struct {
  bool     active;
  uint8_t  targetId;
  bool     sendUsers;
  uint16_t fromMsgIdx;
  uint16_t toMsgIdx;
} SyncJob;

static uint8_t          g_sdHubId      = 0;
static bool             g_syncedOnce   = false;
static uint32_t         g_lastSyncReqMs = 0;
static uint32_t         g_lastOfflineChkMs = 0;

// Cola de sincronizacion dirigida por nodo (sin bombardear la malla)
static SyncJob          g_syncQueue[SYNC_QUEUE_SIZE];
static bool             g_hubSyncActive = false;
static uint8_t          g_hubSyncTarget = MESH_DST_BROADCAST;
static UserAccount      g_hubUsers[MAX_USERS_CACHE];
static uint8_t          g_hubUserTotal  = 0;
static uint8_t          g_hubUserIdx    = 0;
static uint16_t         g_hubMsgCurIdx  = 0;
static uint16_t         g_hubMsgEndIdx  = 0;
static uint32_t         g_hubNextStepMs = 0;

static void enqueueSyncJob(uint8_t targetId, bool sendUsers, uint16_t fromIdx, uint16_t toIdx) {
  if (targetId == 0 || targetId == g_myId) return;
  if (!sendUsers && fromIdx >= toIdx) return;

  // Si ya estamos sincronizando a este nodo, extender su rango sin duplicar
  if (g_hubSyncActive && g_hubSyncTarget == targetId) {
    if (toIdx > g_hubMsgEndIdx) g_hubMsgEndIdx = toIdx;
    return;
  }
  for (int i = 0; i < SYNC_QUEUE_SIZE; i++) {
    if (g_syncQueue[i].active && g_syncQueue[i].targetId == targetId) {
      if (sendUsers) g_syncQueue[i].sendUsers = true;
      if (fromIdx < g_syncQueue[i].fromMsgIdx) g_syncQueue[i].fromMsgIdx = fromIdx;
      if (toIdx   > g_syncQueue[i].toMsgIdx)   g_syncQueue[i].toMsgIdx   = toIdx;
      return;
    }
  }
  for (int i = 0; i < SYNC_QUEUE_SIZE; i++) {
    if (!g_syncQueue[i].active) {
      g_syncQueue[i].active     = true;
      g_syncQueue[i].targetId   = targetId;
      g_syncQueue[i].sendUsers  = sendUsers;
      g_syncQueue[i].fromMsgIdx = fromIdx;
      g_syncQueue[i].toMsgIdx   = toIdx;
      return;
    }
  }
}

static bool isNodePendingSync(uint8_t nodeId) {
  if (g_hubSyncActive && g_hubSyncTarget == nodeId) return true;
  for (int i = 0; i < SYNC_QUEUE_SIZE; i++) {
    if (g_syncQueue[i].active && g_syncQueue[i].targetId == nodeId) return true;
  }
  return false;
}

/* --- Callbacks de radio (driver Wi-Fi) ------------------------------- */
static void onRadioRx(const uint8_t *srcMac, const uint8_t *data, size_t len, int8_t rssi) {
  (void)srcMac;
  if (!qRxRaw || len < sizeof(MeshHeader) || len > 250) return;
  RawRxItem item;
  item.len  = (uint16_t)len;
  item.rssi = rssi;
  memcpy(item.data, data, len);
  xQueueSend(qRxRaw, &item, 0);
}

static void onRadioTx(bool ok) {
  if (ok) g_phyTxOk++;
  else    g_phyTxFail++;
}

/* --- Helpers de reloj y horario -------------------------------------- */
static void applyClockLocal(uint32_t unixEpoch, int16_t tzOffsetMin) {
  if (unixEpoch < 1700000000UL) return;
  struct timeval tv = { .tv_sec = (time_t)unixEpoch, .tv_usec = 0 };
  settimeofday(&tv, nullptr);
  g_timeValid = true;
  g_tzOffset  = tzOffsetMin;
  i2cRtcSetTime(unixEpoch);  // si hay RTC I2C conectado, lo actualiza
}

bool meshHasValidTime() { return g_timeValid; }
int16_t meshTzOffsetMin() { return g_tzOffset; }

uint32_t meshNowEpoch() {
  if (!g_timeValid) return 0;
  time_t now;
  time(&now);
  return (now > 1700000000L) ? (uint32_t)now : 0;
}

bool meshIsScheduleActive() {
  uint8_t  pol;
  uint16_t stMin, enMin;
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(40)) == pdTRUE) {
    pol   = g_cfg.policyFlags;
    stMin = g_cfg.schedStartMin;
    enMin = g_cfg.schedEndMin;
    xSemaphoreGive(muxNet);
  } else {
    return true;
  }

  if (pol & POL_ALWAYS_ON) return true;
  if (!g_timeValid) return true;  // sin reloj sincronizado, no bloquear el nodo

  int32_t localSec = (int32_t)meshNowEpoch() + ((int32_t)g_tzOffset * 60L);
  int32_t modDay   = localSec % 86400L;
  if (modDay < 0) modDay += 86400L;
  uint16_t curMin  = (uint16_t)(modDay / 60L);

  if (stMin <= enMin) {
    return (curMin >= stMin && curMin <= enMin);
  } else {
    // Ventana que cruza medianoche (ej. 20:00 -> 06:00)
    return (curMin >= stMin || curMin <= enMin);
  }
}

/* --- Utilidades internas --------------------------------------------- */
static uint16_t nextSeq() {
  uint16_t s = g_mySeq++;
  if (g_mySeq == 0) g_mySeq = 1;
  return s;
}

static bool dedupCheckAndAdd(uint8_t originId, uint16_t bootId, uint16_t seq) {
  for (uint8_t i = 0; i < DEDUP_CACHE_SIZE; i++) {
    if (g_dedup[i].used &&
        g_dedup[i].originId == originId &&
        g_dedup[i].bootId   == bootId &&
        g_dedup[i].seq      == seq) {
      return true;
    }
  }
  g_dedup[g_dedupPos].originId = originId;
  g_dedup[g_dedupPos].bootId   = bootId;
  g_dedup[g_dedupPos].seq      = seq;
  g_dedup[g_dedupPos].seenMs   = millis();
  g_dedup[g_dedupPos].used     = true;
  g_dedupPos = (g_dedupPos + 1) % DEDUP_CACHE_SIZE;
  return false;
}

static bool enqueueTx(const MeshFrame &f) {
  uint8_t q = (f.hdr.qos <= QOS_NORMAL) ? f.hdr.qos : QOS_NORMAL;
  if (!qTx[q]) return false;
  return xQueueSend(qTx[q], &f, 0) == pdTRUE;
}

static NodeRecord *findOrAllocNodeUnlocked(uint8_t nodeId) {
  if (nodeId == 0 || nodeId == g_myId) return nullptr;

  int freeIdx = -1, oldestIdx = -1;
  uint32_t oldestMs = 0xFFFFFFFFUL;
  for (int i = 0; i < MAX_MESH_NODES; i++) {
    if (g_nodes[i].active && g_nodes[i].nodeId == nodeId) return &g_nodes[i];
    if (!g_nodes[i].active && freeIdx < 0) freeIdx = i;
    if (g_nodes[i].active && g_nodes[i].lastSeenMs < oldestMs) {
      oldestMs  = g_nodes[i].lastSeenMs;
      oldestIdx = i;
    }
  }
  int idx = (freeIdx >= 0) ? freeIdx : oldestIdx;
  if (idx < 0) return nullptr;

  memset(&g_nodes[idx], 0, sizeof(NodeRecord));
  g_nodes[idx].active      = true;
  g_nodes[idx].nodeId      = nodeId;
  snprintf(g_nodes[idx].name, NODE_NAME_LEN, "Semilla-%u", nodeId);
  g_nodes[idx].rssi        = -100;
  g_nodes[idx].directRssi  = -100;
  g_nodes[idx].policyFlags = POL_DEFAULT;
  g_nodes[idx].scheduleActive = true;
  return &g_nodes[idx];
}

static void pushHistTemp(int16_t *arr, uint8_t &cnt, int16_t val) {
  if (cnt < NODE_HIST_LEN) arr[cnt++] = val;
  else {
    memmove(arr, arr + 1, (NODE_HIST_LEN - 1) * sizeof(int16_t));
    arr[NODE_HIST_LEN - 1] = val;
  }
}

static void pushHistRssi(int8_t *arr, uint8_t cnt, int8_t val) {
  uint8_t idx = (cnt > 0 && cnt <= NODE_HIST_LEN) ? (cnt - 1) : 0;
  arr[idx] = val;
}

static void refreshTopologyStatsUnlocked() {
  uint32_t now = millis();
  uint8_t direct = 0, total = 0;
  int32_t rssiSum = 0;
  for (int i = 0; i < MAX_MESH_NODES; i++) {
    if (!g_nodes[i].active) continue;
    if ((now - g_nodes[i].lastSeenMs) < NODE_OFFLINE_MS) total++;
    if (g_nodes[i].directSeenMs > 0 && (now - g_nodes[i].directSeenMs) < NODE_OFFLINE_MS) {
      direct++;
      rssiSum += g_nodes[i].directRssi;
    }
  }
  g_stats.directNeighbors = direct;
  g_stats.totalNodes      = total;
  g_stats.avgRssi         = (direct > 0) ? (int8_t)(rssiSum / direct) : -127;
  g_stats.txOk            = g_phyTxOk;
  g_stats.txFail          = g_phyTxFail;
}

static uint16_t computeLocalPdrX10() {
  uint32_t ok = g_phyTxOk, tot = ok + g_phyTxFail;
  return tot ? (uint16_t)((ok * 1000UL) / tot) : 1000;
}

/* --- Aplicacion de comando administrativo en ESTE nodo --------------- */
static void applyAdminCmdLocal(const AdminCmdPayload &cmd) {
  if (cmd.adminSecret != MESH_ADMIN_SECRET) {
    Serial.println("[ADMIN] Comando rechazado: secreto invalido");
    return;
  }

  bool changed = false;
  uint8_t oldId = g_myId;

  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(150)) == pdTRUE) {
    if ((cmd.cmdMask & ACMD_SET_ID) && cmd.newNodeId >= 1 && cmd.newNodeId <= 250) {
      g_cfg.nodeIdOverride = cmd.newNodeId;
      g_myId = cmd.newNodeId;
      changed = true;
    }
    if ((cmd.cmdMask & ACMD_SET_NAME) && cmd.newName[0]) {
      strncpy(g_cfg.nodeName, cmd.newName, NODE_NAME_LEN - 1);
      g_cfg.nodeName[NODE_NAME_LEN - 1] = '\0';
      changed = true;
    }
    if (cmd.cmdMask & ACMD_SET_POLICY) {
      g_cfg.policyFlags = cmd.policyFlags;
      changed = true;
    }
    if (cmd.cmdMask & ACMD_SET_SCHEDULE) {
      if (cmd.schedStartMin < 1440 && cmd.schedEndMin < 1440) {
        g_cfg.schedStartMin = cmd.schedStartMin;
        g_cfg.schedEndMin   = cmd.schedEndMin;
        changed = true;
      }
    }
    if (changed) {
      storageSaveConfig(g_cfg);
    }
    xSemaphoreGive(muxNet);
  }

  if (changed) {
    Serial.printf("[ADMIN] Config aplicada: ID %u->%u | Name=\"%s\" | Pol=0x%02X | Sched=%u..%u\n",
                  oldId, g_myId, g_cfg.nodeName, g_cfg.policyFlags,
                  g_cfg.schedStartMin, g_cfg.schedEndMin);
  }

  if (cmd.cmdMask & ACMD_CLEAR_CHAT) {
    g_hubSyncActive = false;
    for (int i = 0; i < SYNC_QUEUE_SIZE; i++) g_syncQueue[i].active = false;
    chatClearAll();
    Serial.println("[ADMIN] Chat reiniciado a 0 en este nodo (RAM + FS/SD)");
  }

  if (cmd.cmdMask & ACMD_DEL_USER_MSGS) {
    char targetCarnet[NODE_NAME_LEN];
    strncpy(targetCarnet, cmd.newName, NODE_NAME_LEN - 1);
    targetCarnet[NODE_NAME_LEN - 1] = '\0';
    if (targetCarnet[0]) {
      chatDeleteByCarnet(targetCarnet);
    }
  }

  if (cmd.cmdMask & ACMD_DEL_ONE_MSG) {
    char targetCarnet[NODE_NAME_LEN];
    strncpy(targetCarnet, cmd.newName, NODE_NAME_LEN - 1);
    targetCarnet[NODE_NAME_LEN - 1] = '\0';
    uint32_t msgHash = (uint32_t)cmd.schedStartMin | ((uint32_t)cmd.schedEndMin << 16);
    if (msgHash != 0) {
      chatDeleteByHash(targetCarnet, msgHash);
    }
  }

  if (cmd.cmdMask & ACMD_REBOOT) {
    Serial.println("[ADMIN] Reinicio remoto programado en 600 ms...");
    g_rebootPend = true;
    g_rebootAtMs = millis() + 600;
  }
}

/* --- Reenvio multi-salto (respeta POL_RELAY!) ------------------------ */
static void scheduleForward(const MeshFrame &rx) {
  if (rx.hdr.ttl == 0) return;

  // Los comandos ADMIN y TIME_SYNC siempre se reenvian para que el Admin
  // nunca pierda control de nodos detras de un nodo con POL_RELAY = 0.
  bool isMgmt = (rx.hdr.type == PKT_ADMIN_CMD || rx.hdr.type == PKT_TIME_SYNC || rx.hdr.type == PKT_ACK);
  if (!isMgmt && !(g_cfg.policyFlags & POL_RELAY)) return;

  int slot = -1;
  for (int i = 0; i < FWD_BUF_SIZE; i++) {
    if (!g_fwd[i].active) { slot = i; break; }
  }
  if (slot < 0) return;

  MeshFrame f = rx;
  f.hdr.ttl--;
  f.hdr.hops++;
  f.hdr.lastHopId = g_myId;

  uint32_t jitterMs = (rx.hdr.qos == QOS_CRITICAL)
                      ? ((rx.rxRssi < -75) ? random(8, 22)  : random(20, 45))
                      : ((rx.rxRssi < -75) ? random(15, 38) : random(38, 78));

  g_fwd[slot].active   = true;
  g_fwd[slot].sendAtMs = millis() + jitterMs;
  g_fwd[slot].frame    = f;
}

/* --- ACK explicito QoS ----------------------------------------------- */
static void sendAckFor(const MeshHeader &rxHdr) {
  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_ACK;
  f.hdr.qos       = QOS_HIGH;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = rxHdr.originId;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = nextSeq();

  AckPayload ack = {};
  ack.ackOriginId = rxHdr.originId;
  ack.ackBootId   = rxHdr.bootId;
  ack.ackSeq      = rxHdr.seq;
  ack.ackHops     = rxHdr.hops;

  memcpy(f.payload, &ack, sizeof(ack));
  f.payloadLen = sizeof(ack);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  if (enqueueTx(f)) {
    if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(50)) == pdTRUE) {
      g_stats.acksSent++;
      xSemaphoreGive(muxNet);
    }
  }
}

/* --- Beacon periodico (incluye politica, horario e I2C) -------------- */
static void sendBeacon() {
  MeshFrame f = {};
  BeaconPayload b = {};

  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    strncpy(b.name, g_cfg.nodeName, NODE_NAME_LEN - 1);
    b.uptime_s       = millis() / 1000UL;
    b.vbat_x50       = (uint8_t)constrain(readBatteryMv() / 50, 0, 255);
    refreshTopologyStatsUnlocked();
    b.neighborCount  = g_stats.directNeighbors;
    b.txPdr_x10      = computeLocalPdrX10();
    b.policyFlags    = g_cfg.policyFlags;
    b.i2cMask        = i2cPlugPlayDetectedMask();
    b.schedStartMin  = g_cfg.schedStartMin;
    b.schedEndMin    = g_cfg.schedEndMin;
    b.hasRtc         = g_timeValid ? 1 : 0;
    b.hasSdHub       = storageHasSd() ? 1 : 0;
    b.userCount      = storageUserCount();
    b.savedMsgCount  = storageSavedMsgCount();

    uint32_t now = millis();
    uint8_t k = 0;
    for (int i = 0; i < MAX_MESH_NODES && k < TOPO_MAX_LINKS; i++) {
      if (g_nodes[i].active && g_nodes[i].directSeenMs > 0 &&
          (now - g_nodes[i].directSeenMs) < NODE_OFFLINE_MS) {
        b.linkIds[k]  = g_nodes[i].nodeId;
        b.linkRssi[k] = g_nodes[i].directRssi;
        k++;
      }
    }
    xSemaphoreGive(muxNet);
  }
  b.scheduleActive = meshIsScheduleActive() ? 1 : 0;

  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_BEACON;
  f.hdr.qos       = QOS_NORMAL;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = MESH_DST_BROADCAST;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = nextSeq();

  memcpy(f.payload, &b, sizeof(b));
  f.payloadLen = sizeof(b);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  enqueueTx(f);
}

/* --- Procesamiento de trama entrante --------------------------------- */
static void handleIncomingFrame(const MeshFrame &rx) {
  const MeshHeader &h = rx.hdr;
  if (h.magic != MESH_MAGIC || h.version != MESH_PROTO_VERSION) return;
  if (h.lastHopId == g_myId) return;

  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    NodeRecord *hopNode = findOrAllocNodeUnlocked(h.lastHopId);
    if (hopNode) {
      hopNode->directSeenMs = millis();
      hopNode->directRssi   = rx.rxRssi;
      if (h.originId == h.lastHopId) {
        hopNode->lastSeenMs = millis();
        hopNode->rssi       = rx.rxRssi;
        hopNode->hops       = 0;
        hopNode->viaNodeId  = h.lastHopId;
      }
    }
    xSemaphoreGive(muxNet);
  }

  // Eco de un paquete propio -> Passive ACK
  if (h.originId == g_myId && h.bootId == g_myBootId) {
    for (int i = 0; i < PENDING_QOS_SIZE; i++) {
      if (g_pending[i].active && g_pending[i].frame.hdr.seq == h.seq) {
        g_pending[i].gotPassiveAck = true;
        if (g_pending[i].frame.hdr.type == PKT_CHAT) {
          chatMarkState(g_myId, g_myBootId, h.seq, MSG_IN_MESH, false);
        }
        break;
      }
    }
    return;
  }

  // Deduplicacion
  if (dedupCheckAndAdd(h.originId, h.bootId, h.seq)) {
    if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(40)) == pdTRUE) {
      g_stats.dupDropped++;
      xSemaphoreGive(muxNet);
    }
    return;
  }

  // Actualizar tabla de origen
  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    uint8_t q = (h.qos <= QOS_NORMAL) ? h.qos : QOS_NORMAL;
    g_stats.rxByQos[q]++;
    NodeRecord *orig = findOrAllocNodeUnlocked(h.originId);
    if (orig) {
      orig->lastSeenMs = millis();
      orig->rssi       = rx.rxRssi;
      orig->hops       = h.hops;
      orig->viaNodeId  = h.lastHopId;
      if (h.hops == 0) {
        orig->directSeenMs = millis();
        orig->directRssi   = rx.rxRssi;
      }
    }
    xSemaphoreGive(muxNet);
  }

  bool forMe = (h.dstId == MESH_DST_BROADCAST || h.dstId == g_myId);
  if (forMe) {
    switch (h.type) {

      case PKT_BEACON: {
        if (rx.payloadLen >= sizeof(BeaconPayload)) {
          BeaconPayload b;
          memcpy(&b, rx.payload, sizeof(b));
          b.name[NODE_NAME_LEN - 1] = '\0';
          if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
            NodeRecord *n = findOrAllocNodeUnlocked(h.originId);
            if (n) {
              if (b.name[0]) strncpy(n->name, b.name, NODE_NAME_LEN);
              n->uptime_s       = b.uptime_s;
              n->vbat_x50       = b.vbat_x50;
              n->neighborCount  = b.neighborCount;
              n->txPdr_x10      = b.txPdr_x10;
              n->policyFlags    = b.policyFlags;
              n->i2cMask        = b.i2cMask;
              n->schedStartMin  = b.schedStartMin;
              n->schedEndMin    = b.schedEndMin;
              n->scheduleActive = (b.scheduleActive != 0);
              n->hasRtc         = (b.hasRtc != 0);
              n->hasSdHub       = (b.hasSdHub != 0);
              n->userCount      = b.userCount;
              n->savedMsgCount  = b.savedMsgCount;
              memcpy(n->linkIds,  b.linkIds,  sizeof(b.linkIds));
              memcpy(n->linkRssi, b.linkRssi, sizeof(b.linkRssi));
              if (n->hasSdHub) g_sdHubId = n->nodeId;
            }
            xSemaphoreGive(muxNet);
          }

          // Si ESTE nodo es Servidor SD Hub: detectar regreso de semilla caida
          // y despachar SOLO los mensajes exactos que pasaron desde su caida!
          if (storageHasSd()) {
            NodeSyncCursor cur = {};
            bool hadCur = storageGetCursor(h.originId, cur);
            uint16_t sdMsgs  = storageSavedMsgCount();
            uint8_t  sdUsers = storageUserCount();
            if (hadCur && cur.isOffline) {
              uint16_t fromIdx = (b.savedMsgCount < cur.lastMsgIdx) ? b.savedMsgCount : cur.lastMsgIdx;
              bool needUsers   = (sdUsers > b.userCount) || (sdUsers > cur.lastUserCount);
              if (fromIdx < sdMsgs || needUsers) {
                Serial.printf("[SD-HUB] Semilla #%u REGRESO! Enviando SOLO delta: %u msgs (#%u..#%u) + cuentas=%s\n",
                              h.originId, (unsigned)(sdMsgs > fromIdx ? sdMsgs - fromIdx : 0),
                              (unsigned)fromIdx, (unsigned)sdMsgs, needUsers ? "SI" : "NO");
                enqueueSyncJob(h.originId, needUsers, fromIdx, sdMsgs);
              } else {
                cur.isOffline     = 0;
                cur.lastMsgIdx    = sdMsgs;
                cur.lastUserCount = sdUsers;
                storageUpdateCursor(cur, true);
                Serial.printf("[SD-HUB] Semilla #%u regreso al dia (0 mensajes perdidos)\n", h.originId);
              }
            } else if (!hadCur) {
              cur.nodeId        = h.originId;
              cur.isOffline     = 0;
              cur.lastMsgIdx    = (b.savedMsgCount <= sdMsgs) ? b.savedMsgCount : sdMsgs;
              cur.offlineAtIdx  = 0;
              cur.lastUserCount = b.userCount;
              storageUpdateCursor(cur, false);
            }
          }

          // Auto-sincronizar P2P: si CUALQUIER vecino (con o sin MicroSD) tiene
          // mas cuentas o mensajes que este nodo, solicitar sincronizacion
          uint8_t  myUsers = storageUserCount();
          uint16_t myMsgs  = storageSavedMsgCount();
          bool peerHasMore = (b.userCount > myUsers) || (b.savedMsgCount > myMsgs);
          bool firstHub    = b.hasSdHub && !storageHasSd() && !g_syncedOnce;
          if ((peerHasMore || firstHub) &&
              (g_lastSyncReqMs == 0 || (millis() - g_lastSyncReqMs > 8000UL))) {
            g_lastSyncReqMs = millis();
            meshRequestHubSync();
          } else if (!peerHasMore && (b.hasSdHub || b.userCount > 0)) {
            g_syncedOnce = true;
          }
        }
        break;
      }

      case PKT_TELEMETRY: {
        if (rx.payloadLen >= sizeof(TelemetryPayload)) {
          TelemetryPayload t;
          memcpy(&t, rx.payload, sizeof(t));
          if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
            NodeRecord *n = findOrAllocNodeUnlocked(h.originId);
            if (n) {
              n->hasTelemetry = true;
              n->lastTelMs    = millis();
              n->lastSeq      = h.seq;
              n->tel          = t;
              n->uptime_s     = t.uptime_s;
              n->vbat_x50     = t.vbat_x50;
              n->txPdr_x10    = t.txPdr_x10;
              pushHistTemp(n->histTemp, n->histCount, t.temp_c100);
              pushHistRssi(n->histRssi, n->histCount, rx.rxRssi);
            }
            xSemaphoreGive(muxNet);
          }
          StorageRecord rec = {};
          rec.nodeId = h.originId; rec.seq = h.seq;
          rec.rssi   = rx.rxRssi;  rec.hops = h.hops;
          rec.data   = t;
          storageLogCsv(rec);
        }
        break;
      }

      case PKT_CHAT: {
        // El Nodo Servidor MicroSD siempre respalda todos los mensajes (globales y DM);
        // el resto respeta POL_CHAT_RX.
        if (rx.payloadLen >= sizeof(ChatPayload) &&
            (storageHasSd() || (g_cfg.policyFlags & POL_CHAT_RX))) {
          ChatPayload c;
          memcpy(&c, rx.payload, sizeof(c));
          c.fromCarnet[CARNET_LEN - 1]  = '\0';
          c.toCarnet[CARNET_LEN - 1]    = '\0';
          c.senderName[NODE_NAME_LEN - 1] = '\0';
          c.text[CHAT_TEXT_LEN - 1]     = '\0';
          bool added = chatAdd(h.originId, h.bootId, h.seq,
                               c.fromCarnet, c.toCarnet, c.senderName, c.text,
                               (c.isSos != 0) || ((h.flags & MFLAG_IS_SOS) != 0),
                               (c.isSync != 0),
                               h.hops, rx.rxRssi, MSG_RECEIVED, true);
          if (added && (h.flags & MFLAG_NEED_ACK)) sendAckFor(h);
        }
        break;
      }

      case PKT_USER_SYNC: {
        if (rx.payloadLen >= sizeof(UserSyncPayload)) {
          UserSyncPayload u;
          memcpy(&u, rx.payload, sizeof(u));
          u.carnet[CARNET_LEN - 1]  = '\0';
          u.name[NODE_NAME_LEN - 1] = '\0';
          if (u.carnet[0]) {
            bool isAct = (u.flags & 0x0001) != 0;
            uint8_t rawP = (uint8_t)(u.flags >> 8);
            uint8_t perms = (rawP & UPERM_EXPLICIT_BIT) ? (rawP & 0x0F) : UPERM_DEFAULT;
            if (!isAct) {
              storageDeleteUser(u.carnet);
              Serial.printf("[SYNC-USR] Cuenta borrada: %s | Total=%u\n",
                            u.carnet, storageUserCount());
            } else if (u.name[0]) {
              storageUpsertUser(u.carnet, u.name, u.passHash, true, perms);
              Serial.printf("[SYNC-USR] Cuenta sincronizada: %s (%s) | Total=%u\n",
                            u.carnet, u.name, storageUserCount());
            }
            g_syncedOnce = true;
          }
        }
        break;
      }

      case PKT_SYNC_REQ: {
        // Responder solo con el delta exacto (cuentas faltantes + mensajes desde knownMsgs/cursor)
        SyncReqPayload req = {};
        if (rx.payloadLen >= sizeof(SyncReqPayload)) {
          memcpy(&req, rx.payload, sizeof(req));
        }
        uint8_t  myUsers = storageUserCount();
        uint16_t myMsgs  = storageSavedMsgCount();
        uint16_t fromIdx = req.knownMsgs;
        if (storageHasSd()) {
          NodeSyncCursor cur = {};
          if (storageGetCursor(h.originId, cur) && cur.isOffline && cur.lastMsgIdx < fromIdx) {
            fromIdx = cur.lastMsgIdx;
          }
        }
        bool sendUsers = (myUsers > req.knownUsers);
        bool sendMsgs  = (myMsgs > fromIdx);

        if (sendUsers || sendMsgs) {
          enqueueSyncJob(h.originId, sendUsers, fromIdx, myMsgs);
          Serial.printf("[SYNC-HUB] Encolado delta para N#%u (%s | msgs #%u..#%u)\n",
                        h.originId, sendUsers ? "cuentas+msgs" : "solo msgs",
                        (unsigned)fromIdx, (unsigned)myMsgs);
        }
        break;
      }

      case PKT_ADMIN_CMD: {
        if (rx.payloadLen >= sizeof(AdminCmdPayload)) {
          AdminCmdPayload cmd;
          memcpy(&cmd, rx.payload, sizeof(cmd));
          if (cmd.adminSecret == MESH_ADMIN_SECRET) {
            if (h.flags & MFLAG_NEED_ACK) sendAckFor(h);
            applyAdminCmdLocal(cmd);
            sendBeacon();  // confirmar nuevo estado a toda la red
          }
        }
        break;
      }

      case PKT_TIME_SYNC: {
        if (rx.payloadLen >= sizeof(TimeSyncPayload)) {
          TimeSyncPayload ts;
          memcpy(&ts, rx.payload, sizeof(ts));
          applyClockLocal(ts.unixEpoch, ts.tzOffsetMin);
        }
        break;
      }

      case PKT_ACK: {
        if (rx.payloadLen >= sizeof(AckPayload) && h.dstId == g_myId) {
          AckPayload a;
          memcpy(&a, rx.payload, sizeof(a));
          if (a.ackOriginId == g_myId && a.ackBootId == g_myBootId) {
            chatMarkState(g_myId, g_myBootId, a.ackSeq, MSG_DELIVERED, true);
            for (int i = 0; i < PENDING_QOS_SIZE; i++) {
              if (g_pending[i].active && g_pending[i].frame.hdr.seq == a.ackSeq) {
                g_pending[i].gotExplicitAck = true;
                if (g_pending[i].frame.hdr.type != PKT_CHAT ||
                    g_pending[i].frame.hdr.qos != QOS_CRITICAL) {
                  g_pending[i].active = false;
                }
                break;
              }
            }
            if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(40)) == pdTRUE) {
              g_stats.acksReceived++;
              xSemaphoreGive(muxNet);
            }
          }
        }
        break;
      }

      case PKT_PING: {
        if (rx.payloadLen >= sizeof(PingPayload)) {
          PingPayload p;
          memcpy(&p, rx.payload, sizeof(p));
          MeshFrame resp = {};
          resp.hdr.magic     = MESH_MAGIC;
          resp.hdr.version   = MESH_PROTO_VERSION;
          resp.hdr.type      = PKT_PONG;
          resp.hdr.qos       = QOS_HIGH;
          resp.hdr.originId  = g_myId;
          resp.hdr.lastHopId = g_myId;
          resp.hdr.dstId     = h.originId;
          resp.hdr.ttl       = MESH_MAX_TTL;
          resp.hdr.bootId    = g_myBootId;
          resp.hdr.seq       = nextSeq();

          PingPayload pong = {};
          pong.pingId   = p.pingId;
          pong.originMs = p.originMs;
          pong.rxRssi   = rx.rxRssi;
          pong.rxHops   = h.hops;
          memcpy(resp.payload, &pong, sizeof(pong));
          resp.payloadLen = sizeof(pong);

          dedupCheckAndAdd(resp.hdr.originId, resp.hdr.bootId, resp.hdr.seq);
          enqueueTx(resp);
        }
        break;
      }

      case PKT_PONG: {
        if (rx.payloadLen >= sizeof(PingPayload) && h.dstId == g_myId) {
          PingPayload pong;
          memcpy(&pong, rx.payload, sizeof(pong));
          uint32_t rtt = millis() - pong.originMs;
          uint16_t rtt16 = (uint16_t)(rtt > 65000 ? 65000 : rtt);

          // A) Respuesta para sonda rapida de Modo Instalacion
          if (g_instActive && g_instCurOpen && pong.pingId == g_instProbeId) {
            if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(50)) == pdTRUE) {
              // Preferir menos saltos, y a igualdad de saltos mejor RSSI
              if (!g_instCur.gotReply ||
                  h.hops < g_instCur.hops ||
                  (h.hops == g_instCur.hops && rx.rxRssi > g_instCur.rssi)) {
                g_instCur.valid    = true;
                g_instCur.gotReply = true;
                g_instCur.rssi     = rx.rxRssi;
                g_instCur.rttMs    = rtt16;
                g_instCur.anchorId = h.originId;
                g_instCur.hops     = h.hops;
              }
              xSemaphoreGive(muxNet);
            }
          }

          // B) Respuesta para Ping manual en pestana Red & QoS
          if (pong.pingId == g_lastPingId) {
            if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
              int idx = -1;
              for (int i = 0; i < MAX_MESH_NODES; i++) {
                if (g_pings[i].active && g_pings[i].nodeId == h.originId) { idx = i; break; }
                if (!g_pings[i].active && idx < 0) idx = i;
              }
              if (idx >= 0) {
                g_pings[idx].active = true;
                g_pings[idx].nodeId = h.originId;
                g_pings[idx].rttMs  = rtt16;
                g_pings[idx].hops   = h.hops;
                g_pings[idx].rssi   = rx.rxRssi;
                NodeRecord *n = findOrAllocNodeUnlocked(h.originId);
                if (n) strncpy(g_pings[idx].name, n->name, NODE_NAME_LEN);
                else   snprintf(g_pings[idx].name, NODE_NAME_LEN, "Semilla-%u", h.originId);
              }
              xSemaphoreGive(muxNet);
            }
          }
        }
        break;
      }

      default: break;
    }
  }

  // Managed Flooding
  if (h.ttl > 0 && (h.dstId == MESH_DST_BROADCAST || h.dstId != g_myId)) {
    scheduleForward(rx);
  }
}

/* --- Ejecucion interna de comandos en TaskNetwork -------------------- */
static void execSendChat(const NetCmd &cmd) {
  if (!cmd.text[0]) return;
  uint16_t seq = nextSeq();

  char fallbackName[NODE_NAME_LEN];
  meshGetMyName(fallbackName, sizeof(fallbackName));
  const char *sName = cmd.senderName[0] ? cmd.senderName : fallbackName;

  chatAdd(g_myId, g_myBootId, seq, cmd.fromCarnet, cmd.toCarnet, sName,
          cmd.text, cmd.isSos, false, 0, 0, MSG_SENDING, true);

  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_CHAT;
  f.hdr.qos       = cmd.isSos ? QOS_CRITICAL : QOS_HIGH;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = MESH_DST_BROADCAST;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.flags     = MFLAG_NEED_ACK | (cmd.isSos ? MFLAG_IS_SOS : 0);
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = seq;

  ChatPayload c = {};
  strncpy(c.fromCarnet, cmd.fromCarnet, CARNET_LEN - 1);
  strncpy(c.toCarnet,   cmd.toCarnet,   CARNET_LEN - 1);
  strncpy(c.senderName, sName,          NODE_NAME_LEN - 1);
  strncpy(c.text,       cmd.text,       CHAT_TEXT_LEN - 1);
  c.isSos  = cmd.isSos ? 1 : 0;
  c.isSync = 0;
  memcpy(f.payload, &c, sizeof(c));
  f.payloadLen = sizeof(c);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  for (int i = 0; i < PENDING_QOS_SIZE; i++) {
    if (!g_pending[i].active) {
      g_pending[i].active         = true;
      g_pending[i].retriesLeft    = cmd.isSos ? QOS_SOS_RETRIES : QOS_CHAT_RETRIES;
      g_pending[i].gotPassiveAck  = false;
      g_pending[i].gotExplicitAck = false;
      g_pending[i].nextRetryMs    = millis() + QOS_ACK_TIMEOUT_MS;
      g_pending[i].frame          = f;
      break;
    }
  }
  enqueueTx(f);
}

static void execSendUserSync(const UserSyncPayload &u,
                             uint8_t dstId = MESH_DST_BROADCAST,
                             bool withRetries = true) {
  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_USER_SYNC;
  f.hdr.qos       = QOS_HIGH;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = dstId;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = nextSeq();
  memcpy(f.payload, &u, sizeof(u));
  f.payloadLen = sizeof(u);
  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);

  if (withRetries) {
    for (int i = 0; i < PENDING_QOS_SIZE; i++) {
      if (!g_pending[i].active) {
        g_pending[i].active         = true;
        g_pending[i].retriesLeft    = 2;
        g_pending[i].gotPassiveAck  = false;
        g_pending[i].gotExplicitAck = false;
        g_pending[i].nextRetryMs    = millis() + QOS_ACK_TIMEOUT_MS;
        g_pending[i].frame          = f;
        break;
      }
    }
  }
  enqueueTx(f);
}

static void execSendSyncReq() {
  g_lastSyncReqMs = millis();
  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_SYNC_REQ;
  f.hdr.qos       = QOS_HIGH;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = MESH_DST_BROADCAST;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = nextSeq();

  SyncReqPayload req = {};
  req.knownMsgs  = storageSavedMsgCount();
  req.knownUsers = storageUserCount();
  req.reqId      = f.hdr.seq;
  memcpy(f.payload, &req, sizeof(req));
  f.payloadLen = sizeof(req);
  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  enqueueTx(f);
}

static void execSendPing() {
  uint16_t pid = nextSeq();
  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    g_lastPingId = pid;
    memset(g_pings, 0, sizeof(g_pings));
    xSemaphoreGive(muxNet);
  }
  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_PING;
  f.hdr.qos       = QOS_HIGH;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = MESH_DST_BROADCAST;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = pid;

  PingPayload p = {};
  p.pingId   = pid;
  p.originMs = millis();
  memcpy(f.payload, &p, sizeof(p));
  f.payloadLen = sizeof(p);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  enqueueTx(f);
}

static void execSendAdmin(uint8_t targetId, const AdminCmdPayload &cmd) {
  // Si va dirigido a este nodo (0 o g_myId) o broadcast (255), aplicar localmente tambien
  if (targetId == 0 || targetId == g_myId || targetId == MESH_DST_BROADCAST) {
    applyAdminCmdLocal(cmd);
    sendBeacon();
  }
  if (targetId == 0 || targetId == g_myId) return;

  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_ADMIN_CMD;
  f.hdr.qos       = QOS_CRITICAL;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = targetId;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.flags     = MFLAG_NEED_ACK;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = nextSeq();

  memcpy(f.payload, &cmd, sizeof(cmd));
  f.payloadLen = sizeof(cmd);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  for (int i = 0; i < PENDING_QOS_SIZE; i++) {
    if (!g_pending[i].active) {
      g_pending[i].active         = true;
      g_pending[i].retriesLeft    = QOS_SOS_RETRIES;
      g_pending[i].gotPassiveAck  = false;
      g_pending[i].gotExplicitAck = false;
      g_pending[i].nextRetryMs    = millis() + QOS_ACK_TIMEOUT_MS;
      g_pending[i].frame          = f;
      break;
    }
  }
  enqueueTx(f);
}

static void execSendTime(const TimeSyncPayload &ts) {
  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_TIME_SYNC;
  f.hdr.qos       = QOS_HIGH;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = MESH_DST_BROADCAST;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = nextSeq();

  memcpy(f.payload, &ts, sizeof(ts));
  f.payloadLen = sizeof(ts);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
  enqueueTx(f);
}

/* =====================================================================
 *  API PUBLICA
 * ===================================================================== */
void meshInitIdentity() {
  if (!muxNet) muxNet = xSemaphoreCreateMutex();

  WiFi.mode(WIFI_AP_STA);
  esp_wifi_get_mac(WIFI_IF_STA, g_myMac);

  uint8_t defaultId = (NODE_ID > 0) ? (uint8_t)NODE_ID
                                    : (uint8_t)(1 + (g_myMac[5] % 250));

  char fallbackName[NODE_NAME_LEN];
  if (strlen(NODE_NAME_DEFAULT) > 0) {
    strncpy(fallbackName, NODE_NAME_DEFAULT, NODE_NAME_LEN - 1);
    fallbackName[NODE_NAME_LEN - 1] = '\0';
  } else {
    snprintf(fallbackName, sizeof(fallbackName), "Semilla-%u", defaultId);
  }

  storageLoadConfig(g_cfg, fallbackName);
  g_myId = (g_cfg.nodeIdOverride >= 1 && g_cfg.nodeIdOverride <= 250)
           ? g_cfg.nodeIdOverride : defaultId;

  g_myBootId = (uint16_t)(esp_random() & 0xFFFF);
  if (g_myBootId == 0) g_myBootId = 1;

  // Si hay RTC I2C conectado y habilitado, inicializar reloj del sistema
  uint32_t rtcEp = 0;
  if (i2cRtcGetTime(rtcEp)) {
    applyClockLocal(rtcEp, g_tzOffset);
    Serial.printf("[RTC] Hora cargada desde modulo I2C: epoch=%lu\n", (unsigned long)rtcEp);
  }

  memset(g_nodes,    0, sizeof(g_nodes));
  memset(g_dedup,    0, sizeof(g_dedup));
  memset(g_fwd,      0, sizeof(g_fwd));
  memset(g_pending,  0, sizeof(g_pending));
  memset(g_pings,    0, sizeof(g_pings));
  memset(&g_stats,   0, sizeof(g_stats));
  memset(&g_localTel, 0, sizeof(g_localTel));
  g_stats.avgRssi = -127;

  Serial.printf("[ID] Nodo #%u | Nombre=\"%s\" | Pol=0x%02X | BootID=0x%04X\n",
                g_myId, g_cfg.nodeName, g_cfg.policyFlags, g_myBootId);
}

bool meshBegin() {
#if ENABLE_MESH_CRYPTO
  cryptoMeshInit();
#endif
  if (storageHasSd()) g_syncedOnce = true;
  qRxRaw            = xQueueCreate(20, sizeof(RawRxItem));
  qCmd              = xQueueCreate(8,  sizeof(NetCmd));
  qTx[QOS_CRITICAL] = xQueueCreate(6,  sizeof(MeshFrame));
  qTx[QOS_HIGH]     = xQueueCreate(10, sizeof(MeshFrame));
  qTx[QOS_NORMAL]   = xQueueCreate(14, sizeof(MeshFrame));

  if (!transportBegin(MESH_WIFI_CHANNEL, onRadioRx, onRadioTx)) return false;

  sendBeacon();
  g_lastBeaconMs = millis();
  return true;
}

bool meshPublishTelemetry(const TelemetryPayload &tel) {
  TelemetryPayload t = tel;
  t.txPdr_x10 = computeLocalPdrX10();

  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    g_localTel = t;
    pushHistTemp(g_localHistTemp, g_localHistCount, t.temp_c100);
    xSemaphoreGive(muxNet);
  }

  // Respetar permiso POL_TELEMETRY y horario programado
  if (!(g_cfg.policyFlags & POL_TELEMETRY) || !meshIsScheduleActive()) {
    return true;
  }

  uint16_t seq = nextSeq();
  StorageRecord rec = {};
  rec.nodeId = g_myId; rec.seq = seq; rec.data = t;
  storageLogCsv(rec);

  MeshFrame f = {};
  f.hdr.magic     = MESH_MAGIC;
  f.hdr.version   = MESH_PROTO_VERSION;
  f.hdr.type      = PKT_TELEMETRY;
  f.hdr.qos       = QOS_NORMAL;
  f.hdr.originId  = g_myId;
  f.hdr.lastHopId = g_myId;
  f.hdr.dstId     = MESH_DST_BROADCAST;
  f.hdr.ttl       = MESH_MAX_TTL;
  f.hdr.bootId    = g_myBootId;
  f.hdr.seq       = seq;
  memcpy(f.payload, &t, sizeof(t));
  f.payloadLen = sizeof(t);

  dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);

  bool isolated = false;
  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(50)) == pdTRUE) {
    refreshTopologyStatsUnlocked();
    isolated = (g_stats.directNeighbors == 0);
    if (isolated) g_stats.buffered++;
    xSemaphoreGive(muxNet);
  }
  if (isolated) storageBuffer(rec);

  return enqueueTx(f);
}

bool meshSendChat(const char *fromCarnet, const char *toCarnet,
                  const char *senderName, const char *text, bool isSos) {
  if (!text || !text[0] || !qCmd) return false;
  if (!(g_cfg.policyFlags & POL_CHAT_TX)) return false;

  NetCmd cmd = {};
  cmd.type  = CMD_SEND_CHAT;
  cmd.isSos = isSos;
  if (fromCarnet) strncpy(cmd.fromCarnet, fromCarnet, CARNET_LEN - 1);
  if (toCarnet)   strncpy(cmd.toCarnet,   toCarnet,   CARNET_LEN - 1);
  if (senderName) strncpy(cmd.senderName, senderName, NODE_NAME_LEN - 1);
  strncpy(cmd.text, text, CHAT_TEXT_LEN - 1);
  return xQueueSend(qCmd, &cmd, pdMS_TO_TICKS(50)) == pdTRUE;
}

bool meshBroadcastUser(const char *carnet, const char *name, uint32_t passHash,
                       uint8_t perms, bool active) {
  if (!carnet || !carnet[0] || !qCmd) return false;
  if (active && (!name || !name[0])) return false;
  NetCmd cmd = {};
  cmd.type = CMD_SEND_USER;
  strncpy(cmd.userCmd.carnet, carnet, CARNET_LEN - 1);
  if (name) strncpy(cmd.userCmd.name, name, NODE_NAME_LEN - 1);
  cmd.userCmd.passHash = passHash;
  cmd.userCmd.flags    = (active ? 1U : 0U) | ((uint16_t)((perms & 0x0F) | UPERM_EXPLICIT_BIT) << 8);
  return xQueueSend(qCmd, &cmd, pdMS_TO_TICKS(50)) == pdTRUE;
}

bool meshRequestHubSync() {
  if (!qCmd) return false;
  NetCmd cmd = {};
  cmd.type = CMD_SEND_SYNC_REQ;
  return xQueueSend(qCmd, &cmd, pdMS_TO_TICKS(50)) == pdTRUE;
}

bool meshIsSynced() {
  return g_syncedOnce || storageHasSd();
}

uint8_t meshSdHubNodeId() {
  if (storageHasSd()) return g_myId;
  return g_sdHubId;
}

uint16_t meshTriggerPing() {
  if (!qCmd) return 0;
  NetCmd cmd = {};
  cmd.type = CMD_SEND_PING;
  xQueueSend(qCmd, &cmd, pdMS_TO_TICKS(50));
  return g_lastPingId + 1;
}

bool meshSendAdminCmd(uint8_t targetId, const AdminCmdPayload &adminCmd) {
  if (!qCmd) return false;
  NetCmd cmd = {};
  cmd.type     = CMD_SEND_ADMIN;
  cmd.dstId    = targetId;
  cmd.adminCmd = adminCmd;
  cmd.adminCmd.adminSecret = MESH_ADMIN_SECRET;
  return xQueueSend(qCmd, &cmd, pdMS_TO_TICKS(80)) == pdTRUE;
}

bool meshSyncTime(uint32_t unixEpoch, int16_t tzOffsetMin, bool broadcastMesh) {
  if (unixEpoch < 1700000000UL) return false;
  applyClockLocal(unixEpoch, tzOffsetMin);
  if (broadcastMesh && qCmd) {
    NetCmd cmd = {};
    cmd.type = CMD_SEND_TIME;
    cmd.timeCmd.unixEpoch   = unixEpoch;
    cmd.timeCmd.tzOffsetMin = tzOffsetMin;
    xQueueSend(qCmd, &cmd, pdMS_TO_TICKS(50));
  }
  return true;
}

/* ------------------------------------------------------------------ */
void meshTick() {
  uint32_t now = millis();

  if (g_rebootPend && (int32_t)(now - g_rebootAtMs) >= 0) {
    ESP.restart();
  }

  // Servicio no bloqueante del transceptor LoRa SX1276 + LED indicador
  transportTick();

  // 0. Comandos desde API REST / BLE
  NetCmd cmd;
  while (qCmd && xQueueReceive(qCmd, &cmd, 0) == pdTRUE) {
    if      (cmd.type == CMD_SEND_CHAT)     execSendChat(cmd);
    else if (cmd.type == CMD_SEND_PING)     execSendPing();
    else if (cmd.type == CMD_SEND_BEACON)   sendBeacon();
    else if (cmd.type == CMD_SEND_ADMIN)    execSendAdmin(cmd.dstId, cmd.adminCmd);
    else if (cmd.type == CMD_SEND_TIME)     execSendTime(cmd.timeCmd);
    else if (cmd.type == CMD_SEND_USER)     execSendUserSync(cmd.userCmd);
    else if (cmd.type == CMD_SEND_SYNC_REQ) execSendSyncReq();
  }

  // 1. Tramas entrantes (descifrado + verificacion AES-256-GCM)
  RawRxItem raw;
  uint8_t rxGuard = 0;
  while (qRxRaw && xQueueReceive(qRxRaw, &raw, 0) == pdTRUE && ++rxGuard <= 8) {
    MeshFrame rx = {};
#if ENABLE_MESH_CRYPTO
    if (!cryptoMeshOpen(raw.data, raw.len, rx)) {
      if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(30)) == pdTRUE) {
        g_stats.authFailed++;
        xSemaphoreGive(muxNet);
      }
      continue;
    }
#else
    memcpy(&rx.hdr, raw.data, sizeof(MeshHeader));
    rx.payloadLen = (raw.len > sizeof(MeshHeader)) ? (uint16_t)(raw.len - sizeof(MeshHeader)) : 0;
    if (rx.payloadLen > MAX_PAYLOAD_LEN) rx.payloadLen = MAX_PAYLOAD_LEN;
    if (rx.payloadLen > 0) memcpy(rx.payload, raw.data + sizeof(MeshHeader), rx.payloadLen);
#endif
    rx.rxRssi = raw.rssi;
    handleIncomingFrame(rx);
  }

  // 2. Reenvios con jitter vencido
  for (int i = 0; i < FWD_BUF_SIZE; i++) {
    if (g_fwd[i].active && (int32_t)(now - g_fwd[i].sendAtMs) >= 0) {
      if (enqueueTx(g_fwd[i].frame)) {
        if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(30)) == pdTRUE) {
          g_stats.relayed++;
          xSemaphoreGive(muxNet);
        }
      }
      g_fwd[i].active = false;
    }
  }

  // 3. Reintentos QoS (Chat, SOS, Admin)
  for (int i = 0; i < PENDING_QOS_SIZE; i++) {
    if (!g_pending[i].active || (int32_t)(now - g_pending[i].nextRetryMs) < 0) continue;

    if (g_pending[i].gotExplicitAck &&
        (g_pending[i].frame.hdr.type != PKT_CHAT || g_pending[i].frame.hdr.qos != QOS_CRITICAL)) {
      g_pending[i].active = false;
      continue;
    }

    if (g_pending[i].retriesLeft > 0) {
      g_pending[i].retriesLeft--;
      g_pending[i].nextRetryMs = now + QOS_ACK_TIMEOUT_MS + random(20, 90);
      enqueueTx(g_pending[i].frame);
      if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(30)) == pdTRUE) {
        g_stats.retries++;
        xSemaphoreGive(muxNet);
      }
    } else {
      if (g_pending[i].frame.hdr.type == PKT_CHAT &&
          !g_pending[i].gotExplicitAck && !g_pending[i].gotPassiveAck) {
        chatMarkState(g_myId, g_myBootId, g_pending[i].frame.hdr.seq, MSG_FAILED, false);
      }
      g_pending[i].active = false;
    }
  }

  // 4. Despachador estricto por prioridad QoS (0 > 1 > 2)
  MeshFrame out;
  uint8_t txBudget = 3;
  while (txBudget > 0) {
    bool found = false;
    for (uint8_t q = 0; q < 3; q++) {
      if (qTx[q] && xQueueReceive(qTx[q], &out, 0) == pdTRUE) {
        uint8_t wire[250];
        size_t totalLen = 0;
#if ENABLE_MESH_CRYPTO
        totalLen = cryptoMeshSeal(out, wire, sizeof(wire));
#else
        totalLen = sizeof(MeshHeader) + out.payloadLen;
        if (totalLen <= sizeof(wire)) {
          memcpy(wire, &out.hdr, sizeof(MeshHeader));
          if (out.payloadLen > 0) memcpy(wire + sizeof(MeshHeader), out.payload, out.payloadLen);
        } else {
          totalLen = 0;
        }
#endif
        if (totalLen > 0 && transportBroadcast(wire, totalLen)) {
          if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(30)) == pdTRUE) {
            g_stats.txByQos[q]++;
            xSemaphoreGive(muxNet);
          }
        }
        found = true;
        txBudget--;
        break;
      }
    }
    if (!found) break;
  }

  // 5. Beacon periodico
  if (now - g_lastBeaconMs >= BEACON_PERIOD_MS) {
    g_lastBeaconMs = now;
    sendBeacon();
  }

  // 5b. Sonda RF rapida del Modo Instalacion (600 ms en ESP-NOW | 1100 ms con LoRa 915 MHz)
  if (g_instActive) {
    LoraStatus lsInst;
    transportGetLoraStatus(lsInst);
    uint32_t probePeriod = lsInst.detected ? INSTALL_PROBE_LORA_MS : INSTALL_PROBE_MS;
    int8_t   noReplyRssi = lsInst.detected ? -126 : -105;

    if (now - g_instTouchMs >= INSTALL_IDLE_OFF_MS) {
      g_instActive  = false;
      g_instCurOpen = false;
    } else if (now - g_instLastTxMs >= probePeriod) {
      // Cerrar muestra anterior en la ventana deslizante
      if (g_instCurOpen && xSemaphoreTake(muxNet, pdMS_TO_TICKS(50)) == pdTRUE) {
        g_instCur.valid = true;
        g_instWin[g_instHead] = g_instCur;
        g_instHead = (g_instHead + 1) % INSTALL_WIN_LEN;
        if (g_instCount < INSTALL_WIN_LEN) g_instCount++;
        xSemaphoreGive(muxNet);
      }

      // Auto-sincronizacion automatica al alcanzar enlace estable durante Instalacion
      if (g_instCount >= 3 && !g_syncedOnce && (now - g_lastSyncReqMs >= 5000UL)) {
        InstallReport tmpRep;
        meshInstallGetReport(tmpRep);
        if (tmpRep.verdict >= 2 || (tmpRep.replies >= 3 && tmpRep.pdrPct >= 75)) {
          execSendSyncReq();
        }
      }

      // Iniciar nueva sonda rapida
      g_instLastTxMs = now;
      g_instProbeId  = nextSeq();
      memset(&g_instCur, 0, sizeof(g_instCur));
      g_instCur.rssi = noReplyRssi;
      g_instCurOpen  = true;

      MeshFrame f = {};
      f.hdr.magic     = MESH_MAGIC;
      f.hdr.version   = MESH_PROTO_VERSION;
      f.hdr.type      = PKT_PING;
      f.hdr.qos       = QOS_HIGH;
      f.hdr.originId  = g_myId;
      f.hdr.lastHopId = g_myId;
      f.hdr.dstId     = MESH_DST_BROADCAST;
      f.hdr.ttl       = MESH_MAX_TTL;
      f.hdr.bootId    = g_myBootId;
      f.hdr.seq       = g_instProbeId;

      PingPayload p = {};
      p.pingId   = g_instProbeId;
      p.originMs = now;
      memcpy(f.payload, &p, sizeof(p));
      f.payloadLen = sizeof(p);

      dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
      enqueueTx(f);
    }
  }

  // 6. Store-and-forward suave
  if (now - g_lastFlushMs >= 300UL && storagePending() > 0) {
    bool hasNeighbors = false;
    if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(30)) == pdTRUE) {
      refreshTopologyStatsUnlocked();
      hasNeighbors = (g_stats.directNeighbors > 0);
      xSemaphoreGive(muxNet);
    }
    if (hasNeighbors) {
      g_lastFlushMs = now;
      StorageRecord oldRec;
      if (storagePop(oldRec)) {
        MeshFrame f = {};
        f.hdr.magic     = MESH_MAGIC;
        f.hdr.version   = MESH_PROTO_VERSION;
        f.hdr.type      = PKT_TELEMETRY;
        f.hdr.qos       = QOS_NORMAL;
        f.hdr.originId  = g_myId;
        f.hdr.lastHopId = g_myId;
        f.hdr.dstId     = MESH_DST_BROADCAST;
        f.hdr.ttl       = MESH_MAX_TTL;
        f.hdr.flags     = MFLAG_REPLAYED;
        f.hdr.bootId    = g_myBootId;
        f.hdr.seq       = nextSeq();
        memcpy(f.payload, &oldRec.data, sizeof(oldRec.data));
        f.payloadLen = sizeof(oldRec.data);

        dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
        if (enqueueTx(f)) {
          if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(30)) == pdTRUE) {
            g_stats.replayed++;
            xSemaphoreGive(muxNet);
          }
        }
      }
    }
  }

  // 6b. Watchdog de caidas en SD Hub (cada 2 s): detecta que semilla se cayo y guarda su cursor
  if (storageHasSd() && (now - g_lastOfflineChkMs >= 2000UL)) {
    g_lastOfflineChkMs = now;
    uint16_t sdMsgs  = storageSavedMsgCount();
    uint8_t  sdUsers = storageUserCount();
    uint8_t  ids[MAX_MESH_NODES];
    uint32_t seen[MAX_MESH_NODES];
    uint16_t nodeMsgs[MAX_MESH_NODES];
    uint8_t  nodeUsrs[MAX_MESH_NODES];
    uint8_t  cnt = 0;

    if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(40)) == pdTRUE) {
      for (int i = 0; i < MAX_MESH_NODES; i++) {
        if (g_nodes[i].active && g_nodes[i].nodeId != 0) {
          ids[cnt]      = g_nodes[i].nodeId;
          seen[cnt]     = g_nodes[i].lastSeenMs;
          nodeMsgs[cnt] = g_nodes[i].savedMsgCount;
          nodeUsrs[cnt] = g_nodes[i].userCount;
          cnt++;
        }
      }
      xSemaphoreGive(muxNet);
    }

    for (uint8_t i = 0; i < cnt; i++) {
      NodeSyncCursor cur = {};
      bool exists = storageGetCursor(ids[i], cur);
      uint16_t realNodeMsgs = (nodeMsgs[i] <= sdMsgs) ? nodeMsgs[i] : sdMsgs;
      if (!exists) {
        cur.nodeId        = ids[i];
        cur.isOffline     = 0;
        cur.lastMsgIdx    = realNodeMsgs;
        cur.offlineAtIdx  = 0;
        cur.lastUserCount = nodeUsrs[i];
      }
      bool dropped = (now - seen[i]) >= NODE_OFFLINE_MS;
      if (dropped) {
        if (!cur.isOffline) {
          cur.isOffline    = 1;
          cur.offlineAtIdx = cur.lastMsgIdx;
          storageUpdateCursor(cur, true); // guarda en /semilla/cursors.bin de la MicroSD
          Serial.printf("[SD-HUB] Semilla #%u CAIDA detectada -> cursor fijado en msg #%u (respaldando delta en SD)\n",
                        cur.nodeId, (unsigned)cur.offlineAtIdx);
        }
      } else if (!cur.isOffline && !isNodePendingSync(ids[i])) {
        // Semilla en linea: actualizar cursor con el conteo REAL confirmado por su beacon
        if (cur.lastMsgIdx != realNodeMsgs || cur.lastUserCount != nodeUsrs[i] || !exists) {
          cur.lastMsgIdx    = realNodeMsgs;
          cur.lastUserCount = nodeUsrs[i];
          storageUpdateCursor(cur, false);
        }
      }
    }
  }

  // 6c. Despachador de cola delta (sin bombardear la red: solo cuentas/mensajes faltantes al nodo caido)
  if (!g_hubSyncActive) {
    for (int i = 0; i < SYNC_QUEUE_SIZE; i++) {
      if (g_syncQueue[i].active) {
        SyncJob job = g_syncQueue[i];
        g_syncQueue[i].active = false;
        g_hubSyncTarget = job.targetId;
        g_hubUserTotal  = job.sendUsers ? storageListUsers(g_hubUsers, MAX_USERS_CACHE) : 0;
        g_hubUserIdx    = 0;
        g_hubMsgCurIdx  = job.fromMsgIdx;
        g_hubMsgEndIdx  = job.toMsgIdx;
        g_hubSyncActive = (g_hubUserTotal > 0 || g_hubMsgCurIdx < g_hubMsgEndIdx);
        g_hubNextStepMs = now + (storageHasSd() ? 90UL : (uint32_t)random(180, 420));
        if (g_hubSyncActive) {
          Serial.printf("[SYNC-HUB] Iniciando envio dirigido a N#%u (%u cuentas, %u msgs desde #%u)\n",
                        g_hubSyncTarget, (unsigned)g_hubUserTotal,
                        (unsigned)(g_hubMsgEndIdx > g_hubMsgCurIdx ? g_hubMsgEndIdx - g_hubMsgCurIdx : 0),
                        (unsigned)g_hubMsgCurIdx);
          break;
        }
      }
    }
  }

  if (g_hubSyncActive && (int32_t)(now - g_hubNextStepMs) >= 0) {
    g_hubNextStepMs = now + 160UL;
    if (g_hubUserIdx < g_hubUserTotal) {
      UserSyncPayload u = {};
      strncpy(u.carnet, g_hubUsers[g_hubUserIdx].carnet, CARNET_LEN - 1);
      strncpy(u.name,   g_hubUsers[g_hubUserIdx].name,   NODE_NAME_LEN - 1);
      u.passHash = g_hubUsers[g_hubUserIdx].passHash;
      uint8_t p  = g_hubUsers[g_hubUserIdx].perms;
      if ((p & UPERM_EXPLICIT_BIT) == 0) p = UPERM_DEFAULT | UPERM_EXPLICIT_BIT;
      u.flags    = 1U | ((uint16_t)p << 8);
      // Cuentas por broadcast para mantener a toda la malla coherente
      execSendUserSync(u, MESH_DST_BROADCAST, false);
      g_hubUserIdx++;
    } else if (g_hubMsgCurIdx < g_hubMsgEndIdx) {
      SavedMessage sm = {};
      if (storageReadMessageAt(g_hubMsgCurIdx, sm)) {
        MeshFrame f = {};
        f.hdr.magic     = MESH_MAGIC;
        f.hdr.version   = MESH_PROTO_VERSION;
        f.hdr.type      = PKT_CHAT;
        f.hdr.qos       = QOS_NORMAL;
        // Encabezado fresco del Hub para cruzar saltos intermedios sin que g_dedup lo descarte
        f.hdr.originId  = g_myId;
        f.hdr.lastHopId = g_myId;
        f.hdr.dstId     = g_hubSyncTarget; // dirigido SOLO a la semilla que se cayo!
        f.hdr.ttl       = MESH_MAX_TTL;
        f.hdr.bootId    = g_myBootId;
        f.hdr.seq       = nextSeq();

        ChatPayload c = {};
        strncpy(c.fromCarnet, sm.fromCarnet, CARNET_LEN - 1);
        strncpy(c.toCarnet,   sm.toCarnet,   CARNET_LEN - 1);
        strncpy(c.senderName, sm.senderName, NODE_NAME_LEN - 1);
        strncpy(c.text,       sm.text,       CHAT_TEXT_LEN - 1);
        c.isSos  = sm.isSos;
        c.isSync = 1;
        memcpy(f.payload, &c, sizeof(c));
        f.payloadLen = sizeof(c);
        dedupCheckAndAdd(f.hdr.originId, f.hdr.bootId, f.hdr.seq);
        enqueueTx(f);
      }
      g_hubMsgCurIdx++;
    } else {
      if (storageHasSd() && g_hubSyncTarget != MESH_DST_BROADCAST) {
        NodeSyncCursor cur = {};
        storageGetCursor(g_hubSyncTarget, cur);
        cur.nodeId        = g_hubSyncTarget;
        cur.isOffline     = 0;
        cur.lastMsgIdx    = g_hubMsgEndIdx;
        cur.lastUserCount = storageUserCount();
        storageUpdateCursor(cur, true);
      }
      Serial.printf("[SYNC-HUB] Semilla #%u sincronizada al dia (cursor=#%u).\n",
                    g_hubSyncTarget, (unsigned)g_hubMsgEndIdx);
      g_hubSyncActive = false;
    }
  }
}

/* --- Getters y Snapshots Thread-Safe --------------------------------- */
uint8_t  meshMyId()     { return g_myId; }
uint16_t meshMyBootId() { return g_myBootId; }

void meshGetMyName(char *outBuf, size_t maxLen) {
  if (!outBuf || maxLen == 0) return;
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(50)) == pdTRUE) {
    strncpy(outBuf, g_cfg.nodeName, maxLen - 1);
    outBuf[maxLen - 1] = '\0';
    xSemaphoreGive(muxNet);
  } else {
    snprintf(outBuf, maxLen, "Semilla-%u", g_myId);
  }
}

void meshGetMacStr(char *outBuf, size_t maxLen) {
  snprintf(outBuf, maxLen, "%02X:%02X:%02X:%02X:%02X:%02X",
           g_myMac[0], g_myMac[1], g_myMac[2], g_myMac[3], g_myMac[4], g_myMac[5]);
}

void meshGetConfig(NodeConfig &out) {
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    out = g_cfg;
    xSemaphoreGive(muxNet);
  } else {
    memset(&out, 0, sizeof(out));
  }
}

void meshUpdateAuthConfig(const char *adminPass, const char *viewerPass, bool requireLogin) {
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(100)) == pdTRUE) {
    if (adminPass && strlen(adminPass) >= 4) {
      strncpy(g_cfg.adminPass, adminPass, sizeof(g_cfg.adminPass) - 1);
      g_cfg.adminPass[sizeof(g_cfg.adminPass) - 1] = '\0';
    }
    if (viewerPass && strlen(viewerPass) >= 4) {
      strncpy(g_cfg.viewerPass, viewerPass, sizeof(g_cfg.viewerPass) - 1);
      g_cfg.viewerPass[sizeof(g_cfg.viewerPass) - 1] = '\0';
    }
    g_cfg.requireLogin = requireLogin;
    storageSaveConfig(g_cfg);
    xSemaphoreGive(muxNet);
  }
}

void meshGetStats(MeshStats &out) {
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    refreshTopologyStatsUnlocked();
    out = g_stats;
    xSemaphoreGive(muxNet);
  } else {
    memset(&out, 0, sizeof(out));
  }
}

void meshGetLocalTelemetry(TelemetryPayload &out,
                           int16_t *histTempOut, uint8_t *histCountOut) {
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) == pdTRUE) {
    out = g_localTel;
    if (histTempOut && histCountOut) {
      *histCountOut = g_localHistCount;
      memcpy(histTempOut, g_localHistTemp, g_localHistCount * sizeof(int16_t));
    }
    xSemaphoreGive(muxNet);
  }
}

uint8_t meshSnapshotNodes(NodeRecord *outArr, uint8_t maxCount) {
  if (!outArr || maxCount == 0 || !muxNet) return 0;
  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(100)) != pdTRUE) return 0;
  uint8_t n = 0;
  for (int i = 0; i < MAX_MESH_NODES && n < maxCount; i++) {
    if (g_nodes[i].active) outArr[n++] = g_nodes[i];
  }
  xSemaphoreGive(muxNet);
  return n;
}

uint8_t meshSnapshotPings(PingResult *outArr, uint8_t maxCount, uint16_t *pingIdOut) {
  if (!outArr || maxCount == 0 || !muxNet) return 0;
  if (xSemaphoreTake(muxNet, pdMS_TO_TICKS(100)) != pdTRUE) return 0;
  if (pingIdOut) *pingIdOut = g_lastPingId;
  uint8_t n = 0;
  for (int i = 0; i < MAX_MESH_NODES && n < maxCount; i++) {
    if (g_pings[i].active) outArr[n++] = g_pings[i];
  }
  xSemaphoreGive(muxNet);
  return n;
}

/* --- API de Modo Instalacion / Site-Survey RF en vivo ---------------- */
void meshInstallSetActive(bool enabled) {
  if (muxNet && xSemaphoreTake(muxNet, pdMS_TO_TICKS(100)) == pdTRUE) {
    if (enabled && !g_instActive) {
      memset(g_instWin, 0, sizeof(g_instWin));
      memset(&g_instCur, 0, sizeof(g_instCur));
      g_instHead     = 0;
      g_instCount    = 0;
      g_instCurOpen  = false;
      g_instLastTxMs = 0;
    }
    g_instActive  = enabled;
    g_instTouchMs = millis();
    if (!enabled) g_instCurOpen = false;
    xSemaphoreGive(muxNet);
  }
}

void meshInstallTouch() {
  if (g_instActive) g_instTouchMs = millis();
}

void meshInstallGetReport(InstallReport &out) {
  memset(&out, 0, sizeof(out));
  out.lastRssi = -127;
  out.avgRssi  = -127;
  strncpy(out.anchorName, "Ninguno", sizeof(out.anchorName) - 1);

  if (!muxNet || xSemaphoreTake(muxNet, pdMS_TO_TICKS(80)) != pdTRUE) return;

  out.active = g_instActive;
  uint8_t cnt = g_instCount;
  // Incluir muestra en curso si ya recibio respuesta para respuesta instantanea
  bool includeCur = (g_instCurOpen && g_instCur.gotReply);

  LoraStatus lsRep;
  transportGetLoraStatus(lsRep);
  bool loraMode = lsRep.detected;
  int8_t floorSentinel = loraMode ? -126 : -105;

  int32_t rssiSum = 0, rttSum = 0;
  int8_t  minR = 0, maxR = -127;
  uint8_t replies = 0;
  uint8_t lastAnchor = 0, lastHops = 0;
  int8_t  lastRssi = floorSentinel;

  uint8_t start = (cnt < INSTALL_WIN_LEN) ? 0 : g_instHead;
  for (uint8_t i = 0; i < cnt; i++) {
    uint8_t idx = (start + i) % INSTALL_WIN_LEN;
    const InstallSample &s = g_instWin[idx];
    out.rssiHist[out.histCount++] = s.gotReply ? s.rssi : floorSentinel;
    if (s.gotReply) {
      replies++;
      rssiSum += s.rssi;
      rttSum  += s.rttMs;
      if (replies == 1 || s.rssi < minR) minR = s.rssi;
      if (replies == 1 || s.rssi > maxR) maxR = s.rssi;
      lastRssi   = s.rssi;
      lastAnchor = s.anchorId;
      lastHops   = s.hops;
    }
  }

  uint8_t totalSamples = cnt;
  if (includeCur) {
    totalSamples++;
    replies++;
    rssiSum += g_instCur.rssi;
    rttSum  += g_instCur.rttMs;
    if (replies == 1 || g_instCur.rssi < minR) minR = g_instCur.rssi;
    if (replies == 1 || g_instCur.rssi > maxR) maxR = g_instCur.rssi;
    lastRssi   = g_instCur.rssi;
    lastAnchor = g_instCur.anchorId;
    lastHops   = g_instCur.hops;
    if (out.histCount < INSTALL_WIN_LEN) {
      out.rssiHist[out.histCount++] = g_instCur.rssi;
    } else {
      memmove(out.rssiHist, out.rssiHist + 1, INSTALL_WIN_LEN - 1);
      out.rssiHist[INSTALL_WIN_LEN - 1] = g_instCur.rssi;
    }
  }

  out.samples = totalSamples;
  out.replies = replies;
  out.pdrPct  = (totalSamples > 0) ? (uint8_t)((replies * 100U) / totalSamples) : 0;

  if (replies > 0) {
    out.lastRssi   = lastRssi;
    out.avgRssi    = (int8_t)(rssiSum / replies);
    out.jitterDb   = (uint8_t)((maxR > minR) ? (maxR - minR) : 0);
    out.avgRttMs   = (uint16_t)(rttSum / replies);
    out.anchorId   = lastAnchor;
    out.anchorHops = lastHops;
    NodeRecord *an = findOrAllocNodeUnlocked(lastAnchor);
    if (an) {
      strncpy(out.anchorName, an->name, sizeof(out.anchorName) - 1);
    } else {
      snprintf(out.anchorName, sizeof(out.anchorName), "Semilla-%u", lastAnchor);
    }

    // Indice compuesto 0..100 y veredicto calibrado automaticamente por tecnologia RF
    if (loraMode) {
      // Escala LoRa SX1276 915 MHz (SF7 BW125: sensibilidad real hasta -123 dBm)
      int rssiScore = constrain(((int)out.avgRssi + 122) * 100 / 62, 0, 100);
      out.score = (uint8_t)((rssiScore * 60 + (int)out.pdrPct * 40) / 100);

      if (out.pdrPct < 55 || out.avgRssi <= -114) {
        out.verdict = 0;  // SIN ENLACE / BORDE DEL PISO DE RUIDO LORA
      } else if (out.pdrPct < 80 || out.avgRssi <= -103 || out.jitterDb > 18) {
        out.verdict = 1;  // LIMITE / INESTABLE — acércate unos metros
      } else if (out.pdrPct >= 90 && out.avgRssi > -82 && out.anchorHops == 0) {
        out.verdict = 3;  // EXCELENTE — muy cerca, puedes alejarte mucho mas
      } else {
        out.verdict = 2;  // OPTIMO — punto ideal para instalar en LoRa 915 MHz!
      }
    } else {
      // Escala ESP-NOW 2.4 GHz (Wi-Fi 802.11b 1 Mbps: piso util ~-90 dBm)
      int rssiScore = constrain(((int)out.avgRssi + 95) * 100 / 45, 0, 100);
      out.score = (uint8_t)((rssiScore * 60 + (int)out.pdrPct * 40) / 100);

      if (out.pdrPct < 60 || out.avgRssi <= -85) {
        out.verdict = 0;  // SIN ENLACE / DEMASIADO LEJOS
      } else if (out.pdrPct < 85 || out.avgRssi <= -77 || out.jitterDb > 15) {
        out.verdict = 1;  // LIMITE / INESTABLE — acércate unos metros
      } else if (out.pdrPct >= 90 && out.avgRssi > -62 && out.anchorHops == 0) {
        out.verdict = 3;  // EXCELENTE — muy cerca, puedes alejarte mas
      } else {
        out.verdict = 2;  // OPTIMO — punto ideal para instalar!
      }
    }
  } else {
    out.score   = 0;
    out.verdict = 0;
  }

  xSemaphoreGive(muxNet);
}
