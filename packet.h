/* =====================================================================
 *  packet.h  —  Formato de telemetria
 *
 *  DISENADO PARA CABER EN 32 BYTES EXACTOS.
 *  Esto importa por tres razones:
 *   1. Es el payload maximo de un frame nRF24L01+ sin fragmentar.
 *   2. Da el dato de payload size para calcular el time-on-air y el
 *      duty cycle de LoRaWAN en Fase II (lo pidio el revisor).
 *   3. Minimiza el tiempo de radio -> menor consumo -> mejor autonomia.
 *
 *  Todos los valores van escalados a enteros para no gastar bytes en
 *  float y para evitar problemas de endianness entre nodos.
 * ===================================================================== */
#pragma once
#include <stdint.h>

#define PKT_TYPE_TELEMETRY  'S'
#define PKT_TYPE_MESSAGE    'M'
#define PKT_VERSION         1

/* --- Longitud util del texto de un mensaje --------------------------
 *  El frame del nRF24L01+ son 32 bytes, PERO la cabecera de
 *  RF24Network ocupa 8 de ellos (from, to, id, type, reserved).
 *  Solo quedan 24 bytes de carga util por frame.
 *
 *  Un mensaje mas grande que eso obliga a RF24Network a fragmentar.
 *  Con PDR de 60-75% en multi-salto, dos fragmentos bajan la
 *  probabilidad de entrega completa a ~40%. Por eso el paquete de
 *  chat se ajusta a 24 bytes exactos: un solo frame, sin fragmentar.
 * ------------------------------------------------------------------- */
#define MSG_TEXT_LEN        21     // 20 caracteres + terminador nulo

/* --- Bits del campo flags ------------------------------------------- */
#define FLAG_BME_OK      0x01
#define FLAG_MPU_OK      0x02
#define FLAG_PM_OK       0x04
#define FLAG_ELEC_OK     0x08
#define FLAG_PH_OK       0x10
#define FLAG_UV_OK       0x20
#define FLAG_REPLAYED    0x40   // paquete recuperado del buffer (store-and-forward)
#define FLAG_LOWBAT      0x80

typedef struct __attribute__((packed)) {
  uint8_t  version;      // 1  byte  — version de formato
  uint8_t  nodeId;       // 1        — identificador de la semilla
  uint16_t seq;          // 2        — numero de secuencia (detecta perdidas)
  uint32_t uptime_s;     // 4        — segundos desde el arranque
                         // = 8

  int16_t  temp_c100;    // 2        — temperatura  x100  (C)
  uint16_t hum_x100;     // 2        — humedad      x100  (%)
  uint16_t pres_hpa10;   // 2        — presion      x10   (hPa)
                         // = 14

  uint16_t vib_mg;       // 2        — magnitud de vibracion (mg RMS)
                         // = 16

  uint16_t pm25;         // 2        — PM2.5 (ug/m3)
  uint16_t pm10;         // 2        — PM10  (ug/m3)
                         // = 20

  uint16_t vrms_x10;     // 2        — Vrms  x10  (V)
  uint16_t irms_x100;    // 2        — Irms  x100 (A)
                         // = 24

  uint16_t uv_x100;      // 2        — indice UV x100
  uint16_t ph_x100;      // 2        — pH        x100
  uint16_t mq135_raw;    // 2        — MQ-135 crudo (mV)
                         // = 30

  uint8_t  vbat_x50;     // 1        — bateria: mV/50  (0-255 = 0-12.75 V)
  uint8_t  flags;        // 1        — bits de validez
                         // = 32 BYTES
} SemillaPacket;

static_assert(sizeof(SemillaPacket) == 32,
              "SemillaPacket debe medir exactamente 32 bytes");

/* =====================================================================
 *  PAQUETE DE MENSAJERIA  —  tambien 32 bytes exactos
 *
 *  Habilita comunicacion de emergencia entre nodos sin internet ni
 *  infraestructura comercial: el mensaje viaja por la misma malla que
 *  la telemetria y da los mismos saltos.
 *
 *  Enrutamiento: la semilla envia al maestro, y el maestro reenvia a
 *  todos los nodos de su tabla DHCP. Asi todos comparten el historial
 *  aunque no se escuchen entre si directamente.
 * ===================================================================== */
typedef struct __attribute__((packed)) {
  uint8_t  from;                 // 1  — nodo que origina el mensaje
  uint16_t msgId;                // 2  — correlativo por nodo, evita duplicados
  char     text[MSG_TEXT_LEN];   // 21 — texto con terminador nulo
                                 // = 24 BYTES  (cabe en un frame)
} MsgPacket;

static_assert(sizeof(MsgPacket) == 24,
              "MsgPacket debe caber en un frame: 32 - 8 de cabecera = 24");

/* --- Metricas de enlace (solo local, no se transmiten) --------------
 *  El nRF24L01+ NO entrega RSSI real: solo tiene el RPD, que es un
 *  unico bit (potencia recibida > -64 dBm). Por eso la calidad de
 *  enlace se caracteriza con:
 *    - PDR  (Packet Delivery Ratio)
 *    - ARC  (Auto Retransmit Count) del ultimo envio exitoso
 *  Estas dos metricas son las que se grafican contra distancia para
 *  ajustar el exponente de perdida de trayectoria.
 * ------------------------------------------------------------------- */
typedef struct {
  uint32_t txAttempts;
  uint32_t txSuccess;
  uint32_t txFailed;
  uint32_t buffered;
  uint32_t replayed;
  uint8_t  lastARC;       // 0-15 retransmisiones automaticas
  bool     meshConnected;
} LinkStats;
