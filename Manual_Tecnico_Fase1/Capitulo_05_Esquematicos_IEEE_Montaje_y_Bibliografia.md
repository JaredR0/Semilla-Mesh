# Capítulo 5 — Curso de Esquemáticos `IEEE Std 315`, Diagramas de Flujo, Guía de Montaje en Laboratorio y Bibliografía Verificable

[&larr; Capítulo 4: Electrónica Profunda](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md) · [Volver al Índice Maestro](./README.md)

---

> **Propósito formativo de este capítulo:** Un diseño electrónico no está terminado cuando funciona sobre la mesa del autor; está terminado únicamente cuando otro ingeniero o estudiante puede **leer sus planos normalizados sin ambigüedad, ensamblarlo sin quemar un solo integrado, ponerlo en marcha por etapas medibles con multímetro y verificar cada ecuación en su fuente bibliográfica primaria**. Este capítulo cierra el Libro Técnico de la Fase I (`v3.3`) integrando la lectura formal de planos bajo **`IEEE Std 315 / ANSI Y32.2`**, la arquitectura lógica completa en diagramas `Mermaid`, las 4 hojas esquemáticas vectoriales nodo por nodo, el protocolo de *Bring-Up* en 5 etapas y las **30 referencias primarias verificadas**.

---

## 5.1 Curso Completo de Lectura de Diagramas Esquemáticos bajo Norma `IEEE Std 315 / ANSI Y32.2`

En cursos introductorios o tutoriales informales suelen emplearse dibujos pictóricos de "cables de colores sobre una protoboard" (estilo *Fritzing*). Aunque parecen amigables el primer día, en ingeniería real resultan peligrosos: ocultan la polaridad interna de los transistores, impiden distinguir un riel de potencia de una línea de datos *Open-Drain* y vuelven imposible auditar lazos de retorno de tierra.

En la industria aeroespacial, de telecomunicaciones y en trabajos de graduación de Ingeniería Electrónica, el idioma universal es el **Diagrama Esquemático Funcional** regido por el estándar **`IEEE Std 315-1975 (Reaffirmed 1993) / ANSI Y32.2`** (*Graphic Symbols for Electrical and Electronics Diagrams*) [[20]](#referencias-bibliograficas), complementado por **`IEEE Std 200`** para designadores alfanuméricos. Un plano esquemático **no representa la posición física en centímetros** donde pegaste los módulos dentro de la caja; representa la **topología matemática exacta de nodos y mallas de Kirchhoff**. Domina sus 8 reglas estructurales antes de recorrer nuestras 4 hojas:

### 5.1.1 Designadores de Referencia (*Reference Designators*, Cláusula 22 de `IEEE Std 315`)

Todo componente en un plano profesional posee un identificador único formado por **una o dos letras mayúsculas de clase** seguidas de un entero consecutivo (`R1`, `R2`, `C1`, `U1`). Nunca existen dos componentes con el mismo designador en un subsistema:

| Prefijo `IEEE` | Clase Física del Elemento | Símbolo Gráfico en `IEEE Std 315` | Ejemplos Reales en los Planos de Semilla v3.3 |
|---|---|---|---|
| **`BT`** | Batería / Celda electroquímica (*Battery*) | Placas alternadas largas (`+`, trazo fino ancho) y cortas gruesas (`-`, ánodo). | `BT1`: Celda `Li-Po 1S` (`3.7 V` nominal, `4000 mAh`, `14.8 Wh`). |
| **`U`** | Circuito integrado o subensamble inseparable (*Unit / IC*) | Rectángulo de trazo continuo con pines numerados/nombrados por función lógica (no por orden físico del encapsulado). | `U1` (`IP5310`), `U2` (`AMS1117-3.3`), `U3` (`TCA9548A`), `U4` (`Arduino Nano 5 V`), `U5` (`ESP32-S3 N16R8`), `U6` (`SX1276`). |
| **`Q`** | Transistor discreto (`MOSFET`, `BJT`, `IGBT`) | Círculo envolvente con terminales de Compuerta (`G`), Surtidor (`S`) y Drenador (`D`). | `Q1` (`BSS138` canal `SDA`) y `Q2` (`BSS138` canal `SCL`). |
| **`R`** | Resistor fijo (*Resistor*) | En norma americana `IEEE/ANSI`: **línea en zigzag de 6 picos** (en norma europea `IEC 60617` es un rectángulo vacío). | `R1, R2` (`4.7 kΩ` bus `I²C` `3.3 V`); `R3..R6` (`10 kΩ` en `BSS138`). |
| **`C`** | Capacitor / Condensador (*Capacitor*) | **No polarizado:** dos líneas rectas paralelas iguales. **Polarizado:** una placa recta (`+`) y una **placa curva** (`-`, cátodo). | No polarizados: `C2, C4, C6` (`100 nF X7R`). Polarizados: `C1, C3, C5` (`100 µF` electrolíticos). |
| **`L`** | Inductor / Bobina (*Inductor*) | Sucesión de 3 o 4 arcos semicirculares continuos (con barras paralelas si tiene núcleo magnético de ferrita). | `L1 = 1.0 µH` (`1R0` blindado dentro del módulo `U1 IP5310`). |
| **`SW` / `S`** | Interruptor mecánico (*Switch*) | Dos círculos de contacto con palanca basculante abierta (`SPST`: *Single-Pole Single-Throw*). | `SW1`: Interruptor maestro de `3 A` a la salida de `+5V0`. |
| **`J` / `P`** | Conector fijo (*Jack / Header*) vs Macho móvil (*Plug*) | Caja con pines numerados de interfaz hacia cables externos o tarjetas removibles. | `J1` (`USB-C 5 V`), `J2` (cabezales `I²C 3.3 V`), `J3` (regleta sensores `5 V`), `J4` (zócalo `MicroSD`). |
| **`ANT` / `E`** | Antena radiante (*Antenna*) | Vástago vertical coronado por tres trazos divergentes en tridente que simbolizan radiación al espacio libre. | `ANT1`: Antena helicoidal resonante de $\lambda/4$ (`8.2 cm` eléctricos) a `915 MHz`. |

### 5.1.2 Polaridad Física Crítica en Capacitores, Diodos y Baterías

En un plano `IEEE Std 315`, ignorar un signo **`+`** o una placa curva cuesta componentes destruidos:
1. **Capacitores Electrolíticos de Aluminio (`C1, C3, C5 = 100 µF`):** Su dieléctrico aislante es una película microscópica de óxido de aluminio ($\text{Al}_2\text{O}_3$) crecida electroquímicamente sobre la lámina positiva (`+`, placa recta en el plano). En el cuerpo cilíndrico físico del componente, **la franja lateral gris con signos `-` y la pata más corta corresponden a la placa curva del plano (`GND`)**. Si lo sueldas al revés, la reacción electroquímica inversa destruye la capa de óxido en segundos, conduce corriente directa masiva, hierve el electrolito líquido produciendo gas hidrógeno y hace estallar la válvula superior del cilindro.
2. **Capacitores Cerámicos Multicapa `MLCC` (`C2, C4, C6 = 100 nF`, código impreso `104` = $10 \times 10^4\text{ pF}$):** Se dibujan con **dos placas rectas idénticas** porque su dieléctrico cerámico (`X7R`) es simétrico y **no tiene polaridad**; puedes soldarlos en cualquier orientación.

### 5.1.3 Regla de Uniones (`•`) vs Cruces sin Conexión (`+`)

Cuando decenas de señales viajan por una hoja, las líneas inevitablemente deben cruzarse en el papel. La norma `IEEE Std 315` establece una convención visual inquebrantable:
- **Cruce SIN punto negro (`+` limpio):** Dos conductores pasan uno por encima del otro en el dibujo **sin tocarse eléctricamente** (como un puente vehicular sobre una avenida).
- **Unión en `T` CON punto sólido relleno (`•`):** Indica un **nodo eléctrico real soldado** donde confluyen tres ramas y se cumple la Ley de Corrientes de Kirchhoff ($\sum I_k = 0$).
- **Buena práctica industrial anti-fotocopia:** En planos profesionales nunca se unen 4 cables en una cruz `+` con punto central (porque si una impresora borra el punto parece un cruce abierto, y si mancha un cruce abierto parece una unión); siempre se escalonan **dos uniones en `T` separadas** con su respectivo punto relleno (`•`), tal como verás en los rieles `+5V0` y `+3V3` de nuestras 4 hojas `.svg`.

### 5.1.4 Símbolos de Tierras (`GND`) y Etiquetas de Red (*Net Labels*)

Un error común de principiante es buscar en el plano "el cable dibujado que va desde el pin `GND` de la esquina izquierda hasta el pin `GND` de la esquina derecha". Si dibujáramos cada cable de retorno y alimentación de extremo a extremo, el plano sería una telaraña ilegible:
- **Símbolo de Tierra Común de Señal/Potencia (`GND`, tres trazos horizontales paralelos decrecientes en triángulo invertido):** Todos los símbolos `GND` de las Hojas 1, 2, 3 y 4 representan **exactamente el mismo nodo equipotencial de referencia ($0.00\text{ V}$)**. En tu montaje físico, **todos** deben unirse mediante conductores firmes al punto estrella de tierra común.
- **Barras de Potencia (`+5V0` en rojo, `+3V3` en azul) y Puertos Entre Hojas (`A Hoja 2 (SDA)`):** Dos cables en páginas distintas que llevan exactamente el mismo nombre de red (*Net Name*, p. ej. `+3V3` en la salida de `U2` de la Hoja 1 y `+3V3` en el pin `3V3` de `U6 SX1276` de la Hoja 3) están **físicamente soldados al mismo conductor**.

### 5.1.5 Anatomía Completa del Símbolo `MOSFET` en `IEEE Std 315` (`Q1`, `Q2`)

Observa con lupa el símbolo de **`Q1 · BSS138 (SDA)`** en el centro de la Hoja 2 (`esquematico_2_i2c_modular_ieee.svg`): cada trazo geométrico codifica una propiedad física del semiconductor [[18]](#referencias-bibliograficas), [[20]](#referencias-bibliograficas):
1. **Compuerta aislada (`G`):** La barra de `G` se detiene frente a un espacio en blanco sin tocar el canal, representando la capa aislante de dióxido de silicio ($\text{SiO}_2$) que da origen a $I_G \approx 0\text{ A}$.
2. **Canal segmentado en 3 trazos discontinuos:** Significa **Modo de Enriquecimiento (*Enhancement Mode*)**, es decir, **normalmente abierto (apagado)** cuando $V_{GS} = 0\text{ V}$ (un MOSFET de agotamiento o *Depletion Mode* se dibujaría con una barra continua).
3. **Orientación y diodo intrínseco de sustrato:** El diodo dibujado dentro del círculo entre el Surtidor (`S`, izquierda `3.3 V`) y el Drenador (`D`, derecha `5.0 V`) muestra explícitamente la unión PN del sustrato estudiada en la Sección 4.5: bloquea cuando $V_D > V_S$, pero conduce hacia la derecha apenas el `Arduino Nano` jala `D` a `0 V`.

### 5.1.6 Cajas Funcionales Punteadas, Buses y Cajetín de Ingeniería (*Title Block*)

- **Cajas de frontera con línea segmentada (`- - -`):** Agrupan componentes que ya vienen soldados juntos dentro de un subensamble físico comercial (por ejemplo, `PACK BATERIA + BMS 1S INTEGRADO` en la Hoja 1, `CONVERTIDOR I2C BSS138` en la Hoja 2, o `RANURA INTEGRADA EN PCB N16R8` en la Hoja 3).
- **Convención de flujo causal:** Las entradas de energía o transductores primarios ingresan por la **izquierda**, las etapas de conversión/procesamiento se sitúan al **centro** y las cargas, actuadores o antenas salen por la **derecha**; los potenciales más altos (`+5V0`, `+3V3`) corren arriba y `GND` abajo.
- **Cajetín de Ingeniería (*Title Block*, esquina inferior derecha):** Identifica título técnico de la hoja, arquitectura resumida, versión controlada de hardware/firmware (`REV: v3.3`), norma aplicada (`IEEE Std 315-1975 (R1993) / ANSI Y32.2 · URL`) y paginación (`HOJA X DE 4`).

---

## 5.2 Los 5 Diagramas de Flujo Lógicos Completos de Software y Hardware (`Semilla v3.3`)

Cada diagrama `Mermaid` documenta la ejecución exacta del código auditado (`commit 08a661b`) con `ENABLE_I2C_PLUGPLAY = 1` activo por defecto, seguido de su recorrido narrativo paso a paso.

### 5.2.1 Arranque Dual-Core en `FreeRTOS`, Protección `FSPI/SD_MMC` e Inicialización `I²C Plug & Play`

```mermaid
flowchart TD
    A["Encendido / Reset Hardware ESP32-S3 N16R8"] --> B["setup(): Serial 115200 + storageBegin()"]
    B --> B1["Proteger Radio LoRa: PIN_LORA_NSS (GPIO 10) = HIGH + ENABLE_SD_SPI_FALLBACK = 0"]
    B1 --> B2["Montar LittleFS interno + Sondear SD_MMC 1-bit (CMD=38, CLK=39, D0=40)"]
    B2 --> D{"¿MicroSD FAT32 presente?"}
    D -- "Sí" --> E["Activar Rol Servidor SD Hub (/semilla/users.bin, msgs.bin, telemetry.csv)"]
    D -- "No" --> F["Modo Nodo Estándar en Malla (Respaldo circular en LittleFS)"]
    E --> G["sensorsBegin() -> i2cPlugPlayBegin() (ENABLE_I2C_PLUGPLAY = 1)"]
    F --> G
    G --> G1["Crear Mutex g_i2cMux + INPUT_PULLUP GPIO 15/16 + Destrabe 9 pulsos SCL si SDA==LOW"]
    G1 --> G2["Wire.begin(15, 16) @ 100 kHz + Wire.setTimeOut(40 ms) + Primer i2cPlugPlayScan()"]
    G2 --> H["chatBegin() + meshInitIdentity(): MAC[5] -> nodeId (1..250) + NVS semilla3 + g_myBootId TRNG"]
    H --> I["1. webBegin(): WiFiAPSTA + SoftAP Semilla-ID en Canal 6 + Servidor REST/PWA GZIP + OTA"]
    I --> J["2. meshBegin(): cryptoMeshInit() (SHA-256 -> AES-256-GCM) + ESP-NOW 802.11b 1 Mbps +19.5 dBm"]
    J --> K["3. bleBridgeBegin(): BLE GATT Nordic UART (MTU 512) + WIFI_PS_MIN_MODEM"]
    K --> L["Desplegar Tareas Concurrentes en Planificador Simétrico FreeRTOS"]
    L --> T0["Core 0 · TaskNetwork (Prio 3, cada 10 ms): meshTick(), Colas QoS, Beacons 4s y Telemetría 6s"]
    L --> T1["Core 0 · TaskWeb (Prio 1, cada 5 ms): webHandle(), DNS Captive Portal y bleBridgeHandle()"]
    L --> T2["Core 1 · TaskSensors (Prio 2, cada 50 ms): sensorsRead() + Hot-Plug i2cPlugPlayScan() cada 10 s"]
```

**Explicación narrativa paso a paso:**
1. **Aislamiento inmediato de buses (`B -> B2`):** Antes de tocar cualquier sistema de archivos, `storageBegin()` (`storage.cpp`, líneas 139–142) coloca `PIN_LORA_NSS (GPIO 10)` en `HIGH` para enmudecer el transceptor `SX1276` en el bus `FSPI`. Luego monta `LittleFS` y prueba la ranura integrada `SD_MMC` de 1 bit (`GPIO 38/39/40`). Si hay tarjeta `FAT32`, el nodo asume automáticamente el rol de **`SD Hub`** para toda la malla sin cambiar una sola línea de código.
2. **Saneamiento físico del bus `I²C` (`G -> G2`):** `sensorsBegin()` invoca `i2cPlugPlayBegin()` (`i2c_plugplay.cpp`, líneas 340–364), que instancia el semáforo de exclusión mutua `g_i2cMux`, polariza `GPIO 15/16` con `INPUT_PULLUP`, verifica si algún sensor quedó reteniendo `SDA == LOW` tras un reinicio en caliente —aplicando en tal caso la secuencia de **hasta 9 pulsos `SCL`** de `NXP UM10204`— e inicia `Wire` a `100 kHz` con timeout anti-bloqueo de `40 ms`, autodetectando `TCA9548A (0x70)` o bus `DIRECTO`.
3. **Orden estricto de coexistencia de los 3 radios (`I -> K`):** En el silicio del `ESP32-S3`, el módem `2.4 GHz` comparte un único sintetizador de radiofrecuencia entre `SoftAP`, `ESP-NOW` y `BLE`. Por ello `setup()` respeta el orden obligatorio: primero fija el canal físico con `webBegin()` (`MESH_WIFI_CHANNEL = 6`, `2437 MHz` en modo `WIFI_AP_STA`), segundo engancha `ESP-NOW` forzando modulación de largo alcance `WIFI_PHY_MODE_11B` a `1 Mbps DSSS` (`+19.5 dBm`), y tercero levanta `BLE GATT` habilitando `esp_wifi_set_ps(WIFI_PS_MIN_MODEM)` para que el árbitro hardware multiplexe ranuras de tiempo entre Wi-Fi y Bluetooth sin perder paquetes.
4. **Reparto determinista Dual-Core (`L -> T0..T2`):** El **Core 0** queda dedicado a tiempo real de comunicaciones (`TaskNetwork` con prioridad máxima `3` y `TaskWeb` con prioridad `1`), mientras que las lecturas lentas de sensores `I²C` (como los `85 ms` de conversión del `AHT20` o el re-escaneo *hot-plug* cada `10 s`) corren aisladas en el **Core 1** (`TaskSensors`), impidiendo que un sensor desconectado retrase un paquete `SOS` de la malla.

---

### 5.2.2 Pipeline de Tramas `ESP-NOW`: `AES-256-GCM`, Deduplicación, *Relay Jitter* por Distancia y 3 Colas `QoS`

```mermaid
flowchart TD
    RX["ISR Wi-Fi: onEspNowRecv() recibe trama <= 250 B"] --> Q1["Encolar RawRxItem en qRxRaw sin bloquear ISR"]
    Q1 --> T["TaskNetwork (Core 0): meshTick() extrae trama y RSSI"]
    T --> GCM["cryptoMeshOpen(): Verificar magic=0x53, version=3, Nonce 12 B (Token TRNG 4 B) y AAD 11 B"]
    GCM --> AUTH{"¿Tag AES-256-GCM (8 B) válido?"}
    AUTH -- "No (Corrupto o PSK distinta)" --> DROP["Incrementar g_stats.authFailed y descartar en silencio"]
    AUTH -- "Sí (Texto plano autenticado)" --> SELF{"¿originId == g_myNodeId?"}
    SELF -- "Sí (Eco de un vecino)" --> PACK["Confirmación Pasiva: marcar en malla en PendingQosSlot[6] y salir"]
    SELF -- "No" --> DEDUP["Consultar caché circular DedupEntry[128] por tupla (originId, bootId, seq)"]
    DEDUP --> DUP{"¿Paquete duplicado?"}
    DUP -- "Sí" --> DDROP["Incrementar g_stats.dupDropped y frenar tormenta de broadcast"]
    DUP -- "No" --> REG["Insertar en DedupEntry + Actualizar tabla NodeRecord[16] (RSSI, hops, viaNodeId)"]
    REG --> FORME{"¿dstId == myId o 0xFF Broadcast?"}
    FORME -- "Sí" --> APP["Entregar a Capa Superior (Beacon / Telemetry / Chat / Ping / UserSync / AdminCmd)"]
    APP --> NEEDACK{"¿Unicast para mí con MFLAG_NEED_ACK?"}
    NEEDACK -- "Sí" --> SACK["Encolar PKT_ACK de regreso en qTx[0]"]
    NEEDACK -- "No" --> CHKTTL
    SACK --> CHKTTL
    FORME -- "No (Tránsito multi-salto)" --> CHKTTL{"¿ttl > 0 y POL_RELAY activo?"}
    CHKTTL -- "No" --> FIN["Fin de procesamiento RX"]
    CHKTTL -- "Sí" --> DIST{"Evaluar rxRssi para Relay Jitter"}
    DIST -- "rxRssi < -75 dBm (Lejano: avanza más metros)" --> JFAST["Ventana corta prioritaria: SOS 8..22 ms | Normal 15..38 ms"]
    DIST -- "rxRssi >= -75 dBm (Cercano: cede turno)" --> JSLOW["Ventana larga deferente: SOS 20..45 ms | Normal 38..78 ms"]
    JFAST --> FWD["Guardar en ForwardSlot[16] con ttl-1 y hops+1"]
    JSLOW --> FWD
    FWD --> SCHED["Despachador Estricto: qTx[0] CRITICAL (6) -> qTx[1] HIGH (10) -> qTx[2] NORMAL (14)"]
    SCHED --> SEAL["cryptoMeshSeal() con NUEVO msgToken TRNG de 32 bits -> esp_now_send(Broadcast)"]
```

**Explicación narrativa paso a paso:**
1. **Autenticación criptográfica antes de confiar en un solo bit (`RX -> AUTH`):** El callback de interrupción Wi-Fi jamás procesa lógica pesada; deposita los bytes crudos en `qRxRaw`. En `meshTick()`, `cryptoMeshOpen()` reconstruye el `Nonce` de 12 bytes usando `originId`, `type`, `bootId`, `seq` y el `msgToken` aleatorio de 4 bytes adjunto, verificando mediante el acelerador hardware `mbedTLS` del `ESP32-S3` que ni la carga cifrada ni los `11 bytes` inmutables del encabezado (`AAD`, excluyendo los campos mutables de salto `lastHopId`, `ttl`, `hops`) hayan sido alterados [[7]](#referencias-bibliograficas), [[9]](#referencias-bibliograficas).
2. **ACK Pasivo y supresión de tormentas de broadcast (`SELF -> REG`):** Si un nodo escucha su propio paquete retransmitido por un vecino (`originId == g_myNodeId`), sabe con certeza física que el paquete ya ingresó a la malla (*Passive Echo ACK*). Si proviene de otro nodo, la tupla `(originId, bootId, seq)` en `DedupEntry[128]` garantiza que ningún paquete rebotará en círculos, mientras que `bootId` (`TRNG` al arrancar) permite aceptar `seq = 1` de un vecino que acaba de reiniciar sin confundirlo con paquetes viejos.
3. **Supresión inteligente por distancia física (`DIST -> SEAL`):** Inspirado en Tseng *et al.* [[8]](#referencias-bibliograficas), `scheduleForward()` premia a los **nodos más lejanos al emisor (`rxRssi < -75 dBm`)** asignándoles un retardo aleatorio mucho más corto (`8..22 ms` en paquetes `QOS_CRITICAL` o `15..38 ms` en tráfico ordinario) que a los nodos pegados al emisor (`20..45 ms` / `38..78 ms`). Así, el nodo situado en la frontera de cobertura retransmite primero y logra el máximo avance geográfico por salto, sellando además el paquete con un **nuevo `msgToken` de `esp_random()`** para que jamás se reutilice un par `(Key, Nonce)` en `AES-GCM`.

---

### 5.2.3 Asistente Pre-Login de Instalación RF en Campo y Auto-Sincronización con `SD Hub`

```mermaid
sequenceDiagram
    participant Op as Instalador en Campo (App BLE / Navegador)
    participant New as Nodo Semilla Recién Encendido
    participant Hub as Vecinos de Malla y Servidor SD Hub

    Op->>New: Conecta por BLE (sin perder datos móviles) o Wi-Fi y abre pestaña "Instalar"
    Op->>New: Pulsa "Iniciar Medición RF" (POST /api/install/start)
    loop Sondeo Activo cada 600 ms
        New->>Hub: Transmite PKT_PING (12 B, Canal 6, 802.11b 1 Mbps, +19.5 dBm)
        Hub-->>New: Responde PKT_PONG (12 B) con RSSI de retorno e identidad de salto
        Op->>New: Consulta telemetría de enlace (GET /api/install)
        New-->>Op: RSSI promedio (dBm), Distancia estMeters() (m), PDR (%), Jitter (dB) y Veredicto (0..3)
    end
    Note over Op,New: El técnico eleva o reorienta la caja hasta lograr Veredicto >= 2 (ÓPTIMO / EXCELENTE, PDR >= 85%)
    New->>Hub: Disparo automático sin botón: emite PKT_SYNC_REQ (6 B) buscando al SD Hub
    Hub-->>New: SD Hub gotea cuentas (PKT_USER_SYNC, 36 B) + últimos 15 mensajes (PKT_CHAT, MFLAG_REPLAYED)
    New->>New: Persiste cuentas en LittleFS (/users.bin) y actualiza reloj Unix si recibe PKT_TIME_SYNC
    New-->>Op: Indicador verde "Nodo sincronizado con la red" — Carnets listos para Login local
```

**Explicación narrativa paso a paso:**
1. **Instalación guiada por instrumentos sin osciloscopio ni laptop:** Antes siquiera de exigir inicio de sesión, cualquier brigadista comunitario abre la pestaña pública **Instalar** desde la App Android/Bluefy por `BLE` (o navegador en `192.168.4.1`). El nodo dispara ráfagas controladas `PKT_PING` cada `600 ms` y calcula en tiempo real la tasa de entrega de paquetes (`PDR`), la fluctuación del canal (*jitter* en `dB`) y la distancia estimada mediante el modelo log-normal `estMeters()` ($P_{1\text{m}} = -40\text{ dBm}$, $n = 3.1$ interior / $2.2$ campo abierto [[6]](#referencias-bibliograficas)).
2. **Convergencia autónoma de base de datos distribuida:** En cuanto el nodo detecta vecinos estables (o al arrancar), emite `PKT_SYNC_REQ`. El nodo que posea la tarjeta `MicroSD` (`SD Hub`) responde dosificando registros `PKT_USER_SYNC` y los `SYNC_BATCH_MSGS = 15` mensajes recientes marcados con `MFLAG_REPLAYED = 0x04`, permitiendo que un estudiante registrado en el extremo norte de una aldea inicie sesión con su mismo carnet en un nodo recién encendido en el extremo sur segundos después.

---

### 5.2.4 Despachador Unificado Dual (`BLE GATT` + `HTTP`) y Matriz de Seguridad por Roles (`UPERM_*`)

```mermaid
flowchart LR
    UI["Cliente Semilla_App (Capacitor BLE / Bluefy / PWA Offline)"] --> TR{"Transporte Físico"}
    TR -- "BLE GATT Nordic UART (MTU 512, Chunks 180 B, Max 640 B)" --> API["dispatchApi(path, tok, body, isMobile, outCode)"]
    TR -- "HTTP REST Puerto 80 (SoftAP 192.168.4.1)" --> API
    API --> SEC{"Filtro Anti-Fuerza Bruta (5 fallos -> bloqueo 30 s)"}
    SEC --> ROL{"Nivel de Sesión Autenticada"}
    ROL -- "0. Pre-Login Público" --> R0["/api/install*, /api/login, /api/register (Carnet 4..7 dígitos + Nombre solo letras + HTTP 409 anti-duplicado)"]
    ROL -- "1. Monitor PC (viewer)" --> R1["Solo lectura /api/telemetry y /api/nodes (ADMIN_MOBILE_ONLY=1 bloquea Admin desde PC)"]
    ROL -- "2. Estudiante (Carnet URL)" --> R2{"Evaluar Máscara de Bits UPERM_*"}
    R2 -- "UPERM_SENSORS (0x01)" --> P1["Lectura de Telemetría Local y Remota"]
    R2 -- "UPERM_CHAT_GEN (0x02)" --> P2["Lectura de Canal General y Alertas SOS"]
    R2 -- "UPERM_CHAT_TX (0x04)" --> P3["Envío de Mensajes y SOS (QOS_HIGH / QOS_CRITICAL)"]
    R2 -- "UPERM_CHAT_DM (0x08)" --> P4["Mensajes Directos Privados (DM) por Carnet"]
    ROL -- "3. Administrador Móvil (Admin / Landivar2026)" --> R3["Auditoría RF + Borrado/Permisos de Usuarios + PKT_ADMIN_CMD Remoto (0x53454D33) + Export CSV + OTA Protegido"]
```

**Explicación narrativa paso a paso:**
1. **Un solo motor de aplicación para dos mundos físicos (`UI -> API`):** En lugar de mantener código duplicado para Bluetooth y para Wi-Fi, `ble_bridge.cpp` reensambla peticiones JSON fragmentadas en bloques de `BLE_CHUNK_BYTES = 180` sobre las características `Nordic UART` (`6E400002/03-...`) y las inyecta exactamente al mismo despachador `dispatchApi()` que atiende al servidor `HTTP` local. Así, el teléfono del usuario **permanece conectado por Bluetooth al nodo Semilla sin desconectarse jamás de su red Wi-Fi doméstica o institucional**.
2. **Defensa en profundidad y control granular (`SEC -> R3`):** Tras 5 contraseñas erróneas (`LOGIN_MAX_FAILS = 5`), el nodo impone una veda temporal de `30 000 ms`; el registro exige carnet numérico puro (`<= 7` dígitos) y nombre alfabético rechazando suplantaciones con código `HTTP 409`; `ADMIN_MOBILE_ONLY = 1` impide escalación administrativa desde computadoras conectadas al SoftAP; y cada estudiante posee una máscara individual de 4 bits `UPERM_*` sincronizada en caliente hacia todos los nodos de la malla.

---

### 5.2.5 Arquitectura `I²C Plug-and-Play` (`g_i2cMux` + `TCA9548A` + `Semilla_Sensor_Nano`) y Árbol de Potencia

```mermaid
flowchart LR
    subgraph PWR["1. Árbol de Potencia Aislada"]
        BT["BT1 Li-Po 4000 mAh + BMS 1S (DW01A + FS8205A)"] --> U1["U1 Injoinic IP5310 (USB-C Power-Path + Boost 500 kHz L=1.0 uH)"]
        U1 --> SW["SW1 Interruptor 3 A"]
        SW --> V5["Riel +5V0 (C1 100 uF + C2 100 nF)"]
        V5 --> U2["U2 AMS1117-3.3 LDO (PSRR ~65 dB)"]
        U2 --> V3["Riel +3V3 RF/I2C (C3 100 uF + C4 100 nF)"]
    end

    subgraph I2CPNP["2. Motor I2C Plug-and-Play (Core 1 · Mutex g_i2cMux)"]
        ESP["U5 ESP32-S3 (GPIO 15 SDA / GPIO 16 SCL, 100 kHz, Timeout 40 ms)"] <-->|"R1/R2 4.7 kOhm + 9 Pulsos SCL"| MUX["U3 TCA9548A (0x70) o Bus DIRECTO"]
        MUX <-->|"CH1..CH7 (3.3 V)"| NAT["Sensores 3.3 V: BME280 (0x76/77), AHT20 (0x38), MPU6050 (0x68/69), RTC DS3231/PCF8563, ADS1115 (0x48/49)"]
        MUX <-->|"CH0 (3.3 V LV)"| BSS["Q1/Q2 Traductor MOSFET BSS138"]
        BSS <-->|"HV (5.0 V) A4/A5"| NANO["U4 Semilla_Sensor_Nano (0x20..0x27 por Jumpers D6/D7/D8, LED D13 60 ms)"]
        SENS5["Sensores 5 V: Suelo, MQ-135, PH4502C, ML8511, Hall D2, HC-SR04 D4/D5"] -->|"Oversampling 16x SAR 10-bit -> Trama 8 B LE + XOR"| NANO
    end

    subgraph RFSD["3. Almacenamiento y Enlace Troncal"]
        ESP <-->|"SD_MMC 1-bit: GPIO 38/39/40"| J4["J4 MicroSD FAT32 Hub"]
        ESP <-->|"FSPI Puro: GPIO 9..14"| U6["U6 Semtech SX1276 915 MHz + C5/C6 + ANT1"]
    end

    V5 -.-> ESP
    V5 -.-> NANO
    V5 -.-> SENS5
    V3 -.-> MUX
    V3 -.-> NAT
    V3 -.-> U6
```

**Explicación narrativa paso a paso:**
1. **Separación de rieles ruidosos y silenciosos (`PWR`):** `U1 (IP5310)` sostiene en `+5V0` los picos digitales de `340 mA` del `ESP32-S3`, el `Arduino Nano` y los calefactores de sensores `MQ`, mientras `U2 (AMS1117-3.3)` filtra el rizado de `500 kHz` para entregar un riel `+3V3` silencioso dedicado a `U6 (SX1276)` y a la red `I²C`.
2. **Autodetección en caliente sin recompilar (`I2CPNP`):** Protegido por `g_i2cMux` para que lecturas de sensores y consultas de reloj `RTC` (`i2cRtcGetTime()`) jamás colisionen entre tareas `FreeRTOS`, `i2cPlugPlayScan()` comprueba cada `10 s` si `0x70` responde: si está presente el `TCA9548A`, barre `CH0..CH7`; si no está puesto, escanea el bus `DIRECTO` en `GPIO 15/16`. Al detectar un `Arduino Nano` en `0x20..0x27` (cuyo código `Semilla_Sensor_Nano.ino` muestrea `A0` con *oversampling* $16\times$ cada `100 ms`), extrae la trama atómica de 8 bytes `Semilla-Bus`, verifica `0x53`, `READY` y `XOR`, hace destellar `60 ms` el `LED D13` del Nano y puebla automáticamente `TelemetryPayload`.

---

## 5.3 Las 4 Hojas Esquemáticas Vectoriales bajo Norma `IEEE Std 315` (Recorrido Nodo por Nodo y Malla por Malla)

Cada archivo `.svg` reside en `./diagramas_ieee/` y respeta rigurosamente la simbología `IEEE Std 315 / ANSI Y32.2` [[20]](#referencias-bibliograficas). A continuación realizamos la inspección guiada de cada malla eléctrica tal como se presenta ante un jurado evaluador.

### 5.3.1 Hoja 1 de 4 — Subsistema de Potencia, Carga USB-C y Regulación Dual (`+5.0 V` / `+3.3 V`)

![Esquemático IEEE Hoja 1 - Subsistema de Potencia](./diagramas_ieee/esquematico_1_potencia_ieee.svg)

**Recorrido guiado nodo por nodo y malla por malla:**
1. **Malla de Entrada USB-C (`J1 -> U1 VIN_5V`):** En la esquina superior izquierda, el receptáculo **`J1 · USB-C 5V`** entrega `VBUS (+5V)` al pin `VIN_5V` de **`U1 (Módulo Injoinic IP5310)`** y retorna su referencia `GND` al plano común. Cuando `J1` recibe energía externa (cargador de pared o panel solar regulado a `5 V`), el *Power-Path* interno de `U1` sostiene la carga mientras recarga la batería con corriente independiente de hasta `3.0 A`.
2. **Malla de Almacenamiento Electroquímico (`BT1 -> U1 B+/B-`):** Dentro de la caja funcional punteada inferior izquierda (`PACK BATERIA + BMS 1S INTEGRADO`), la celda **`BT1 (Li-Po 1S, 3.7 V, 4000 mAh / 14.8 Wh)`** alimenta la red **`VBAT+ (3.0–4.2 V)`** hacia el pad `B+ (BAT)` de `U1`, mientras su retorno negativo atraviesa los MOSFETs *back-to-back* del `BMS 1S` hacia `B- / GND` y `PGND` (tierra de potencia del inductor interno de `1.0 µH @ 500 kHz`).
3. **Seccionamiento Post-Cargador (`SW1` en `VOUT`):** Observa por qué **`SW1 (Interruptor 3A)`** está colocado en el pin `VOUT (+5.0 V)` a la derecha de `U1` y **no** en el cable `VBAT+` de la batería: gracias a esta topología, cuando apagas `SW1` para transportar el nodo, desconectas el `100 %` del consumo del nodo (`0 mA` sobre los rieles), pero **puedes seguir cargando la batería por el puerto USB-C `J1`** con los 4 LEDs indicadores (`D1–D4`) activos.
4. **Malla del Riel Primario `+5V0` y Desacoplo Bifásico (`C1 + C2`):** A la derecha de `SW1` nace el tronco rojo **`RAIL +5V0 REGULADO`**, marcado con tres puntos sólidos de unión (`•`): los dos primeros derivan a tierra el tanque electrolítico **`C1 (100 µF / 16V)`** (placa recta `+` arriba, placa curva a `GND`) y el filtro cerámico de alta frecuencia **`C2 (100 nF X7R)`**; el tercero baja hacia el pin `3: VIN` del regulador lineal.
5. **Malla de Regulación Lineal Limpia (`U2 -> RAIL +3V3` + `C3 + C4`):** **`U2 · AMS1117-3.3`** referencia su pin `1: GND` a tierra y entrega por `2: VOUT` el tronco azul **`RAIL +3V3 LIMPIO RF/I2C`**, inmediatamente estabilizado y filtrado por **`C3 (100 µF / 10V)`** y **`C4 (100 nF X7R)`** para garantizar estabilidad del lazo interno del `LDO` y rizado `< 25 µVpp` hacia el radio `LoRa`.

---

### 5.3.2 Hoja 2 de 4 — Bus `I²C` Modular, Multiplexor `TCA9548A`, Traslación `BSS138` y Esclavo `Arduino Nano 5 V`

![Esquemático IEEE Hoja 2 - Subsistema I2C Modular](./diagramas_ieee/esquematico_2_i2c_modular_ieee.svg)

**Recorrido guiado nodo por nodo y malla por malla:**
1. **Segmento Primario `I²C` de `3.3 V` (`U5A -> R1/R2 -> U3`):** A la izquierda, la sub-unidad lógica **`U5A · ESP32-S3`** expone `GPIO 15 (SDA)` y `GPIO 16 (SCL)` (trazos verdes de bus). Dos uniones con punto (`•`) conectan las resistencias en zigzag **`R1 (4.7 kΩ)`** y **`R2 (4.7 kΩ)`** hacia `+3V3`, estableciendo el nivel alto *Open-Drain* antes de ingresar a `SDA_IN` y `SCL_IN` de **`U3 · TI TCA9548A (0x70)`**.
2. **Polarización de Dirección y Control de `U3 (TCA9548A)`:** En el costado izquierdo de `U3`, `VCC` y `/RESET` (a través de su pull-up de placa de `10 kΩ`) se atan a `+3V3` para mantener activo el multiplexor, mientras `A0, A1, A2` se unen junto con `GND` a tierra (`000` binario &rarr; dirección esclava fija **`0x70`**).
3. **Abanico de Ramales Nativos `3.3 V` (`SD1..SD7 -> J2`):** Del costado derecho inferior de `U3` parten los canales `CH1..CH6` (sensores ambientales `BME280`, `AHT20`, `MPU6050`, `ADS1115`) y `CH7` (`RTC DS3231 / PCF8563`) directamente hacia **`J2 · CONECTORES 3.3V`**, todos aislados capacitivamente entre sí por las *Transmission Gates* CMOS internas.
4. **Puente Bidireccional de Dominio `3.3 V <-> 5.0 V` (`CH0 -> Q1/Q2 BSS138`):** Dentro de la caja punteada central (`CONVERTIDOR I2C BSS138 · NXP AN97055`), el canal 0 (`SD0 / SC0`) entra al Surtidor (`S`) de **`Q1 · BSS138 (SDA)`** (polarizado a `+3V3 (LV)` por **`R3 = 10 kΩ`**), con su Compuerta fija a **`G = +3V3`** y su Drenador (`D`) polarizado a **`+5V0 (HV)`** por **`R4 = 10 kΩ`**. Abajo, **`Q2 · BSS138 (SCL)`** replica exactamente la misma celda simétrica con **`R5 / R6 = 10 kΩ`**.
5. **Esclavo Inteligente de `5.0 V` (`U4 -> J3`):** Las líneas traducidas llegan a **`A4 (SDA 5V)`** y **`A5 (SCL 5V)`** de **`U4 · ARDUINO NANO (5 V)`** (`ATmega328P @ 16 MHz`, alimentado desde `+5V0`), cuyas entradas `A0..A2` (`ADC SAR` de 10 bits) y pines digitales `D2..D5` recogen las señales de **`J3 · REGLETA SENSORES 5 V`** sin pérdida de rango dinámico.

---

### 5.3.3 Hoja 3 de 4 — Unidad Central `ESP32-S3 (N16R8)`, `SD_MMC 1-bit` y Radio `LoRa SX1276 (915 MHz)`

![Esquemático IEEE Hoja 3 - Subsistema RF LoRa y MicroSD](./diagramas_ieee/esquematico_3_rf_lora_sd_ieee.svg)

**Recorrido guiado nodo por nodo y malla por malla:**
1. **Bus Dedicado `SD_MMC 1-bit` (`J4 <-> U5 GPIO 38/39/40`):** A la izquierda, dentro de la frontera `RANURA INTEGRADA EN PCB N16R8`, el zócalo **`J4 · MICROSD (FAT32)`** enlaza sus contactos físicos `CMD (Pin 3)`, `CLK (Pin 5)` y `DAT0 (Pin 7)` directamente a **`GPIO 38 (SD_CMD)`**, **`GPIO 39 (SD_CLK)`** y **`GPIO 40 (SD_D0)`** de **`U5 · ESP32-S3-WROOM-1 (N16R8)`** a `20 MHz`, dejando completamente libre la interfaz `SPI`.
2. **Alimentación y Puertos del Núcleo `U5`:** En la esquina inferior izquierda de `U5`, el pin `5V / VIN` recibe `+5V0` (alimentando exclusivamente el LDO onboard del DevKit para la antena PCB de `2.4 GHz` y los `8 MB` de `OPI PSRAM`), mientras `GPIO 15/16` salen etiquetados hacia la Hoja 2 y `GPIO 19/20` quedan disponibles para USB nativo (`USB D-/D+`).
3. **Bus `FSPI` Exclusivo y Control de Interrupción (`U5 GPIO 9..14 -> U6`):** Del costado derecho de `U5` viajan las cuatro líneas síncronas `(FSPI_CS) GPIO 10` &rarr; `NSS (CS)`, `(FSPI_MOSI) GPIO 11` &rarr; `MOSI`, `(FSPI_SCK) GPIO 12` &rarr; `SCK` y `(FSPI_MISO) GPIO 13` &rarr; `MISO` hacia **`U6 · SEMTECH SX1276 (915 MHz)`**, acompañadas por `(LORA_RST) GPIO 14` &rarr; `RESET` y la línea de interrupción por flanco `(LORA_DIO0) GPIO 9` &rarr; `DIO0 (IRQ TX/RX)`.
4. **Desacoplo Local de RF y Línea Radiante de `50 Ω` (`C5/C6` y `ANT1`):** Justo en la entrada `3V3 (+3V3 UNICO!)` de `U6`, dos puntos de unión (`•`) anclan **`C5 (100 µF)`** y **`C6 (100 nF)`** a menos de `1 cm` del módulo para suministrar los escalones de `120 mA` del amplificador `PA_BOOST`. Por la derecha, el puerto **`ANA / ANT (50 Ω)`** alimenta sin discontinuidades la antena **`ANT1 · 915 MHz (8.2 cm)`**.

---

### 5.3.4 Hoja 4 de 4 — Arquitectura Integrada Completa del Nodo Semilla (`Fase I · v3.3`)

![Esquemático IEEE Hoja 4 - Integración Completa del Nodo Semilla](./diagramas_ieee/esquematico_4_nodo_completo_ieee.svg)

**Recorrido guiado de integración sistémica (Diagrama de Interconexión de Bloques):**
1. **Distribución Troncal Equipotencial Superior e Inferior:** En la parte superior corren paralelas las dos arterias reguladas del sistema —en rojo **`BUS +5V0 (Salida U1 IP5310 · máx 3.1 A)`** y en azul **`BUS +3V3 (Salida U2 AMS1117-3.3 · filtrado RF/I2C)`**—, mientras en la base corre el **`BUS COMÚN EQUIPOTENCIAL DE TIERRA (GND)`** al que se anclan verticalmente los cuatro bloques (`A, B, C, D`) mediante puntos de unión (`•`), ilustrando gráficamente la **conexión en estrella de tierra** que impide que las corrientes de retorno de `U5` o `U1` levanten el piso analógico de `U4`.
2. **Modularidad por Roles de Despliegue:** Observa las notas del cajetín inferior izquierdo: la arquitectura está particionada de modo que **`BLOQUE A (Potencia)` + `BLOQUE B (Núcleo & RF)`** bastan por sí solos para operar como **Nodo Repetidor Puro**; insertar una tarjeta `FAT32` en `J4` lo convierte instantáneamente en **Nodo Servidor `SD Hub`**; añadir **`BLOQUE C (Bus I2C)`** habilita sensores digitales de `3.3 V`; y acoplar **`BLOQUE D (Puente 5 V Arduino Nano)`** habilita instrumentación analógica/industrial completa de `5.0 V`.

---

## 5.4 Tablas Maestras de Conexión Pin-a-Pin y Lista Consolidada de Materiales (`BOM`)

### 5.4.1 Mapa Maestro Completo de Pines del `ESP32-S3-WROOM-1 (N16R8)` (Cero Colisiones)

| Pin `ESP32-S3` | Constante en `config.h` | Destino Físico Exacto | Dominio / Tipo | Función y Restricción de Ingeniería |
|---|---|---|---|---|
| `5V / VIN` | — | Salida de `SW1` (`RAIL +5V0` de `U1 IP5310`) | `5.0 V DC` Entrada | Alimenta el regulador propio del módulo `ESP32-S3`. |
| `GND` (todos) | — | Estrella equipotencial `GND` (`BT1/U1/U2/U3/U4/U6`) | `0.0 V` Referencia | **Obligatorio** unir todas las tierras antes de energizar. |
| `GPIO 15` | `PIN_I2C_SDA` | `SDA_IN` de `U3 TCA9548A` (o `LV1 BSS138` directo) + `R1 4.7 kΩ` a `+3V3` | `3.3 V` Open-Drain | Datos `I²C` maestro (`100 kHz`, `Wire.setTimeOut(40)`). |
| `GPIO 16` | `PIN_I2C_SCL` | `SCL_IN` de `U3 TCA9548A` (o `LV2 BSS138` directo) + `R2 4.7 kΩ` a `+3V3` | `3.3 V` Open-Drain | Reloj `I²C` maestro + destrabe automático de 9 pulsos `SCL`. |
| `GPIO 38` | `PIN_SDMMC_CMD` | Pin 3 (`CMD`) de `J4 MicroSD` integrada en placa | `3.3 V` Push-Pull | Línea de comandos `SD_MMC 1-bit` (`20 MHz`). |
| `GPIO 39` | `PIN_SDMMC_CLK` | Pin 5 (`CLK`) de `J4 MicroSD` integrada en placa | `3.3 V` Push-Pull | Reloj dedicado `SD_MMC 1-bit` (independiente de `FSPI`). |
| `GPIO 40` | `PIN_SDMMC_D0` | Pin 7 (`DAT0`) de `J4 MicroSD` integrada en placa | `3.3 V` Bidirecc. | Canal de datos `SD_MMC 1-bit` (`/semilla/*.bin`, `.csv`). |
| `GPIO 10` | `PIN_LORA_NSS` | Pad `NSS (CS)` de `U6 SX1276` (+ pull-up `10 kΩ` a `+3V3` recomendado) | `3.3 V` Salida | *Chip Select* `FSPI` activo en bajo; forzado a `HIGH` en `storageBegin()`. |
| `GPIO 11` | `PIN_LORA_MOSI` | Pad `MOSI` de `U6 SX1276` | `3.3 V` Salida | Datos serie Maestro &rarr; `SX1276`. |
| `GPIO 12` | `PIN_LORA_SCK` | Pad `SCK` de `U6 SX1276` | `3.3 V` Salida | Reloj síncrono `FSPI`. |
| `GPIO 13` | `PIN_LORA_MISO` | Pad `MISO` de `U6 SX1276` | `3.3 V` Entrada | Datos serie `SX1276` &rarr; Maestro. |
| `GPIO 14` | `PIN_LORA_RST` | Pad `RESET` de `U6 SX1276` | `3.3 V` Salida | Reinicio físico del transceptor `915 MHz`. |
| `GPIO 9` | `PIN_LORA_DIO0` | Pad `DIO0` de `U6 SX1276` | `3.3 V` Entrada IRQ | Interrupción de hardware `TxDone / RxDone`. |
| `GPIO 21` | `PIN_PM_RX` | `TX` de sensor láser `H8300B / PMS5003` (`3.3 V` TTL) | `3.3 V` `UART2 RX` | Entrada opcional de material particulado `PM2.5 / PM10` (`9600 8N1`). |
| `GPIO 1..6` | `PIN_ADC_*` | Entradas `ADC1` opcionales `0..3.1 V` (`HAS_*` legacy) | `3.3 V` Analógico | Reservados para medición directa (`VBAT`, `ZMPT101B`, `ACS712`) si se activan macros. |
| `GPIO 19, 20` | — | Puerto `USB-OTG / CDC` nativo (`D-`, `D+`) | Diferencial USB | Carga de firmware y Monitor Serial (`115200 baudios`). |
| **`GPIO 26..37`** | **PROHIBIDOS** | **INTERNOS A CÁPSULA `N16R8` — NO CONECTAR** | `1.8 V / 3.3 V` DDR | Bus Octal `OPI PSRAM` (`8 MB`) y `Flash` (`16 MB`) [[4]](#referencias-bibliograficas). |

---

### 5.4.2 Tablas Completas del Puente `TCA9548A (0x70) <-> BSS138 <-> Arduino Nano 5 V (Semilla_Sensor_Nano)`

#### A. Cableado Exacto Pin a Pin a Través de los Dos Dominios de Voltaje (`3.3 V <-> 5.0 V`)

| `ESP32-S3` | `U3 TCA9548A (0x70)` | `Q1/Q2 Módulo BSS138` | `U4 Arduino Nano / Pro Mini 5 V` | Nivel / Regla Crítica de Montaje |
|---|---|---|---|---|
| — (`RAIL +3V3`) | `VIN` (`VCC`) | **`LV`** (Referencia Baja) | — (**¡NUNCA a `5V`!**) | Fija las compuertas `G` de los MOSFETs `BSS138` a **`+3.30 V`**. |
| — (`RAIL +5V0`) | — (**¡NUNCA a `+5V0`!**) | **`HV`** (Referencia Alta) | Pin **`5V`** (`VCC` regulado) | Alimenta el `ATmega328P @ 16 MHz` y pull-ups de `5.00 V` *(no usar pin `VIN` del Nano, pues su regulador pediría `>= 7 V`)*. |
| `GND` | `GND`, **`A0`**, **`A1`**, **`A2`** | `GND` (`LV` y `HV`) | Pin **`GND`** | `A0=A1=A2=GND` clava el multiplexor en `0x70`; tierra común obligatoria. |
| — (`+3V3` vía `10 kΩ`) | `RST` (`/RESET`) | — | — | Evita que el `TCA9548A` se reinicie por ruido RF. |
| `GPIO 15` (`SDA`) | `SDA` (entrada maestra) | *(Si no usas `TCA9548A`: a `LV1`)* | — | Con resistor pull-up `R1 = 4.7 kΩ` hacia `+3V3`. |
| `GPIO 16` (`SCL`) | `SCL` (entrada maestra) | *(Si no usas `TCA9548A`: a `LV2`)* | — | Con resistor pull-up `R2 = 4.7 kΩ` hacia `+3V3`. |
| — | **`SD0`** (Canal 0 `SDA`) | **`LV1`** &rarr; Canal `Q1` &rarr; **`HV1`** | Pin **`A4`** (`PC4 / SDA 5 V`) | Traduce bidireccionalmente datos `3.3 V <-> 5.0 V`. |
| — | **`SC0`** (Canal 0 `SCL`) | **`LV2`** &rarr; Canal `Q2` &rarr; **`HV2`** | Pin **`A5`** (`PC5 / SCL 5 V`) | Traduce reloj y *Clock Stretching* `3.3 V <-> 5.0 V`. |

#### B. Mapa de Pines Locales y Perfiles en 1 Línea de `Semilla_Sensor_Nano.ino`

| Pin `Arduino Nano` | Función en `Semilla_Sensor_Nano.ino` | Perfiles `#define SENSOR_PROFILE` Soportados |
|---|---|---|
| **`A0`** (`PIN_SENSOR_ANALOG`) | Entrada analógica `0.000..5.000 V` (`readAdcOversampled16()`, $16\times$) | `PROFILE_LOOPBACK_TEST` (`SB_AIR_MQ=3`, `mV`), `PROFILE_SOIL_MOISTURE` (`SB_SOIL_OR_TH=1`, `% x100`), `PROFILE_GAS_MQ` (`SB_AIR_MQ=3` + `20 s WARMING_UP`), `PROFILE_WATER_PH` (`SB_WATER_PH=5`), `PROFILE_UV_LIGHT` (`SB_UV_LIGHT=6`), `PROFILE_HALL_VIB` (`SB_VIB_HALL=8`). |
| **`D2`** (`INT0`) | Interrupción externa `FALLING` con `INPUT_PULLUP` (`onDigitalPulseISR()`) | `PROFILE_HALL_VIB`: cuenta impactos sísmicos (`SW-420`) o revoluciones magnéticas Hall sin perder pulsos entre muestreos. |
| **`D4` (`TRIG`) / `D5` (`ECHO`)** | Disparo ultrasónico `10 µs` y medición con timeout `25 ms` + filtro `median3()` | `PROFILE_ULTRASONIC` (`HC-SR04`): distancia en `mm` (`SB_VIB_HALL=8`) o nivel de tanque en `%` (`US_REPORT_AS_TANK_PCT = 1`). |
| **`D6, D7, D8`** | Lectura de jumpers de dirección `I²C` con `INPUT_PULLUP` al arrancar | Todos los perfiles (`0x20..0x27` sin recompilar código). |
| **`D13`** (`LED_BUILTIN`) | `2` destellos de `80 ms` al arrancar + **pulso no-bloqueante de `60 ms`** en cada `onI2CRequest()` | Todos los perfiles: confirma visualmente que el `ESP32-S3` está leyendo tramas válidas del Nano cada ciclo de telemetría (`~6 s`). |

#### C. Tabla Binaria de Jumpers `D8, D7, D6` para Conectar hasta 8 `Arduino Nano` Simultáneos (`0x20..0x27`)

| Jumper `D8` (`+4`) | Jumper `D7` (`+2`) | Jumper `D6` (`+1`) | Dirección Esclava `I²C` | Índice en `g_sbCh[0..7]` (`i2c_plugplay.cpp`) |
|---|---|---|---|---|
| Abierto (`HIGH`) | Abierto (`HIGH`) | Abierto (`HIGH`) | **`0x20`** *(valor por defecto sin cables)* | `g_sbCh[0]` |
| Abierto (`HIGH`) | Abierto (`HIGH`) | Puente a `GND` | **`0x21`** | `g_sbCh[1]` |
| Abierto (`HIGH`) | Puente a `GND` | Abierto (`HIGH`) | **`0x22`** | `g_sbCh[2]` |
| Abierto (`HIGH`) | Puente a `GND` | Puente a `GND` | **`0x23`** | `g_sbCh[3]` |
| Puente a `GND` | Abierto (`HIGH`) | Abierto (`HIGH`) | **`0x24`** | `g_sbCh[4]` |
| Puente a `GND` | Abierto (`HIGH`) | Puente a `GND` | **`0x25`** | `g_sbCh[5]` |
| Puente a `GND` | Puente a `GND` | Abierto (`HIGH`) | **`0x26`** | `g_sbCh[6]` |
| Puente a `GND` | Puente a `GND` | Puente a `GND` | **`0x27`** | `g_sbCh[7]` |

---

### 5.4.3 Lista Consolidada de Materiales (`BOM`) y Criterios de Selección de Componentes Pasivos

En ingeniería electrónica no basta pedir "un capacitor de `100 µF`" o "uno de `100 nF`"; debes especificar **margen de tensión (*voltage derating*)** y **familia dieléctrica**:
- **Regla de *Derating* de Voltaje ($\ge 2\times V_{\text{riel}}$):** Un capacitor electrolítico de `6.3 V` puesto en un riel de `5.0 V` trabaja al `80 %` de su ruptura dieléctrica, envejeciendo prematuramente bajo calor tropical. Seleccionamos **`16 V` o `25 V`** (más de `3×` de margen). En cerámicos `MLCC`, además, el titanato de bario sufre pérdida de capacitancia efectiva bajo polarización DC (*DC-bias derating*), por lo que exigir **`50 V`** garantiza el `100 %` de los `100 nF` a `3.3 V / 5.0 V`.
- **Dieléctrico `X7R` vs `Y5V / Z5U`:** Nunca compres capacitores cerámicos baratos clase `Y5V` o `Z5U` para RF: pierden hasta el **`82 %` de su capacitancia** cuando la caja se calienta al sol (`+55 °C`). El código EIA **`X7R`** garantiza variación máxima de apenas **`±15 %` desde `-55 °C` hasta `+125 °C`**.

| Designador Hoja `IEEE` | Componente / Subensamble | Especificación de Ingeniería Exigida | Cant. | Rol Crítico en el Nodo |
|---|---|---|---|---|
| `BT1` | Celda `Li-Po 1S` *pouch* reutilizada | `3.7 V` nom. (`3.0–4.20 V`), `4000 mAh` (`14.8 Wh`), con `BMS 1S` (`DW01A` + `FS8205A`) | `1` | Almacenamiento primario (`~15.4–16.5 h` continuas). |
| `U1` (+ `J1`, `L1`) | Módulo `Injoinic IP5310` USB-C | Cargador `3.0 A` + *Boost* síncrono `500 kHz` (`L1 = 1.0 µH`, $I_{\text{sat}} \ge 4.5\text{ A}$) + *Power-Path* | `1` | Eleva `3.1–4.2 V` a `+5.00 V` sin fallo de corte `C/10`. |
| `SW1` | Interruptor mecánico `SPST` | Contactos `>= 3 A @ 12 V DC`, baja resistencia de contacto `< 30 mΩ` | `1` | Apaga `+5V0` permitiendo carga USB-C en reposo. |
| `U2` | Regulador lineal `AMS1117-3.3` | Encapsulado `SOT-223` o módulo, `3.30 V ± 1 %`, `800 mA`, `PSRR ~65 dB` | `1` | Aísla y limpia el riel `+3V3` para `SX1276` e `I²C`. |
| `U5` (`U5A`) | `ESP32-S3-WROOM-1 (N16R8)` con SD | Dual-Core `LX7 240 MHz`, `16 MB Flash`, `8 MB OPI PSRAM`, zócalo `J4 MicroSD` (`38/39/40`) | `1` | Procesador maestro `ESP-NOW + AES-256-GCM + BLE + SoftAP`. |
| `J4` (Media) | Tarjeta `MicroSDHC` (`4 GB`–`32 GB`) | Clase 10 industrial, formateada en `FAT32` con `Formatear_SD_ESP32S3.ino` | `1` (en Hub) | Base de datos persistente del nodo `SD Hub`. |
| `U3` | Multiplexor `TI TCA9548A` | `8` canales bidireccionales CMOS (`0x70`), alimentación `3.3 V` | `1` | Aísla capacitancias y resuelve colisiones de dirección `I²C`. |
| `Q1, Q2` (+ `R3..R6`) | Módulo traductor `MOSFET BSS138` | `4` canales `NXP AN97055` (`BSS138` + pull-ups `10 kΩ` a `LV` y `HV`) | `1` | Puente bidireccional seguro `3.3 V <-> 5.0 V`. |
| `U4` | `Arduino Nano` o `Pro Mini 5 V` | `ATmega328P @ 16 MHz`, `5.0 V`, flasheado con `Semilla_Sensor_Nano.ino` | `1` (opc.) | Adquisición `0..5.0 V` (`ADC SAR` $16\times$) &rarr; esclavo `Semilla-Bus`. |
| `U6` + `ANT1` | Módulo `Semtech SX1276 915 MHz` | Banda `ISM 915 MHz`, pads almenados paso **`2.00 mm`** + antena helicoidal `8.2 cm` (`50 Ω`) | `1` | Enlace troncal Sub-GHz `LoRa CSS` (**estrictamente `3.3 V`**). |
| `C1, C3, C5` | Capacitores electrolíticos radiales | **`100 µF`**, **`16 V` o `25 V`**, `105 °C` baja `ESR` | `3` | Reserva local ante escalones de corriente en `+5V0`, `+3V3` y `SX1276`. |
| `C2, C4, C6` | Capacitores cerámicos `MLCC` (`104`) | **`100 nF`** (`0.1 µF`), dieléctrico **`X7R`**, **`50 V`**, soldados `< 1 cm` de `VCC/GND` | `3` | Cortocircuita a tierra transitorios de `1–50 MHz` (`29 mΩ @ 20 MHz`). |
| `R1, R2` | Resistores película metálica | **`4.7 kΩ ± 1 %` o `± 5 %`**, `1/4 W` | `2` | Pull-ups maestros del segmento primario `I²C` (`3.3 V`). |
| `R_RST, R_NSS` | Resistores película metálica | **`10 kΩ ± 5 %`**, `1/4 W` *(si el módulo `TCA9548A` o `SX1276` no los trae en PCB)* | `2` | Asegura `/RESET = HIGH` en `U3` y `NSS = HIGH` en `U6` durante reset. |
| `J2, J3` | Cabezales / borneras modulares | Tiras hembra `2.54 mm` de 4 pines (`+3V3/GND/SDA/SCL`) y bornera tornillo `5 V` | Juego | Conexión *Plug-and-Play* en campo sin soldar sensores. |

---

## 5.5 Protocolo de Laboratorio de Ingeniería: Soldadura, Puesta en Marcha (*Bring-Up*) en 5 Etapas, Prueba `Loopback` y Diagnóstico

En un laboratorio profesional de electrónica **jamás se sueldan todos los subsistemas a la vez para "probar suerte" al encender**: si existiera un puente de soldadura oculto o un regulador invertido, destruirías simultáneamente el `ESP32-S3` y el `SX1276`. Sigue estrictamente este protocolo secuencial.

### 5.5.1 Técnica Metalúrgica de Soldadura y Adaptación del Paso Métrico `2.00 mm` del `SX1276`

1. **Temperatura y aleación:** Utiliza cautín termorregulado a **`320 °C – 340 °C`** con soldadura de alma de resina (`Sn63/Pb37` o `SAC305` de `0.6–0.8 mm`). Calienta simultáneamente pad y terminal durante `1.5 s`, aporta estaño hasta formar un menisco cóncavo brillante (nunca una bola fría opaca) y limpia residuos de flux con alcohol isopropílico al `99 %` (el flux carbonizado entre `SDA` y `SCL` introduce fugas resistivas y capacitivas).
2. **Montaje sin estrés mecánico del `U6 (SX1276 915 MHz)`:** Los medios orificios metalizados (*castellated pads*) del módulo `SX1276` poseen separación métrica de **`2.00 mm`**, incompatible con la cuadrícula imperial de **`2.54 mm` (`0.1 in`)** de placas perforadas estándar. **Nunca dobles ni fuerces espadines rígidos de `2.54 mm`**, pues arrancarás las pistas de cobre del sustrato `FR-4`. En su lugar:
   - **Paso A (Obligatorio antes de cualquier otro cable):** Estaña el pad **`ANT / ANA`** y suelda firmemente la antena helicoidal **`ANT1`** en posición vertical despejada de planos metálicos.
   - **Paso B:** Estaña los 8 pads necesarios (`3V3`, `GND`, `NSS`, `MOSI`, `SCK`, `MISO`, `RESET`, `DIO0`) y tiéndeles puentes cortos (`< 4 cm`) de alambre sólido aislado calibre **`26 AWG` o `28 AWG`** hacia tu placa base, soldando **`C5 (100 µF)` y `C6 (100 nF)` directamente en los puntos de llegada de `3V3` y `GND`** a menos de `1 cm` del módulo.

---

### 5.5.2 Puesta en Marcha (*Bring-Up*) en 5 Etapas Aisladas con Multímetro Digital

Ten a mano tu multímetro digital (`DMM`) para validar continuidad (`Ω` / pitido) y tensión (`20 V DC`) al cierre de cada etapa:

#### Etapa 1 — Auditoría en Frío de la Celda `BT1` y su `BMS 1S`
1. **Sin soldar todavía al `IP5310`**, mide con el multímetro en `20 V DC` las terminales de salida `P+` y `P-` del conjunto `BT1 + BMS 1S`.
2. Debes leer entre **`3.30 V` y `4.20 V` con signo positivo** (punta roja en `P+`, punta negra en `P-`). *No confíes jamás a ciegas en el color del cable de baterías recicladas de tableta: confirma con el signo del multímetro cuál es realmente `+` y `-`, pues invertir `B+` y `B-` en el `IP5310` funde su MOSFET interno en milisegundos.*

#### Etapa 2 — Energización de Potencia en Vacío (`U1 IP5310` + `SW1` + `U2 AMS1117-3.3` + `C1..C4`)
1. Con **`U3, U4, U5 y U6` desconectados**, suelda `BT1` a `B+` y `B-` de `U1`, conecta un cable USB-C a `J1` por 10 segundos y comprueba que los LEDs de carga de `U1` parpadeen normalmente.
2. Suelda `SW1`, `C1/C2`, `U2 (AMS1117-3.3)` y `C3/C4` (verificando dos veces la franja negativa `-` de `C1` y `C3` a `GND` y el orden de pines `1:GND, 2:VOUT, 3:VIN` de `U2`).
3. Desconecta el USB-C, cierra `SW1` (si `U1` está dormido, pulsa su botón `KEY`) y mide respecto a `GND` antes de que transcurran los `32 s` de *auto-standby* en vacío:
   - **`RAIL +5V0`:** debe medir **`4.90 V ≤ V_5V ≤ 5.15 V`**.
   - **`RAIL +3V3`:** debe medir **`3.267 V ≤ V_3V3 ≤ 3.333 V`** (`3.30 V ± 1 %`). **¡ALTO CRÍTICO!** Si lees `> 3.60 V` en `+3V3`, apaga `SW1` de inmediato y corrige `U2` antes de acercar el `SX1276` o el `TCA9548A`.

#### Etapa 3 — Integración del Núcleo `U5 (ESP32-S3 N16R8)`, `SD Hub` y Coexistencia `ESP-NOW + BLE`
1. Con `SW1` abierto, conecta `+5V0` a `VIN/5V` de `U5` y `GND` a la estrella común. Comprueba en escala de continuidad (`Ω`) que **no exista cortocircuito** entre `+5V0` y `GND` (`R > 1 kΩ`) ni entre `+3V3` y `GND`.
2. Flashea `Semilla_v2_ESPNOW.ino` y abre el Monitor Serial a **`115200 baudios`**. Al cerrar `SW1` debes observar:
   - Si insertaste la `MicroSD FAT32` en `J4`: `[SD] MICROSD INTEGRADA (SD_MMC 38/39/40) -> SERVIDOR HUB!` y `SD=SERVIDOR-OK`.
   - Inicialización limpia del bus `I²C`: `[I2C-PnP] Bus listo (SDA=15, SCL=16, 100kHz, timeout=40ms)`.
   - Mide con el multímetro el pin **`GPIO 10` (`PIN_LORA_NSS`)**: debe estar clavado en **`3.30 V` (`HIGH`)**.
   - Abre la App en tu teléfono y verifica que el nodo aparezca por **Bluetooth `BLE`** (`Semilla-XX`) y en la lista Wi-Fi (`Semilla-XX`, canal 6).

#### Etapa 4 — Validación de Dominios Separados en el Puente `I²C` (`U3 TCA9548A` + `Q1/Q2 BSS138`)
1. Apaga `SW1`, conecta `U3 (TCA9548A)` con `R1/R2 = 4.7 kΩ` y el módulo `BSS138` (`LV` a `+3V3`, `HV` a `+5V0`, **sin el Arduino Nano todavía**).
2. Cierra `SW1` y verifica en el Monitor Serial del `ESP32-S3`: `[I2C-PnP] + DETECTADO: Multiplexor TCA9548A @ 0x70`.
3. Con el multímetro respecto a `GND`, mide los pines en reposo del módulo `BSS138`:
   - En `LV`, `LV1` y `LV2`: **`3.28 V – 3.33 V`** (¡jamás `5 V`!).
   - En `HV`, `HV1` y `HV2`: **`4.90 V – 5.15 V`**. *(Esta medición confirma que los MOSFETs `BSS138` están en corte perfecto aislando ambos mundos).*

#### Etapa 5 — Acoplamiento del Radio `U6 (SX1276 915 MHz)` y Auditoría de Corriente Anti-Standby
1. Con `SW1` apagado y **`ANT1` ya soldada**, conecta `U6 (SX1276)` exclusivamente al **`RAIL +3V3`** (más `C5/C6`) y las 6 líneas `GPIO 9..14`.
2. Inserta el multímetro en modo **Amperímetro DC (`escala 2 A` o `400 mA`)** en serie con el interruptor `SW1`, enciende todo el nodo (incluyendo `U4 Arduino Nano`) y verifica dos criterios finales:
   - Corriente estacionaria en `+5V0`: **`~141 mA a 149 mA`** (casi el triple del umbral de `50 mA`), comprobando que tras superar **`2 minutos continuos`** sin USB conectado, `U1 (IP5310)` **permanece encendido de forma indefinida**.

---

### 5.5.3 Prueba de Banco `PROFILE_LOOPBACK_TEST` del `Arduino Nano 5 V` (Verificación Hexadecimal Bit a Bit)

Antes de conectar un sensor químico delicado (como un electrodo de `pH` o un `MQ-135`), valida extremo a extremo el puente `Nano 5 V -> BSS138 -> TCA9548A CH0 -> ESP32-S3 -> App Móvil` usando el perfil por defecto `#define SENSOR_PROFILE PROFILE_LOOPBACK_TEST` de `Semilla_Sensor_Nano/Semilla_Sensor_Nano.ino`:

1. **Graba `Semilla_Sensor_Nano.ino`** en el `Arduino Nano` (`Processor: ATmega328P` o `ATmega328P (Old Bootloader)`). Al arrancar verás **2 destellos rápidos (`80 ms`)** en `LED D13`.
2. **Prueba con 3 tensiones patrón en el pin `A0`** usando un cable puente mientras observas el Monitor Serial del Nano a `115200 baudios`:
   - **Caso 1 (`A0` puenteado a `GND`):** Debe reportar `Loopback A0=0mV (raw=0)`.
   - **Caso 2 (`A0` puenteado al pin `3V3` del propio Nano, `~3.30 V`):** El `ADC SAR` de 10 bits con *oversampling* $16\times$ entrega `raw = 676` ($\frac{676 \times 5000 + 512}{1024} = \mathbf{3301\text{ mV}}$) e imprime en consola:

```text
[Semilla-Bus 0x20] Loopback A0=3301mV (raw=676) | Flags=0x01 (RDY) | Polls ESP32=14 | Trama[8]: 53 03 E5 0C A4 02 01 1E
```

   - **Auditoría manual byte por byte de esa trama real:**
     - `Byte 0 = 0x53`: carácter ASCII `'S'` (`MESH_MAGIC`).
     - `Byte 1 = 0x03`: tipo `SB_AIR_MQ` (perfil loopback mapeado al campo `mq135_raw` en milivoltios).
     - `Bytes 2..3 = E5 0C` (*Little-Endian*): `0x0CE5` en decimal $= 12 \times 256 + 229 = \mathbf{3301\text{ mV}}$ (`val1`).
     - `Bytes 4..5 = A4 02` (*Little-Endian*): `0x02A4` en decimal $= 2 \times 256 + 164 = \mathbf{676}$ (`val2 = raw ADC`).
     - `Byte 6 = 0x01`: bandera `SB_FLAG_READY = 1`.
     - `Byte 7 = 0x1E`: verificación `XOR` bit a bit: $\text{0x53} \oplus \text{0x03} \oplus \text{0xE5} \oplus \text{0x0C} \oplus \text{0xA4} \oplus \text{0x02} \oplus \text{0x01} = \mathbf{\text{0x1E}}$.
   - **Caso 3 (`A0` puenteado a `+5V0`):** Debe reportar `raw = 1023` (`4995 mV`), demostrando excursión lineal completa `0..5 V` sin saturar ni dañar al `ESP32-S3` (cuyos pines `GPIO 15/16` siguen recibiendo `3.30 V` puros gracias al `BSS138`).
3. **Confirmación cruzada en `ESP32-S3` y en `LED D13`:** En el Monitor Serial del `ESP32-S3` aparecerá `[I2C-PnP] + DETECTADO: Semilla-Bus @ 0x20 en CH0` seguido de `[I2C-PnP] Semilla-Bus 0x20 (CH0) OK -> type=3 val1=3301 val2=676 flags=0x01`; cada `6 s` el contador `Polls ESP32` subirá en `+1`, el **`LED D13` del Nano emitirá un destello limpio de `60 ms`** y el valor `3301` aparecerá en vivo en el Dashboard de `Semilla_App`!

---

### 5.5.4 Matriz Exhaustiva de Diagnóstico de Fallas en Laboratorio y Campo

| # | Síntoma Observado | Causa Física / Electrónica Raíz | Prueba de Diagnóstico y Solución Definitiva |
|---|---|---|---|
| **1** | La batería `BT1` cargada marca `0.00 V` entre `P+` y `P-` tras un chispazo accidental | El supervisor `DW01A` del `BMS 1S` disparó protección por cortocircuito (`CS > 150 mV`, `> 3.4 A`) y dejó `OD = 0 V` enclavado. | Elimina el corto externo y conecta el cargador USB-C a `J1` durante `3 s`: la polarización de carga libera el *latch* del `DW01A` y restaura el voltaje normal. |
| **2** | El módulo `U1 (IP5310)` se apaga exactamente a los `32 segundos` | La corriente sobre `+5V0` es `< 45–50 mA` (ej. `ESP32-S3` desconectado o cable `VIN` suelto). | Verifica continuidad desde `SW1` hasta `VIN` del `ESP32-S3`; con el nodo completo encendido (`~149 mA`), `U1` jamás entra en *auto-standby*. |
| **3** | El nodo se reinicia (`Brownout detector was triggered`) justo al transmitir Wi-Fi | Celda `Li-Po` muy envejecida ($R_{\text{int}} > 300\text{ m}\Omega$, alto *voltage sag*), cables `B+/B-` demasiado finos o falta `C1 (100 µF)`. | Suelda `C1 (100 µF)` + `C2 (100 nF)` pegados a `VIN` del `ESP32-S3` y usa cable `>= 22 AWG` corto entre `BT1` y `U1`. |
| **4** | `[SD] Sin MicroSD conectada` o `ESP_ERR_INVALID_RESPONSE` teniendo tarjeta puesta | Tarjeta `> 32 GB` formateada en `exFAT` (no soportado por `FATFS` embebido) o contactos sucios en `J4`. | Abre `Formatear_SD_ESP32S3/Formatear_SD_ESP32S3.ino`, súbelo al `ESP32-S3`, escribe `FORMATEAR` en Serial (`115200`) para crear una tabla `MBR + FAT32` limpia en `GPIO 38/39/40`. |
| **5** | `[I2C-DIAG] ALERTA: SDA o SCL pegado a GND! (SDA=GPIO15:0...)` | Cortocircuito físico a tierra en un conector de sensor, cables `VCC/GND` invertidos en un sensor `I²C` o falta de pull-up. | Desconecta los ramales `J2` uno por uno; apenas liberes el cable en corto, `i2cBusLinesHealthy()` imprimirá `Bus I2C recuperado (SDA=1, SCL=1)` y re-escaneará solo en `<= 10 s`. |
| **6** | `ESP32-S3` ve `TCA9548A @ 0x70`, pero Nano imprime `Polls ESP32=0` y `LED D13` no parpadea | Pin `LV` (`3.3 V`) o `HV` (`5.0 V`) del `BSS138` sin alimentar, `A4/A5` cruzados, o `GND` no compartido con el Nano. | Mide `LV = 3.30 V` y `HV = 5.00 V` en el `BSS138` (si `LV = 0 V`, $V_{GS} \le 0$ y `Q1/Q2` quedan abiertos) y verifica `A4=SDA -> HV1/LV1 -> SD0` y `A5=SCL -> HV2/LV2 -> SC0`. |
| **7** | `[I2C-PnP] WARN Semilla-Bus 0x20: recibidos 0/8 bytes` o `magic=0xFF` | Cable `SDA` intermitente en protoboard o pull-up insuficiente en tramo largo hacia el Nano. | Acorta cables `I²C` a `< 25 cm`, trenza `SDA` con `GND` y `SCL` con `+3V3/+5V0`, y revisa soldaduras en `HV1/HV2`. |
| **8** | `[I2C-PnP] INFO Semilla-Bus 0x20: trama descartada porque READY=0 (flags=0x02)` | `Semilla_Sensor_Nano` está en `PROFILE_GAS_MQ` con `MQ_READY_DURING_WARMUP = 0` durante los primeros `20 s`. | Comportamiento normal de protección térmica del sensor `MQ`: a los `20.0 s` activa `SB_FLAG_READY (0x01)` y comienza a reportar. |
| **9** | Lectura analógica del `Arduino Nano` oscila `±25 mV` aunque el sensor esté quieto | Lazo de tierra (*ground loop*): el calefactor de `150 mA` del `MQ-135` comparte el mismo cable delgado de `GND` que la referencia analógica. | Conecta el `GND` del sensor analógico y el `GND` del `Arduino Nano` directamente al punto estrella de `C1`, separado del retorno de alta corriente. |
| **10** | Humedad relativa del `BME280` marca `0 %` o valores absurdos — o `BMP280` confundido con `BME280` | Muchos módulos baratos vendidos como "`BME280`" traen en realidad un chip **`BMP280`** (`ChipID = 0x58`, sin higrómetro). | Revisa la línea `[I2C-PnP] + DETECTADO:` en Serial: `i2c_plugplay.cpp` lee el registro `0xD0` y distingue automáticamente `0x60 = BME280` vs `0x58 = BMP280` sin inventar humedad falsa. |
| **11** | Dos nodos `Semilla` encendidos cerca no se ven y `g_stats.authFailed` sube en panel Admin | Diferente frase secreta `MESH_NET_PSK`, distinto `MESH_WIFI_CHANNEL` o versión de protocolo distinta en `config.h`. | Unifica `MESH_NET_PSK`, `MESH_WIFI_CHANNEL = 6` y `ENABLE_MESH_CRYPTO = 1` en todos los nodos de la red. |
| **12** | Un `iPhone` no muestra botón Bluetooth Web en Safari estándar | Apple bloquea la API `Web Bluetooth` en el motor WebKit nativo de Safari en iOS. | Conecta el `iPhone` usando la navegador gratuito **Bluefy** (que habilita `BLE GATT` completo) o conéctate sin internet al Wi-Fi local `Semilla-XX` (`http://192.168.4.1`, clave `landivar2026`). |

---

<a id="referencias-bibliograficas"></a>
## 5.6 Bibliografía Técnica Primaria y Fuentes Verificables (`[1]` a `[30]` en Formato `IEEE`)

Todas las leyes físicas, derivaciones matemáticas, hojas de datos de silicio, límites regulatorios de espectro radioeléctrico, estándares criptográficos y decisiones de arquitectura documentadas a lo largo de los **Capítulos 1 al 5** de este Libro Técnico se fundamentan exclusivamente en las siguientes **30 fuentes primarias verificadas**:

1. **[1]** Nordic Semiconductor ASA, *nRF24L01+ Single Chip 2.4 GHz Transceiver Product Specification*, v1.0, Trondheim, Noruega, sep. 2008. Disponible en: https://docs.nordicsemi.com/bundle/nRF24L01P_PS_v1.0/resource/nRF24L01P_PS_v1.0.pdf
2. **[2]** TMRh20 (nRF24 Open Source Community), *RF24Mesh: OSI Network/Mesh Layer for nRF24L01+ Radios — Architecture and Master/DHCP Limitations*, Documentación Oficial. Disponible en: https://nrf24.github.io/RF24Mesh/
3. **[3]** Espressif Systems, *ESP-NOW Wireless Communication Protocol — ESP-IDF Programming Guide (ESP32-S3, Frame Format & Vendor-Specific IE)*, Espressif Systems, Shanghái, China, 2024. Disponible en: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/network/esp_now.html
4. **[4]** Espressif Systems, *ESP32-S3-WROOM-1 & ESP32-S3-WROOM-1U Datasheet (Including N16R8 Octal PSRAM Pin Reservation, PCB Antenna & RF Specifications)*, v1.4, Espressif Systems, 2024. Disponible en: https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf
5. **[5]** IEEE Computer Society, *IEEE Standard for Information Technology—Telecommunications and Information Exchange between Systems - Local and Metropolitan Area Networks—Specific Requirements - Part 11: Wireless LAN Medium Access Control (MAC) and Physical Layer (PHY) Specifications (CSMA/CA DCF, Clause 15/16 DSSS 1 Mbps Barker Sequence & Vendor-Specific Action Frames)*, IEEE Std 802.11-2020, feb. 2021, doi: `10.1109/IEEESTD.2021.9363693`.
6. **[6]** T. S. Rappaport, *Wireless Communications: Principles and Practice*, 2.ª ed., Upper Saddle River, NJ, EE. UU.: Prentice Hall PTR, 2002, caps. 4 y 5 (*Free-Space Propagation, Two-Ray Ground Reflection, Knife-Edge Diffraction, Fresnel Zones, Log-Distance Path Loss & Multipath Rayleigh/Rician Fading*).
7. **[7]** Espressif Systems, *ESP32-S3 Technical Reference Manual (Hardware RNG / TRNG, AES-GCM Accelerator, eFuse Controller, Flash Encryption, Secure Boot v2 & SD/MMC Host Controller)*, v1.5, Espressif Systems, 2024. Disponible en: https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf
8. **[8]** Y.-C. Tseng, S.-Y. Ni, Y.-S. Chen y J.-P. Sheu, "The Broadcast Storm Problem in a Mobile Ad Hoc Network," *Wireless Networks*, vol. 8, n.º 2/3, pp. 153–167, mar. 2002, doi: `10.1023/A:1013763825347`.
9. **[9]** M. Dworkin, *Recommendation for Block Cipher Modes of Operation: Galois/Counter Mode (GCM) and GMAC*, National Institute of Standards and Technology (NIST) Special Publication 800-38D, Gaithersburg, MD, EE. UU., nov. 2007, doi: `10.6028/NIST.SP.800-38D`.
10. **[10]** National Institute of Standards and Technology (NIST), *Secure Hash Standard (SHS — SHA-256)*, Federal Information Processing Standards Publication (FIPS PUB) 180-4, Gaithersburg, MD, EE. UU., ago. 2015, doi: `10.6028/NIST.FIPS.180-4`.
11. **[11]** Injoinic Technology, *IP5310 — 3.1A Charging and Discharging High Integration Mobile Power SOC Datasheet (500 kHz Synchronous Boost, Power-Path Management & Light-Load Auto-Standby)*, v1.21, Shenzhen, China. Disponible en: http://www.injoinic.com/wwwroot/uploads/files/20200221/0405872c2a3f63d280c9eb68029a279a.pdf
12. **[12]** Advanced Monolithic Systems (AMS), *AMS1117 — 1A Low Dropout Voltage Regulator Datasheet*, Sunnyvale, CA, EE. UU. Disponible en: http://www.advanced-monolithic.com/pdf/ds1117.pdf
13. **[13]** Texas Instruments, *TCA9548A Low-Voltage 8-Channel I2C Switch with Reset Datasheet*, Doc. SCPS207G, Dallas, TX, EE. UU., rev. oct. 2019. Disponible en: https://www.ti.com/lit/ds/symlink/tca9548a.pdf
14. **[14]** Semtech Corporation, *SX1276/77/78/79 — 137 MHz to 1020 MHz Low Power Long Range Transceiver Datasheet*, Rev. 7, Doc. DS.SX1276-7-8-9.W.APP, mayo 2020. Disponible en: https://semtech.my.salesforce.com/sfc/p/#E0000000JelG/a/2R0000001Rbr/6EfVZUorrpoKFfvaF_Fkpgp5kzjiNyiAbqcpqh9qSjE
15. **[15]** Microchip Technology Inc., *ATmega48A/PA/88A/PA/168A/PA/328/P — megaAVR Data Sheet (Harvard Architecture PROGMEM, Two-Wire Serial Interface TWI/I2C & 10-Bit SAR ADC)*, Doc. DS40002061B, Chandler, AZ, EE. UU., 2020. Disponible en: https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061B.pdf
16. **[16]** NXP Semiconductors, *I2C-bus Specification and User Manual (Open-Drain Topology, Section 3.1.16 Bus Clear via 9 SCL Pulses & Section 7.1 Pull-Up Sizing Equations)*, Doc. UM10204, Rev. 7.0, oct. 2021. Disponible en: https://www.nxp.com/docs/en/user-guide/UM10204.pdf
17. **[17]** H. Schutte, *Bi-directional Level Shifter for I2C-bus and Other Systems*, Philips Semiconductors Application Note AN97055 (actualizada en NXP AN10441), 1997 / 2007. Disponible en: https://www.nxp.com/docs/en/application-note/AN10441.pdf
18. **[18]** Semiconductor Components Industries, LLC (onsemi), *BSS138 — N-Channel Logic Level Enhancement Mode Field Effect Transistor Datasheet*, Rev. 18, Doc. BSS138/D, jul. 2022. Disponible en: https://www.onsemi.com/pdf/datasheet/bss138-d.pdf
19. **[19]** IEEE Instrumentation and Measurement Society, *IEEE Standard for a Smart Transducer Interface for Sensors and Actuators — Mixed-Mode Communication Protocols and Transducer Electronic Data Sheet (TEDS) Formats*, IEEE Std 1451.4-2004, dic. 2004, doi: `10.1109/IEEESTD.2004.95746`.
20. **[20]** IEEE Standards Board / American National Standards Institute, *IEEE Standard Graphic Symbols for Electrical and Electronics Diagrams (Including Reference Designation Letters)*, IEEE Std 315-1975 (Reaffirmed 1993) / ANSI Y32.2-1975, doi: `10.1109/IEEESTD.1993.93397`.
21. **[21]** H. T. Friis, "A Note on a Simple Transmission Formula," *Proceedings of the IRE*, vol. 34, n.º 5, pp. 254–256, mayo 1946, doi: `10.1109/JRPROC.1946.234568`.
22. **[22]** C. E. Shannon, "A Mathematical Theory of Communication," *The Bell System Technical Journal*, vol. 27, n.º 3, pp. 379–423, jul. 1948, doi: `10.1002/j.1538-7305.1948.tb01338.x` (y Parte II, vol. 27, n.º 4, pp. 623–656, oct. 1948, doi: `10.1002/j.1538-7305.1948.tb00917.x`).
23. **[23]** International Telecommunication Union (ITU-R), *Effects of building materials and structures on radiowave propagation above about 100 MHz*, Recommendation ITU-R P.2040-3, Ginebra, Suiza, ago. 2023. Disponible en: https://www.itu.int/rec/R-REC-P.2040/en
24. **[24]** U.S. Federal Communications Commission (FCC) / Marco ISM Región 2 UIT (Américas y Guatemala), *Code of Federal Regulations, Title 47, Part 15, Section 15.247 — Operation within the bands 902–928 MHz, 2400–2483.5 MHz, and 5725–5850 MHz* (47 CFR § 15.247).
25. **[25]** C. A. Balanis, *Antenna Theory: Analysis and Design*, 4.ª ed., Hoboken, NJ, EE. UU.: John Wiley & Sons, 2016, ISBN `978-1118642061`.
26. **[26]** Bluetooth Special Interest Group (SIG), *Bluetooth Core Specification*, v5.3, Vol. 6, Part B (*Link Layer RF Channels 0..39 & Primary Advertising Channels 37/38/39 at 2402/2426/2480 MHz*) y Vol. 3, Parts F/G (*ATT & GATT*), jul. 2021.
27. **[27]** Semtech Corporation, *LoRa Modulation Basics*, Application Note AN1200.22, Rev. 2, Camarillo, CA, EE. UU., mayo 2015.
28. **[28]** B. Hauke, *Basic Calculation of a Boost Converter's Power Stage*, Texas Instruments Application Report SLVA372D, Dallas, TX, EE. UU., nov. 2009 (rev. ene. 2014). Disponible en: https://www.ti.com/lit/an/slva372d/slva372d.pdf
29. **[29]** Microchip / Atmel Corporation, *AVR121: Enhancing ADC Resolution by Oversampling*, Application Note AN8003 (Doc. 8003A), 2005. Disponible en: https://ww1.microchip.com/downloads/en/AppNotes/doc8003.pdf
30. **[30]** National Institute of Standards and Technology (NIST), *Advanced Encryption Standard (AES)*, Federal Information Processing Standards Publication (FIPS PUB) 197, Gaithersburg, MD, EE. UU., nov. 2001 (actualizado mayo 2023), doi: `10.6028/NIST.FIPS.197-upd1`, y Bosch Sensortec GmbH, *BME280 Combined Humidity and Pressure Sensor Datasheet*, Doc. BST-BME280-DS002-15, Rev. 1.23, ene. 2022.

---

[&larr; Capítulo 4: Electrónica Profunda](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md) · [Volver al Índice Maestro](./README.md)
