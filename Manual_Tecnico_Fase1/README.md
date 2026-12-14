# Manual Técnico de Ingeniería — Proyecto Semilla (Fase I · v3.3)

**Red Ciberfísica Descentralizada de Micro-Nodos Inteligentes para Monitoreo Ambiental y Comunicación Resiliente sin Infraestructura**  
**Universidad Rafael Landívar (URL), Guatemala — Evolución Post-CONESCAPAN 2026**  
**Versión de Firmware y Arquitectura Documentada:** `v3.3` (Cierre de Fase I: Malla Cifrada + BLE + Servidor MicroSD + Arquitectura Electrónica Modular)

---

## Índice General del Manual

- [**PARTE I — Teoría y Práctica de la Red de Malla Descentralizada (ESP-NOW, QoS, Cifrado y BLE)**](#parte-i--teoría-y-práctica-de-la-red-de-malla-descentralizada-esp-now-qos-cifrado-y-ble)
  - [1.1 Justificación Técnica: Migración desde nRF24L01+ (`RF24Mesh`) hacia `ESP-NOW`](#11-justificación-técnica-migración-desde-nrf24l01-rf24mesh-hacia-esp-now)
  - [1.2 Fundamentos Físicos y de Enlace del Protocolo `ESP-NOW` (IEEE 802.11)](#12-fundamentos-físicos-y-de-enlace-del-protocolo-esp-now-ieee-80211)
  - [1.3 Modelo de Propagación RF y Estimación de Distancia entre Nodos](#13-modelo-de-propagación-rf-y-estimación-de-distancia-entre-nodos)
  - [1.4 Direccionamiento Autónomo Descentralizado (Sin Nodo Maestro)](#14-direccionamiento-autónomo-descentralizado-sin-nodo-maestro)
  - [1.5 Estructura Exacta de Paquetes y Protocolo Binario de Malla (`packet.h`)](#15-estructura-exacta-de-paquetes-y-protocolo-binario-de-malla-packeth)
  - [1.6 Enrutamiento Multi-Salto, Prevención de Colisiones y Calidad de Servicio (`QoS`)](#16-enrutamiento-multi-salto-prevención-de-colisiones-y-calidad-de-servicio-qos)
  - [1.7 Seguridad Criptográfica Extremo-a-Extremo (`AES-256-GCM` + Token `TRNG`)](#17-seguridad-criptográfica-extremo-a-extremo-aes-256-gcm--token-trng)
  - [1.8 Respaldo Distribuido (`SD Hub`), Auto-Sincronización y Coexistencia `BLE` + `Wi-Fi`](#18-respaldo-distribuido-sd-hub-auto-sincronización-y-coexistencia-ble--wi-fi)
- [**PARTE II — Electrónica del Nodo: Potencia, Radio de Largo Alcance y Bus Modular `I²C`**](#parte-ii--electrónica-del-nodo-potencia-radio-de-largo-alcance-y-bus-modular-ic)
  - [2.1 Arquitectura de Alimentación Autónoma (`Li-Po 1S` + `IP5310` + `AMS1117-3.3`)](#21-arquitectura-de-alimentación-autónoma-li-po-1s--ip5310--ams1117-33)
  - [2.2 Presupuesto Energético, Filtrado de Rizado y Cálculo Térmico](#22-presupuesto-energético-filtrado-de-rizado-y-cálculo-térmico)
  - [2.3 Subsistema de Largo Alcance Sub-GHz (`Semtech SX1276` LoRa `915 MHz`)](#23-subsistema-de-largo-alcance-sub-ghz-semtech-sx1276-lora-915-mhz)
  - [2.4 Teoría y Cálculo Eléctrico del Bus `I²C` Modular (`NXP UM10204`)](#24-teoría-y-cálculo-eléctrico-del-bus-ic-modular-nxp-um10204)
  - [2.5 Traslación Bidireccional de Nivel Lógico `3.3 V ↔ 5.0 V` (`BSS138` / `AN97055`)](#25-traslación-bidireccional-de-nivel-lógico-33-v--50-v-bss138--an97055)
  - [2.6 Multiplexación de 8 Canales (`TCA9548A`) y Co-Procesador Esclavo (`Arduino Nano 5 V`)](#26-multiplexación-de-8-canales-tca9548a-y-co-procesador-esclavo-arduino-nano-5-v)
  - [2.7 Interfaz Nativa de Almacenamiento Masivo `SD_MMC` 1-Bit (`GPIO 38/39/40`)](#27-interfaz-nativa-de-almacenamiento-masivo-sd_mmc-1-bit-gpio-383940)
- [**PARTE III — Diagramas de Flujo: Arquitectura Lógica de Software e Integración de Hardware**](#parte-iii--diagramas-de-flujo-arquitectura-lógica-de-software-e-integración-de-hardware)
  - [3.1 Flujo de Arranque, Coexistencia RF y Planificación Dual-Core FreeRTOS](#31-flujo-de-arranque-coexistencia-rf-y-planificación-dual-core-freertos)
  - [3.2 Flujo del Motor de Malla: Descifrado `AES-GCM`, Deduplicación, Relay y Colas `QoS`](#32-flujo-del-motor-de-malla-descifrado-aes-gcm-deduplicación-relay-y-colas-qos)
  - [3.3 Secuencia de Instalación RF Pre-Login y Auto-Sincronización con el `SD Hub`](#33-secuencia-de-instalación-rf-pre-login-y-auto-sincronización-con-el-sd-hub)
  - [3.4 Flujo de Transporte Dual (`BLE GATT` / `HTTP`) y Control de Acceso por Rol y Permisos](#34-flujo-de-transporte-dual-ble-gatt--http-y-control-de-acceso-por-rol-y-permisos)
  - [3.5 Flujo de Integración Electrónica y Adquisición Modular Plug & Play](#35-flujo-de-integración-electrónica-y-adquisición-modular-plug--play)
- [**PARTE IV — Esquemáticos Electrónicos bajo Estándar `IEEE Std 315` y Guía Maestra de Conexión**](#parte-iv--esquemáticos-electrónicos-bajo-estándar-ieee-std-315-y-guía-maestra-de-conexión)
  - [4.1 Simbología y Designadores de Referencia Utilizados (`IEEE Std 315` / `ANSI Y32.2`)](#41-simbología-y-designadores-de-referencia-utilizados-ieee-std-315--ansi-y322)
  - [4.2 Hoja Esquemática 1: Subsistema de Potencia, Carga y Regulación](#42-hoja-esquemática-1-subsistema-de-potencia-carga-y-regulación)
  - [4.3 Hoja Esquemática 2: Bus `I²C` Modular, Traslación `BSS138` y Puente `Arduino Nano 5 V`](#43-hoja-esquemática-2-bus-ic-modular-traslación-bss138-y-puente-arduino-nano-5-v)
  - [4.4 Hoja Esquemática 3: Núcleo `ESP32-S3`, Ranura `SD_MMC` y Radio `SX1276 915 MHz`](#44-hoja-esquemática-3-núcleo-esp32-s3-ranura-sd_mmc-y-radio-sx1276-915-mhz)
  - [4.5 Hoja Esquemática 4: Arquitectura Integrada del Nodo Semilla Completo](#45-hoja-esquemática-4-arquitectura-integrada-del-nodo-semilla-completo)
  - [4.6 Tablas Maestras de Cableado Pin-a-Pin, Lista de Materiales (BOM) y Protocolo de Pruebas](#46-tablas-maestras-de-cableado-pin-a-pin-lista-de-materiales-bom-y-protocolo-de-pruebas)
- [**PARTE V — Bibliografía y Fuentes Técnicas Verificables (Formato IEEE)**](#parte-v--bibliografía-y-fuentes-técnicas-verificables-formato-ieee)

---

# PARTE I — Teoría y Práctica de la Red de Malla Descentralizada (`ESP-NOW`, `QoS`, Cifrado y `BLE`)

## 1.1 Justificación Técnica: Migración desde `nRF24L01+` (`RF24Mesh`) hacia `ESP-NOW`

En el prototipo original presentado en **CONESCAPAN 2026** (`Semilla_Prueba2.1.ino`), la capa de transporte inalámbrico dependía de transceptores externos **Nordic `nRF24L01+ PA/LNA`** operando sobre la pila `RF24` / `RF24Network` / `RF24Mesh` [1], [2]. Las pruebas experimentales de campo revelaron cuatro cuellos de botella estructurales que limitaban la resiliencia del sistema:

| Parámetro Técnico | Prototipo Inicial (`nRF24L01+` + `RF24Mesh`) | Arquitectura Fase I v3.3 (`ESP32-S3` + `ESP-NOW` Mesh) |
|---|---|---|
| **Topología y Coordinación** | Árbol jerárquico dependiente de **1 Maestro único obligatorio (`NODE_ID = 0`)** que asigna direcciones octales tipo DHCP. Si el nodo `0` cae, ningún nodo nuevo o desconectado puede asociarse. | **Malla totalmente descentralizada (Peer-to-Peer / Multi-Hop sin maestro)**. Todos los nodos ejecutan el mismo binario y se autodescubren. Ningún nodo es punto único de fallo. |
| **Tamaño Máximo de Carga Útil (MTU)** | **32 bytes** fijos por paquete físico (`MAX_PAYLOAD_SIZE` del silicio nRF24L01+ [1]). Imposibilita enviar mensajes de texto completos, carnets y cabeceras criptográficas en una sola trama. | **250 bytes** por trama `ESP-NOW` [3] (`14 B` cabecera + `12 B` cifrado `AES-256-GCM` + hasta `224 B` de carga útil en una sola ráfaga de radio). |
| **Medición de Calidad de Enlace** | **Sin RSSI real**: solo dispone de un registro binario de 1 bit (`RPD`, *Received Power Detector*, umbral fijo en `-64 dBm` [1]). | **RSSI real por paquete en `dBm`** (resolución de `1 dB` leída directamente del descriptor hardware `rx_ctrl->rssi` del módem 802.11 del ESP32-S3 [3], [4]). |
| **Confiabilidad Eléctrica y Hardware** | Requiere cableado SPI externo + capacitor electrolítico soldado en pines; los picos de corriente del `PA/LNA` provocan caídas de tensión y reinicios o bloqueos SPI. | **Radio 2.4 GHz integrado en el silicio del `ESP32-S3-WROOM-1`** (`+19.5 dBm` TX), liberando por completo los pines SPI y eliminando falsos contactos. |

---

## 1.2 Fundamentos Físicos y de Enlace del Protocolo `ESP-NOW` (IEEE 802.11)

**`ESP-NOW`** es un protocolo de comunicación inalámbrica sin conexión (*connectionless*) definido por Espressif Systems que opera directamente en la **capa de enlace de datos (Capa 2 OSI / MAC IEEE 802.11-2020)** sin requerir asociación Wi-Fi (`Handshake` 802.11), ni pila `TCP/IP` [3], [5].

### Encapsulamiento a Nivel de Trama IEEE 802.11
Cada paquete `ESP-NOW` se transmite como una **Trama de Administración de Acción Específica del Fabricante (*Vendor-Specific Action Management Frame*)** conforme a la Sección 9.6.7 de **IEEE Std 802.11-2020** [5]:

```
+------------------------+-----------------+-----------+-------------+------------------------+-----+
| Cabecera MAC 802.11    | Categoria (1 B) | OUI (3 B) | Tipo/Ver    | Cuerpo Vendor ESP-NOW  | FCS |
| (24 B: FC, Addr1..3)   | 0x7F (127)      | 18:FE:34  | (4 B)       | (0 .. 250 B: Semilla)  | 4 B |
+------------------------+-----------------+-----------+-------------+------------------------+-----+
```

- **Categoría `0x7F` (`127`):** Identifica una trama *Vendor-Specific Action* en el estándar IEEE 802.11 [5].
- **OUI `18:FE:34`:** Identificador Único Organizacional asignado por el IEEE a Espressif Inc. [3].
- **Dirección Destino MAC (`FF:FF:FF:FF:FF:FF`):** En `Semilla v3.3` (`transport_espnow.cpp`), la malla utiliza difusión MAC en el **Canal 6 (`2437 MHz`)**, permitiendo que una sola transmisión física sea escuchada simultáneamente por todos los vecinos dentro de cobertura (propiedad de *Wireless Broadcast Advantage*, fundamental para inundación controlada y *Passive ACK*).

### Optimización de Capa Física (`PHY`) en `transport_espnow.cpp`
En entornos con muros de concreto armado, las modulaciones OFDM de alta tasa (`54 Mbps` 64-QAM) sufren pérdidas severas por multitrayectoria y requieren relaciones señal-a-ruido ($SNR$) elevadas. Por ello, en `transport_espnow.cpp` (líneas 78–113) se aplican dos ajustes físicos determinantes sobre ESP-IDF v5.2+:

1. **Potencia de transmisión máxima:** `WiFi.setTxPower(WIFI_POWER_19_5dBm)` fija la salida del amplificador RF interno en **$+19.5\text{ dBm}$ ($\approx 89.1\text{ mW}$)** [4].
2. **Modulación `802.11b DSSS` a `1 Mbps` con preámbulo largo (`WIFI_PHY_RATE_1M_L`):** Mediante `esp_now_set_peer_rate_config()`, exclusivamente las tramas de malla `ESP-NOW` se modulan con secuencia directa **Barker de 11 chips (DBPSK a `1 Mbps`)**, alcanzando la sensibilidad máxima del receptor del ESP32-S3 (**$-98\text{ dBm}$** típicos para $\text{PER} < 8\%$ [4]), sin degradar la velocidad `802.11g/n` del punto de acceso local (`SoftAP`).

Esto otorga un presupuesto de enlace (*Link Budget*) en `2.4 GHz` de:

$$LB_{2.4\text{ GHz}} = P_{\text{TX}} - S_{\text{RX}} = 19.5\text{ dBm} - (-98.0\text{ dBm}) = 117.5\text{ dB}$$

---

## 1.3 Modelo de Propagación RF y Estimación de Distancia entre Nodos

Para fundamentar tanto el **Asistente de Instalación RF (*Site-Survey*)** como el cálculo de **distancia estimada en metros** del Modo Administrador (`app.js`), el sistema modela la atenuación del canal mediante el **Modelo Logarítmico de Pérdida de Trayectoria (*Log-Distance Path Loss Model*)** [6]:

$$\text{RSSI}(d) = P_{1\text{m}} - 10 \cdot n \cdot \log_{10}\left(\frac{d}{d_0}\right) - X_\sigma$$

Donde:
- $d_0 = 1\text{ m}$ es la distancia de referencia cercana.
- $P_{1\text{m}} \approx -40\text{ dBm}$ es la potencia recibida promedio calibrada a $1\text{ m}$ para dos módulos `ESP32-S3-WROOM-1` con antena PCB F-invertida transmitiendo a $+19.5\text{ dBm}$ a $2.437\text{ GHz}$ (pérdida en espacio libre a $1\text{ m}$: $FSPL(1\text{ m}) = 20\log_{10}(4\pi f / c) \approx 40.18\text{ dB}$).
- $n$ es el **exponente de pérdida de trayectoria** del entorno [6]:
  - **Campo abierto / línea de vista (`open`):** $n = 2.2$
  - **Interiores con muros de concreto/mampostería (`indoor`):** $n = 3.1$
- $X_\sigma$ representa el desvanecimiento por sombreo log-normal (*shadowing*).

Despejando la distancia estimada $\hat{d}$ a partir del promedio móvil de $\overline{\text{RSSI}}$ medido en `dBm`:

$$\hat{d} = 10^{\frac{P_{1\text{m}} - \overline{\text{RSSI}}}{10 \cdot n}} = 10^{\frac{-40 - \overline{\text{RSSI}}}{10 \cdot n}}\text{ [metros]}$$

### Umbrales de Decisión del Modo Instalación (*Site-Survey* cada `600 ms`)
El motor de instalación (`mesh_net.cpp`) envía sondas `PKT_PING` cada `600 ms` sobre una ventana deslizante de `20 muestras` y clasifica el enlace combinando **RSSI medio**, **Tasa de Entrega de Paquetes ($PDR$)** y **variación (*jitter* en dB = $\text{RSSI}_{\max} - \text{RSSI}_{\min}$)**:

| Veredicto | Rango de `RSSI` | `PDR` Mínimo | Interpretación Física de Ingeniería |
|---|---|---|---|
| **3 · EXCELENTE (Azul)** | $> -62\text{ dBm}$ | $\ge 90\%$ | Margen de desvanecimiento $> 35\text{ dB}$; nodos muy cercanos (se puede ampliar cobertura). |
| **2 · ÓPTIMO (Verde)** | $-62\text{ a }-76\text{ dBm}$ | $\ge 85\%$ | **Zona ideal de instalación**: margen de desvanecimiento de $22\text{–}36\text{ dB}$ ante lluvia o personas; dispara la **auto-sincronización** con el `SD Hub`. |
| **1 · LÍMITE (Amarillo)** | $-77\text{ a }-84\text{ dBm}$ | $60\%\text{–}84\%$ | Zona de transición multipaso; retroceder $3\text{–}10\text{ m}$ o insertar nodo repetidor. |
| **0 · SIN ENLACE (Rojo)** | $\le -85\text{ dBm}$ | $< 60\%$ | Por debajo del margen operativo confiable; fuera de alcance útil. |

---

## 1.4 Direccionamiento Autónomo Descentralizado (Sin Nodo Maestro)

Una de las innovaciones centrales de `Semilla v3.3` frente a `RF24Mesh` es que **ningún nodo reparte direcciones y todos los ESP32-S3 se flashean con exactamente el mismo código (`NODE_ID = 0` en `config.h`)**.

### ¿Cómo obtiene cada nodo su número único sin un servidor central?
El algoritmo implementado en `meshInitIdentity()` (`mesh_net.cpp`, líneas 984–1028) opera en tres niveles deterministas y no volátiles:

1. **Derivación determinista desde MAC IEEE de fábrica (Primer arranque / Zero-Config):**
   Cada chip `ESP32-S3` posee una dirección MAC IEEE 802.3 globalmente única de 48 bits grabada en sus `eFuses` de fábrica (`BLK0`). Al arrancar con `NODE_ID == 0`, el nodo lee su MAC de interfaz estación (`esp_wifi_get_mac(WIFI_IF_STA, g_myMac)`) y calcula:

   $$\text{ID}_{\text{auto}} = 1 + \left(\text{MAC}[5] \bmod 250\right) \in [1, 250]$$

   - La dirección `0` se reserva para referencia interna ("este nodo local") y `255` (`0xFF`) se reserva exclusivamente para `MESH_DST_BROADCAST`.
2. **Reasignación Permanente en Campo vía NVS (`nodeIdOverride`):**
   Cuando el Administrador entra a la App (`Admin` / `Landivar2026`), ya sea conectado directamente o a través de múltiples saltos de malla (`PKT_ADMIN_CMD` con máscara `ACMD_SET_ID`), puede asignarle explícitamente al nodo cualquier número lógico del `1` al `250` (ej. `Nodo #1 — Invernadero`, `Nodo #2 — Pozo`). Este valor se guarda en la partición **NVS (*Non-Volatile Storage*, espacio `"semilla3"`)** y prevalece en todos los reinicios futuros sin volver a conectar la placa a una computadora.
3. **Desambiguación de Reinicios y Colisiones mediante Tupla de 40 bits `(originId, bootId, seq)`:**
   - Si un nodo se reinicia en mitad de operación, su contador de secuencia `seq` vuelve a `1`. Si los vecinos aún recordaran secuencias anteriores, descartarían sus paquetes nuevos creyendo que son duplicados viejos.
   - Para evitarlo sin reloj global ni maestro, en cada arranque el nodo extrae un identificador aleatorio de sesión de 16 bits del **generador físico de números aleatorios verdaderos (`TRNG`)** del silicio ESP32-S3 [7]:
     `g_myBootId = (uint16_t)(esp_random() & 0xFFFF)` (forzado $\neq 0$).
   - Así, cada paquete en la red se identifica unívocamente por la tupla **`(originId [8b], bootId [16b], seq [16b])`**, almacenada en una tabla circular de deduplicación (`g_dedup`). Incluso en el caso estadísticamente improbable ($\frac{1}{250}$) de que dos nodos vírgenes coincidieran inicialmente en `MAC[5] % 250`, sus `bootId` distintos son visibles de inmediato en el panel de Administración para renumerarlos remotamente desde el teléfono.

---

## 1.5 Estructura Exacta de Paquetes y Protocolo Binario de Malla (`packet.h`)

Toda trama transmitida por `ESP-NOW` respeta estrictamente el límite físico de **`250 bytes`** y está alineada al byte (`__attribute__((packed))`), verificada en tiempo de compilación mediante `static_assert`.

### Disposición Completa de una Trama en el Aire (*On-Air Wire Format*)

```
|<--- 14 Bytes --->|<----- 12 Bytes ----->|<---------- 0 a 224 Bytes ---------->|
+------------------+----------+-----------+-------------------------------------+
|   MeshHeader     | msgToken |  authTag  |       Payload Cifrado AES-GCM       |
| (AAD Autenticado)| (4B TRNG)| (8B GCM)  |  (Beacon / Tel / Chat / Admin ...)  |
+------------------+----------+-----------+-------------------------------------+
|<--------------------------- Maximo Total <= 250 Bytes ----------------------->|
```

### Cabecera Común `MeshHeader` (14 Bytes Exactos)

| Offset | Campo | Tipo C++ | Tamaño | Función en la Malla |
|---:|---|---|---:|---|
| `0` | `magic` | `uint8_t` | `1 B` | Firma fija `0x53` (`'S'` de Semilla); descarta tráfico 802.11 ajeno. |
| `1` | `version` | `uint8_t` | `1 B` | Versión del protocolo (`MESH_PROTO_VERSION = 3`). |
| `2` | `type` | `uint8_t` | `1 B` | Tipo de paquete (`1..10`, enum `PktType`). |
| `3` | `qos` | `uint8_t` | `1 B` | Prioridad `QOS_CRITICAL (0)`, `QOS_HIGH (1)`, `QOS_NORMAL (2)`. |
| `4` | `originId` | `uint8_t` | `1 B` | ID del nodo creador original (`1..250`). *Inmutable extremo-a-extremo.* |
| `5` | `lastHopId` | `uint8_t` | `1 B` | ID del último nodo que transmitió/retransmitió esta trama. *Muta por salto.* |
| `6` | `dstId` | `uint8_t` | `1 B` | Nodo destino (`1..250`) o `0xFF` (`MESH_DST_BROADCAST`). *Inmutable.* |
| `7` | `ttl` | `uint8_t` | `1 B` | *Time-To-Live* inicializado en `MESH_MAX_TTL = 4`. Decrementa en cada salto. |
| `8` | `hops` | `uint8_t` | `1 B` | Contador de saltos recorridos (`0` = vecino directo). Incrementa en cada salto. |
| `9` | `flags` | `uint8_t` | `1 B` | Bitmask: `0x01 = MFLAG_NEED_ACK`, `0x02 = MFLAG_IS_SOS`, `0x04 = MFLAG_REPLAYED`. |
| `10..11` | `bootId` | `uint16_t` | `2 B` | ID aleatorio TRNG del arranque actual del nodo origen (`Little-Endian`). |
| `12..13` | `seq` | `uint16_t` | `2 B` | Secuencia monotónica por paquete del nodo origen (`Little-Endian`). |

### Catálogo Completo de Tipos de Paquete (`PktType`) y Tamaños Reales

| Código | Identificador | Prioridad `QoS` | Payload | Total en Aire | Contenido Exacto del Payload Cifrado |
|---:|---|---|---:|---:|---|
| `1` | `PKT_BEACON` | `QOS_NORMAL (2)` | `44 B` | **`70 B`** | `name[16]`, `uptime_s[4]`, `vbat_x50[1]`, `neighborCount[1]`, `txPdr_x10[2]`, `linkIds[4]`, `linkRssi[4]`, `policyFlags[1]`, `i2cMask[1]`, `schedStartMin[2]`, `schedEndMin[2]`, `scheduleActive[1]`, `hasRtc[1]`, `hasSdHub[1]`, `userCount[1]`, `savedMsgCount[2]`. |
| `2` | `PKT_TELEMETRY` | `QOS_NORMAL (2)` | `36 B` | **`62 B`** | `uptime_s[4]`, `temp_c100[2]`, `hum_x100[2]`, `pres_hpa10[2]`, `vib_mg[2]`, `pm25[2]`, `pm10[2]`, `vrms_x10[2]`, `irms_x100[2]`, `uv_x100[2]`, `ph_x100[2]`, `mq135_raw[2]`, `vbat_x50[1]`, `sensorFlags[1]`, `simulated[1]`, `freeHeapKB[1]`, `txPdr_x10[2]`, `reserved[2]`. |
| `3` | `PKT_CHAT` | `QOS_HIGH (1)` o `CRITICAL (0)` si SOS | `196 B` | **`222 B`** | `fromCarnet[14]`, `toCarnet[14]` (`""` = General, `"<carnet>"` = DM Privado), `senderName[16]`, `text[150]`, `isSos[1]`, `isSync[1]`. |
| `4` | `PKT_ACK` | `QOS_HIGH (1)` | `6 B` | **`32 B`** | `ackOriginId[1]`, `ackHops[1]`, `ackBootId[2]`, `ackSeq[2]`. |
| `5 / 6` | `PKT_PING` / `PONG` | `QOS_HIGH (1)` | `12 B` | **`38 B`** | `pingId[2]`, `originMs[4]`, `rxRssi[1]`, `rxHops[1]`, `reserved[4]`. |
| `7` | `PKT_ADMIN_CMD` | `QOS_CRITICAL (0)` | `28 B` | **`54 B`** | `adminSecret[4]`, `cmdMask[1]`, `newNodeId[1]`, `policyFlags[1]`, `reserved[1]`, `schedStartMin[2]`, `schedEndMin[2]`, `newName[16]`. |
| `8` | `PKT_TIME_SYNC` | `QOS_HIGH (1)` | `8 B` | **`34 B`** | `unixEpoch[4]`, `tzOffsetMin[2]`, `reserved[2]`. |
| `9` | `PKT_USER_SYNC` | `QOS_HIGH (1)` | `36 B` | **`62 B`** | `carnet[14]`, `name[16]`, `passHash[4]` (FNV-1a 32-bit), `flags[2]` (`bit0=activo`, `bits 8..15=permisos UPERM_*`). |
| `10` | `PKT_SYNC_REQ` | `QOS_HIGH (1)` | `6 B` | **`32 B`** | `knownMsgs[2]`, `knownUsers[1]`, `reserved[1]`, `reqId[2]`. |

---

## 1.6 Enrutamiento Multi-Salto, Prevención de Colisiones y Calidad de Servicio (`QoS`)

### Inundación Controlada con *Jitter* Aleatorio (*Controlled Flooding with Collision-Avoidance Jitter*)
En redes inalámbricas de difusión (`FF:FF:FF:FF:FF:FF`), si dos nodos vecinos escuchan simultáneamente un paquete y lo retransmiten de inmediato en el mismo microsegundo, se produce el clásico problema de **tormenta de difusión (*Broadcast Storm* y colisión sincrónica)** [8]. `Semilla v3.3` lo resuelve mediante cuatro reglas en `mesh_net.cpp`:

1. **Filtro de Deduplicación Inmediata:** Todo paquete cuya tupla `(originId, bootId, seq)` ya exista en el buffer circular `g_dedup` se descarta en tiempo $O(N)$ (`dupDropped++`) y **jamás se retransmite**.
2. **Control de Alcance por `TTL` y Política de Rol:** Solo retransmiten los nodos cuya política administrativa tenga activo el bit `POL_RELAY` (`0x04`) y únicamente si `hdr.ttl > 1` (decrementando `ttl--`, incrementando `hops++` y actualizando `lastHopId = g_myId`).
3. **Retardo Aleatorio de Retransmisión (*Relay Jitter*):** Los paquetes a reenviar no salen instantáneamente; se insertan en `g_fwd[]` con un tiempo de espera pseudoaleatorio diferenciado por prioridad (`8–25 ms` para `QOS_CRITICAL`, `18–55 ms` para tráfico estándar), desfasando las transmisiones de vecinos y evitando colisiones en el aire.
4. **Doble Mecanismo de Confirmación (`Passive ACK` + `Explicit ACK`) y Retransmisión:**
   - **ACK Pasivo (*Overhearing*):** Cuando el nodo emisor escucha a cualquiera de sus vecinos retransmitir su propio paquete (`h.originId == g_myId`), confirma instantáneamente que la trama ya entró en la malla (`MSG_IN_MESH`, `✓`).
   - **ACK Explícito Extremo-a-Extremo (`PKT_ACK`):** Los receptores generan un `PKT_ACK` de `32 B` hacia el `originId`, cambiando el estado del mensaje a **Entregado (`MSG_DELIVERED`, `✓✓`)** con conteo exacto de nodos que confirmaron recepción.
   - Si vence `QOS_ACK_TIMEOUT_MS = 450 ms` (más jitter aleatorio `20–90 ms`) sin confirmación, el motor reintenta hasta `3 veces` para Chat/DM (`QOS_CHAT_RETRIES`) y hasta `4 veces` para alertas `SOS` y comandos `Admin` (`QOS_SOS_RETRIES`).

### Planificador Estricto de 3 Colas `QoS`
El despachador de salida en `TaskNetwork` (Core 0) drena tres colas FreeRTOS independientes con prioridad estricta (`qTx[0]` $\succ$ `qTx[1]` $\succ$ `qTx[2]`):
- **`qTx[0]` (`QOS_CRITICAL`, 6 slots):** Alertas de emergencia `SOS` y `PKT_ADMIN_CMD`. Siempre salen primero.
- **`qTx[1]` (`QOS_HIGH`, 10 slots):** Mensajes `Chat`, `DM Privados`, `PKT_ACK`, `PKT_PING/PONG`, `PKT_USER_SYNC` y `PKT_TIME_SYNC`.
- **`qTx[2]` (`QOS_NORMAL`, 14 slots):** `PKT_TELEMETRY`, `PKT_BEACON` (cada `4 s`) y ráfagas diferidas de sincronización SD.

---

## 1.7 Seguridad Criptográfica Extremo-a-Extremo (`AES-256-GCM` + Token `TRNG`)

Dado que `ESP-NOW` en modo *broadcast* no permite usar el cifrado CCMP unicast limitado a 6–17 pares fijos del hardware MAC 802.11 [3], `Semilla v3.3` implementa su propia **capa criptográfica autenticada AEAD (*Authenticated Encryption with Associated Data*)** en `crypto_mesh.h` y `crypto_mesh.cpp`, utilizando **`AES-256-GCM`** conforme al estándar **NIST SP 800-38D** [9] acelerado por el coprocesador AES en silicio del ESP32-S3 (`mbedtls/gcm.h`).

### Construcción Matemática del Cifrado en `crypto_mesh.cpp`

1. **Derivación de Clave de 256 bits (`FIPS 180-4` [10]):**
   A partir de la frase precompartida de red `MESH_NET_PSK`, el nodo calcula en el arranque:

   $$K = \text{SHA-256}(\text{MESH\_NET\_PSK}) \in \{0,1\}^{256}$$

2. **Token Criptográfico Único por Mensaje (`32 bits TRNG`) y Vector de Inicialización (`Nonce` de 96 bits):**
   Antes de cifrar cualquier trama, se invoca `esp_random()`, el cual muestrea ruido térmico del front-end RF/ADC interno del ESP32-S3 [7] para generar `msgToken` de `4 bytes`. El `Nonce` $IV$ de `12 bytes` (`96 bits`, longitud óptima recomendada por NIST SP 800-38D [9]) se construye concatenando:

   $$IV_{96} = \text{originId}_{(1\text{B})} \parallel \text{type}_{(1\text{B})} \parallel \text{bootId}_{(2\text{B})} \parallel \text{seq}_{(2\text{B})} \parallel \text{msgToken}_{(4\text{B})} \parallel \texttt{"S3"}_{(2\text{B})}$$

   > **Propiedad de Seguridad Semántica (IND-CPA):** Aunque un usuario envíe dos veces exactamente el mismo texto `"Hola"`, el cambio en `seq` y en los 32 bits aleatorios de `msgToken` garantiza un $IV_{96}$ irrepetible, produciendo **dos textos cifrados y dos etiquetas GCM 100 % diferentes**.

3. **Datos Asociados Autenticados Inmutables (`AAD` de 11 Bytes — Compatibilidad Multi-Salto):**
   En una malla multi-salto, los nodos intermedios modifican `lastHopId`, `ttl` y `hops`. Si estos tres campos se incluyeran en el `AAD`, el siguiente salto rechazaría el paquete sin re-cifrarlo. Por diseño, `buildImmutableAad()` autentica exactamente los **11 bytes invariantes extremo-a-extremo**:

   $$\text{AAD}_{11\text{B}} = \text{magic} \parallel \text{version} \parallel \text{type} \parallel \text{qos} \parallel \text{originId} \parallel \text{dstId} \parallel \text{flags} \parallel \text{bootId} \parallel \text{seq}$$

   Cualquier intento de un atacante externo por falsificar el remitente (`originId`), alterar el destino (`dstId`), activar banderas `SOS` (`flags`) o inyectar comandos administrativos falsos invalida la etiqueta de autenticación `GHASH` ($64\text{ bits}$ comparados en **tiempo constante** `diff |= calcTag[i] ^ tagPtr[i]` para evitar ataques laterales de temporización), descartando la trama en el primer salto (`g_stats.authFailed++`).

---

## 1.8 Respaldo Distribuido (`SD Hub`), Auto-Sincronización y Coexistencia `BLE` + `Wi-Fi`

### Arquitectura de Respaldo con 1 Solo Nodo Servidor MicroSD (`SD Hub`)
El firmware `Semilla v3.3` implementa detección automática de almacenamiento al arrancar (`storageBegin()` en `storage.cpp`):
- Si el ESP32-S3 detecta una tarjeta **MicroSD FAT32** insertada en su ranura integrada (`SD_MMC` 1-bit en `GPIO 38/39/40`), activa `sdOk = true`, anuncia `hasSdHub = 1` en todos sus `PKT_BEACON` cada `4 s` y persiste sin límite práctico (hasta `32 GB` SDHC):
  - `/semilla/users.bin`: Base de datos de cuentas (`Carnet` numérico $\le 7$ dígitos, `Nombre` solo letras, `passHash` FNV-1a de 32 bits y máscara de permisos individuales `UPERM_*`).
  - `/semilla/msgs.bin`: Historial completo de mensajes generales y mensajes privados `DM`.
  - `/semilla/telemetry.csv`: Bitácora histórica ambiental exportable para análisis científico.
- Los demás nodos sin MicroSD operan de forma autónoma sobre **`LittleFS`** en su Flash interna (`9.9 MB` disponibles en la partición). Cuando un nodo nuevo entra en zona estable durante la instalación pre-login (`verdict >= 2`), o cuando un nodo caído regresa a la malla y escucha un beacon del `SD Hub`, emite automáticamente `PKT_SYNC_REQ`; el `SD Hub` responde con un **goteo controlado (*drip-sync* cada `160 ms`)** de cuentas y mensajes recientes para no saturar el canal de radio.

### Coexistencia de triple pila en `2.4 GHz`: `SoftAP` + `ESP-NOW` + `BLE GATT`
El `ESP32-S3` posee un único transceptor físico de `2.4 GHz` compartido mediante un árbitro de coexistencia por división de tiempo (*Hardware Coexistence Manager*) entre el módem Wi-Fi y el módem Bluetooth LE 5.0 [3], [4]. Para que las tres interfaces operen simultáneamente sin bloquearse:
1. **Orden estricto de inicialización (`Semilla_v2_ESPNOW.ino`, líneas 127–140):** `WiFi SoftAP (Canal 6)` $\rightarrow$ `ESP-NOW (Canal 6)` $\rightarrow$ `BLE GATT Server`.
2. **Modo de ahorro de módem obligatorio:** `esp_wifi_set_ps(WIFI_PS_MIN_MODEM)` cede ventanas temporales deterministas del front-end RF al controlador BLE (`WIFI_PS_NONE` bloquearía las notificaciones BLE).
3. **Protocolo RPC unificado sobre `BLE` (`ble_bridge.cpp`):** Implementa el servicio **Nordic UART (`6E400001-B5A3-F393-E0A9-E50E24DCCA9E`)** con `MTU = 512 B` y fragmentación en bloques de `180 B`, traduciendo líneas `REQ|<id>|<ruta>|<token>|<body>\n` $\leftrightarrow$ `RES|<id>|<code>|<json>\n` hacia exactamente el mismo despachador `dispatchApi()` que sirve a clientes HTTP Wi-Fi. Así el usuario en **Android (APK nativo)** o **iPhone (Bluefy)** controla la malla sin desconectarse de su red Wi-Fi ni perder acceso a internet, manteniendo `http://192.168.4.1` como respaldo **App Standalone de pantalla completa en iPhone 100 % sin internet**.

---

# PARTE II — Electrónica del Nodo: Potencia, Radio de Largo Alcance y Bus Modular `I²C`

## 2.1 Arquitectura de Alimentación Autónoma (`Li-Po 1S` + `IP5310` + `AMS1117-3.3`)

Los intentos previos con módulos simples `TP4056` sin gestión de ruta de carga (*Load Sharing*) presentan una falla clásica documentada en literatura de diseño embebido: si el sistema consume corriente continuamente ($\sim 150\text{ mA}$) mientras el `TP4056` carga la batería, el cargador nunca detecta el umbral de corte por corriente de cola ($I_{\text{term}} = 0.1 C$), sobrecargando la celda; o bien, tras una descarga profunda, la caída en diodos Schottky externos o el consumo inmediato del sistema impiden rearmar la carga.

Para resolverlo de raíz con alta eficiencia y bajo costo, el subsistema de energía de cada nodo Semilla se estructura en **tres etapas en cascada**:

1. **Almacenamiento Primario (`BT1`):** Celda de polímero de litio (**Li-Po 1S**) plana de **$3.7\text{ V}$ nominales ($4.20\text{ V}$ carga completa, $3.00\text{ V}$ corte)** y capacidad $C_{\text{bat}} = 4000\text{ mAh}$ ($E_{\text{nom}} = 3.7\text{ V} \times 4.0\text{ Ah} = 14.8\text{ Wh}$), equipada de fábrica con su circuito protector **BMS 1S** (`DW01A` + doble MOSFET `FS8205A`) contra sobrecarga ($>4.28\text{ V}$), sobredescarga ($<2.50\text{ V}$) y cortocircuito.
2. **Gestión de Carga, *Power-Path* y Elevación a `+5.0 V` (`U1` — Injoinic `IP5310` [11]):**
   - **Cargador conmutado síncrono:** Carga desde puerto `USB Tipo-C` hasta $3.0\text{ A}$ con eficiencia de hasta **$92\%$** y control adaptativo de corriente de entrada.
   - **Convertidor *Boost* síncrono integrado:** Eleva los $3.0\text{–}4.2\text{ V}$ de la celda a un bus regulado de **`+5.0 V` hasta `3.1 A`** con eficiencia de hasta **$93\%$** operando a $f_{\text{sw}} = 500\text{ kHz}$ sobre un único inductor blindado de $1.0\text{ }\mu\text{H}$ [11].
   - **Power-Path (*Pass-Through*):** Permite alimentar el nodo mientras recarga simultáneamente la batería por USB-C sin interrumpir la red.
   - **Condición operativa de carga mínima (*Auto-Standby*):** Al ser un SoC diseñado para bancos de energía, el `IP5310` apaga su etapa *Boost* si la corriente demandada cae por debajo de $\sim 45\text{–}60\text{ mA}$ durante $\sim 30\text{ s}$. En la operación continua de Fase I, el nodo Semilla activo (`ESP32-S3` con `WIFI_PS_MIN_MODEM` + `ESP-NOW` + `BLE`) demanda entre **$115\text{ mA}$ y $190\text{ mA}$** continuos en `+5.0 V`, manteniéndose **permanentemente por encima del umbral** sin apagados espurios.
3. **Regulación Lineal Limpia de `+3.3 V` para RF e Instrumentación (`U2` — `AMS1117-3.3` [12]):**
   - El bus `+5.0 V` alimenta directamente:
     - El pin `5V / VIN` del **ESP32-S3 DevKit** (cuyo regulador interno abastece exclusivamente los picos digitales del procesador y Wi-Fi/BLE).
     - El pin `5V` del co-procesador **`Arduino Nano`** y la regleta de **sensores analógicos de `5 V`**, más la referencia `HV` del **`BSS138`**.
   - En paralelo, el regulador lineal **`AMS1117-3.3`** toma `+5.0 V` (`VIN`) y genera un **raíl limpio y aislado de `+3.3 V` (`800 mA` continuos máx., tolerancia $\pm 1.5\%$ [12])** dedicado exclusivamente al transceptor **`SX1276 LoRa (915 MHz)`**, al multiplexor **`TCA9548A`**, a la referencia `LV` del **`BSS138`** y a los sensores `I²C` de `3.3 V`.
   - **Ventaja electrónica clave:** El rechazo de rizado de fuente (*PSRR* $\approx 60\text{–}75\text{ dB}$ [12]) del LDO lineal `AMS1117-3.3`, asistido por capacitores de desacoplo `100 µF` electrolítico + `100 nF` cerámico `X7R`, filtra el rizado de conmutación de $500\text{ kHz}$ proveniente del *Boost* `IP5310`, entregando una alimentación ultra-limpia indispensable para el sintetizador PLL de `915 MHz` del `SX1276` y sensores de precisión.

---

## 2.2 Presupuesto Energético, Filtrado de Rizado y Cálculo Térmico

### Presupuesto de Corriente por Subsistema (Modo Activo Continuo Fase I)

| Subsistema | Riel | Corriente Reposo / RX | Pico TX / Escritura | Promedio Ponderado |
|---|---|---:|---:|---:|
| `ESP32-S3-WROOM-1` (`ESP-NOW` + `BLE` + `SoftAP`, `WIFI_PS_MIN_MODEM`) [4] | `+5.0 V` (VIN) | $95\text{ mA}$ | $340\text{ mA}$ (ráfagas $<3\text{ ms}$) | **$115\text{ mA}$** |
| Tarjeta `MicroSD` en modo `SD_MMC` (solo en el 1 Nodo `SD Hub`) | `+3.3 V` (PCB) | $1\text{ mA}$ | $85\text{ mA}$ (escritura) | **$5\text{ mA}$** |
| Multiplexor `TCA9548A` + `BSS138` + sensor `I²C` (`BME280`/`AHT20`) [13] | `+3.3 V` (`U2`) | $1.5\text{ mA}$ | $3\text{ mA}$ | **$2\text{ mA}$** |
| Radio `Semtech SX1276` (`915 MHz`, RX continuo + 1% ciclo TX $+20\text{ dBm}$) [14] | `+3.3 V` (`U2`) | $10.8\text{ mA}$ | $120\text{ mA}$ | **$12\text{ mA}$** |
| Co-procesador `Arduino Nano` (`ATmega328P` @ 16 MHz, sin sensores calefactados) [15] | `+5.0 V` | $19\text{ mA}$ | $22\text{ mA}$ | **$20\text{ mA}$** |
| **Total Nodo Estándar (con LoRa + Nano, sin calefactor MQ)** | **Total en `+5.0 V`** | — | — | **$\approx 149\text{ mA}$ @ $5.0\text{ V}$** |

*(Nota: Si se conecta un sensor de gases con resistencia calefactora como el `MQ-135` ($\sim 150\text{ mA}$ a $5\text{ V}$), dicho sensor debe alimentarse solo en nodos con respaldo solar/USB o conmutarse mediante un MOSFET controlado por el Arduino Nano).*

### Cálculo Real de Autonomía con Batería de `4000 mAh`
Considerando una potencia media en el bus de `+5.0 V` de $P_{\text{carga}} = 5.0\text{ V} \times 0.149\text{ A} = 0.745\text{ W}$ y una eficiencia conservadora del *Boost* `IP5310` de $\eta_{\text{boost}} = 0.90$ [11], la corriente media extraída de la celda Li-Po a $V_{\text{bat,nom}} = 3.7\text{ V}$ es:

$$I_{\text{bat}} = \frac{P_{\text{carga}}}{V_{\text{bat,nom}} \cdot \eta_{\text{boost}}} = \frac{0.745\text{ W}}{3.7\text{ V} \times 0.90} \approx 0.2237\text{ A} = 223.7\text{ mA}$$

La autonomía continua sin recarga para una celda de $4000\text{ mAh}$ (factor de capacidad útil descargable al $90\%$ antes del corte de $3.0\text{ V}$) resulta en:

$$T_{\text{autonomía}} = \frac{4000\text{ mAh} \times 0.90}{223.7\text{ mA}} \approx \mathbf{16.1\text{ horas continuas}}$$

*(Para un nodo repetidor puro sin Arduino Nano ni LoRa —consumo medio $\sim 115\text{ mA}$ en $5\text{ V}$—, $I_{\text{bat}} \approx 172\text{ mA}$ y la autonomía asciende a **$\approx 20.9\text{ horas}$**).*

### Verificación Térmica del Regulador Lineal `AMS1117-3.3` (`U2`)
La caída de tensión mínima (*dropout*) del `AMS1117-3.3` es $V_{\text{DO}} \le 1.3\text{ V}$ [12]; dado que recibe $V_{\text{IN}} = 5.0\text{ V}$, dispone de un margen holgado de $5.0 - 3.3 = 1.7\text{ V} > 1.3\text{ V}$. Incluso durante un pico simultáneo de transmisión `LoRa` a $+20\text{ dBm}$ ($120\text{ mA}$) más sensores ($10\text{ mA}$), la disipación pico en `U2` es:

$$P_{D,\max} = (5.0\text{ V} - 3.3\text{ V}) \times 0.130\text{ A} = 0.221\text{ W}$$

Y la disipación promedio es apenas $1.7\text{ V} \times 0.014\text{ A} = \mathbf{0.024\text{ W}}$ (incremento térmico $< 3\text{ }^\circ\text{C}$ en encapsulado `SOT-223`, completamente frío sin disipador).

---

## 2.3 Subsistema de Largo Alcance Sub-GHz (`Semtech SX1276` LoRa `915 MHz`)

Para enlaces troncales entre nodos separados por cientos de metros, vegetación densa o múltiples muros donde la banda de `2.4 GHz` se atenúa rápidamente, el nodo incorpora el transceptor **Semtech `SX1276`** operando en la banda libre **ISM de `915 MHz` (`902–928 MHz`, Región 2 ITU — América / Guatemala)** [14].

### Fundamento Físico de la Ganancia de Alcance (`LoRa CSS` vs `2.4 GHz`)
1. **Menor pérdida en espacio libre por frecuencia ($915\text{ MHz}$ vs $2437\text{ MHz}$):**
   Por la ecuación de Friis, reducir la frecuencia portadora en un factor de $\frac{2437}{915} = 2.663$ reduce la pérdida de propagación en espacio libre en:

   $$\Delta FSPL = 20 \log_{10}\left(\frac{2437}{915}\right) = \mathbf{+8.51\text{ dB}}$$

   además de presentar menor absorción dieléctrica en paredes de concreto húmedo y follaje agrícola.
2. **Modulación *Chirp Spread Spectrum* (`CSS`) y Ganancia de Procesamiento:**
   El módem `LoRa` codifica cada símbolo en barridos lineales de frecuencia (*chirps*) de ancho de banda $BW \in \{125, 250, 500\}\text{ kHz}$ y factor de dispersión $SF \in \{7,\dots,12\}$ ($2^{SF}$ chips por símbolo), logrando demodular señales **hasta $20\text{ dB}$ por debajo del piso de ruido térmico** [14]:
   - Potencia TX (`PA_BOOST`): **$+20\text{ dBm}$ ($100\text{ mW}$)**
   - Sensibilidad RX (`SF12, BW = 125 kHz`): **$-148\text{ dBm}$** (o $-136\text{ dBm}$ en `SF11`, $-123\text{ dBm}$ en `SF7`)
   - **Presupuesto máximo de enlace (*Link Budget*):** **$168\text{ dB}$** ($+50.5\text{ dB}$ adicionales sobre los $117.5\text{ dB}$ de `ESP-NOW`, multiplicando el alcance lineal teórico por más de un orden de magnitud).

### Adaptación de Antena de `915 MHz` y Reglas Eléctricas Críticas
- **Longitud resonante de cuarto de onda ($\lambda / 4$):** Para un monopolo o antena helicoidal sintonizada a $f = 915\text{ MHz}$ (con factor de velocidad del conductor $k \approx 0.95$):

  $$L_{\lambda/4} = \frac{c}{4 \cdot f} \cdot k = \frac{2.998 \times 10^8\text{ m/s}}{4 \times 915 \times 10^6\text{ Hz}} \times 0.95 \approx \mathbf{7.78\text{ a }8.19\text{ cm}}$$

- **Dos reglas físicas inquebrantables de montaje:**
  1. **Tensión máxima absoluta de alimentación:** El `SX1276` admite **`1.8 V a 3.7 V` (`3.3 V` nominales desde `U2 AMS1117-3.3`)** [14]. Conectarlo a `+5.0 V` destruye irreversiblemente el integrado.
  2. **Prohibido energizar en transmisión sin antena:** Nunca ejecutar `LoRa.beginPacket()` / TX sin tener la antena de `915 MHz` soldada al pad `ANA/ANT`; la onda estacionaria reflejada ($\text{VSWR} \to \infty$) destruye el transistor de salida `PA_BOOST`.
  3. **Paso físico del módulo SMD (`2.0 mm`):** Los módulos `SX1276` tipo `RFM95` almenados poseen separación entre pads de **`2.00 mm`** (no `2.54 mm`), por lo que deben montarse sobre una placa adaptadora `2.0 mm → 2.54 mm` o soldarse con conductores cortos calibre `26–28 AWG` hacia la placa perforada.

---

## 2.4 Teoría y Cálculo Eléctrico del Bus `I²C` Modular (`NXP UM10204`)

El bus **`I²C` (*Inter-Integrated Circuit*)** consta de dos líneas bidireccionales de **drenador abierto (*open-drain*)**: `SDA` (datos) y `SCL` (reloj), operadas en Semilla en **Modo Estándar (`100 kHz`)** para máxima inmunidad a capacitancia parásita en conectores modulares [16].

Conforme a la Sección 7.1 de la especificación oficial **NXP `UM10204`** [16], el valor de las resistencias *pull-up* $R_p$ hacia $V_{DD} = 3.3\text{ V}$ está acotado inferiormente por la corriente máxima de sumidero en estado bajo ($I_{OL} = 3\text{ mA}$ a $V_{OL,\max} = 0.4\text{ V}$) y superiormente por el tiempo máximo de subida ($t_{r,\max} = 1000\text{ ns}$ en modo `100 kHz`) frente a la capacitancia total del bus $C_b \le 400\text{ pF}$:

$$R_{p(\min)} = \frac{V_{DD} - V_{OL(\max)}}{I_{OL}} = \frac{3.3\text{ V} - 0.4\text{ V}}{3\text{ mA}} = \mathbf{967\text{ }\Omega}$$

$$R_{p(\max)} = \frac{t_{r(\max)}}{0.8473 \cdot C_b}$$

Para una placa modular con $C_b \approx 120\text{ pF}$ (pistas + conectores cortos `< 25 cm`):

$$R_{p(\max)} = \frac{1000 \times 10^{-9}\text{ s}}{0.8473 \times 120 \times 10^{-12}\text{ F}} \approx \mathbf{9.83\text{ k}\Omega}$$

El valor seleccionado de **`4.7 kΩ`** ($967\text{ }\Omega < 4.7\text{ k}\Omega < 9.83\text{ k}\Omega$) se sitúa exactamente en el centro geométrico de la ventana óptima, limitando la corriente estática por línea a solo $\frac{3.3\text{ V}}{4.7\text{ k}\Omega} = 0.70\text{ mA}$ con flancos limpios ($t_r \approx 480\text{ ns}$).

---

## 2.5 Traslación Bidireccional de Nivel Lógico `3.3 V ↔ 5.0 V` (`BSS138` / `AN97055`)

El `ESP32-S3` y el `TCA9548A` operan a lógica CMOS de **`3.3 V`** (sus GPIOs **no son tolerantes a `5 V`**; máximo absoluto $V_{DD} + 0.3\text{ V} = 3.6\text{ V}$ [4]), mientras que el **`Arduino Nano`** opera a **`5.0 V`** (donde su umbral mínimo de nivel alto `I²C` es $V_{IH,\min} = 0.7 \cdot V_{CC} = 3.5\text{ V}$, superior a $3.3\text{ V}$ [15]). Conectarlos directamente provocaría tanto riesgo eléctrico para el ESP32-S3 como margen de ruido negativo en el Nano.

El módulo convertidor de 4 canales emplea el circuito clásico de **Herman Schutte (Philips/NXP Application Note `AN97055` [17])**, compuesto por un MOSFET canal N de enriquecimiento **`BSS138`** ($V_{GS(\text{th})} \approx 0.8\text{–}1.5\text{ V}$ [18]) y dos resistencias *pull-up* de `10 kΩ` por línea:
- **Compuerta (`Gate`, `G`):** Conectada permanentemente a `LV = +3.3 V`.
- **Fuente (`Source`, `S`):** Conectada al bus `SDA/SCL` del lado de bajo voltaje (`3.3 V`) con *pull-up* a `+3.3 V`.
- **Drenador (`Drain`, `D`):** Conectado al bus `SDA/SCL` del lado de alto voltaje (`5.0 V`) con *pull-up* a `+5.0 V` (el diodo intrínseco de sustrato apunta de `Source` hacia `Drain`).

### Tres Estados Físicos de Operación (`AN97055` [17])
1. **Bus en Reposo (Nivel ALTO en ambos lados):** Ningún dispositivo drena corriente. `Source` sube a `3.3 V`, por lo que $V_{GS} = 3.3\text{ V} - 3.3\text{ V} = 0\text{ V} < V_{GS(\text{th})}$. El MOSFET `BSS138` permanece **en corte (OFF)** y el diodo parásito está polarizado en inversa ($V_D = 5.0\text{ V} > V_S = 3.3\text{ V}$). Ambos lados quedan aislados a sus tensiones nominales (`3.3 V` y `5.0 V`).
2. **El lado de `3.3 V` (`ESP32-S3` / `TCA9548A`) tira la línea a BAJO (`0 V`):** `Source` cae a $\approx 0\text{ V}$, elevando $V_{GS} = 3.3\text{ V} - 0\text{ V} = +3.3\text{ V} > V_{GS(\text{th})}$. El MOSFET entra **en conducción (ON)** y arrastra el `Drain` (lado `5.0 V`) a nivel BAJO ($\approx 0\text{ V}$).
3. **El lado de `5.0 V` (`Arduino Nano`) tira la línea a BAJO (`0 V`):** `Drain` cae a $0\text{ V}$. Inicialmente el **diodo intrínseco de sustrato** conduce y baja `Source` hasta $\approx 0.7\text{ V}$; en ese instante $V_{GS} = 3.3\text{ V} - 0.7\text{ V} = 2.6\text{ V} > V_{GS(\text{th})}$, encendiendo por completo el canal del MOSFET y igualando `Source` a $\approx 0\text{ V}$ sin caída de diodo residual.

---

## 2.6 Multiplexación de 8 Canales (`TCA9548A`) y Co-Procesador Esclavo (`Arduino Nano 5 V`)

### Resolución de Colisiones de Dirección con `TCA9548A` (`SCPS207` [13])
Muchos sensores ambientales comerciales tienen dirección `I²C` fija en hardware (por ejemplo, el `AHT20` solo responde en `0x38`, y el `BME280` solo admite `0x76` o `0x77`). Si el usuario conecta dos módulos del mismo sensor en la carcasa de una Semilla, colisionarían en el bus.

El multiplexor **Texas Instruments `TCA9548A`** (`0x70` con `A0 = A1 = A2 = GND`) divide el bus maestro del ESP32-S3 (`GPIO 15 = SDA`, `GPIO 16 = SCL`) en **8 sub-canales aislados (`SD0/SC0` a `SD7/SC7`)** [13]:
- Para seleccionar el canal $k \in \{0,\dots,7\}$, el ESP32-S3 escribe un único byte de máscara `(1 << k)` a la dirección `0x70`:
  ```cpp
  Wire.beginTransmission(0x70);
  Wire.write(1 << channel);   // Activa unicamente el canal k (0..7)
  Wire.endTransmission();
  ```
- Al escanear secuencialmente los 8 canales cada `15 s` (`I2C_RESCAN_PERIOD_MS`), el ESP32-S3 descubre sensores conectados en caliente (*Plug & Play*), incluso si hay múltiples sensores idénticos en distintos puertos físicos de la carcasa.

### El `Arduino Nano (ATmega328P @ 5 V)` como Puente Universal de Sensores Analógicos/Digitales
Sensores industriales y de laboratorio frecuentes en Semilla (`MQ-135` gases, `PH4502C` pH de agua, `ACS712` corriente, `ZMPT101B` voltaje AC, `HC-SR04` ultrasónico, celdas/sensores de humedad y efecto Hall) operan nativamente a **`5.0 V`**. En lugar de diseñar divisores resistivos específicos en cada pin del ESP32-S3 (cuyo ADC satura a $\sim 3.1\text{ V}$ y pierde el `ADC2` cuando Wi-Fi está activo), el **`Arduino Nano`** se conecta al **Canal 0 del `TCA9548A`** a través del **`BSS138`** y cumple tres funciones:

1. **Muestreo Analógico Nativo `0–5.0 V`:** Su convertidor SAR de `10 bits` (`A0..A3`, `A6..A7`; `A4` y `A5` quedan reservados para `I²C`) digitaliza señales de `0 a 5.00 V` con resolución $\Delta V = \frac{5000\text{ mV}}{1024} = 4.883\text{ mV/LSB}$ y alta linealidad [15], además de leer pulsos digitales de `5 V` (ej. `Echo` de `HC-SR04` en `D2/D3`) sin riesgo de sobretensión.
2. **Acondicionamiento y Promediado Local:** Filtra ruido mediante media móvil/mediana de muestras antes de reportar al maestro.
3. **Protocolo Estándar `Semilla-Bus` de 8 Bytes (inspirado en `IEEE Std 1451.4 TEDS` [19]):**
   Configurado como esclavo `I²C` en el rango `0x20..0x27` (`Wire.begin(0x20)` + `Wire.onRequest(...)`), responde siempre una trama compacta y autodescriptiva de **8 bytes** definida en `i2c_plugplay.h`:

   | Byte | Campo | Descripción |
   |---:|---|---|
   | `0` | `0x53` (`'S'`) | Byte mágico de identificación de módulo `Semilla-Bus`. |
   | `1` | `sensorType` | Código de tipo de tarjeta (`0x01=Aire/MQ`, `0x02=Agua/pH`, `0x03=Eléctrico`, `0x04=Suelo/Ultrasónico`). |
   | `2..3` | `val1_x100` | Medición primaria escalada $\times 100$ (`int16_t` Little-Endian). |
   | `4..5` | `val2_x100` | Medición secundaria escalada $\times 100$ (`int16_t` Little-Endian). |
   | `6` | `statusFlags` | Bitmask de validez/calentamiento del sensor (`bit0 = listo`, `bit1 = alerta`). |
   | `7` | `xorChecksum` | `byte[0] ^ byte[1] ^ ... ^ byte[6]` para descartar lecturas corruptas por ruido en el bus. |

---

## 2.7 Interfaz Nativa de Almacenamiento Masivo `SD_MMC` 1-Bit (`GPIO 38/39/40`)

En la placa **`ESP32-S3-WROOM-1 (N16R8)`** con zócalo MicroSD integrado en PCB, la tarjeta no utiliza el bus SPI genérico, sino el **controlador periférico nativo `SDMMC Host` en modo de 1 bit de datos** a `20 MHz` (`SDMMC_FREQ_DEFAULT`) [4], [7]:
- **`CMD` (`GPIO 38`):** Línea bidireccional de comandos y respuestas SD.
- **`CLK` (`GPIO 39`):** Señal de reloj síncrono generada por el ESP32-S3.
- **`D0` (`GPIO 40`):** Línea serial bidireccional de bloques de datos (`512 B/sector`).

Esta arquitectura aporta **dos ventajas decisivas de hardware**:
1. **Cero cables externos para el Nodo Servidor (`SD Hub`):** Basta insertar una tarjeta MicroSD `SDHC` (`4 GB` o `32 GB`) formateada en `FAT32` (mediante el utilitario `Formatear_SD_ESP32S3.ino`) en un único nodo.
2. **Liberación total del bus `FSPI` (`GPIO 10, 11, 12, 13`):** Al no compartir el bus SPI con la tarjeta MicroSD, el transceptor **`SX1276 LoRa (915 MHz)`** dispone del bus `FSPI` de forma 100 % exclusiva, eliminando conflictos de *Chip Select* (`CS`) e interrupciones `DIO0` durante escrituras concurrentes en disco.

---

# PARTE III — Diagramas de Flujo: Arquitectura Lógica de Software e Integración de Hardware

## 3.1 Flujo de Arranque, Coexistencia RF y Planificación Dual-Core FreeRTOS

El siguiente diagrama representa la secuencia exacta de inicialización en `Semilla_v2_ESPNOW.ino`, mostrando el orden obligatorio de coexistencia del front-end de `2.4 GHz` y el reparto de tareas en los dos núcleos `Xtensa LX7` del `ESP32-S3`:

```mermaid
flowchart TD
    BOOT(["Encendido / Reset ESP32-S3"]) --> SER["Serial 115200 bps"]
    SER --> FS["storageBegin(): Montar LittleFS"]
    FS --> SDCHK{"¿Tarjeta MicroSD en SD_MMC (GPIO 38/39/40)?"}
    SDCHK -- "Sí (FAT32 OK)" --> SDHUB["Activar Modo Servidor SD Hub (/semilla/*.bin, .csv)"]
    SDCHK -- "No detectada" --> SDFS["Modo Nodo Estándar (Respaldo LittleFS)"]
    SDHUB --> LOAD["Cargar Usuarios, Mensajes y Buffer Store-and-Forward"]
    SDFS --> LOAD
    LOAD --> ID["meshInitIdentity(): Leer NVS 'semilla3' o ID = 1 + (MAC[5] % 250) + BootID TRNG"]
    ID --> STEP1["1. webBegin(): Levantar Wi-Fi SoftAP (Canal fijo 6) + DNS Cautivo"]
    STEP1 --> STEP2["2. meshBegin(): cryptoMeshInit() (SHA-256 -> AES-256) + ESP-NOW (1 Mbps 802.11b + WIFI_PS_MIN_MODEM)"]
    STEP2 --> STEP3["3. bleBridgeBegin(): Servidor GATT Nordic UART (MTU 512, Chunk 180 B)"]
    STEP3 --> RTOS["Crear Cola qTelemetry y Lanzar Tareas FreeRTOS"]

    RTOS --> C0A["Core 0 (Prio 3, 8 KB): TaskNetwork -> meshTick() cada 10 ms"]
    RTOS --> C0B["Core 0 (Prio 1, 10 KB): TaskWeb -> webHandle() + bleBridgeHandle() cada 5 ms"]
    RTOS --> C1A["Core 1 (Prio 2, 6 KB): TaskSensors -> Muestreo + Escaneo I2C Plug & Play"]
```

---

## 3.2 Flujo del Motor de Malla: Descifrado `AES-GCM`, Deduplicación, Relay y Colas `QoS`

El motor `meshTick()` procesa de manera no bloqueante todas las tramas entrantes y salientes garantizando autenticidad criptográfica antes de aceptar o retransmitir cualquier paquete:

```mermaid
flowchart TD
    RX(["Callback ISR onEspNowRecv (Trama <= 250 B + RSSI dBm)"]) --> QRX["Encolar en qRxRaw (20 slots)"]
    QRX --> OPEN{"cryptoMeshOpen(): ¿Tag AES-256-GCM válido (64-bit tiempo constante)?"}
    OPEN -- "Fallo / Alterado" --> DROP1["Descartar trama e incrementar authFailed++"]
    OPEN -- "Auténtico (OK)" --> ECHO{"¿Es eco propio (originId == myId y bootId == myBootId)?"}
    ECHO -- "Sí" --> PACK["Registrar Passive ACK (Mensaje -> En Malla ✓)"]
    ECHO -- "No" --> DEDUP{"¿Tupla (originId, bootId, seq) ya existe en g_dedup[]?"}
    DEDUP -- "Sí (Duplicado)" --> DROP2["Descartar e incrementar dupDropped++"]
    DEDUP -- "No (Nuevo)" --> REG["Registrar en g_dedup[] y actualizar tabla de vecinos / RSSI"]

    REG --> PROC["Procesar según PktType (Beacon, Telemetry, Chat/DM, ACK, Ping, Admin, UserSync, SyncReq)"]
    PROC --> NEEDACK{"¿Bandera MFLAG_NEED_ACK activa?"}
    NEEDACK -- "Sí" --> SACK["Emitir PKT_ACK hacia originId (QoS 1)"]
    NEEDACK -- "No" --> RELCHK{"¿POL_RELAY activo y hdr.ttl > 1 y no es unicast local?"}
    SACK --> RELCHK

    RELCHK -- "No" --> END1(["Fin ciclo RX"])
    RELCHK -- "Sí" --> JITTER["Decrementar ttl--, hops++, lastHopId=myId y agendar en g_fwd[] con Jitter aleatorio (8-55 ms)"]
    JITTER --> QOS["Encolar según prioridad estricta: qTx[0 Crítico] > qTx[1 Alto] > qTx[2 Normal]"]
    QOS --> SEAL["cryptoMeshSeal(): Generar msgToken TRNG (32-bit) + Cifrar AES-256-GCM"]
    SEAL --> TX(["esp_now_send(FF:FF:FF:FF:FF:FF) @ +19.5 dBm, 1 Mbps"])
```

---

## 3.3 Secuencia de Instalación RF Pre-Login y Auto-Sincronización con el `SD Hub`

Cuando se despliega un nodo nuevo en campo, el instalador mide la calidad del enlace **antes de iniciar sesión** y el firmware sincroniza automáticamente las cuentas y mensajes en cuanto detecta estabilidad RF:

```mermaid
sequenceDiagram
    participant U as "Teléfono (BLE / App Local)"
    participant N as "Nodo Nuevo (Sin Cuentas)"
    participant M as "Vecinos en Malla"
    participant H as "Nodo Servidor MicroSD (SD Hub)"

    U->>N: "Abrir pestaña Instalar -> POST /api/install/start (Sin Login)"
    loop "Sondeo RF cada 600 ms (ventana de 20 muestras)"
        N->>M: "Broadcast PKT_PING cifrado AES-256-GCM"
        M-->>N: "PKT_PONG (RSSI real en dBm + RTT ms)"
        U->>N: "GET /api/install"
        N-->>U: "RSSI medio, PDR %, Jitter dB, Veredicto (0..3)"
    end
    Note over N: "Enlace alcanza Zona Verde (Veredicto >= 2: RSSI >= -76 dBm, PDR >= 85%)"
    N->>H: "Auto-disparo automático: PKT_SYNC_REQ (sin botón manual)"
    loop "Goteo controlado (Drip-Sync cada 160 ms)"
        H-->>N: "PKT_USER_SYNC (Carnet, Nombre, Hash, Permisos UPERM_*)"
        H-->>N: "PKT_CHAT (isSync=1: Mensajes recientes globales y DM)"
    end
    N-->>U: "Estado cambia automáticamente a: Sincronizado con la red"
    U->>N: "Cambiar a pestaña Carnet -> POST /api/login (Acceso inmediato)"
```

---

## 3.4 Flujo de Transporte Dual (`BLE GATT` / `HTTP`) y Control de Acceso por Rol y Permisos

Tanto las peticiones por Bluetooth BLE como por Wi-Fi convergen en el mismo despachador `dispatchApi()` (`web_ui.cpp`), aplicando las validaciones de entrada y separación estricta entre **Usuario (`Carnet`)** y **Modo Administrador**:

```mermaid
flowchart LR
    subgraph CLIENTE["Teléfono / Computadora"]
        APP_BLE["App Android APK / iPhone Bluefy (Bluetooth BLE)"]
        APP_WIFI["App Standalone iPhone / Visor PC (Wi-Fi 192.168.4.1)"]
    end

    APP_BLE -- "REQ|id|path|tok|body (Chunks 180 B)" --> BLE_BR["ble_bridge.cpp (Nordic UART)"]
    APP_WIFI -- "HTTP GET / POST" --> WEB_SRV["WebServer Puerto 80"]

    BLE_BR --> DISP["dispatchApi() Unificado (web_ui.cpp)"]
    WEB_SRV --> DISP

    DISP --> VAL["Validaciones v3.3: Carnet solo números (4-7 dígitos) · Nombre solo letras · Duplicados 409 · Anti-Brute-Force (5 fallos -> 30s)"]
    VAL --> ROLE{"¿Rol de Sesión Autenticada?"}

    ROLE -- "Admin (Admin / Landivar2026 en Móvil)" --> V_ADM["Vista Completa: Métricas RF, Distancia ~m, SD Hub, Topología, QoS, Usuarios/Permisos/Borrado, Nodos y OTA Protegido"]
    ROLE -- "Estudiante (Carnet)" --> PERM["Verificar Permisos Individuales en Vivo (UPERM_*)"]
    PERM --> V_USR["Vista Limpia sin Métricas de Red: Solo Sensores (0x01) + Chat General (0x02) + Enviar (0x04) + DM Privado (0x08)"]
```

---

## 3.5 Flujo de Integración Electrónica y Adquisición Modular Plug & Play

El siguiente diagrama resume cómo fluyen la energía (`+5.0 V` y `+3.3 V`) y las señales de datos desde los sensores físicos hasta la trama cifrada de malla:

```mermaid
flowchart LR
    subgraph ENERGIA["Subsistema de Potencia"]
        BAT["Batería Li-Po 3.7 V 4000 mAh + BMS 1S"] --> IP["U1: Injoinic IP5310 (Carga USB-C 3A + Boost 5V 3.1A)"]
        IP -- "+5.0 V" --> SW["SW1 Interruptor General"]
        SW -- "Raíl +5V0" --> LDO["U2: AMS1117-3.3 + C1..C4 (100uF + 100nF)"]
    end

    subgraph SENSORES["Adquisición Modular Plug & Play"]
        S5["Sensores 5 V Analógicos/Digitales (MQ, pH, ACS712, HC-SR04)"] -- "0-5 V" --> NANO["U4: Arduino Nano 5 V (ADC 10-bit -> Esclavo I2C 0x20, 8 Bytes)"]
        NANO -- "I2C 5.0 V" --> BSS["Q1/Q2: BSS138 (Traslación 5V <-> 3.3V)"]
        BSS -- "CH0 (3.3 V)" --> MUX["U3: TCA9548A (Multiplexor I2C 8 Canales, 0x70)"]
        S3["Sensores I2C Nativos 3.3 V (BME280, AHT20, BH1750, DS3231)"] -- "CH1..CH7 (3.3 V)" --> MUX
    end

    subgraph NUCLEO["Núcleo ESP32-S3 y Radios"]
        MUX -- "GPIO 15 (SDA) / GPIO 16 (SCL)" --> ESP["U5: ESP32-S3-WROOM-1 (N16R8)"]
        ESP -- "SD_MMC 1-bit (GPIO 38/39/40)" --> SD["J4: MicroSD FAT32 (Solo en 1 Nodo Hub)"]
        ESP -- "FSPI (GPIO 10/11/12/13, RST=14, DIO0=9)" --> LORA["U6: Semtech SX1276 (LoRa 915 MHz + ANT1)"]
    end

    SW -. "+5V0" .-> ESP
    SW -. "+5V0" .-> NANO
    LDO -. "+3V3 Limpio" .-> MUX
    LDO -. "+3V3 Limpio" .-> LORA
```

---

# PARTE IV — Esquemáticos Electrónicos bajo Estándar `IEEE Std 315` y Guía Maestra de Conexión

## 4.1 Simbología y Designadores de Referencia Utilizados (`IEEE Std 315` / `ANSI Y32.2`)

Todos los diagramas electrónicos de esta sección cumplen con las letras designadoras de clase (Cláusula 22) y símbolos gráficos de la norma **IEEE Std 315-1975 (Reafirmada 1993) / ANSI Y32.2** [20]:

| Letra IEEE | Categoría de Componente | Elementos en el Nodo Semilla |
|---|---|---|
| **`BT`** | Batería / Celda electroquímica | `BT1`: Celda Li-Po 1S `3.7 V`, `4000 mAh` con protección `BMS 1S`. |
| **`U`** | Circuito integrado / Ensamble microelectrónico | `U1`: `IP5310` · `U2`: `AMS1117-3.3` · `U3`: `TCA9548A` · `U4`: `Arduino Nano` · `U5`: `ESP32-S3` · `U6`: `SX1276`. |
| **`Q`** | Transistor semiconductor | `Q1`, `Q2`: MOSFET Canal N de enriquecimiento **`BSS138`** (con diodo intrínseco drenador-fuente). |
| **`R`** | Resistor (símbolo en zig-zag de 6 picos) | `R1`, `R2`: *Pull-ups* `4.7 kΩ` bus `I²C` maestro · `R3..R6`: *Pull-ups* `10 kΩ` traslador `BSS138`. |
| **`C`** | Capacitor (placa recta/curva polarizada `+` y paralela no polarizada) | `C1`, `C3`, `C5`: Electrolíticos `100 µF` · `C2`, `C4`, `C6`: Cerámicos `100 nF (X7R)`. |
| **`SW`** | Interruptor mecánico (`SPST`) | `SW1`: Interruptor general de corte sobre el riel `+5V0` (`3 A` mín.). |
| **`J`** | Conector / Zócalo / Regleta | `J1`: `USB-C` · `J2`: Conectores `I²C 3.3 V` · `J3`: Regleta `5 V` · `J4`: Zócalo `MicroSD`. |
| **`ANT`** | Antena radiante | `ANT1`: Antena monopolo / helicoidal resonante a `915 MHz` ($\lambda/4 \approx 8.2\text{ cm}$). |
| **`GND`** | Referencia equipotencial de tierra común | Triángulo de 3 barras horizontales decrecientes (Cláusula 3.9.1 IEEE Std 315). |

---

## 4.2 Hoja Esquemática 1: Subsistema de Potencia, Carga y Regulación

![Esquemático IEEE Hoja 1 — Subsistema de Potencia y Gestión de Batería](./diagramas_ieee/esquematico_1_potencia_ieee.svg)

### Reglas de Montaje de la Hoja 1
1. Soldar los cables de salida del pack `BT1` (que ya incluye su plaquita verde `BMS 1S`) directamente a los pads **`B+`** y **`B-`** del módulo `U1 (IP5310)` usando cable calibre **`22 AWG`** corto (`< 8 cm`), verificando polaridad con multímetro antes de energizar.
2. Intercalar `SW1` en serie con el pad de salida **`+5V`** de `U1`. Esto permite apagar por completo el nodo durante transporte sin desconectar la batería del cargador USB-C.
3. Colocar el par `C3 (100 µF)` + `C4 (100 nF)` a menos de `2 cm` de la salida de `U2 (AMS1117-3.3)` para garantizar estabilidad de lazo del LDO.

---

## 4.3 Hoja Esquemática 2: Bus `I²C` Modular, Traslación `BSS138` y Puente `Arduino Nano 5 V`

![Esquemático IEEE Hoja 2 — Bus I2C Modular, BSS138 y Arduino Nano 5V](./diagramas_ieee/esquematico_2_i2c_modular_ieee.svg)

### Reglas de Montaje de la Hoja 2
1. En `U3 (TCA9548A)`, puentear los pines **`A0`, `A1` y `A2` a `GND`** para fijar su dirección `I²C` en **`0x70`**, y mantener `/RESET` conectado a `+3V3` (o a un GPIO libre si se desea reinicio por software).
2. En el módulo convertidor `BSS138`, conectar obligatoriamente **`LV` a `+3V3`** y **`HV` a `+5V0`** (además de `GND` en ambos lados). Si `LV` queda flotante, las compuertas de `Q1/Q2` no tienen referencia y el bus `I²C` no conmuta.
3. Los sensores `I²C` nativos de `3.3 V` (`BME280`, `AHT20`, `BH1750`, `DS3231`) se conectan directamente a los canales `SD1/SC1`..`SD7/SC7` del `TCA9548A` sin pasar por el `BSS138`. Solo el canal `SD0/SC0` pasa por el `BSS138` hacia `A4 (SDA)` y `A5 (SCL)` del `Arduino Nano` de `5 V`.

---

## 4.4 Hoja Esquemática 3: Núcleo `ESP32-S3`, Ranura `SD_MMC` y Radio `SX1276 915 MHz`

![Esquemático IEEE Hoja 3 — Unidad Central ESP32-S3, SD_MMC y Radio LoRa SX1276](./diagramas_ieee/esquematico_3_rf_lora_sd_ieee.svg)

### Reglas de Montaje de la Hoja 3
1. **No cablear nada en `GPIO 38, 39, 40`** en las placas `ESP32-S3 N16R8` que utilizan la ranura `MicroSD` integrada (`J4`), ni en **`GPIO 26..37`** (reservados internamente por la memoria Flash SPI y la `OPI PSRAM` octal de `8 MB` [4]).
2. Soldar `C5 (100 µF)` y `C6 (100 nF)` **directamente sobre los pines `3V3` y `GND` del módulo `U6 (SX1276)`** para absorber los escalones de corriente de `120 mA` al transmitir a `+20 dBm`.
3. Soldar primero **`ANT1` (`915 MHz`)** antes de alimentar `U6` por primera vez.

---

## 4.5 Hoja Esquemática 4: Arquitectura Integrada del Nodo Semilla Completo

![Esquemático IEEE Hoja 4 — Arquitectura Integrada del Nodo Semilla Completo](./diagramas_ieee/esquematico_4_nodo_completo_ieee.svg)

---

## 4.6 Tablas Maestras de Cableado Pin-a-Pin, Lista de Materiales (BOM) y Protocolo de Pruebas

### Tabla A — Mapa Maestro de Pines del `ESP32-S3-WROOM-1 (N16R8)` (Sin Colisiones)

| GPIO `ESP32-S3` | Señal / Función | Destino Físico | Nivel Lógico | Notas Técnicas |
|---|---|---|---|---|
| `5V / VIN` | Entrada de potencia | Salida `SW1` (`+5V0` desde `U1 IP5310`) | `5.0 V DC` | Alimenta el LDO interno del DevKit. |
| `GND` | Tierra común | Bus común `GND` (estrella) | `0.0 V` | Unir con `U1`, `U2`, `U3`, `U4`, `U6`. |
| `GPIO 15` | `I2C_SDA` | Pin `SDA` de `U3 (TCA9548A)` + `R1 (4.7 kΩ a +3V3)` | `3.3 V` | Drenador abierto `100 kHz`. |
| `GPIO 16` | `I2C_SCL` | Pin `SCL` de `U3 (TCA9548A)` + `R2 (4.7 kΩ a +3V3)` | `3.3 V` | Reloj maestro `I²C`. |
| `GPIO 38` | `SDMMC_CMD` | Ranura MicroSD integrada en PCB (`J4`) | `3.3 V` | Pista interna de PCB (solo 1 nodo Hub lleva tarjeta). |
| `GPIO 39` | `SDMMC_CLK` | Ranura MicroSD integrada en PCB (`J4`) | `3.3 V` | Reloj `20 MHz` `SD_MMC`. |
| `GPIO 40` | `SDMMC_D0` | Ranura MicroSD integrada en PCB (`J4`) | `3.3 V` | Datos 1-bit `SD_MMC`. |
| `GPIO 10` | `FSPI_CS (NSS)` | Pin `NSS` de `U6 (SX1276 915 MHz)` | `3.3 V` | Selección de esclavo SPI LoRa. |
| `GPIO 11` | `FSPI_MOSI` | Pin `MOSI` de `U6 (SX1276 915 MHz)` | `3.3 V` | Datos Maestro $\to$ Radio LoRa. |
| `GPIO 12` | `FSPI_SCK` | Pin `SCK` de `U6 (SX1276 915 MHz)` | `3.3 V` | Reloj SPI (`<= 8 MHz`). |
| `GPIO 13` | `FSPI_MISO` | Pin `MISO` de `U6 (SX1276 915 MHz)` | `3.3 V` | Datos Radio LoRa $\to$ Maestro. |
| `GPIO 14` | `LORA_RST` | Pin `RESET` de `U6 (SX1276 915 MHz)` | `3.3 V` | Reset activo en bajo (`> 100 µs`). |
| `GPIO 9` | `LORA_DIO0` | Pin `DIO0` de `U6 (SX1276 915 MHz)` | `3.3 V` | Interrupción hardware `TxDone` / `RxDone`. |
| `GPIO 19 / 20` | `USB_D- / USB_D+` | Puerto `USB` nativo del DevKit (`USB CDC`) | Diferencial | Libre para programación y Monitor Serial. |
| `GPIO 26..37` | **RESERVADOS** | Flash SPI `16 MB` + `OPI PSRAM 8 MB` interna | — | **PROHIBIDO conectar hardware externo** [4]. |

### Tabla B — Conexión Exacta del Puente `TCA9548A` $\leftrightarrow$ `BSS138` $\leftrightarrow$ `Arduino Nano (5 V)`

| Origen (Módulo / Pin) | Destino (Módulo / Pin) | Riel / Voltaje | Propósito |
|---|---|---|---|
| `U2 AMS1117-3.3` (`VOUT`) | `U3 TCA9548A` (`VIN`) y `BSS138` (`LV`) | `+3.3 V` | Referencia de bajo voltaje y alimentación del multiplexor. |
| `SW1` (Salida `IP5310`) | `BSS138` (`HV`), `Arduino Nano` (`5V`) y Regleta `J3` (`+5V`) | `+5.0 V` | Referencia de alto voltaje, MCU esclavo y sensores `5 V`. |
| `U3 TCA9548A` (`SD0`) | `BSS138` (`LV1`) | `3.3 V` | Canal 0 Datos lado `3.3 V`. |
| `U3 TCA9548A` (`SC0`) | `BSS138` (`LV2`) | `3.3 V` | Canal 0 Reloj lado `3.3 V`. |
| `BSS138` (`HV1`) | `U4 Arduino Nano` (`Pin A4 / SDA`) | `5.0 V` | Canal 0 Datos trasladado a `5.0 V`. |
| `BSS138` (`HV2`) | `U4 Arduino Nano` (`Pin A5 / SCL`) | `5.0 V` | Canal 0 Reloj trasladado a `5.0 V`. |
| `U3 TCA9548A` (`A0, A1, A2`) | `GND` común | `0.0 V` | Fija dirección `0x70` en `U3`. |
| `Regleta J3` (`SIG 1..4`) | `U4 Arduino Nano` (`A0, A1, A2, A3` / `D2, D3`) | `0–5.0 V` | Entradas analógicas `0–5 V` directas sin divisor resistivo. |

### Tabla C — Lista Consolidada de Materiales (BOM) por Nodo Semilla Completo

| Ref. IEEE | Cantidad | Descripción Técnica Exacta | Especificación Crítica |
|---|---:|---|---|
| `BT1` | 1 | Batería plana Li-Po 1S con `BMS 1S` integrado | `3.7 V` nom. (`4.2 V` máx.), `4000 mAh` (`14.8 Wh`) |
| `U1` | 1 | Módulo cargador y elevador USB-C `Injoinic IP5310` | Entrada `5 V USB-C`, Salida `5.0 V / 3.1 A`, `L = 1.0 µH` |
| `U2` | 1 | Módulo regulador lineal LDO `AMS1117-3.3` | Entrada `5.0 V`, Salida fija `3.3 V ± 1.5%`, `800 mA` |
| `U3` | 1 | Módulo multiplexor `I²C` `TI TCA9548A` | `8 canales`, `1.65–5.5 V`, dirección base `0x70` |
| `Q1..Q2` | 1 mód. | Convertidor bidireccional `I²C` de 4 canales `BSS138` | MOSFET canal N + *pull-ups* `10 kΩ` integrados en PCB |
| `U4` | 1 | Placa `Arduino Nano V3` (`ATmega328P`) | `5.0 V`, `16 MHz`, ADC `10 bits` (`0–5 V`), USB-C |
| `U5` | 1 | Placa `ESP32-S3-WROOM-1 (N16R8)` con ranura SD | `16 MB Flash`, `8 MB OPI PSRAM`, Wi-Fi + BLE 5.0 |
| `U6 + ANT1` | 1 | Módulo `Semtech SX1276` `915 MHz` + Antena $\lambda/4$ | Banda `915 MHz` (Región 2 ITU), alimentación estricta `3.3 V` |
| `J4` *(solo 1 en la red)* | 1 | Tarjeta `MicroSD SDHC` (`4 GB` o `32 GB`) | Formateada en **`FAT32`** (clusters de `32 KB`) |
| `C1, C3, C5` | 3 | Capacitores electrolíticos radiales | `100 µF` (o `220 µF`), `16 V` mín., baja ESR |
| `C2, C4, C6` | 3 | Capacitores cerámicos multicapa (MLCC `104`) | `100 nF` (`0.1 µF`), `50 V`, dieléctrico `X7R` |
| `R1, R2` | 2 | Resistores de película metálica / carbón | `4.7 kΩ`, `1/4 W`, tolerancia `±5%` (si `U3` no los incluye) |
| `SW1, J2, J3` | 1 kit | Interruptor `SPST 3A` + conectores `JST-XH` / `KF301` | Placa perforada fibra de vidrio `FR-4` + cable `22 AWG` |

### Protocolo de Verificación Eléctrica Antes del Primer Encendido (*Bring-Up Checklist*)
1. **Prueba sin integrados / en vacío:** Con `BT1` conectada a `U1 (IP5310)` y `SW1` cerrado, pero **antes** de insertar el `ESP32-S3`, el `SX1276` y el `Arduino Nano` en sus zócalos hembra:
   - Medir con multímetro entre el bus `+5V0` y `GND`: debe marcar **`4.95 V a 5.15 V`**.
   - Medir entre la salida de `U2 (AMS1117-3.3)` y `GND`: debe marcar **`3.26 V a 3.35 V`**.
2. **Prueba de continuidad y ausencia de cortos:** Con `SW1` abierto, verificar continuidad ($< 0.5\text{ }\Omega$) entre todos los pines `GND`, y verificar resistencia alta ($> 2\text{ k}\Omega$) entre `+5V0` y `+3V3` y entre cada riel y `GND`.
3. **Verificación de antena RF:** Confirmar visualmente y por continuidad que **`ANT1` (`915 MHz`)** está soldada en `U6` antes de insertar el módulo LoRa.
4. **Inserción y flasheo:** Insertar los módulos en sus tiras hembra, cargar `Semilla_v2_ESPNOW.ino` (`v3.3`) con el esquema de partición **`16M Flash (3MB APP/9.9MB FATFS)`** y **`OPI PSRAM`**, e inspeccionar a `115200 baudios` las banderas `[CRYPTO] AES-256-GCM ACTIVO`, `[RADIO] ESP-NOW listo | Canal=6` y `[BLE] Servidor GATT activo`.

---

# PARTE V — Bibliografía y Fuentes Técnicas Verificables (Formato IEEE)

Todas las especificaciones eléctricas, ecuaciones de propagación, estructuras de trama y algoritmos criptográficos empleados en este manual provienen exclusivamente de las siguientes normas internacionales y hojas de datos oficiales de fabricante:

1. **Nordic Semiconductor ASA**, *"nRF24L01+ Single Chip 2.4GHz Transceiver Product Specification v1.0,"* Trondheim, Noruega, Sep. 2008. [En línea]. Disponible en: https://infocenter.nordicsemi.com/pdf/nRF24L01P_PS_v1.0.pdf
2. **TMRh20 (J. Coliz et al.)**, *"RF24Mesh: Automated Dynamic Mesh Layer for nRF24L01+ Radios — Official Documentation,"* 2024. [En línea]. Disponible en: https://nrf24.github.io/RF24Mesh/
3. **Espressif Systems**, *"ESP-NOW Wireless Communication Protocol — ESP-IDF Programming Guide (ESP32-S3 Stable),"* Shanghai, China, 2025. [En línea]. Disponible en: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/network/esp_now.html
4. **Espressif Systems**, *"ESP32-S3-WROOM-1 & ESP32-S3-WROOM-1U Datasheet,"* Shanghai, China, v1.4, 2024. [En línea]. Disponible en: https://www.espressif.com/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf
5. **IEEE Computer Society**, *"IEEE Standard for Information Technology—Telecommunications and Information Exchange between Systems — Local and Metropolitan Area Networks—Specific Requirements — Part 11: Wireless LAN Medium Access Control (MAC) and Physical Layer (PHY) Specifications,"* **IEEE Std 802.11-2020**, Feb. 2021, doi: `10.1109/IEEESTD.2021.9363693`. [En línea]. Disponible en: https://doi.org/10.1109/IEEESTD.2021.9363693
6. **T. S. Rappaport**, *Wireless Communications: Principles and Practice*, 2nd ed. Upper Saddle River, NJ, USA: Prentice Hall PTR (Sección 4.9: *Log-Distance Path Loss and Log-Normal Shadowing*), 2002, ISBN: `978-0-13-042232-3`.
7. **Espressif Systems**, *"ESP32-S3 Technical Reference Manual (True Random Number Generator, AES Accelerator & SD/MMC Host Controller),"* Shanghai, China, v1.5, 2024. [En línea]. Disponible en: https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf
8. **Y.-C. Tseng, S.-Y. Ni, Y.-S. Chen, and J.-P. Sheu**, *"The Broadcast Storm Problem in a Mobile Ad Hoc Network,"* *Wireless Networks*, vol. 8, no. 2/3, pp. 153–167, Mar. 2002, doi: `10.1023/A:1013763825347`. [En línea]. Disponible en: https://doi.org/10.1023/A:1013763825347
9. **M. Dworkin**, *"Recommendation for Block Cipher Modes of Operation: Galois/Counter Mode (GCM) and GMAC,"* National Institute of Standards and Technology, Gaithersburg, MD, USA, **NIST Special Publication 800-38D**, Nov. 2007, doi: `10.6028/NIST.SP.800-38D`. [En línea]. Disponible en: https://doi.org/10.6028/NIST.SP.800-38D
10. **National Institute of Standards and Technology (NIST)**, *"Secure Hash Standard (SHS),"* U.S. Dept. of Commerce, **FIPS PUB 180-4**, Ago. 2015, doi: `10.6028/NIST.FIPS.180-4`. [En línea]. Disponible en: https://doi.org/10.6028/NIST.FIPS.180-4
11. **Injoinic Technology Co., Ltd.**, *"IP5310: Multi-Function Power Bank SoC with 3.0A Synchronous Switch Charger and 3.1A Synchronous Boost Converter Datasheet,"* Shenzhen, China, v1.21. [Referencia fabricante LCSC/Injoinic `IP5310`]. Disponible en: https://www.injoinic.com/
12. **Advanced Monolithic Systems, Inc. (AMS)**, *"AMS1117 Series: 1A Low Dropout Voltage Regulator Datasheet,"* Livermore, CA, USA. [En línea]. Disponible en: http://www.advanced-monolithic.com/pdf/ds1117.pdf
13. **Texas Instruments Inc.**, *"TCA9548A Low-Voltage 8-Channel I2C Switch with Reset Datasheet,"* Dallas, TX, USA, Doc. **SCPS207G** (Rev. G), Oct. 2019. [En línea]. Disponible en: https://www.ti.com/product/TCA9548A
14. **Semtech Corporation**, *"SX1276/77/78/79 — 137 MHz to 1020 MHz Low Power Long Range Transceiver Datasheet,"* Camarillo, CA, USA, Doc. **DS.SX1276-7-8-9**, Rev. 7, May 2020. [En línea]. Disponible en: https://www.semtech.com/products/wireless-rf/lora-connect/sx1276
15. **Microchip Technology Inc. (Atmel)**, *"ATmega48A/PA/88A/PA/168A/PA/328/P: megaAVR Data Sheet,"* Chandler, AZ, USA, Doc. **DS40002061B** (anteriormente `7810D-AVR`), 2020. [En línea]. Disponible en: https://www.microchip.com/en-us/product/ATmega328P
16. **NXP Semiconductors**, *"I2C-bus Specification and User Manual,"* Eindhoven, Países Bajos, Doc. **UM10204**, Rev. 7.0, Oct. 2021. [En línea]. Disponible en: https://www.nxp.com/docs/en/user-guide/UM10204.pdf
17. **H. Schutte (Philips Semiconductors / NXP)**, *"Bi-directional level shifter for I2C-bus and other systems,"* Application Note **AN97055**, 1997 (actualizado en NXP **AN10441**). [En línea]. Disponible en: https://www.nxp.com/docs/en/application-note/AN10441.pdf
18. **ON Semiconductor (onsemi)**, *"BSS138: Small Signal MOSFET 50 V, 220 mA, Single N-Channel SOT-23 Datasheet,"* Phoenix, AZ, USA, Doc. `BSS138/D`, Rev. 18. [En línea]. Disponible en: https://www.onsemi.com/pdf/datasheet/bss138-d.pdf
19. **IEEE Instrumentation and Measurement Society**, *"IEEE Standard for A Smart Transducer Interface for Sensors and Actuators — Mixed-Mode Communication Protocols and Transducer Electronic Data Sheet (TEDS) Formats,"* **IEEE Std 1451.4-2004**, Dic. 2004, doi: `10.1109/IEEESTD.2004.95746`. [En línea]. Disponible en: https://doi.org/10.1109/IEEESTD.2004.95746
20. **IEEE Standards Board / ANSI**, *"Graphic Symbols for Electrical and Electronics Diagrams (Including Reference Designation Letters),"* **IEEE Std 315-1975 (Reaffirmed 1993) / ANSI Y32.2-1975**, Dic. 1993, doi: `10.1109/IEEESTD.1993.93397`. [En línea]. Disponible en: https://doi.org/10.1109/IEEESTD.1993.93397
