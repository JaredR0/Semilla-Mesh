# Capítulo 3 — Disección Completa del Software: `FreeRTOS`, Punteros, Máscaras de Bits y Recorrido Archivo por Archivo

[&larr; Capítulo 2: Criptografía, Memorias y BLE](./Capitulo_02_Criptografia_Seguridad_y_BLE.md) · [Índice](./README.md) · [Siguiente: Capítulo 4 (Electrónica Profunda) &rarr;](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md)

---

## 3.1 Los 4 Conceptos de C++ Embebido y `FreeRTOS` que Debes Dominar Primero

Cuando pasas de programar un `Arduino Uno` básico (un solo archivo `.ino` con `setup()` y `loop()` secuenciales) a un sistema profesional sobre **`ESP32-S3`**, aparecen cuatro herramientas clave en nuestro código. Entenderlas hace que todo el firmware se vuelva transparente:

### 1. Máscaras de Bits (*Bitmasks*): Cómo Guardar 8 Interruptores en 1 Solo Byte
En lugar de gastar 8 bytes distintos de radio para mandar 8 permisos (`bool verSensores`, `bool verChat`, etc.), usamos los 8 bits individuales de un solo `uint8_t` (`0` a `255`). Mira cómo funcionan los permisos individuales de estudiante (`packet.h`):

- `UPERM_SENSORS  = 0x01` $\rightarrow$ en binario: `0000 0001` (bit 0)
- `UPERM_CHAT_GEN = 0x02` $\rightarrow$ en binario: `0000 0010` (bit 1)
- `UPERM_CHAT_TX  = 0x04` $\rightarrow$ en binario: `0000 0100` (bit 2)
- `UPERM_CHAT_DM  = 0x08` $\rightarrow$ en binario: `0000 1000` (bit 3)

Con tres operaciones lógicas de C++ controlas cualquier interruptor individualmente:
- **Encender un permiso (`OR`, `|=`):** `perms |= UPERM_CHAT_DM;` (pone el bit 3 en `1` sin tocar los demás).
- **Apagar un permiso (`AND NOT`, `&= ~`):** `perms &= ~UPERM_CHAT_TX;` (`~00000100` es `11111011`; al hacer `AND`, apaga solo el bit 2 dejando al usuario en modo **solo lectura**!).
- **Preguntar si un permiso está activo (`AND`, `&`):** `if (myPerms & UPERM_SENSORS)` (da distinto de cero únicamente si el bit 0 vale `1`).

### 2. Estructuras Empaquetadas (`__attribute__((packed))`) y `static_assert`
En un procesador de 32 bits como el `Xtensa LX7` del ESP32-S3, el compilador suele insertar "bytes invisibles de relleno" (*padding*) dentro de un `struct` para alinear variables de 16 o 32 bits a múltiplos de 4 en memoria RAM.
- Si dejáramos ese relleno automático en un paquete de radio, desperdiciaríamos bytes valiosos y cualquier cambio de versión del compilador desalinearía los campos entre nodos.
- Al escribir `typedef struct __attribute__((packed)) { ... } MeshHeader;`, obligamos al compilador a pegar cada variable **exactamente byte tras byte sin huecos** (`14 bytes` exactos).
- Y la línea `static_assert(sizeof(MeshHeader) == 14, "...");` es un **guardián en tiempo de compilación**: si mañana editas `MeshHeader` por error y cambia de tamaño, Arduino IDE se niega a compilar y te avisa exactamente qué rompiste antes de que lo subas a una placa!

### 3. Multitarea Real con `FreeRTOS` en los 2 Núcleos (`Core 0` y `Core 1`)
Un `Arduino Nano` tiene **1 solo núcleo** sin sistema operativo: si llamas a `delay(1000)` o tardas `200 ms` leyendo un sensor lento, **todo el chip se congela** y pierde paquetes de radio.
El **`ESP32-S3`** tiene **2 núcleos físicos independientes (`Core 0` y `Core 1`) a `240 MHz`** corriendo el sistema operativo en tiempo real **`FreeRTOS`**:

- En `Semilla_v2_ESPNOW.ino` (líneas 143–145) creamos **3 tareas paralelas** con `xTaskCreatePinnedToCore(Funcion, Nombre, TamanoStackBytes, Parametro, Prioridad, Handle, Nucleo)`:
  1. **`TaskSensors` en `Core 1` (Prioridad `2`, Stack `6144 B`):** Se dedica exclusivamente a medir sensores analógicos/digitales y escanear el bus `I²C`. Aunque un sensor tarde `200 ms` en responder, **vive en el `Core 1`**, por lo que jamás retrasa ni un microsegundo a la radio ni al Bluetooth!
  2. **`TaskNetwork` en `Core 0` (Prioridad `3` — la más alta, Stack `8192 B`):** Ejecuta `meshTick()` cada `10 ms`. Atiende cifrado/descifrado `AES-256-GCM`, reenvíos multi-salto, `ACKs` y sincronización con la MicroSD.
  3. **`TaskWeb` en `Core 0` (Prioridad `1`, Stack `10240 B`):** Ejecuta `webHandle()` y `bleBridgeHandle()` cada `5 ms` para responder a la App del teléfono.
- **¿Por qué `loop()` al final del `.ino` solo tiene `vTaskDelay(pdMS_TO_TICKS(1000))`?** Porque toda la lógica real ya corre en nuestras 3 tareas dedicadas; `vTaskDelay` pone a dormir la tarea `loop` sin gastar CPU (a diferencia de un ciclo vacío, que calentaría el procesador).

### 4. Colas (`QueueHandle_t`) y Candados `Mutex` (`SemaphoreHandle_t`)
Cuando dos tareas corren al mismo tiempo en distintos núcleos, **no pueden escribir en la misma variable o en el mismo archivo de la MicroSD a la vez** (eso produciría datos mezclados corruptos, llamado *Race Condition*). Usamos dos mecanismos seguros de `FreeRTOS`:

- **El Candado `Mutex` (`muxNet` en `mesh_net.cpp` y `muxFS` en `storage.cpp`):**
  Funciona como la llave única de una bóveda. Antes de leer o modificar la tabla de nodos `g_nodes[]` o abrir un archivo en la MicroSD, la tarea pide la llave:
  `if (xSemaphoreTake(muxFS, pdMS_TO_TICKS(300)) == pdTRUE) { ... xSemaphoreGive(muxFS); }`
  Si otra tarea está escribiendo en la MicroSD en ese instante, la segunda espera educadamente un par de milisegundos hasta que la primera devuelve la llave con `xSemaphoreGive`, evitando cualquier corrupción de archivos.
- **Las Colas (`Queue` — tuberías seguras entre interrupciones y tareas):**
  Cuando llega una onda de radio por `ESP-NOW` o un fragmento por `Bluetooth BLE`, el hardware dispara una **interrupción / callback (`onEspNowRecv` o `onWrite`)**. Una regla sagrada en sistemas embebidos es: **jamás hagas cálculos largos, ni descifres, ni escribas en MicroSD dentro de un callback de radio**, porque harías crashear el *Watchdog* del chip (`Guru Meditation Error`).
  Por eso `onEspNowRecv` únicamente copia los bytes crudos recibidos dentro del buzón `qRxRaw` (`xQueueSend(qRxRaw, &item, 0)`) en menos de `5 microsegundos` y termina. Un instante después, `TaskNetwork` saca el paquete de `qRxRaw` con calma y lo descifra.

---

## 3.2 Mapa Completo del Firmware `Semilla_v2_ESPNOW/` (Archivo por Archivo)

El firmware está modularizado en **pares `.h` (interfaz pública: qué ofrece el módulo) y `.cpp` (implementación privada: cómo lo hace por dentro)**. Aquí tienes la radiografía exacta de cada uno:

```
Semilla_v2_ESPNOW/
├── Semilla_v2_ESPNOW.ino   -> Punto de entrada setup() y las 3 tareas FreeRTOS
├── config.h                -> Tablero central de constantes, pines, tiempos y banderas
├── packet.h                -> Protocolo binario: MeshHeader, constantes QoS/Permisos y 10 Payloads
├── transport.h             -> Interfaz abstracta de radio (desacopla la malla del chip RF)
├── transport_espnow.cpp    -> Driver real ESP-NOW (Canal 6, +19.5 dBm, 1 Mbps DSSS, Coex BLE)
├── crypto_mesh.h / .cpp    -> Cifrado autenticado AES-256-GCM + Token TRNG de 32 bits (mbedTLS)
├── mesh_net.h / .cpp       -> Corazón de la red: identidad, vecinos, dedup, relay, QoS, Site-Survey y Sync
├── storage.h / .cpp        -> Auto-detección SD_MMC (38/39/40) -> SPI -> LittleFS + NVS + Cuentas/Msgs
├── chat.h / .cpp           -> Buffer de mensajes en RAM, estados de entrega (✓ / ✓✓) y filtro DM
├── sensors.h / .cpp        -> Lectura de sensores locales (RMS AC 60 Hz, pH, UV, batería)
├── i2c_plugplay.h / .cpp   -> Escáner automático de bus I2C, RTC y tarjetas esclavas Semilla-Bus (0x20)
├── ble_bridge.h / .cpp     -> Servidor Bluetooth BLE GATT (Nordic UART, MTU 512, chunks de 180 B)
├── web_ui.h / .cpp         -> Despachador API REST unificado (sirve a BLE y HTTP), sesiones, roles y OTA
└── app_bundle.h            -> Generado automáticamente: App Web comprimida GZIP + ícono PNG en PROGMEM
```

### Detalle Interno de los Módulos Principales

#### A. `transport.h` y `transport_espnow.cpp` — Por qué separar el transporte vale oro
Observa que `mesh_net.cpp` **nunca llama directamente a funciones de `esp_now.h`**; solo llama a `transportBegin(...)` y `transportBroadcast(wire, totalLen)` declaradas en `transport.h`.
- **¿Por qué se diseñó así?** Porque `mesh_net.cpp` maneja toda la inteligencia (cifrado, saltos, reintentos, usuarios, chat) sin importarle qué radio físico envía los bytes. Cuando sueldes tus módulos **`SX1276 LoRa (915 MHz)`**, bastará agregar un archivo `transport_lora.cpp` que implemente esas mismas funciones de `transport.h` (o un modo híbrido `ESP-NOW` local + `LoRa` troncal) sin reescribir la lógica de red!

#### B. `mesh_net.cpp` — Las 7 Etapas Exactas dentro de `meshTick()`
Cada `10 milisegundos`, `TaskNetwork` llama a `meshTick()`, que ejecuta en orden estas 7 etapas rápidas:
1. **Reinicio diferido seguro:** Si llegó un comando administrativo con bandera `ACMD_REBOOT`, espera `600 ms` para que la confirmación HTTP/BLE alcance a salir hacia el teléfono antes de ejecutar `ESP.restart()`.
2. **Drenaje de `qCmd` (Órdenes locales desde la App):** Procesa envíos de chat/DM, pings, cambios de configuración Admin, sincronización de hora o solicitudes de sync al `SD Hub`.
3. **Drenaje de `qRxRaw` (Recepción Cifrada):** Saca hasta 8 tramas por ciclo, llama a **`cryptoMeshOpen()`** (si la firma `AES-256-GCM` falla, incrementa `g_stats.authFailed++` y la descarta), actualiza el `RSSI` directo del vecino en `g_nodes[]`, detecta *Passive ACKs*, filtra duplicados en `g_dedup[]`, ejecuta la acción según `PktType` y agenda retransmisiones multi-salto en `g_fwd[]` con *jitter* aleatorio.
4. **Despacho de `g_fwd[]` (Retransmisión Multi-Salto):** Revisa qué paquetes agendados ya cumplieron su tiempo de *jitter* y los pasa a las colas de salida `qTx`.
5. **Motor de Reintentos `QoS` (`g_pending[]`):** Revisa los mensajes de Chat/DM, `SOS` o `Admin` que pidieron `ACK`. Si pasaron `450 ms` sin respuesta y aún quedan `retriesLeft > 0`, vuelve a encolarlos; si agotaron reintentos sin ningún vecino, marca el mensaje como `MSG_FAILED`.
6. **Transmisor Estricto `QoS` + `cryptoMeshSeal()`:** Revisa `qTx[0]` (Crítico), luego `qTx[1]` (Alto) y por último `qTx[2]` (Normal). A cada paquete que sale le genera su token `TRNG` nuevo, lo sella con `AES-256-GCM` y lo envía al aire.
7. **Tareas Periódicas No Bloqueantes:**
   - Cada `4000 ms` (`BEACON_PERIOD_MS`): emite `PKT_BEACON` anunciando su nombre, vecinos, políticas, si tiene `MicroSD Hub` y cuántas cuentas/mensajes posee.
   - Cada `600 ms` (solo si el usuario tiene abierta la pestaña `Instalar`): emite sondas `PKT_PING`, calcula el veredicto `0..3` y, al alcanzar zona estable (`verdict >= 2`), dispara **automáticamente** `execSendSyncReq()` para descargar cuentas del `SD Hub`.
   - Cada `160 ms` (solo en el nodo que tiene la `MicroSD` cuando alguien le pidió sincronizar): gotea 1 cuenta (`PKT_USER_SYNC`) o 1 mensaje guardado (`PKT_CHAT` con `isSync = 1`) hacia el nodo que se está poniendo al corriente.

#### C. `web_ui.cpp` y `ble_bridge.cpp` — Un Solo Cerebro para Dos Canales
En la mayoría de proyectos amateur, la gente programa un código para Wi-Fi y otro código distinto lleno de `if` para Bluetooth, duplicando errores. En `Semilla v3.3`:
- Toda la lógica de negocio vive en **una sola función pura**:
  `static String dispatchApi(const String &path, const String &tok, const String &body, bool isMobile, int &code)`
- Si entras por **Wi-Fi (`http://192.168.4.1`)**, `handleApiRoute()` toma los parámetros HTTP de `WebServer`, llama a `dispatchApi(...)` y responde JSON por Wi-Fi.
- Si entras por **Bluetooth (`BLE`)**, `bleBridgeHandle()` toma la línea `REQ|...` que llegó a la característica `6E400002`, llama a **exactamente la misma `dispatchApi(...)`** a través de `webBleRpcDispatch`, y envía el mismo JSON partido en notificaciones de `180 B` por la característica `6E400003`!

---

## 3.3 Anatomía de `Semilla_App/` y el Truco de Compresión `GZIP` en `PROGMEM`

```
Semilla_App/
├── sync_to_esp32.py                    -> Empaquetador Python: HTML+CSS+JS -> GZIP + PNG -> app_bundle.h
├── capacitor.config.json & package.json-> Configuración para compilar el APK nativo de Android en GitHub Actions
├── android-plugin/
│   ├── MainActivity.java               -> Registra los plugins nativos Java en Capacitor
│   ├── SemillaBlePlugin.java           -> Escáner y cliente GATT Bluetooth BLE nativo de Android (MTU 512)
│   └── SemillaWifiPlugin.java          -> Conexión local Wi-Fi asistida en Android
└── www/
    ├── index.html                      -> Estructura visual (Login/Cuenta/Instalar/Admin + Vistas por Rol)
    ├── styles.css                      -> Sistema de diseño oscuro responsivo + Safe Areas de iPhone Standalone
    ├── app.js                          -> Cliente unificado (transporte BLE/HTTP, validaciones, gráficas SVG)
    ├── sw.js & manifest.webmanifest    -> Service Worker y manifiesto PWA para uso offline
    └── apple-touch-icon.png            -> Ícono PNG real 180x180 para Pantalla de Inicio de iPhone
```

### ¿Cómo cabe una Aplicación Web completa de `113 KB` en `29.9 KB` sin gastar `RAM` del ESP32-S3?
Cuando ejecutas `python3 Semilla_App/sync_to_esp32.py`:
1. Toma `index.html`, incrusta dentro todo `styles.css` y todo `app.js` en un solo documento autocontenido (`112,983 bytes`) para que el teléfono no tenga que pedir 3 archivos separados.
2. Lo comprime con el algoritmo **`GZIP` nivel 9**, reduciéndolo a solo **`29,965 bytes` (`26.5 %` de su tamaño original)**.
3. Convierte esos bytes en un arreglo hexadecimal de C++ marcado con la palabra clave **`PROGMEM`** dentro de `Semilla_v2_ESPNOW/app_bundle.h` (junto con `APP_ICON_PNG` de `17.8 KB`).
4. **El detalle genial:** En `web_ui.cpp` (`handleRoot()`), el ESP32-S3 **NO descomprime el archivo** (eso gastaría más de `115 KB` de `RAM`!). Simplemente envía la cabecera HTTP `Content-Encoding: gzip` y transmite los `29.9 KB` crudos directo desde la memoria `Flash` (`server.send_P(...)`). Todos los navegadores modernos (Safari en iPhone, Chrome, Android WebView) descomprimen `GZIP` nativamente en menos de `2 milisegundos`!

---

## 3.4 Recetario Práctico del Ingeniero: Cómo Modificar o Ampliar el Sistema Tú Mismo

Para que tengas control absoluto sobre tu proyecto y puedas experimentar sin miedo, aquí tienes qué tocar exactamente en cada escenario común:

### Escenario 1: Cambiar tiempos de red, claves iniciales o activar el escáner `I²C`
Todo está centralizado en **`Semilla_v2_ESPNOW/config.h`** (no tienes que buscar números mágicos escondidos en `.cpp`):
- **Activar el autodescubrimiento `I²C` cuando conectes sensores físicos:** cambia `#define ENABLE_I2C_PLUGPLAY 0` a **`1`** (línea 88).
- **Cambiar cada cuánto se envían lecturas de sensores:** modifica `#define TELEMETRY_PERIOD_MS 6000UL` (en milisegundos; ej. `10000UL` = cada 10 s).
- **Cambiar la frase criptográfica maestra de `AES-256-GCM`:** edita `#define MESH_NET_PSK "..."` (recuerda que todos los nodos de una misma malla deben compartir la misma `MESH_NET_PSK`).

### Escenario 2: Modificar algo visual o de validaciones en la App
1. Edita únicamente los archivos limpios en **`Semilla_App/www/`** (`index.html`, `styles.css` o `app.js`). **Nunca edites `app_bundle.h` a mano.**
2. Abre una terminal y corre:
   ```bash
   python3 "Semilla_App/sync_to_esp32.py"
   ```
   Eso regenera automáticamente `Semilla_v2_ESPNOW/app_bundle.h` en 1 segundo.
3. Vuelve a subir el sketch en Arduino IDE (para que el Wi-Fi local `192.168.4.1` sirva la nueva versión) y haz `git push` a GitHub (GitHub Actions actualizará automáticamente la URL de **Bluefy / GitHub Pages** y compilará el nuevo **`Semilla-App.apk`** para Android).

### Escenario 3: Agregar una nueva variable de sensor (ej. Humedad de Suelo `soilPct`)
Si cuando armes tus tarjetas modulares quieres agregar una medición nueva que aún no esté en `TelemetryPayload`:
1. **`packet.h`:** En `TelemetryPayload` tenemos reservado `uint16_t reserved;` al final (`2 bytes` libres listos para usar sin siquiera cambiar el tamaño de `36 B` del paquete!). Renómbralo por ejemplo a `uint16_t soil_x10;` (humedad de suelo multiplicada por 10, ej. `645` = `64.5 %`) y define una bandera `#define FLAG_SOIL_OK 0x40` (o usa un bit libre).
2. **`i2c_plugplay.cpp` / `sensors.cpp`:** Lee el valor desde tu `Arduino Nano` esclavo (`0x20`) y asígnalo a `tel.soil_x10`.
3. **`web_ui.cpp` (`appendTelJson`):** Añade `j += ",\"soil\":" + String(d.soil_x10 / 10.0f, 1);`.
4. **`Semilla_App/www/app.js` (`renderSensors`):** Añade una línea `if (tel.soil > 0) cards.push(sCard('Humedad Suelo', tel.soil.toFixed(1), '%', tel.soil, '#10b981'));` y corre `sync_to_esp32.py`. ¡En 4 pasos limpios viaja cifrado por toda la malla, se guarda y aparece con su barra gráfica en el teléfono!

### Escenario 4: ¿Qué cosas podrías simplificar o quitar si quisieras ahorrar memoria o batería?
- Si en un despliegue todos usarán exclusivamente **Bluetooth BLE** (o ya configuraste todo) y quieres ahorrar `~40 mA` continuos de batería en un nodo remoto de campo, podrías apagar el `SoftAP` Wi-Fi después de los primeros 5 minutos de encendido dejando activo únicamente `WIFI_STA` (para `ESP-NOW`) + `BLE`! `ESP-NOW` sigue funcionando al 100 % en modo `WIFI_STA` sin necesidad de emitir el nombre de red Wi-Fi `Semilla-X`.

---

[&larr; Capítulo 2: Criptografía, Memorias y BLE](./Capitulo_02_Criptografia_Seguridad_y_BLE.md) · [Índice](./README.md) · [Siguiente: Capítulo 4 (Electrónica Profunda) &rarr;](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md)
