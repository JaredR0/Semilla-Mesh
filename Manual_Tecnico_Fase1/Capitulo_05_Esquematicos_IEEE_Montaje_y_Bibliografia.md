# Capítulo 5 — Diagramas de Flujo, Esquemáticos bajo Norma `IEEE Std 315`, Guía de Montaje y Bibliografía Verificable

[&larr; Capítulo 4: Electrónica Profunda](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md) · [Volver al Índice Maestro](./README.md)

---

## 5.1 Mini-Curso: Cómo Leer Planos Electrónicos Profesionales bajo Norma `IEEE Std 315 / ANSI Y32.2`

En la industria y en trabajos de graduación de Ingeniería Electrónica no se dibujan "cables de colores sobre protoboards" (tipo Fritzing), porque ocultan la función eléctrica real del circuito. Se utilizan **diagramas esquemáticos normalizados bajo `IEEE Std 315-1975 (Reaffirmed 1993) / ANSI Y32.2`** [[20]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Antes de revisar las 4 hojas del nodo Semilla, domina estas 5 reglas de lectura:

1. **Designadores de Referencia (*Reference Designators*, Cláusula 22 / `IEEE Std 200`):** Cada símbolo tiene una letra estándar seguida de un número único:
   - **`BT`** (*Battery*): Celdas electroquímicas (`BT1` = batería `Li-Po 1S 4000 mAh`).
   - **`U`** (*Unit / Integrated Circuit*): Circuitos integrados y módulos funcionales (`U1` = `IP5310`, `U2` = `AMS1117-3.3`, `U3` = `ESP32-S3`, `U4` = `TCA9548A`, `U5` = `Arduino Nano`, `U6` = `SX1276`).
   - **`Q`**: Transistores discretos (`Q1`, `Q2` = MOSFETs Canal-N `BSS138`).
   - **`R`**: Resistores (símbolo americano IEEE en **zigzag de 6 picos**).
   - **`C`**: Capacitores (dos placas paralelas rectas = cerámico no polarizado como `100 nF`; una placa recta `+` y una curva = electrolítico polarizado como `100 µF`, donde **invertir la polaridad hierve el electrolito y lo hace estallar**).
   - **`L`**: Inductores / bobinas (arcos semicirculares continuos, `L1 = 1.0 µH`).
   - **`SW`**: Interruptores mecánicos (`SW1` = `SPST`, *Single-Pole Single-Throw*).
   - **`J`**: Conectores y cabezales (*Jacks / Headers*, `J1..J6`).
   - **`ANT`**: Antenas radiantes (`ANT1` = helicoidal de $\lambda/4$ a `915 MHz`, tres trazos divergentes).
2. **Nodos de Unión vs Cruces sin Conexión (Regla del Punto Negro):**
   - Dos líneas que se cruzan en `+` **SIN punto negro NO se tocan eléctricamente** (pasan una por encima de la otra).
   - Una unión en `T` o intersección **CON un punto sólido negro (`•`) SÍ es una soldadura eléctrica real**.
3. **Símbolos de Rieles de Alimentación y Tierra (`GND`):**
   - Todos los símbolos de **Tierra de Señal/Potencia (`GND`, tres líneas horizontales decrecientes hacia abajo)** del plano están **unidos físicamente al mismo cable común de `0 V`**, aunque se dibujen separados para evitar cruzar decenas de líneas por toda la hoja. Lo mismo aplica a las etiquetas de red `+5V0` y `+3V3`.
4. **Flujo de Izquierda a Derecha y de Arriba hacia Abajo:**
   - Las fuentes de energía o entradas físicas se dibujan a la izquierda, el procesamiento en el centro y las cargas o antenas a la derecha; los voltajes positivos (`+5V0`, `+3V3`) van arriba y el retorno `GND` abajo.
5. **Lectura del Símbolo `MOSFET Canal-N de Enriquecimiento` (`Q1`, `Q2`):**
   - La línea vertical de **Compuerta (`G`) está separada** del canal (aislamiento de óxido `MOS`).
   - El canal vertical está **dividido en tres trazos discontinuos** (indica modo *enriquecimiento*: normalmente apagado si $V_{GS} = 0\text{ V}$).
   - La **flecha del sustrato apunta hacia adentro** (silicio tipo P hacia canal tipo N = **Canal-N**) y el pequeño diodo paralelo de `S` hacia `D` representa el *body diode* estudiado en la Sección 4.5.

---

## 5.2 Diagramas de Flujo Lógicos de Software y Hardware (`Semilla v3.3`)

### 5.2.1 Arranque Dual-Core en `FreeRTOS` (`ESP32-S3`)
Resume cómo `Semilla_v2_ESPNOW.ino` inicializa memoria, criptografía, almacenamiento y radios, repartiendo el trabajo entre el **Core 0** y el **Core 1** explicados en el Capítulo 3:

```mermaid
flowchart TD
    A["Reset / Encendido ESP32-S3"] --> B["setup(): Serial 115200 + storageBegin() (LittleFS + SD_MMC 1-bit GPIO 38/39/40 + LORA_NSS=HIGH)"]
    B --> C["sensorsBegin() + chatBegin() (cargar mensajes persistidos)"]
    C --> D{"¿Tarjeta MicroSD FAT32 detectada?"}
    D -- "Sí" --> E["Activar Rol Servidor SD Hub + Cargar /semilla/users.bin y /semilla/msgs.bin"]
    D -- "No" --> F["Modo Nodo Estándar en Malla (Respaldo en LittleFS /users.bin y /msgs.bin)"]
    E --> G["meshInitIdentity(): MAC -> nodeId (1..250) + NVS Config + BootId TRNG"]
    F --> G
    G --> H["webBegin(): SoftAP Semilla-X Canal 6 + Rutas REST + PWA GZIP PROGMEM + OTA Protegido"]
    H --> I["meshBegin(): cryptoMeshInit() (SHA-256 -> AES-256-GCM) + ESP-NOW 802.11b 1 Mbps +19.5 dBm"]
    I --> J["bleBridgeBegin(): Servidor BLE GATT Nordic UART (MTU 512, WIFI_PS_MIN_MODEM)"]
    J --> K["Lanzar Planificador FreeRTOS en Doble Núcleo"]
    K --> L["Core 0: TaskNetwork (Prio 3, cada 10 ms) — meshTick() + Telemetría"]
    K --> M["Core 0: TaskWeb (Prio 1, cada 5 ms) — webHandle() + bleBridgeHandle()"]
    K --> N["Core 1: TaskSensors (Prio 2, cada 50 ms) — Escaneo I2C TCA9548A + Sensores"]
```

### 5.2.2 Pipeline Completo de Tramas `ESP-NOW`: Descifrado `AES-256-GCM`, Deduplicación, *Relay Jitter* y Colas `QoS`

```mermaid
flowchart TD
    RX["Callback Wi-Fi: onEspNowRecv()"] --> Q1["xQueueSend(qRxRaw) sin bloqueo"]
    Q1 --> T["meshTick() en Core 0 desencola RawRxItem"]
    T --> GCM["cryptoMeshOpen(): Validar magic=0x53, version=3 y Tag GCM 8 B con Token 4 B + AAD 11 B"]
    GCM --> AUTH{"¿Tag GCM auténtico?"}
    AUTH -- "No (Alterado / Clave falsa)" --> DROP2["Incrementar g_stats.authFailed y descartar"]
    AUTH -- "Sí" --> SELF{"¿Eco propio (originId == myId)?"}
    SELF -- "Sí" --> P_ACK["Confirmar ACK Pasivo en PendingQosSlot[6] (En malla) y terminar"]
    SELF -- "No" --> DEDUP["Buscar (originId, bootId, seq) en DedupEntry[128]"]
    DEDUP --> DUP{"¿Ya visto antes?"}
    DUP -- "Sí" --> DDROP["Incrementar dupDropped y descartar copia"]
    DUP -- "No" --> REG["Registrar en DedupEntry + Actualizar NodeRecord (RSSI, saltos, viaNodeId)"]
    REG --> DST{"¿Es para mí o Broadcast 0xFF?"}
    DST -- "Sí" --> APP["Procesar Payload (Beacon / Chat / Telemetry / UserSync / AdminCmd / Ping) + PKT_ACK si MFLAG_NEED_ACK"]
    DST -- "No / También Broadcast" --> TTL{"¿ttl > 0 y POL_RELAY permitido?"}
    TTL -- "No" --> END1["Fin de ciclo RX"]
    TTL -- "Sí" --> JIT["Agendar ForwardSlot con ttl-1, hops+1 y Jitter aleatorio 8..78 ms"]
    JIT --> QOS["Despachador QoS Estricto: qTx[0] Crítico -> qTx[1] Alto -> qTx[2] Normal"]
    QOS --> ENC["cryptoMeshSeal() con nuevo Token TRNG 32-bit -> esp_now_send(FF:FF:FF:FF:FF:FF)"]
```

### 5.2.3 Flujo Pre-Login de Instalación RF y Auto-Sincronización con `SD Hub`

```mermaid
sequenceDiagram
    participant U as Usuario en Campo (App BLE / PWA)
    participant N as Nodo Nuevo a Instalar
    participant M as Vecinos y Nodo SD Hub en Malla

    U->>N: Abre pestaña pre-login "Instalar" y pulsa "Medir RF" (POST /api/install/start)
    loop Cada 600 ms
        N->>M: Emite sonda PKT_PING cifrada (Canal 6, 802.11b 1 Mbps)
        M-->>N: Responde PKT_PONG con RSSI y conteo de saltos
        U->>N: Consulta GET /api/install (vía BLE GATT o HTTP)
        N-->>U: RSSI medio (dBm), Distancia estimada (m), PDR (%), Jitter (dB) y Veredicto (0..3)
    end
    Note over U,N: El instalador acerca o reubica el nodo hasta obtener Veredicto >= 2 (ÓPTIMO/EXCELENTE)
    N->>M: Auto-disparo sin botón: envía PKT_SYNC_REQ al SD Hub
    M-->>N: SD Hub gotea PKT_USER_SYNC + mensajes recientes cifrados con AES-256-GCM
    N-->>U: Estado verde "Sincronizado con la red" — Cuentas listas para iniciar sesión con Carnet
```

### 5.2.4 Despachador Dual `BLE GATT / HTTP` y Control de Roles y Permisos (`UPERM_*`)

```mermaid
flowchart LR
    A["App Móvil Android BLE / iPhone Bluefy o PWA Standalone"] --> B{"Transporte Activo"}
    B -- "BLE GATT Nordic UART (Chunks 180 B)" --> D["dispatchApi(path, tok, body, isMobile, code)"]
    B -- "HTTP Local (Monitor PC / Wi-Fi Offline)" --> D
    D --> E{"Validar Sesión / Rol"}
    E -- "Público Pre-Login" --> P1["/api/install, /api/login, /api/register (Carnet 4-7 dígitos + Nombre letras + Check 409)"]
    E -- "Estudiante (Carnet)" --> P2{"Verificar Máscara UPERM_*"}
    P2 -- "UPERM_SENSORS (0x01)" --> S1["Ver Dashboard de Sensores"]
    P2 -- "UPERM_CHAT_GEN (0x02) / TX (0x04)" --> S2["Leer / Enviar Chat General"]
    P2 -- "UPERM_CHAT_DM (0x08)" --> S3["Mensajes Privados DM por Carnet"]
    E -- "Monitor PC (viewer)" --> P3["Solo lectura de Sensores (Modo Admin bloqueado en PC)"]
    E -- "Admin (Landivar2026)" --> P4["Métricas RF + Distancia en Metros + Gestión/Borrado de Usuarios + Config Remota + OTA Protegido"]
```

### 5.2.5 Flujo Físico de Potencia y Señales Electrónicas Modulares

```mermaid
flowchart LR
    subgraph POTENCIA["1. Subsistema de Potencia y Carga"]
        BAT["Celda Li-Po 1S 3.7 V 4000 mAh + BMS 1S integrado"] --> IP["U1 Injoinic IP5310 (USB-C 3A + Boost Síncrono 5.0 V 3.1 A + Power-Path)"]
        IP --> SW["SW1 Interruptor General"]
        SW --> R5["Riel +5.0 V (C1 100 uF + C2 100 nF)"]
        R5 --> LDO["U2 AMS1117-3.3 Regulador Lineal LDO"]
        LDO --> R3["Riel +3.3 V Limpio RF/I2C (C3 100 uF + C4 100 nF)"]
    end

    subgraph SENSORES["2. Subsistema Modular Plug & Play"]
        SA["Sensores Analógicos / Digitales 5 V (Suelo, MQ, Hall, Ultrasónico)"] --> NANO["U5 Arduino Nano 5 V (ADC SAR 10-bit -> Esclavo I2C 0x20..0x27)"]
        NANO <-->|"I2C 5.0 V"| BSS["Q1/Q2 Traductor Bidireccional BSS138"]
        BSS <-->|"Canal 0 (3.3 V)"| MUX["U4 Multiplexor I2C TCA9548A (0x70)"]
        SI["Sensores I2C Nativos 3.3 V (BME280, AHT20, BH1750, DS3231)"] <-->|"Canales 1..7 (3.3 V)"| MUX
    end

    subgraph NUCLEO["3. Procesamiento, Respaldo y Radios"]
        MUX <-->|"GPIO 15 SDA / GPIO 16 SCL"| ESP["U3 ESP32-S3-WROOM-1 N16R8 (ESP-NOW 2.4 GHz + BLE 5.0)"]
        ESP <-->|"SD_MMC 1-bit: GPIO 38/39/40"| SD["J4 Zócalo MicroSD FAT32 Integrado (SD Hub)"]
        ESP <-->|"FSPI Exclusivo: GPIO 9..14"| LORA["U6 Semtech SX1276 915 MHz + C5/C6 + ANT1"]
    end

    R5 -.->|"VIN 5 V"| ESP
    R5 -.->|"5 V"| NANO
    R5 -.->|"5 V"| SA
    R3 -.->|"3.3 V"| LORA
    R3 -.->|"3.3 V"| MUX
    R3 -.->|"3.3 V"| SI
```

---

## 5.3 Las 4 Hojas Esquemáticas Electrónicas bajo Norma `IEEE Std 315` (Con Lectura Guiada)

Cada plano vectorial `.svg` fue trazado siguiendo `IEEE Std 315 / ANSI Y32.2` [[20]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) con cajetín de ingeniería de la Universidad Rafael Landívar.

### Hoja 1 de 4 — Subsistema de Potencia, Carga USB-C y Regulación Dual (`+5.0 V` / `+3.3 V`)
![Esquemático IEEE Hoja 1 - Subsistema de Potencia](./diagramas_ieee/esquematico_1_potencia_ieee.svg)

**Cómo leer esta hoja paso a paso:**
1. A la izquierda, **`BT1`** entrega `3.0–4.2 V` protegidos por su `BMS 1S` interno hacia los pads **`B+` y `B-`** del módulo morado **`U1 (IP5310)`**, cuyo inductor `L1 = 1.0 µH` (`1R0`) conmuta a `500 kHz` para generar `+5.0 V` en el pad `5V OUT`, mientras `J1 (USB-C)` permite cargar la celda sin apagar el nodo gracias al *Power-Path*.
2. El interruptor **`SW1`** corta limpiamente toda la carga del nodo al guardarlo, pero **deja conectado `BT1` a `U1`** para que puedas recargar la batería por USB-C incluso con `SW1` apagado.
3. Tras `SW1`, el par **`C1 (100 µF)` + `C2 (100 nF)`** estabiliza el riel **`+5V0`**, del cual nace **`U2 (AMS1117-3.3)`** acompañado por **`C3 (100 µF)` + `C4 (100 nF)`** para entregar el riel **`+3V3`** libre de rizado de conmutación.

---

### Hoja 2 de 4 — Bus `I²C` Modular, Multiplexor `TCA9548A`, Traductor `BSS138` y Esclavo `Arduino Nano 5 V`
![Esquemático IEEE Hoja 2 - Subsistema I2C Modular](./diagramas_ieee/esquematico_2_i2c_modular_ieee.svg)

**Cómo leer esta hoja paso a paso:**
1. Desde la izquierda llegan `GPIO 15 (SDA)` y `GPIO 16 (SCL)` del `ESP32-S3` polarizados a `+3V3` mediante **`R1` y `R2` (`4.7 kΩ`)** hacia **`U4 (TCA9548A)`**, cuyos pines `A0, A1, A2` están aterrizados a `GND` fijando su dirección en **`0x70`** y `RST` asegurado en alto con `R3 (10 kΩ)`.
2. Los canales **`CH1..CH7`** salen directamente a `+3V3` hacia los cabezales universales de 4 pines (`J2`, `J3`) para sensores `I²C` nativos.
3. El canal **`CH0` (`SD0/SC0`)** atraviesa los dos MOSFETs Canal-N **`Q1` y `Q2` (`BSS138`)** con compuertas fijas a `+3V3` y resistencias `R4..R7 (10 kΩ)`, elevando bidireccionalmente el bus hacia **`A4 (SDA)` y `A5 (SCL)`** de **`U5 (Arduino Nano 5 V)`**, donde se conectan los sensores analógicos/digitales de `5 V` (`J5`).

---

### Hoja 3 de 4 — Núcleo `ESP32-S3-WROOM-1 N16R8`, Zócalo `SD_MMC 1-bit` y Radio `LoRa SX1276 915 MHz`
![Esquemático IEEE Hoja 3 - Subsistema RF LoRa y MicroSD](./diagramas_ieee/esquematico_3_rf_lora_sd_ieee.svg)

**Cómo leer esta hoja paso a paso:**
1. En el centro-izquierda, **`U3 (ESP32-S3-WROOM-1 N16R8)`** recibe `+5V0` en su pin `VIN (5V IN)` y comparte referencia `GND` con todo el nodo.
2. Hacia abajo, los pines **`GPIO 38 (CMD)`, `GPIO 39 (CLK)` y `GPIO 40 (D0)`** con pull-ups de línea `10 kΩ` van directamente cableados en el PCB de la placa de desarrollo al zócalo **`J4 (MicroSD integrada)`** en modo `SD_MMC 1-bit`.
3. Hacia la derecha, el bus **`FSPI` (`GPIO 10, 11, 12, 13`)** junto con `GPIO 14 (RESET)` y `GPIO 9 (DIO0)` alimenta en exclusiva al módulo **`U6 (Semtech SX1276 915 MHz)`**. Observa **`R8 (10 kΩ)`** en `NSS`: asegura que el chip `SX1276` permanezca desactivado durante los primeros milisegundos de arranque del `ESP32-S3` antes de que el software configure los GPIOs. Observa también **`C5 (10 µF)` + `C6 (100 nF)`** pegados a `VDD (+3V3)` y la antena helicoidal **`ANT1`** soldada directamente al pad `ANT`.

---

### Hoja 4 de 4 — Arquitectura Integrada Completa del Nodo Semilla (`Fase I · v3.3`)
![Esquemático IEEE Hoja 4 - Integración Completa del Nodo Semilla](./diagramas_ieee/esquematico_4_nodo_completo_ieee.svg)

---

## 5.4 Tablas Maestras de Conexión Pin-a-Pin y Lista de Materiales (`BOM`)

### 5.4.1 Mapa Maestro de Pines del `ESP32-S3-WROOM-1 (N16R8)` (Cero Colisiones)

| Pin `ESP32-S3` | Señal Lógica | Destino Físico Exacto | Nivel Eléctrico | Observación de Ingeniería |
|---|---|---|---|---|
| `VIN / 5V` | Entrada `+5V0` | Salida de `SW1` (desde `U1 IP5310 5V OUT`) | `5.0 V DC` | Alimenta el regulador onboard exclusivo del `ESP32-S3`. |
| `GND` | Tierra común | Estrella de `GND` (`U1`, `U2`, `U4`, `U5`, `U6`, `BSS138`) | `0.0 V` | **Obligatorio** unir todas las tierras. |
| `GPIO 15` | `I2C_SDA` | Pin `SDA` de `U4 TCA9548A` (+ `R1 4.7 kΩ` a `+3V3`) | `3.3 V` Open-Drain | Bus maestro `I²C` de sensores modulares. |
| `GPIO 16` | `I2C_SCL` | Pin `SCL` de `U4 TCA9548A` (+ `R2 4.7 kΩ` a `+3V3`) | `3.3 V` Open-Drain | Reloj `I²C` `100 kHz / 400 kHz`. |
| `GPIO 38` | `SDMMC_CMD` | Zócalo `J4 MicroSD` integrado en placa | `3.3 V` | Comando `SD_MMC 1-bit` (`20 MHz`). |
| `GPIO 39` | `SDMMC_CLK` | Zócalo `J4 MicroSD` integrado en placa | `3.3 V` | Reloj `SD_MMC 1-bit`. |
| `GPIO 40` | `SDMMC_D0` | Zócalo `J4 MicroSD` integrado en placa | `3.3 V` | Línea de datos `D0` (`FAT32`). |
| `GPIO 10` | `LORA_NSS (CS)` | Pad `NSS` de `U6 SX1276` (+ `R8 10 kΩ` a `+3V3`) | `3.3 V` | *Chip Select* activo en bajo del bus `FSPI`. |
| `GPIO 11` | `LORA_MOSI` | Pad `MOSI` de `U6 SX1276` | `3.3 V` | Datos Maestro &rarr; `SX1276`. |
| `GPIO 12` | `LORA_SCK` | Pad `SCK` de `U6 SX1276` | `3.3 V` | Reloj `FSPI`. |
| `GPIO 13` | `LORA_MISO` | Pad `MISO` de `U6 SX1276` | `3.3 V` | Datos `SX1276` &rarr; Maestro. |
| `GPIO 14` | `LORA_RST` | Pad `RESET` de `U6 SX1276` | `3.3 V` | Pulso de reinicio por hardware del radio `LoRa`. |
| `GPIO 9` | `LORA_DIO0` | Pad `DIO0` de `U6 SX1276` | `3.3 V` | Interrupción externa `RxDone / TxDone`. |
| `GPIO 26..37` | **RESERVADOS** | **NO CONECTAR NADA** | Internos `1.8/3.3 V` | Buses internos Octal `PSRAM` (`8 MB`) y `Flash` (`16 MB`). |

### 5.4.2 Lista Consolidada de Materiales (`BOM`) por Nodo Semilla

| Ref. Esquemático | Componente / Módulo | Especificación Técnica Clave | Cant. por Nodo |
|---|---|---|---|
| `BT1` | Batería `Li-Po 1S` recuperada de tableta | `3.7 V` nominal (`4.2 V` máx), `4000 mAh`, con `BMS 1S` verde integrado | `1` |
| `U1` | Módulo cargador/elevador `Injoinic IP5310` | Entrada USB-C `5 V / 3 A`, salida `Boost` síncrono `5.0 V / 3.1 A`, *Power-Path*, LEDs | `1` |
| `U2` | Módulo regulador lineal `AMS1117-3.3` | Entrada `5.0 V`, salida limpia `3.30 V ± 1 %`, hasta `800 mA` | `1` |
| `U3` | Placa `ESP32-S3-WROOM-1 (N16R8)` | Dual-Core `240 MHz`, `16 MB Flash`, `8 MB OPI PSRAM`, zócalo `MicroSD` `38/39/40` | `1` |
| `J4 / SD` | Tarjeta `MicroSD` (`4 GB` o `32 GB`) | Formateada en `FAT32` con `Formatear_SD_ESP32S3.ino` (*solo requerida en el nodo `SD Hub`*) | `1` (en Hub) |
| `U4` | Multiplexor `I²C` `TCA9548A` | `8 canales` bidireccionales CMOS, dirección base `0x70` (`3.3 V`) | `1` |
| `Q1..Q2` | Convertidor de nivel lógico `I²C` `BSS138` | Módulo azul de `4 canales` bidireccional `LV = 3.3 V` &harr; `HV = 5.0 V` | `1` |
| `U5` | `Arduino Nano` (`ATmega328P`) | Operación a `5.0 V / 16 MHz`, `8` entradas `ADC SAR` de 10 bits, esclavo `I²C` | `1` (en nodos con sensores 5 V) |
| `U6 + ANT1` | Transceptor `Semtech SX1276 915 MHz` | Banda `ISM 915 MHz`, pads SMD paso `2.00 mm` + antena helicoidal incluida (**solo `3.3 V`**) | `1` |
| `C1, C3` | Capacitores electrolíticos radiales | `100 µF`, tensión nominal **`16 V` o `25 V`** (mínimo el doble del riel) | `2` |
| `C2, C4, C6` | Capacitores cerámicos multicapa (`104`) | `100 nF` (`0.1 µF`), dieléctrico `X7R`, `50 V`, colocados `< 1 cm` de cada `VCC` | `3` |
| `C5` | Capacitor electrolítico o tántalo/MLCC | `10 µF`, `16 V` (reserva local de picos `PA_BOOST` junto al `SX1276`) | `1` |
| `R1, R2` | Resistores de carbón o película metálica | `4.7 kΩ ± 5 %`, `1/4 W` (pull-ups bus `I²C` primario `3.3 V`) | `2` |
| `R3, R8` | Resistores de carbón o película metálica | `10 kΩ ± 5 %`, `1/4 W` (`RST` del `TCA9548A` y pull-up `NSS` del `SX1276`) | `2` |
| `SW1` | Interruptor deslizante o balancín `SPST` | Capacidad mínima `2 A @ 12 V DC` | `1` |

---

## 5.5 Protocolo Profesional de Soldadura, Puesta en Marcha con Multímetro (*Bring-Up*) y Diagnóstico

Nunca sueldes todos los chips de golpe y conectes la batería esperando que todo encienda a la primera: en ingeniería electrónica el ensamblaje se valida **por etapas aisladas con multímetro**.

### Etapa 1 — Validación de Potencia en Vacío (*Antes de conectar el `ESP32-S3` o el `SX1276`*)
1. Verifica con el multímetro en escala `20 V DC` la polaridad real de los cables de `BT1` (`3.5 V – 4.2 V`). **Cuidado extremo:** invertir `B+` y `B-` en el `IP5310` destruye el integrado en milisegundos.
2. Suelda `BT1` a `B+` y `B-` de `U1 (IP5310)`, conecta un cargador USB-C y verifica que los LEDs indicadores parpadeen cargando.
3. Suelda `SW1`, `C1/C2`, `U2 (AMS1117-3.3)` y `C3/C4`. Con `SW1` cerrado y **sin ningún microcontrolador ni radio conectado todavía**, mide con el multímetro respecto a `GND`:
   - Riel **`+5V0`**: debe marcar entre **`4.90 V` y `5.15 V`**.
   - Riel **`+3V3`** (salida del `AMS1117-3.3`): debe marcar entre **`3.26 V` y `3.34 V`**. *(Si marca `5.0 V`, tienes invertidos `VIN` y `VOUT` del `AMS1117`: apaga de inmediato antes de conectar el `SX1276`)*.

### Etapa 2 — Técnica para Soldar el Módulo `SX1276` de Paso `2.00 mm`
1. Como los medios agujeros dorados (*castellated pads*) del `SX1276` tienen separación métrica de **`2.00 mm`** (y no los `2.54 mm` de una protoboard común), **no intentes forzar espadines estándar `2.54 mm`** porque despegarás las pistas de cobre.
2. Estaña ligeramente cada muesca dorada con cautín fino (`320 °C`) y suelda latiguillos cortos (`4–5 cm`) de alambre sólido calibre **`26 AWG` o `28 AWG`** (o cable tipo *wire-wrap*) hacia tu placa perforada, **soldando primero la antena helicoidal `ANT1` en el pad `ANT`** antes de dar alimentación.

### Etapa 3 — Matriz Rápida de Diagnóstico de Fallas en Laboratorio

| Síntoma Observado | Causa Física Más Probable | Prueba con Multímetro / Monitor Serial y Solución |
|---|---|---|
| El nodo enciende `32 s` y se apaga solo | Solo conectaste un módulo de muy bajo consumo (`< 45 mA`) al `IP5310` sin el `ESP32-S3` activo. | Verifica que el `ESP32-S3` esté recibiendo `+5V0` en `VIN` (`~115–149 mA` activos mantienen al `IP5310` siempre despierto). |
| `ESP_ERR_INVALID_RESPONSE` al montar `MicroSD` | Tarjeta con tabla de particiones corrupta o `exFAT` (`> 32 GB`), o mal contacto en el zócalo `J4`. | Flashea `Formatear_SD_ESP32S3.ino` (que usa `SD_MMC` en `GPIO 38/39/40`), escribe `FORMATEAR` a `115200 baudios` y verifica espacio `FAT32`. |
| El escáner `I²C` ve `0x70` (`TCA9548A`) pero NO ve `0x20` (`Arduino Nano`) | Olvidaste alimentar el pin `LV` (`+3.3 V`) o `HV` (`+5.0 V`) del `BSS138`, o cruzaste `A4 (SDA)` con `A5 (SCL)`. | Mide `3.3 V` en el pin `LV` del `BSS138` (compuerta de los MOSFETs); si `LV = 0 V`, $V_{GS} \le 0$ y los MOSFETs nunca conducen. |
| Lecturas analógicas del `Arduino Nano` saltan erráticamente `±30` cuentas | Tierras (`GND`) separadas entre los sensores de `5 V`, el `Nano` y el `IP5310`, o falta `C1/C2`. | Verifica continuidad (`0.0–0.3 Ω`) entre el pin `GND` del `Arduino Nano`, `GND` del sensor y `GND` del `ESP32-S3` (unión en estrella). |
| Paquetes `ESP-NOW` incrementan `rechazados` (`authFail`) en Admin | Un nodo fue compilado con diferente clave maestra `MESH_NET_PSK` en `config.h`. | Asegúrate de que todos los nodos de la misma malla compartan idéntico `MESH_NET_PSK` y `MESH_PROTO_VERSION = 3`. |

---

<a id="referencias-bibliograficas"></a>
## 5.6 Bibliografía Técnica Primaria y Fuentes Verificables (Formato `IEEE`)

Todas las ecuaciones, límites eléctricos, registros de silicio, constantes de tiempo y algoritmos empleados a lo largo de los 5 capítulos provienen exclusivamente de las siguientes **20 fuentes primarias verificables** (hojas de datos oficiales de fabricantes y estándares `IEEE` / `NIST` / `FIPS`):

1. **[1]** Nordic Semiconductor ASA, *nRF24L01+ Single Chip 2.4 GHz Transceiver Product Specification*, v1.0, Trondheim, Noruega, sep. 2008. Disponible en: https://docs.nordicsemi.com/bundle/nRF24L01P_PS_v1.0/resource/nRF24L01P_PS_v1.0.pdf
2. **[2]** TMRh20 (nRF24 Open Source Community), *RF24Mesh: OSI Network/Mesh Layer for nRF24L01+ Radios — Architecture and Master/DHCP Limitations*, Documentación Oficial. Disponible en: https://nrf24.github.io/RF24Mesh/
3. **[3]** Espressif Systems, *ESP-NOW Wireless Communication Protocol — ESP-IDF Programming Guide (ESP32-S3)*, Espressif Systems, Shanghái, China, 2024. Disponible en: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/network/esp_now.html
4. **[4]** Espressif Systems, *ESP32-S3-WROOM-1 & ESP32-S3-WROOM-1U Datasheet (Including N16R8 Octal PSRAM Pin Reservation and RF Current Consumption)*, v1.4, Espressif Systems, 2024. Disponible en: https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf
5. **[5]** IEEE Computer Society, *IEEE Standard for Information Technology—Telecommunications and Information Exchange between Systems - Local and Metropolitan Area Networks—Specific Requirements - Part 11: Wireless LAN Medium Access Control (MAC) and Physical Layer (PHY) Specifications (Clause 16 DSSS 1 Mbps & Management Vendor-Specific Action Frames)*, IEEE Std 802.11-2020, feb. 2021, doi: `10.1109/IEEESTD.2021.9363693`.
6. **[6]** T. S. Rappaport, *Wireless Communications: Principles and Practice*, 2.ª ed., Upper Saddle River, NJ, EE. UU.: Prentice Hall PTR, 2002, cap. 4 (*Log-Distance Path Loss and Shadowing Model*, ec. 4.68–4.69).
7. **[7]** Espressif Systems, *ESP32-S3 Technical Reference Manual (Hardware RNG / TRNG, AES-GCM Accelerator, eFuse Controller, Flash Encryption, Secure Boot v2 & SD/MMC Host Controller)*, v1.5, Espressif Systems, 2024. Disponible en: https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf
8. **[8]** Y.-C. Tseng, S.-Y. Ni, Y.-S. Chen y J.-P. Sheu, "The Broadcast Storm Problem in a Mobile Ad Hoc Network," *Wireless Networks*, vol. 8, n.º 2/3, pp. 153–167, mar. 2002, doi: `10.1023/A:1013763825347`.
9. **[9]** M. Dworkin, *Recommendation for Block Cipher Modes of Operation: Galois/Counter Mode (GCM) and GMAC*, National Institute of Standards and Technology (NIST) Special Publication 800-38D, Gaithersburg, MD, EE. UU., nov. 2007, doi: `10.6028/NIST.SP.800-38D`.
10. **[10]** National Institute of Standards and Technology (NIST), *Secure Hash Standard (SHS — SHA-256)*, Federal Information Processing Standards Publication (FIPS PUB) 180-4, Gaithersburg, MD, EE. UU., ago. 2015, doi: `10.6028/NIST.FIPS.180-4`.
11. **[11]** Injoinic Technology, *IP5310 — 3.1A Charging and Discharging High Integration Mobile Power SOC Datasheet (Synchronous Boost, Power-Path Management & Light-Load Auto-Standby)*, v1.21, Shenzhen, China. Disponible en: http://www.injoinic.com/wwwroot/uploads/files/20200221/0405872c2a3f63d280c9eb68029a279a.pdf
12. **[12]** Advanced Monolithic Systems (AMS), *AMS1117 — 1A Low Dropout Voltage Regulator Datasheet*, Sunnyvale, CA, EE. UU. Disponible en: http://www.advanced-monolithic.com/pdf/ds1117.pdf
13. **[13]** Texas Instruments, *TCA9548A Low-Voltage 8-Channel I2C Switch with Reset Datasheet*, Doc. SCPS207G, Dallas, TX, EE. UU., rev. oct. 2019. Disponible en: https://www.ti.com/lit/ds/symlink/tca9548a.pdf
14. **[14]** Semtech Corporation, *SX1276/77/78/79 — 137 MHz to 1020 MHz Low Power Long Range Transceiver Datasheet (LoRa Chirp Spread Spectrum, SPI Interface & PA_BOOST Impedance Specifications)*, Rev. 7, Doc. DS.SX1276-7-8-9.W.APP, mayo 2020. Disponible en: https://semtech.my.salesforce.com/sfc/p/#E0000000JelG/a/2R0000001Rbr/6EfVZUorrpoKFfvaF_Fkpgp5kzjiNyiAbqcpqh9qSjE
15. **[15]** Microchip Technology Inc., *ATmega48A/PA/88A/PA/168A/PA/328/P — megaAVR Data Sheet (Two-Wire Serial Interface TWI/I2C & 10-Bit SAR ADC)*, Doc. DS40002061B, Chandler, AZ, EE. UU., 2020. Disponible en: https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061B.pdf
16. **[16]** NXP Semiconductors, *I2C-bus Specification and User Manual (Open-Drain Topology & Section 7.1 Pull-Up Resistor Sizing Equations)*, Doc. UM10204, Rev. 7.0, oct. 2021. Disponible en: https://www.nxp.com/docs/en/user-guide/UM10204.pdf
17. **[17]** H. Schutte, *Bi-directional Level Shifter for I2C-bus and Other Systems*, Philips Semiconductors Application Note AN97055 (actualizada en NXP AN10441), 1997 / 2007. Disponible en: https://www.nxp.com/docs/en/application-note/AN10441.pdf
18. **[18]** Semiconductor Components Industries, LLC (onsemi), *BSS138 — N-Channel Logic Level Enhancement Mode Field Effect Transistor Datasheet*, Rev. 18, Doc. BSS138/D, jul. 2022. Disponible en: https://www.onsemi.com/pdf/datasheet/bss138-d.pdf
19. **[19]** IEEE Instrumentation and Measurement Society, *IEEE Standard for a Smart Transducer Interface for Sensors and Actuators — Mixed-Mode Communication Protocols and Transducer Electronic Data Sheet (TEDS) Formats*, IEEE Std 1451.4-2004, dic. 2004, doi: `10.1109/IEEESTD.2004.95746`.
20. **[20]** IEEE Standards Board / American National Standards Institute, *IEEE Standard Graphic Symbols for Electrical and Electronics Diagrams (Including Reference Designation Letters)*, IEEE Std 315-1975 (Reaffirmed 1993) / ANSI Y32.2-1975, doi: `10.1109/IEEESTD.1993.93397`.

---

[&larr; Capítulo 4: Electrónica Profunda](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md) · [Volver al Índice Maestro](./README.md)
