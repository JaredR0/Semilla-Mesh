# Capítulo 3 — Disección Completa del Software: C++ Embebido, `FreeRTOS` Dual-Core, Maestro `ESP32-S3`, Esclavo `ATmega328P` y App Móvil

[&larr; Capítulo 2: Criptografía, Memorias y BLE](./Capitulo_02_Criptografia_Seguridad_y_BLE.md) · [Índice](./README.md) · [Siguiente: Capítulo 4 (Electrónica Profunda) &rarr;](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md)

---

## 3.1 Fundamentos Profundos de C++ Embebido y Arquitectura de Memoria (`ESP32-S3` vs `ATmega328P`)

### (a) Intuición Física: ¿Dónde Viven Exactamente tu Código y tus Variables Cuando Encendemos el Nodo?
Cuando programas en una computadora de escritorio con `16 GB` de RAM, rara vez piensas si un texto o un arreglo vive en la pila, en el montículo o en el disco. En un sistema ciberfísico autónomo como `Semilla v3.3`, en cambio, convivimos con **dos microcontroladores radicalmente distintos** comunicados entre sí:
- El **Maestro de Red `ESP32-S3-WROOM-1 (N16R8)`** [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): procesador **Xtensa® Dual-Core LX7 de 32 bits a `240 MHz`** con unidad de punto flotante (`FPU`), caché `MMU`, `512 KB` de `SRAM` interna, `8 MB` de `OPI PSRAM` y `16 MB` de `Flash`.
- El **Coprocesador Esclavo de Sensores `Arduino Nano / Pro Mini` (`ATmega328P`)** [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): microcontrolador **AVR RISC de 8 bits a `16 MHz`** sin `FPU`, con `32 KB` de `Flash` y apenas **`2,048 bytes` (`2 KB`) de `SRAM`** total!

Un solo descuido de memoria —como declarar un arreglo grande dentro de una función o olvidar la macro `F("...")` en el `ATmega328P`— provoca reinicios fantasma que ningún multímetro puede explicar si no dominas el **Mapa de Memoria en Tiempo de Ejecución**.

---

### (b) Mapa de Memoria en Tiempo de Ejecución: `IRAM`, `DRAM` (`.data`, `.bss`, `Stack`, `Heap`) y `DROM / PROGMEM`

```
 ESP32-S3 (32-bit, MMU Unificada)                         ATmega328P (8-bit, Harvard Pura Estricta)
 ┌─────────────────────────────────────────────┐          ┌────────────────────┐   ┌────────────────────┐
 │ FLASH SPI (16 MB) mapeada via Cache MMU     │          │ FLASH (32 KB)      │   │ SRAM (2,048 Bytes!)│
 │  • IROM : Codigo normal C++ (.text)         │          │ Bus Instrucciones  │   │ Bus Datos 8-bit    │
 │  • DROM : Constantes PROGMEM (app_bundle.h) │          │  • Codigo AVR      │   │  • .data / .bss    │
 └─────────────────────┬───────────────────────┘          │  • Cadenas F("..") │   │  • Heap (evitar!)  │
                       │ Bus Interno 240 MHz              │    leidas con LPM  │   │  • Stack (SP ↓)    │
 ┌─────────────────────▼───────────────────────┐          └────────────────────┘   └────────────────────┘
 │ SRAM INTERNA (~512 KB: IRAM + DRAM)         │            ¡Buses fisicamente separados! Sin F("..."),
 │  1. IRAM : Codigo ISR critico (cuando Flash │            GCC copia cada texto literal a los 2 KB SRAM.
 │            esta bloqueada borrando 4 KB!)   │
 │  2. DRAM (.data + .bss) : Globales fijas    │
 │     (g_nodes[16], g_users[48], g_dedup[128])│
 │  3. HEAP Dinamico (↑)   : malloc / String   │
 │  4. STACKS FreeRTOS (↓) : 1 pila privada    │
 │     por tarea (6 KB + 8 KB + 10 KB)         │
 └─────────────────────────────────────────────┘
```

1. **`IRAM` (*Instruction RAM* — Código inmune a bloqueos de Flash):**
   La mayor parte del programa compilado (`.text` en `IROM`) se ejecuta leyendo la `NOR Flash` externa a través de una caché `MMU` de alta velocidad. Sin embargo, como vimos en la Sección 2.5, cuando `LittleFS` o `NVS` borran un sector de `4 KB` en la Flash, el chip Flash queda ocupado durante varios milisegundos y **el controlador suspende temporalmente la caché `MMU`**. Si en ese preciso microsegundo ocurre una interrupción de hardware (temporizador, radio o GPIO) cuya función vive en Flash, el procesador aborta con `Guru Meditation Error: Cache disabled but cached memory region accessed` [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Las rutinas críticas del kernel y drivers de interrupción se colocan en `IRAM` (`SRAM` interna de instrucciones) para ejecutarse a `240 MHz` incluso mientras la Flash está borrando sectores.

2. **`DRAM` Estática (`.data` y `.bss` — Predecibilidad Absoluta en Compilación):**
   - **`.data`:** Variables globales o `static` inicializadas con un valor distinto de cero (ej. `static int16_t g_tzOffset = -360;` en `mesh_net.cpp`, lín. 92).
   - **`.bss` (*Block Started by Symbol*):** Variables globales o `static` puestas a cero al arrancar (`g_nodes[16]`, `g_dedup[128]`, `g_users[48]`). Su gran ventaja en ingeniería embebida es que el enlazador (*linker*) verifica en tiempo de compilación que el `.bss` cabe holgadamente en `SRAM`: **nunca puede fallar a mitad de vuelo**.
   - **Decisión real en `web_ui.cpp` (líneas 571–581):** Al armar `/api/state`, observa cómo declaramos las copias instantáneas:
     ```cpp
     static NodeRecord  nodesSnap[MAX_MESH_NODES];
     static ChatEntry   chatSnap[CHAT_HISTORY];
     static UserAccount usersSnap[MAX_USERS_CACHE];
     ```
     La palabra `static` ubica esos `~11 KB` de estructuras permanentemente en `.bss` en vez de empujarlos sobre la pila de `10,240 B` de `TaskWeb`, **evitando un desbordamiento fatal de pila (*Stack Overflow*)**!

3. **`Stack` (Pila LIFO por Tarea) vs `Heap` (Montículo Dinámico y el Peligro de Fragmentación):**
   - **`Stack`:** Cada tarea `FreeRTOS` recibe un bloque contiguo fijo (`6,144 B` en `TaskSensors`, `8,192 B` en `TaskNetwork`, `10,240 B` en `TaskWeb`). Reservar y liberar variables locales mueve únicamente el registro puntero de pila `SP` (*Stack Pointer*) en **1 instrucción (`4.17 ns`)** y con **fragmentación cero**.
   - **`Heap` y Fragmentación con `String`:** Cuando concatenas repetidamente un objeto `String` de Arduino (`j += ...`) sin avisarle su tamaño final, cada vez que rebasa su capacidad interna solicita un bloque nuevo más grande con `realloc()`, copia todo y deja atrás un "hueco" libre pequeño. Tras horas de operación, el *Heap* puede tener `80 KB` libres en total pero partidos en mil pedazos de `64 B` (*fragmentación externa*), haciendo fallar una reserva contigua de `5 KB`!
   - **Solución aplicada en `Semilla v3.3`:** Antes de construir el JSON de `/api/state` (`web_ui.cpp`, lín. 589) invocamos **`j.reserve(5400);`**, y en `ble_bridge.cpp` (lín. 152) invocamos **`out.reserve(jsonResp.length() + 24);`**. Así se pide **un único bloque contiguo** al inicio de la función y se libera íntegro al retornar, manteniendo `ESP.getFreeHeap()` plano durante semanas.

4. **`DROM / PROGMEM` en `ESP32-S3` vs Macro `F("...")` en la Arquitectura Harvard del `ATmega328P`:**
   - En el **`ESP32-S3`**, al marcar `static const uint8_t APP_BUNDLE_GZ[] PROGMEM` (`app_bundle.h`, lín. 13), la `MMU` mapea esos `30,025 bytes` en el espacio virtual `DROM` (`Flash`), consumiendo **`0 bytes` de `SRAM`**.
   - En el **`ATmega328P` (`Semilla_Sensor_Nano.ino`)**, la CPU tiene **arquitectura Harvard estricta** [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): las instrucciones normales de lectura de datos (`LD`) solo ven direcciones de `SRAM` (`0x0100..0x08FF`), jamás la `Flash`. Por eso, si escribes `Serial.println("Texto largo")`, el compilador `avr-gcc` copia `"Texto largo"` a la `SRAM` antes de entrar a `setup()`. En `Semilla_Sensor_Nano.ino` (líneas 458–639) envolvemos **todas** las cadenas diagnósticas con **`F("...")`**, lo que obliga al compilador a dejarlas exclusivamente en `Flash` y leerlas byte a byte con la instrucción especial `LPM` (*Load Program Memory*). Resultado real medido: **todo el firmware del Nano gasta apenas `405 bytes` (`19 %`) de sus `2,048 bytes` de `SRAM`**!

---

### (c) Punteros, Referencias, `volatile`, Máscaras de Bits, `packed`, *Endianness* y `static_assert`

#### 1. Punteros (`*`) vs Referencias (`&`)
- **Referencia (`Tipo &var`):** Es un alias directo a la dirección de memoria de una variable existente que **no puede ser nulo (`nullptr`)**. En `void i2cPlugPlayRead(TelemetryPayload &out)`, pasamos `36 bytes` pasando internamente solo una dirección de `4 bytes` (`32 bits`), permitiendo que la función rellene `out.temp_c100` sin duplicar la estructura en la pila.
- **Puntero (`uint8_t *ptr`) y Aritmética de Direcciones:** Es una variable que almacena explícitamente una dirección numérica de memoria. Mira cómo `cryptoMeshSeal()` (`crypto_mesh.cpp`, líneas 72–73) rebana el arreglo lineal `outWire[250]` sin copiar buffers intermedios:
  ```cpp
  uint8_t *tagPtr    = outWire + sizeof(MeshHeader) + MESH_CRYPTO_TOKEN_LEN; // outWire + 14 + 4 = outWire + 18
  uint8_t *cipherPtr = tagPtr + MESH_CRYPTO_TAG_LEN;                         // outWire + 18 + 8 = outWire + 26
  ```

#### 2. El Calificador `volatile`: Por Qué el Optimizador `-Os` Rompe Variables de ISR si lo Olvidas
Los compiladores modernos (`xtensa-esp32s3-elf-g++` y `avr-g++`) compilan con optimización agresiva (`-Os` o `-O2`). Supón que en `ble_bridge.cpp` (línea 31) hubiéramos escrito `static bool g_connected = false;` **sin** `volatile`, y tuviéramos un bucle `while (g_connected) { ... }` en `sendChunkedNotify()`:
- El compilador analiza el cuerpo del `while`, ve que ninguna línea dentro del bucle modifica `g_connected`, y decide *"optimizar"*: lee `g_connected` de la `SRAM` **una sola vez** hacia un registro interno de la CPU (`a8`) antes de entrar al ciclo y evalúa `while (a8 != 0)` para siempre!
- Si a mitad del envío el usuario apaga el Bluetooth del teléfono, el callback asíncrono `onDisconnect()` escribe `false` en la dirección de `SRAM` de `g_connected`, pero `TaskWeb` sigue mirando su copia vieja en el registro `a8` y se queda atrapada o crashea!
- Al declarar **`static volatile bool g_connected`**, le ordenas al compilador: *"esta dirección de memoria puede cambiar en cualquier ciclo de reloj fuera del flujo secuencial visible (por una ISR u otro núcleo); **prohibido cachearla en registros**, emite una instrucción física de lectura/escritura a `SRAM` en cada acceso"*. Lo mismo aplica a `g_phyTxOk`/`g_phyTxFail` (`mesh_net.cpp`, lín. 134) y a `g_txFrame[8]`, `g_pollCount`, `g_ledPulsePending` y `g_digPulseCount` en `Semilla_Sensor_Nano.ino` (líneas 135–142).

#### 3. Operaciones de Máscaras de Bits (*Bitwise Algebra*)
Para empaquetar banderas y permisos en **1 solo byte** (`UPERM_*`, `POL_*`, `ACMD_*`, `FLAG_*` en `packet.h`) o fusionar registros de sensores de 12, 16 y 20 bits, el firmware utiliza los 6 operadores lógicos de nivel de silicio:

| Operación en Ingeniería | Operador C++ | Ejemplo Real Extraído del Código de `Semilla v3.3` | Efecto Exacto Bit a Bit |
|---|---:|---|---|
| **Encender bit(s) (*Set*)** | `\|` / `\|=` | `out.sensorFlags \|= FLAG_BME_OK;` (`i2c_plugplay.cpp`, lín. 499) | Fuerza el bit 0 (`0x01`) a `1` dejando intactos los bits `1..7`. |
| **Apagar bit(s) (*Clear*)** | `& ~` / `&= ~` | `perms &= ~UPERM_CHAT_TX;` (`0x04` $\to$ `~0x04 = 0xFB`) | Fuerza a `0` únicamente el bit 2 (deja al estudiante en modo solo lectura). |
| **Consultar bit (*Test*)** | `&` | `if (r[0] & 0x80) return false;` (`i2c_plugplay.cpp`, lín. 681) | Evalúa el bit 7 (`VL` — *Voltage Low* del RTC `PCF8563`). |
| **Invertir / Checksum** | `^` / `^=` | `cs ^= nextFrame[i];` (`Semilla_Sensor_Nano.ino`, lín. 223) | Paridad transversal `XOR` de los 7 bytes de datos de `Semilla-Bus`. |
| **Desplazar Izquierda** | `<<` | `(uint8_t)(1U << ch)` (`tcaSelect()`, lín. 101) | Convierte el número de canal `ch = 0..7` en máscara *one-hot* para el `TCA9548A`. |
| **Desplazar Derecha** | `>>` | `uint8_t rawP = (uint8_t)(u.flags >> 8);` (`mesh_net.cpp`, lín. 642) | Extrae el byte alto de permisos empaquetado dentro de `uint16_t flags`. |

#### 4. `__attribute__((packed))`, `static_assert` y *Endianness* (*Little-Endian* vs *Big-Endian*)
En una CPU de 32 bits, leer un `uint32_t` es más rápido si su dirección en `SRAM` es múltiplo de 4. Por defecto, si defines `struct { uint8_t a; uint32_t b; };`, el compilador inserta silenciosamente **3 bytes fantasma de relleno (*padding*)** entre `a` y `b`, haciendo que la estructura mida `8 bytes` en el `ESP32-S3` pero `5 bytes` en el `ATmega328P` de 8 bits!
- **`__attribute__((packed))`** (`packet.h`, líneas 88–231; `storage.h`, líneas 27–46) prohíbe todo relleno invisible, fijando un diseño binario idéntico entre cualquier compilador y arquitectura.
- **`static_assert(sizeof(MeshHeader) == 14, "...")`** (`packet.h`, lín. 103 y 209–214) verifica matemáticamente durante la compilación que ningún cambio accidental rompa el límite físico de `ESP-NOW`.

Finalmente, cuando una variable ocupa más de 1 byte (ej. `int16_t val1 = 6400 = 0x1900`, equivalente a `64.00 %` de humedad), existen dos convenciones universales para ordenar sus bytes en direcciones crecientes de memoria (*Endianness*):

```
 Valor de 16 bits: 0x1900 (Byte Alto MSB = 0x19, Byte Bajo LSB = 0x00)

 LITTLE-ENDIAN (Nativo en ESP32-S3 Xtensa, ATmega328P AVR, MeshHeader y Semilla-Bus):
   Direccion +0 : [ 0x00 ]  <-- LSB primero: (uint8_t)(u1 & 0xFF)
   Direccion +1 : [ 0x19 ]  <-- MSB despues: (uint8_t)((u1 >> 8) & 0xFF)

 BIG-ENDIAN (Usado en registros I2C internos de MPU6050 0x3B y ADS1115 0x00):
   Direccion +0 : [ 0x19 ]  <-- MSB primero: Wire.read() << 8
   Direccion +1 : [ 0x00 ]  <-- LSB despues: | Wire.read()
```

Observa cómo `Semilla_Sensor_Nano.ino` (líneas 215–216) serializa explícitamente `val1` en *Little-Endian* mediante desplazamientos (`u1 & 0xFF`, `(u1 >> 8) & 0xFF`) y `i2c_plugplay.cpp` (línea 630) lo reconstruye con `(int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8))`, logrando portabilidad independiente de la arquitectura.

---

## 3.2 Ingeniería de Sistemas Operativos en Tiempo Real (`FreeRTOS`) en Doble Núcleo (`Xtensa LX7`)

### (a) y (b) Planificador Apropiativo (*Preemptive Scheduler*), Cambio de Contexto y Reparto Dual-Core

En `ESP-IDF / Arduino-ESP32`, el sistema operativo **`FreeRTOS`** ejecuta un **planificador apropiativo basado en prioridades fijas (*Fixed-Priority Preemptive Scheduler*)** con una interrupción de reloj de sistema (`SysTick`) a $f_{\text{tick}} = 1\text{ kHz}$ ($T_{\text{tick}} = 1\text{ ms}$):

1. **¿Qué ocurre físicamente en un Cambio de Contexto (*Context Switch*)?**
   Cada `1 ms` (o instantáneamente cuando una interrupción despierta a una tarea de mayor prioridad mediante `xQueueSend` / `xSemaphoreGive`), el hardware suspende la instrucción actual, empuja el contador de programa (`PC`), la palabra de estado (`PS`) y los 16 registros de propósito general (`a0..a15`, más registros de punto flotante si usa `FPU`) dentro de la **pila privada (`Stack`)** de la tarea saliente, guarda su puntero `SP` en su bloque de control (`TCB`), carga el `SP` de la tarea de mayor prioridad lista (`Ready`) y restaura sus registros. Todo el cambio ocurre en **menos de `3 microsegundos`**, dando la ilusión perfecta de ejecución simultánea.
2. **Los Estados de una Tarea y el Ahorro de CPU en `Blocked`:**
   ```
                    Despertada por Timer / Cola / Mutex
                  ┌──────────────────────────────────────┐
                  ▼                                      │
             [ READY ] ───► Elegida por Scheduler ───► [ RUNNING ]
                              (Mayor Prioridad)          │
                                                         │ Llama a vTaskDelay(),
                                                         │ xQueueReceive() o xSemaphoreTake()
                                                         ▼
                                                    [ BLOCKED ] (¡Consume 0.0% de CPU!)
   ```
   Cuando `TaskNetwork` termina su trabajo en `< 0.4 ms` y ejecuta `vTaskDelay(pdMS_TO_TICKS(10))`, pasa al estado **`Blocked`**: el planificador **la saca de la lista de ejecución** durante 10 ticks, cediendo el `Core 0` a `TaskWeb` (`Prio 1`) y a la tarea `IDLE0` (que alimenta al *Task Watchdog Timer* y reduce el consumo térmico).

3. **Arquitectura Exacta de Dos Núcleos en `Semilla_v2_ESPNOW.ino` (líneas 143–145):**

| Núcleo Físico | Tarea (`Nombre`) | Prioridad | Stack (`Bytes`) | Cadencia | Responsabilidad Crítica y Justificación de Aislamiento |
|---|---|---:|---:|---:|---|
| **`Core 0` (`PRO_CPU`)** | *Drivers Wi-Fi / BLE (`ESP-IDF`)* | `19..23` | Interno | Eventos RF | Atención DMA de banda base `802.11`, `ESP-NOW` y controlador HCI `Bluedroid`. |
| **`Core 0` (`PRO_CPU`)** | **`TaskNetwork`** (`"network"`) | **`3`** | **`8,192 B`** | `10 ms` | `meshTick()` + `meshPublishTelemetry()`: cifrado/descifrado `AES-256-GCM`, reenvíos multi-hop, `ACKs` QoS y goteo `SD Hub`. Máxima prioridad de usuario. |
| **`Core 0` (`PRO_CPU`)** | **`TaskWeb`** (`"api_ble"`) | **`1`** | **`10,240 B`** | `5 ms` | `webHandle()` (DNS + HTTP `WebServer`) + `bleBridgeHandle()` (`dispatchApi` JSON). Stack amplio de `10 KB` para serialización HTTP/mbedTLS/FS. |
| **`Core 1` (`APP_CPU`)** | **`TaskSensors`** (`"sensors"`) | **`2`** | **`6,144 B`** | `50 ms` | `sensorsPollFast()`, re-escaneo hot-plug `i2cPlugPlayScan()` cada `10 s` y `sensorsRead()` cada `6 s`. **Aislada en `Core 1`:** aunque `AHT20` espere `85 ms`, `ZMPT101B/ACS712` muestreen `200 ms` de onda AC o un cable `I²C` suelto agote su timeout de `40 ms`, **el `Core 0` jamás pierde ni 1 microsegundo de radio ni Bluetooth!** |
| **`Core 1` (`APP_CPU`)** | `loopTask` (`loop()`) | `1` | `8,192 B` | `1000 ms` | Inactiva por diseño (`vTaskDelay(pdMS_TO_TICKS(1000))`). |

---

### (c) y (d) Condiciones de Carrera, Herencia de Prioridad, los Mutexes Reales y las 7 Colas `FIFO`

#### ¿Por qué se Corrompen Datos entre Dos Núcleos (*Race Condition*) y Cómo Funciona la Herencia de Prioridad?
Imagina que `TaskNetwork` (`Core 0`) está actualizando la tabla `g_nodes[3]` justo en el mismo nanosegundo en que `TaskWeb` (`Core 0`, o un hilo en `Core 1`) lee `g_nodes[3]` para enviar `/api/state`: el teléfono recibiría la mitad de la telemetría de un nodo mezclada con el nombre o `RSSI` de otro (*lectura desgarrada*).

Para impedirlo usamos **`Mutexes` (`xSemaphoreCreateMutex()`)**. A diferencia de un semáforo binario simple, un `Mutex` de `FreeRTOS` incorpora **Herencia de Prioridad (*Priority Inheritance*)**: si `TaskWeb` (`Prioridad 1`) toma el candado `muxNet` y a mitad de su copia despierta `TaskNetwork` (`Prioridad 3`) pidiendo `muxNet`, el kernel **eleva instantáneamente a `TaskWeb` a `Prioridad 3`** para que ninguna tarea intermedia de prioridad 2 la interrumpa, termine en microsegundos, libere `muxNet` y devuelva el control a `TaskNetwork` sin *Inversión de Prioridad*!

#### Auditoría de los Mutexes Reales del Firmware `Semilla v3.3`

| Mutex (`SemaphoreHandle_t`) | Módulo Propietario | Timeout Típico | Recursos Críticos Protegidos y Escenario de Colisión Evitado |
|---|---|---:|---|
| **`1. muxNet`** | `mesh_net.cpp` (lín. 80) | `30..150 ms` | Protege `g_cfg`, `g_nodes[16]`, `g_pings[16]`, `g_localTel`, `g_instWin[20]` y `g_stats` entre `TaskNetwork` y los *snapshots* (`meshSnapshotNodes`, `meshGetStats`) llamados desde `TaskWeb`. |
| **`2. muxFS`** | `storage.cpp` (lín. 18) | `50..1500 ms` | Serializa toda operación física sobre **`LittleFS`** y **`SD_MMC` (`FAT32`)**, más la caché `g_users[48]` y punteros `headIdx`/`tailIdx`. Impide que un registro de cuenta `/api/register` en `TaskWeb` choque con un `storageLogCsv()` en `TaskNetwork`. |
| **`3. g_i2cMux`** | `i2c_plugplay.cpp` (lín. 22) | `150..200 ms` | **¡Vital en hardware!** Protege el controlador físico `Wire` (`GPIO 15/16`) **y el canal seleccionado en el multiplexor `TCA9548A (0x70)`**. Sin `g_i2cMux`, mientras `TaskSensors` (`Core 1`) abre `CH1` para leer el `BME280`, un `PKT_TIME_SYNC` o `POST /api/time` ejecutando `i2cRtcSetTime()` desde el `Core 0` conmutaría el `TCA9548A` al canal del `RTC` y lo cerraría con `tcaSelect(-1)` en plena lectura del sensor, corrompiendo la trama `I²C`! |
| *(4. `muxChat` — auxiliar)* | `chat.cpp` (lín. 20) | `50..300 ms` | Protege el buffer circular de mensajes en RAM `hist[36]` y `dedup[64]` entre `chatAdd()`/`chatMarkState()` y `chatSnapshot()`. *(Nota de diseño anti-interbloqueo en `chat.cpp`, lín. 112–125: `chatAdd` libera `muxChat` **antes** de llamar a `storageAppendMessage`, que toma `muxFS`, eliminando por construcción cualquier *Deadlock* AB-BA!).* |

#### Mapa de las 7 Colas `FIFO` *Thread-Safe* (`QueueHandle_t`)
`FreeRTOS` copia por valor los elementos dentro de buffers circulares protegidos con secciones críticas del kernel, desacoplando por completo interrupciones y tareas:

1. **`qRxRaw` (`20 slots` $\times$ `sizeof(RawRxItem) = 254 B`, `mesh_net.cpp`):** El callback Wi-Fi `onRadioRx` empuja la trama cifrada cruda en `< 5 µs` con `timeout = 0` y retorna; `TaskNetwork` la extrae y descifra sin bloquear al driver Wi-Fi.
2. **`qCmd` (`8 slots` $\times$ `sizeof(NetCmd)`, `mesh_net.cpp`):** Puente seguro `TaskWeb` $\to$ `TaskNetwork` para órdenes originadas por el usuario (`CMD_SEND_CHAT`, `CMD_SEND_PING`, `CMD_SEND_ADMIN`, `CMD_SEND_TIME`, `CMD_SEND_USER`, `CMD_SEND_SYNC_REQ`).
3. **`qTx[0]` (`QOS_CRITICAL`, `6 slots`), `qTx[1]` (`QOS_HIGH`, `10 slots`) y `qTx[2]` (`QOS_NORMAL`, `14 slots`):** Las 3 colas de prioridad estricta despachadas en orden `0 -> 1 -> 2` en la etapa 4 de `meshTick()`.
4. **`qTelemetry` (`1 slot` $\times$ `36 B`, `Semilla_v2_ESPNOW.ino`):** Usa **`xQueueOverwrite()`** desde `TaskSensors` (`Core 1`) hacia `TaskNetwork` (`Core 0`), garantizando que la red siempre publique la medición física más fresca sin acumular retraso.
5. **`g_qBleReq` (`6 slots` $\times$ `640 B`, `ble_bridge.cpp`):** Desacopla el callback GATT `SemillaRxCallbacks::onWrite` (hilo `Bluedroid`) de la ejecución de `dispatchApi()` en `TaskWeb`.

---

## 3.3 Disección Completa Archivo por Archivo del Maestro `Semilla_v2_ESPNOW/` (Los 14 Módulos)

### 1. `Semilla_v2_ESPNOW.ino` — Orquestador de Arranque y Tareas
Ejecuta el arranque determinista en `setup()`: inicializa subsistemas de datos (`storageBegin()`, `sensorsBegin()`, `chatBegin()`), resuelve identidad (`meshInitIdentity()`), levanta los tres radios en el **orden estricto de coexistencia** (`webBegin()` $\to$ `meshBegin()` $\to$ `bleBridgeBegin()`), crea `qTelemetry`, ancla las 3 tareas `FreeRTOS` a sus núcleos e imprime cada `STATUS_PERIOD_MS = 8000 ms` la línea de telemetría de salud `[STAT]` en el Monitor Serial (`115200 baudios`).

### 2. `config.h` — Tablero Único de Ingeniería y Pinout Condicional
Centraliza todas las constantes de compilación sin "números mágicos" dispersos: políticas de seguridad (`ENABLE_MESH_CRYPTO = 1`, `LOGIN_MAX_FAILS = 5`, `LOGIN_LOCKOUT_MS = 30000UL`, `ADMIN_MOBILE_ONLY = 1`), parámetros RF (`MESH_WIFI_CHANNEL = 6`, `MESH_MAX_TTL = 4`, `QOS_ACK_TIMEOUT_MS = 450UL`), aislamiento de pines para **`ESP32-S3 (N16R8)`** (`SD_MMC` en `38/39/40`, `FSPI LoRa` en `9..14` con `ENABLE_SD_SPI_FALLBACK = 0`, `I²C` en `15/16`, `ADC1` en `GPIO 1..6`), y coeficientes físicos de sensores (`ZMPT_CAL`, `ACS712_MV_PER_AMP`, `PH_MV_AT_400/686`, `ML8511_*`).

### 3. `packet.h` — Contrato Binario de Red (`Protocolo v3`)
Define `MeshHeader` (`14 bytes` empaquetados), los 10 tipos de paquete (`PKT_BEACON = 1` .. `PKT_SYNC_REQ = 10`), los 3 niveles `QosLevel`, las máscaras de bits de nodo (`POL_*`), de cuenta estudiantil (`UPERM_*`), de administración remota (`ACMD_*`), de hardware `I²C` (`I2C_DEV_*`) y de calidad de sensor (`FLAG_*`), validando con `static_assert` que toda combinación `Header + Payload + Crypto Overhead` respete el MTU de `250 B` de `ESP-NOW`.

### 4. `transport.h` y `transport_espnow.cpp` — Abstracción Hardware de Radio (`HAL`)
`transport.h` define una interfaz pura basada en punteros a función (`TransportRxCallback`, `TransportTxCallback`). `transport_espnow.cpp` implementa el backend `2.4 GHz`:
- Maneja automáticamente las diferencias de firma de callbacks entre `ESP-IDF 4.x`, `5.0+` (extrayendo el `RSSI` real en dBm desde `info->rx_ctrl->rssi`, lín. 31) y `5.5+` (`wifi_tx_info_t`).
- Activa `WIFI_AP_STA` + `WIFI_PS_MIN_MODEM`, fija `WIFI_POWER_19_5dBm`, registra `BROADCAST_MAC` (`FF:FF:FF:FF:FF:FF`) y en `ESP-IDF 5.2+` invoca `esp_now_set_peer_rate_config()` forzando **`WIFI_PHY_MODE_11B` + `WIFI_PHY_RATE_1M_L` (`1 Mbps DSSS` largo alcance)** *exclusivamente* para las tramas de malla, mientras el `SoftAP` sigue sirviendo páginas web a alta velocidad `802.11g/n`!

### 5. `crypto_mesh.h` y `crypto_mesh.cpp` — Motor `AEAD AES-256-GCM`
Encapsula `mbedtls_sha256` y `mbedtls_gcm_crypt_and_tag` acelerados en hardware (analizados a fondo en la Sección 2.3), exponiendo únicamente `cryptoMeshInit()`, `cryptoMeshSeal()` y `cryptoMeshOpen()`.

### 6. `mesh_net.h` y `mesh_net.cpp` — El Núcleo de Enrutamiento, `QoS`, `Site-Survey` y `SD Sync`
Con `1,641 líneas`, es el corazón algorítmico del sistema:
- **Identidad Zero-Config (`meshInitIdentity()`):** Si `NODE_ID == 0` y no hay override en `NVS`, calcula `defaultId = 1 + (g_myMac[5] % 250)` (`1..250`, evitando `0` y `0xFF`) y sortea `g_myBootId` con `esp_random()`. Si detecta un módulo `RTC` en el bus `I²C`, carga la hora Unix real al encender (`i2cRtcGetTime()`).
- **Las 7 Etapas No Bloqueantes de `meshTick()` (líneas 1178–1434):**
  1. *Reinicio diferido (`g_rebootPend`):* espera `600 ms` tras `ACMD_REBOOT` para permitir que el `ACK` y la respuesta HTTP/BLE salgan limpios antes de `ESP.restart()`.
  2. *Drenaje de `qCmd`:* ejecuta comandos originados por la interfaz de usuario.
  3. *Recepción autenticada (`qRxRaw`, hasta `rxGuard <= 8` paquetes/ciclo):* abre con `cryptoMeshOpen()`, actualiza `directRssi` del vecino `lastHopId`, detecta **Passive ACKs** (si escucha a un vecino retransmitir un paquete propio `originId == g_myId`, marca `MSG_IN_MESH` `✓`), filtra duplicados en `g_dedup[128]`, despacha los 10 `PktType` y agenda *Managed Flooding* en `g_fwd[16]`.
  4. *Retransmisión con Jitter inverso al RSSI (`scheduleForward()`, lín. 386–388):* un nodo lejano (`rxRssi < -75 dBm`) espera menos tiempo (`8..22 ms` en crítico, `15..38 ms` en normal) que un nodo pegado al emisor (`20..45 ms` / `38..78 ms`), priorizando a los repetidores que logran mayor avance geográfico y mitigando el *Broadcast Storm Problem* [[8]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
  5. *Motor `QoS` (`g_pending[6]`):* reintenta cada `450 ms + random(20, 90) ms` hasta `4 veces` (`SOS`/`Admin`) o `3 veces` (`Chat/DM`).
  6. *Despachador estricto `qTx[0 -> 1 -> 2]` (`txBudget = 3`):* sella cada trama saliente con `cryptoMeshSeal()` (generando un `msgToken` nuevo incluso en reintentos).
  7. *Tareas periódicas:* `PKT_BEACON` cada `4000 ms`, sonda rápida `Site-Survey` cada `600 ms`, vaciado *Store-and-Forward* cada `300 ms` y **máquina de goteo `g_hubSyncActive`** cada **`160 ms`** (enviando 1 usuario o 1 mensaje por paso para sincronizar nodos recién encendidos sin saturar el canal RF).

#### Algoritmo Exacto y Ejemplo Numérico del `Site-Survey RF` (`meshInstallGetReport()`, líneas 1548–1641)
Cuando el instalador abre la pestaña **`Instalar`**, el nodo emite sondas `PKT_PING` cada `600 ms` (con auto-apagado `INSTALL_IDLE_OFF_MS = 25 s` si cierra la pantalla) y recolecta una ventana deslizante de hasta `INSTALL_WIN_LEN = 20` muestras. Con el promedio de señal $\overline{\text{RSSI}}$ (en dBm), la fluctuación $\text{jitterDb} = \text{RSSI}_{\max} - \text{RSSI}_{\min}$ y la tasa de entrega $\text{pdrPct} = \lfloor 100 \cdot \text{replies} / \text{samples} \rfloor$, calcula el **índice compuesto `score` (`0..100`)** ponderando **$60\%$ potencia RF** (mapeando `[-95 dBm, -50 dBm]` $\to$ `[0, 100]`) y **$40\%$ confiabilidad de paquetes (`PDR`)**:

$$
\text{rssiScore} = \text{constrain}\left(\left\lfloor \frac{(\overline{\text{RSSI}} + 95) \times 100}{45} \right\rfloor, 0, 100\right), \qquad \text{score} = \left\lfloor \frac{60 \cdot \text{rssiScore} + 40 \cdot \text{pdrPct}}{100} \right\rfloor
$$

- **Ejemplo numérico real en campo (Campus URL):** Un estudiante camina con el `Nodo 2` alejándose del `Nodo 1` detrás de dos paredes; recibe `19` respuestas de `20` sondas ($\text{pdrPct} = 95\%$), con $\overline{\text{RSSI}} = -68\text{ dBm}$, $\text{jitterDb} = 6\text{ dB}$ y `anchorHops = 0`:

$$
\text{rssiScore} = \frac{(-68 + 95) \times 100}{45} = \frac{2700}{45} = 60 \implies \text{score} = \frac{60 \times 60 + 40 \times 95}{100} = \frac{3600 + 3800}{100} = 74
$$

  Revisando el árbol de decisión (líneas 1626–1634):
  - `verdict = 0 (SIN ENLACE)`: si `pdrPct < 60` o `avgRssi <= -85 dBm`.
  - `verdict = 1 (LÍMITE / INESTABLE)`: si `pdrPct < 85` o `avgRssi <= -77 dBm` o `jitterDb > 15 dB`.
  - `verdict = 3 (EXCELENTE / MUY CERCA)`: si `pdrPct >= 90` y `avgRssi > -62 dBm` y `anchorHops == 0` *(le indica al instalador que aún puede alejarse más metros para cubrir mayor territorio!)*.
  - `verdict = 2 (ÓPTIMO — PUNTO IDEAL)`: nuestro ejemplo ($\text{PDR}=95\%$, $-68\text{ dBm}$, jitter $6\text{ dB}$) cae exactamente en **`verdict = 2`**, encendiendo el indicador verde de posición ideal y disparando automáticamente `execSendSyncReq()` (línea 1320) para clonar el directorio de usuarios desde el `SD Hub`!

---

### 7. `storage.h` y `storage.cpp` — Motor de Persistencia Triple (`NVS` + `LittleFS` + `SD_MMC Hub`)

Este módulo (`572 líneas`) abstrae por completo el hardware no volátil bajo el candado `muxFS`:
1. **Esquema Clave-Valor en `NVS` (`storageLoadConfig` / `storageSaveConfig`, líneas 530–572):**
   Abre el espacio de nombres `"semilla3"` con `Preferences` (modo solo lectura `true` al cargar, escritura `false` al guardar) almacenando 8 llaves atómicas resistentes a cortes súbitos de energía:
   - `"nid"` (`uint8_t`): ID manual del nodo (`0` = automático desde MAC).
   - `"pol"` (`uint8_t`): máscara `POL_*` (`POL_CHAT_RX | POL_CHAT_TX | POL_RELAY | POL_TELEMETRY | POL_ALWAYS_ON`).
   - `"sStart"` y `"sEnd"` (`uint16_t`): minutos del día (`0..1439`; por defecto `420` = `07:00` a `1140` = `19:00`).
   - `"reqLog"` (`bool`), `"name"` (`String`), `"apass"` (clave Admin) y `"vpass"` (clave Monitor).
2. **Protección Hardware `PIN_LORA_NSS` y Montaje `SD_MMC` 1-Bit (`storageBegin()`, líneas 114–214):**
   Fuerza `GPIO 10 = HIGH` antes de inicializar periféricos para mantener dormido al chip `SX1276 LoRa` en el bus `FSPI`, y monta `SD_MMC.setPins(39, 38, 40)` con `SD_MMC.begin("/sdcard", true, true, SDMMC_FREQ_DEFAULT)` (`mode1bit = true`). Si detecta una tarjeta válida (`CARD_NONE != SD_MMC.cardType()`), promueve automáticamente ese nodo a **`Servidor Hub MicroSD`** (`hasSdHub = 1` en sus `PKT_BEACON`), fusionando `/users.bin` de `LittleFS` con `/semilla/users.bin` de la `MicroSD`.
3. **Gestión de Usuarios con Bit Explícito de Permisos (`UPERM_EXPLICIT_BIT = 0x80`):**
   Al crear o actualizar una cuenta en `storageUpsertUser()` (línea 356), graba `normPerms = (perms & 0x0F) | 0x80`. ¿Por qué existe el bit `0x80`? Porque en versiones anteriores un byte `perms == 0x00` en disco podía significar "registro viejo sin inicializar" (al que debía dársele `UPERM_DEFAULT = 0x0F`), mientras que `0x80` (`1000 0000`) significa explícitamente *"el Administrador le quitó los 4 permisos a este carnet (`0x00`), no le restaures permisos por defecto al reiniciar"*!
4. **Descarga Científica en Flujo Continuo (`storageReadCsvToClient()`, líneas 332–348):**
   Si un investigador descarga meses de telemetría (`/semilla/telemetry.csv` de `50 MB`), cargar el archivo en `SRAM` reventaría el chip en el primer milisegundo. En su lugar, `srv->streamFile(f, "text/csv")` transfiere bloques DMA directos desde `SD_MMC` al socket TCP con uso constante de `SRAM`.

---

### 8. `chat.h` y `chat.cpp` — Máquina de Entrega `QoS` y Patrón Anti-*Deadlock*

Administra la mensajería global y privada (`DM`) con dos mecanismos dignos de estudio en sistemas concurrentes:
1. **Prevención de Interbloqueo (*AB-BA Deadlock Prevention*, `chatAdd()`, líneas 112–126):**
   `chatAdd()` necesita tomar `muxChat` para insertar el mensaje en `hist[0..35]` y luego llamar a `storageAppendMessage(sm)`, la cual toma `muxFS`. Si mantuviera tomado `muxChat` mientras pide `muxFS`, y otra tarea sostuviera `muxFS` pidiendo `muxChat`, ambos núcleos quedarían congelados para siempre (*Deadlock*). Observa cómo se evita por construcción en las líneas 112–115:
   ```cpp
   ChatEntry copyForDisk = e;                   // Copia local rapida en Stack (200 B)
   xSemaphoreGive(muxChat);                     // 1) LIBERA muxChat PRIMERO!
   if (persistToDisk) {
     // ... arma SavedMessage sm desde copyForDisk ...
     storageAppendMessage(sm);                  // 2) Toma muxFS sin sostener ningun otro Mutex!
   }
   ```
2. **Máquina de Estados Finita Monotónica de Confirmación (`chatMarkState()`, líneas 137–150):**
   ```
   Emisor Local: [ MSG_SENDING (1) ] ──(Eco vecino: Passive ACK)──► [ MSG_IN_MESH (2)  ✓  ]
                         │                                                    │
                         └────────(PKT_ACK destino: Explicit ACK)─────────────┴──► [ MSG_DELIVERED (3) ✓✓ ]
                         │
              (4 reintentos agotados SIN Passive ACK ni Explicit ACK)
                         ▼
                 [ MSG_FAILED (4) ✕ ]
   ```
   Las guardas `if (hist[i].state == MSG_DELIVERED) break;` y `if (hist[i].state == MSG_IN_MESH && newState == MSG_FAILED) break;` garantizan que un mensaje que ya fue escuchado y retransmitido por al menos un vecino jamás muestre falso error al estudiante aunque el `PKT_ACK` de retorno sufra una colisión RF.

---

### 9. `sensors.h` y `sensors.cpp` — Cálculo `True-RMS` a `60 Hz` y Parser No Bloqueante `PM2.5`

1. **Matemática Discreta `True-RMS` para Red Eléctrica de `60 Hz` (`measureRmsMv()`, líneas 78–94):**
   Para medir tensión o corriente alterna (`120 Vrms, 60 Hz` en Guatemala) con sensores `ZMPT101B` o `ACS712` acoplados con un offset DC de $\sim V_{DD}/2$ (`1650 mV`), no basta buscar el pico máximo (que falla ante armónicos de fuentes conmutadas); debemos integrar el **Valor Eficaz Verdadero (*True Root-Mean-Square*)** eliminando primero la componente continua $\bar{v}$:

$$
\bar{v} = \frac{1}{N}\sum_{k=0}^{N-1} v_k, \qquad V_{\text{ac,rms}} = \sqrt{\frac{1}{N}\sum_{k=0}^{N-1} \left(v_k - \bar{v}\right)^2}
$$

   - **¿Por qué `AC_SAMPLES = 1200` y `AC_SAMPLE_US = 167 µs` en `config.h`?**
     A $f_{\text{red}} = 60\text{ Hz}$, un ciclo senoidal dura $T_{60} = 1 / 60\text{ Hz} = 16.6667\text{ ms}$. Si muestreas una fracción no entera de ciclos (ej. `25 ms` = `1.5 ciclos`), el promedio $\bar{v}$ queda sesgado y la lectura oscila falsamente (*spectral leakage*). Con $N = 1200$ muestras reguladas por reloj de microsegundos (`while ((micros() - t0) < (i + 1) * 167)`), la ventana total mide:

$$
T_{\text{ventana}} = 1200 \times 167\,\mu\text{s} = 200\,400\,\mu\text{s} \approx 200.0\text{ ms} = 12.02\text{ ciclos completos de } 60\text{ Hz}
$$

     A una frecuencia de muestreo $f_s = 1 / 167\,\mu\text{s} \approx 5\,988\text{ Hz}$ (~`100 muestras por ciclo`, cumpliendo holgadamente el teorema de Nyquist-Shannon hasta el armónico $49.^\circ$!), y usando **`analogReadMilliVolts(pin)`** (que aplica internamente la curva de calibración polinomial quemada de fábrica en los `eFuses` del ADC del `ESP32-S3`), si un motor consume $I_{\text{rms}} = 2.50\text{ A}$ sobre un `ACS712` con sensibilidad escalada `ACS712_MV_PER_AMP = 123.3 mV/A`, el algoritmo mide $V_{\text{ac,rms}} = 308.25\text{ mV}$, supera el piso de ruido `ACS712_NOISE_FLOOR = 8.0 mV` y reporta `irms_x100 = 250` (`2.50 A`).
2. **Máquina de Estados UART No Bloqueante para Láser de Partículas `H8300B / PMS5003` (`sensorsPollFast()`, lín. 98–118):**
   Llamada cada `50 ms` en `TaskSensors`, drena el buffer `HardwareSerial(2)` (`GPIO 21`, `9600 8N1`) buscando la firma mágica Big-Endian `0x42, 0x4D` (`'B', 'M'`), acumula los `32 bytes` sin bloquear con `delay()`, verifica la suma de comprobación de 16 bits $\sum_{i=0}^{29} \text{pmBuf}[i] == (\text{pmBuf}[30] \ll 8) \mid \text{pmBuf}[31]$ y extrae `PM2.5` y `PM10` en $\mu\text{g/m}^3$.

---

### 10. `i2c_plugplay.h` e `i2c_plugplay.cpp` (Actualizado v3.3) — Ingeniería Resiliente de Bus `I²C`

Activo por defecto (`ENABLE_I2C_PLUGPLAY = 1`), este módulo convierte al nodo en una estación *hot-plug* industrial capaz de operar con `0` sensores conectados sin un solo bloqueo ni mensaje basura en Serial, y detectar en `< 10 s` cualquier sensor o `Arduino Nano` conectado en caliente:

1. **Recuperación Física de Bus Atascado (*9-Clock Bus Clear*) y Timeout de Hardware (`i2cPlugPlayBegin()`, lín. 340–364):**
   Según la especificación oficial **`NXP UM10204` (Sección 3.1.16)** [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), si el `ESP32-S3` se reinicia justo mientras un sensor esclavo estaba enviando un bit `'0'` en `SDA`, el esclavo queda esperando pulsos de reloj y retiene `SDA = LOW` indefinidamente (*bus lockup*). Antes de llamar a `Wire.begin(15, 16)`, nuestro código activa `INPUT_PULLUP`, verifica si `SDA == LOW && SCL == HIGH` e inyecta hasta **9 pulsos manuales de `SCL` a `~83 kHz`** (`6 µs LOW / 6 µs INPUT_PULLUP`) hasta que el esclavo suelta `SDA = HIGH`, fijando además **`Wire.setTimeOut(40)`** (`40 ms`) para que un cable arrancado en campo jamás congele `TaskSensors`!
2. **Conmutación Transparente `TCA9548A (0x70)` y Desambiguación en `0x68` (`scanSingleBus()`):**
   Si `i2cProbe(0x70)` responde `ACK`, `i2cPlugPlayScan()` barre los 8 canales aislados `CH0..CH7` escribiendo la máscara `1U << ch` en el `TCA9548A` [[13]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) y al terminar cierra todos los interruptores (`tcaSelect(-1)` $\to$ `0x00`) para minimizar capacitancia parásita. Si no hay multiplexor, escanea el bus directo (`ch = -1`). Además, como tanto el acelerómetro **`MPU-6050`** como el reloj **`RTC DS3231`** comparten la dirección **`0x68`**, `scanSingleBus()` (líneas 300–310) lee primero el registro `WHO_AM_I (0x75)`: solo si devuelve `0x68/0x70/0x71/0x73` lo clasifica como IMU (`MPU6050/6500/9250`); de lo contrario lo registra limpiamente como `RTC DS3231`!
3. **El Escollo Clásico del Datasheet Bosch `BME280`: Extensión de Signo de 12 Bits en `dig_H4` y `dig_H5`:**
   En el sensor **`BME280`** [[30]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), Bosch empaquetó dos coeficientes de calibración de humedad **con signo de 12 bits en complemento a dos** (`dig_H4` y `dig_H5`) compartiendo los dos nibbles del registro intermedio `0xE5` (`h[4]`):
   - `dig_H4[11:4]` vive en `0xE4` (`h[3]`) y `dig_H4[3:0]` en `h[4] & 0x0F`.
   - `dig_H5[11:4]` vive en `0xE6` (`h[5]`) y `dig_H5[3:0]` en `h[4] >> 4`.
   Si un programador escribe ingenuamente `(h[3] << 4) | (h[4] & 0x0F)` usando enteros sin signo, un coeficiente negativo de fábrica como `-20` (`h[3] = 0xFE`, `h[4] & 0x0F = 0x0C`) se convierte en `+4076` (`0x0FEC`) en vez de `-20` (`0xFFEC`), ¡destruyendo por completo el cálculo de humedad relativa! Observa la conversión exacta en `bmeLoadCalibration()` (`i2c_plugplay.cpp`, líneas 168–169):
   ```cpp
   cal.H4 = (int16_t)(((uint16_t)(int16_t)(int8_t)h[3] << 4) | (h[4] & 0x0F));
   cal.H5 = (int16_t)(((uint16_t)(int16_t)(int8_t)h[5] << 4) | (h[4] >> 4));
   ```
   - **Traza bit a bit para `h[3] = 0xFE`, `h[4] = 0x3C`, `h[5] = 0xFD`:**
     `(int8_t)0xFE` es `-2`; al promoverlo a `(int16_t)` extiende el bit de signo a 16 bits (`0xFFFE`); al pasarlo a `(uint16_t)` (evitando comportamiento indefinido en C++ al desplazar negativos) y hacer `<< 4` produce `0xFFE0`; al unirlo con `0x3C & 0x0F = 0x0C` da `0xFFEC`, que como `int16_t` vale exactamente **`-20`**! Análogamente, `cal.H5` da `0xFFD0 | 0x03 = 0xFFD3 = -45`. Luego `bmeReadForced()` aplica el polinomio entero oficial de punto fijo Q24.8 / 64 bits de Bosch sin divisiones flotantes lentas.
4. **Reportes Diferenciales `+ DETECTADO / - PERDIDO` y Parser `Semilla-Bus`:**
   `i2cPlugPlayScan()` compara el estado previo canal por canal y solo imprime en Serial cuando un dispositivo aparece o desaparece físicamente. Al interrogar esclavos `Semilla-Bus` (`0x20..0x27`, líneas 583–656), exige las 4 condiciones de integridad (`8 bytes` recibidos, `buf[0] == 0x53 'S'`, checksum `XOR` exacto y bit `READY` activo en `buf[6]`), limitando advertencias repetidas con `shouldLogSbErr()` para mantener un Monitor Serial limpio.

### 11. `ble_bridge.h` y `ble_bridge.cpp` — Puente RPC Asíncrono `BLE GATT`
Implementa el patrón productor-consumidor entre el stack `Bluedroid` y `TaskWeb`:
- `SemillaRxCallbacks::onWrite()` (líneas 52–74) usa `pChar->getData()` y `pChar->getLength()` (100 % compatible tanto con `arduino-esp32 v2.x` donde `getValue()` devolvía `std::string` como con `v3.x` donde devuelve `Arduino String`!), filtra `\r`, acumula bytes en `g_rxAccum` con protección contra desbordamiento (`< BLE_MAX_REQ_LEN - 2 = 638 B`) y al detectar `\n` empuja un `BleReqItem` a `g_qBleReq` con `timeout = 0`.
- `bleBridgeHandle()` (líneas 125–163) extrae la petición en `TaskWeb`, separa los 4 campos delimitados por `|` (`reqId`, `path`, `tok`, `body`), invoca `g_handler` (`webBleRpcDispatch`), formatea `RES|<reqId>|<code>|<json>\n` con `.reserve()` y la transmite en trozos de `180 B` mediante `sendChunkedNotify()`.

---

### 12. `web_ui.h`, `web_ui.cpp` y 13. `app_bundle.h` — API REST Unificada, Sesiones, UTF-8 y `OTA`

Con `1,059 líneas`, `web_ui.cpp` centraliza toda la lógica de aplicación en `dispatchApi()`, de modo que los **17 endpoints** se comportan de manera idéntica por `HTTP Wi-Fi` (`192.168.4.1`) y por `Bluetooth BLE`:

| Endpoint (`path`) | Rol Mínimo | Parámetros (`form-urlencoded`) | Acción Interna en el `ESP32-S3` |
|---|---|---|---|
| `GET /api/info` | Público | — | Devuelve ID, nombre, canal RF, `hasSd`, `sdHubId`, `requireLogin` y flags móviles. |
| `POST /api/register` | Público | `carnet`, `name`, `p` | Valida carnet (`4..7` dígitos) y nombre UTF-8, calcula `FNV-1a`, guarda en SD/FS, emite `PKT_USER_SYNC` a toda la malla y abre sesión `ROLE_USER`. |
| `POST /api/login` | Público | `u`, `p`, `name` (opc.) | Aplica *rate-limit* (`5 fallos -> 30 s HTTP 429`); autentica `Admin`, `usuario` o `carnet`. |
| `POST /api/logout` | Sesión | Token | Invalida inmediatamente el `SessionSlot` en `g_sessions[8]`. |
| `POST /api/sync` | Público | — | Encola `CMD_SEND_SYNC_REQ` (`PKT_SYNC_REQ`) hacia el `SD Hub`. |
| `POST /api/install/start` \| `stop` | Público | — | Activa/detiene la sonda `Site-Survey` de `600 ms` y solicita sincronización inicial. |
| `GET /api/install` | Público | — | Renueva *watchdog* `meshInstallTouch()` y devuelve `score`, `verdict 0..3` e histograma RSSI. |
| `GET /api/state` | `VIEWER`+ | Token | Revalida cuenta y `UPERM_*` en vivo; serializa nodos, telemetría, QoS, `sdHub`, pings y chat filtrado por privacidad `DM`. |
| `POST /api/msg` | `USER`+ | `t`, `to`, `sos` | Verifica `POL_CHAT_TX` del nodo y `UPERM_CHAT_TX / GEN / DM` del carnet; encola `PKT_CHAT`. |
| `POST /api/ping` | `VIEWER`+ | — | Dispara `PKT_PING` broadcast multi-salto y limpia `g_pings[]`. |
| `POST /api/time` | `VIEWER`+ | `epoch`, `tz` | Ajusta `settimeofday()`, actualiza `RTC I²C` (`DS3231`/`PCF8563`) y difunde `PKT_TIME_SYNC`. |
| `POST /api/admin/node` | **`ADMIN`** | `targetId`, `newId`, `name`, `policy`, `schedStart/End`, `reboot` | Aplica cambios localmente o envía `PKT_ADMIN_CMD` (`QOS_CRITICAL` + `MESH_ADMIN_SECRET`) a cualquier nodo remoto o `0xFF` (todos). |
| `POST /api/admin/auth` | **`ADMIN`** | `adminPass`, `viewerPass`, `requireLogin` | Actualiza credenciales de acceso y las persiste en `NVS ("semilla3")`. |
| `POST /api/admin/user` | **`ADMIN`** | `carnet`, `perms` o `delete=1` | Modifica en caliente permisos `UPERM_*` o borra cuenta, revoca sesiones activas y propaga `PKT_USER_SYNC` (`active=0` o nuevos permisos) a toda la malla. |
| `GET /api/csv` \| `POST /api/admin/ota` | `VIEWER` / **`ADMIN`** | *(HTTP directo)* | *Streaming* de `/semilla/telemetry.csv` y actualización de firmware `.bin` en 3 fases. |

Tres detalles internos clave de `web_ui.cpp` merecen resaltarse:
1. **Validador `UTF-8` Multibyte en `isValidLettersName()` (líneas 50–69):** En codificación `UTF-8`, las letras hispanas con tilde y la eñe (`á, é, í, ó, ú, ñ, Á, É, Í, Ó, Ú, Ñ, ü, Ü`, bloque Unicode `U+00C0..U+00FF`) ocupan **2 bytes**: el byte líder **`0xC3`** seguido de un byte de continuación **`0x80..0xBF`**. El validador reconoce exactamente esa secuencia de 2 bytes, aceptando nombres reales en español (`"María José"`, `"Iñaki"`) mientras rechaza dígitos, etiquetas `<script>` o caracteres de control.
2. **Privacidad `DM` y Revocación en Servidor (líneas 542–554 y 738–748):** En cada `GET /api/state`, `storageFindUser()` revalida que el carnet siga existiendo y lee sus bits `UPERM_*` frescos. Al serializar `chat[]`, si `c.toCarnet[0] != '\0'` (es un `DM` privado), el código C++ descarta el mensaje a menos que `myCarnet` coincida con `fromCarnet` o `toCarnet`: ningún estudiante puede interceptar `DMs` ajenos inspeccionando el JSON en el navegador.
3. **Portal Cautivo DNS (`puerto 53`) y `OTA` en 3 Fases (`handleOtaUpload()`):** `dnsServer.start(53, "*", WiFi.softAPIP())` junto con las rutas `/hotspot-detect.html` (iOS), `/generate_204` (Android) y `/fwlink` (Windows) abren automáticamente la interfaz al conectarse al Wi-Fi `Semilla-X`, mientras `handleOtaUpload()` valida sesión `ROLE_ADMIN` + `cfg.adminPass` en `UPLOAD_FILE_START`, vuelca fragmentos TCP directo a la partición `app1` en `UPLOAD_FILE_WRITE` y verifica integridad en `UPLOAD_FILE_END`.

---

## 3.4 Disección Completa del Firmware Esclavo `Semilla_Sensor_Nano/Semilla_Sensor_Nano.ino` (`ATmega328P 5 V`)

### (a) Propósito Electrónico y Arquitectónico del Coprocesador `5 V`
Muchos sensores clásicos de instrumentación agrícola, ambiental y ultrasónica (`HC-SR04`, sondas analógicas `PH4502C`, calefactores de óxido metálico `MQ-135 / MQ-2`, sensores Hall ratiométricos `49E`) exigen alimentación y excursión analógica de **`0 a 5.0 V`**. Conectar una señal de `5.0 V` a un pin del `ESP32-S3` (cuyo máximo absoluto en hoja de datos es $V_{DD} + 0.3\text{ V} = 3.6\text{ V}$ [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)) destruiría la etapa de entrada CMOS.

El firmware **`Semilla_Sensor_Nano.ino`** (`663 líneas`, compilando en apenas **`5,972 B` (`19 %` de Flash)** y **`405 B` (`19 %` de SRAM)** sobre `Arduino Nano / Pro Mini 5 V`) transforma al `ATmega328P` en un **transductor inteligente autodescriptivo inspirado en `IEEE Std 1451.4 TEDS`** [[19]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), enlazado al canal `CH0` del `TCA9548A` mediante el desplazador de nivel bidireccional MOSFET `BSS138` [[17]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[18]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

---

### (b) y (c) Análisis Línea por Línea de los 6 Subsistemas Internos del Esclavo `Semilla-Bus`

#### 1. Autodetección de Dirección `I²C` (`0x20..0x27`) por Jumpers Físicos (`detectSlaveAddress()`, lín. 187–204)
Para poder conectar hasta **8 Arduino Nano simultáneos** sin recompilar código diferente para cada uno, `detectSlaveAddress()` activa las resistencias `pull-up` internas ($\sim 20\text{–}50\text{ k}\Omega$ a `5 V`) en `D6` (peso $+1$), `D7` (peso $+2$) y `D8` (peso $+4$). Un pin abierto lee `HIGH` (`+0`); un jumper hacia `GND` lee `LOW` y activa su bit correspondiente:

| Jumper `D8` (`+4`) | Jumper `D7` (`+2`) | Jumper `D6` (`+1`) | Offset Binario | Dirección `I²C` Resultante | Uso Sugerido en Nodo Modular |
|:---:|:---:|:---:|:---:|:---:|---|
| Abierto (`1`) | Abierto (`1`) | Abierto (`1`) | `+0` (`000`) | **`0x20`** *(Por defecto)* | Nano #1: Sonda principal (`A0` / Loopback / Suelo) |
| Abierto (`1`) | Abierto (`1`) | **A `GND` (`0`)** | `+1` (`001`) | **`0x21`** | Nano #2: Calidad de agua (`PROFILE_WATER_PH`) |
| Abierto (`1`) | **A `GND` (`0`)** | Abierto (`1`) | `+2` (`010`) | **`0x22`** | Nano #3: Gases `MQ-135 / MQ-2` (`PROFILE_GAS_MQ`) |
| Abierto (`1`) | **A `GND` (`0`)** | **A `GND` (`0`)** | `+3` (`011`) | **`0x23`** | Nano #4: Radiación UV (`PROFILE_UV_LIGHT`) |
| **A `GND` (`0`)** | Abierto (`1`) | Abierto (`1`) | `+4` (`100`) | **`0x24`** | Nano #5: Nivel ultrasónico (`PROFILE_ULTRASONIC`) |
| **A `GND` (`0`)** | `...` | `...` | `+5..+7` | **`0x25 .. 0x27`** | Nanos #6..#8: Vibración Hall (`PROFILE_HALL_VIB`) o expansión |

#### 2. Física del `SAR ADC` de 10 Bits y Matemática del Sobremuestreo `16x` (`readAdcOversampled16()`, lín. 168–178)
```cpp
static uint16_t readAdcOversampled16(uint8_t pin) {
  (void)analogRead(pin);                     // 1) Descarte tras conmutar MUX (carga C_S/H = 14 pF)
  delayMicroseconds(100);
  uint32_t acc = 0;
  for (uint8_t i = 0; i < 16; i++) {         // 2) Acumulacion de M = 16 muestras independientes
    acc += (uint16_t)analogRead(pin);
    delayMicroseconds(100);
  }
  return (uint16_t)((acc + 8UL) >> 4);       // 3) Diezmado con redondeo entero (+0.5 LSB = +8/16)
}
```
Dos leyes físicas justifican cada línea de esta función:
1. **Tiempo de establecimiento del capacitor `Sample-and-Hold` (`14 pF`):** El datasheet del `ATmega328P` (Sección 24.6.1) [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) especifica que la entrada del conversor `SAR` conecta la fuente analógica a un capacitor interno $C_{\text{S/H}} = 14\text{ pF}$. Con sondas de alta impedancia (como electrodos de pH o divisores resistivos $> 10\text{ k}\Omega$), la primera conversión tras seleccionar el canal retiene carga residual previa; descartarla con `(void)analogRead(pin)` más `100 µs` garantiza equilibrio electrostático completo.
2. **Ganancia de Procesamiento por *Oversampling* (`Microchip AN8003 / AVR121` [[29]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)):** En presencia de ruido térmico gaussiano no correlacionado ($\sigma_n \ge 0.5\text{ LSB}$, presente de forma natural en el riel de `5 V`), al promediar $M = 16 = 4^2$ muestras la potencia de señal coherente crece con $M^2$ mientras la varianza del ruido crece solo con $M$, reduciendo la desviación estándar del ruido por $\sqrt{16} = 4$ (equivalente a **$w = \log_4(16) = +2\text{ bits}$ extra de resolución efectiva de ruido**, $\Delta\text{SNR} = 10\log_{10}(16) = +12.04\text{ dB}$). Finalmente, sumar `8UL` antes de desplazar `>> 4` implementa redondeo simétrico exacto:

$$
\left\lfloor \frac{\text{acc} + 8}{16} \right\rfloor = \left\lfloor \frac{\text{acc}}{16} + 0.5 \right\rfloor = \text{round}\left(\frac{\text{acc}}{16}\right)
$$

   Y `adcRawToMv()` convierte la cuenta (`0..1023`, resolución $5000\text{ mV} / 1024 = 4.8828\text{ mV/LSB}$) con redondeo idéntico `+ 512UL` dividido entre `1024UL`.

#### 3. ¿Por Qué una CPU AVR de `8 Bits` Exige `noInterrupts() / interrupts()` para Copiar `8 Bytes`?
En `publishSemillaFrame()` (`Semilla_Sensor_Nano.ino`, líneas 228–232):
```cpp
noInterrupts();                              // Instruccion AVR: CLI (deshabilita bit I en SREG)
for (uint8_t i = 0; i < SB_FRAME_LEN; i++) {
  g_txFrame[i] = nextFrame[i];
}
interrupts();                                // Instruccion AVR: SEI (re-habilita interrupciones)
```
En una arquitectura de **8 bits**, el bus interno de datos mide exactamente `1 byte`. Actualizar los `8 bytes` de `g_txFrame[]` requiere 8 instrucciones `ST` separadas. Si **no** usáramos `noInterrupts()` y la interrupción hardware **`TWI_vect` (`onI2CRequest`)** saltara justo después de escribir `g_txFrame[3]`:
- `onI2CRequest()` enviaría al `ESP32-S3` los bytes `[0..3]` de la medición **nueva** pegados con los bytes `[4..7]` (incluyendo el checksum `XOR`) de la medición **vieja** (*Data Tearing*)!
- `i2c_plugplay.cpp` detectaría `x != buf[7]` y descartaría la trama como corrupta!
Al preparar primero toda la trama y su `XOR` fuera de la sección crítica en `nextFrame[8]` y deshabilitar interrupciones **únicamente durante la copia de 8 bytes** (`< 4 microsegundos` a `16 MHz`), `onI2CRequest()` jamás observa una trama a medio escribir.

#### 4. Respuesta Determinista en Microsegundos en `onI2CRequest()` (Líneas 242–250)
Cuando el `ESP32-S3` ejecuta `Wire.requestFrom(0x20, 8)`, el periférico TWI del `ATmega328P` retiene `SCL = LOW` (*clock stretching*) hasta que `onI2CRequest()` termina. Si dentro de `onI2CRequest()` llamáramos a `readAdcOversampled16()` (`~3.6 ms`) o `pulseIn()` del ultrasónico (`hasta 25 ms`), secuestraríamos el bus `I²C` completo y arriesgaríamos disparar el timeout de `40 ms` del maestro. Gracias al **doble buffer `g_txFrame[8]`** actualizado en segundo plano cada `100 ms` por `loop()`, `onI2CRequest()` copia los 8 bytes pre-calculados a `Wire.write(snap, 8)`, incrementa `g_pollCount++`, levanta la bandera `g_ledPulsePending = true` y retorna en **menos de `12 microsegundos`**!

#### 5. Los 7 Perfiles Seleccionables en 1 Línea y Ejemplo Numérico de Trama `Semilla-Bus`

Cambiando únicamente `#define SENSOR_PROFILE ...` (línea 41), el mismo sketch cubre 7 instrumentaciones físicas:

| `#` | Constante `SENSOR_PROFILE` | Código `sensorType` | Variable `val1` (`bytes 2..3`) | Variable `val2` (`bytes 4..5`) | Procesamiento Físico y Regla de Integración con `ESP32-S3` |
|---:|---|---:|---|---|---|
| `1` | `PROFILE_SOIL_MOISTURE` | `SB_SOIL_OR_TH (1)` | `hum_x100` (`0..10000`) | **`0`** *(intencional!)* | Interpolación lineal inversa entre `SOIL_RAW_DRY (850)` y `SOIL_RAW_WET (350)`. **Enviar `val2 = 0` impide sobrescribir `temp_c100`** del `BME280`/`AHT20` en `i2c_plugplay.cpp` (lín. 644: `if (s2 != 0)`). |
| `2` | `PROFILE_GAS_MQ` | `SB_AIR_MQ (3)` | `mq_mv` (`0..5000 mV`) | `rawAdc` (`0..1023`) | Temporizador no bloqueante de calefactor `MQ_WARMUP_MS = 20 s` (`SB_FLAG_WARMING_UP = 0x02`) + umbral `2500 mV`. |
| `3` | `PROFILE_WATER_PH` | `SB_WATER_PH (5)` | `ph_x100` (`0..1400`) | `mv` (`0..5000`) | Recta Nernstiana de 2 puntos ($4.00$ a `2030 mV`, $6.86$ a `1500 mV`); alerta fuera de `[6.00, 8.50]`. |
| `4` | `PROFILE_UV_LIGHT` | `SB_UV_LIGHT (6)` | `uv_x100` ($\text{mW/cm}^2 \times 100$) | `mv` (`0..5000`) | $(V_{\text{mV}} - 1000) / 150$; alerta para radiación $\ge 8.00\text{ mW/cm}^2$. |
| `5` | `PROFILE_HALL_VIB` | `SB_VIB_HALL (8)` | `totalMg` (`0..32767`) | `pulses` en `D2` | Fusión híbrida: desviación analógica `|mv - 2500|` en `A0` + contador de interrupción externa `INT0` (`FALLING`) en `D2`. |
| `6` | `PROFILE_ULTRASONIC` | `SB_VIB_HALL (8)` *(o `1`)* | `filteredMm` (o `% tanque`) | `dCm` (o `0`) | Pulso `10 µs` en `D4`, `pulseIn` acotado a `25 ms` en `D5`, conversión $d_{[\text{mm}]} = \lfloor t_{[\mu\text{s}]} \cdot 343 / 2000 \rfloor$ y **filtro de mediana de 3 muestras (`median3`)** que elimina rebotes acústicos espurios. |
| `7` | `PROFILE_LOOPBACK_TEST` | `SB_AIR_MQ (3)` | `mv` (`0..5000 mV`) | `rawAdc` (`0..1023`) | Perfil activo de fábrica para verificación inmediata de banco en `A0` (`GND = 0 mV`, `3.3V = 3300 mV`, `5V = 5000 mV`). |

- **Ejemplo Numérico Resuelto de Trama `Semilla-Bus` de 8 Bytes:**
  Con `PROFILE_SOIL_MOISTURE`, la sonda capacitiva en un macetero del laboratorio entrega cuenta promediada `raw = 530`:

$$
\text{pct\_x100} = \frac{(530 - 850) \times 10\,000}{350 - 850} = \frac{-3\,200\,000}{-500} = 6\,400 \quad (64.00\text{ \% de humedad})
$$

  Como $6400 \ge 2000$ (`20.00 %`), `flags = SB_FLAG_READY = 0x01`. En hexadecimal `6400 = 0x1900` (`LSB = 0x00`, `MSB = 0x19`). El checksum es `0x53 ^ 0x01 ^ 0x00 ^ 0x19 ^ 0x00 ^ 0x00 ^ 0x01 = 0x4A`. La trama exacta que viaja por el `BSS138` hacia el `ESP32-S3` es:
  `[ 0x53 | 0x01 | 0x00 | 0x19 | 0x00 | 0x00 | 0x01 | 0x4A ]`.

#### 6. Diagnóstico Visual No Bloqueante en `LED D13` (`serviceLed()`) y Tabla de Fallos de Campo
En lugar de usar `delay(60)` (que detendría el muestreo), `serviceLed(now)` consume de forma atómica `g_ledPulsePending`, enciende `LED_BUILTIN` (`D13`) fijando `g_ledOffAtMs = now + 60UL`, y lo apaga cuando `(int32_t)(now - g_ledOffAtMs) >= 0`. Así, **cada destello físico del LED `D13` en el Arduino Nano confirma visualmente en mesa de trabajo que el `ESP32-S3` acaba de interrogarlo con éxito a través del `TCA9548A` y el `BSS138`**!

| Mensaje / Síntoma en `ESP32-S3` o `Arduino Nano` | Causa Raíz de Software o Cableado | Acción Correctiva Exacta |
|---|---|---|
| Nano imprime `[!] Esperando consultas I2C... Polls ESP32=0` y `D13` no parpadea | `SDA (A4)` y `SCL (A5)` invertidos, falta `GND` común entre Nano y ESP32-S3, o pin `LV (3.3V)` / `HV (5.0V)` del `BSS138` sin alimentar. | Verifica continuidad de `GND`, `3.3 V -> LV`, `5.0 V -> HV`, `GPIO 15 -> SDA -> A4` y `GPIO 16 -> SCL -> A5`. |
| ESP32 imprime `[I2C-DIAG] ALERTA: SDA o SCL pegado a GND!` | Cortocircuito físico en cableado `I²C`, sensor insertado al revés o falta alimentación en el lado `LV` del `BSS138`. | Desconecta la rama en corto; en cuanto `SDA=1` y `SCL=1`, `i2cPlugPlayScan()` imprime `Bus I2C recuperado` automáticamente en `< 10 s`. |
| ESP32 imprime `WARN Semilla-Bus 0x20: trama descartada por READY=0` | El Nano está en `PROFILE_GAS_MQ` con `MQ_READY_DURING_WARMUP = 0` durante los primeros `20 s`, o `PROFILE_ULTRASONIC` sin eco (`SIN_ECO`). | Normal durante precalentamiento; en ultrasónico revisa que `TRIG=D4`, `ECHO=D5` y alimentación de **`5.0 V`** lleguen al `HC-SR04`. |
| Reinicio `Stack canary watchpoint triggered (api_ble)` al modificar `web_ui.cpp` | Se declaró un arreglo grande (ej. `NodeRecord arr[16]`) como variable local sin `static` dentro de una función llamada por `TaskWeb`. | Declara buffers grandes de snapshot con `static` (en `.bss`) o aumenta el stack de `TaskWeb` en `xTaskCreatePinnedToCore`. |

---

## 3.5 Disección de `Semilla_App/` y Empaquetado `GZIP` en `PROGMEM`

### 1. Empaquetador `Semilla_App/sync_to_esp32.py` y Entrega *Zero-RAM*
El script `sync_to_esp32.py` fusiona `www/index.html`, `www/styles.css` y `www/app.js` en un solo documento HTML5 autocontenido de **`113,141 bytes`**, elimina enlaces externos innecesarios en modo aislado, aplica compresión **`GZIP` nivel 9** (algoritmo `DEFLATE`: diccionario deslizante `LZ77` + árboles de Huffman) reduciéndolo a **`30,025 bytes` (`26.5 %` del tamaño original)**, y genera `Semilla_v2_ESPNOW/app_bundle.h` junto con `APP_ICON_PNG` (`17,830 B`) en `PROGMEM`. En `web_ui.cpp` (`handleRoot()`, lín. 914–921), `server.send_P()` transmite esos `30.0 KB` directo desde la memoria `Flash` con la cabecera `Content-Encoding: gzip`, delegando la descompresión a la CPU gigahertz del smartphone y gastando **`0 bytes` de `Heap` de descompresión en el `ESP32-S3`**.

### 2. Cliente Unificado `Semilla_App/www/app.js` (`1,315 líneas`)
- **Enrutador Transparente de Doble Transporte (`apiGet` / `apiPost`):** Si `bleConnected === true`, serializa cualquier petición REST en una línea `REQ|<id>|<path>|<token>|<body>\n` vía `bleRpc()`, registrando una `Promise` en el diccionario `blePending = new Map()` con timeout de `6,500 ms` que se resuelve en cuanto `handleBleLine()` reensambla la línea `RES|<id>|<code>|<json>\n`. Si está en Wi-Fi local (`http://192.168.4.1`), invoca `fetch()` con la cabecera `X-Auth-Token`. El resto de la interfaz gráfica no necesita saber por qué medio físico viajan los bytes!
- **Física RF Interactiva y Asistente de Instalación:** `estMeters()` aplica el modelo *Log-Distance Path Loss* [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) ($d = 10^{(-40 - \text{RSSI})/(10 n)}$ con $n = 3.1$ para interiores y $n = 2.2$ para campo abierto) y sintetiza tonos acústicos en tiempo real con `AudioContext` cuya frecuencia sube conforme mejora el `score` (`0..100`), permitiendo posicionar nodos mirando la pared o el poste sin mirar la pantalla.

### 3. Plugin Nativo Android `SemillaBlePlugin.java` (`Capacitor`)
Resuelve tres desafíos reales del stack Bluetooth de Android (`Lines 63–256`):
1. **Bifurcación de Permisos por Nivel de API (`Build.VERSION.SDK_INT >= S`):** En `Android 12+ (API 31+)` solicita exclusivamente `BLUETOOTH_SCAN` y `BLUETOOTH_CONNECT` (sin exigir GPS); en `Android <= 11` solicita `ACCESS_FINE_LOCATION`.
2. **Secuencia Estricta Asíncrona GATT:** Android prohíbe encadenar operaciones GATT en la misma llamada porque su cola interna despacha 1 comando a la vez. El plugin encadena estrictamente los callbacks: `onConnectionStateChange(STATE_CONNECTED)` $\to$ `g.requestMtu(512)` $\to$ `onMtuChanged` $\to$ `g.discoverServices()` $\to$ `onServicesDiscovered` $\to$ `g.writeDescriptor(CCCD 0x2902 = ENABLE_NOTIFICATION_VALUE)` $\to$ **`onDescriptorWrite()`** (recién aquí resuelve `pendingConnectCall.resolve({connected: true})` hacia JavaScript, evitando que el primer comando `REQ|` salga antes de que las notificaciones `TX` estén armadas!).
3. **Reensamblado Thread-Safe (`synchronized (rxBuffer)`):** Concatena los fragmentos UTF-8 recibidos en `onCharacteristicChanged()` y emite eventos `bleLine` completos por cada `\n`.

---

## 3.6 Guía Maestra de Modificación y Expansión Paso a Paso (5 Recetas Prácticas con Código Real)

### Receta 1: Agregar una Nueva Variable Física Extremo a Extremo (Aprovechando `reserved` en `TelemetryPayload`)
Supón que deseas separar la **Humedad Volumétrica de Suelo (`0.0..100.0 %`)** de la humedad relativa del aire sin alterar el tamaño de `36 bytes` de `TelemetryPayload`:
1. **`Semilla_v2_ESPNOW/packet.h` (línea 124):** Sustituye `uint16_t reserved;` por `uint16_t soil_x10;` (ej. `640` = `64.0 %`). `sizeof(TelemetryPayload)` sigue siendo exactamente `36 B`!
2. **`Semilla_v2_ESPNOW/i2c_plugplay.cpp` (línea 642, dentro de `case SB_SOIL_OR_TH:`):**
   ```cpp
   case SB_SOIL_OR_TH:
     out.soil_x10 = v1 / 10;                 // v1 viene en centesimas (0..10000) -> decimas (0..1000)
     if (s2 != 0) out.temp_c100 = s2;
     break;
   ```
3. **`Semilla_v2_ESPNOW/web_ui.cpp` (`appendTelJson()`, línea 281):** Añade antes de cerrar `}`:
   ```cpp
   j += ",\"soil\":" + String(d.soil_x10 / 10.0f, 1);
   ```
4. **`Semilla_App/www/app.js` (dentro de `renderSensors()`):** Agrega la tarjeta visual `if (tel.soil > 0) ...` y ejecuta en terminal `python3 "Semilla_App/sync_to_esp32.py"`. ¡La nueva variable viaja cifrada con `AES-256-GCM` por toda la malla y se grafica en vivo!

---

### Receta 2: Integrar un Nuevo Sensor `I²C` Nativo de `3.3 V` (Ej. Luxómetro Digital `BH1750` en `0x23`)
Nota importante: como `0x23` cae dentro del barrido `0x20..0x27` de `Semilla-Bus`, debes probar el `BH1750` **antes** del paso 5 en `scanSingleBus()` (o cablear su pin `ADDR` a `3.3 V` para moverlo a la dirección libre **`0x5C`**, que es la mejor práctica de ingeniería!):
1. **`i2c_plugplay.cpp`:** Declara `static int8_t g_bhCh = -2;` y en `scanSingleBus(int8_t ch, uint8_t &mask)` añade:
   ```cpp
   if (g_bhCh == -2 && i2cProbe(0x5C)) {     // BH1750 con pin ADDR = 3.3V -> 0x5C (cero conflicto!)
     g_bhCh = ch;
     Wire.beginTransmission(0x5C);
     Wire.write(0x10);                       // Continuous High-Res Mode (1 lx)
     Wire.endTransmission();
     mask |= I2C_DEV_ADS1115;                // o define I2C_DEV_BH1750 = 0x40 en packet.h
   }
   ```
2. **En `i2cPlugPlayRead(TelemetryPayload &out)`** (ya protegido bajo `lockI2c()`):
   ```cpp
   if (g_bhCh != -2) {
     tcaSelect(g_bhCh);
     if (Wire.requestFrom((uint8_t)0x5C, (uint8_t)2, (uint8_t)true) == 2) {
       uint16_t raw = ((uint16_t)Wire.read() << 8) | Wire.read();
       uint16_t lux = (uint16_t)((uint32_t)raw * 10UL / 12UL); // Datasheet BH1750: raw / 1.2
       out.uv_x100 = lux;                    // o campo dedicado en TelemetryPayload
       out.sensorFlags |= FLAG_UV_OK;
     }
   }
   ```

---

### Receta 3: Crear un `8.º Perfil` en el Esclavo `Semilla_Sensor_Nano.ino` (Ej. Turbidez de Agua `5 V`)
Los sensores ópticos de turbidez (`SEN0189`) operan a `5.0 V` entregando `~4200 mV` en agua cristalina (`0 NTU`) y cayendo hacia `~2500 mV` en agua turbia:
1. En `Semilla_Sensor_Nano.ino` (línea 38) define `#define PROFILE_TURBIDITY 8` y selecciónalo en `SENSOR_PROFILE`.
2. En `sampleActiveSensor()` añade una rama `#elif (SENSOR_PROFILE == PROFILE_TURBIDITY)`:
   ```cpp
   #elif (SENSOR_PROFILE == PROFILE_TURBIDITY)
     uint16_t raw = readAdcOversampled16(PIN_SENSOR_ANALOG);
     uint16_t mv  = adcRawToMv(raw);
     g_lastRawAdc = raw; g_lastMv = mv;
     // Mapeo lineal limpio: 4200 mV -> 0 NTU, 2500 mV -> 1000 NTU
     int32_t ntu = ((4200L - (int32_t)mv) * 1000L) / (4200L - 2500L);
     if (ntu < 0L) ntu = 0L;
     if (ntu > 3000L) ntu = 3000L;
     uint8_t flags = SB_FLAG_READY | ((ntu > 500L) ? SB_FLAG_ALERT : 0);
     publishSemillaFrame(SB_AIR_MQ, (int16_t)ntu, (int16_t)mv, flags);
   ```

---

### Receta 4: Conectar un Segundo Radio Físico (`SX1276 LoRa 915 MHz`) vía `transport.h`
Gracias al desacoplamiento de `transport.h` y a que la MicroSD usa `SD_MMC` (`38/39/40`) dejando libre el bus `FSPI` (`NSS=10, MOSI=11, SCK=12, MISO=13, RST=14, DIO0=9`):
1. Crea `transport_lora.cpp` implementando exactamente las 5 firmas de `transport.h` (`transportBegin`, `transportBroadcast`, `transportGetMac`, `transportName`, `transportChannel`) sobre `RadioLib` (`SX1276` a `915.0 MHz`, `BW = 250 kHz`, `SF = 7`, `CR = 4/5`, `SyncWord = 0x34`).
2. Como todos nuestros paquetes cifrados miden `<= 222 bytes` (por debajo del FIFO físico de `255 bytes` del `SX1276` [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), **`crypto_mesh.cpp`, `packet.h`, `storage.cpp`, `chat.cpp`, `web_ui.cpp` y `ble_bridge.cpp` funcionan sin cambiar ni una sola coma**!

---

### Receta 5: Modo de Ultra-Bajo Consumo para Nodos Solares Remotos (*Apagado Diferido de `SoftAP`*)
En un nodo repetidor instalado en un cerro con panel solar donde los usuarios se conectan exclusivamente por **Bluetooth BLE**, mantener el `SoftAP` Wi-Fi emitiendo *beacons* `802.11` consume `~40–50 mA` extra. Puedes apagar solo la interfaz `AP` pasados `5 minutos` sin clientes HTTP conectados, manteniendo vivos al `100 %` tanto **`ESP-NOW`** (que opera sobre `WIFI_IF_STA`) como **`BLE`**:
```cpp
// Ejemplo en TaskWeb tras 5 minutos sin peticiones HTTP y con BLE activo:
if (millis() > 300000UL && WiFi.softAPgetStationNum() == 0 && (WiFi.getMode() & WIFI_MODE_AP)) {
  WiFi.softAPdisconnect(true);               // Apaga solo el SSID Semilla-X
  WiFi.mode(WIFI_STA);                       // Conserva WIFI_IF_STA en Canal 6 para ESP-NOW!
  esp_wifi_set_ps(WIFI_PS_MIN_MODEM);        // Mantiene arbitro TDM con Bluetooth BLE
  esp_wifi_set_channel(MESH_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
}
```

---

[&larr; Capítulo 2: Criptografía, Memorias y BLE](./Capitulo_02_Criptografia_Seguridad_y_BLE.md) · [Índice](./README.md) · [Siguiente: Capítulo 4 (Electrónica Profunda) &rarr;](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md)
