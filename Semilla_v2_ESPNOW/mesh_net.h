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
  bool             hasSdHub;
  uint8_t          userCount;
  uint16_t         savedMsgCount;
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

#define INSTALL_WIN_LEN  20

typedef struct {
  bool     active;
  uint8_t  samples;              // muestras recolectadas (0..20)
  uint8_t  replies;              // cuantas recibieron respuesta
  uint8_t  pdrPct;               // 0..100% en ventana deslizante
  int8_t   lastRssi;             // ultimo RSSI dBm (-127 si sin enlace)
  int8_t   avgRssi;              // promedio dBm de respuestas validas
  uint8_t  jitterDb;             // variacion (max - min) dB -> estabilidad
  uint16_t avgRttMs;             // latencia promedio ms
  uint8_t  anchorId;             // nodo ancla mas fuerte que respondio
  char     anchorName[NODE_NAME_LEN];
  uint8_t  anchorHops;           // 0 = directo, >=1 = multi-salto
  uint8_t  score;                // 0..100 indice compuesto de calidad
  uint8_t  verdict;              // 0=NO_LINK, 1=LIMIT, 2=OPTIMAL, 3=EXCELLENT
  int8_t   rssiHist[INSTALL_WIN_LEN];
  uint8_t  histCount;
} InstallReport;

void     meshInitIdentity();
bool     meshBegin();
void     meshTick();

bool     meshPublishTelemetry(const TelemetryPayload &tel);
bool     meshSendChat(const char *fromCarnet, const char *toCarnet,
                      const char *senderName, const char *text, bool isSos);
bool     meshBroadcastUser(const char *carnet, const char *name, uint32_t passHash,
                           uint8_t perms = UPERM_DEFAULT, bool active = true);
bool     meshRequestHubSync();
bool     meshIsSynced();
uint8_t  meshSdHubNodeId();     // 0 = ninguno detectado, o ID del nodo con MicroSD
uint16_t meshTriggerPing();

// Modo Instalacion / Site-Survey RF en vivo (sonda rapida cada 600 ms)
void     meshInstallSetActive(bool enabled);
void     meshInstallTouch();   // mantiene viva la sonda mientras la App consulta
void     meshInstallGetReport(InstallReport &out);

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
