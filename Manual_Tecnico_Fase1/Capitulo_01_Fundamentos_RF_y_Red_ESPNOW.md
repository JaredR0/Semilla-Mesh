# Capítulo 1 — Física de Radiofrecuencia, Ondas, Decibelios (`dBm`) y Teoría Profunda de la Malla `ESP-NOW`

[&larr; Volver al Índice del Libro](./README.md) · [Siguiente: Capítulo 2 (Criptografía, Memorias y BLE) &rarr;](./Capitulo_02_Criptografia_Seguridad_y_BLE.md)

---

## 1.1 ¿Qué ocurre físicamente cuando un nodo transmite por radio?

Cuando un microcontrolador como el `ESP32-S3` envía un mensaje inalámbrico, dentro de su pin de antena genera una corriente alterna de **muy alta frecuencia**. Por las ecuaciones de Maxwell, toda corriente eléctrica que oscila rápidamente en un conductor (la antena) radia al espacio un campo eléctrico $\vec{E}$ y un campo magnético $\vec{B}$ acoplados que viajan a la velocidad de la luz ($c \approx 2.998 \times 10^8\text{ m/s}$ en el aire).

La propiedad geométrica más importante de cualquier onda de radio es su **longitud de onda ($\lambda$)**, es decir, la distancia física en metros entre dos crestas consecutivas de la onda:

$$\lambda = \frac{c}{f}$$

Comparemos las dos frecuencias que utiliza la arquitectura electrónica de **Semilla**:

1. **Banda de `2.4 GHz` (`ESP-NOW`, `Wi-Fi` y `Bluetooth BLE` en el Canal 6 = $2437\text{ MHz}$):**

   $$\lambda_{2.4\text{G}} = \frac{2.998 \times 10^8\text{ m/s}}{2.437 \times 10^9\text{ Hz}} = 0.1230\text{ m} = \mathbf{12.3\text{ cm}}$$

2. **Banda Sub-GHz de `915 MHz` (Transceptor `Semtech SX1276 LoRa` en América / Guatemala):**

   $$\lambda_{915\text{M}} = \frac{2.998 \times 10^8\text{ m/s}}{915 \times 10^6\text{ Hz}} = 0.3277\text{ m} = \mathbf{32.8\text{ cm}}$$

### ¿Por qué importa tanto $\lambda$ en la vida real?
- **Tamaño físico de la antena:** Una antena eficiente estándar (monopolo de cuarto de onda, $\lambda / 4$) mide $\approx 3.1\text{ cm}$ a `2.4 GHz` (por eso cabe impresa como una pista en zig-zag sobre la pequeña PCB del `ESP32-S3-WROOM-1`), mientras que a `915 MHz` mide $\frac{32.8\text{ cm}}{4} \approx \mathbf{8.2\text{ cm}}$ (multiplicada por el factor de velocidad del metal $\approx 0.95$, da los $7.8\text{–}8.2\text{ cm}$ del alambre o resorte helicoidal de tus módulos `SX1276`).
- **Atravesar paredes y árboles:** Cuando una onda choca contra un muro de concreto de $10\text{ cm}$ de espesor o contra ramas húmedas, para una onda de $\lambda = 12.3\text{ cm}$ (`2.4 GHz`) ese muro mide casi **una longitud de onda completa** (y además `2.4 GHz` está muy cerca de la resonancia dipolar de las moléculas de agua, la misma razón física por la que un horno microondas calienta a `2.45 GHz`). En cambio, para una onda de $\lambda = 32.8\text{ cm}$ (`915 MHz`), el mismo muro es mucho más delgado respecto a su onda y la absorción por humedad es drásticamente menor.

---

## 1.2 Entendiendo los Decibelios (`dB`) y los `dBm` sin memorizar a ciegas

En radiofrecuencia las potencias cambian en escalas gigantescas: un transmisor emite **decenas de milivatios ($10^{-2}\text{ W}$)**, pero tras cruzar dos paredes a la antena receptora le llegan **picovatios ($10^{-12}\text{ W}$, una billonésima de vatio)**. Restar o multiplicar tantos ceros sería impráctico, por lo que en ingeniería electrónica usamos una escala logarítmica:

### Diferencia crucial: `dBm` (potencia absoluta) vs `dB` (ganancia o pérdida relativa)

1. **`dBm` mide POTENCIA REAL respecto a $1\text{ milivatio (1 mW)}$:**

   $$P_{[\text{dBm}]} = 10 \cdot \log_{10}\left(\frac{P_{[\text{mW}]}}{1\text{ mW}}\right) \qquad \Longleftrightarrow \qquad P_{[\text{mW}]} = 10^{\left(\frac{P_{[\text{dBm}]}}{10}\right)}$$

   - Si $P = 1\text{ mW} \implies 10\log_{10}(1) = \mathbf{0\text{ dBm}}$ *(ojo: `0 dBm` NO es cero potencia, es exactamente `1 mW`!)*.
   - **Valores positivos (`+dBm`)** son potencias mayores a `1 mW`: en `transport_espnow.cpp` configuramos el ESP32-S3 a **`+19.5 dBm`**, que equivale físicamente a:

     $$P_{\text{TX}} = 10^{19.5 / 10} = 10^{1.95} \approx \mathbf{89.1\text{ mW}}$$

   - **Valores negativos (`-dBm`)** son fracciones muy pequeñas de `1 mW` (lo que mide el receptor como **`RSSI`**, *Received Signal Strength Indicator*):

     | Lectura `RSSI` en la App Semilla | Potencia Física en la Antena Receptora | Estado del Enlace en `2.4 GHz` |
     |---:|---:|---|
     | **`-40 dBm`** | $0.0001\text{ mW} = 100\text{ nW}$ | Nodos a $\sim 1\text{ m}$ de distancia libre. |
     | **`-60 dBm`** | $1\text{ nW}$ ($10^{-9}\text{ W}$) | Señal **Excelente** (azul). |
     | **`-70 dBm`** | $0.1\text{ nW} = 100\text{ pW}$ | Señal **Óptima** (verde) para instalar. |
     | **`-80 dBm`** | $0.01\text{ nW} = 10\text{ pW}$ | Señal en **Límite** (amarillo, tras 2 paredes de concreto). |
     | **`-98 dBm`** | $0.158\text{ pW}$ ($1.58 \times 10^{-13}\text{ W}$) | **Sensibilidad límite** del ESP32-S3 a `1 Mbps`. |

2. **`dB` (sin la "m") mide una RELACIÓN (cuánto se amplificó o cuánto se perdió en el camino):**
   - Regla de oro para cálculo mental rápido en laboratorio:
     - **`+3 dB`** = el **doble** de potencia ($\times 2$). **`-3 dB`** = la **mitad** de potencia ($\div 2$).
     - **`+10 dB`** = **10 veces más** potencia ($\times 10$). **`-10 dB`** = **10 veces menos** potencia ($\div 10$).
     - **`-20 dB`** = **100 veces menos** potencia ($\div 100$). Por ejemplo, una pared de concreto gruesa atenúa típicamente entre `10 dB` y `15 dB` a `2.4 GHz` (deja pasar solo entre el $3\%$ y el $10\%$ de la energía incidente).

### ¿Qué es el Presupuesto de Enlace (*Link Budget*)?
Es simplemente **"cuántos `dB` de pérdida total puede aguantar la señal antes de volverse indetectable para el receptor"**:

$$\text{Link Budget [dB]} = P_{\text{TX [dBm]}} - S_{\text{RX,mín [dBm]}}$$

- En nuestro `ESP-NOW` optimizado: $19.5\text{ dBm} - (-98.0\text{ dBm}) = \mathbf{117.5\text{ dB}}$.
- En el radio `LoRa SX1276` (`915 MHz`): $+20.0\text{ dBm} - (-148.0\text{ dBm}) = \mathbf{168.0\text{ dB}}$.
  Esos **$50.5\text{ dB}$ extra** significan que el `SX1276` puede decodificar una señal **$10^{5.05} \approx 112,200$ veces más débil** que el Wi-Fi!

---

## 1.3 Ruido Térmico, Modulación `DSSS 1 Mbps` y Ecuación de Distancia en Metros

### ¿Por qué el receptor no puede escuchar señales infinitamente débiles?
Porque todos los átomos de cobre y silicio a temperatura ambiente ($T \approx 290\text{ K} \approx 17\text{ }^\circ\text{C}$) vibran térmicamente, agitando los electrones y generando un voltaje aleatorio inevitable llamado **Ruido Térmico de Johnson-Nyquist** ($N = k_B \cdot T \cdot BW$). A mayor ancho de banda ($BW$, qué tan rápido quieres mandar bits), entra más ruido al receptor.

### ¿Por qué forzamos `WIFI_PHY_RATE_1M_L` (`802.11b DSSS 1 Mbps`) en `transport_espnow.cpp`?
Una red Wi-Fi casera transmite videos usando modulación `OFDM 64-QAM` (`54–150 Mbps`), donde empaqueta 6 bits en cada cambio sutil de amplitud y fase; requiere una señal fuertísima (`RSSI > -68 dBm`), y al alejarte se corta de golpe.

En Semilla nuestros paquetes miden como máximo **`250 bytes` (`2000 bits`)**. Incluso a la velocidad más lenta de **`1 Mbps`**, enviar un paquete completo toma apenas:

$$t_{\text{aire}} = \frac{2000\text{ bits}}{1 \times 10^6\text{ bits/s}} = \mathbf{2.0\text{ milisegundos}}$$

Por eso, en `transport_espnow.cpp` (líneas 107–113) configuramos la capa física del ESP32-S3 en **`802.11b DSSS` (*Direct-Sequence Spread Spectrum*) a `1 Mbps`**:
- Cada `1` o `0` lógico no se envía como un solo pulso frágil, sino multiplicado por una **secuencia de Barker de 11 chips** (`+1, -1, +1, +1, -1, +1, +1, +1, -1, -1, -1`).
- El receptor correlaciona esos 11 pulsos juntos: aunque el ruido o el rebote en una pared deformen 3 o 4 chips, la suma matemática recupera el bit original limpio hasta **`-98 dBm`**, dándole a tus nodos el máximo alcance físico posible en `2.4 GHz`.

### Ejemplo Resuelto Paso a Paso: Cómo Calcula la App los Metros entre Dos Nodos
A medida que una onda se aleja de la antena, su energía se reparte sobre una esfera cada vez más grande ( en el vacío cae con $1/d^2$, es decir, $20\log_{10}(d)$; con obstáculos y paredes cae con $1/d^n$, es decir, $10\cdot n \cdot \log_{10}(d)$ [6]):

$$\text{RSSI}(d) = P_{1\text{m}} - 10 \cdot n \cdot \log_{10}(d)$$

Supongamos el caso real que probaste en tu casa: dos nodos `ESP32-S3` con **paredes de concreto (`Entorno: Paredes`, $n = 3.1$)**, potencia a 1 metro $P_{1\text{m}} = -40\text{ dBm}$, y el Modo Administrador mide un promedio de **`RSSI = -62 dBm`**. Despejamos $d$ tal como lo hace `estMeters()` en `app.js`:

1. Pérdida ocurrida después del primer metro: $\Delta P = P_{1\text{m}} - \text{RSSI} = -40 - (-62) = 22\text{ dB}$.
2. Dividimos entre $10 \cdot n = 10 \times 3.1 = 31$: $\frac{22}{31} = 0.7097$.
3. Elevamos en base 10:

   $$d = 10^{0.7097} \approx \mathbf{5.1\text{ metros}}$$

¡Fíjate cómo coincide exactamente con los **`~5 metros` con dos paredes de concreto** que mediste físicamente en tus pruebas! *(Por supuesto, como las paredes no son idénticas en todas las direcciones, siempre se reporta como distancia estimada `~5.1 m`; si sales a un patio despejado y cambias el botón en Admin a `Entorno: Abierto` con $n = 2.2$, esos mismos `-62 dBm` equivalen a $10^{22/22} = 10.0\text{ metros}$).*

---

## 1.4 Las Capas de Red y por qué `ESP-NOW` es Instantáneo

En cursos de redes aprenderás el **Modelo OSI / TCP-IP**. Cuando abres una página web normal por Wi-Fi, ocurren todas estas capas pesadas:
1. **Capa 1 (`PHY`):** Ondas de radio `2.4 GHz`.
2. **Capa 2 (`MAC / Enlace`):** Direcciones físicas `MAC` de 6 bytes (`AA:BB:CC:DD:EE:FF`) y tramas `IEEE 802.11`. *(En Wi-Fi normal, asociarse al router y negociar WPA2 tarda `1 a 4 segundos`)*.
3. **Capa 3 (`Red / IP`):** Pedir una dirección `IP` (`192.168.x.x`) por `DHCP`.
4. **Capa 4 (`Transporte / TCP`):** *Three-way handshake* (`SYN`, `SYN-ACK`, `ACK`) antes de mandar un solo dato.

**¿Qué hace `ESP-NOW`?** Elimina las Capas 3 y 4 y elimina la asociación Wi-Fi de la Capa 2 [3]:
- Empaqueta nuestros bytes directamente dentro de una **trama administrativa de Acción `IEEE 802.11` (`Categoría 0x7F`, OUI de Espressif `18:FE:34`)** [5] y la dispara al aire en **menos de `3 milisegundos`**.
- No necesita router, no necesita servidor DHCP, y si un nodo se apaga y enciende, vuelve a hablar con toda la malla en el primer milisegundo en que arranca.

---

## 1.5 ¿Por qué fallaba `nRF24L01+` (`RF24Mesh`) y cómo funciona nuestra Malla Sin Maestro?

### El Defecto de Arquitectura del Prototipo Inicial (`RF24Mesh`)
En la librería `RF24Mesh` [2] usada con los módulos `nRF24L01+`:
- El sistema imita un árbol telefónico antiguo: **obliga a que exista un único nodo con `NODE_ID = 0` ("Maestro")**.
- Cuando el Nodo 2 o el Nodo 3 encienden, no pueden hablar entre sí hasta que contactan al Nodo 0 y este les asigna una dirección octal temporal (ej. `01`, `011`, `021`).
- **¿Qué ocurría en tus pruebas de CONESCAPAN?**
  1. Si el Nodo 0 perdía energía o quedaba detrás de una pared gruesa, **toda la red colapsaba** aunque los Nodos 2, 3 y 4 estuvieran a un metro entre sí.
  2. El `nRF24L01+` solo acepta **`32 bytes`** por paquete físico [1]: cualquier mensaje largo debía partirse en muchos pedacitos; si se perdía un solo fragmento de 32 bytes por ruido, el mensaje entero desaparecía en algunos nodos.

### Cómo `Semilla v3.3` Logra Independencia Total entre Nodos
En `Semilla_v2_ESPNOW` **todos los ESP32-S3 tienen exactamente el mismo código compilado** (`NODE_ID = 0` en `config.h`, donde `0` ahora significa *"calcúlalo tú solo automáticamente"*). Veamos las tres piezas matemáticas que hacen posible que ningún nodo mande sobre los demás:

#### Pieza 1: Autodireccionamiento desde la `MAC` de Fábrica + Memoria `NVS`
Todo chip `ESP32-S3` sale de la fábrica de Espressif con una dirección `MAC` de 6 bytes grabada con láser/fusibles internos (`g_myMac[0..5]`). El último byte (`g_myMac[5]`, un número entre `0` y `255`) varía entre cada placa que compras. En `meshInitIdentity()` (`mesh_net.cpp`):

```cpp
uint8_t defaultId = 1 + (g_myMac[5] % 250);
```
- El operador `% 250` (residuo de dividir entre 250) da un número entre `0` y `249`; al sumarle `1`, obtenemos garantizado un ID válido en el rango **`1 a 250`**.
- El número **`255` (`0xFF`)** queda reservado para significar **"Mensaje para TODOS (*Broadcast*)"**.
- Si luego entras desde tu celular al **Modo Administrador** y dices *"quiero que este ESP32 sea oficialmente el Nodo #1 — Entrada"*, ese `#1` se guarda en la memoria permanente `NVS` de ese chip (`nodeIdOverride`) y desde ese día siempre arrancará como `#1`.

#### Pieza 2: El Problema del Reinicio y la Tupla `(originId, bootId, seq)`
Imagina que el **Nodo #3** lleva media hora encendido y ya mandó los paquetes `seq = 1, 2, ..., 50`. Todos sus vecinos guardaron en su memoria reciente: *"ya vi los paquetes 1 al 50 del Nodo #3"*.
De pronto alguien desconecta y vuelve a conectar la batería del Nodo #3. Al reiniciar, su contador `seq` vuelve a empezar en **`1`**!
- **Si solo usáramos `(originId, seq)`:** Los vecinos dirían *"¿Paquete #1 del Nodo #3? ¡Ese ya lo vi hace media hora, es repetido, lo tiro a la basura!"* — y el Nodo #3 quedaría mudo hasta llegar al paquete 51.
- **Nuestra solución ingenieril (`bootId`):** Cada vez que el ESP32-S3 enciende, lee ruido térmico real de su hardware (`esp_random()`) y genera un número de sesión de 16 bits (`1` a `65535`), por ejemplo `bootId = 0x8F2A`. Al reiniciarse saca otro distinto, por ejemplo `bootId = 0x31C4`.
- Así, la huella dactilar única de cada paquete en toda la malla es la combinación de **3 números (5 bytes en total)**:

  $$\text{Huella Única} = (\underbrace{\text{originId}}_{\text{¿Quién lo creó?}}, \; \underbrace{\text{bootId}}_{\text{¿En qué encendido?}}, \; \underbrace{\text{seq}}_{\text{¿Qué número de mensaje?}})$$

---

## 1.6 Cómo Viajan los Paquetes por Múltiples Saltos sin Causar una "Tormenta de Radio"

Supongamos tres nodos en línea: **`Nodo 1` $\longleftrightarrow$ `Nodo 2` $\longleftrightarrow$ `Nodo 3`**, donde el `Nodo 1` y el `Nodo 3` están demasiado lejos para escucharse directo, pero ambos escuchan al `Nodo 2`.

Cuando el `Nodo 1` transmite un mensaje de chat en *broadcast* (`FF:FF:FF:FF:FF:FF`), ocurre el mecanismo de **Inundación Controlada (*Controlled Flooding*)** [8]:

1. **Emisión en `Nodo 1`:** Crea el paquete con `originId = 1`, `lastHopId = 1`, `ttl = 4` (*Time-To-Live*: máximo 4 saltos de vida), `hops = 0` y `seq = 12`. Lo guarda en su propia tabla de paquetes vistos (`g_dedup`) y lo transmite por radio.
2. **Recepción y Retransmisión inteligente en `Nodo 2`:**
   - El `Nodo 2` recibe la trama, verifica su sello criptográfico `AES-256-GCM`, revisa `g_dedup` y ve que `(1, bootId, 12)` es **nuevo**.
   - Lo guarda en su pantalla/historial local y revisa si debe ayudar a retransmitirlo: ¿tiene activado el permiso `POL_RELAY`? **Sí**. ¿Le queda vida al paquete (`ttl > 1`)? **Sí (`4 > 1`)**.
   - **¿Por qué NO lo retransmite en ese mismo microsegundo?** Porque si hubiera un `Nodo 4` también al lado del `Nodo 1`, tanto el `Nodo 2` como el `Nodo 4` transmitirían exactamente al mismo tiempo y sus ondas chocarían destruyéndose en el aire!
   - Por eso el `Nodo 2` modifica únicamente los 3 campos de salto (`ttl = 3`, `hops = 1`, `lastHopId = 2`) y agenda el paquete en una sala de espera (`g_fwd[]`) con un **retardo aleatorio (*Relay Jitter*) de entre `18 y 55 ms`** (o `8 a 25 ms` si es una alerta urgente `SOS`).
3. **Doble efecto mágico cuando el `Nodo 2` retransmite:**
   - **Hacia adelante (`Nodo 3`):** El `Nodo 3` recibe el paquete (¡aunque nunca escuchó al `Nodo 1`!), ve que llegó con `hops = 1` a través de `lastHopId = 2` (`via #2` en el mapa de Topología de la App) y envía de regreso un paquete corto de confirmación **`PKT_ACK`** destinado a `dstId = 1`.
   - **Hacia atrás (`Nodo 1` — *Passive ACK*):** Como la radio viaja en todas direcciones, el propio `Nodo 1` también escucha al `Nodo 2` retransmitiendo su paquete `(originId == 1)`. En ese mismo instante, sin gastar un solo paquete extra, el `Nodo 1` ya sabe que su mensaje salió vivo a la malla y marca la primera palomita **`✓ En malla`** (`MSG_IN_MESH`). Milisegundos después, cuando regresa el `PKT_ACK` del `Nodo 3`, marca la doble palomita **`✓✓ Entregado`** (`MSG_DELIVERED`)!

---

## 1.7 Calidad de Servicio (`QoS`): Por qué una Alerta `SOS` Nunca Hace Fila Detrás de un Sensor

En una red real conviven datos rutinarios (temperatura cada `6 s`, *beacons* de presencia cada `4 s`) con mensajes humanos y emergencias críticas. Si hubiera una sola fila de salida (*FIFO*), una ráfaga de sincronización de 15 mensajes antiguos retrasaría un botón de emergencia `SOS` o una orden urgente del Administrador.

Por ello, `Semilla v3.3` implementa **Planificación por Prioridad Estricta de 3 Colas (`Strict Priority Queuing`)**:

| Cola FreeRTOS | Nivel `QoS` | Capacidad | Qué paquetes viajan aquí | Política de Confiabilidad |
|---|---|---:|---|---|
| **`qTx[0]`** | `QOS_CRITICAL (0)` | `6 tramas` | Botón de emergencia **`SOS`** y comandos remotos **`PKT_ADMIN_CMD`**. | **Sale primero siempre.** Solicita `ACK` obligatorio y reintenta hasta **`4 veces`** (`QOS_SOS_RETRIES`) cada `~450 ms`. |
| **`qTx[1]`** | `QOS_HIGH (1)` | `10 tramas` | Mensajes de **`Chat General`**, **`Mensajes Privados (DM)`**, **`PKT_ACK`**, `Ping/Pong`, `UserSync` y `TimeSync`. | Sale solo si `qTx[0]` está vacía. Chat y DM piden `ACK` y reintentan hasta **`3 veces`** (`QOS_CHAT_RETRIES`). |
| **`qTx[2]`** | `QOS_NORMAL (2)` | `14 tramas` | Lecturas periódicas de sensores (`PKT_TELEMETRY`), anuncios `PKT_BEACON` y goteo de respaldo SD. | Sale cuando no hay tráfico crítico ni humano esperando (*Best-Effort* + respaldo *Store-and-Forward*). |

### Cálculo de la Métrica `PDR` (*Packet Delivery Ratio*) que ves en Admin
Cada vez que el hardware Wi-Fi del ESP32-S3 transmite una trama física, el silicio dispara el callback `onEspNowSent(status)` reportando si la transmisión física fue exitosa (`txOk++`) o si falló por canal ocupado/error (`txFail++`). La **Tasa de Entrega de Paquetes (`PDR`)** se calcula como:

$$\text{PDR [\%]} = \frac{N_{\text{txOk}}}{N_{\text{txOk}} + N_{\text{txFail}}} \times 100\%$$

Mientras que en el **Modo Instalación (*Site-Survey*)**, el `PDR` es todavía más exigente porque mide **éxito de ida y vuelta real** sobre las últimas 20 sondas enviadas ($\frac{\text{respuestas PONG recibidas}}{\text{sondas PING enviadas}} \times 100\%$), garantizando que un punto marcado en verde tenga comunicación bidireccional comprobada.

---

[&larr; Volver al Índice del Libro](./README.md) · [Siguiente: Capítulo 2 (Criptografía, Memorias y BLE) &rarr;](./Capitulo_02_Criptografia_Seguridad_y_BLE.md)
