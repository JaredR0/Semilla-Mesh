/* =====================================================================
 *  packet.h  —  Protocolo de Malla Descentralizada + QoS + Admin Remoto
 *  Semilla v2.1 (<= 240 B: compatible con ESP-NOW y LoRa SX1262)
 * ===================================================================== */
#pragma once
#include <stdint.h>
#include <stddef.h>

#define MESH_MAGIC            0x53     // 'S' de Semilla
#define MESH_PROTO_VERSION    2
#define MESH_DST_BROADCAST    0xFF

#define NODE_NAME_LEN         16       // 15 chars + '\0'
#define CHAT_TEXT_LEN         160      // 159 chars + '\0'
#define MAX_PAYLOAD_LEN       224      // 14 header + 224 = 238 B <= 250 B
#define TOPO_MAX_LINKS        4

/* --- Tipos de paquete ------------------------------------------------ */
enum PktType : uint8_t {
  PKT_BEACON    = 1,   // descubrimiento automatico + topologia + politicas
  PKT_TELEMETRY = 2,   // lectura de sensores (todos la reciben)
  PKT_CHAT      = 3,   // chat global (dstId preparado para privados)
  PKT_ACK       = 4,   // confirmacion explicita QoS (Chat, SOS, Admin)
  PKT_PING      = 5,   // diagnostico multi-salto
  PKT_PONG      = 6,   // respuesta de ping con RTT/RSSI/saltos
  PKT_ADMIN_CMD = 7,   // configuracion remota de cualquier nodo (Modo Admin)
  PKT_TIME_SYNC = 8    // sincronizacion de reloj en toda la malla (para horarios)
};

/* --- Niveles de prioridad QoS ---------------------------------------- */
enum QosLevel : uint8_t {
  QOS_CRITICAL = 0,    // SOS y Comandos Admin: 4 reintentos + ACK
  QOS_HIGH     = 1,    // Chat, ACK, Ping/Pong, TimeSync: 3 reintentos + ACK
  QOS_NORMAL   = 2     // Telemetria y Beacons: best-effort + buffer flash
};

/* --- Flags de cabecera de malla -------------------------------------- */
#define MFLAG_NEED_ACK        0x01
#define MFLAG_IS_SOS          0x02
#define MFLAG_REPLAYED        0x04

/* --- Politicas / Permisos por nodo (configurables desde Modo Admin) -- */
#define POL_CHAT_RX           0x01     // puede recibir y mostrar mensajes
#define POL_CHAT_TX           0x02     // puede enviar mensajes (0 = solo lectura)
#define POL_RELAY             0x04     // actua como repetidor multi-salto
#define POL_TELEMETRY         0x08     // difunde telemetria de sensores
#define POL_ALWAYS_ON         0x10     // 1 = siempre activo | 0 = segun horario
#define POL_SIM_MODE          0x20     // 1 = modo demo de sensores activo
#define POL_DEFAULT           (POL_CHAT_RX | POL_CHAT_TX | POL_RELAY | POL_TELEMETRY | POL_ALWAYS_ON)

/* --- Mascara de campos en PKT_ADMIN_CMD ------------------------------ */
#define ACMD_SET_ID           0x01
#define ACMD_SET_NAME         0x02
#define ACMD_SET_POLICY       0x04
#define ACMD_SET_SCHEDULE     0x08
#define ACMD_REBOOT           0x10

/* --- Mascara de sensores I2C detectados (Plug-and-Play) -------------- */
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

/* --- 2. Beacon (40 bytes) — incluye politica, horario e I2C ---------- */
typedef struct __attribute__((packed)) {
  char     name[NODE_NAME_LEN];
  uint32_t uptime_s;
  uint8_t  vbat_x50;
  uint8_t  neighborCount;
  uint16_t txPdr_x10;
  uint8_t  linkIds[TOPO_MAX_LINKS];
  int8_t   linkRssi[TOPO_MAX_LINKS];
  uint8_t  policyFlags;         // POL_* activos en este nodo
  uint8_t  i2cMask;             // I2C_DEV_* detectados en este nodo
  uint16_t schedStartMin;       // minutos desde 00:00 (0..1439)
  uint16_t schedEndMin;         // minutos desde 00:00 (0..1439)
  uint8_t  scheduleActive;      // 1 = actualmente dentro de horario activo
  uint8_t  hasRtc;              // 1 = reloj sincronizado (RTC o malla)
} BeaconPayload;

/* --- 3. Chat (178 bytes) --------------------------------------------- */
typedef struct __attribute__((packed)) {
  char     senderName[NODE_NAME_LEN];
  char     text[CHAT_TEXT_LEN];
  uint8_t  isSos;
  uint8_t  reserved;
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
  uint32_t adminSecret;         // valida que proviene de un nodo Admin
  uint8_t  cmdMask;             // ACMD_*
  uint8_t  newNodeId;           // nuevo ID (1..250) si ACMD_SET_ID
  uint8_t  policyFlags;         // POL_* si ACMD_SET_POLICY
  uint8_t  reserved;
  uint16_t schedStartMin;       // si ACMD_SET_SCHEDULE
  uint16_t schedEndMin;         // si ACMD_SET_SCHEDULE
  char     newName[NODE_NAME_LEN]; // si ACMD_SET_NAME
} AdminCmdPayload;

/* --- 7. Sincronizacion de Reloj (8 bytes) ---------------------------- */
typedef struct __attribute__((packed)) {
  uint32_t unixEpoch;           // segundos Unix (UTC o hora local)
  int16_t  tzOffsetMin;         // offset zona horaria en minutos (Guatemala = -360)
  uint16_t reserved;
} TimeSyncPayload;

static_assert(sizeof(MeshHeader) + sizeof(TelemetryPayload) <= 240, "Telemetry <= 240");
static_assert(sizeof(MeshHeader) + sizeof(BeaconPayload)    <= 240, "Beacon <= 240");
static_assert(sizeof(MeshHeader) + sizeof(ChatPayload)      <= 240, "Chat <= 240");
static_assert(sizeof(MeshHeader) + sizeof(AdminCmdPayload)  <= 240, "AdminCmd <= 240");
static_assert(sizeof(MeshHeader) + sizeof(TimeSyncPayload)  <= 240, "TimeSync <= 240");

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
  uint8_t  directNeighbors;
  uint8_t  totalNodes;
  int8_t   avgRssi;
} MeshStats;
