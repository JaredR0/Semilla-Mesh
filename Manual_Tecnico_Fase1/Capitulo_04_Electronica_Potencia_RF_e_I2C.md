# Capítulo 4 — Electrónica Profunda: Potencia (`Boost` vs `LDO`), Física del MOSFET `BSS138`, Bus `I²C`, `ADC` y `LoRa`

[&larr; Capítulo 3: Disección del Código](./Capitulo_03_Diseccion_Completa_del_Codigo.md) · [Volver al Índice Maestro](./README.md) · [Capítulo 5: Esquemáticos IEEE y Montaje &rarr;](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md)

---

## 4.1 Electroquímica de la Batería `Li-Po 1S` (`4000 mAh`) y el Circuito Protector `BMS 1S`

En el prototipo Semilla reutilizamos baterías planas de polímero de iones de litio (`Li-Po`) de `4000 mAh` procedentes de tabletas, las cuales incluyen en su borde superior una pequeña tarjeta electrónica verde recubierta con cinta Kapton amarilla: su **BMS (`Battery Management System`) de 1 celda (`1S`)**.

### 4.1.1 Curva real de voltaje de una celda `Li-Po 1S`
Cuando decimos que una batería `Li-Po` es de "`3.7 V`", ese número **no es un voltaje fijo** como el de una fuente regulada; es únicamente su **voltaje nominal promedio** durante la descarga. Químicamente (ánodo de grafito y cátodo de óxido de litio-cobalto $\text{LiCoO}_2$), la diferencia de potencial entre sus terminales varía de forma continua según el estado de carga (`SoC`):

| Estado de Carga (`SoC`) | Voltaje en Terminales ($V_{\text{bat}}$) | Fenómeno Físico / Electroquímico |
|---|---|---|
| **100 % (Recién cargada)** | `4.20 V` | Máxima intercalación segura de iones $\text{Li}^+$ en el grafito. Superar `4.25 V` deposita litio metálico, hincha el electrolito polimérico y causa fuga térmica (*thermal runaway*). |
| **80 % – 30 % (Meseta útil)** | `3.95 V` &rarr; `3.60 V` | Zona plana de operación donde se entrega la mayor parte de los `4000 mAh` (energía nominal $E \approx 3.7\text{ V} \times 4.0\text{ Ah} = 14.8\text{ Wh}$). |
| **10 % (Reserva baja)** | `3.40 V` | Caída acelerada de potencial; la resistencia interna equivalente (`ESR`) de la celda sube. |
| **0 % (Corte seguro)** | `3.00 V` – `2.80 V` | Límite mínimo operativo. Bajar de `2.50 V` disuelve el colector de cobre del ánodo formando dendritas internas que cortocircuitan permanentemente la celda. |

### 4.1.2 Cómo funciona por dentro la "plaquita verde" (`BMS 1S`: `DW01A` + `FS8205A`)
La plaquita verde soldada a las lengüetas de aluminio/níquel de la celda no regula voltaje a `5 V` ni a `3.3 V`; funciona como un **interruptor electrónico bidireccional de emergencia** ubicado en el retorno negativo (`B-` hacia `P-`). Típicamente integra dos chips:
1. **CI supervisor (ej. `DW01A` en encapsulado SOT-23-6):** mide continuamente el voltaje de la celda y la caída de voltaje sobre la resistencia de encendido de los transistores para estimar la corriente.
2. **Doble MOSFET Canal-N en configuración *Back-to-Back* (ej. `FS8205A`):**

¿Por qué se necesitan **dos MOSFETs en serie con sus drenadores unidos** (`Source 1 - Drain 1 = Drain 2 - Source 2`) en lugar de uno solo?
- Como veremos en la Sección 4.5, todo MOSFET de potencia fabricado en silicio posee un **diodo parásito intrínseco (*body diode*)** entre Surtidor y Drenador.
- Si solo existiera un MOSFET, al apagarlo para bloquear la descarga profunda, la corriente aún podría entrar durante la carga (bien), pero si quisiéramos apagarlo para bloquear una **sobrecarga (`> 4.28 V`)**, su diodo intrínseco seguiría conduciendo o viceversa.
- Al colocar dos MOSFETs enfrentados (`M_OD` de *Over-Discharge* y `M_OC` de *Over-Charge*), el `DW01A` puede **cortar independientemente el sentido de descarga** (cuando $V_{\text{bat}} < 2.50\text{ V}$ o ante un cortocircuito `> 3 A`) dejando libre el diodo del otro transistor para aceptar corriente cuando conectes el cargador, o **cortar únicamente el sentido de carga** si un cargador defectuoso intenta superar `4.28 V`.

---

## 4.2 Electrónica de Potencia Conmutada: Cómo Funciona el `Injoinic IP5310` (`Boost Síncrono` + `Power-Path`)

Tu batería entrega entre `3.0 V` y `4.2 V`, pero los sensores analógicos industriales, el `Arduino Nano` y la entrada `VIN` del `ESP32-S3` necesitan un riel firme de **`+5.0 V`**. ¿Cómo es físicamente posible obtener `5.0 V` a partir de `3.7 V` usando corriente directa (`DC`) si un transformador común solo funciona con corriente alterna (`AC`)?

### 4.2.1 Ley de Faraday en el Inductor (`1R0` = `1.0 µH`) y el Convertidor Elevador (*Boost*)
Observa la fotografía de la placa morada del `IP5310`: justo al lado del conector USB-C hay un cubo gris grande marcado **`1R0`**. Ese componente es un **inductor de potencia blindado de $L = 1.0\text{ }\mu\text{H}$** capaz de soportar más de `4.5 A` sin saturar su núcleo magnético de ferrita.

En tus cursos de Física II y Circuitos Eléctricos estudiaste la relación fundamental de un inductor derivada de la **Ley de Inducción de Faraday-Lenz**:

$$
v_L(t) = L \frac{di_L(t)}{dt}
$$

Esta ecuación encierra toda la magia de la electrónica de potencia: **la corriente en un inductor no puede cambiar instantáneamente**. Si intentas interrumpir bruscamente la corriente que circula por la bobina ($\frac{di_L}{dt}$ negativo y enorme), el campo magnético colapsa e induce el voltaje $v_L$ que sea necesario para obligar a que la corriente siga fluyendo en la misma dirección.

El `IP5310` conmuta internamente a una frecuencia de **$f_{sw} = 500\text{ kHz}$** (cada ciclo completo dura apenas $T = \frac{1}{500\,000\text{ Hz}} = 2.0\text{ }\mu\text{s}$), dividiendo cada ciclo de `2 µs` en dos fases:

1. **Fase 1 — Almacenamiento Magnético ($0 < t \le D\cdot T$, interruptor inferior `MOSFET Low-Side` cerrado a `GND`):**
   - El inductor queda conectado directamente en paralelo con la batería $V_{\text{bat}} = 3.7\text{ V}$.
   - La corriente en la bobina crece linealmente con pendiente $\frac{di_L}{dt} = \frac{V_{\text{bat}}}{L} = \frac{3.7\text{ V}}{1.0\text{ }\mu\text{H}} = 3.7\text{ A}/\mu\text{s}$, almacenando energía en su campo magnético dada por:

$$
E_L = \frac{1}{2} L I_L^2
$$

2. **Fase 2 — Bombeo hacia la Salida ($D\cdot T < t \le T$, `MOSFET Low-Side` se abre y `MOSFET High-Side` conecta hacia `+5V0`):**
   - Al abrir el camino a tierra, la corriente del inductor se rehúsa a detenerse. La polaridad de $v_L$ **se invierte**, quedando el inductor **en serie aditiva con la batería** ($V_{\text{out}} = V_{\text{bat}} + v_L$), empujando carga hacia el capacitor de salida a `5.0 V`.

En estado estacionario, el balance voltio-segundo sobre el inductor ($\int_0^T v_L(t)\,dt = 0$) demuestra que el voltaje de salida depende del **ciclo de trabajo (`Duty Cycle`, $D$)**:

$$
V_{\text{bat}} \cdot (D T) + (V_{\text{bat}} - V_{\text{out}})\cdot (1 - D)T = 0 \implies V_{\text{out}} = \frac{V_{\text{bat}}}{1 - D} \implies D = 1 - \frac{V_{\text{bat}}}{V_{\text{out}}}
$$

- Cuando la batería está a `3.7 V` y queremos $V_{\text{out}} = 5.0\text{ V}$, el `IP5310` ajusta automáticamente $D = 1 - \frac{3.7}{5.0} = 0.26$ (`26 %` del ciclo cargando la bobina y `74 %` descargándola al riel de `+5V0`).
- Conforme la batería baja a `3.2 V`, el lazo de control interno sube $D = 1 - \frac{3.2}{5.0} = 0.36$ (`36 %`), manteniendo los **`+5.0 V` perfectamente constantes** aunque la batería se esté agotando.

### 4.2.2 Rectificación Síncrona vs Diodo Schottky (Eficiencia del `93 %`)
En un convertidor *Boost* clásico de libro básico, el interruptor superior es un diodo Schottky. Pero incluso un buen diodo Schottky tiene una caída directa $V_F \approx 0.40\text{ V}$. A `1 A` de salida, solo el diodo desperdiciaría $P = 0.40\text{ V} \times 1\text{ A} = 0.40\text{ W}$ en calor (`8 %` de pérdida directa).

El `Injoinic IP5310` es un **convertidor *Boost* síncrono** [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): reemplaza el diodo Schottky por un **segundo MOSFET interno de bajísima resistencia ($R_{DS(\text{on})} \approx 20\text{ m}\Omega$)** sincronizado exactamente en contrafase con el primero. A `1 A`, la caída en ese MOSFET es $V = I \cdot R_{DS(\text{on})} = 0.02\text{ V}$ ($P = 0.02\text{ W}$), elevando la eficiencia de conversión a **$\eta \approx 91\text{ \%} - 93\text{ \%}$**.

### 4.2.3 Por qué el `TP4056` simple fallaba en campo y cómo lo resuelve el *Power-Path* del `IP5310`
Como bien analizaste en el artículo técnico de Zak Kemble sobre *Load Sharing*, conectar un cargador lineal `TP4056` directamente en paralelo con la batería y con la carga del nodo provoca **dos fallas graves**:
1. **Fallo de corte de carga (*False Termination Failure*):** El `TP4056` decide que la batería llegó al `100 %` cuando la corriente cae por debajo de $\frac{1}{10} I_{\text{prog}}$ (ej. `< 100 mA`). Pero si el `ESP32-S3` y los sensores están encendidos consumiendo `150 mA` continuos, la corriente que sale del `TP4056` **jamás baja de `150 mA`**. El `TP4056` cree que la batería sigue absorbiendo carga y mantiene `4.20 V` indefinidamente sobre la celda llena, degradándola y calentándola peligrosamente.
2. **Bloqueo por batería agotada:** Si la batería cae a corte de `BMS`, conectar una fuente USB débil con la carga pegada directamente a la batería hunde el voltaje de arranque.

El `IP5310` integra en silicio una arquitectura **Power-Path (*Load Sharing*)** [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
- Cuando conectas `5 V` al puerto **USB-C**, el `IP5310` alimenta el riel de salida del nodo directamente desde la entrada USB mientras un **lazo de corriente separado y medido de forma independiente** carga la batería `Li-Po` (curva `CC/CV`: corriente constante hasta `4.20 V` y luego voltaje constante hasta cortar limpiamente la carga de la celda, sin importar cuánto esté consumiendo el `ESP32-S3`).
- Cuando desconectas el cable USB-C, conmuta en microsegundos al modo *Boost* desde `BT1` sin reiniciar el microcontrolador.

### 4.2.4 Umbral de Auto-Apagado (`~50 mA`) y Cálculo Real de Autonomía
Todo chip diseñado para *Power Banks* como el `IP5310` tiene una característica que un ingeniero electrónico debe conocer: si el consumo en la salida `+5.0 V` cae por debajo de **`~45 mA – 50 mA` durante más de `32 segundos`**, el `IP5310` asume que desconectaste el teléfono y **entra en modo *Standby* apagando los `+5.0 V`** [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

Verifiquemos matemáticamente por qué en **Semilla v3.3** el `IP5310` **permanece encendido de forma continua sin apagarse solo**:

| Subsistema Activo en el Nodo Semilla | Riel de Alimentación | Corriente Promedio Activa |
|---|---|---|
| `ESP32-S3-WROOM-1` (`Wi-Fi/ESP-NOW` RX continuo + `BLE` Advertising + `WIFI_PS_MIN_MODEM`) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `+5V0` (`VIN`) | `~95 mA` (picos cortos de `340 mA` en TX) |
| `Arduino Nano` (`ATmega328P @ 16 MHz` + LED power) [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `+5V0` | `~19 mA` |
| `SX1276 915 MHz` (en espera / recepción `LoRa` sobre `+3V3` vía LDO lineal) [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `+3V3` (corriente reflejada 1:1 en `+5V0`) | `~12 mA` (`120 mA` durante TX `+20 dBm`) |
| `TCA9548A` + `BSS138` + sensores `I²C`/analógicos base | `+3V3` / `+5V0` | `~15 mA` – `23 mA` |
| **Corriente Total en el Riel `+5.0 V` ($I_{\text{5V}}$)** | **`+5V0`** | **`~141 mA – 149 mA` (`>> 50 mA` umbral)** |

> **Nota de diseño para fases futuras con *Deep Sleep*:** Como `149 mA` es casi el triple del umbral de `50 mA`, el `IP5310` nunca se duerme por error en Fase I. Si en el futuro programas el `ESP32-S3` para entrar en *Deep Sleep* (`< 1 mA`), sí deberás pulsar un pulso breve de carga (*dummy load* de `60 mA` por `50 ms` cada `20 s` con un transistor) o cambiar a un regulador sin auto-standby (`TPS63020`).

**Cálculo de autonomía real con tu celda de `4000 mAh`:**
Por conservación de la energía ($P_{\text{bat}} \cdot \eta = P_{\text{out}}$), para entregar $P_{\text{out}} = 5.0\text{ V} \times 0.149\text{ A} = 0.745\text{ W}$ con eficiencia $\eta = 0.91$ del `IP5310` y asumiendo un `85 %` de capacidad útil envejecida en una batería recuperada de tableta ($0.85 \times 14.8\text{ Wh} = 12.58\text{ Wh}$):

$$
P_{\text{bat}} = \frac{0.745\text{ W}}{0.91} = 0.819\text{ W} \implies t_{\text{autonomía}} = \frac{12.58\text{ Wh}}{0.819\text{ W}} \approx \mathbf{15.4\text{ a }16.5\text{ horas continuas}}
$$

---

## 4.3 Regulación Lineal `LDO` (`AMS1117-3.3`) y la Física del Desacoplo en Paralelo (`100 µF` + `100 nF`)

### 4.3.1 ¿Por qué no alimentar el radio `LoRa SX1276` desde el pin `3V3` del `ESP32-S3` ni con otro convertidor conmutado?
1. **Sobrecarga del regulador interno de la placa `ESP32-S3`:** El `ESP32-S3-WROOM-1` llega a pedir picos instantáneos de **`340 mA – 355 mA`** cuando transmite tramas `802.11b` a `+19.5 dBm` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Si además cuelgas de su pequeño regulador onboard los `120 mA` de transmisión del `SX1276` + el `TCA9548A` + la tarjeta `MicroSD` (`~80 mA` al escribir), provocas una caída momentánea de tensión (*brownout* `< 2.8 V`) que reinicia el procesador.
2. **Limpieza espectral para RF (`PSRR` de un `LDO`):** El `IP5310` conmuta a `500 kHz`, dejando en el riel de `+5.0 V` un pequeño **rizado (*ripple*)** triangular de `~30 mVpp a 50 mVpp`. Un transceptor de radio ultra-sensible como el `SX1276` (que detecta señales de `-137 dBm`, equivalentes a **fracciones de microvoltio** en la antena) ve degradada su relación señal-ruido si su alimentación `VCC` tiembla a `500 kHz`.

El **`AMS1117-3.3`** [[12]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) es un **regulador lineal `LDO` (*Low-Dropout Regulator*)**: no tiene bobinas ni conmuta. Internamente usa un amplificador operacional de error que compara una referencia de banda prohibida (*bandgap* de `1.25 V`) contra la salida y ajusta de forma continua la resistencia de un transistor de paso en serie, actuando como una "válvula hidráulica activa" que absorbe los `1.7 V` sobrantes ($5.0\text{ V} - 3.3\text{ V}$) y atenúa el rizado de entrada en **`~60 dB a 65 dB` (`PSRR`)**, entregando un riel **`+3V3` limpio (`< 5 mVpp`)**.

**Verificación térmica del `AMS1117-3.3`:**
La potencia disipada en calor en todo regulador lineal es el producto de la caída de voltaje por la corriente de carga:

$$
P_D = (V_{\text{in}} - V_{\text{out}}) \cdot I_{\text{carga}}
$$

- **En reposo/recepción (`SX1276` RX `12 mA` + `TCA9548A` y sensores `3.3 V` `~10 mA` = `22 mA`):**

$$
P_{D(\text{prom})} = (5.0\text{ V} - 3.3\text{ V}) \times 0.022\text{ A} = \mathbf{0.037\text{ W}\text{ (37 mW)}}
$$

- **En pico de transmisión `LoRa` (`130 mA` totales):**

$$
P_{D(\text{pico})} = 1.7\text{ V} \times 0.130\text{ A} = \mathbf{0.221\text{ W}\text{ (221 mW)}}
$$

Con una resistencia térmica unión-ambiente $R_{\theta JA} \approx 90\text{ }^\circ\text{C/W}$ en encapsulado `SOT-223`, el incremento de temperatura promedio es apenas $\Delta T = 0.037 \times 90 \approx \mathbf{3.3\text{ }^\circ\text{C}}$ por encima del ambiente (completamente frío al tacto y lejísimos del límite de `125 °C`).

### 4.3.2 Pregunta Clásica de Examen de Ingeniería Electrónica: ¿Por qué ponemos un capacitor de `100 µF` en paralelo con uno de `100 nF`?
Si en Circuitos I aprendiste que dos capacitores en paralelo simplemente se suman ($C_{\text{eq}} = 100\text{ }\mu\text{F} + 0.1\text{ }\mu\text{F} = 100.1\text{ }\mu\text{F}$), podrías preguntarte: *¿Qué sentido físico tiene agregar `0.1 µF` (`100 nF`) si la tolerancia del capacitor electrolítico de `100 µF` ya es de `±20 %` (`±20 µF`)?*

La respuesta está en que **un capacitor real NO es un capacitor ideal**: debido a sus patas metálicas, láminas enrolladas y dieléctrico, su modelo físico real es un **circuito `RLC` en serie** compuesto por su capacitancia $C$, su resistencia serie equivalente (**`ESR`**) y su inductancia serie parásita (**`ESL`**), cuya impedancia total a la frecuencia $f$ es:

$$
|Z(f)| = \sqrt{\text{ESR}^2 + \left(2\pi f \cdot \text{ESL} - \frac{1}{2\pi f C}\right)^2}
$$

1. **El capacitor electrolítico de aluminio (`100 µF`) — "El Tanque de Agua Local":**
   - Está construido con láminas largas de aluminio enrolladas en espiral humedecidas en electrolito líquido. Ese rollo en espiral tiene una inductancia parásita **`ESL` alta** y una **`ESR` moderada (`0.5 Ω – 2 Ω`)**.
   - Por debajo de `~50 kHz` domina $\frac{1}{2\pi f C}$ y entrega reservas masivas de carga durante milisegundos cuando el radio transmite. Pero **por encima de `~1 MHz` domina $2\pi f \cdot \text{ESL}$**: ¡el electrolítico deja de comportarse como capacitor y se comporta como un **inductor** incapaz de responder a transitorios rápidos!
2. **El capacitor cerámico multicapa `MLCC X7R` (`100 nF` = código `104`) — "El Amortiguador de Alta Frecuencia":**
   - Está construido con placas planas microscópicas apiladas sin enrollar (`ESR < 0.02 Ω`, `ESL < 1 nH`).
   - Entre **`1 MHz` y `50 MHz`** (justo la velocidad a la que conmutan las compuertas CMOS del `ESP32-S3`, el reloj `SPI` de `20 MHz` y los armónicos del `SX1276`), su impedancia cae a centésimas de ohmio, cortocircuitando el ruido de alta frecuencia directamente a `GND` antes de que viaje por los cables.
   - **Regla física de montaje:** Para que no agregues inductancia extra con cables largos, cada capacitor cerámico de **`100 nF` debe soldarse a menos de `1 cm` de los pines `VCC` y `GND`** de cada integrado (`SX1276`, `AMS1117`, `TCA9548A`).

---

## 4.4 Física del Bus `I²C`: Salidas *Open-Drain* vs *Push-Pull* y Cálculo Exacto de Resistencias *Pull-Up* ($R_p$)

### 4.4.1 ¿Por qué `I²C` usa Drenador Abierto (*Open-Drain*) y nunca *Push-Pull*?
Un pin GPIO normal (como el que enciende un LED o mueve `SPI`) tiene una etapa de salida **Push-Pull** formada por dos transistores complementarios: un `P-MOS` arriba conectado a `VCC` ("empuja" `3.3 V` para un `1` lógico) y un `N-MOS` abajo conectado a `GND` ("jala" a `0 V` para un `0` lógico).

Imagina qué ocurriría si conectas **10 chips al mismo cable `SDA`** usando salidas *Push-Pull*: en el instante en que el Maestro pone `SDA = 3.3 V` (`P-MOS` cerrado a `VCC`) y un Esclavo responde un bit `ACK = 0 V` (`N-MOS` cerrado a `GND`), **creas un cortocircuito directo entre `VCC` y `GND`** a través de ambos transistores, quemando los pines de los chips.

Para evitarlo de raíz, Philips/NXP diseñó el estándar **`I²C` (`UM10204`)** [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) eliminando el transistor superior `P-MOS`. Cada chip conectado a `SDA` y `SCL` tiene únicamente el MOSFET inferior a tierra (**Drenador Abierto / *Open-Drain***):
- **Ningún dispositivo en el bus `I²C` puede inyectar voltaje positivo.** Un chip solo puede hacer dos cosas: **cerrar su MOSFET a `GND`** (forzando un `0` lógico en el cable) o **soltar el MOSFET en alta impedancia** (dejando libre el cable).
- Una única **resistencia externa de *Pull-Up* ($R_p$)** conectada a `+3.3 V` se encarga de subir suavemente la línea al `1` lógico cuando todos los chips sueltan el cable. Si dos chips hablan a la vez (uno suelta `1` y el otro jala `0`), gana el `0` sin ningún cortocircuito (*Wired-AND*).

### 4.4.2 Deducción Matemática de $R_{p(\min)}$ y $R_{p(\max)}$ con Constante de Tiempo $\tau = R_p C_b$
Muchos tutoriales dicen "pon `4.7 kΩ` en `I²C`" como receta mágica. Como futuro ingeniero electrónico, calculemos con las ecuaciones oficiales de **`NXP UM10204` (Sección 7.1)** [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) el rango exacto permitido en Semilla (`Fast-Mode` a `400 kHz` o `Standard-Mode` a `100 kHz` con $V_{DD} = 3.3\text{ V}$):

1. **Límite Inferior $R_{p(\min)}$ (por corriente máxima del MOSFET interno):**
   Cuando un chip jala `SDA` a `0`, el estándar exige que el voltaje baje al menos a $V_{OL(\max)} = 0.4\text{ V}$ sin obligar al pequeño MOSFET del chip a hundir más de $I_{OL(\max)} = 3.0\text{ mA}$:

$$
R_{p(\min)} = \frac{V_{DD} - V_{OL(\max)}}{I_{OL(\max)}} = \frac{3.3\text{ V} - 0.4\text{ V}}{0.003\text{ A}} = \mathbf{966.7\text{ }\Omega}
$$

   *(Cualquier resistencia menor a `1 kΩ` sobrecarga el transistor interno de los sensores y les impide bajar la línea hasta un `0` válido).*

2. **Límite Superior $R_{p(\max)}$ (por constante de tiempo `RC` de carga de la capacitancia parásita del cableado $C_b$):**
   Todos los cables, pistas de PCB y pines de entrada suman una capacitancia parásita total a tierra $C_b$ (en un nodo compacto como Semilla, $C_b \approx 120\text{ pF}$). Cuando los chips sueltan la línea, el voltaje no sube en ángulo recto; se carga exponencialmente a través de $R_p$:

$$
v_{\text{SDA}}(t) = V_{DD}\left(1 - e^{-t / (R_p C_b)}\right)
$$

   El tiempo de subida $t_r$ se mide entre los umbrales lógicos del `30 %` ($0.3\,V_{DD}$) y el `70 %` ($0.7\,V_{DD}$):

$$
t_r = R_p C_b \ln(1 - 0.3)^{-1} - R_p C_b \ln(1 - 0.7)^{-1} \implies t_r = R_p C_b \left[\ln\left(\frac{0.7}{0.3}\right)\right] = \mathbf{0.8473 \cdot R_p C_b}
$$

   - Para **`Standard-Mode` (`100 kHz`, $t_{r(\max)} = 1000\text{ ns}$)** con $C_b = 120\text{ pF}$:

$$
R_{p(\max, 100\text{k})} = \frac{1000 \times 10^{-9}\text{ s}}{0.8473 \times 120 \times 10^{-12}\text{ F}} = \mathbf{9.83\text{ k}\Omega}
$$

   - Para **`Fast-Mode` (`400 kHz`, $t_{r(\max)} = 300\text{ ns}$)** con $C_b = 120\text{ pF}$:

$$
R_{p(\max, 400\text{k})} = \frac{300 \times 10^{-9}\text{ s}}{0.8473 \times 120 \times 10^{-12}\text{ F}} = \mathbf{2.95\text{ k}\Omega}
$$

**Conclusión de Ingeniería:** Como la placa morada del `TCA9548A` ya trae resistencias pull-up de `10 kΩ` y nuestro bus principal a `100 kHz` incorpora pull-ups de **`4.7 kΩ`** (quedando la combinación equivalente cerca de `3.2 kΩ`, justo en el centro óptimo entre `967 Ω` y `9.83 kΩ`), los flancos exponenciales suben limpios y cuadrados sin consumir corriente excesiva.

---

## 4.5 El Traductor Bidireccional `MOSFET BSS138` (`3.3 V` &harr; `5.0 V`): Análisis Completo en 3 Estados

El `ESP32-S3` y el `TCA9548A` operan a **`3.3 V`** (sus pines **no toleran `5.0 V`**; inyectar `5 V` daña la compuerta de óxido CMOS), mientras que el `Arduino Nano` opera a **`5.0 V`** (su estándar `ATmega328P` exige al menos $V_{IH} = 0.7\,V_{CC} = 3.5\text{ V}$ en los pines `I²C` `A4/A5` [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), por lo que `3.3 V` queda peligrosamente al borde del umbral de ruido).

El módulo azul de 4 canales que compraste implementa la célebre nota de aplicación **`Philips/NXP AN97055`** [[17]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) usando por cada canal un solo **MOSFET Canal-N de enriquecimiento `BSS138`** ($V_{GS(\text{th})} \approx 0.8\text{ V} - 1.5\text{ V}$) [[18]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) y dos resistencias de `10 kΩ`:
- **Gate (`G`, Compuerta):** conectada permanentemente a `LV = +3.3 V`.
- **Source (`S`, Surtidor):** conectada al lado de bajo voltaje `SDA_3V3` (con pull-up $R_1 = 10\text{ k}\Omega$ a `+3.3 V`).
- **Drain (`D`, Drenador):** conectado al lado de alto voltaje `SDA_5V` (con pull-up $R_2 = 10\text{ k}\Omega$ a `+5.0 V`).
- **Diodo intrínseco (*Body Diode*):** apunta internamente **del Surtidor (`S`) hacia el Drenador (`D`)**.

Analicemos físicamente cómo traduce voltajes en **ambas direcciones** sin ningún chip de control de dirección:

| Estado del Bus | Quién habla | Voltajes en `G`, `S`, `D` y $V_{GS} = V_G - V_S$ | Qué ocurre dentro del MOSFET `BSS138` |
|---|---|---|---|
| **1. Reposo (`1` lógico en ambos lados)** | Nadie jala a tierra | $V_G = 3.3\text{ V}$, $V_S = 3.3\text{ V} \implies \mathbf{V_{GS} = 0\text{ V}}$ | Como $V_{GS} = 0\text{ V} < V_{GS(\text{th})}$, **el MOSFET está APAGADO (abierto)**. El diodo intrínseco tiene `3.3 V` en el ánodo (`S`) y `5.0 V` en el cátodo (`D`), quedando **polarizado en inversa (bloqueado)**. Así, el lado izquierdo descansa tranquilo a **`3.3 V`** y el lado derecho a **`5.0 V`** sin mezclarse. |
| **2. El `ESP32-S3` (`3.3 V`) envía un `0`** | Lado `LV` jala `S` a `0 V` | $V_G = 3.3\text{ V}$, $V_S = 0.0\text{ V} \implies \mathbf{V_{GS} = +3.3\text{ V}}$ | ¡Como $V_{GS} = 3.3\text{ V} > 1.3\text{ V}$, **el canal del MOSFET se ENCIENDE fuertemente**! Conecta el Drenador (`D`) directamente al Surtidor (`0 V`), bajando `SDA_5V` a **`0.0 V`** para que el `Arduino Nano` lea un `0` perfecto. |
| **3. El `Arduino Nano` (`5.0 V`) envía un `0`** | Lado `HV` jala `D` a `0 V` | Al instante inicial $V_D = 0\text{ V}$ y $V_S = 3.3\text{ V}$ | Primero, el **diodo intrínseco (`S` &rarr; `D`) queda polarizado en directa** y empieza a descargar `S` hasta $V_S \approx 0.7\text{ V}$. En ese mismo microsegundo, $V_{GS} = 3.3\text{ V} - 0.7\text{ V} = \mathbf{+2.6\text{ V} > V_{GS(\text{th})}}$, ¡lo cual **ENCIENDE el canal del MOSFET en sentido inverso** y termina de jalar `S` (`SDA_3V3`) hasta **`0.0 V`** eliminando incluso la caída de `0.7 V` del diodo! |

Esta elegancia electrónica explica por qué el circuito con `BSS138` es el estándar mundial para puentes `I²C` mixtos `3.3 V ↔ 5.0 V`.

---

## 4.6 Multiplexor `TCA9548A`, el `ADC SAR` de 10 Bits del `Arduino Nano 5 V` y el Protocolo `Semilla-Bus`

### 4.6.1 Cómo funciona por dentro la Matriz CMOS del `TCA9548A` (`0x70`)
Muchos sensores digitales comerciales tienen su dirección `I²C` fija de fábrica (por ejemplo, dos sensores de luz `BH1750` en `0x23` o dos `AHT20` en `0x38`). Si conectas dos al mismo cable `SDA/SCL`, ambos responden al mismo tiempo y corrompen la trama.

El **`Texas Instruments TCA9548A`** [[13]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) es una **matriz de 8 pares de interruptores analógicos CMOS (*Transmission Gates*)** controlada por un único registro interno de 8 bits en la dirección `0x70` (`A0 = A1 = A2 = GND`):
- Para abrir únicamente el canal `k` (`0..7`), el `ESP32-S3` ejecuta `Wire.beginTransmission(0x70); Wire.write(1 << k); Wire.endTransmission();`.
- Los interruptores CMOS son bidireccionales de muy baja resistencia ($R_{\text{on}} \approx 10\text{ }\Omega$): una vez cerrado el canal `k`, el `ESP32-S3` conversa directamente con el sensor colgado en `SDk/SCk` como si los otros 7 canales no existieran físicamente, aislando incluso la capacitancia parásita de los demás ramales.

### 4.6.2 Cómo convierte voltajes en números el `Arduino Nano` (`ADC SAR` de 10 Bits del `ATmega328P`)
Para los sensores analógicos que requieren alimentación y excursión completa de **`0 V a 5.0 V`** (humedad de suelo capacitiva, gases serie `MQ`, efecto Hall lineal, celdas de presión analógicas), usamos el **`Arduino Nano` (`ATmega328P @ 16 MHz`)** conectado al **Canal 0 (`SD0/SC0`)** del `TCA9548A` a través del traductor `BSS138`.

¿Cómo transforma físicamente el `ATmega328P` un voltaje continuo $V_{\text{in}} \in [0, 5.0\text{ V}]$ en un número entero entre `0` y `1023` [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)? Utiliza un **ADC de Aproximaciones Sucesivas (`SAR`, *Successive Approximation Register*)** de $N = 10\text{ bits}$:
1. **Sample & Hold (`S/H`):** Al iniciar `analogRead(A0)`, un pequeño interruptor interno carga un capacitor de muestreo de `14 pF` con el voltaje del sensor y luego se abre para "congelar" ese voltaje durante la conversión (`~104 µs`).
2. **Búsqueda Binaria en 10 pasos con un `DAC` interno:** El registro `SAR` funciona exactamente como una balanza de precisión de 10 pesas binarias ($\frac{V_{\text{ref}}}{2}, \frac{V_{\text{ref}}}{4}, \dots, \frac{V_{\text{ref}}}{1024}$):
   - Paso 1 (Bit 9, MSB): compara $V_{\text{in}}$ contra $\frac{5.0\text{ V}}{2} = 2.50\text{ V}$. Si $V_{\text{in}} \ge 2.50\text{ V}$, deja el bit 9 en `1`; si es menor, lo pone en `0`.
   - Paso 2 (Bit 8): prueba el siguiente cuarto de escala (`3.75 V` o `1.25 V`), y así sucesivamente durante 10 ciclos de reloj `ADC`, convergiendo al código digital entero:

$$
\text{ADC}_{10\text{b}} = \left\lfloor \frac{V_{\text{in}}}{V_{\text{ref}}} \times 1024 \right\rfloor, \quad \Delta V_{\text{LSB}} = \frac{5.00\text{ V}}{1024} = \mathbf{4.883\text{ mV por escalón}}
$$

**Ventaja frente al ADC nativo del `ESP32-S3`:** El ADC del `ESP32` solo mide hasta `~3.1 V` con no-linealidad pronunciada en los extremos (`< 150 mV` y `> 2.5 V`) y exigiría soldar divisores resistivos de precisión a cada sensor de `5 V`. El `ATmega328P` mide de **`0.000 V` a `5.000 V` de extremo a extremo de forma lineal** sin divisores externos y además puede medir pulsos digitales de `5 V` (como el eco de un ultrasónico `HC-SR04`) usando `pulseIn()` sin bloquear al `ESP32-S3`.

### 4.6.3 Trama Estándar `Semilla-Bus` de 8 Bytes (Inspirada en `IEEE Std 1451.4 TEDS`)
Inspirándonos en el concepto de hoja de datos electrónica del transductor (**TEDS, `IEEE Std 1451.4`** [[19]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), cualquier `Arduino Nano` (configurado como esclavo `I²C` en `0x20..0x27`) responde a `Wire.requestFrom(0x20, 8)` con exactamente **8 bytes autodescriptivos**:

| Byte | Nombre | Contenido Exacto | Propósito |
|---|---|---|---|
| `0` | `magic` | `0x53` (`'S'` en ASCII) | Confirma que el dispositivo en `0x20` es un módulo `Semilla-Bus` real y no ruido en el bus. |
| `1` | `sensorType` | `0x01`=Suelo/Temp-Hum, `0x02`=Presión, `0x03`=Gas MQ, `0x04`=PM2.5/10, `0x05`=pH, `0x06`=UV/Luz, `0x07`=AC Vrms/Irms, `0x08`=Vibración/Hall | El `ESP32-S3` identifica automáticamente qué magnitud y unidad mostrar en la App (`SemillaBusSensorType` en `i2c_plugplay.h`). |
| `2..3` | `val1` (`int16_t` LE) | Valor primario escalado $\times 100$ (ej. `4520` &rarr; `45.20 %`) | Evita errores de formato `float` entre arquitecturas AVR de 8 bits y Xtensa de 32 bits. |
| `4..5` | `val2` (`int16_t` LE) | Valor secundario escalado $\times 100$ (ej. ADC crudo o umbral digital) | Permite entregar dos canales por módulo inteligente. |
| `6` | `statusFlags` | Bit 0: `READY`, Bit 1: `WARMING_UP` (ej. calefactor de sensor `MQ`), Bit 2: `ALERT` | Informa al `ESP32-S3` si la lectura ya es válida. |
| `7` | `checksumXor` | `byte[0] ^ byte[1] ^ ... ^ byte[6]` | Detecta cualquier bit corrupto en el cable `I²C` antes de publicar el dato a la malla. |

**Estructura mínima del Sketch Esclavo en el `Arduino Nano`:**
```cpp
#include <Wire.h>

volatile int16_t g_val1 = 0, g_val2 = 0;
const uint8_t SLAVE_ADDR  = 0x20;
const uint8_t SENSOR_TYPE = 0x01; // 0x01 = Humedad de Suelo

void onI2CRequest() {
  uint8_t frame[8];
  frame[0] = 0x53;                          // 'S' Magic
  frame[1] = SENSOR_TYPE;
  frame[2] = (uint8_t)(g_val1 & 0xFF);      // Little-Endian LSB
  frame[3] = (uint8_t)((g_val1 >> 8) & 0xFF);
  frame[4] = (uint8_t)(g_val2 & 0xFF);
  frame[5] = (uint8_t)((g_val2 >> 8) & 0xFF);
  frame[6] = 0x01;                          // Bit 0: READY
  uint8_t cs = 0;
  for (uint8_t i = 0; i < 7; i++) cs ^= frame[i];
  frame[7] = cs;
  Wire.write(frame, 8);
}

void setup() {
  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(onI2CRequest);
}

void loop() {
  int raw = analogRead(A0);                 // 0..1023 (0..5.0V)
  // Ejemplo calibracion suelo: 850 (seco=0%) .. 350 (agua=100%)
  long pct_x100 = map(constrain(raw, 350, 850), 850, 350, 0, 10000);
  noInterrupts();                           // Escritura atomica en AVR 8-bit!
  g_val1 = (int16_t)pct_x100;
  g_val2 = (int16_t)raw;
  interrupts();
  delay(100);
}
```
> **Detalle formativo crucial (`noInterrupts()` en AVR de 8 bits):** Como el `ATmega328P` es un procesador de **8 bits**, actualizar una variable `int16_t` de 16 bits (`2 bytes`) toma **dos instrucciones de máquina separadas**. Si la interrupción `I²C` `onI2CRequest()` cayera justo a la mitad de esas dos instrucciones, enviaría un byte nuevo mezclado con un byte viejo (*tearing*). Encerrar la copia en `noInterrupts() / interrupts()` garantiza atomicidad absoluta.

---

## 4.7 Radio de Largo Alcance `Semtech SX1276` (`915 MHz LoRa`), Separación de Buses `SD_MMC` vs `SPI` y Física de Antena (`VSWR`)

### 4.7.1 Por qué `SD_MMC 1-bit` (`GPIO 38/39/40`) deja un Bus `FSPI` 100 % Puro para el `SX1276`
En muchos proyectos con Arduino/ESP32, conectar una tarjeta MicroSD y un radio `LoRa` al mismo bus `SPI` causa cuelgues aleatorios: las tarjetas SD mantienen ocupada la línea `MISO` varios milisegundos mientras terminan de escribir un bloque interno de `512 bytes`, bloqueando la interrupción urgente `DIO0` cuando llega un paquete de radio.

En tu placa `ESP32-S3-WROOM-1 N16R8`, el zócalo `MicroSD` integrado en la parte inferior está cableado de fábrica al periférico dedicado **`SD_MMC` en modo 1-bit** (`CMD = GPIO 38`, `CLK = GPIO 39`, `D0 = GPIO 40`) [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Eso nos da una ventaja arquitectónica enorme:
- La `MicroSD` tiene su propia autopista independiente a `20 MHz`.
- El periférico **`FSPI` (`CS/NSS = GPIO 10`, `MOSI = GPIO 11`, `SCK = GPIO 12`, `MISO = GPIO 13`, más `RESET = GPIO 14` y `DIO0 = GPIO 9`)** queda **100 % dedicado en exclusiva al transceptor `Semtech SX1276` (`915 MHz`)**, con cero colisiones de bus.
- Además, recuerda siempre la regla de silicio del módulo `N16R8`: los pines **`GPIO 26` al `GPIO 37` jamás deben tocarse**, pues conectan internamente la Flash de `16 MB` y la `PSRAM` Octal de `8 MB` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

### 4.7.2 Qué es físicamente la modulación `LoRa CSS` (*Chirp Spread Spectrum*)
Mientras que `Wi-Fi / ESP-NOW` modula cambios bruscos de fase a `2.4 GHz`, el **`Semtech SX1276`** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) emplea **espectro ensanchado por *Chirps* (`CSS`)** en la banda libre `ISM` de las Américas (**`915 MHz`**, `902–928 MHz`):
- Un **Chirp** (literalmente "gorjeo de ave") es una onda sinusoidal cuya frecuencia barre linealmente hacia arriba (*up-chirp*) desde $f_{\min}$ hasta $f_{\max} = f_{\min} + BW$ a lo largo de la duración de un símbolo $T_s$:

$$
f(t) = f_{\min} + \frac{BW}{T_s}\,t
$$

- El **Factor de Ensanchamiento (`Spreading Factor`, $\text{SF} \in \{7, 8, \dots, 12\}$)** define cuántos *chips* componen un símbolo ($2^{\text{SF}}$ chips):

$$
T_s = \frac{2^{\text{SF}}}{BW}
$$

- Cada incremento de `+1` en `SF` **duplica el tiempo en el aire** (mitad de velocidad en bps), pero le permite al correlador matemático del `SX1276` integrar el doble de energía y ganar **`~2.5 dB` adicionales de sensibilidad**, llegando a decodificar paquetes a **`-137 dBm` (`SNR = -20 dB`)**, ¡es decir, señales cuya potencia es **100 veces más débil que el ruido térmico de fondo**! Por eso `SX1276` actúa como enlace troncal kilométrico complementario a la malla rápida local `ESP-NOW`.

### 4.7.3 Física de Líneas de Transmisión e Impedancia (`VSWR`): Por qué NUNCA debes energizar el `SX1276` sin su antena soldada
En los módulos `SX1276 915 MHz` con bordes almenados (*castellated pads* de paso `2.00 mm`) que adquiriste, viene incluido un **resorte helicoidal de cobre/acero (`ANT1`)**. Existe una regla sagrada de laboratorio de RF: **jamás transmitas con el `SX1276` si la antena no está soldada al pad `ANT`**. Entendamos por qué desde la teoría electromagnética de líneas de transmisión:

La etapa de salida del amplificador de potencia (`PA_BOOST`, hasta `+20 dBm = 100 mW`) está diseñada para entregar su onda electromagnética hacia una carga de impedancia característica **$Z_0 = 50\text{ }\Omega$**. Cuando la onda llega al extremo del pad `ANT` y encuentra una impedancia de carga $Z_L$, la fracción de onda que rebota hacia atrás está dada por el **coeficiente de reflexión $\Gamma$**:

$$
\Gamma = \frac{Z_L - Z_0}{Z_L + Z_0}, \qquad \text{VSWR} = \frac{1 + |\Gamma|}{1 - |\Gamma|}
$$

1. **Con la antena helicoidal de `915 MHz` soldada ($Z_L \approx 50\text{ }\Omega$):**
   $\Gamma \approx \frac{50 - 50}{50 + 50} = 0$ y $\text{VSWR} \approx 1.0 - 1.5$. Casi el `100 %` de los `100 mW` se irradia al espacio en forma de ondas electromagnéticas.
2. **Sin antena soldada (circuito abierto, $Z_L \to \infty$):**
   $\Gamma = \lim_{Z_L \to \infty} \frac{Z_L - 50}{Z_L + 50} = \mathbf{+1}$ y $\text{VSWR} \to \infty$. **El `100 %` de la onda de RF rebota en fase hacia adentro del chip**, sumándose constructivamente con la onda saliente y formando una **onda estacionaria con el DOBLE de voltaje pico ($V_{\max} = 2\,V^+$)** directamente sobre el diminuto transistor MOSFET de salida de RF del `SX1276`, perforando su óxido de compuerta y quemando permanentemente la etapa transmisora (además de recordar que `VDD` del `SX1276` es **estrictamente `3.3 V`, máximo absoluto `3.7 V`** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)).

---

[&larr; Capítulo 3: Disección del Código](./Capitulo_03_Diseccion_Completa_del_Codigo.md) · [Volver al Índice Maestro](./README.md) · [Capítulo 5: Esquemáticos IEEE y Montaje &rarr;](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md)
