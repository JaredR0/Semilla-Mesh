/* =====================================================================
 *  packet.h  —  Protocolo Semilla v3.0 (QoS + Admin + Cuentas/DM + SD Sync)
 *  Todos los paquetes caben en <= 240 B (ESP-NOW y futuro LoRa SX1262)
 * ===================================================================== */
#pragma once
#include <stdint.h>
#include <stddef.h>

#define MESH_MAGIC            0x53     // 'S' de Semilla
#define MESH_PROTO_VERSION    3
#define MESH_DST_BROADCAST    0xFF

#define NODE_NAME_LEN         16       // 15 chars + '\0'
#define CARNET_LEN            14       // 13 chars + '\0' (ej. "1045222")
#define CHAT_TEXT_LEN         150      // 149 chars + '\0'
#define MAX_PAYLOAD_LEN       224      // 14 header + 224 = 238 B <= 250 B
#define TOPO_MAX_LINKS        4

/* --- Tipos de paquete ------------------------------------------------ */
enum PktType : uint8_t {
  PKT_BEACON    = 1,   // descubrimiento automatico + topologia + politicas + SD hub
  PKT_TELEMETRY = 2,   // lectura de sensores (todos la reciben)
  PKT_CHAT      = 3,   // chat global o mensaje privado DM (fromCarnet -> toCarnet)
  PKT_ACK       = 4,   // confirmacion explicita QoS
  PKT_PING      = 5,   // diagnostico multi-salto y Site-Survey RF
  PKT_PONG      = 6,   // respuesta de ping
  PKT_ADMIN_CMD = 7,   // configuracion remota de cualquier nodo (Modo Admin)
  PKT_TIME_SYNC = 8,   // sincronizacion de reloj en toda la malla
  PKT_USER_SYNC = 9,   // replicacion de cuenta (carnet, nombre, passHash)
  PKT_SYNC_REQ  = 10   // solicitud al Nodo Servidor MicroSD para ponerse al corriente
};

/* --- Niveles de prioridad QoS ---------------------------------------- */
enum QosLevel : uint8_t {
  QOS_CRITICAL = 0,    // SOS y Comandos Admin: 4 reintentos + ACK
  QOS_HIGH     = 1,    // Chat/DM, ACK, Ping/Pong, TimeSync, UserSync
  QOS_NORMAL   = 2     // Telemetria, Beacons y Rafagas de sincronizacion SD
};

/* --- Flags de cabecera de malla -------------------------------------- */
#define MFLAG_NEED_ACK        0x01
#define MFLAG_IS_SOS          0x02
#define MFLAG_REPLAYED        0x04

/* --- Politicas / Permisos por nodo ----------------------------------- */
#define POL_CHAT_RX           0x01
#define POL_CHAT_TX           0x02
#define POL_RELAY             0x04
#define POL_TELEMETRY         0x08
#define POL_ALWAYS_ON         0x10
#define POL_SIM_MODE          0x20
#define POL_DEFAULT           (POL_CHAT_RX | POL_CHAT_TX | POL_RELAY | POL_TELEMETRY | POL_ALWAYS_ON)

/* --- Permisos individuales por cuenta de usuario (Carnet) ------------ */
#define UPERM_SENSORS         0x01   // Ver dashboard de sensores
#define UPERM_CHAT_GEN        0x02   // Ver chat general
#define UPERM_CHAT_TX         0x04   // Enviar mensajes (0 = solo lectura)
#define UPERM_CHAT_DM         0x08   // Ver y enviar mensajes privados (DM)
#define UPERM_EXPLICIT_BIT    0x80   // Indica permisos explicitos guardados
#define UPERM_DEFAULT         (UPERM_SENSORS | UPERM_CHAT_GEN | UPERM_CHAT_TX | UPERM_CHAT_DM)

/* --- Mascara de campos en PKT_ADMIN_CMD ------------------------------ */
#define ACMD_SET_ID           0x01
#define ACMD_SET_NAME         0x02
#define ACMD_SET_POLICY       0x04
#define ACMD_SET_SCHEDULE     0x08
#define ACMD_REBOOT           0x10
#define ACMD_CLEAR_CHAT       0x20   // Vaciar TODOS los mensajes (RAM + LittleFS + MicroSD + cursors)
#define ACMD_DEL_USER_MSGS    0x40   // Borrar todos los mensajes enviados por un carnet (newName=carnet)
#define ACMD_DEL_ONE_MSG      0x80   // Borrar un mensaje puntual (newName=fromCarnet, schedStart/End=hash32)

/* --- Mascara de sensores I2C detectados ------------------------------ */
#define I2C_DEV_AHT20         0x01
#define I2C_DEV_BME280        0x02
#define I2C_DEV_MPU6050       0x04
#define I2C_DEV_RTC           0x08
#define I2C_DEV_ADS1115       0x10
#define I2C_DEV_SEMILLA_BUS   0x20

/* --- Flags de sensores en telemetria --------------------------------- */
#define FLAG_BME_OK           0x01
#define FLAG_MPU_OK           0x02
#define FLAG_PM_OK            0x04
#define FLAG_ELEC_OK          0x08
#define FLAG_PH_OK            0x10
#define FLAG_UV_OK            0x20
#define FLAG_REPLAYED         0x40
#define FLAG_LOWBAT           0x80

/* --- Cabecera comun de malla (14 bytes exactos) ---------------------- */
typedef struct __attribute__((packed)) {
  uint8_t  magic;
  uint8_t  version;
  uint8_t  type;
  uint8_t  qos;
  uint8_t  originId;
  uint8_t  lastHopId;
  uint8_t  dstId;
  uint8_t  ttl;
  uint8_t  hops;
  uint8_t  flags;
  uint16_t bootId;
  uint16_t seq;
} MeshHeader;

static_assert(sizeof(MeshHeader) == 14, "MeshHeader debe medir 14 bytes");

/* --- 1. Telemetria (36 bytes) ---------------------------------------- */
typedef struct __attribute__((packed)) {
  uint32_t uptime_s;
  int16_t  temp_c100;
  uint16_t hum_x100;
  uint16_t pres_hpa10;
  uint16_t vib_mg;
  uint16_t pm25;
  uint16_t pm10;
  uint16_t vrms_x10;
  uint16_t irms_x100;
  uint16_t uv_x100;
  uint16_t ph_x100;
  uint16_t mq135_raw;
  uint8_t  vbat_x50;
  uint8_t  sensorFlags;
  uint8_t  simulated;
  uint8_t  freeHeapKB;
  uint16_t txPdr_x10;
  uint16_t reserved;
} TelemetryPayload;

/* --- 2. Beacon (44 bytes) — incluye estado de Servidor MicroSD ------- */
typedef struct __attribute__((packed)) {
  char     name[NODE_NAME_LEN];
  uint32_t uptime_s;
  uint8_t  vbat_x50;
  uint8_t  neighborCount;
  uint16_t txPdr_x10;
  uint8_t  linkIds[TOPO_MAX_LINKS];
  int8_t   linkRssi[TOPO_MAX_LINKS];
  uint8_t  policyFlags;
  uint8_t  i2cMask;
  uint16_t schedStartMin;
  uint16_t schedEndMin;
  uint8_t  scheduleActive;
  uint8_t  hasRtc;
  uint8_t  hasSdHub;            // 1 = este nodo tiene la MicroSD 32GB (Servidor)
  uint8_t  userCount;           // cuentas registradas conocidas
  uint16_t savedMsgCount;       // mensajes almacenados en respaldo
} BeaconPayload;

/* --- 3. Chat Global y Mensajes Privados DM (196 bytes) --------------- */
typedef struct __attribute__((packed)) {
  char     fromCarnet[CARNET_LEN];   // carnet del remitente (o "Admin")
  char     toCarnet[CARNET_LEN];     // "" = Chat General | "<carnet>" = DM Privado
  char     senderName[NODE_NAME_LEN];// nombre legible del usuario
  char     text[CHAT_TEXT_LEN];      // contenido (hasta 149 chars + '\0')
  uint8_t  isSos;                    // 1 = alerta critica SOS
  uint8_t  isSync;                   // 1 = reenviado por Servidor SD para sincronizar
} ChatPayload;

/* --- 4. ACK QoS (6 bytes) -------------------------------------------- */
typedef struct __attribute__((packed)) {
  uint8_t  ackOriginId;
  uint8_t  ackHops;
  uint16_t ackBootId;
  uint16_t ackSeq;
} AckPayload;

/* --- 5. Ping / Pong (12 bytes) --------------------------------------- */
typedef struct __attribute__((packed)) {
  uint16_t pingId;
  uint32_t originMs;
  int8_t   rxRssi;
  uint8_t  rxHops;
  uint32_t reserved;
} PingPayload;

/* --- 6. Comando Administrativo Remoto (32 bytes) --------------------- */
typedef struct __attribute__((packed)) {
  uint32_t adminSecret;
  uint8_t  cmdMask;
  uint8_t  newNodeId;
  uint8_t  policyFlags;
  uint8_t  reserved;
  uint16_t schedStartMin;
  uint16_t schedEndMin;
  char     newName[NODE_NAME_LEN];
} AdminCmdPayload;

/* --- 7. Sincronizacion de Reloj (8 bytes) ---------------------------- */
typedef struct __attribute__((packed)) {
  uint32_t unixEpoch;
  int16_t  tzOffsetMin;
  uint16_t reserved;
} TimeSyncPayload;

/* --- 8. Replicacion de Cuenta de Usuario (36 bytes) ------------------ */
typedef struct __attribute__((packed)) {
  char     carnet[CARNET_LEN];
  char     name[NODE_NAME_LEN];
  uint32_t passHash;
  uint16_t flags;               // bit0 = activo
} UserSyncPayload;

/* --- 9. Solicitud de Sincronizacion al Nodo Servidor SD (6 bytes) ---- */
typedef struct __attribute__((packed)) {
  uint16_t knownMsgs;
  uint8_t  knownUsers;
  uint8_t  reserved;
  uint16_t reqId;
} SyncReqPayload;

static_assert(sizeof(MeshHeader) + sizeof(TelemetryPayload) <= 240, "Telemetry <= 240");
static_assert(sizeof(MeshHeader) + sizeof(BeaconPayload)    <= 240, "Beacon <= 240");
static_assert(sizeof(MeshHeader) + sizeof(ChatPayload)      <= 240, "Chat <= 240");
static_assert(sizeof(MeshHeader) + sizeof(AdminCmdPayload)  <= 240, "AdminCmd <= 240");
static_assert(sizeof(MeshHeader) + sizeof(UserSyncPayload)  <= 240, "UserSync <= 240");
static_assert(sizeof(MeshHeader) + sizeof(SyncReqPayload)   <= 240, "SyncReq <= 240");

/* --- Frame en memoria ------------------------------------------------ */
typedef struct {
  MeshHeader hdr;
  uint8_t    payload[MAX_PAYLOAD_LEN];
  uint16_t   payloadLen;
  int8_t     rxRssi;
} MeshFrame;

/* --- Registro de almacenamiento CSV / Store-and-Forward -------------- */
typedef struct __attribute__((packed)) {
  uint8_t          nodeId;
  uint16_t         seq;
  int8_t           rssi;
  uint8_t          hops;
  TelemetryPayload data;
} StorageRecord;

/* --- Estadisticas de enlace y QoS ------------------------------------ */
typedef struct {
  uint32_t txByQos[3];
  uint32_t rxByQos[3];
  uint32_t txOk;
  uint32_t txFail;
  uint32_t relayed;
  uint32_t dupDropped;
  uint32_t acksSent;
  uint32_t acksReceived;
  uint32_t retries;
  uint32_t buffered;
  uint32_t replayed;
  uint32_t authFailed;          // paquetes rechazados por fallo de autenticacion AES-GCM
  uint8_t  directNeighbors;
  uint8_t  totalNodes;
  int8_t   avgRssi;
} MeshStats;
