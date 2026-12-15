# Capítulo 2 — Criptografía Aplicada (`AES-256-GCM`), Sistemas de Memoria (`SRAM`, `Flash`, `FAT32`) y Coexistencia `Bluetooth BLE`

[&larr; Capítulo 1: Física RF y Malla ESP-NOW](./Capitulo_01_Fundamentos_RF_y_Red_ESPNOW.md) · [Índice](./README.md) · [Siguiente: Capítulo 3 (Disección del Código) &rarr;](./Capitulo_03_Diseccion_Completa_del_Codigo.md)

---

## 2.1 Criptografía desde Lógica Digital: De la Compuerta `XOR` a `AES-256-GCM`

Las ondas de radio no se detienen en las paredes de tu laboratorio: cualquier persona a 50 metros con una tarjeta Wi-Fi en **modo promiscuo (*sniffer* como Wireshark)** puede capturar todas las tramas `802.11` que viajan por el aire. Si enviáramos los mensajes y comandos administrativos "en texto plano" (los códigos ASCII directos de las letras), cualquiera vería los carnets, leería los mensajes privados `DM` e incluso podría falsificar un paquete `PKT_ADMIN_CMD` para reiniciar o sabotear tus nodos.

Para entender cómo protegemos la malla en `crypto_mesh.cpp`, partamos de una compuerta lógica que ya conoces de Electrónica Digital: la compuerta **`XOR` (OR Exclusiva, símbolo $\oplus$ en matemática y `^` en C++)**.

### La Propiedad Reversible de la Compuerta `XOR`
Recuerda su tabla de verdad: da `1` cuando las entradas son **diferentes** y `0` cuando son **iguales**. Esto produce una identidad algebraica maravillosa: si tienes un bit de mensaje $M$ y le aplicas `XOR` dos veces con el mismo bit secreto de llave $K$, ¡recuperas exactamente el mensaje original!

$$(M \oplus K) \oplus K = M \oplus (K \oplus K) = M \oplus 0 = M$$

- **Emisor (Cifrar):** Texto cifrado $C = M \oplus \text{FlujoSecreto}$.
- **Receptor (Descifrar):** Mensaje recuperado $M = C \oplus \text{FlujoSecreto}$.

**¿Por qué NO basta con hacer `XOR` usando una contraseña fija repetida?**
Porque si haces `XOR` de dos mensajes distintos $M_1$ y $M_2$ con la **misma** secuencia $S$, un atacante que capture ambos textos cifrados $C_1$ y $C_2$ calcula $C_1 \oplus C_2 = (M_1 \oplus S) \oplus (M_2 \oplus S) = M_1 \oplus M_2$: ¡la llave desaparece y el atacante descifra los textos por frecuencia de letras! Además, si envías `"Hola"` dos veces, saldría exactamente el mismo bloque cifrado las dos veces.

---

## 2.2 Diferencia entre una Función *Hash* (`SHA-256` / `FNV-1a`) y un Cifrado (`AES-256`)

En `Semilla v3.3` usamos **ambas** herramientas, pero cumplen roles completamente opuestos:

| Herramienta | ¿Es reversible? | Qué hace matemáticamente | Dónde se usa en `Semilla v3.3` |
|---|---|---|---|
| **Función *Hash*** (`SHA-256` y `FNV-1a`) | **NO (Un solo sentido)** | Tritura una entrada de cualquier longitud y devuelve una "huella digital" de tamaño fijo. Cambiar **1 solo bit** de la entrada cambia $\sim 50\%$ de los bits de salida (*efecto avalancha*). | 1. **`FNV-1a` (`32 bits`) en `storage.cpp`:** Guarda `passHash` de las contraseñas de estudiantes en la MicroSD sin guardar jamás la contraseña real en texto.<br>2. **`SHA-256` (`256 bits`) en `crypto_mesh.cpp`:** Convierte la frase `MESH_NET_PSK` de `config.h` en una llave criptográfica perfecta de `32 bytes` (`256 bits`). |
| **Cifrado Autenticado** (`AES-256-GCM`) | **SÍ (Conociendo la llave $K$ de 256 bits)** | Transforma el payload en ruido indescifrable **y** adjunta un sello matemático anti-falsificación (`Tag`), permitiendo al nodo receptor verificar integridad y recuperar el payload original. | **`cryptoMeshSeal()` y `cryptoMeshOpen()`:** Protege el **100 % de los paquetes** que viajan por aire en `ESP-NOW`. |

---

## 2.3 Cómo Funciona Paso a Paso `AES-256-GCM` + Token `TRNG` en `Semilla v3.3`

El algoritmo **`AES-256-GCM` (*Advanced Encryption Standard* con llave de 256 bits en modo *Galois/Counter Mode*, estándar oficial NIST SP 800-38D [9])** es el mismo estándar usado en `HTTPS / TLS 1.3` bancario. El chip `ESP32-S3` trae circuitos dedicados en silicio para ejecutar `AES` y `SHA` en fracciones de milisegundo sin frenar al procesador.

Veamos los **4 ingredientes** que construye `crypto_mesh.cpp` en cada paquete:

### 1. El Generador Físico de Números Aleatorios Verdaderos (`TRNG` — `esp_random()`)
Si en C++ normal llamas a `rand()`, obtienes números *pseudoaleatorios* (una fórmula matemática predecible si alguien adivina la semilla). En cambio, cuando `crypto_mesh.cpp` llama a `uint32_t rnd = esp_random()`, el `ESP32-S3` mide **ruido térmico y cuántico real de alta frecuencia en su etapa analógica de radio / ADC interno** [7].
- Esos `4 bytes` (`32 bits`) física e impredeciblemente aleatorios se convierten en el **`msgToken`** único de ese paquete y viajan pegados justo después de la cabecera (`bytes 14..17`).

### 2. El `Nonce` (*Number used ONCE*) de `96 bits` (`12 bytes`)
Para que el motor `AES` genere un flujo cifrante distinto en cada paquete que jamás se repita, `buildNonce()` arma un vector irrepetible de `12 bytes` combinando quién envía, qué sesión de arranque es, el número de paquete y el token aleatorio:

```
+----------+------+--------+--------+--------+--------+--------+--------+--------+--------+-----+-----+
| originId | type | boot_L | boot_H | seq_L  | seq_H  | token0 | token1 | token2 | token3 | 'S' | '3' |
+----------+------+--------+--------+--------+--------+--------+--------+--------+--------+-----+-----+
   Byte 0     1       2        3        4        5        6        7        8        9      10    11
```

Gracias a `seq` + `msgToken`, si escribes `"SOS"` diez veces seguidas en el chat, **los 10 paquetes en el aire tendrán bytes cifrados totalmente distintos entre sí**, impidiendo que un espía deduzca patrones.

### 3. El Ingenio del `AAD` Inmutable de `11 bytes` (Autenticación a Través de Múltiples Saltos)
En `GCM`, además de cifrar el contenido secreto (`payload`), podemos proteger datos públicos de la cabecera para que nadie los falsifique; a eso se le llama **`AAD` (*Additional Authenticated Data*)** [9].
Aquí enfrentamos un reto real de ingeniería de redes de malla:
- La cabecera `MeshHeader` mide `14 bytes`, pero recuerda del Capítulo 1 que cuando un nodo repetidor reenvía el paquete, **tiene que modificar 3 bytes**: `lastHopId` (offset 5), `ttl` (offset 7) y `hops` (offset 8).
- Si metiéramos los 14 bytes completos en el sello criptográfico, en cuanto el primer repetidor restara `ttl--`, ¡el sello se rompería para el siguiente nodo!
- Por eso, `buildImmutableAad()` selecciona **exactamente los 11 bytes de la cabecera que nunca cambian desde el origen hasta el destino final** (`magic`, `version`, `type`, `qos`, `originId`, `dstId`, `flags`, `bootId`, `seq`). Así:
  - Los repetidores verifican el sello antes de ayudar a retransmitir (un paquete pirata muere en el primer salto) y actualizan `ttl`/`hops` sin tener que descifrar ni volver a cifrar el mensaje.
  - Nadie puede cambiar quién envió el mensaje (`originId`), ni cambiar un mensaje normal a `SOS` (`flags`), ni alterar su número de secuencia (`seq`), porque al cambiar **un solo bit** de esos 11 bytes o del payload cifrado, la multiplicación polinomial en Campos de Galois (`GHASH`) produce un **`authTag` de 8 bytes** diferente y `cryptoMeshOpen()` lo rechaza inmediatamente!

### 4. ¿Por qué `cryptoMeshOpen()` compara el `Tag` con un ciclo `XOR` en Tiempo Constante?
Observa estas líneas reales de `crypto_mesh.cpp` (líneas 128–132):

```cpp
uint8_t diff = 0;
for (size_t i = 0; i < MESH_CRYPTO_TAG_LEN; i++) {
  diff |= (calcTag[i] ^ tagPtr[i]);
}
if (diff != 0) return false;
```

Un programador principiante usaría `memcmp(calcTag, tagPtr, 8) != 0`. Pero `memcmp` se detiene en el primer byte que falla: si falla en el byte 0 tarda `0.1 µs`, y si acierta los primeros 7 bytes tarda `0.8 µs`. Un atacante sofisticado puede medir cuánto tarda en responder el microcontrolador para adivinar el sello byte por byte (*Timing Side-Channel Attack*). En cambio, nuestro ciclo con `^` (`XOR`) y `|=` (`OR`) **recorre siempre los 8 bytes exactamente en el mismo número de ciclos de reloj**, sin importar dónde esté el error!

---

## 2.4 Seguridad Física del Silicio `ESP32-S3`: `OTA` Protegido vs `eFuses`

Un sistema ciberfísico en campo enfrenta dos vectores de ataque al código: **inalámbrico** (alguien intentando subirle un firmware malicioso por Wi-Fi) y **físico** (alguien abriendo la carcasa y conectando un cable USB con `esptool.py` para extraer tu código compilado o borrarlo).

1. **Defensa Inalámbrica Activa en `v3.3` (`POST /api/admin/ota`):**
   El endpoint de actualización remota (`web_ui.cpp`) exige **doble validación** antes de abrir la partición Flash (`Update.begin()`): un token de sesión activo con rol `ROLE_ADMIN` **y** la verificación explícita de `cfg.adminPass` (`Landivar2026` o la nueva clave configurada). Además, `/api/login` cuenta intentos fallidos (`g_loginFails`) y tras `5 errores` bloquea el acceso durante `30 segundos` (`HTTP 429`).
2. **Defensa Física en Silicio para Producción Final (`eFuses` — Por qué no debe activarse durante prototipado):**
   Dentro del chip `ESP32-S3` existen **fusibles microscópicos de un solo disparo (`eFuses`)** [7]. Cuando un bit de `eFuse` se quema de `0` a `1` mediante un pulso interno de corriente, **jamás puede volver a `0` en toda la vida del chip**:
   - **`Flash Encryption` (`AES-XTS` de 256 bits):** Quema una llave secreta en un bloque de `eFuse` inaccesible por software. El controlador SPI cifra automáticamente todo lo que se escribe en los `16 MB` de Flash y lo descifra al vuelo al ejecutar instrucciones. Si un atacante conecta el chip por USB y ejecuta `esptool.py read_flash`, solo descarga ruido cifrado inútil.
   - **`Secure Boot v2` (`RSA-3072`):** Quema en `eFuse` el hash SHA-256 de tu llave pública. En cada encendido, la memoria `ROM` de fábrica verifica la firma digital del firmware antes de arrancar: ningún código sin tu llave privada `.pem` puede ejecutarse jamás.
   - **Regla de oro de ingeniería:** Durante tu etapa universitaria de pruebas y expansión de sensores, **mantén los `eFuses` vírgenes** para poder reprogramar libremente desde Arduino IDE por USB, y reserva el quemado de `eFuses` exclusivamente para unidades definitivas cerradas.

---

## 2.5 Anatomía Física y Lógica de las 4 Memorias del Nodo Semilla

Uno de los conceptos que más confunde al iniciar microcontroladores es *"¿dónde viven mis variables, dónde vive mi código y por qué hay NVS, LittleFS, PSRAM y MicroSD?"*. En tu placa **`ESP32-S3-WROOM-1 (N16R8)`** conviven **4 tecnologías físicas distintas de memoria**:

| Memoria | Tamaño en tu Placa | Física del Bit | ¿Se borra sin batería? | Velocidad y Desgaste | Qué guarda `Semilla v3.3` aquí |
|---|---:|---|---|---|---|
| **1. `SRAM` Interna** | `512 KB` (`~327 KB` libres para datos) | **6 transistores CMOS** formando un biestable (*flip-flop* estático). | **SÍ (Volátil)** | Ultrarrápida (`4.1 ns` a `240 MHz`). **Desgaste CERO** (infinitas escrituras). | Variables C++, pilas (*stacks*) de las 3 tareas `FreeRTOS`, colas de paquetes `qTx`/`qRxRaw` y tabla de vecinos en vivo. |
| **2. `OPI PSRAM`** | `8 MB` (`N16R8` -> `R8`) | **1 transistor + 1 micro-capacitor (`DRAM`)** conectado por bus Octal de 8 hilos (`GPIO 35..37`). | **SÍ (Volátil)** | Muy rápida (`~80–120 MB/s`), requiere refresco periódico automático. **Desgaste CERO**. | Reserva masiva para buffers grandes de red/TLS futuros sin ahogar la `SRAM` interna. |
| **3. `NOR Flash` SPI** | `16 MB` (`N16R8` -> `N16`) | **MOSFET de compuerta flotante** (atrapa electrones por efecto túnel a través de óxido aislante). | **NO (Permanente)** | Lectura rápida, escritura lenta por bloques de `4 KB`. **Se desgasta tras `~100,000` borrados por sector**. | Dividida en **Particiones**:<br>• **`3 MB APP`:** Todo el binario compilado (`1.44 MB`) + la App Web comprimida en `PROGMEM`.<br>• **`NVS` (`"semilla3"`):** Configuración rápida clave-valor (ID del nodo, nombre, políticas, claves).<br>• **`LittleFS` (`9.9 MB`):** Sistema de archivos con nivelación de desgaste (*wear-leveling*) para cola `/buffer.bin`, `/users.bin` y `/msgs.bin` en nodos sin SD. |
| **4. `NAND Flash` (`MicroSD`)** | `4 GB` o `32 GB` (`SDHC`) | Arreglos densos `NAND` de compuerta flotante con controlador propio dentro de la tarjeta SD. | **NO (Permanente y extraíble)** | Conectada por **`SD_MMC` 1-bit a `20 MHz`** (`GPIO 38/39/40`), formato **`FAT32`**. | Presente en **1 solo nodo (`SD Hub`)**: respaldo masivo `/semilla/users.bin`, `/semilla/msgs.bin` e histórico científico `/semilla/telemetry.csv`. |

### ¿Por qué antes de añadir `BLE` cabía en la partición normal y luego exigimos `16M Flash (3MB APP / 9.9MB FATFS)`?
Por defecto, Arduino IDE divide la Flash pensando en placas pequeñas de `4 MB`, asignando solo **`1.31 MB`** para el programa (`APP`). Al activar simultáneamente la pila Wi-Fi + ESP-NOW + criptografía `mbedTLS` + la pila completa `Bluedroid Bluetooth LE` + drivers `SD_MMC` y `LittleFS`, el ejecutable compilado mide **`1.44 MB` (`1,443,543 bytes`)**: desbordaría `1.31 MB`, pero ocupa apenas el **`45 %`** de la partición de **`3.0 MB`** que aprovecha tus `16 MB` reales de Flash!

### Cómo funciona la Cola Persistente *Store-and-Forward* (`headIdx` y `tailIdx`)
Cuando un nodo sensor toma una medición pero todos sus vecinos están temporalmente apagados, `storageBuffer()` escribe el registro al final de `/buffer.bin` incrementando el índice **`tailIdx`** (la cola de la fila). Cuando la red vuelve, `meshTick()` lee el registro más antiguo apuntado por **`headIdx`** (la cabeza de la fila, guardada en `/head.idx`), lo retransmite con la bandera `[diferido]` (`MFLAG_REPLAYED`) y avanza `headIdx++`. Cuando `headIdx == tailIdx`, todo lo pendiente ya fue entregado y el archivo se limpia para no gastar espacio.

---

## 2.6 `Bluetooth Low Energy (BLE)` y el Secreto de Compartir Una Sola Antena

### ¿Por qué creamos el Puente `BLE` en lugar de usar solo el Wi-Fi del ESP32?
Cuando tu teléfono se conecta al Wi-Fi `Semilla-1` (`192.168.4.1`), iOS y Android cambian su ruta de red predeterminada hacia el ESP32; como el ESP32 es una red aislada sin router, el teléfono pierde momentáneamente WhatsApp o internet móvil mientras estás conectado a ese Wi-Fi. En cambio, **`Bluetooth Low Energy (BLE)`** es un canal de corto alcance paralelo a la interfaz de red IP: **tu celular mantiene su Wi-Fi de casa o su 4G/5G intactos mientras conversa con el nodo Semilla por Bluetooth**.

### Cómo funciona `BLE GATT` por dentro (`ble_bridge.cpp`)
A diferencia del Bluetooth clásico de audífonos (que abre un tubo continuo de audio), **`BLE`** funciona como un **tablero de casilleros llamado `GATT` (*Generic Attribute Profile*)**, identificados por números universales de 128 bits (`UUID`). Nosotros implementamos el estándar industrial **Nordic UART Service**:

- **Servicio Principal (`6E400001-B5A3-F393-E0A9-E50E24DCCA9E`):** La "oficina" de Semilla dentro del Bluetooth del ESP32-S3.
- **Casillero de Entrada `RX` (`6E400002-...`, propiedad `WRITE / WRITE_NR`):** Aquí la App del teléfono escribe peticiones de texto terminadas en salto de línea `\n`, con el formato:
  `REQ|<idPeticion>|<rutaAPI>|<tokenSesion>|<parametros>\n`
  *(Ejemplo real: `REQ|7|/api/msg|A91F...|t=Hola+malla&to=&sos=0\n`)*.
- **Casillero de Salida `TX` (`6E400003-...`, propiedad `NOTIFY` + Descriptor `CCCD 0x2902`):** El teléfono no tiene que estar preguntando si ya hay respuesta; al activar el interruptor `0x2902` (*Client Characteristic Configuration Descriptor*), cada vez que el ESP32 tiene lista la respuesta JSON, toca el timbre (`notify()`) empujando fragmentos de **`180 bytes`** separados `10 ms` hasta completar la línea:
  `RES|7|200|{"ok":true}\n`
- **Negociación `MTU = 512`:** Por defecto `BLE 4.0` solo permitía `20 bytes` útiles por paquete (lo que haría lentísimo enviar el JSON del dashboard). Al negociar **`MTU = 512 bytes`** (`BLEDevice::setMTU(512)` en ESP32 y `g.requestMtu(512)` en `SemillaBlePlugin.java`), enviamos bloques de `180 bytes` por notificación, refrescando toda la App con fluidez instantánea.

### El Reto Físico de Coexistencia: 3 Protocolos en 1 Sola Antena de `2.4 GHz`
Mira tu placa `ESP32-S3`: **solo tiene UNA antena impresa de `2.4 GHz`**, pero le estamos pidiendo hacer tres cosas a la vez en la misma banda de `2.4 GHz`:
1. Emitir y atender clientes Wi-Fi en el Access Point **`Semilla-X`** (`Canal 6 = 2437 MHz`).
2. Escuchar y transmitir paquetes de malla **`ESP-NOW`** (`Canal 6 = 2437 MHz`).
3. Mantener una conexión **`Bluetooth BLE`** saltando entre 40 canales de `2402` a `2480 MHz`!

Si el módem Wi-Fi acaparara el amplificador de antena el 100 % del tiempo (`WIFI_PS_NONE`), el Bluetooth jamás podría escuchar ni responder y se desconectaría al instante. Por eso en `transport_espnow.cpp` y `Semilla_v2_ESPNOW.ino` se cumplen **dos leyes físicas del silicio de Espressif**:
1. **`esp_wifi_set_ps(WIFI_PS_MIN_MODEM)`:** Activa el **Árbitro Hardware de Coexistencia (`Coex Manager`)** del ESP32-S3, que multiplexa la antena en ranuras de milisegundos entre el módem Wi-Fi/ESP-NOW y el módem BLE sin tumbar ninguno de los dos enlaces.
2. **Orden estricto de arranque (`SoftAP` $\to$ `ESP-NOW` $\to$ `BLE`):** Fija primero el sintetizador de frecuencia primario de Wi-Fi en el Canal 6 antes de registrar los *callbacks* de `ESP-NOW` y antes de reservar la memoria DMA del controlador `Bluedroid BLE`.

---

[&larr; Capítulo 1: Física RF y Malla ESP-NOW](./Capitulo_01_Fundamentos_RF_y_Red_ESPNOW.md) · [Índice](./README.md) · [Siguiente: Capítulo 3 (Disección del Código) &rarr;](./Capitulo_03_Diseccion_Completa_del_Codigo.md)
