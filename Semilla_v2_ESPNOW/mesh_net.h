/* =====================================================================
 *  mesh_net.h  —  Malla Descentralizada + QoS + Admin Remoto (v2.1)
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"
#include "storage.h"

#define NODE_HIST_LEN  16

typedef struct {
  bool             active;
  uint8_t          nodeId;
  char             name[NODE_NAME_LEN];
  uint32_t         lastSeenMs;
  uint32_t         directSeenMs;
  uint32_t         lastTelMs;
  int8_t           rssi;
  int8_t           directRssi;
  uint8_t          hops;
  uint8_t          viaNodeId;
  uint32_t         uptime_s;
  uint8_t          vbat_x50;
  uint8_t          neighborCount;
  uint16_t         txPdr_x10;
  uint8_t          linkIds[TOPO_MAX_LINKS];
  int8_t           linkRssi[TOPO_MAX_LINKS];
  uint8_t          policyFlags;
  uint8_t          i2cMask;
  uint16_t         schedStartMin;
  uint16_t         schedEndMin;
  bool             scheduleActive;
  bool             hasRtc;
  bool             hasTelemetry;
  uint16_t         lastSeq;
  TelemetryPayload tel;
  int16_t          histTemp[NODE_HIST_LEN];
  int8_t           histRssi[NODE_HIST_LEN];
  uint8_t          histCount;
} NodeRecord;

typedef struct {
  bool     active;
  uint8_t  nodeId;
  char     name[NODE_NAME_LEN];
  uint16_t rttMs;
  uint8_t  hops;
  int8_t   rssi;
} PingResult;

void     meshInitIdentity();
bool     meshBegin();
void     meshTick();

bool     meshPublishTelemetry(const TelemetryPayload &tel);
bool     meshSendChat(const char *text, bool isSos, uint8_t dstId = MESH_DST_BROADCAST);
uint16_t meshTriggerPing();

// Administracion remota y sincronizacion de hora (Modo Administrador)
bool     meshSendAdminCmd(uint8_t targetId, const AdminCmdPayload &cmd);
bool     meshSyncTime(uint32_t unixEpoch, int16_t tzOffsetMin, bool broadcastMesh = true);
bool     meshHasValidTime();
uint32_t meshNowEpoch();
int16_t  meshTzOffsetMin();
bool     meshIsScheduleActive();

// Configuracion e identidad local (thread-safe)
uint8_t  meshMyId();
uint16_t meshMyBootId();
void     meshGetMyName(char *outBuf, size_t maxLen);
void     meshGetMacStr(char *outBuf, size_t maxLen);
void     meshGetConfig(NodeConfig &out);
void     meshUpdateAuthConfig(const char *adminPass, const char *viewerPass, bool requireLogin);

// Snapshots Thread-Safe para API REST y logs
void     meshGetStats(MeshStats &out);
void     meshGetLocalTelemetry(TelemetryPayload &out,
                               int16_t *histTempOut, uint8_t *histCountOut);
uint8_t  meshSnapshotNodes(NodeRecord *outArr, uint8_t maxCount);
uint8_t  meshSnapshotPings(PingResult *outArr, uint8_t maxCount, uint16_t *pingIdOut);
