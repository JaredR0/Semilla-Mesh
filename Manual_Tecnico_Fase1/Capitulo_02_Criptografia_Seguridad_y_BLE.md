# Capítulo 2 — Criptografía Aplicada (`AES-256-GCM`), Física de Memorias (`SRAM`, `PSRAM`, `Flash`, `FAT32`) y Coexistencia `Bluetooth BLE`

[&larr; Capítulo 1: Física RF y Malla ESP-NOW](./Capitulo_01_Fundamentos_RF_y_Red_ESPNOW.md) · [Índice](./README.md) · [Siguiente: Capítulo 3 (Disección del Código) &rarr;](./Capitulo_03_Diseccion_Completa_del_Codigo.md)

---

## 2.1 Modelo de Amenazas en Redes Inalámbricas Abiertas y Fundamentos desde Lógica Digital (`XOR`)

### (a) Intuición Física: El Canal Radioeléctrico como Medio No Confinado
Cuando conectas dos microcontroladores mediante una pista de cobre en un circuito impreso, un atacante necesita acceso físico directo con puntas de osciloscopio o un analizador lógico para espiar los bits. En cambio, como demostramos en el Capítulo 1, cada trama `ESP-NOW` irradia desde la antena impresa del `ESP32-S3` a `+19.5 dBm` ($\approx 89.1\text{ mW}$) como una onda electromagnética esférica a $f_c = 2437\text{ MHz}$ (`Canal 6`). Esa energía atraviesa muros de ladrillo y concreto hacia la calle o aulas vecinas [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[23]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

En el protocolo `IEEE 802.11-2020` [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), `ESP-NOW` encapsula nuestros datos dentro de **tramas de gestión de acción específicas del fabricante (*Vendor-Specific Action Frames*, OUI `18:FE:34`)** [[3]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) dirigidas en nuestro diseño a la dirección MAC de difusión `FF:FF:FF:FF:FF:FF`. Aunque el estándar `ESP-NOW` contempla cifrado CCMP por pares unicast, dicho mecanismo de hardware en la tabla de *peers* del `ESP32-S3` tiene dos limitaciones fatales para una malla ad-hoc sin maestro:
1. Soporta un número muy reducido de pares cifrados simultáneos en RAM de radio y **no cifra tramas *broadcast*** (`peer.encrypt = false` en `transport_espnow.cpp`, línea 93).
2. Sin protección en capa de red, cualquier computadora portátil a 60 metros con una tarjeta Wi-Fi en **modo monitor / promiscuo** (*Wireshark*, `tcpdump`, `airmon-ng`) captura cada byte del aire, y cualquier otro `ESP32` barato podría transmitir tramas falsificadas en el Canal 6.

### Matriz de los 6 Ataques Reales y su Neutralización en `Semilla v3.3`

En ingeniería de seguridad ciberfísica no se diseña "a ciegas", sino a partir de un **Modelo de Amenazas (*Threat Model*)** concreto. La Tabla 2.1 documenta los seis ataques reales contra una red malla autónoma en campus o campo rural y la contramedida exacta implementada en `Semilla v3.3`:

| # | Vector de Ataque Real | Mecánica Física / Protocolaria del Atacante | Defensa Exacta en `Semilla v3.3` (Archivo y Mecanismo) |
|---|---|---|---|
| **1** | ***Sniffing / Eavesdropping* en modo promiscuo** | Tarjeta `802.11` en modo monitor en `2437 MHz` captura tramas `ESP-NOW` para leer carnets, mensajes privados (`DM`) o telemetría. | **Confidencialidad `AES-256-GCM`** (`crypto_mesh.cpp`): todo payload viaja cifrado con llave de `256 bits` + `Nonce` único de `96 bits` alimentado por `TRNG` físico (`msgToken` de `32 bits`). |
| **2** | **Inyección de paquetes falsos (*Packet Spoofing*)** | Un `ESP32` intruso transmite un `PKT_CHAT` con `isSos = 1` o un `PKT_ADMIN_CMD` con `ACMD_REBOOT` fingiendo ser `originId = 1`. | **Autenticación `GHASH` (`authTag` de `64 bits`)** + secreto `MESH_ADMIN_SECRET = 0x53454D33UL`. Sin la llave `g_aesKey`, la probabilidad de acertar el sello es $2^{-64}$; el paquete muere en `cryptoMeshOpen()` (`g_stats.authFailed++`). |
| **3** | **Alteración *Bit-Flipping* en tránsito** | Un nodo malicioso captura una trama válida en el aire, invierte bits específicos de la cabecera (ej. `flags |= MFLAG_IS_SOS` o cambia `originId`) o del texto cifrado y la retransmite. | **`AAD` Inmutable de `11 bytes` + Polinomio `GHASH` en $GF(2^{128})$** [[9]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): alterar **1 solo bit** de los `11 B` protegidos de `MeshHeader` o del payload cifrado invalida el `authTag` antes de procesar el paquete. |
| **4** | **Ataque de Repetición (*Replay Attack*)** | El atacante graba una trama cifrada auténtica (ej. una alerta `SOS` o comando `Admin` legítimo de hace 10 minutos) y vuelve a inyectarla tal cual al aire (su `authTag` sigue siendo matemáticamente válido). | **Caché Circular de Deduplicación `g_dedup[128]`** (`mesh_net.cpp`, línea 227) sobre la tupla `(originId, bootId, seq)`. `g_myBootId` cambia aleatoriamente por `TRNG` en cada encendido y `seq` avanza `1..65535`: toda copia repetida es descartada (`g_stats.dupDropped++`). |
| **5** | **Fuerza bruta de credenciales (`HTTP / BLE`)** | Un script automatizado conectado al Wi-Fi `Semilla-X` o vía `BLE` prueba miles de contraseñas por minuto contra `/api/login`. | ***Rate-Limiting* con ventana de bloqueo** (`web_ui.cpp`, líneas 38–39 y 367–386): tras `LOGIN_MAX_FAILS = 5` fallos se bloquea el endpoint durante `LOGIN_LOCKOUT_MS = 30000 ms` (`HTTP 429`), más `ADMIN_MOBILE_ONLY = 1` y tokens de sesión de `128 bits` (`esp_random()`). |
| **6** | **Firmware malicioso (`OTA`) o extracción física USB** | Intento de subir un `.bin` troyano por Wi-Fi a `/api/admin/ota`, o abrir la caja en campo y ejecutar `esptool.py read_flash` por el puerto USB-C. | **En aire:** `handleOtaUpload()` exige doble factor (`ROLE_ADMIN` activo + `cfg.adminPass` explícita). **En silicio para unidades cerradas:** arquitectura de `eFuses` OTP del `ESP32-S3` (`Flash Encryption AES-XTS` + `Secure Boot v2 RSA-3072`) [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). |

---

### (b) Álgebra Booleana de la Compuerta `XOR` ($\oplus$) y Teoría del Cifrado de Flujo

Toda la criptografía simétrica moderna se construye sobre el cuerpo finito binario de Galois $GF(2) = (\{0, 1\}, \oplus, \land)$, cuya operación aditiva módulo 2 es la compuerta digital **`XOR` (*Exclusive-OR*, símbolo $\oplus$ en álgebra y operador `^` bit a bit en C++)**:

$$
A \oplus B = (A + B) \bmod 2 = (A \land \neg B) \lor (\neg A \land B)
$$

Su tabla de verdad cumple cuatro axiomas algebraicos fundamentales que las compuertas `AND` y `OR` **no** poseen (pues `AND` con `0` y `OR` con `1` destruyen irreversiblemente la información de la otra entrada):

1. **Conmutatividad y Asociatividad:** $A \oplus B = B \oplus A$ y $(A \oplus B) \oplus C = A \oplus (B \oplus C)$.
2. **Elemento Neutro (`0`):** $A \oplus 0 = A$ (aplicar `XOR` con `0` deja el bit intacto).
3. **Inverso Aditivo Propio (*Self-Inverse*):** $A \oplus A = 0$ (cualquier bit o palabra de $N$ bits operada consigo misma se anula exactamente a cero).
4. **Balance Estadístico Perfecto (Teorema de Shannon [[22]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)):** Si $M \in \{0,1\}$ tiene cualquier distribución sesgada (por ejemplo, texto ASCII en español donde el bit más significativo casi siempre es `0`), pero el bit de llave $K \in \{0,1\}$ es uniforme e independiente con $P(K=1) = 0.5$, entonces el bit cifrado $C = M \oplus K$ tiene probabilidad exacta $P(C=1) = 0.5$ e información mutua nula con el mensaje sin la llave: $I(M; C) = 0$.

De los axiomas (1), (2) y (3) se deduce la **identidad de involución del cifrado de flujo (*Stream Cipher*)**: sea $M \in \{0,1\}^L$ un mensaje de $L$ bits y $S \in \{0,1\}^L$ un flujo cifrante (*keystream*) pseudoaleatorio de igual longitud:

$$
\text{Cifrado: } C = M \oplus S \qquad \Longrightarrow \qquad \text{Descifrado: } C \oplus S = (M \oplus S) \oplus S = M \oplus (S \oplus S) = M \oplus 0 = M
$$

### (c) Demostración Matemática y Traza Numérica de la Catástrofe del *Two-Time Pad*

¿Por qué un ingeniero **jamás** debe cifrar dos paquetes distintos $M_1$ y $M_2$ reutilizando el mismo flujo cifrante $S$ (error clásico de hacer `XOR` directo con una contraseña fija o repetir un `Nonce` en `AES-CTR`/`AES-GCM`)?

Supongamos que dos tramas viajan por el Canal 6 cifradas con el **mismo** flujo $S$:

$$
C_1 = M_1 \oplus S \qquad \text{y} \qquad C_2 = M_2 \oplus S
$$

Un atacante pasivo captura $C_1$ y $C_2$ con Wireshark y, **sin conocer $S$ ni la llave maestra**, calcula $C_1 \oplus C_2$:

$$
C_1 \oplus C_2 = (M_1 \oplus S) \oplus (M_2 \oplus S) = M_1 \oplus M_2 \oplus (S \oplus S) = M_1 \oplus M_2 \oplus 0 = M_1 \oplus M_2
$$

**¡El flujo secreto $S$ se cancela por completo!** Veamos una traza numérica real byte por byte con dos mensajes cortos de 3 caracteres ASCII en Semilla: $M_1 = \text{"SOS"}$ (`0x53, 0x4F, 0x53`) y $M_2 = \text{"SOL"}$ (`0x53, 0x4F, 0x4C`), cifrados erróneamente con un mismo flujo $S = [\text{0xA7}, \text{0x3C}, \text{0x91}]$:

```
Mensaje 1  M1 ("SOS") :  0x53 (01010011)   0x4F (01001111)   0x53 (01010011)
Flujo fijo S          :  0xA7 (10100111)   0x3C (00111100)   0x91 (10010001)
----------------------------------------------------------------------------
Cifrado 1  C1 = M1^S  :  0xF4 (11110100)   0x73 (01110011)   0xC2 (11000010)

Mensaje 2  M2 ("SOL") :  0x53 (01010011)   0x4F (01001111)   0x4C (01001100)
Flujo fijo S          :  0xA7 (10100111)   0x3C (00111100)   0x91 (10010001)
----------------------------------------------------------------------------
Cifrado 2  C2 = M2^S  :  0xF4 (11110100)   0x73 (01110011)   0xDD (11011101)

ATAQUE EN WIRESHARK   :
C1 ^ C2               :  0x00 (00000000)   0x00 (00000000)   0x1F (00011111)
Comprobacion M1 ^ M2  :  0x53 ^ 0x53=0x00  0x4F ^ 0x4F=0x00  0x53 ^ 0x4C=0x1F
```

Observa la gravedad del resultado:
1. Los dos primeros bytes dan `0x00`, revelándole al atacante al instante que ambos mensajes tienen caracteres idénticos en esas posiciones.
2. En textos reales en español o JSON/structurados (`ChatPayload` con carnets y espacios `' ' = 0x20`), al hacer `XOR` de un espacio (`0x20`) con cualquier letra ASCII se invierte únicamente el bit 5 (cambiando mayúscula por minúscula: `'A' ^ ' ' = 'a'`). Con la técnica de *crib dragging*, el atacante recupera ambos textos planos en segundos y luego obtiene $S = C_1 \oplus M_1$.
3. **Maleabilidad por *Bit-Flipping*:** Peor aún, en un cifrador `XOR` sin autenticación, si un atacante sabe que en el byte $k$ viaja `isSos = 0` (`0x00`) y altera a ciegas el texto cifrado sumándole $\Delta = \text{0x01}$ ($C'_k = C_k \oplus \text{0x01}$), al descifrar el receptor obtiene $M'_k = C'_k \oplus S_k = (M_k \oplus S_k \oplus \text{0x01}) \oplus S_k = M_k \oplus \text{0x01} = 1$: ¡convirtió un mensaje normal en alerta `SOS` sin conocer la llave!

### (d) Diagnóstico de Ingeniería y Conexión con `crypto_mesh.cpp`
Esta doble vulnerabilidad matemática explica dos decisiones arquitectónicas innegociables en `Semilla_v2_ESPNOW/crypto_mesh.cpp`:
- **Cero reutilización de flujo:** Jamás repetimos un flujo cifrante porque cada paquete construye un `Nonce` fresco de `12 bytes` (`buildNonce()`, líneas 36–49) que incluye el contador `seq`, el identificador aleatorio de encendido `bootId` y `4 bytes` nuevos de entropía física `TRNG` (`esp_random()`).
- **Cifrado Autenticado (`AEAD`):** Jamás usamos un cifrador de flujo solo; usamos **`AES-256-GCM`**, donde el autenticador polinomial `GHASH` sella el texto cifrado antes de que el receptor acepte descifrar un solo bit.

---

## 2.2 Funciones *Hash* Criptográficas y No Criptográficas (`SHA-256` vs `FNV-1a`)

### (a) Intuición Física y Propiedades Matemáticas Formales
Una función *hash* es un operador determinista de compresión $H: \{0,1\}^* \to \{0,1\}^n$ que recibe un bloque de datos de longitud arbitraria y produce un resumen (*digest*) de longitud fija de $n$ bits. Imagina una licuadora industrial de alta velocidad: si introduces una manzana entera obtienes un patrón único de pulpa, pero a partir del vaso de pulpa es termodinámicamente imposible reconstruir la manzana original.

Para que una función *hash* sea **criptográficamente segura** (como `SHA-256`, $n = 256\text{ bits}$ [[10]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), debe satisfacer cuatro propiedades matemáticas cuantificables:

1. **Resistencia a la Preimagen (*One-Wayness*):** Dado un resumen $y = H(x)$, encontrar cualquier entrada $x'$ tal que $H(x') = y$ requiere en promedio $\mathcal{O}(2^n)$ evaluaciones por fuerza bruta ($2^{256} \approx 1.16 \times 10^{77}$ operaciones en `SHA-256`).
2. **Resistencia a la Segunda Preimagen:** Dada una entrada específica $x_1$, encontrar otra entrada distinta $x_2 \neq x_1$ con el mismo resumen $H(x_1) = H(x_2)$ exige $\mathcal{O}(2^n)$ operaciones.
3. **Resistencia a Colisiones (*Cota de la Paradoja del Cumpleaños*):** Encontrar *cualquier* par de entradas distintas $(x_1, x_2)$ tales que $H(x_1) = H(x_2)$ requiere del orden de:

$$
N_{\text{colisión}} \approx 1.1774 \cdot 2^{n/2}
$$

   Observa la enorme diferencia de escala en función de $n$: para un hash de $n = 32\text{ bits}$ (`FNV-1a`), $2^{16} = 65\,536$ pruebas bastan para hallar una colisión entre dos cadenas cualesquiera; en cambio, para `SHA-256` ($n = 256$), $2^{128} \approx 3.40 \times 10^{38}$ evaluaciones tomarían miles de millones de veces la edad del universo aun con todos los supercomputadores del planeta.
4. **Criterio Estricto de Avalancha (*Strict Avalanche Criterion, SAC*):** Invertir un solo bit de la entrada invierte cada bit de la salida de forma independiente con probabilidad $p = 0.5$ (cambiando en promedio $n/2 = 128\text{ bits}$ en `SHA-256`).

| Característica | `FNV-1a` (`32 bits`, No Criptográfico) | `SHA-256` (`256 bits`, `NIST FIPS 180-4`) |
|---|---|---|
| **Tamaño de salida $n$** | `32 bits` (`4 bytes`, `uint32_t`) | `256 bits` (`32 bytes`, `uint8_t[32]`) |
| **Costo computacional** | ~3 ciclos de reloj por byte (`XOR` + `MUL`) | 64 rondas Merkle-Damgård (acelerado en silicio ESP32-S3) |
| **Resistencia a preimagen** | Baja (espacio de $2^{32} \approx 4.29 \times 10^9$) | Inquebrantable ($2^{256} \approx 1.16 \times 10^{77}$) |
| **Función exacta en `Semilla v3.3`** | `storageHashPass()` (`storage.cpp`, lín. 46): huella compacta de `4 B` para autenticar contraseñas estudiantiles en `UserAccount` (`36 B`) y `PKT_USER_SYNC` (`36 B`) sin almacenar jamás la clave en texto claro. | `cryptoMeshInit()` (`crypto_mesh.cpp`, lín. 16): derivación de llave maestra `g_aesKey[32]` de entropía uniforme a partir de `MESH_NET_PSK`. |

---

### (b) y (c) Disección y Traza Numérica Exacta Byte por Byte de `FNV-1a` (`storageHashPass`)

En `Semilla_v2_ESPNOW/storage.cpp` (líneas 46–54), cada cuenta estudiantil registrada en la malla almacena su huella de contraseña mediante el algoritmo **Fowler–Noll–Vo variante 1a (`FNV-1a`)** de 32 bits:

```cpp
uint32_t storageHashPass(const char *pass) {
  uint32_t h = 2166136261UL;                 // Offset basis FNV-32: 0x811C9DC5
  if (!pass) return h;
  for (const uint8_t *p = (const uint8_t *)pass; *p; p++) {
    h ^= *p;                                 // 1) XOR con el byte octeto actual
    h *= 16777619UL;                         // 2) Multiplicacion modular por primo FNV
  }
  return h;
}
```

La recurrencia matemática sobre el anillo $\mathbb{Z}_{2^{32}}$ (aprovechando que el desbordamiento de un `uint32_t` sin signo en C++ está definido por el estándar ISO C++ como aritmética exacta módulo $2^{32} = 4\,294\,967\,296$) es:

$$
h_0 = 2\,166\,136\,261 = \text{0x811C9DC5}, \qquad h_i = \bigl((h_{i-1} \oplus b_i) \times P_{\text{FNV}}\bigr) \bmod 2^{32}
$$

donde el primo de dispersión de FNV de 32 bits fue elegido específicamente por su estructura binaria dispersa:

$$
P_{\text{FNV}} = 16\,777\,619 = 2^{24} + 2^8 + \text{0x93} = \text{0x01000193}
$$

El orden de `FNV-1a` (**primero `XOR`, después multiplicar por el primo**) es superior al antiguo `FNV-1` porque la multiplicación propaga inmediatamente hacia los bits altos (`bits 8..31`, vía los términos $2^{24}$ y $2^8$) cualquier cambio de 1 bit ocurrido en el octeto bajo `h ^= *p`.

#### Ejemplo Numérico Resuelto: Traza Real para la Clave `"URL1"`
Sigamos ciclo a ciclo lo que ejecuta la ALU de 32 bits del `ESP32-S3` cuando un estudiante de la Universidad Rafael Landívar ingresa la clave de prueba `"URL1"` (bytes ASCII: `'U' = 85 = 0x55`, `'R' = 82 = 0x52`, `'L' = 76 = 0x4C`, `'1' = 49 = 0x31`):

1. **Estado inicial ($i = 0$):**
   - $h_0 = \text{0x811C9DC5}$ ($2\,166\,136\,261$).
2. **Iteración 1 ($b_1 = \text{'U'} = \text{0x55}$):**
   - `XOR` en el octeto menos significativo (`0xC5 ^ 0x55 = 0x90`):
     $x_1 = \text{0x811C9DC5} \oplus \text{0x00000055} = \text{0x811C9D90}$ ($2\,166\,136\,208$).
   - Multiplicación modular $\bmod\, 2^{32}$:
     $h_1 = (2\,166\,136\,208 \times 16\,777\,619) \bmod 2^{32} = 3\,490\,449\,840 = \text{0xD00C09B0}$.
3. **Iteración 2 ($b_2 = \text{'R'} = \text{0x52}$):**
   - `XOR` (`0xB0 ^ 0x52 = 0xE2`):
     $x_2 = \text{0xD00C09B0} \oplus \text{0x00000052} = \text{0xD00C09E2}$ ($3\,490\,449\,890$).
   - Multiplicación modular $\bmod\, 2^{32}$:
     $h_2 = (3\,490\,449\,890 \times 16\,777\,619) \bmod 2^{32} = 1\,693\,683\,398 = \text{0x64F38EC6}$.
4. **Iteración 3 ($b_3 = \text{'L'} = \text{0x4C}$):**
   - `XOR` (`0xC6 ^ 0x4C = 0x8A`):
     $x_3 = \text{0x64F38EC6} \oplus \text{0x0000004C} = \text{0x64F38E8A}$ ($1\,693\,683\,338$).
   - Multiplicación modular $\bmod\, 2^{32}$:
     $h_3 = (1\,693\,683\,338 \times 16\,777\,619) \bmod 2^{32} = 1\,969\,840\,958 = \text{0x7569633E}$.
5. **Iteración 4 ($b_4 = \text{'1'} = \text{0x31}$):**
   - `XOR` (`0x3E ^ 0x31 = 0x0F`):
     $x_4 = \text{0x7569633E} \oplus \text{0x00000031} = \text{0x7569630F}$ ($1\,969\,840\,911$).
   - Multiplicación modular $\bmod\, 2^{32}$:
     $h_4 = (1\,969\,840\,911 \times 16\,777\,619) \bmod 2^{32} = 3\,823\,562\,909 = \text{0xE3E6F09D}$.

El entero `0xE3E6F09D` (`4 bytes` en formato *Little-Endian*: `9D F0 E6 E3`) es lo único que se graba en `u.passHash` dentro de `/semilla/users.bin` y lo que viaja cifrado por `AES-256-GCM` en `PKT_USER_SYNC`.

> **Nota crítica de arquitectura:** `FNV-1a` se eligió deliberadamente para `passHash` porque cabe en `4 bytes`, permitiendo replicar hasta 48 cuentas completas por paquetes diminutos de `36 B` sin texto claro; sin embargo, como su espacio es de `32 bits` y carece de no-linealidad criptográfica, **jamás** se usa para proteger el aire. Para derivar la llave de cifrado de la malla se emplea exclusivamente **`SHA-256`**.

---

### Arquitectura Interna de Compresión Merkle-Damgård de `SHA-256` (`NIST FIPS 180-4`)

En `cryptoMeshInit()` (`crypto_mesh.cpp`, líneas 13–19), convertimos la frase precompartida humana `MESH_NET_PSK = "Semilla-URL-CONESCAPAN-2026-AES256#v33"` (`38 bytes` = `304 bits`) en una llave criptográfica uniforme de `256 bits` (`g_aesKey[32]`):

```cpp
const char *psk = MESH_NET_PSK;
mbedtls_sha256(reinterpret_cast<const unsigned char *>(psk), strlen(psk), g_aesKey, 0);
```
*(El cuarto argumento `0` indica a `mbedTLS` que ejecute `SHA-256` completo de `256 bits`, en vez de la variante truncada `SHA-224`).*

Internamente, el acelerador hardware `SHA` del `ESP32-S3` [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) aplica el estándar **`NIST FIPS 180-4`** [[10]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) en cuatro etapas exactas:

1. **Relleno (*Merkle-Damgård Strengthening Padding*) a múltiplos de `512 bits` (`64 bytes`):**
   A los $L = 304\text{ bits}$ (`38 B`) de `MESH_NET_PSK` se les concatena un bit `'1'` (`0x80`), seguido de $k = 448 - (304 + 1) = 143\text{ bits}$ en `'0'` (`17 bytes` `0x00`), y finalmente la longitud original $L = 304 = \text{0x0000000000000130}$ codificada en `64 bits` *Big-Endian*. Total exacto: $304 + 1 + 143 + 64 = 512\text{ bits}$ (**1 único bloque** $M^{(1)}$ de `16 palabras` de 32 bits $W_0 \dots W_{15}$).
2. **Inicialización del Estado ($H_0^{(0)} \dots H_7^{(0)}$):**
   Ocho registros de trabajo de 32 bits $(a, b, c, d, e, f, g, h)$ se cargan con los primeros 32 bits de las partes fraccionarias de las raíces cuadradas de los primeros 8 números primos ($\sqrt{2}, \sqrt{3}, \sqrt{5}, \dots, \sqrt{19}$: `0x6a09e667`, `0xbb67ae85`, `0x3c6ef372`, `0xa54ff53a`, `0x510e527f`, `0x9b05688c`, `0x1f83d9ab`, `0x5be0cd19`), constantes "nada bajo la manga" (*nothing-up-my-sleeve*) que demuestran ausencia de puertas traseras.
3. **Expansión del Planificador de Mensaje (*Message Schedule*, $t = 16 \dots 63$):**
   Las 16 palabras del bloque se expanden a **64 palabras de 32 bits** mezclando rotaciones circulares derechas ($\text{ROTR}^r$) y desplazamientos ($\text{SHR}^r$):

$$
W_t = \sigma_1(W_{t-2}) + W_{t-7} + \sigma_0(W_{t-15}) + W_{t-16} \pmod{2^{32}}
$$

   donde $\sigma_0(x) = \text{ROTR}^7(x) \oplus \text{ROTR}^{18}(x) \oplus \text{SHR}^3(x)$ y $\sigma_1(x) = \text{ROTR}^{17}(x) \oplus \text{ROTR}^{19}(x) \oplus \text{SHR}^{10}(x)$.
4. **Las 64 Rondas de Compresión No Lineal ($t = 0 \dots 63$):**
   En cada ronda $t$, el estado rota y se mezcla de forma irreversible mediante las funciones booleanas **Elección** $\text{Ch}(e,f,g) = (e \land f) \oplus (\neg e \land g)$, **Mayoría** $\text{Maj}(a,b,c) = (a \land b) \oplus (a \land c) \oplus (b \land c)$, las difusiones angulares $\Sigma_0(a), \Sigma_1(e)$ y las 64 constantes cúbicas $K_t$ ($\lfloor 2^{32} \cdot \text{frac}(\sqrt[3]{p_{t+1}}) \rfloor$):

$$
T_1 = h + \Sigma_1(e) + \text{Ch}(e,f,g) + K_t + W_t \pmod{2^{32}}, \qquad T_2 = \Sigma_0(a) + \text{Maj}(a,b,c) \pmod{2^{32}}
$$

   Al concluir la ronda 63 y sumar el estado previo (*feed-forward* de Davies-Meyer $H_j^{(1)} = H_j^{(0)} + v_j \bmod 2^{32}$), `g_aesKey[32]` recibe exactamente la llave de `256 bits`:
   `5ff9e80a6f4b2a4f283d7ae2268ba62ce34df4a0530880f003e0f5e3f7d6e70d`.

---

## 2.3 Teoría y Funcionamiento Interno de `AES-256-GCM` (`FIPS 197` + `SP 800-38D`) y `TRNG` en Silicio

### 1. Física del Generador de Números Aleatorios Verdaderos (`TRNG` — `esp_random()`)
Un generador por software como `rand()` o `random()` es un **PRNG (*Pseudo-Random Number Generator*)**: una ecuación aritmética determinista $X_{n+1} = (a X_n + c) \bmod m$. Si dos nodos arrancan desde cero con la misma semilla inicial, `rand()` escupe exactamente la misma secuencia de números, arruinando la seguridad de los `Nonces`.

Por el contrario, cuando `Semilla v3.3` invoca `esp_random()` (en `meshInitIdentity()` para `g_myBootId`, en `createSession()` para tokens de sesión de `128 bits` y en `cryptoMeshSeal()` para el `msgToken` de cada paquete), lee el registro hardware `RNG_DATA_REG` del **TRNG (*True Random Number Generator*)** del `ESP32-S3` [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Su entropía proviene de dos fenómenos físicos cuántico-térmicos irreproducibles en silicio:
1. **Ruido Térmico de Johnson-Nyquist en el Subsistema RF / `SAR ADC`:** Cuando el módem Wi-Fi / BLE está encendido, el front-end analógico de alta frecuencia muestrea el ruido térmico de agitación electrónica en sus resistencias internas, cuya tensión cuadrática media viene dada por:

$$
v_{n,\text{rms}} = \sqrt{4 k_B T R \Delta f}
$$

   donde $k_B = 1.380649 \times 10^{-23}\text{ J/K}$ es la constante de Boltzmann, $T$ la temperatura absoluta del silicio en kelvin ($\approx 315\text{ K}$), $R$ la impedancia equivalente de entrada y $\Delta f$ el ancho de banda de muestreo. Los bits menos significativos de esta tensión térmica fluctúan caóticamente y alimentan un blanqueador criptográfico (*entropy conditioner*) en hardware.
2. **Ruido de Fase (*Clock Jitter*) de Osciladores Asíncronos:** Además, el circuito muestrea la deriva de fase térmica entre el oscilador interno `RC_FAST_CLK` (`~17.5 MHz`) y el cristal maestro `XTAL` de `40 MHz`.

> **Regla de ingeniería verificada en `Semilla_v2_ESPNOW.ino`:** Según el *ESP32-S3 Technical Reference Manual* [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), `esp_random()` alcanza su máxima tasa de entropía física certificada cuando el subsistema RF (`Wi-Fi` o `BLE`) ya está energizado. Observa en `meshInitIdentity()` (`mesh_net.cpp`, líneas 995–1013) que ejecutamos `WiFi.mode(WIFI_AP_STA)` **antes** de pedir `g_myBootId = (uint16_t)(esp_random() & 0xFFFF)`, garantizando entropía física real desde el primer milisegundo.

---

### 2. Anatomía Interna de un Bloque `AES-256` (`NIST FIPS 197`)
El cifrador de bloques **AES (*Advanced Encryption Standard*, algoritmo Rijndael, `NIST FIPS 197`)** [[30]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) opera siempre sobre bloques de **`128 bits` (`16 bytes`)** organizados como una **matriz de estado (*State Array*)** $S$ de $4 \times 4\text{ bytes}$ en orden columna-mayor (*column-major*). En su variante de máxima seguridad **`AES-256`**, el algoritmo expande la llave de `256 bits` (`32 bytes`) mediante su *Key Schedule* en **15 subclaves de ronda** ($K_0, K_1, \dots, K_{14}$, cada una de `16 bytes` = `240 bytes` totales) y somete la matriz de estado a una suma inicial `AddRoundKey` ($K_0$) seguida de **14 rondas** algebraicas:

```
 Bloque Entrada (16 B)
        │
        ▼
 ┌──────────────┐
 │ AddRoundKey  │◄── Subllave K0
 └──────┬───────┘
        │
        ▼   ┌──────────────────────────────────────────────────────────┐
   Rondas   │  1. SubBytes   : S-Box no lineal en GF(2^8)              │
  r = 1..13 │  2. ShiftRows  : Rotacion ciclica horizontal (0,1,2,3 B) │◄── K1..K13
   (13x)    │  3. MixColumns : Matriz MDS vertical en GF(2^8)          │
            │  4. AddRoundKey: Estado = Estado XOR Kr                  │
            └───────────────────────────┬──────────────────────────────┘
                                        │
                                        ▼
            ┌──────────────────────────────────────────────────────────┐
  Ronda 14  │  SubBytes  ──►  ShiftRows  ──►  AddRoundKey (sin MixCol) │◄── K14
   (Final)  └───────────────────────────┬──────────────────────────────┘
                                        │
                                        ▼
                             Bloque Salida (16 B)
```

Cada una de las cuatro transformaciones cumple una misión matemática precisa (confusión y difusión de Shannon):
1. **`SubBytes` (Confusión No Lineal en $GF(2^8)$):** Cada byte individual $b \in GF(2^8)$ de la matriz $4 \times 4$ se interpreta como un polinomio de grado $\le 7$ con coeficientes binarios y se sustituye por su inverso multiplicativo $b^{-1} \pmod{x^8 + x^4 + x^3 + x + 1}$ (mapeando $0 \mapsto 0$), seguido de una transformación afín sobre $GF(2)$ (*S-Box de Rijndael*). Esto destruye cualquier relación lineal o diferencial entre la llave y la salida.
2. **`ShiftRows` (Difusión Horizontal):** La fila 0 no se mueve; la fila 1 rota `1 byte` a la izquierda; la fila 2 rota `2 bytes`; la fila 3 rota `3 bytes`. Así, los 4 bytes de una misma columna original quedan repartidos en las 4 columnas distintas.
3. **`MixColumns` (Difusión Matricial Vertical, rondas 1 a 13):** Cada columna de 4 bytes se multiplica en $GF(2^8)$ por una matriz circulante MDS (*Maximum Distance Separable*, con número de ramificación igual a 5):

$$
\begin{bmatrix} s'_{0,c} \\ s'_{1,c} \\ s'_{2,c} \\ s'_{3,c} \end{bmatrix} =
\begin{bmatrix} 02 & 03 & 01 & 01 \\ 01 & 02 & 03 & 01 \\ 01 & 01 & 02 & 03 \\ 03 & 01 & 01 & 02 \end{bmatrix}
\begin{bmatrix} s_{0,c} \\ s_{1,c} \\ s_{2,c} \\ s_{3,c} \end{bmatrix} \quad \text{en } GF(2^8)
$$

   Gracias a la combinación `ShiftRows` + `MixColumns`, cambiar **1 solo bit** de la entrada altera los 16 bytes completos de la matriz en apenas **2 rondas**, y `AES-256` aplica **14 rondas** completas!
4. **`AddRoundKey` (Inyección de Llave):** Opera los `128 bits` del estado mediante `XOR` ($\oplus$) contra los `128 bits` de la subclave de ronda $K_r$.

---

### 3. Cómo `GCM` (*Galois/Counter Mode*, `NIST SP 800-38D`) Une `AES-CTR` + `GHASH` sin Relleno (*Zero Padding*)

Un bloque `AES` desnudo solo cifra exactamente `16 bytes`. Si usáramos el antiguo modo `AES-CBC`, tendríamos que rellenar (*padding PKCS#7*) un `ChatPayload` de `196 bytes` hasta el siguiente múltiplo de 16 (`208 bytes`, desperdiciando `12 bytes` de aire) y aún necesitaríamos calcular un `HMAC-SHA256` aparte para autenticarlo.

El estándar **`NIST SP 800-38D` (`AES-GCM`)** [[9]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) resuelve confidencialidad e integridad simultáneamente (*Authenticated Encryption with Associated Data, AEAD*) combinando dos motores paralelizables en silicio:

1. **Motor de Confidencialidad (`AES-CTR` — Cifrador de Bloques Convertido en Cifrador de Flujo):**
   A partir del `Nonce` (`IV`) de `96 bits` (`12 bytes`), `GCM` construye el bloque contador inicial de `128 bits` concatenando el entero *Big-Endian* de 32 bits `1`:

$$
J_0 = \text{IV}_{[96\text{ bits}]} \parallel \text{0x00000001}_{[32\text{ bits}]}
$$

   Reservando $E_K(J_0)$ para cegar la etiqueta final, para cada bloque $P_i$ ($i = 1, 2, \dots, m$) del payload incrementa los 32 bits inferiores ($J_i = \text{inc}_{32}(J_{i-1})$), cifra el contador con `AES-256` y hace `XOR` con el texto plano:

$$
C_i = P_i \oplus E_K(J_i)
$$

   - **¿Por qué `196 bytes` planos producen exactamente `196 bytes` cifrados?** Porque $196 = 12 \times 16 + 4$: los primeros 12 bloques usan los `16 B` completos de $E_K(J_1) \dots E_K(J_{12})$, y para los últimos `4 B` sobrantes simplemente se toman los primeros `4 B` más significativos de $E_K(J_{13})$ y se descartan los `12 B` restantes del flujo. **Cero *padding*!** Además, observa que para descifrar $P_i = C_i \oplus E_K(J_i)$ el hardware vuelve a ejecutar `AES-Encrypt` sobre $J_i$ (ni siquiera necesita el circuito inverso `InvMixColumns`).

2. **Motor de Autenticidad Polinomial (`GHASH` sobre el Campo de Galois $GF(2^{128})$):**
   El chip calcula una subllave interna de autenticación cifrando un bloque de ceros: $H = E_K(0^{128})$. Luego interpreta cada bloque de `128 bits` de los datos autenticados adicionales `AAD` ($A$) y del **texto ya cifrado** ($C$), más un bloque final con las longitudes en bits $[\text{len}(A)]_{64} \parallel [\text{len}(C)]_{64}$, como coeficientes de un polinomio evaluado en $H$ dentro del cuerpo finito $GF(2^{128})$ módulo el polinomio primitivo $f(\alpha) = \alpha^{128} + \alpha^7 + \alpha^2 + \alpha + 1$:

$$
X_i = (X_{i-1} \oplus B_i) \otimes_{GF(2^{128})} H, \qquad \text{Tag} = \text{MSB}_{64}\Bigl(\text{GHASH}_H(A, C) \oplus E_K(J_0)\Bigr)
$$

   Como `GHASH` evalúa el texto **cifrado** $C$ (*esquema Encrypt-then-MAC*), cualquier alteración de 1 bit en el aire se detecta instantáneamente antes de aceptar el texto plano.

---

### 4. Diseño Exacto en `crypto_mesh.cpp`: `Nonce`, `AAD` Multi-Hop, Probabilidad de Forja y Tiempo Constante

En `Semilla_v2_ESPNOW/crypto_mesh.cpp`, `cryptoMeshSeal()` ensambla la trama física `outWire` añadiendo exactamente `MESH_CRYPTO_OVERHEAD = 12 bytes` (`4 B` de `msgToken` + `8 B` de `authTag`):

```
 TRAMA EN EL AIRE (ESP-NOW Payload <= 250 B; Maximo en Semilla = 222 B para PKT_CHAT)
+--------------------+----------------+------------------+--------------------------------+
|  MeshHeader (14 B) | msgToken (4 B) |  authTag (8 B)   |     Payload Cifrado (N B)      |
|  11 B = AAD,       | esp_random()   | MSB_64(GCM Tag)  |  N bytes exactos (0 padding!)  |
|  3 B mutables hop  | TRNG en claro  | Sello GHASH+CTR  |  Ej: 196 B Chat -> 222 B total |
+--------------------+----------------+------------------+--------------------------------+
 Bytes 0..13           Bytes 14..17     Bytes 18..25       Bytes 26..(26+N-1)
```

#### A. Estructura de `12 bytes` (`96 bits`) del `Nonce` (`buildNonce()`, líneas 36–49)
```
+----------+------+--------+--------+--------+--------+--------+--------+--------+--------+-----+-----+
| originId | type | boot_L | boot_H | seq_L  | seq_H  | token0 | token1 | token2 | token3 | 'S' | '3' |
+----------+------+--------+--------+--------+--------+--------+--------+--------+--------+-----+-----+
   iv[0]    iv[1]   iv[2]    iv[3]    iv[4]    iv[5]    iv[6]    iv[7]    iv[8]    iv[9]   iv[10] iv[11]
```
¿Por qué este `Nonce` nunca colisiona bajo la misma llave `g_aesKey`?
- Nodos distintos tienen distinto `iv[0] = originId` (espacios de `Nonce` disjuntos entre los hasta 250 nodos).
- En un mismo nodo, cada paquete incrementa `seq` (`iv[4..5]`), cada reinicio sortea `bootId` (`iv[2..3]`) y cada transmisión inyecta `32 bits` frescos del `TRNG` físico `token[0..3]` (`iv[6..9]`), incluso durante una retransmisión `QoS` (`cryptoMeshSeal()` corre justo antes de `transportBroadcast()`, por lo que hasta un reintento del mismo mensaje sale con un `msgToken` y un texto cifrado nuevos!).

#### B. ¿Por qué el `AAD` Inmutable de `11 bytes` Excluye `lastHopId`, `ttl` y `hops`?
Observa `buildImmutableAad()` (`crypto_mesh.cpp`, líneas 21–34) junto con `MeshHeader` (`14 B` en `packet.h`, líneas 88–101):

| Offset en `MeshHeader` | Campo | ¿Entra en `aad[0..10]`? | Razón de Ingeniería Multi-Hop |
|---:|---|---:|---|
| `0..4` | `magic`, `version`, `type`, `qos`, `originId` | **SÍ (`aad[0..4]`)** | Inmutables extremo a extremo: nadie puede falsificar tipo, prioridad `QoS` ni remitente original. |
| **`5`** | **`lastHopId`** | **NO (Excluido)** | **Muta en cada salto:** `scheduleForward()` escribe `f.hdr.lastHopId = g_myId` (`mesh_net.cpp`, lín. 384) para que el siguiente nodo mida el `RSSI` directo del repetidor. |
| `6` | `dstId` | **SÍ (`aad[5]`)** | Inmutable: impide redirigir un paquete unicast o broadcast. |
| **`7, 8`** | **`ttl`, `hops`** | **NO (Excluidos)** | **Mutan en cada salto:** cada repetidor ejecuta `f.hdr.ttl--` y `f.hdr.hops++` (lín. 382–383) para evitar bucles infinitos y contar distancia en saltos. |
| `9..13` | `flags`, `bootId`, `seq` | **SÍ (`aad[6..10]`)** | Inmutables: nadie puede activar `MFLAG_IS_SOS` en tránsito ni alterar `seq` para evadir `g_dedup[]`. |

Esta separación logra **autenticación tanto salto-a-salto como extremo-a-extremo**: cuando el `Nodo 2` escucha un paquete del `Nodo 1` hacia el `Nodo 3`, primero ejecuta `cryptoMeshOpen()` en `meshTick()` (línea 1203). Si es un paquete pirata, muere en el `Nodo 2` sin gastar aire retransmitiéndolo. Si es auténtico, `scheduleForward()` actualiza `ttl--`, `hops++`, `lastHopId = 2`, y al retransmitirlo genera un sello válido sin tocar los 11 campos inmutables del `Nodo 1`.

#### C. Ejemplo Numérico Resuelto: Probabilidad de Falsificar el `authTag` de `64 bits`
`NIST SP 800-38D` (Sección 5.2.1.2 y Apéndice C) [[9]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) autoriza truncar la etiqueta GCM a $t = 64\text{ bits}$ (`8 bytes`) en enlaces de paquetes cortos con ancho de banda restringido. La probabilidad de que un paquete falsificado o alterado al azar pase la validación `cryptoMeshOpen()` en un intento es:

$$
P_{\text{forja}} = 2^{-64} = \frac{1}{18\,446\,744\,073\,709\,551\,616} \approx 5.421 \times 10^{-20}
$$

Supongamos el peor escenario físico en el campus de la URL: un atacante coloca un transmisor en el Canal 6 saturando el enlace `ESP-NOW` a `1 Mbps` con $R_{\text{ataque}} = 1\,000\text{ paquetes falsos/segundo}$ las 24 horas del día. El tiempo medio esperado para lograr colar **un solo paquete falso** con probabilidad del $50\%$ es:

$$
T_{50\%} \approx \frac{0.693 \cdot 2^{64}}{1\,000\text{ pkt/s}} \approx 1.278 \times 10^{16}\text{ s} \approx 405\,000\,000\text{ años}
$$

¡Más de 400 millones de años de bombardeo ininterrumpido, a cambio de ahorrar `8 bytes` valiosos en cada paquete de `250 B`!

#### D. Ataques de Canal Lateral por Tiempo (*Timing Side-Channel*) y Comparación en Tiempo Constante
En `cryptoMeshOpen()` (`crypto_mesh.cpp`, líneas 132–136), la verificación del `authTag` **no** usa `memcmp()`:

```cpp
uint8_t diff = 0;
for (size_t i = 0; i < MESH_CRYPTO_TAG_LEN; i++) {
  diff |= (calcTag[i] ^ tagPtr[i]);
}
if (diff != 0) return false;
```

¿Por qué? La función estándar `memcmp(a, b, 8)` contiene una instrucción condicional `if (a[i] != b[i]) return ...;` dentro del bucle (*early-exit optimization*). Si el atacante envía un paquete cuyo `tagPtr[0]` es incorrecto, `memcmp` sale en la iteración `i = 0` (~12 ciclos de CPU). Cuando por fin prueba los 256 valores posibles de `tagPtr[0]` y acierta el primero, `memcmp` avanza a `i = 1` tardando algunos nanosegundos extra. Midiendo estadísticamente el tiempo de respuesta o consumo RF, la complejidad caería de $2^{64}$ a solo $8 \times 256 = 2\,048$ intentos! Nuestro acumulador booleano `diff |= (calcTag[i] ^ tagPtr[i])` carece de saltos condicionales dependientes de los datos: ejecuta exactamente **las mismas 8 iteraciones y los mismos ciclos de reloj del Xtensa LX7** ya sea que fallen los 8 bytes o falle solo el último bit, reduciendo la fuga temporal a **cero**.

---

## 2.4 Seguridad Física y de Firmware en el `ESP32-S3`: *Rate-Limiting*, `OTA` Autenticado y `eFuses`

### 1. Defensas Activas en Tiempo de Ejecución (`web_ui.cpp`)
En la interfaz local de usuario (`Wi-Fi SoftAP` y `BLE`), `Semilla v3.3` aplica tres anillos concéntricos de control de acceso:
- **Freno Exponencial / Bloqueo por Fuerza Bruta (*Rate-Limiting*):** En `/api/login` (`web_ui.cpp`, líneas 367–386), cada contraseña errónea incrementa `g_loginFails`. Al alcanzar `LOGIN_MAX_FAILS = 5`, reinicia el contador y fija `g_loginLockUntil = millis() + 30000UL`. Observa cómo evalúa el bloqueo en la línea 368:
  `if (g_loginLockUntil != 0 && (int32_t)(g_loginLockUntil - nowMs) > 0)`
  Al restar dos `uint32_t` y convertir la diferencia a entero con signo `int32_t`, la comparación es **100 % inmune al desbordamiento (*wrap-around*) de `millis()`** que ocurre cada $2^{32}\text{ ms} \approx 49.71\text{ días}$ de operación continua! Durante esos `30 s`, incluso con la clave correcta el nodo responde `HTTP 429 Too Many Requests`, limitando cualquier intento de diccionario a un máximo teórico de `10 claves por minuto`.
- **Tokens de Sesión Criptográficos y Aislamiento Móvil:** `createSession()` (líneas 232–254) genera tokens hexadecimales de `32 caracteres` (`128 bits` extraídos de cuatro llamadas sucesivas a `esp_random()`) mantenidos exclusivamente en `SRAM` (`g_sessions[8]`) con expiración `SESSION_TTL_MS = 4 horas`, y `ADMIN_MOBILE_ONLY = 1` rechaza inicios de sesión `Admin` desde navegadores de escritorio (`HTTP 403`).
- **Actualización Inalámbrica de Firmware (`OTA`) con Doble Validación (`handleOtaUpload()`, líneas 960–990):**
  Cuando el Administrador sube un archivo `.bin` compilado a `POST /api/admin/ota`, la fase `UPLOAD_FILE_START` limpia `g_otaAuthorized = false` y verifica **simultáneamente**: (1) que el token HTTP pertenezca a una sesión viva con `s->role >= ROLE_ADMIN`, y (2) que el parámetro `pass` coincida carácter por carácter con `cfg.adminPass` antes de invocar `Update.begin(UPDATE_SIZE_UNKNOWN)`. Si cualquiera falla, ni un solo byte toca la partición `OTA` de la memoria Flash.

### 2. Arquitectura en Silicio de `eFuses` (`Flash Encryption AES-XTS` + `Secure Boot v2`)
¿Qué ocurre si alguien roba físicamente un nodo instalado en un poste, lo abre y conecta un cable USB-C a su laptop ejecutando `esptool.py --port ... read_flash 0x0 0x1000000 dump.bin`? Si la memoria Flash externa está en claro, podría extraer `MESH_NET_PSK` y las cuentas de `/users.bin`, o grabar un firmware modificado.

Para unidades de producción definitivas, el silicio del `ESP32-S3` incorpora un banco de **`4,096 bits` de memoria OTP (*One-Time Programmable*) basados en `eFuses`** (`BLOCK0` a `BLOCK10`) [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
- **Física del `eFuse`:** Cada bit es un micro-filamento conductor de polisilicio/metal en la oblea CMOS. En fábrica vale `0` (filamento íntegro). Al activar una función de seguridad, un pulso controlado de alta densidad de corriente funde el filamento por **electromigración térmica controlada**, cambiando su estado permanentemente a `1` sin posibilidad física de reversión.
- **`Flash Encryption` (`AES-XTS` de 256/512 bits):** Se quema una llave aleatoria en un bloque `BLOCK_KEYn` cuyo bit de protección de lectura por software también se quema en `BLOCK0`. Solo el motor hardware `AES-XTS` cableado entre la caché `MMU` y el bus `SPI0/1` puede usar esa llave. El modo `XTS` (*XEX-based Tweaked-codebook mode with ciphertext Stealing*) mezcla la dirección física de cada bloque de `16 B` de la Flash en el cifrado, impidiendo que un atacante copie un bloque cifrado de una dirección a otra. Al leer por USB con `esptool.py`, el atacante solo obtiene ruido blanco indistinguible del azar.
- **`Secure Boot v2` (`RSA-3072 PSS` con `SHA-256`):** Se quema en `eFuse` el resumen `SHA-256` de la llave pública RSA-3072 del laboratorio. En cada encendido (`t = 0 ms`), la **`Boot ROM` inmutable grabada por litografía en fábrica** verifica la firma digital RSA-PSS del *bootloader* y de la partición `APP` antes de saltar a ejecutar código: cualquier firmware no firmado con tu llave privada `.pem` detiene el arranque en seco.
- **Criterio de Ingeniería en Laboratorio Universitario:** Quemar `eFuses` en modo *Release* deshabilita la carga libre por USB/JTAG. Por ello, durante toda la etapa de desarrollo, calibración de sensores y docencia en la URL los `eFuses` **se mantienen vírgenes**, documentando el procedimiento exacto de sellado únicamente para despliegues permanentes no supervisados.

---

## 2.5 Física Electrónica de las 4 Memorias del Nodo (`6T SRAM`, `1T1C PSRAM`, `NOR Flash`, `NAND FAT32`)

### (a) y (b) Física Microelectrónica de 1 Bit en las 4 Tecnologías del `ESP32-S3-WROOM-1 (N16R8)`

El sufijo **`N16R8`** del módulo `ESP32-S3-WROOM-1` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) significa **`N`ormal temperature + `16` MB Quad-SPI NOR Flash + `8` MB Octal-SPI (`OPI`) PSRAM**, que se suman a los **`512 KB` de `SRAM` interna** del SoC y a la tarjeta **`MicroSDHC` (`NAND Flash`, hasta `32 GB FAT32`)** del nodo Servidor Hub. Entender cómo almacena físicamente **1 bit** cada tecnología explica su velocidad, volatilidad y envejecimiento:

```
 1) Celda 6T SRAM (Volatil)        2) Celda 1T1C PSRAM (Volatil)     3) MOSFET Compuerta Flotante (Flash)
   VDD                               WL (Wordline)                         CG (Compuerta de Control)
    │   ┌───►│○──┬── Q ('1'/'0')      │                                 ═════════════
  ┌─┴───┴─┐      │               BL ──┴──[MOSFET M1]──┬── Nodo Bit      ░░░░░░░░░░░░░  SiO2 Aislante
  │ Latch │      ├──[M6]── ~BL                        │                 ─────────────  FG (Flotante: e- atrapados!)
  │ 4-MOS │◄─○│◄─┘                                   ═╧═ Cs (~20 fF)    ░░░░░░░░░░░░░  Oxido Tunel (~9 nm)
  └───┬───┘                                           │                 ═══╦═════╦═══
 BL ─[M5]────────── WL                               GND               Source   Drain  (Sustrato p-Si)
```

1. **`6T SRAM` Interna (`512 KB`, ~`327 KB` DRAM utilizable tras cachés):**
   Cada bit está formado por **6 transistores MOSFET CMOS**: dos inversores acoplados en realimentación positiva cruzada ($M_1..M_4$) más dos transistores de paso ($M_5, M_6$) gobernados por la línea de palabra `WL`. Mientras $V_{DD} = 3.3\text{ V}$ esté presente, la realimentación regenerativa sostiene indefinidamente el `'1'` o `'0'` sin necesidad de refresco, con acceso en **1 ciclo de reloj (`4.17 ns` a `240 MHz`)** y **desgaste físico nulo** ($\infty$ ciclos de escritura). Aquí residen las pilas (*stacks*) de `TaskSensors`, `TaskNetwork` y `TaskWeb`, las colas `FreeRTOS`, `g_nodes[16]` y `g_sessions[8]`.

2. **`1T1C OPI PSRAM` (`8 MB` Octal SPI en `GPIO 35, 36, 37`):**
   Para lograr 16 veces más densidad en un dado pequeño, cada bit usa **1 solo transistor MOSFET + 1 micro-capacitor de trinchera** ($C_s \approx 20\text{ fF}$, almacenando apenas $Q = C_s V \approx 20\text{ fF} \times 1.8\text{ V} = 36\text{ fC} \approx 225\,000\text{ electrones}$!). Como la corriente de fuga subumbral del MOSFET descarga $C_s$ en decenas de milisegundos, el dado integra un controlador interno de auto-refresco (*Pseudo-Static RAM*).
   - **Advertencia física de hardware [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):** En el módulo `N16R8`, el bus Octal DDR de 8 líneas de datos de esta `PSRAM` ocupa internamente **`GPIO 33..37`** (específicamente `GPIO 35, 36, 37` expuestos en pines laterales de algunas placas DevKit). **Si conectas cualquier sensor o cable a `GPIO 35, 36 o 37`, corrompes el bus Octal y provocas un `Guru Meditation Error / Cache error` inmediato.** Por eso nuestro `config.h` ubica `SD_MMC` en `GPIO 38/39/40`, `FSPI LoRa` en `GPIO 10..14` e `I²C` en `GPIO 15/16`, dejando intactos `GPIO 35..37`!

3. **`NOR Flash` SPI (`16 MB` — Transistores de Compuerta Flotante y Efecto Túnel Cuántico):**
   Cada celda es un MOSFET con **dos compuertas superpuestas**: una *Control Gate (`CG`)* superior y una **Compuerta Flotante (*Floating Gate, `FG`*)** de polisilicio completamente aislada por capas ultradelgadas ($\sim 8\text{–}10\text{ nm}$) de dióxido de silicio ($\text{SiO}_2$). Como los electrones atrapados en `FG` no tienen camino óhmico de escape, la carga permanece intacta **> 10–20 años sin batería**:
   - **Estado Borrado (`'1'` lógico = `0xFF`):** La compuerta flotante `FG` no tiene exceso de electrones; el voltaje de umbral $V_{th,\text{low}}$ es bajo, el canal conduce al leer y el amplificador de sentido lee `'1'`.
   - **Programación (`'1' -> '0'` byte a byte):** Aplicando alto voltaje positivo en `CG` y drenador (`~9–12 V` generados por bombas de carga *Dickson* internas), electrones energéticos atraviesan la barrera de óxido hacia `FG` (*Channel Hot-Electron Injection* / **efecto túnel cuántico de Fowler-Nordheim**), cuya densidad de corriente responde exponencialmente al campo eléctrico $E_{\text{ox}} = V_{\text{ox}} / t_{\text{ox}}$:

$$
J_{\text{FN}} = A \cdot E_{\text{ox}}^2 \exp\left(-\frac{B}{E_{\text{ox}}}\right)
$$

     Los electrones atrapados en `FG` apantallan el campo eléctrico, elevando $V_{th,\text{high}}$: al leer, el MOSFET ya no conduce y entrega `'0'`.
   - **¿Por qué la Flash puede cambiar `'1' -> '0'` en un solo byte, pero cambiar `'0' -> '1'` exige borrar un sector entero de `4,096 bytes` (`4 KB`)?** Porque para extraer los electrones atrapados en `FG` de vuelta hacia el sustrato (`Erase`: `'0' -> '1'`) hay que polarizar con alto voltaje positivo **todo el pozo común de silicio tipo-p (*p-well*)** compartido físicamente por las `32,768` celdas de un sector de `4 KB`. No existe cableado individual de sustrato por bit!
   - **Límite de resistencia ($\sim 100\,000$ ciclos P/E) y *Wear Leveling*:** Cada pulso de alto campo $E_{\text{ox}} \approx 10\text{ MV/cm}$ rompe enlaces $\text{Si–O}$ creando trampas fijas de carga en el óxido túnel; tras $\sim 10^5$ ciclos Program/Erase, el óxido pierde aislamiento y el sector falla. Para evitarlo:
     - **`NVS` (`Preferences`, namespace `"semilla3"`):** Nunca sobrescribe una clave en la misma dirección; agrega entradas de `32 B` con `CRC32` al final de páginas activas de `4 KB` (*append-only log*) y rota entre páginas.
     - **`LittleFS` (`9.9 MB`):** Diseñado por ARM específicamente para microcontroladores SPI Flash, combina pares de bloques de metadatos con registro en diario (*journaling*) y un asignador *Copy-on-Write (`COW`)* con **nivelación dinámica de desgaste (*Dynamic Wear Leveling*)** que distribuye las escrituras uniformemente a través de todos los bloques libres de la partición.

4. **`NAND Flash` Extraíble (`MicroSDHC 4 GB – 32 GB`, formato `FAT32`):**
   Conecta celdas de compuerta flotante en cadenas serie tipo `NAND` (altísima densidad de gigabytes por milímetro cuadrado) administradas por un procesador interno propio dentro de la tarjeta MicroSD (*Flash Translation Layer, FTL*, que ejecuta *wear-leveling* global y corrección de errores `BCH / LDPC`). El `ESP32-S3` se comunica con ella a través de su **controlador hardware dedicado `SD/MMC Host` en modo `1-bit` a `20 MHz`** (`PIN_SDMMC_CMD = 38`, `PIN_SDMMC_CLK = 39`, `PIN_SDMMC_D0 = 40`) [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

---

### (c) Ejemplo Numérico Resuelto: Vida Útil de la Memoria Flash y Mapa de Particiones `16 MB`

#### 1. ¿Por qué `Semilla v3.3` exige el esquema `16M Flash (3MB APP / 9.9MB FATFS)`?
En la tabla de particiones por defecto de Arduino (`default.csv` de `4 MB`), cada ranura de aplicación `app0` y `app1` recibe solo `1,310,720 bytes` (`1.25 MiB` / `1.31 MB`). Al integrar en `Semilla v3.3` el stack `Wi-Fi 802.11` + `ESP-NOW` + `mbedTLS (AES-256-GCM / SHA-256)` + stack completo **`Bluedroid BLE GATT`** + `SD_MMC` + `LittleFS` + `app_bundle.h`, el binario compilado mide **`~1.44 MB` (`1,443,543 B`)** ($110\%$ de la partición antigua -> error `Sketch too big`). Con el esquema nativo de `16 MB`:

```
 MAPA DE PARTICIONES FISICAS EN LOS 16 MB (0x000000 .. 0xFFFFFF) DEL ESP32-S3 N16R8
+-------------+-------------+--------------------------+--------------------------+-------------------------------+
| Boot + Part | NVS + OTADat|   app0 (OTA_0 Activa)    |   app1 (OTA_1 Respaldo)  | Almacenamiento Sistema Arch.  |
|   ~36 KB    |   ~28 KB    |    3.0 MB (3,145,728 B)  |    3.0 MB (3,145,728 B)  |     9.9 MB (~10,380,902 B)    |
|  0x000000   |  0x009000   |  Firmware v3.3: 1.44 MB  |  Recibe nuevo .bin en    |  LittleFS: /buffer.bin,       |
|             | "semilla3"  |  (45.9% usado, 54% libre)|  POST /api/admin/ota     |  /users.bin, /msgs.bin, CSV   |
+-------------+-------------+--------------------------+--------------------------+-------------------------------+
```

#### 2. Cálculo Cuantitativo de Desgaste Flash (*Wear-Leveling Lifespan*) en el Campus URL
Supongamos un nodo remoto instalado en un jardín de la URL sin MicroSD (usando su `LittleFS` interno de $9.9\text{ MB} \approx 2\,534\text{ sectores}$ de `4,096 B`, resistencia conservadora $N_{\text{PE}} = 100\,000$ ciclos P/E por sector), registrando una línea de telemetría de `~95 bytes` en `/datalog.csv` cada `TELEMETRY_PERIOD_MS = 6 s` ($10\text{ escrituras/min} = 14\,400\text{ escrituras/día}$):
- **Caso A — Mal diseño (sobrescribir siempre el mismo sector fijo en cada muestra):**

$$
\text{Vida útil sin nivelación} = \frac{100\,000\text{ ciclos}}{14\,400\text{ ciclos/día}} \approx 6.94\text{ días} \quad (\text{¡el chip muere en una semana!})
$$

- **Caso B — Diseño real de `Semilla v3.3` (`LittleFS` en modo *append* `"a"` + rotación a `512 KB` en `storage.cpp`, lín. 313):**
  En modo *append*, `4,096 B / 95 B` $\approx 43$ muestras llenan una página antes de requerir borrar el siguiente bloque libre, y `LittleFS` rota esos borrados entre los `~2,500` sectores disponibles de la partición de `9.9 MB`:

$$
T_{\text{vida}} \approx \frac{2\,500\text{ sectores} \times 100\,000\text{ ciclos} \times 43\text{ muestras/sector}}{14\,400\text{ muestras/día} \times 365\text{ días/año}} \approx 2\,045\text{ años}
$$

  ¡El óxido túnel de la Flash sobrevivirá siglos antes de alcanzar su límite de desgaste!

---

### (d) Anatomía Binaria de Archivos y Cola *Store-and-Forward* (`headIdx` / `tailIdx`)

En `storage.h` y `storage.cpp`, los registros persistentes se escriben como estructuras binarias empaquetadas (`__attribute__((packed))`) de tamaño fijo, lo que permite acceso aleatorio $\mathcal{O}(1)$ mediante `f.seek(indice * sizeof(Struct))` sin analizar JSON en disco:

| Archivo en `MicroSD` (`FAT32`) | Espejo en `LittleFS` | Estructura C++ (`sizeof`) | Diseño Binario Exacto y Límite de Rotación |
|---|---|---|---|
| `/semilla/users.bin` | `/users.bin` | `UserAccount` (**`36 B`**) | `carnet[14]` + `name[16]` + `passHash (4 B)` + `active (1 B)` + `perms (1 B)`. Hasta `MAX_USERS_CACHE = 48` cuentas (`1,728 B`). |
| `/semilla/msgs.bin` | `/msgs.bin` | `SavedMessage` (**`205 B`**) | `originId (1)` + `bootId (2)` + `msgId (2)` + `epoch (4)` + `fromCarnet[14]` + `toCarnet[14]` + `senderName[16]` + `text[150]` + `isSos (1)` + `reserved (1)`. Ilimitado en SD `32 GB` (>150 millones de mensajes); acotado a `2 * MAX_SAVED_MSGS_FS = 120` en LittleFS. |
| `/semilla/telemetry.csv` | `/datalog.csv` | Texto CSV (**`19 columnas`**) | `uptime_s,node,seq,rssi_dBm,hops,temp_C,hum_pct,pres_hPa,...`. Sin límite en MicroSD `32 GB`; auto-rotado al superar `524,288 B` (`512 KB`) en LittleFS (lín. 313). |
| *(Exclusivo LittleFS)* | `/buffer.bin` + `/head.idx` | `StorageRecord` (**`41 B`**) | `nodeId (1)` + `seq (2)` + `rssi (1)` + `hops (1)` + `TelemetryPayload (36 B)`. Hasta `MAX_BUFFERED_PKTS = 500` tramas (`20,500 B`). |

#### Funcionamiento de Punteros `headIdx` y `tailIdx` y Protección `PIN_LORA_NSS`
1. **Aislamiento de Buses `SD_MMC` vs `FSPI` (`storageBegin()`, líneas 139–162):** Antes de tocar cualquier periférico, `storageBegin()` ejecuta `pinMode(PIN_LORA_NSS, OUTPUT); digitalWrite(PIN_LORA_NSS, HIGH);` (`GPIO 10 = HIGH`) y mantiene `ENABLE_SD_SPI_FALLBACK = 0`. Así, el transceptor `SX1276 LoRa` soldado en el bus `FSPI` (`GPIO 10/11/12/13`) [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) permanece en alta impedancia (`MISO` flotante) mientras la MicroSD opera de forma 100 % independiente en el bus `SD_MMC` (`GPIO 38/39/40`).
2. **Cola FIFO en Disco (*Store-and-Forward*, líneas 260–291):**
   ```
   /buffer.bin en LittleFS (bloques contiguos de 41 bytes):
   +------------+------------+------------+------------+------------+
   | Rec #0     | Rec #1     | Rec #2     | Rec #3     | Rec #4     |  <-- tailIdx = 5 (f.size() / 41)
   | (ya env.)  | (ya env.)  | PENDIENTE  | PENDIENTE  | PENDIENTE  |
   +------------+------------+------------+------------+------------+
                                   ▲
                             headIdx = 2 (persistido en /head.idx)
   ```
   - Cuando `g_stats.directNeighbors == 0`, `storageBuffer()` abre `/buffer.bin` en modo `"a"`, escribe `41 bytes` al final e incrementa `tailIdx++` (sin borrar sectores existentes!).
   - Al reconectarse un vecino, cada `300 ms` `meshTick()` llama a `storagePop()`: salta directamente a `f.seek(headIdx * 41)`, lee el registro más antiguo, marca `FLAG_REPLAYED` (`MFLAG_REPLAYED = 0x04`), avanza `headIdx++` en `/head.idx`, y en cuanto `headIdx >= tailIdx` elimina ambos archivos devolviendo `headIdx = tailIdx = 0` para reclamar el 100 % del espacio Flash.

---

## 2.6 Radiofísica y Protocolo `Bluetooth Low Energy (BLE 5.0)` y Coexistencia en Una Sola Antena

### (a) Intuición de Red: ¿Por qué `BLE` No Corta el Internet del Teléfono como un `SoftAP` Wi-Fi?
Cuando conectas un iPhone o Android a la red Wi-Fi abierta `Semilla-1` (`192.168.4.1`), el servidor DHCP del `ESP32-S3` entrega una IP en la subred `192.168.4.0/24`. El sistema operativo móvil asume que la interfaz `wlan0` es su nueva puerta de enlace predeterminada (*default route* `0.0.0.0/0`), desviando o congelando el tráfico de datos celulares (`4G/5G`) o desconectándote del router Wi-Fi del campus.

Por el contrario, **`Bluetooth Low Energy (`BLE 5.0 / 5.3`)`** [[26]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) opera sobre una pila de protocolos completamente separada de `TCP/IP` (`PHY -> Link Layer -> L2CAP -> ATT -> GATT`). El teléfono conserva intacta su conexión Wi-Fi institucional o sus datos móviles `4G/5G` mientras intercambia comandos RPC JSON con el nodo Semilla a pocos metros de distancia y con una fracción del consumo energético.

---

### (b) Arquitectura Espectral de `BLE` y el Diseño Maestro de los Canales `37, 38 y 39`

Según la **`Bluetooth Core Specification v5.3` (Vol. 6, Part B, Sección 1.4.1)** [[26]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), `BLE` divide la banda ISM de `2.4 GHz` en **`40 canales RF`** ($k = 0, 1, \dots, 39$) espaciados $\Delta f = 2\text{ MHz}$, utilizando modulación **`GFSK` (*Gaussian Frequency-Shift Keying*)** a `1 Msps` (índice de modulación $0.45 \le h \le 0.55$, producto ancho de banda-tiempo $BT = 0.5$, desviación pico $\ge \pm 185\text{ kHz}$):

$$
f_k = 2402 + 2k \quad [\text{MHz}], \qquad k \in \{0, 1, 2, \dots, 39\} \quad (2402\text{ MHz a } 2480\text{ MHz})
$$

Si un nodo BLE anunciara su presencia (*Advertising*) en un canal cualquiera, por ejemplo en $2438\text{ MHz}$, quedaría aplastado bajo los `+19.5 dBm` y `20 MHz` de ancho de banda del **Canal 6 de Wi-Fi (`2427–2447 MHz`, centro `2437 MHz`)** en el que opera nuestra propia malla `ESP-NOW`! Observa la brillante ingeniería espectral del estándar Bluetooth SIG al ubicar los **3 canales primarios de *Advertising*** (`Canales Lógicos 37, 38 y 39`) exactamente en las **bandas de guarda vacías** entre los tres canales ortogonales no solapados de Wi-Fi (`Canales 1, 6 y 11`):

```
 ESPECTRO ISM 2.4 GHz: COEXISTENCIA ENTRE CANALES WI-FI (20 MHz) Y ADVERTISING PRIMARIO BLE (2 MHz)

 Potencia
   ▲          ┌─────────────────┐          ┌─────────────────┐          ┌─────────────────┐
   │   ║      │   Wi-Fi CH 1    │    ║     │   Wi-Fi CH 6    │          │   Wi-Fi CH 11   │      ║
   │   ║      │  fc = 2412 MHz  │    ║     │  fc = 2437 MHz  │          │  fc = 2462 MHz  │      ║
   │   ║      │ (2402..2422 MHz)│    ║     │ [MALLA SEMILLA] │          │ (2452..2472 MHz)│      ║
   │  BLE     │                 │   BLE    │ (2427..2447 MHz)│          │                 │     BLE
   │ CH 37    │                 │  CH 38   │                 │          │                 │    CH 39
   └───╨──────┴────────┬────────┴────╨─────┴────────┬────────┴──────────┴────────┬────────┴──────╨───► f
     2402            2412          2426           2437                         2462            2480  (MHz)
    (k = 0)                       (k = 12)       [ESP-NOW                      [Libre]        (k = 39)
                                 ¡Justo 1 MHz    + SoftAP]
                                 abajo de CH6!
```

- **`Canal BLE 37` ($k = 0 \implies 2402\text{ MHz}$):** Queda por debajo del lóbulo principal de energía del Canal 1 de Wi-Fi.
- **`Canal BLE 38` ($k = 12 \implies 2426\text{ MHz}$):** Cae exactamente en el valle espectral entre el borde superior del Canal 1 (`2422 MHz`) y el borde inferior de nuestro **Canal 6 (`2427 MHz`)**!
- **`Canal BLE 39` ($k = 39 \implies 2480\text{ MHz}$):** Queda `8 MHz` por encima del borde superior del Canal 11 (`2472 MHz`), completamente libre de Wi-Fi.

#### Salto Adaptativo de Frecuencia (`AFH`) e Intervalos de Conexión iOS/Android
Una vez que el teléfono descubre el anuncio `"Semilla-<ID>"` en los canales `37/38/39` y establece conexión, el enlace salta pseudoaleatoriamente en cada *Connection Event* entre los **`37 canales de datos` (`Canales Lógicos 0..36`)** mediante la ley:

$$
c_{n+1} = (c_n + \text{hopIncrement}) \bmod 37
$$

Si un canal $c_{n+1}$ coincide con las frecuencias ocupadas por el Canal 6 (`2428..2446 MHz`, índices BLE `CH 11..20`), el mecanismo **`AFH` (*Adaptive Frequency Hopping*)** del maestro BLE detecta la tasa de error y remapea automáticamente ese índice hacia uno de los canales limpios del mapa de canales activos (`channelMap` de 37 bits).

En `bleBridgeBegin()` (`ble_bridge.cpp`, líneas 117–118), configuramos las preferencias de intervalo de conexión:
```cpp
adv->setMinPreferred(0x06);  // 0x06 = 6 * 1.25 ms = 7.5 ms (minimo legal en iOS!)
adv->setMinPreferred(0x12);  // 0x12 = 18 * 1.25 ms = 22.5 ms
```
En la especificación Bluetooth [[26]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), `connInterval` se codifica en múltiplos de **$1.25\text{ ms}$**: `0x06` equivale a $6 \times 1.25\text{ ms} = 7.5\text{ ms}$ (el intervalo más rápido aceptado por el stack CoreBluetooth de Apple en iPhone) y `0x12` a $18 \times 1.25\text{ ms} = 22.5\text{ ms}$, logrando latencias de interfaz casi instantáneas.

---

### (c) Pila `ATT / GATT`, `CCCD 0x2902`, `MTU = 512` y Ejemplo Numérico de Rendimiento RPC

Sobre la capa de enlace, `BLE` organiza los datos mediante el protocolo **`ATT` (*Attribute Protocol*)** y el perfil jerárquico **`GATT` (*Generic Attribute Profile*, Vol. 3, Parts F y G)** [[26]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). En `ble_bridge.cpp` implementamos el servicio estándar **Nordic UART Service (`NUS`)**:

| Rol GATT | UUID de 128 bits | Propiedades ATT | Dirección y Formato en `Semilla v3.3` |
|---|---|---|---|
| **Servicio Primario** | `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | *Primary Service* | Contenedor lógico del puente RPC Semilla. |
| **Característica `RX`** | `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` | `WRITE` \| `WRITE_NR` | **Teléfono $\to$ ESP32:** Acumula fragmentos hasta `\n` en `g_rxAccum` (máx. `BLE_MAX_REQ_LEN = 640 B`) y encola en `g_qBleReq` (6 slots):<br>`REQ\|<id>\|<path>\|<token>\|<formBody>\n` |
| **Característica `TX`** | `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` | `NOTIFY` + **`BLE2902`** (`CCCD 0x2902`) | **ESP32 $\to$ Teléfono:** El cliente escribe `0x0001` en el descriptor `0x2902` (`SemillaBlePlugin.java`, lín. 189) habilitando notificaciones asíncronas *push* en trozos de `BLE_CHUNK_BYTES = 180 B`:<br>`RES\|<id>\|<httpCode>\|<jsonBody>\n` |

#### Matemática del `ATT_MTU` y Ejemplo Numérico Resuelto de Tiempo de Transferencia
En `BLE 4.0` básico, la unidad máxima de transferencia es $\text{ATT\_MTU} = 23\text{ bytes}$. Como la cabecera de un comando ATT `Handle Value Notification` (`Opcode 0x1B` de `1 B` + `Attribute Handle` de `2 B`) consume `3 bytes`, solo quedan **$23 - 3 = 20\text{ bytes}$ útiles por paquete**!

En `Semilla v3.3`, ambos extremos negocian **`MTU = 512 bytes`** (`BLEDevice::setMTU(512)` en `ble_bridge.cpp` lín. 95, y `g.requestMtu(512)` en `SemillaBlePlugin.java` lín. 150, permitiendo hasta $512 - 3 = 509\text{ B}$ por PDU ATT). Para garantizar compatibilidad universal sin desbordar colas HCI en iPhones con WebBLE (*Bluefy*, cuyo MTU efectivo ronda `185–247 B`) ni en teléfonos Android de gama de entrada, `sendChunkedNotify()` (líneas 76–88) fragmenta a **`BLE_CHUNK_BYTES = 180 bytes`** con una cadencia de control de flujo `vTaskDelay(pdMS_TO_TICKS(10))` (`10 ms`).

Calculemos cuánto tarda en llegar al teléfono un paquete completo de telemetría, topología y chat `GET /api/state` de $L = 3\,600\text{ bytes}$ JSON:
1. **Sin negociación MTU (`20 B` por fragmento, 1 paquete cada intervalo de `22.5 ms`):**

$$
N_{\text{frag, 20B}} = \left\lceil \frac{3\,600}{20} \right\rceil = 180\text{ notificaciones} \implies T \approx 180 \times 22.5\text{ ms} = 4\,050\text{ ms}
$$

   *(¡Más de 4 segundos de congelamiento por cada refresco de pantalla!).*
2. **En `Semilla v3.3` (`MTU = 512`, `BLE_CHUNK_BYTES = 180 B` cada `10 ms`):**

$$
N_{\text{frag, 180B}} = \left\lceil \frac{3\,600}{180} \right\rceil = 20\text{ notificaciones} \implies T \approx 20 \times 10\text{ ms} = 200\text{ ms}
$$

   *(¡20 veces más rápido, logrando actualización fluida a `5 cuadros/segundo` sin cortar tu internet!).*

---

### (d) Física del Árbitro Hardware `TDM` (`WIFI_PS_MIN_MODEM`) y Diagnóstico de Coexistencia

En el silicio del `ESP32-S3-WROOM-1` existe **una única cadena RF de `2.4 GHz` y una sola antena PCB** compartida por tres máquinas de estado simultáneas: (1) `Wi-Fi SoftAP` emitiendo *Beacons* `802.11` cada `100 TU` (`102.4 ms`) en `2437 MHz`, (2) `ESP-NOW` escuchando y transmitiendo malla a `1 Mbps DSSS` en `2437 MHz`, y (3) `BLE GATT` saltando en frecuencia entre `2402` y `2480 MHz`.

```
 MULTIPLEXACION POR DIVISION DE TIEMPO (TDM) EN EL ARBITRO COEX HARDWARE DEL ESP32-S3
 Antena PCB Unica 2.4 GHz
   │
   ▼  Conmutador RF Interno gobernado por Coex Arbiter (WIFI_PS_MIN_MODEM)
 ──┬───────────────────────┬──────────────┬──────────────────────────┬──────────────┬──► Tiempo (ms)
   │  Ventana Wi-Fi/ESPNOW │ Ventana BLE  │   Ventana Wi-Fi/ESPNOW   │ Ventana BLE  │
   │  Canal 6 (2437 MHz)   │ Conn Event   │   Canal 6 (2437 MHz)     │ Adv / Notify │
   │  Beacon AP + RX Malla │ Hop CH k     │   TX/RX AES-256-GCM      │ Chunk 180 B  │
```

Si en `transport_espnow.cpp` dejáramos `esp_wifi_set_ps(WIFI_PS_NONE)`, el baseband Wi-Fi secuestraría el sintetizador `PLL` en `2437 MHz` el 100 % del tiempo: el módem BLE jamás podría sintonizar los canales `37/38/39` ni los saltos `AFH`, provocando un *abort* o desconexión `GATT status 133 / 0x08 (Connection Timeout)`. Para que los tres protocolos convivan sin colapsar se cumplen dos reglas estrictas de hardware [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
1. **Concesión TDM del Módem (`transport_espnow.cpp`, líneas 67–69):** Cuando `ENABLE_BLE_BRIDGE == 1`, se invoca `esp_wifi_set_ps(WIFI_PS_MIN_MODEM)`, que habilita al **Árbitro Hardware de Coexistencia (`Coex Manager`)** para ceder micro-ventanas de milisegundos del `PLL` al controlador `BLE` exactamente en los instantes programados de cada *BLE Connection Event*, regresando de inmediato al Canal 6 para recibir tramas `ESP-NOW`.
2. **Secuencia Inmutable en `setup()` (`Semilla_v2_ESPNOW.ino`, líneas 127–139) y Pausa de Reconexión:** Primero se levanta **`webBegin()` (`SoftAP` en Canal 6)** para anclar el canal primario del `PLL`, segundo **`meshBegin()` (`ESP-NOW`)** sobre ese mismo canal, y tercero **`bleBridgeBegin()` (`Bluedroid GATT`)**. Además, cuando un teléfono cierra sesión Bluetooth, `bleBridgeHandle()` (`ble_bridge.cpp`, líneas 126–130) espera deliberadamente `vTaskDelay(pdMS_TO_TICKS(120))` fuera del callback antes de llamar a `BLEDevice::startAdvertising()`, permitiendo al controlador HCI liberar limpiamente los descriptores DMA de la conexión previa sin fugas de `SRAM`.

#### Matriz de Diagnóstico Práctico en Laboratorio (Seguridad, Memorias y `BLE`)

| Síntoma Observado en Monitor Serial / App | Causa Física o Protocolaria Exacta | Solución Inmediata de Ingeniería |
|---|---|---|
| `qos.authFail` incrementa en `/api/state` y dos nodos no se ven | Los nodos fueron compilados con distinta frase `MESH_NET_PSK` en `config.h`, por lo que `SHA-256` derivó llaves `g_aesKey[32]` diferentes y `GHASH` rechaza el `authTag`. | Unifica `MESH_NET_PSK` en todos los nodos de la misma red y recompila. |
| Error `Sketch too big (110%)` al compilar en Arduino IDE | Esquema de particiones dejado en `Default 4MB (1.2MB APP)`. El binario con `Bluedroid BLE` + `mbedTLS` mide `~1.44 MB`. | Selecciona en `Tools` $\to$ `Flash Size: 16MB` y `Partition Scheme: 16M Flash (3MB APP / 9.9MB FATFS)`. |
| `[SD] Sin MicroSD conectada` pese a tener tarjeta insertada | Tarjeta `SDXC` (`>= 64 GB`) formateada de fábrica en **`exFAT`** (el driver `FATFS` de ESP-IDF solo monta `FAT16 / FAT32`), o pines `38/39/40` sin contacto. | Formatea la tarjeta (ideal `4 GB` a `32 GB SDHC`) explícitamente en **`FAT32`** (tamaño de unidad `32 KB`). |
| En iPhone Safari aparece *"Este navegador no soporta Web Bluetooth"* | Apple deshabilita la API `navigator.bluetooth` dentro de WebKit/Safari nativo en iOS. | En iPhone usa el navegador gratuito **Bluefy** para enlace `BLE` sin perder internet, o conéctate al Wi-Fi `Semilla-X` y usa **Agregar a Pantalla de Inicio** (`http://192.168.4.1`). |
| Conexión `BLE` cae con `GATT 133` al modificar `transport_espnow.cpp` | Alguien cambió `WIFI_PS_MIN_MODEM` por `WIFI_PS_NONE` o llamó `bleBridgeBegin()` antes de fijar el Canal 6 de Wi-Fi. | Restaura `esp_wifi_set_ps(WIFI_PS_MIN_MODEM)` y mantén el orden `webBegin()` $\to$ `meshBegin()` $\to$ `bleBridgeBegin()`. |

---

[&larr; Capítulo 1: Física RF y Malla ESP-NOW](./Capitulo_01_Fundamentos_RF_y_Red_ESPNOW.md) · [Índice](./README.md) · [Siguiente: Capítulo 3 (Disección del Código) &rarr;](./Capitulo_03_Diseccion_Completa_del_Codigo.md)
