# Capítulo 4 — Electrónica Profunda: Electroquímica, Potencia Conmutada (`Boost` vs `LDO`), Física `I²C`, `MOSFET BSS138`, `ADC SAR` + *Oversampling* y Radio `LoRa 915 MHz`

[&larr; Capítulo 3: Disección del Código](./Capitulo_03_Diseccion_Completa_del_Codigo.md) · [Volver al Índice Maestro](./README.md) · [Capítulo 5: Esquemáticos IEEE y Montaje &rarr;](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md)

---

> **Propósito formativo de este capítulo:** Un nodo autónomo de comunicaciones de emergencia y telemetría rural solo es tan confiable como la física analógica que sostiene sus voltajes, sus flancos de reloj y sus ondas electromagnéticas. En este capítulo analizaremos desde primeros principios —con nivel de libro de texto universitario de Electrónica de Potencia, Microelectrónica CMOS y Líneas de Transmisión— cada subsistema físico del hardware **Semilla (Fase I · v3.3)**, conectando cada ecuación directamente con el comportamiento medible en laboratorio y con las rutinas reales del firmware auditado (`Semilla_v2_ESPNOW/` y `Semilla_Sensor_Nano/`).

---

## 4.1 Electroquímica, Modelo Equivalente de Thévenin y Protección `BMS 1S` de la Celda `Li-Po 4000 mAh`

En los nodos Semilla reutilizamos celdas planas tipo *pouch* de polímero de iones de litio (**`Li-Po 1S`**) de **$Q_{\text{nom}} = 4000\text{ mAh}$** recuperadas de tabletas electrónicas. Aprovechar baterías de segunda vida reduce drásticamente el costo del nodo y evita desechos electrónicos en Guatemala, pero exige comprender con rigor su electroquímica interna, su caída dinámica de tensión bajo ráfagas de radiofrecuencia y la electrónica a nivel transistor de su tarjeta protectora **`BMS 1S`** (*Battery Management System* de 1 celda en serie).

### 4.1.1 Intuición Física y Reacciones Electroquímicas de Intercalación ($\text{Li}^+$)

A diferencia de una batería automotriz de plomo-ácido —donde los electrodos se disuelven químicamente formando sulfato de plomo—, una celda de iones de litio funciona como una **"mecedora iónica" (*rocking-chair battery*)**: los iones $\text{Li}^+$ viajan de ida y vuelta a través de un electrolito polimérico orgánico (`LiPF6` en matriz gelificada) e ingresan en los espacios cristalinos interplanares de dos redes huésped sin destruirlas (**intercalación**):

1. **Ánodo (electrodo negativo):** Capas hexagonales de grafito ($\text{C}_6$).
2. **Cátodo (electrodo positivo):** Óxido metálico laminar de litio-cobalto ($\text{LiCoO}_2$, o variantes $\text{NMC}$).
3. **Separador microporoso:** Membrana polimérica que deja pasar iones $\text{Li}^+$, pero bloquea estrictamente electrones ($e^-$), obligándolos a salir por los cables externos para realizar trabajo eléctrico en el nodo.

Las semirreacciones reversibles (leídas de izquierda a derecha durante la **descarga** hacia el nodo, y de derecha a izquierda durante la **carga** por USB-C) son:

$$
\text{Ánodo (oxidación en descarga):} \qquad \text{Li}_x\text{C}_6 \;\underset{\text{carga}}{\overset{\text{descarga}}{\rightleftharpoons}}\; \text{C}_6 + x\,\text{Li}^+ + x\,e^-
$$

$$
\text{Cátodo (reducción en descarga):} \qquad \text{Li}_{1-x}\text{CoO}_2 + x\,\text{Li}^+ + x\,e^- \;\underset{\text{carga}}{\overset{\text{descarga}}{\rightleftharpoons}}\; \text{LiCoO}_2
$$

El potencial de circuito abierto (**`OCV`**, *Open-Circuit Voltage*, denotado $V_{OC}$) nace de la diferencia de potencial electroquímico de Gibbs ($\Delta G = -n F V_{OC}$) entre el litio intercalado en grafito y en el óxido de cobalto en función de la fracción molar $x \in [0, 1]$, que define el **Estado de Carga (`SoC`, *State of Charge*)**:

| Estado de Carga (`SoC`) | Voltaje en Reposo ($V_{OC}$) | Estado Cristalino / Riesgo Electroquímico Crítico |
|---|---|---|
| **100 % (Plena carga)** | `4.20 V` | Máxima intercalación segura en el grafito ($\text{LiC}_6$). Superar **`4.25 V – 4.28 V`** satura el grafito, deposita **litio metálico** (*lithium plating*), oxida el electrolito generando gases ($\text{CO}_2$, $\text{C}_2\text{H}_4$, hinchazón del *pouch*) y puede desencadenar **fuga térmica (*thermal runaway*)**. |
| **80 % – 50 % (Meseta alta)** | `3.98 V` &rarr; `3.74 V` | Región termodinámica estable de dos fases coexistentes en el grafito; pendiente suave. |
| **50 % (Nominal)** | `3.70 V` | Valor promedio histórico que da nombre comercial a la celda ("`3.7 V`"). Capacidad total $Q = 4.0\text{ Ah} = 14\,400\text{ C}$; energía nominal $E_{\text{nom}} = 3.70\text{ V} \times 4.0\text{ Ah} = \mathbf{14.80\text{ Wh}} = 53\,280\text{ J}$. |
| **30 % – 10 % (Rodilla)** | `3.60 V` &rarr; `3.40 V` | Escasez de sitios vacantes en el cátodo; la pendiente $\frac{dV_{OC}}{d(\text{SoC})}$ cae abruptamente y la impedancia de transferencia de carga crece. |
| **0 % (Corte operativo)** | `3.00 V` | Fin de descarga útil recomendada en Semilla (`VBAT_MIN_MV = 3200` como alerta preventiva en `config.h`). |
| **Zona prohibida (`< 2.50 V`)** | `< 2.50 V` | El colector anódico de lámina de **cobre ($\text{Cu}$)** se oxida a iones $\text{Cu}^{2+}$ que migran al electrolito; al recargar después, precipitan como **dendritas metálicas de cobre** que perforan el separador y cortocircuitan internamente la celda. |

### 4.1.2 Modelo Eléctrico Equivalente de Thévenin y Caída Dinámica (*Voltage Sag*)

Un error frecuente en estudiantes que miden una batería con multímetro en vacío es creer que si marca `3.30 V`, el circuito dispone de `3.30 V` todo el tiempo. En realidad, toda celda electroquímica real obedece un **modelo equivalente de Thévenin de primer orden**: una fuente ideal dependiente del estado de carga $V_{OC}(\text{SoC})$ en serie con una resistencia óhmica instantánea $R_\Omega$ (electrolito, lengüetas de aluminio/níquel y pistas) y una red de polarización dinámica $R_{\text{ct}} \parallel C_{\text{dl}}$ (resistencia de transferencia de carga faradaica en paralelo con la capacitancia de doble capa de Helmholtz):

$$
V_{\text{term}}(t) = V_{OC}(\text{SoC}) - I_{\text{bat}}(t)\cdot R_\Omega - v_{\text{pol}}(t)
$$

Para ráfagas rápidas de transmisión de radiofrecuencia de pocos milisegundos —o reuniendo la resistencia interna efectiva de corriente directa $R_{\text{int}} = R_\Omega + R_{\text{ct}}$ junto con la resistencia serie del propio circuito protector $R_{\text{BMS}}$—, la ecuación fundamental de tensión en terminales bajo carga es:

$$
V_{\text{term}} = V_{OC}(\text{SoC}) - I_{\text{bat}} \cdot \left(R_{\text{int}} + R_{\text{BMS}}\right)
$$

Donde:
- $V_{\text{term}}$: tensión real entregada en los cables `P+ / P-` hacia el convertidor `IP5310` ($\text{V}$).
- $V_{OC}(\text{SoC})$: fuerza electromotriz electroquímica en circuito abierto ($\text{V}$).
- $I_{\text{bat}}$: corriente instantánea extraída de la celda ($\text{A}$).
- $R_{\text{int}}$: resistencia interna de la celda `Li-Po 4000 mAh` ($\Omega$). En una celda nueva vale `40–60 mΩ`, pero en **celdas reutilizadas de tableta** oscila típicamente entre **`80 mΩ` y `150 mΩ`** (y se **duplica** en madrugadas frías de `5 °C` en el altiplano de Totonicapán o San Marcos debido a la menor movilidad iónica de Arrhenius en el polímero).
- $R_{\text{BMS}}$: resistencia de encendido de los dos MOSFETs en serie del `BMS 1S` ($\approx 2 \times 22\text{ m}\Omega = \mathbf{44\text{ m}\Omega}$).

#### Ejemplo Numérico Resuelto — Ráfaga Wi-Fi `802.11b` (`+19.5 dBm`) + `LoRa` en Campo

Supongamos un nodo Semilla operando al final de la madrugada con batería baja ($V_{OC} = 3.25\text{ V}$, $\text{SoC} \approx 8\text{ \%}$), celda reciclada con $R_{\text{int}} = 120\text{ m}\Omega$ y $R_{\text{BMS}} = 44\text{ m}\Omega$ ($R_{\text{pack}} = 0.164\text{ }\Omega$).

1. **En recepción normal (`149 mA` en `+5.0 V`, $\eta = 0.90$):**
   La corriente extraída de la batería es $I_{\text{bat(rep)}} \approx \frac{5.00\text{ V} \times 0.149\text{ A}}{3.20\text{ V} \times 0.90} = 0.259\text{ A}$. La caída interna es apenas $\Delta V = 0.259 \times 0.164 = \mathbf{42.5\text{ mV}}$ ($V_{\text{term}} \approx 3.21\text{ V}$).
2. **Durante una ráfaga simultánea de transmisión RF:**
   El `ESP32-S3` transmite una trama `ESP-NOW` a `WIFI_POWER_19_5dBm` (`340 mA` según hoja de datos `ESP32-S3-WROOM-1` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)) mientras el `Arduino Nano` y sensores consumen `42 mA` y el `SX1276` transmite por `PA_BOOST` (`120 mA` [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), sumando $I_{\text{5V(pico)}} = 0.502\text{ A}$ (`2.51 W` de salida). Con $\eta = 0.89$ a baja tensión, el `IP5310` exige a la celda un escalón brusco de:

$$
I_{\text{bat(pico)}} \approx \frac{2.51\text{ W}}{3.10\text{ V} \times 0.89} = \mathbf{0.910\text{ A}}
$$

3. **Caída instantánea de tensión (*Voltage Sag*):**

$$
\Delta V_{\text{sag}} = I_{\text{bat(pico)}} \cdot R_{\text{pack}} = 0.910\text{ A} \times 0.164\text{ }\Omega = \mathbf{0.149\text{ V}\text{ (149 mV)}}
$$

   En frío andino (`5 °C`), donde $R_{\text{int}}$ sube a `260 mΩ` ($R_{\text{pack}} = 0.304\text{ }\Omega$), el *voltage sag* alcanza **$\Delta V_{\text{sag}} = 0.277\text{ V}$**, hundiendo momentáneamente $V_{\text{term}}$ por debajo de `2.97 V`. Si el nodo reinicia durante esa ráfaga y tú mides la batería desconectada 10 segundos después con el multímetro, leerás `3.25 V` y pensarás erróneamente que "tenía batería". Este fenómeno físico explica por qué Semilla coloca capacitores de reserva (`C1 = 100 µF`) y reporta telemetría preventiva antes del corte abrupto.

### 4.1.3 Física de las Etapas del Algoritmo de Carga `CC / CV` (*Constant Current / Constant Voltage*)

¿Por qué no se puede cargar una celda `Li-Po` conectándola simplemente a una fuente fija de `4.20 V`? Porque si $V_{OC} = 3.10\text{ V}$ y aplicas `4.20 V` directos sobre $R_{\text{int}} = 0.12\text{ }\Omega$, circularían $I = \frac{4.20 - 3.10}{0.12} = \mathbf{9.17\text{ A}}$, hirviendo el electrolito. Inversamente, si solo aplicaras corriente constante de `2.0 A` hasta que $V_{OC}$ llegara a `4.20 V`, el voltaje en terminales alcanzaría $V_{\text{term}} = 4.20 + 2.0 \times 0.12 = \mathbf{4.44\text{ V}}$, destruyendo el cátodo por sobretensión.

Por ello, el cargador síncrono integrado dentro del **`Injoinic IP5310`** [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) ejecuta estrictamente tres etapas físicas:

1. **Pre-carga o *Trickle Charge* ($V_{\text{bat}} < 3.0\text{ V}$):** Si la celda viene muy descargada, inyecta una corriente reducida (`~100–200 mA`) para regenerar suavemente la capa pasivante `SEI` (*Solid Electrolyte Interphase*) del ánodo antes de aplicar alta potencia.
2. **Etapa `CC` (*Constant Current*, $3.0\text{ V} \le V_{\text{term}} < 4.20\text{ V}$):** El regulador inyecta corriente constante controlada (ajustada dinámicamente según la capacidad del puerto USB-C hasta `2.0–3.0 A`, es decir, $\approx 0.5\text{C}$ para `4000 mAh`). Durante esta fase $V_{\text{term}}$ sube hasta tocar `4.20 V`; sin embargo, en ese preciso instante $V_{OC} = 4.20\text{ V} - I_{\text{CC}} R_{\text{int}} \approx 3.96\text{ V}$, por lo que la celda apenas lleva **`~75 % – 80 %`** de su carga química real.
3. **Etapa `CV` (*Constant Voltage*, $V_{\text{term}} = 4.20\text{ V} \pm 0.5\text{ \%}$ fijo) y Terminación `C/10–C/20`:** El `IP5310` clava exactamente `4.20 V` en los terminales. Conforme los últimos iones $\text{Li}^+$ se difunden hacia el interior de los granos de grafito y $V_{OC}(t) \to 4.20\text{ V}$, la corriente decae exponencialmente por sí sola:

$$
I_{\text{chg}}(t) = \frac{4.20\text{ V} - V_{OC}(t)}{R_{\text{int}}}
$$

   Cuando $I_{\text{chg}}(t)$ desciende por debajo del umbral de terminación ($I_{\text{term}} \approx 150\text{–}200\text{ mA}$, equivalente a $\approx C/20$), el cargador **corta por completo la corriente** (las baterías de litio jamás admiten "carga de flotación" continua).

### 4.1.4 Análisis a Nivel Transistor de la Tarjeta `BMS 1S` (`DW01A` + MOSFETs *Back-to-Back* `FS8205A`)

La angosta plaquita verde soldada a las lengüetas `B+` y `B-` de la celda (bajo cinta aislante amarilla de poliimida Kapton) es la última línea de defensa física independiente del resto del nodo. Contiene un circuito integrado supervisor **`DW01A`** (`SOT-23-6`) y un encapsulado **`FS8205A`** (`TSSOP-8`) que alberga **dos MOSFETs Canal-N de enriquecimiento idénticos conectados *Back-to-Back* (drenador común)** en el cable negativo (`B-` de la celda hacia `P-` de salida):

```text
   B+ (Celda Li-Po) o---------------------------------------------------o P+ (Hacia IP5310 B+)
                            |                  +----------+
                          [R_vdd 100 Ω]        |  DW01A   |
                            +----------------->| VCC   OD |---+
                           === C_vdd (100 nF)  |          |   |    [FS8205A: Doble N-MOSFET]
                            |       +----------| GND   OC |---|-------------+
                            |       |          |       CS |---|----+        |
                            |       |          +----------+   |    |        |
                            |       |             +-----------+    |        |
                            |       |             |                |   [R_cs 1 kΩ]
                            |       |           Gate1            Gate2      |
   B- (Celda Li-Po) o-------+-------+----o   S1 [M_OD] D1 ==== D2 [M_OC] S2 o----+---o P- (GND Nodo)
                                         |    +---|>|---+      +--|<|----+  |
                                         +----+ (Body 1)        (Body 2) +--+
```

**¿Por qué la física del silicio obliga a usar DOS transistores MOSFET con drenadores unidos (`D1 = D2`) y surtidores hacia afuera (`S1 = B-`, `S2 = P-`)?**
Todo MOSFET de potencia vertical contiene una unión PN inherente entre su sustrato P (unido internamente al Surtidor `S`) y su región de Drenador N (`D`), formando un **diodo parásito de sustrato (*body diode*)** capaz de conducir varios amperios:
- En **`M_OD` (*Over-Discharge MOSFET*)**, el diodo de sustrato `Body 1` apunta de `B-` hacia `D1` (sentido de **carga**).
- En **`M_OC` (*Over-Charge MOSFET*)**, el diodo de sustrato `Body 2` apunta de `P-` hacia `D2` (sentido de **descarga**).

Analicemos los **4 estados electrónicos** gobernados por el `DW01A`:

1. **Operación Normal ($2.50\text{ V} < V_{\text{bat}} < 4.28\text{ V}$, $|I| < 3.4\text{ A}$):** El `DW01A` pone `OD = HIGH` ($\approx V_{\text{bat}}$) y `OC = HIGH`. Ambos canales N conducen óhmicamente en ambos sentidos (sin caída de `0.7 V` de diodo), presentando apenas $R_{\text{BMS}} = R_{DS(\text{on}),1} + R_{DS(\text{on}),2} \approx 22\text{ m}\Omega + 22\text{ m}\Omega = \mathbf{44\text{ m}\Omega}$.
2. **Corte por Sobredescarga ($V_{\text{bat}} < 2.40\text{–}2.50\text{ V}$):** El `DW01A` baja el pin **`OD = 0 V`** (apagando `M_OD`), pero mantiene `OC = HIGH`. Si el nodo intenta seguir extrayendo corriente, `M_OD` está abierto y su diodo `Body 1` queda **polarizado en inversa**, desconectando el nodo a `0 mA`. Sin embargo, en cuanto conectas un cargador USB-C, la corriente de carga entra libremente a través de `Body 1` en directa y `M_OC` encendido; apenas $V_{\text{bat}}$ supera el umbral de histéresis (`~3.0 V`), `DW01A` vuelve a encender `OD = HIGH` eliminando el calentamiento del diodo.
3. **Corte por Sobrecarga ($V_{\text{bat}} > 4.28\text{–}4.30\text{ V}$):** Si un cargador externo fallara, el `DW01A` baja **`OC = 0 V`** (apagando `M_OC`) mientras mantiene `OD = HIGH`. El diodo `Body 2` queda **en inversa contra el cargador**, bloqueando la entrada de más carga, ¡pero permite que el nodo descargue la batería a través de `Body 2` en directa para bajarla a zona segura!
4. **Corte Ultrarrápido por Sobrecorriente / Cortocircuito (`Pin CS`):** El `DW01A` no necesita un resistor *shunt* externo que desperdicie energía; utiliza los propios `44 mΩ` del `FS8205A` como sensor de corriente midiendo el voltaje del terminal `P-` a través de `R_cs (1 kΩ)` en su pin `CS`. Si un cable pelado cortocircuita `+5V0` o `VBAT+` y la caída en el `FS8205A` supera el comparador interno $V_{\text{OCP}} \approx 150\text{ mV}$ ($I_{\text{corte}} = \frac{0.150\text{ V}}{0.044\text{ }\Omega} \approx \mathbf{3.4\text{ A}}$), el `DW01A` apaga `OD = 0 V` en milisegundos, salvando la celda y el cableado de incendiarse.

---

## 4.2 Electrónica de Potencia Conmutada Profunda: El Convertidor *Boost* Síncrono `Injoinic IP5310` (`TI SLVA372D` + Datasheet `IP5310`)

El corazón energético del nodo Semilla es el SoC **`Injoinic IP5310`** (`U1` en el Esquemático IEEE Hoja 1) [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Su misión es tomar el voltaje variable y descendente de la celda `Li-Po` ($V_{\text{in}} \in [3.10\text{ V}, 4.20\text{ V}]$) y elevarlo con alta eficiencia a un riel regulado de **$V_{\text{out}} = 5.00\text{ V}$** capaz de entregar hasta `3.1 A`. Deduzcamos su operación completa aplicando las ecuaciones clásicas de diseño de etapas *Boost* de **`Texas Instruments SLVA372D`** (Brigitte Hauke) [[28]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

### 4.2.1 Ley de Faraday-Lenz, Análisis `CCM` en Dos Fases y Balance Voltio-Segundo con Eficiencia $\eta$

Un inductor de inductancia $L$ almacena energía cinética-magnética en el núcleo de ferrita ($E_L = \frac{1}{2} L i_L^2$) gobernado por la **Ley de Inducción de Faraday-Lenz**:

$$
v_L(t) = L \frac{di_L(t)}{dt} \quad \Longleftrightarrow \quad \frac{di_L(t)}{dt} = \frac{v_L(t)}{L}
$$

Físicamente, esto significa que **la corriente $i_L(t)$ en una bobina es una variable de estado continua** (cambiarla en `dt = 0` requeriría voltaje infinito). Si establecemos una corriente hacia la derecha en el inductor **`L1` (`1R0` = $1.0\text{ }\mu\text{H}$)** y bruscamente abrimos su camino a tierra, el flujo magnético colapsa e invierte instantáneamente la polaridad de $v_L(t)$, sumándose como una "bomba de Ariete electromagnética" encima del voltaje de la batería para empujar corriente hacia un riel de mayor potencial (`+5.0 V`).

El `IP5310` conmuta a una frecuencia fija de **$f_s = 500\text{ kHz}$** (período de conmutación $T = \frac{1}{f_s} = \mathbf{2.00\text{ }\mu\text{s}}$) mediante dos transistores MOSFET internos complementarios: **`Q_LS`** (*Low-Side Switch*, del nodo `SW` a `PGND`) y **`Q_HS`** (*High-Side Synchronous Rectifier*, del nodo `SW` a `VOUT`). En **Modo de Conducción Continua (`CCM`, *Continuous Conduction Mode*)** —donde $i_L(t) > 0$ durante todo el período— cada ciclo de `2.00 µs` se divide en dos subintervalos con ciclo de trabajo $D \in (0, 1)$:

1. **Fase 1 — Magnetización del Inductor ($0 < t \le D T$, `Q_LS = ON`, `Q_HS = OFF`):**
   - El nodo `SW` queda aterrizado a `PGND` (`0 V`). El inductor queda conectado directamente a la entrada: $v_L(t) = +V_{\text{in}}$ (despreciando momentáneamente pérdidas resistivas).
   - Mientras tanto, `Q_HS` está abierto y el capacitor de salida $C_{\text{out}}$ sostiene él solo la corriente de carga $I_{\text{out}}$.
   - La corriente en el inductor sube linealmente durante $\Delta t_1 = D T$ con un incremento pico a pico $\Delta I_L$:

$$
\Delta I_{L(+)} = \frac{V_{\text{in}}}{L} \cdot (D T) = \frac{V_{\text{in}} \cdot D}{f_s \cdot L}
$$

2. **Fase 2 — Transferencia Síncrona hacia `+5V0` ($D T < t \le T$, `Q_LS = OFF` -> *dead-time* -> `Q_HS = ON`):**
   - Tras un brevísimo tiempo muerto (*dead-time* de pocos nanosegundos para impedir conducción cruzada *shoot-through* entre `VOUT` y `PGND`), se cierra `Q_HS`.
   - El terminal derecho del inductor queda forzado a $V_{\text{out}} = 5.00\text{ V}$, por lo que la tensión sobre la bobina es negativa ($V_{\text{in}} < V_{\text{out}}$): $v_L(t) = V_{\text{in}} - V_{\text{out}} < 0$.
   - Durante $\Delta t_2 = (1 - D)T$, el inductor y la batería en serie recargan $C_{\text{out}}$ y alimentan la carga mientras $i_L(t)$ decrece linealmente:

$$
\Delta I_{L(-)} = \frac{V_{\text{in}} - V_{\text{out}}}{L} \cdot (1 - D)T
$$

#### Balance Voltio-Segundo e Inclusión de la Eficiencia Real $\eta$ (`TI SLVA372D`)

En régimen periódico estacionario, la corriente al finalizar el ciclo debe regresar exactamente al mismo valor con que inició ($i_L(T) = i_L(0) \implies \Delta I_{L(+)} + \Delta I_{L(-)} = 0$), lo que equivale al **Principio de Balance Voltio-Segundo** sobre el inductor:

$$
\int_0^T v_L(t)\,dt = V_{\text{in}}(D T) + (V_{\text{in}} - V_{\text{out}})(1 - D)T = 0 \implies \frac{V_{\text{out}}}{V_{\text{in}}} = \frac{1}{1 - D_{\text{ideal}}}
$$

Sin embargo, en un convertidor físico real existen caídas óhmicas en la resistencia serie del devanado del inductor (`DCR`), en $R_{DS(\text{on})}$ de los MOSFETs y pérdidas dinámicas de conmutación, sintetizadas en la **eficiencia global de conversión $\eta = \frac{P_{\text{out}}}{P_{\text{in}}} \in (0, 1)$**. Para compensar la energía disipada en calor y seguir entregando exactamente $V_{\text{out}} = 5.00\text{ V}$, el controlador PWM interno del `IP5310` debe mantener cerrado `Q_LS` una fracción ligeramente mayor del ciclo. Tal como establece **`TI SLVA372D` (Ecuación 1)** [[28]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), el ciclo de trabajo real de diseño es:

$$
D = 1 - \frac{V_{\text{in}} \cdot \eta}{V_{\text{out}}}
$$

Observa el sentido físico de esta expresión: si $\eta = 1$ (convertidor sin pérdidas), recuperamos $D = 1 - V_{\text{in}}/V_{\text{out}}$; conforme $\eta < 1$ disminuye o $V_{\text{in}}$ cae al descargarse la batería, **$D$ aumenta**, alcanzando el peor esfuerzo magnético y térmico cuando la batería está en su tensión mínima $V_{\text{in(min)}}$.

### 4.2.2 Cálculos Completos de Ingeniería de la Etapa de Potencia del `IP5310` ($f_s = 500\text{ kHz}$, $L = 1.0\text{ }\mu\text{H}$)

Apliquemos las ecuaciones de **`TI SLVA372D`** [[28]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) y la hoja de datos del **`Injoinic IP5310`** [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) con los parámetros reales del módulo morado de Semilla:
- Frecuencia de conmutación: $f_s = 500\text{ kHz} = 5.0 \times 10^5\text{ Hz}$ ($T = 2.0\text{ }\mu\text{s}$).
- Inductor blindado SMD (`1R0`): $L = 1.0\text{ }\mu\text{H} = 1.0 \times 10^{-6}\text{ H}$, $\text{DCR} \approx 22\text{ m}\Omega$, $I_{\text{sat}} \ge 5.0\text{ A}$.
- Voltaje regulado de salida: $V_{\text{out}} = 5.00\text{ V}$.
- Capacitancia efectiva de filtrado de alta frecuencia en `+5V0`: $C_{\text{out(HF)}} = 22\text{ }\mu\text{F}$ (`MLCC` cerámico onboard del módulo `IP5310`, $\text{ESR}_{\text{eq}} \approx 10\text{ m}\Omega$ incluyendo trazas) respaldado por nuestro par externo `C1 = 100 µF` + `C2 = 100 nF`.

Evaluemos el convertidor en **condición nominal ($V_{\text{in}} = 3.70\text{ V}$, $\eta = 0.92$)** y en **peor caso de batería agotada ($V_{\text{in(min)}} = 3.10\text{ V}$, $\eta = 0.90$)**, tanto para la carga promedio continua del nodo Semilla ($I_{\text{out(prom)}} = 0.149\text{ A}$) como para una ráfaga pico simultánea de RF ($I_{\text{out(pico)}} = 0.514\text{ A}$) y el régimen nominal `CCM` de potencia del módulo ($I_{\text{out(CCM)}} = 1.50\text{ A}$):

#### 1. Ciclo de Trabajo Real ($D$)

- **A tensión nominal ($V_{\text{in}} = 3.70\text{ V}$, $\eta = 0.92$):**

$$
D_{\text{nom}} = 1 - \frac{3.70\text{ V} \times 0.92}{5.00\text{ V}} = 1 - 0.6808 = \mathbf{0.3192\text{ (31.92 \%)}}
$$

  *(`Q_LS` cierra `0.638 µs` y `Q_HS` conduce `1.362 µs` en cada período de `2.00 µs`).*

- **En peor caso de batería baja ($V_{\text{in(min)}} = 3.10\text{ V}$, $\eta = 0.90$):**

$$
D_{\max} = 1 - \frac{3.10\text{ V} \times 0.90}{5.00\text{ V}} = 1 - 0.5580 = \mathbf{0.4420\text{ (44.20 \%)}}
$$

#### 2. Corriente Media de Entrada desde la Batería ($I_{\text{in}}$)

Por balance de potencia $V_{\text{in}} I_{\text{in}} \eta = V_{\text{out}} I_{\text{out}}$:

$$
I_{\text{in}} = \frac{V_{\text{out}} \cdot I_{\text{out}}}{V_{\text{in}} \cdot \eta} = \frac{I_{\text{out}}}{1 - D}
$$

- **En consumo promedio de Semilla ($I_{\text{out}} = 0.149\text{ A}$):**
  - A $3.70\text{ V}$: $I_{\text{in(nom)}} = \frac{5.00 \times 0.149}{3.70 \times 0.92} = \mathbf{0.2189\text{ A}\text{ (218.9 mA)}}$.
  - En peor caso $3.10\text{ V}$: $I_{\text{in(wc)}} = \frac{5.00 \times 0.149}{3.10 \times 0.90} = \mathbf{0.2670\text{ A}\text{ (267.0 mA)}}$.
- **En ráfaga simultánea RF (`ESP32-S3` Wi-Fi TX `340 mA` + `SX1276` TX `120 mA` + `Nano`/sensores `54 mA` = $I_{\text{out}} = 0.514\text{ A}$):**
  - En peor caso $3.10\text{ V}$: $I_{\text{in(pico,wc)}} = \frac{5.00 \times 0.514}{3.10 \times 0.90} = \mathbf{0.9211\text{ A}\text{ (921.1 mA)}}$.
- **En régimen pleno `CCM` de alta carga ($I_{\text{out}} = 1.50\text{ A}$, ej. alimentando periféricos USB adicionales):**
  - A $3.70\text{ V}$: $I_{\text{in(1.5A,nom)}} = \frac{7.50}{3.404} = \mathbf{2.203\text{ A}}$; en peor caso $3.10\text{ V}$: $I_{\text{in(1.5A,wc)}} = \frac{7.50}{2.790} = \mathbf{2.688\text{ A}}$.

#### 3. Rizado de Corriente Pico a Pico en el Inductor ($\Delta I_L$, `TI SLVA372D` Ec. 2)

$$
\Delta I_L = \frac{V_{\text{in}} \cdot D}{f_s \cdot L}
$$

- **A tensión nominal ($V_{\text{in}} = 3.70\text{ V}$, $D_{\text{nom}} = 0.3192$):**

$$
\Delta I_{L(\text{nom})} = \frac{3.70\text{ V} \times 0.3192}{500\,000\text{ Hz} \times 1.0 \times 10^{-6}\text{ H}} = \frac{1.18104\text{ V}}{0.50\text{ }\Omega} = \mathbf{2.362\text{ A}_{\text{pp}}}
$$

- **En peor caso ($V_{\text{in(min)}} = 3.10\text{ V}$, $D_{\max} = 0.4420$):**

$$
\Delta I_{L(\max)} = \frac{3.10\text{ V} \times 0.4420}{500\,000\text{ Hz} \times 1.0 \times 10^{-6}\text{ H}} = \frac{1.3702\text{ V}}{0.50\text{ }\Omega} = \mathbf{2.740\text{ A}_{\text{pp}}}
$$

#### 4. Corriente Pico en el Interruptor MOSFET e Inductor ($I_{\text{SW(peak)}}$, `TI SLVA372D` Ec. 5) y Frontera `CCM / PFM`

En modo `CCM` ($I_{\text{in}} > \frac{\Delta I_L}{2}$), la corriente máxima instantánea que deben soportar sin saturarse tanto el núcleo magnético de `L1` como el canal del MOSFET inferior `Q_LS` es:

$$
I_{\text{SW(peak)}} = I_{\text{in}} + \frac{\Delta I_L}{2}
$$

- **Observación magistral de Electrónica de Potencia:** Nota que $\frac{\Delta I_{L(\max)}}{2} = 1.370\text{ A}$. ¿Por qué Injoinic especificó $L = 1.0\text{ }\mu\text{H}$? Porque el `IP5310` está dimensionado para cargas de hasta `2.1 A – 3.1 A`: a $I_{\text{out}} = 1.50\text{ A}$ ($V_{\text{in}} = 3.10\text{ V}$), $I_{\text{in}} = 2.688\text{ A} > 1.370\text{ A}$ (**`CCM` estricto**) e $I_{\text{SW(peak)}} = 2.688 + 1.370 = \mathbf{4.058\text{ A}}$ (y a `2.1 A` de salida alcanza `5.13 A`, razón por la cual nunca debes sustituir el inductor cuadrado `1R0` por una bobina axial pequeña tipo resistor de `300 mA`, ¡cuyo núcleo de ferrita se saturaría convirtiéndose en un alambre en cortocircuito!).
- En el régimen ligero del nodo Semilla ($I_{\text{in}} = 0.219\text{–}0.921\text{ A} < \frac{\Delta I_L}{2}$), la cota superior envolvente de `CCM` nunca supera $0.921 + 1.370 = \mathbf{2.291\text{ A}}$ en ráfagas RF (`1.64 A` en reposo), y el controlador interno del `IP5310` transiciona suavemente a modulación **`PFM / DCM`** (cortando `Q_HS` al cruce por cero para impedir corriente inversa desde `+5V0` hacia la batería), manteniendo alta eficiencia sin estresar magnéticamente a `L1`.

#### 5. Rizado de Voltaje de Salida ($\Delta V_{\text{out}}$)

A diferencia de un convertidor reductor (*Buck*) —donde la corriente del inductor fluye de forma continua hacia la salida—, en un convertidor **Boost** la corriente hacia el nodo de salida es **pulsante** (cero durante $DT$, y un trapecio de altura $I_{L}$ durante $(1-D)T$). Por tanto, el rizado pico a pico sobre el riel `+5V0` suma la descarga capacitiva durante $DT$ más el salto instantáneo sobre la resistencia serie equivalente (`ESR`) de los capacitores de salida [[28]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
\Delta V_{\text{out}} = \frac{I_{\text{out}} \cdot D}{f_s \cdot C_{\text{out}}} + \Delta I_L \cdot \text{ESR}
$$

Evaluando en el peor caso de ráfaga RF de Semilla ($I_{\text{out}} = 0.514\text{ A}$, $D_{\max} = 0.4420$, $f_s = 500\text{ kHz}$, $C_{\text{out(HF)}} = 22\text{ }\mu\text{F}$, $\text{ESR} = 10\text{ m}\Omega$):

$$
\Delta V_{\text{out(pico)}} = \frac{0.514\text{ A} \times 0.4420}{500\,000\text{ Hz} \times 22 \times 10^{-6}\text{ F}} + (2.740\text{ A} \times 0.010\text{ }\Omega) = 20.65\text{ mV} + 27.40\text{ mV} = \mathbf{48.05\text{ mV}_{\text{pp}}}
$$

*(Y en operación continua promedio de $149\text{ mA}$ a $3.70\text{ V}$: $\Delta V_{\text{out(prom)}} = 4.32\text{ mV} + 23.62\text{ mV} \approx \mathbf{27.9\text{ mV}_{\text{pp}}}$, es decir, en el rango típico de **`30–50 mVpp` a `500 kHz`** que filtraremos en la Sección 4.3).*

| Magnitud de Ingeniería Etapa *Boost* `IP5310` | $V_{\text{in}} = 3.70\text{ V}$ (Nominal, $\eta=0.92$) | $V_{\text{in(min)}} = 3.10\text{ V}$ (Peor Caso, $\eta=0.90$) | Impacto de Diseño en Semilla |
|---|---|---|---|
| Ciclo de trabajo real $D$ | `0.3192` (`31.92 %`) | `0.4420` (`44.20 %`) | `+5.00 V` firmes hasta agotar la celda. |
| Corriente media batería ($I_{\text{out}} = 149\text{ mA}$) | `218.9 mA` | `267.0 mA` | Dimensiona cables `B+/B-` (`22 AWG`). |
| Corriente media batería (ráfaga RF `514 mA`) | `755.0 mA` | `921.1 mA` | Lejos del corte `OCP` (`3.4 A`) del `BMS`. |
| Rizado en inductor $\Delta I_L$ ($L = 1.0\text{ }\mu\text{H}$) | `2.362 App` | `2.740 App` | Exige inductor blindado de ferrita `1R0`. |
| Pico `CCM` referencia ($I_{\text{out}} = 1.50\text{ A}$) | `3.384 A` | `4.058 A` | Justifica $I_{\text{sat}} \ge 4.5\text{–}5.0\text{ A}$ en `L1`. |
| Rizado de salida $\Delta V_{\text{out}}$ (`149..514 mA`) | `~28 mVpp` | `~48 mVpp` | Exige `LDO` posterior para el radio `SX1276`. |

### 4.2.3 Comparación Cuantitativa de Pérdidas: Rectificación Síncrona MOSFET vs Diodo Schottky

¿Por qué el `IP5310` alcanza eficiencias del **`91 % – 93 %`** mientras un módulo elevador económico `MT3608` con diodo externo `SS34` cae al `83 % – 85 %` y se calienta? Comparemos cuantitativamente las pérdidas en el interruptor superior durante la Fase 2 ($(1-D)T$) para una corriente de referencia de $I_{\text{out}} = 1.00\text{ A}$ ($V_{\text{out}} = 5.00\text{ V} \implies P_{\text{out}} = 5.00\text{ W}$, $V_{\text{in}} = 3.70\text{ V}$, $D = 0.319$, $I_{\text{in}} = 1.469\text{ A}$):

1. **Rectificador Asíncrono con Diodo Schottky (`SS34`, $V_F \approx 0.42\text{ V}$, $R_d \approx 45\text{ m}\Omega$):**
   La corriente media que atraviesa el diodo hacia la salida es exactamente $I_{D(\text{avg})} = I_{\text{out}} = 1.00\text{ A}$, y su corriente eficaz es $I_{D(\text{rms})} \approx I_{\text{in}}\sqrt{1-D} = 1.213\text{ A}$:

$$
P_{\text{Schottky}} = V_F \cdot I_{\text{out}} + I_{D(\text{rms})}^2 \cdot R_d = (0.42\text{ V})(1.00\text{ A}) + (1.213\text{ A})^2(0.045\text{ }\Omega) = 0.420\text{ W} + 0.066\text{ W} = \mathbf{0.486\text{ W}\text{ (486 mW)}}
$$

   ¡Casi **medio vatio (`9.7 %` de toda la potencia útil)** se desperdicia exclusivamente en la barrera metal-semiconductor del diodo! Incluso al consumo promedio de Semilla (`149 mA`), el diodo Schottky quemaría continuamente $P_{\text{Schottky}} \approx 0.38\text{ V} \times 0.149\text{ A} = \mathbf{56.6\text{ mW}}$.

2. **Rectificador Síncrono MOSFET Interno del `IP5310` ($R_{DS(\text{on}),\text{HS}} \approx 25\text{ m}\Omega$, $Q_g \approx 6\text{ nC}$):**
   El canal del MOSFET no posee barrera fija $V_F$; se comporta como una resistencia pura gobernada por la Ley de Joule más una pequeña pérdida de carga de compuerta y transición a $f_s = 500\text{ kHz}$:

$$
P_{\text{MOS,HS}} = \underbrace{I_{D(\text{rms})}^2 \cdot R_{DS(\text{on}),\text{HS}}}_{\text{Conducción}} + \underbrace{Q_g V_{\text{drive}} f_s + \frac{1}{2} V_{\text{out}} I_{\text{in}}(t_r + t_f)f_s}_{\text{Compuerta y Conmutación}}
$$

   Para $I_{\text{out}} = 1.00\text{ A}$ (con $t_r + t_f \approx 8\text{ ns}$):

$$
P_{\text{MOS,HS}} = (1.213)^2(0.025) + (6\times 10^{-9})(5.0)(5\times 10^5) + 0.5(5.0)(1.469)(8\times 10^{-9})(5\times 10^5) = 36.8\text{ mW} + 15.0\text{ mW} + 14.7\text{ mW} = \mathbf{66.5\text{ mW}}
$$

   La rectificación síncrona reduce la pérdida del elemento superior en un **factor de `7.3×`** (`66.5 mW` frente a `486 mW`), y a la carga media de Semilla (`149 mA`) la pérdida por conducción en `Q_HS` cae por debajo de **`1.2 mW`**, ganando más de **una hora completa extra de autonomía** por cada ciclo de descarga.

### 4.2.4 Arquitectura *Power-Path* (*Load Sharing*), Umbral de *Auto-Standby* (`~50 mA` / `32 s`) y Ecuación de Autonomía

#### Por qué un `TP4056` sin *Power-Path* daña la batería en un nodo siempre encendido

En prototipos caseros suele conectarse un cargador lineal `TP4056` directamente en paralelo con la celda `Li-Po` y con el convertidor de `5 V`. Si el nodo Semilla está encendido consumiendo $I_{\text{bat}} \approx 220\text{ mA}$ mientras se carga por USB, el `TP4056` mide la suma $I_{\text{TP4056}} = I_{\text{celda}}(t) + 220\text{ mA}$. Como el `TP4056` corta la etapa `CV` únicamente cuando su corriente total cae por debajo de $C/10 = 100\text{ mA}$, **jamás detecta el fin de carga** ($220\text{ mA} > 100\text{ mA}$ siempre): mantiene `4.20 V` forzados indefinidamente sobre la celda llena (*trickle overcharge*), acelerando la deposición de litio metálico y el hinchamiento del polímero.

El **`IP5310`** resuelve esto integrando una matriz **Power-Path (*Load Sharing*)** [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): cuando detecta `5 V` en `J1 (USB-C)`, abre una ruta directa desde `VIN_5V` hacia `VOUT (+5.0 V)` para alimentar al nodo Semilla mientras un **puente síncrono independiente mide exclusivamente la corriente que entra a `B+`** de la celda `BT1`, ejecutando un corte `C/20` exacto y conmutando en microsegundos sin reiniciar el `ESP32-S3` si se desconecta el cable USB-C.

#### Verificación del Umbral de *Light-Load Auto-Standby* (`~50 mA` durante `32 s`)

Según la hoja de datos del `IP5310` [[11]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), si la corriente extraída de `VOUT (+5.0 V)` permanece por debajo de **`I_standby ≈ 45 mA – 50 mA` durante `t_standby ≈ 32 s`**, el SoC apaga el convertidor *Boost* para ahorrar batería en *power banks* comerciales. Sumemos el presupuesto real de corriente reflejada al riel `+5V0` en un nodo Semilla v3.3 activo (teniendo presente que en un regulador lineal `LDO` como `U2 AMS1117-3.3`, la corriente de entrada desde `+5V0` es igual a la corriente de salida en `+3V3` más su corriente quiescente $I_Q \approx 5\text{ mA}$):

| Subsistema Físico del Nodo Semilla v3.3 | Dominio de Tensión | Corriente Media Reflejada en `+5V0` | Pico Transitorio |
|---|---|---|---|
| `U5 ESP32-S3-WROOM-1` (`ESP-NOW` RX continuo + `BLE` + `SoftAP` + `WIFI_PS_MIN_MODEM`) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `+5V0` (`VIN`) | `~95 mA` | `340 mA` (`TX +19.5 dBm`) |
| `U4 Arduino Nano` (`ATmega328P @ 16 MHz`, `5 V`, `ADC` activo + LED power) [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `+5V0` | `~19 mA` | `25 mA` |
| `U6 Semtech SX1276` (`915 MHz` en escucha / espera vía `U2 AMS1117-3.3`) [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `+3V3` &rarr; `+5V0` (1:1) | `~12 mA` | `120 mA` (`PA_BOOST +20 dBm`) |
| `U2 AMS1117-3.3` ($I_Q$) + `U3 TCA9548A` + `Q1/Q2 BSS138` + sensores base | `+3V3` / `+5V0` | `~15 mA – 23 mA` | `29 mA` |
| **Consumo Total Continuo sobre `VOUT` ($I_{\text{out(prom)}}$)** | **`+5.00 V`** | **`141 mA – 149 mA` (`2.98× > 50 mA`)** | **`514 mA`** |

Como $149\text{ mA} \gg 50\text{ mA}$, **el `IP5310` permanece despierto 24/7 sin apagados espurios**. *(Diagnóstico de banco: si pruebas el módulo `IP5310` conectado únicamente al `Arduino Nano` sin el `ESP32-S3`, el consumo será `~19 mA < 50 mA` y verás que a los `32 s` exactos se apaga; esto no es una falla del módulo, sino su temporizador de carga ligera operando según especificación).*

#### Ecuación Completa de Autonomía Energética en `Wh`

Sea $Q_{\text{nom}} = 4.00\text{ Ah}$, $V_{\text{nom}} = 3.70\text{ V}$, $f_{\text{salud}} \in (0, 1]$ el factor de salud útil (*State of Health*, típicamente $f_{\text{salud}} = 0.85$ en celdas recuperadas de tableta) y $\eta_{\text{boost}} = 0.91$ la eficiencia media integrada sobre la curva de descarga:

$$
t_{\text{autonomía}} = \frac{V_{\text{nom}} \cdot Q_{\text{nom}} \cdot f_{\text{salud}} \cdot \eta_{\text{boost}}}{V_{\text{out}} \cdot I_{\text{out(prom)}}} = \frac{3.70\text{ V} \times 4.00\text{ Ah} \times 0.85 \times 0.91}{5.00\text{ V} \times 0.149\text{ A}} = \frac{11.448\text{ Wh}}{0.745\text{ W}} = \mathbf{15.37\text{ horas continuas}}
$$

*(Alcanzando **`16.2 horas`** con $I_{\text{out}} = 141\text{ mA}$, y **`18.1 horas`** con una celda nueva $f_{\text{salud}} = 1.00$).*

---

## 4.3 Regulación Lineal `LDO` (`AMS1117-3.3`) y Física de Impedancia en Frecuencia del Desacoplo (`100 µF` + `100 nF`)

### 4.3.1 Lazo de Retroalimentación Negativa, Voltaje de *Dropout* ($V_{DO}$) y `PSRR` (`~65 dB`)

Si el `ESP32-S3` ya trae en su placa de desarrollo un pequeño regulador de `3.3 V`, ¿por qué el Esquemático IEEE Hoja 1 incorpora un regulador lineal dedicado **`U2 (AMS1117-3.3)`** [[12]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) alimentado desde `+5V0` para sostener al radio `LoRa SX1276`, al multiplexor `TCA9548A` y a los sensores `I²C`? Por dos razones físicas críticas: **presupuesto de corriente sin *brownout*** (evitar sumar los `120 mA` del `SX1276` a las ráfagas de `340 mA` del `ESP32-S3` en un solo regulador miniatura) y **pureza espectral de radiofrecuencia (`PSRR`)**.

Internamente, el **`AMS1117-3.3`** es un sistema clásico de control analógico en lazo cerrado continuo (sin conmutación):
1. **Referencia *Bandgap* de Silicio ($V_{\text{ref}} = 1.250\text{ V}$):** Suma un voltaje base-emisor $V_{BE}$ (coeficiente térmico negativo, $-2\text{ mV/}^\circ\text{C}$) con un voltaje proporcional a la temperatura absoluta $V_{\text{PTAT}} = \frac{kT}{q}\ln N$ (coeficiente positivo), logrando $\frac{\partial V_{\text{ref}}}{\partial T} \approx 0$ entre $-40\text{ }^\circ\text{C}$ y $+125\text{ }^\circ\text{C}$.
2. **Divisor de Muestreo y Amplificador de Error:** Dos resistencias internas ajustadas por láser ($R_a, R_b$) muestrean $V_{\text{fb}} = V_{\text{out}} \frac{R_b}{R_a + R_b}$. Un amplificador operacional de alta ganancia compara $V_{\text{fb}}$ contra $1.250\text{ V}$ y modula continuamente la corriente de base de un **elemento de paso serie cuasi-LDO (`PNP` excitando un transistor de potencia `NPN`)** para forzar:

$$
V_{\text{out}} = V_{\text{ref}}\left(1 + \frac{R_a}{R_b}\right) = \mathbf{3.30\text{ V} \pm 1\text{ \%}}
$$

#### Verificación del Margen de *Dropout* ($V_{DO}$)

Para que ese transistor de paso `NPN` permanezca en su región activa lineal (y no se sature perdiendo la regulación), requiere una caída mínima colector-emisor denominada **Voltaje de *Dropout* ($V_{DO}$)**. Según la hoja de datos de Advanced Monolithic Systems [[12]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), a `800 mA` el `AMS1117` presenta $V_{DO(\text{típ})} = 1.10\text{ V}$ ($1.30\text{ V}$ máximo garantizado en todo el rango térmico; $\approx 1.00\text{ V}$ a `130 mA`). Verifiquemos nuestra condición de operación en Semilla:

$$
\Delta V_{\text{headroom}} = V_{\text{in}} - V_{\text{out}} = 5.00\text{ V} - 3.30\text{ V} = \mathbf{1.70\text{ V}} > V_{DO(\max)} = 1.30\text{ V}
$$

Disponemos de **`+400 mV` a `+600 mV` de margen neto** por encima del *dropout* incluso bajo caídas de cableado. *(Esta misma ecuación demuestra por qué jamás podrías alimentar un `AMS1117-3.3` directamente desde la batería `Li-Po` de `3.7 V` sin pasar primero por el `IP5310`: se requeriría $V_{\text{bat}} \ge 3.30 + 1.10 = 4.40\text{ V}$, imposible para una celda `1S` cuyo máximo es `4.20 V`!).*

#### Rechazo de Rizado de Fuente (`PSRR`) para Proteger los `-137 dBm` del `SX1276`

Un receptor `LoRa` operando a `-137 dBm` sobre $Z_0 = 50\text{ }\Omega$ está detectando en su entrada de antena una tensión eficaz de apenas **$V_{\text{ant}} = \sqrt{10^{-13.7}\times 10^{-3}\text{ W} \times 50\text{ }\Omega} \approx 0.0316\text{ }\mu\text{V}_{\text{rms}}$ (`31.6 nanovoltios`)** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Si conectáramos directamente un riel conmutado con $\Delta V_{\text{in}} = 40\text{ mV}_{\text{pp}}$ al sintetizador `PLL` del radio, modularíamos sus osciladores locales con espurias laterales.

La **Relación de Rechazo de Fuente de Alimentación (`PSRR`)** del `AMS1117-3.3` es de **`~65 dB`** (`60–75 dB` en banda baja [[12]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), complementada en `500 kHz` por el polo pasivo de salida `C3 + C4`):

$$
\text{PSRR}_{[\text{dB}]} = 20 \log_{10}\left(\frac{\Delta V_{\text{in}}}{\Delta V_{\text{out}}}\right) \implies \Delta V_{\text{out}} = \Delta V_{\text{in}} \cdot 10^{-\text{PSRR}/20}
$$

Sustituyendo $\Delta V_{\text{in}} = 40\text{ mV}_{\text{pp}}$ y $\text{PSRR} = 65\text{ dB}$ ($10^{-3.25} = 5.623 \times 10^{-4}$):

$$
\Delta V_{\text{out}} = 40\text{ mV}_{\text{pp}} \times 10^{-65/20} = \mathbf{22.49\text{ }\mu\text{V}_{\text{pp}} < 25\text{ }\mu\text{V}_{\text{pp}}}
$$

#### Cálculo Térmico Completo ($R_{\theta JA}$, Potencia Media y Pico)

En todo regulador lineal, el exceso de tensión multiplicado por la corriente se convierte íntegramente en calor por efecto Joule:

$$
P_D = (V_{\text{in}} - V_{\text{out}}) \cdot I_L + V_{\text{in}} \cdot I_Q
$$

- **En estado continuo (`SX1276` RX `12 mA` + `TCA9548A` y sensores `10 mA` = $I_L = 22\text{ mA}$, $I_Q \approx 5\text{ mA}$):**

$$
P_{D(\text{prom})} = (5.00 - 3.30)(0.022) + (5.00)(0.005) = 0.0374\text{ W} + 0.0250\text{ W} = \mathbf{0.0624\text{ W}\text{ (62.4 mW)}}
$$

- **Durante transmisión `LoRa` a `+20 dBm` ($I_L = 130\text{ mA}$):**

$$
P_{D(\text{pico})} = (1.70\text{ V})(0.130\text{ A}) + 0.025\text{ W} = \mathbf{0.246\text{ W}\text{ (246 mW)}}
$$

Para el encapsulado `SOT-223` soldado sobre cobre estándar ($R_{\theta JA} \approx 90\text{ }^\circ\text{C/W}$ [[12]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), la elevación de temperatura de la unión de silicio es $\Delta T_{J(\text{prom})} = 0.0624 \times 90 = \mathbf{5.6\text{ }^\circ\text{C}}$ en reposo y $\Delta T_{J(\text{pico})} = 0.246 \times 90 = \mathbf{22.1\text{ }^\circ\text{C}}$ en transmisión continua. Incluso bajo el sol de Zacapa o Petén a $T_A = 40\text{ }^\circ\text{C}$, la unión alcanza como máximo $T_J = 62.1\text{ }^\circ\text{C} \ll T_{J(\max)} = 125\text{ }^\circ\text{C}$, operando sin necesidad de disipador externo.

### 4.3.2 Modelo Físico `RLC` Serie de Capacitores Reales, Frecuencia de Autorresonancia ($f_{\text{SRF}}$) e Inductancia de Cableado

En los Esquemáticos IEEE Hojas 1 y 3 verás repetida tres veces la pareja **`100 µF` electrolítico (`C1, C3, C5`) en paralelo con `100 nF` cerámico `MLCC X7R` (`C2, C4, C6`)**. ¿Por qué un capacitor de `0.1 µF` es indispensable al lado de uno `1000 veces` mayor?

Todo capacitor físico posee resistencia serie equivalente (**`ESR`**, pérdidas en placas y electrolito) e inductancia serie equivalente (**`ESL`**, lazo magnético de terminales e interior), formando un **resonador `RLC` serie** cuya impedancia compleja a frecuencia $f$ ($\omega = 2\pi f$) es:

$$
Z(j\omega) = \text{ESR} + j\left(2\pi f \cdot \text{ESL} - \frac{1}{2\pi f C}\right), \qquad |Z(f)| = \sqrt{\text{ESR}^2 + \left(2\pi f \cdot \text{ESL} - \frac{1}{2\pi f C}\right)^2}
$$

La impedancia alcanza su mínimo absoluto $|Z_{\min}| = \text{ESR}$ exactamente cuando la reactancia inductiva cancela la reactancia capacitiva ($2\pi f \cdot \text{ESL} = \frac{1}{2\pi f C}$), definiendo la **Frecuencia de Autorresonancia (`SRF`, *Self-Resonant Frequency*)**:

$$
f_{\text{SRF}} = \frac{1}{2\pi \sqrt{\text{ESL} \cdot C}}
$$

- Para **$f < f_{\text{SRF}}$**, domina $-\frac{1}{2\pi f C}$: el componente actúa como **capacitor**.
- Para **$f > f_{\text{SRF}}$**, domina $+2\pi f \cdot \text{ESL}$: ¡el componente **deja de ser capacitor y se comporta como un inductor** cuya impedancia crece con la frecuencia, volviéndose ciego ante transitorios rápidos!

#### Comparación Numérica Resuelta: Electrolítico `100 µF` vs Cerámico `MLCC X7R 100 nF`

Calculemos $|Z(f)|$ para nuestros dos componentes reales a tres frecuencias representativas del nodo Semilla (**`100 Hz`** fluctuación de carga, **`500 kHz`** conmutación del `IP5310`, y **`20 MHz`** flancos digitales de reloj `FSPI` / `SD_MMC`):
- **`C3` Electrolítico radial de aluminio (`100 µF / 16 V`):** láminas enrolladas en espiral con $C = 100\text{ }\mu\text{F}$, $\text{ESR} = 0.80\text{ }\Omega$, $\text{ESL} = 15\text{ nH} \implies f_{\text{SRF,elec}} = \frac{1}{2\pi\sqrt{15\times 10^{-9}\times 10^{-4}}} = \mathbf{129.9\text{ kHz}}$.
- **`C4` Cerámico multicapa `MLCC X7R` (`100 nF / 50 V`, patillas cortas `< 2 mm`):** placas planas entrelazadas con $C = 100\text{ nF}$, $\text{ESR} = 0.020\text{ }\Omega$, $\text{ESL} = 0.80\text{ nH} \implies f_{\text{SRF,cer}} = \frac{1}{2\pi\sqrt{0.80\times 10^{-9}\times 10^{-7}}} = \mathbf{17.80\text{ MHz}}$.

| Frecuencia $f$ | Fenómeno en Semilla | $|Z(f)|$ Electrolítico `100 µF` ($f_{\text{SRF}} = 130\text{ kHz}$) | $|Z(f)|$ Cerámico `100 nF X7R` ($f_{\text{SRF}} = 17.8\text{ MHz}$) | Quién Sostiene el Riel |
|---|---|---|---|---|
| **`100 Hz`** | Escalón de ráfaga TX de varios ms | **`15.94 Ω`** *(capacitivo)* | `15 915 Ω` (`15.9 kΩ`, abierto) | **`100 µF`** (reserva masiva de carga $Q = C\Delta V$). |
| **`500 kHz`** | Fundamental de conmutación `IP5310` | `0.801 Ω` *(ya inductivo, $f > f_{\text{SRF}}$)* | `3.18 Ω` *(capacitivo puro)* | Acción conjunta (`0.64 Ω` + `MLCC 22 µF` onboard). |
| **`20 MHz`** | Flancos CMOS `ESP32-S3`, `FSPI` y `SD_MMC` | `2.05 Ω` *(inductor puro $X_L = 1.89\text{ }\Omega$!)* | **`0.029 Ω` (`29 mΩ`)** *(en resonancia)* | **`100 nF X7R`** (**`70×` menor impedancia** que el de `100 µF`!). |

#### Por qué un Cable de Protoboard de `10 cm` (`~10 nH/cm`) Destruye el Desacoplo

Un alambre redondo en aire o pista sin plano de tierra cercano presenta una inductancia parásita aproximada de **$\sim 10\text{ nH/cm}$**. Si conectas el capacitor cerámico `C6 (100 nF)` del radio `SX1276` al otro extremo de una protoboard mediante dos cables *Dupont* de `10 cm` (`VCC` + `GND`), agregas un lazo inductivo serie de $L_{\text{cable}} \approx 100\text{ a }200\text{ nH}$. Con tan solo `100 nH` adicionales:
1. La inductancia total pasa de `0.80 nH` a `100.8 nH`, desplomando $f_{\text{SRF}}$ desde `17.8 MHz` hasta **`1.59 MHz`**.
2. A **`20 MHz`**, la impedancia sube de `0.029 Ω` a $|Z| \approx 2\pi(2\times 10^7)(100.8\times 10^{-9}) = \mathbf{12.67\text{ }\Omega}$ (**`437 veces` peor**): el capacitor queda eléctricamente invisible para el chip. Por eso es regla obligatoria soldar `C2`, `C4` y `C6` a **`< 1 cm` de los pines `VCC` y `GND`** de cada integrado.

---

## 4.4 Física Eléctrica y Temporal del Bus `I²C` (`NXP UM10204`)

El bus **`I²C` (*Inter-Integrated Circuit*)**, especificado oficialmente en **`NXP UM10204` (Rev. 7.0)** [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), comunica al `ESP32-S3` (`GPIO 15 = SDA`, `GPIO 16 = SCL`) con hasta 8 ramas de sensores mediante solo dos hilos activos.

### 4.4.1 Topología Drenador Abierto (*Open-Drain / Wired-AND*) y Dimensionamiento Exacto de $R_p$

En una salida digital **Push-Pull** ordinaria (como `SPI`), un `PMOS` superior conecta el pin a `+3.3 V` para emitir un `1` y un `NMOS` inferior lo conecta a `GND` para emitir un `0`. En un bus bidireccional compartido por múltiples chips en el mismo cable `SDA`, usar *Push-Pull* provocaría un **cortocircuito destructivo de `VCC` a `GND`** cada vez que un chip mantuviera `1` mientras otro respondiera `0` (`ACK`) o durante el arbitraje.

Por ello, `NXP UM10204` prohíbe el transistor superior: **todo puerto `I²C` es exclusivamente Drenador Abierto (*Open-Drain*)**:
- Ningún integrado puede inyectar corriente hacia arriba; solo puede **cerrar su `NMOS` a `GND`** (forzando `0` lógico) o **apagar su `NMOS` en alta impedancia (`Hi-Z`)**.
- Las resistencias externas de **Pull-Up ($R_p$)** hacia `+3V3` elevan pasivamente el bus al `1` lógico cuando **todos** los dispositivos están en `Hi-Z`, realizando físicamente en el cobre una compuerta **`AND` cableada (*Wired-AND*)**: basta que uno solo jale a `GND` para que la línea valga `0` sin cortocircuito alguno.

#### Deducción de los Límites $R_{p(\min)}$ y $R_{p(\max)}$ (`NXP UM10204` Sección 7.1)

1. **Límite Inferior $R_{p(\min)}$ (Capacidad de hundimiento de corriente $I_{OL}$):**
   En `Standard-Mode` (`100 kHz`) y `Fast-Mode` (`400 kHz`), el estándar garantiza que el `NMOS` interno de cualquier sensor puede hundir hasta $I_{OL(\max)} = 3.0\text{ mA}$ manteniendo un cero lógico válido $V_{OL(\max)} = 0.40\text{ V}$ [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Aplicando la Ley de Ohm a $V_{DD} = 3.30\text{ V}$:

$$
R_{p(\min)} = \frac{V_{DD} - V_{OL(\max)}}{I_{OL(\max)}} = \frac{3.30\text{ V} - 0.40\text{ V}}{3.0 \times 10^{-3}\text{ A}} = \mathbf{966.7\text{ }\Omega}
$$

2. **Límite Superior $R_{p(\max)}$ (Tiempo de subida exponencial $\tau = R_p C_b$):**
   Mientras el flanco de bajada (`1 -> 0`) es rapidísimo porque el `NMOS` descarga activamente el cable con baja resistencia (`~30 Ω`), el flanco de subida (`0 -> 1`) ocurre con todos los transistores apagados, cargando la capacitancia parásita total del bus $C_b$ (pistas, conectores y pines CMOS) a través de $R_p$:

$$
v(t) = V_{DD}\left(1 - e^{-t / (R_p C_b)}\right) \implies t(v) = -R_p C_b \ln\left(1 - \frac{v}{V_{DD}}\right)
$$

   `NXP UM10204` define el tiempo de subida $t_r$ entre los umbrales CMOS $V_{IL} = 0.30\,V_{DD}$ y $V_{IH} = 0.70\,V_{DD}$:

$$
t_r = t(0.70\,V_{DD}) - t(0.30\,V_{DD}) = R_p C_b \ln\left(\frac{1 - 0.30}{1 - 0.70}\right) = R_p C_b \ln\left(\frac{0.70}{0.30}\right) = \mathbf{0.8473 \cdot R_p C_b}
$$

   Despejando $R_{p(\max)} = \frac{t_{r(\max)}}{0.8473 \cdot C_b}$ para la capacitancia típica de nuestro segmento primario en Semilla ($C_b \approx 120\text{ pF}$):
   - En **`Standard-Mode` (`100 kHz`, $t_{r(\max)} = 1000\text{ ns}$ — frecuencia configurada en `i2c_plugplay.cpp` línea 361 `Wire.setClock(100000)`):**

$$
R_{p(\max, 100\text{k})} = \frac{1000 \times 10^{-9}\text{ s}}{0.8473 \times 120 \times 10^{-12}\text{ F}} = \mathbf{9.83\text{ k}\Omega}
$$

   - En **`Fast-Mode` (`400 kHz`, $t_{r(\max)} = 300\text{ ns}$):** $R_{p(\max, 400\text{k})} = \mathbf{2.95\text{ k}\Omega}$.

   Con `R1 = R2 = 4.7 kΩ` externos en paralelo con los `10 kΩ` del módulo `TCA9548A`, obtenemos $R_{p,\text{eq}} = \frac{4.7 \times 10}{4.7 + 10} = \mathbf{3.20\text{ k}\Omega} \in [967\text{ }\Omega,\, 9830\text{ }\Omega]$, generando un tiempo de subida real $t_r = 0.8473 (3200)(120\times 10^{-12}) = \mathbf{325\text{ ns}}$ (`3×` más rápido que el límite de `1000 ns` a `100 kHz` y con solo `1.03 mA` de consumo en bajo).

### 4.4.2 Anatomía Temporal Bit a Bit de una Transacción `I²C` en el Osciloscopio y *Clock Stretching*

Si conectas las puntas de un osciloscopio de dos canales a `SDA` y `SCL` durante la ejecución de `Wire.requestFrom(0x20, 8, true)` (línea 587 de `Semilla_v2_ESPNOW/i2c_plugplay.cpp` consultando al `Arduino Nano`), observarás la siguiente secuencia determinista de microsegundos:

```text
      Reposo  START   A6   A5   A4   A3   A2   A1   A0  R/W=1 ACK   [Clock Stretching AVR]   D7..D0 (Byte 0 = 0x53) ... Byte 7 NACK STOP
SCL  ¯¯¯¯¯¯¯\____/¯¯\__/¯¯\__/¯¯\__/¯¯\__/¯¯\__/¯¯\__/¯¯\__/¯¯\__________________________/¯¯\__ ... __/¯¯\__/¯¯\____/¯¯¯¯¯
SDA  ¯¯¯¯¯\______/¯¯¯¯¯\_____/¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯\_____/¯¯¯¯¯\_______________________/_____ ... ________/¯¯¯¯¯¯¯¯\____
            |    |<---------- 0x20 (0100000) ------->|Lect.|Nano | ATmega328P retiene    | 'S' (0x53)        |Maestro |
            S    MSB primero                          (1)   jala | SCL=LOW mientras corre|                   |deja 1  P
                                                           SDA=0 | ISR onI2CRequest()    |                   |(fin)
```

1. **Regla Fundamental de Estabilidad de Datos vs Condiciones `START (S)` y `STOP (P)`:**
   - Durante cualquier bit de datos o dirección, **`SDA` solo tiene permitido cambiar mientras `SCL = LOW`**, y debe permanecer estable mientras `SCL = HIGH` (momento en que el receptor muestrea el bit).
   - Justo porque `SDA` nunca cambia con `SCL = HIGH` en los datos, las únicas dos violaciones deliberadas a esa regla sirven como delimitadores universales de trama sin requerir línea `CS`:
     - **Condición `START (S)`:** el Maestro jala `SDA` de `HIGH` a `LOW` mientras **`SCL` está en `HIGH`**.
     - **Condición `STOP (P)`:** el Maestro suelta `SDA` de `LOW` a `HIGH` mientras **`SCL` está en `HIGH`**.
     - **Condición `Repeated START (Sr)`:** un nuevo `START` emitido sin haber soltado antes un `STOP`. En `i2c_plugplay.cpp` (`i2cReadBytes()`, línea 116: `Wire.endTransmission(false)`), usamos `Sr` para escribir primero el puntero de registro interno del `BME280` (`0xF7`) o `MPU6050` (`0x3B`) y cambiar inmediatamente a modo lectura sin soltar el bus.
2. **Octeto de Direccionamiento (`7 bits MSB + R/W`) y Pulso 9 (`ACK` vs `NACK`):**
   - Para leer del esclavo `0x20` (`0b0100000`), el `ESP32-S3` transmite 8 bits: los 7 bits de dirección (`MSB` primero) seguidos del bit `R/W = 1` (*Read*, formando el byte en cable `0x41 = 0b01000001`).
   - En el **9.º pulso de reloj**, el transmisor suelta `SDA` en `Hi-Z`: si el `ATmega328P` reconoce su dirección `0x20` en su registro hardware `TWAR`, jala **`SDA = LOW` (`ACK`)** confirmando presencia. Al terminar de recibir el **8.º y último byte** de la trama (`checksumXor`), es el Maestro `ESP32-S3` quien deliberadamente deja **`SDA = HIGH` (`NACK`)** en el 9.º pulso para avisarle al esclavo que ya no envíe un noveno byte, seguido de `STOP`.
3. **Estiramiento de Reloj (*Clock Stretching*) en el `ATmega328P`:**
   - ¿Cómo logra un `Arduino Nano` de `16 MHz` preparar 8 bytes en software si el reloj `SCL` de `100 kHz` avanza cada `10 µs`? Gracias a que `SCL` **también es Open-Drain** [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): apenas el periférico `TWI` del `ATmega328P` reconoce `0x20 + Read` y envía el bit `ACK`, su hardware interno activa la bandera `TWINT` y **retiene `SCL` clavado en `LOW`**.
   - El controlador `I²C` del `ESP32-S3` intenta subir `SCL` para pedir el primer bit de `0x53`, pero al leer físicamente que `SCL` sigue en `LOW`, **entra en espera automática** hasta que el esclavo lo suelte.
   - Durante esos pocos microsegundos de pausa segura, el `ATmega328P` ejecuta `onI2CRequest()` (`Semilla_Sensor_Nano.ino`, líneas 242–250), copia instantáneamente los 8 bytes precalculados de `g_txFrame[]` al buffer TWI mediante `Wire.write(snap, 8)` (que carga el primer byte en el registro `TWDR` y limpia `TWINT`), liberando `SCL` para despachar la ráfaga completa sin perder un solo bit.
   - **Protección contra cuelgues por *Clock Stretching* infinito:** Si un cable roto o un sensor averiado dejara `SCL` pegado a `GND`, el maestro esperaría eternamente congelando `TaskSensors`. Por eso `i2cPlugPlayBegin()` ejecuta `Wire.setTimeOut(40);` (`i2c_plugplay.cpp` línea 362), abortando limpiamente cualquier transacción que supere `40 ms`.

### 4.4.3 Bloqueo del Bus `I²C` (*Stuck Bus*) y Destrabe por 9 Pulsos de `SCL` (`NXP UM10204` Sección 3.1.16)

Uno de los fallos más desconcertantes en sistemas embebidos reales ocurre cuando el microcontrolador maestro (`ESP32-S3`) sufre un reinicio asíncrono (por botón `RESET`, actualización `OTA` o microcorte de energía) **justo a la mitad de la lectura de un byte** desde un sensor `I²C` (`BME280`, `DS3231` o `Arduino Nano`) que **no se reinició** porque su alimentación siguió presente:

1. **Mecanismo físico del bloqueo:** Supón que el esclavo estaba enviando el bit 3 del byte y ese bit valía **`0`**, por lo que el esclavo tiene su transistor `NMOS` de **`SDA` cerrado a `GND`**. De pronto el `ESP32-S3` se reinicia y deja de enviar pulsos `SCL`. El registro de desplazamiento del sensor queda congelado esperando el siguiente flanco de `SCL` para pasar al bit 4. Cuando el `ESP32-S3` arranca de nuevo e intenta iniciar `Wire.begin()`, observa **`SCL = HIGH` pero `SDA = LOW` permanente**: el hardware `I²C` del `ESP32-S3` interpreta que otro maestro tiene ocupado el bus (*Bus Busy / Arbitration Lost*) y **queda muerto hasta quitar la batería**.
2. **Solución oficial `NXP UM10204` (Sección 3.1.16 — *Bus Clear*)** [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): Antes de entregar los pines al periférico `Wire`, el maestro debe tomar `SCL` temporalmente como GPIO manual y generar **hasta 9 pulsos de reloj `SCL`** manteniendo `SDA` libre en `INPUT_PULLUP`. Esos pulsos hacen avanzar la máquina de estados del esclavo trabado a través de los bits restantes del byte interrumpido hasta llegar al 9.º pulso, donde el esclavo lee `SDA = HIGH` (`NACK`), aborta su transmisión y **suelta `SDA` de regreso a `HIGH`**.

Observa cómo `Semilla_v2_ESPNOW/i2c_plugplay.cpp` (líneas 345–358 de `i2cPlugPlayBegin()`) implementa exactamente esta norma industrial (deteniéndose tan pronto `SDA` sube a `HIGH`):

```cpp
pinMode(PIN_I2C_SDA, INPUT_PULLUP);
pinMode(PIN_I2C_SCL, INPUT_PULLUP);
delay(2);

// Recuperacion de bus (NXP UM10204 Sec. 3.1.16) si un esclavo retuvo SDA tras reinicio
if (digitalRead(PIN_I2C_SDA) == LOW && digitalRead(PIN_I2C_SCL) == HIGH) {
  for (uint8_t i = 0; i < 9 && digitalRead(PIN_I2C_SDA) == LOW; i++) {
    pinMode(PIN_I2C_SCL, OUTPUT);
    digitalWrite(PIN_I2C_SCL, LOW);      // Jala SCL a 0 V (Open-Drain emulado)
    delayMicroseconds(6);
    pinMode(PIN_I2C_SCL, INPUT_PULLUP);  // Suelta SCL a 1 via pull-up (~83 kHz)
    delayMicroseconds(6);
  }
}
```

Además, antes de cada barrido periódico cada `10 s` (`I2C_RESCAN_PERIOD_MS = 10000UL`), la función `i2cBusLinesHealthy()` (`i2c_plugplay.cpp`, líneas 72–91) inspecciona `digitalRead(15)` y `digitalRead(16)`: si un cable externo se puso en cortocircuito físico a tierra, emite una sola alerta diagnóstica cada `30 s` sin inundar el puerto serial ni bloquear la red `ESP-NOW`.

---

## 4.5 Análisis Transitorio de los 3 Estados del Traductor Bidireccional `MOSFET BSS138` (`NXP AN97055 / AN10441` y `onsemi BSS138`)

### 4.5.1 Incompatibilidad de Niveles CMOS entre `ESP32-S3` (`3.3 V`) y `ATmega328P` (`5.0 V`)

¿Qué sucede si conectas directamente `GPIO 15/16` del `ESP32-S3` a `A4/A5` del `Arduino Nano`?
1. **Con pull-ups a `+5.0 V`:** El `ESP32-S3` especifica un máximo absoluto en GPIO de $V_{\text{IO}(\max)} = 3.6\text{ V}$ [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Aplicar `5.0 V` polariza en directa los diodos internos de protección `ESD` hacia el riel de `3.3 V` y degrada irreversiblemente el óxido de compuerta CMOS.
2. **Con pull-ups a `+3.3 V`:** Según la hoja de datos del **`Microchip ATmega328P` (Sección 29.7, *Two-Wire Serial Interface Characteristics*)** [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), el periférico `TWI` exige un nivel alto mínimo de entrada de **$V_{IH(\min)} = 0.7\,V_{CC}$**. Con $V_{CC} = 5.00\text{ V}$, se requiere **$V_{IH(\min)} = 3.50\text{ V}$**: ¡un riel de `3.30 V` queda **`200 mV` por debajo del mínimo garantizado** (margen de ruido negativo), provocando pérdida errática de tramas ante cualquier vibración térmica o rizado!

### 4.5.2 Parámetros de Silicio del `onsemi BSS138` y Análisis Transitorio en 3 Estados (`NXP AN97055 / AN10441`)

Herman Schutte propuso en **`Philips AN97055`** (actualizada como **`NXP AN10441`** [[17]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)) resolver esta traslación bidireccional sin pin de dirección usando un único **MOSFET Canal-N de enriquecimiento de nivel lógico `BSS138`** por línea (`Q1` para `SDA`, `Q2` para `SCL` en Hoja 2). De la hoja de datos oficial **`onsemi BSS138/D`** [[18]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) tomamos sus parámetros críticos:
- Tensión umbral compuerta-surtidor: $V_{GS(\text{th})} \in [0.80\text{ V},\, 1.50\text{ V}]$ (típica **`1.30 V`** a $I_D = 1\text{ mA}$).
- Resistencia canal encendido: $R_{DS(\text{on})} \le 3.5\text{ }\Omega$ a $V_{GS} = 4.5\text{ V}$ y $\le 6.0\text{ }\Omega$ a $V_{GS} = 2.75\text{ V}$.
- Capacitancias parásitas ultrabajas: $C_{\text{iss}} = 27\text{ pF}$, $C_{\text{oss}} = 13\text{ pF}$, $C_{\text{rss}} = 6\text{ pF}$.
- Caída directa del diodo intrínseco de sustrato (`S -> D`): $V_{SD} \approx 0.75\text{ V}$.

Con **Compuerta (`G`) fija a `LV = +3.30 V`**, **Surtidor (`S`) en la línea de `3.3 V`** (`R3 = 10 kΩ` a `+3.30 V`) y **Drenador (`D`) en la línea de `5.0 V`** (`R4 = 10 kΩ` a `+5.00 V`), analicemos la dinámica transitoria exacta de sus **3 estados**:

#### Estado 1 — Ambos Buses en Reposo (`1` Lógico Aislado: `3.30 V` | `5.00 V`)
- Ningún chip conduce a tierra. `R3` mantiene $V_S = 3.30\text{ V}$ y `R4` mantiene $V_D = 5.00\text{ V}$.
- El potencial de control del MOSFET vale $V_{GS} = V_G - V_S = 3.30\text{ V} - 3.30\text{ V} = \mathbf{0.00\text{ V}} < V_{GS(\text{th})}$: **el canal de inversión N no existe (MOSFET en corte)**.
- El diodo de sustrato tiene su ánodo en `S` (`3.30 V`) y su cátodo en `D` (`5.00 V`), quedando **polarizado en inversa** con $-1.70\text{ V}$ ($I_{\text{fuga}} < 100\text{ nA}$). El `ESP32-S3` ve `3.30 V` puros y el `Arduino Nano` ve `5.00 V` puros ($> 3.50\text{ V}$).

#### Estado 2 — Transición Descendente desde el Lado Bajo (`ESP32-S3` / `TCA9548A` envía `0`)
- El `NMOS` interno del `ESP32-S3` jala el Surtidor `S` hacia $V_{S} \approx 0.05\text{ V}$.
- Instantáneamente, $V_{GS} = 3.30\text{ V} - 0.05\text{ V} = \mathbf{+3.25\text{ V}} \gg V_{GS(\text{th})} = 1.30\text{ V}$.
- El `BSS138` entra en **región óhmica profunda** ($R_{DS(\text{on})} \approx 4\text{ }\Omega$), conectando el Drenador `D` directamente al Surtidor `S`. La corriente del pull-up `R4` ($\frac{5.00 - 0.05}{10\,000} = 0.495\text{ mA}$) provoca sobre el `BSS138` una caída insignificante $\Delta V_{DS} = 0.495\text{ mA} \times 4\text{ }\Omega = \mathbf{2\text{ mV}}$, bajando el pin `A4/A5` del `Arduino Nano` a **`0.052 V`** (`0` lógico limpio, muy inferior a $V_{IL(\max)} = 0.3\,V_{CC} = 1.50\text{ V}$).

#### Estado 3 — Transición Descendente en Dos Sub-Fases desde el Lado Alto (`Arduino Nano 5 V` envía `0` o `ACK`)
Este es el fenómeno transitorio más brillante del circuito:
- **Sub-fase `3a` ($0 < t < \text{pocos ns}$, Conducción Inicial por Diodo de Sustrato):** En $t = 0^+$, el `ATmega328P` jala el Drenador `D` hacia $V_D \approx 0.05\text{ V}$, mientras el Surtidor `S` aún está cargado a `3.30 V` ($V_{GS} = 0\text{ V}$, canal todavía apagado). Sin embargo, al caer `D` a `0.05 V`, el **diodo intrínseco de sustrato (`S -> D`) queda polarizado fuertemente en directa** ($3.30\text{ V} > 0.05\text{ V} + 0.75\text{ V}$) y descarga la capacitancia del lado de `3.3 V` a toda velocidad hacia $V_S \approx 0.05 + 0.75 = 0.80\text{ V}$.
- **Sub-fase `3b` (Auto-Encendido Inverso del Canal MOSFET Eliminando el Umbral del Diodo):** Conforme $V_S$ cruza por debajo de $3.30\text{ V} - V_{GS(\text{th})} \approx 2.00\text{ V}$ camino a `0.80 V`, la tensión compuerta-surtidor crece hasta $V_{GS} = 3.30 - 0.80 = \mathbf{+2.50\text{ V} > V_{GS(\text{th})}}$! Como un canal MOSFET en región triodo conduce electrones simétricamente en ambas direcciones (`D <-> S`), **el canal óhmico de `~5 Ω` se enciende y cortocircuita a su propio diodo de sustrato**, terminando de jalar `S` desde `0.80 V` hasta **`0.055 V`** para que el `ESP32-S3` lea un `0` CMOS perfecto (si el canal no se encendiera y quedara en `0.80 V`, violaría el umbral $V_{OL} \le 0.40\text{ V}$ del estándar `I²C`!).
- **Transición de Retorno a `1`:** Cuando el `Nano` suelta `D`, ambos lados suben juntos unidos por el canal encendido hasta que $V_S$ alcanza $3.30\text{ V} - V_{GS(\text{th})} \approx 2.00\text{ V}$; en ese punto el `BSS138` se corta automáticamente y cada resistencia pull-up (`R3` a `3.3 V` y `R4` a `5.0 V`) termina de elevar su propio dominio de forma independiente. *(Diagnóstico real: si olvidas soldar el cable `LV = +3.3 V` en el módulo azul `BSS138`, entonces $V_G = 0\text{ V} \implies V_{GS} \le 0\text{ V}$ siempre; nunca ocurre la Sub-fase `3b` ni el Estado 2 y el `Arduino Nano` desaparece por completo del escáner `I²C`).*

---

## 4.6 Matriz de Compuertas de Transmisión CMOS (`TCA9548A`), `ADC SAR` de 10 Bits + Teoría de *Oversampling* (`Microchip AVR121`) y Protocolo `Semilla-Bus`

### 4.6.1 Física de las *Transmission Gates* CMOS Complementarias en el `TCA9548A` (`0x70`)

El multiplexor **`Texas Instruments TCA9548A`** (`U3` en Hoja 2, dirección `0x70` con `A0 = A1 = A2 = GND`) [[13]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) permite conectar hasta 8 canales `I²C` independientes (`CH0..CH7`), resolviendo colisiones de sensores con dirección fija (por ejemplo, varios `BME280` en `0x76` o varios `AHT20` en `0x38`).

¿Cómo construye internamente el `TCA9548A` un interruptor analógico bidireccional sin distorsión de nivel? Si usara un solo transistor de paso `NMOS` con su compuerta a $V_{DD} = 3.3\text{ V}$, al subir la señal `SDA` hacia `3.3 V`, su tensión $V_{GS} = V_{DD} - V_{\text{SDA}}$ caería por debajo de $V_{\text{th},n}$, disparando su resistencia a infinito y recortando los niveles altos. Si usara solo un `PMOS` (compuerta a `0 V`), fallaría simétricamente cerca de `0 V`, incapaz de transmitir ceros lógicos.

Por ello, cada uno de los 16 interruptores internos (`SD0..SD7` y `SC0..SC7`) es una **Compuerta de Transmisión CMOS Complementaria (*CMOS Transmission Gate*)**: un **`NMOS`** (controlado por `EN = 3.3 V`) conectado **en paralelo** con un **`PMOS`** (controlado por $\overline{\text{EN}} = 0\text{ V}$):

$$
R_{\text{on}}(V_{\text{sig}}) = \frac{1}{G_{\text{NMOS}}(V_{\text{sig}}) + G_{\text{PMOS}}(V_{\text{sig}})} = R_{\text{on},n} \parallel R_{\text{on},p} \approx \mathbf{8\text{ }\Omega\text{ a }15\text{ }\Omega}
$$

Cuando $V_{\text{sig}} \approx 0\text{ V}$, el `NMOS` conduce con fuerza máxima; cuando $V_{\text{sig}} \approx 3.3\text{ V}$, el `PMOS` toma el relevo; y a mitad de escala (`1.65 V`) ambos conducen en paralelo, manteniendo una curva $R_{\text{on}} \approx 10\text{ }\Omega$ prácticamente plana de riel a riel.

**Aislamiento de Capacitancias Parásitas:** Además de evitar colisiones de dirección, `NXP UM10204` prohíbe superar $C_{b(\max)} = 400\text{ pF}$ en un bus [[16]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Si unieras 8 cables largos de sensores de `75 pF` cada uno en estrella directa, sumarías $600\text{ pF} > 400\text{ pF}$, deformando los pulsos. Como `tcaSelect(ch)` en `i2c_plugplay.cpp` (líneas 98–103) escribe `1U << ch` activando **un solo canal a la vez** (y cierra todos con `0x00` al terminar en la línea 407 y 658), el `ESP32-S3` solo ve la capacitancia del ramal activo ($C_{b,\text{activo}} \approx 40\text{ pF} + 18\text{ pF}_{\text{mux}} + 75\text{ pF} = \mathbf{133\text{ pF}} \ll 400\text{ pF}$).

### 4.6.2 Arquitectura Interna del `ADC SAR` de 10 Bits del `ATmega328P` (`16 MHz`, `5.0 V`)

El firmware `Semilla_Sensor_Nano/Semilla_Sensor_Nano.ino` (`5 972 bytes` de Flash = `19 %`, `405 bytes` de SRAM = `19 %`) digitaliza señales analógicas completas de `0.000 V` a `5.000 V` mediante el **Convertidor Analógico-Digital de Aproximaciones Sucesivas (`SAR ADC`) de 10 bits** del `ATmega328P` [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

1. **Reloj `ADC` con Prescaler `128` (`125 kHz`):** El núcleo `SAR` requiere un reloj entre `50 kHz` y `200 kHz` para que su escalera capacitiva interna se estabilice con precisión de `10 bits` (`DS40002061B` Sec. 24.4 [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)). A partir del cristal de $f_{\text{CPU}} = 16\text{ MHz}$, el divisor por `128` (`ADPS2:0 = 111`) fija:

$$
f_{\text{ADC}} = \frac{16\,000\,000\text{ Hz}}{128} = \mathbf{125\text{ kHz}} \implies T_{\text{clk,ADC}} = 8.0\text{ }\mu\text{s}
$$

   Cada conversión normal consume `13` ciclos de reloj `ADC`: $T_{\text{conv}} = 13 \times 8.0\text{ }\mu\text{s} = \mathbf{104\text{ }\mu\text{s}}$.
2. **Red interna *Sample & Hold* (`S/H`, $C_{\text{S/H}} = 14\text{ pF}$) y por qué descartamos la 1.ª muestra:** Durante los primeros `1.5` ciclos (`12 µs`), el multiplexor analógico conecta el pin `A0` a través de una resistencia interna ($1\text{–}100\text{ k}\Omega$) para cargar un capacitor de retención de **$C_{\text{S/H}} = 14\text{ pF}$** (exigiendo impedancia de fuente del sensor $R_s \le 10\text{ k}\Omega$). Si el multiplexor cambió de canal o venía flotando, en esos `14 pF` queda carga residual previa; por eso `readAdcOversampled16()` (`Semilla_Sensor_Nano.ino`, línea 169) ejecuta primero una lectura fantasma `(void)analogRead(pin); delayMicroseconds(100);` que purga y pre-carga $C_{\text{S/H}}$ al potencial exacto del sensor.
3. **Búsqueda Binaria `SAR` y Escalón de Cuantización ($\Delta V_{\text{LSB}}$):** Con $C_{\text{S/H}}$ aislado, un registro `SAR` prueba de `MSB` (bit 9 = $V_{\text{ref}}/2 = 2.500\text{ V}$) a `LSB` (bit 0) contra un `DAC` interno de 10 bits, produciendo $N_{\text{raw}} \in \{0, 1, \dots, 1023\}$ con resolución base:

$$
\Delta V_{\text{LSB}} = \frac{V_{\text{ref}}}{2^{10}} = \frac{5000\text{ mV}}{1024} = \mathbf{4.8828\text{ mV/cuenta}}
$$

   En `adcRawToMv()` (línea 181), convertimos sin punto flotante y con redondeo simétrico al entero más cercano (`+0.5` divisor = `+512`): `((uint32_t)raw * 5000UL + 512UL) / 1024UL`.

### 4.6.3 Teoría Matemática de Sobremuestreo y Diezmado (*Oversampling & Decimation*, `Microchip AVR121`)

¿Por qué `readAdcOversampled16()` en `Semilla_Sensor_Nano.ino` (líneas 168–178) acumula exactamente **16 muestras** separadas `100 µs` en lugar de llamar una sola vez a `analogRead(A0)`? La respuesta proviene de la teoría de procesamiento digital de señales formalizada para microcontroladores AVR en **`Microchip / Atmel AVR121 (AN8003)`** [[29]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

Modelando el error de cuantización de un `ADC` ideal de paso $q = \Delta V_{\text{LSB}}$ como una variable aleatoria uniforme $e_q \sim \mathcal{U}\left(-\frac{q}{2}, +\frac{q}{2}\right)$, su varianza (potencia media de ruido de cuantización) es:

$$
\sigma_q^2 = \int_{-q/2}^{+q/2} e^2 \cdot \frac{1}{q}\,de = \left[\frac{e^3}{3q}\right]_{-q/2}^{+q/2} = \frac{q^2}{12} \implies \text{SNR}_{\text{ideal}[\text{dB}]} = 6.02\,N + 1.76\text{ dB}
$$

Cada **bit adicional ($+1\text{ bit}$)** de resolución efectiva (`ENOB`) exige reducir el paso $q$ a la mitad, lo cual reduce la potencia de ruido $\sigma_q^2$ por un factor de $4$ —equivalente a ganar **`+6.02 dB` de `SNR`** ($10 \log_{10}(4) = 6.0206\text{ dB}$).

Si la señal analógica de entrada contiene ruido blanco gaussiano no correlacionado (**dithering**, presente naturalmente en sensores reales de `5 V` por ruido térmico de Johnson-Nyquist y micro-rizado de alimentación con amplitud eficaz $\sigma_{\text{ruido}} \ge 0.5\text{ LSB} \approx 2.5\text{ mV}$, lo cual evita que un voltaje DC fijo quede "atrapado" en un único escalón), al tomar **$M$ muestras independientes** a una tasa de sobremuestreo $f_{\text{os}} = M \cdot f_{\text{Nyquist}}$:
- La amplitud de la señal útil coherente al sumar $M$ muestras crece linealmente con **$M$** (potencia $\propto M^2$).
- La desviación estándar del ruido aleatorio no correlacionado crece solo con **$\sqrt{M}$** (varianza $\propto M$).
- Por tanto, la relación señal-a-ruido (`SNR`) mejora en un factor de potencia $M$:

$$
\Delta \text{SNR}_{[\text{dB}]} = 10 \log_{10}(M)
$$

Igualando esta ganancia con los $6.02\,n\text{ dB} = 10 \log_{10}(4^n)\text{ dB}$ requeridos para obtener **$n$ bits adicionales de resolución efectiva**, deducimos la célebre **Ley $4^n$ de Sobremuestreo (`AVR121` Ec. 3-1)** [[29]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
M = 4^n \quad \Longleftrightarrow \quad n = \frac{1}{2}\log_2(M)\text{ bits adicionales}
$$

- Para $n = +1\text{ bit}$ (`11 bits` efectivos, `+6.02 dB` SNR): $M = 4^1 = \mathbf{4\text{ muestras}}$.
- Para **$n = +2\text{ bits}$ (`12 bits` efectivos, `+12.04 dB` SNR / reducción de ruido RMS a la cuarta parte $\frac{\sigma}{\sqrt{16}} = \frac{\sigma}{4}$)**: $M = 4^2 = \mathbf{16\text{ muestras}}$!
- Para $n = +3\text{ bits}$ (`13 bits` efectivos, `+18.06 dB` SNR): $M = 4^3 = \mathbf{64\text{ muestras}}$.

> **Conexión exacta con `readAdcOversampled16()` en `Semilla_Sensor_Nano.ino`:**
> En la línea 173 sumamos $M = 16$ lecturas en `uint32_t acc` (rango `0..16368`, equivalente a `14 bits` crudos). Según `AVR121`, desplazar `acc >> 2` (*decimation* por $2^n = 2^2 = 4$) entrega una palabra de `12 bits` (`0..4092`, resolución virtual de `1.22 mV`). En Semilla desplazamos `(acc + 8UL) >> 4` (división redondeada entre `16` de vuelta a la escala estándar `0..1023`) para conservar compatibilidad directa con las constantes de calibración de `10 bits` (`SOIL_RAW_DRY = 850`, `SOIL_RAW_WET = 350`) mientras aprovechamos íntegramente los **`+12.04 dB` de rechazo de varianza** (reduciendo el parpadeo aleatorio a $\sigma / 4$) en apenas `~3.4 ms` de adquisición cada `100 ms`.

### 4.6.4 Especificación Completa de la Trama `Semilla-Bus` (`IEEE Std 1451.4 TEDS`) y Atomicidad en AVR de 8 Bits

Inspirado en las Hojas de Datos Electrónicas de Transductor (**`IEEE Std 1451.4-2004 TEDS`**) [[19]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), todo esclavo `Semilla_Sensor_Nano` en `0x20..0x27` publica en su doble buffer `g_txFrame[8]` una estructura binaria autodescriptiva de **8 bytes *Little-Endian*** validada rigurosamente en `Semilla_v2_ESPNOW/i2c_plugplay.cpp` (líneas 583–656):

```text
+----------+------------+-----------+-----------+-----------+-----------+-------------+-------------+
| Byte 0   | Byte 1     | Byte 2    | Byte 3    | Byte 4    | Byte 5    | Byte 6      | Byte 7      |
| 0x53 'S' | sensorType | val1_LSB  | val1_MSB  | val2_LSB  | val2_MSB  | statusFlags | checksumXor |
+----------+------------+-----------+-----------+-----------+-----------+-------------+-------------+
  Magic ID   Enum 1..8    int16_t val1 (LE)       int16_t val2 (LE)       b0:READY      XOR(B0..B6)
                                                                          b1:WARMING_UP
                                                                          b2:ALERT
```

| Byte(s) | Campo en `Semilla_Sensor_Nano.ino` | Validación / Mapeo en `i2c_plugplay.cpp` (`ESP32-S3`) | Detalle Técnico Crítico |
|---|---|---|---|
| `0` | `MESH_MAGIC = 0x53` (`'S'`) | `if (buf[0] != MESH_MAGIC) continue;` (línea 601) | Rechaza lecturas `0xFF` de cables abiertos o chips ajenos en `0x20..0x27`. |
| `1` | `SemillaBusSensorType` (`1..8`) | `switch (buf[1])` (líneas 641–655) | `1=SB_SOIL_OR_TH` (`hum_x100`, y `temp_c100` solo si `val2 != 0`), `2=SB_PRESSURE`, `3=SB_AIR_MQ` (`mq135_raw`), `4=SB_AIR_PM`, `5=SB_WATER_PH`, `6=SB_UV_LIGHT`, `7=SB_ELEC_AC`, `8=SB_VIB_HALL`. |
| `2..3` | `val1` (`int16_t` Little-Endian) | `(int16_t)(buf[2] \| (buf[3] << 8))` | Punto fijo entero ($\times 100$ o $\text{mV}$), inmune a diferencias IEEE-754 entre AVR 8-bit y Xtensa LX7 32-bit. |
| `4..5` | `val2` (`int16_t` Little-Endian) | `(int16_t)(buf[4] \| (buf[5] << 8))` | Canal secundario (`ADC` crudo, pulsos Hall `D2`, `PM10`, `Irms` o `0` en suelo para no pisar temperatura del `BME280`!). |
| `6` | `statusFlags` (`0x01`, `0x02`, `0x04`) | `if (!(buf[6] & 0x01)) continue;` (línea 618) | `0x01 = SB_FLAG_READY` (**obligatorio en `1`** para publicar dato), `0x02 = WARMING_UP` (`20 s` calefactor `MQ`), `0x04 = ALERT`. |
| `7` | `checksumXor` | `if (x != buf[7]) continue;` (línea 610) | Paridad longitudinal `B0 ^ B1 ^ B2 ^ B3 ^ B4 ^ B5 ^ B6` contra glitcheo impulsivo en el cable `I²C`. |

**Por qué el Doble Buffer `g_txFrame[8]` con `noInterrupts()` es Vital en `ATmega328P`:**
El `ATmega328P` tiene una `ALU` y bus de datos de **8 bits** [[15]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Escribir los 8 bytes de una trama requiere múltiples instrucciones `STS` / `ST` en ensamblador. Si la interrupción hardware `TWI_vect` (`onI2CRequest()`) se disparara cuando `loop()` apenas llevaba copiados 4 de los 8 bytes, el `ESP32-S3` recibiría mitad de trama nueva y mitad de trama vieja (*data tearing*), fallando el `checksumXor`! Por eso `publishSemillaFrame()` (`Semilla_Sensor_Nano.ino`, líneas 208–236) ensambla y calcula primero el `XOR` en un arreglo local `nextFrame[8]` en la pila y luego copia los 8 bytes hacia `g_txFrame[8]` dentro de una sección crítica ultracorta (`< 2 µs`) protegida por `noInterrupts() / interrupts()`.

*(De igual modo, observa en `i2c_plugplay.cpp` líneas 168–169 otro detalle de maestría a nivel de bits al leer el sensor `Bosch BME280` [[30]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): los coeficientes de fábrica `dig_H4` y `dig_H5` vienen empacados compartiendo mitades de un registro de **12 bits con signo en complemento a 2**; el cast explícito `(int16_t)(((uint16_t)(int16_t)(int8_t)h[3] << 4) | (h[4] & 0x0F))` fuerza la extensión del bit de signo desde el bit 11 hasta el bit 15, evitando errores catastróficos de humedad relativa cuando un lote de fábrica trae coeficientes negativos!).*

---

## 4.7 Transceptor Sub-GHz `Semtech SX1276` (`915 MHz`), Tiempo en el Aire (`Semtech AN1200.22`) y Física de Líneas de Transmisión (`VSWR`)

### 4.7.1 Aislamiento Arquitectónico de Buses: `SD_MMC 1-bit` vs `FSPI` Exclusivo y Reserva `OPI PSRAM`

En la placa **`ESP32-S3-WROOM-1 (N16R8)`** coexisten tres subsistemas síncronos de alta velocidad cuya separación física en `config.h` y `storage.cpp` evita los bloqueos clásicos de proyectos amateur:

1. **Pines Prohibidos de Silicio (`GPIO 26` al `GPIO 37`):** En los módulos con sufijo **`N16R8`** (`16 MB` Quad/Octal Flash + `8 MB` **Octal SPI `PSRAM`** a `80/120 MHz DDR`), los GPIOs `26..37` están cableados internamente dentro del blindaje metálico hacia los chips de memoria [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Conectar cualquier sensor o resistencia a esos pines provoca un *Kernel Panic / IllegalInstruction* inmediato.
2. **Autopista Independiente `SD_MMC 1-bit` (`CMD = GPIO 38`, `CLK = GPIO 39`, `D0 = GPIO 40`):** Las tarjetas `MicroSD` tardan internamente de `5 ms` a `120 ms` en borrar páginas NAND Flash mientras retienen líneas de estado. Al usar el controlador periférico dedicado **`SD/MMC Host`** del `ESP32-S3` (`storage.cpp`, líneas 151–160) [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), el tráfico de archivos `/semilla/users.bin`, `/semilla/msgs.bin` y `/semilla/telemetry.csv` jamás pisa el bus `SPI`.
3. **Bus `FSPI` 100 % Puro para el `Semtech SX1276` (`GPIO 9..14`):** Los pines `NSS = GPIO 10`, `MOSI = GPIO 11`, `SCK = GPIO 12`, `MISO = GPIO 13`, `RST = GPIO 14` y `DIO0 = GPIO 9` quedan dedicados en exclusiva al radio `LoRa`. Más aún: en `storageBegin()` (`storage.cpp`, líneas 139–142) ponemos inmediatamente `pinMode(PIN_LORA_NSS, OUTPUT); digitalWrite(PIN_LORA_NSS, HIGH);` y fijamos `ENABLE_SD_SPI_FALLBACK = 0` en `config.h` (línea 76), garantizando que el `SX1276` soldado en el nodo nunca escuche ruido ni corrompa `MISO` durante el arranque.

### 4.7.2 Matemática de Modulación `LoRa CSS` y Ecuación Exacta de Tiempo en el Aire (*Time-on-Air*, `ToA`)

Mientras la malla local `ESP-NOW` opera a `2.437 GHz` (`1 Mbps DSSS`, baja latencia de pocos milisegundos para chat y sincronización a cientos de metros), el **`Semtech SX1276`** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) opera en la banda `ISM` Sub-GHz de Región 2 UIT (Américas y Guatemala, **`902–928 MHz`**, centrada en **`915 MHz`** bajo **`FCC 47 CFR § 15.247`** [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), donde la menor frecuencia triplica la longitud de onda ($\lambda_{915} = 32.76\text{ cm}$ vs $\lambda_{2437} = 12.30\text{ cm}$), reduciendo en **`8.5 dB`** las pérdidas de espacio libre de Friis [[21]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) y atravesando follaje denso cafetalero o bosques nubosos con mucha menor absorción.

Según **`Semtech AN1200.22` (*LoRa Modulation Basics*)** [[27]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), `LoRa` utiliza **Espectro Ensanchado por Chirps (`CSS`, *Chirp Spread Spectrum*)**:
- Dado un ancho de banda $BW \in \{125, 250, 500\}\text{ kHz}$ y un **Factor de Ensanchamiento $\text{SF} \in \{7, 8, 9, 10, 11, 12\}$**, cada símbolo codifica exactamente $\text{SF}$ bits eligiendo uno de $2^{\text{SF}}$ desplazamientos cíclicos iniciales posibles $k \in \{0, 1, \dots, 2^{\text{SF}}-1\}$.
- La frecuencia instantánea del símbolo *up-chirp* barre linealmente todo el ancho de banda $BW$ a tasa constante $\mu = \frac{BW}{T_{\text{sym}}} = \frac{BW^2}{2^{\text{SF}}}\text{ [Hz/s]}$ envolviéndose módulo $BW$:

$$
f_k(t) = f_{\min} + \left[\left(k\frac{BW}{2^{\text{SF}}} + \frac{BW}{T_{\text{sym}}}\,t\right) \bmod BW\right], \qquad 0 \le t < T_{\text{sym}}
$$

- **Ortogonalidad entre `SF7..SF12` y Ganancia de Procesamiento:** Al multiplicar la señal recibida en el receptor por el complejo conjugado de un *down-chirp* base ($e^{+j\pi \mu t^2}$) y calcular una **`FFT` de $2^{\text{SF}}$ puntos**, toda la energía dispersada durante $T_{\text{sym}}$ colapsa en un único pico espectral agudo en el bin $k$, logrando decodificar señales hasta **`20 dB` por debajo del piso de ruido térmico** ($\text{SNR}_{\min} = -7.5\text{ dB}$ en `SF7` hasta **$-20.0\text{ dB}$ en `SF12`**). Además, chirps con distinta pendiente $\mu$ (distinto `SF`) son casi ortogonales entre sí, permitiendo que dos transmisiones en el mismo canal `915 MHz` con diferente `SF` se decodifiquen simultáneamente sin destruirse.
- **Corrección de Errores Hacia Adelante (`FEC`):** Se añade redundancia de Hamming con tasa $\text{CR} = \frac{4}{4 + \text{RDD}}$, donde $\text{RDD} \in \{1, 2, 3, 4\}$ (`CR = 4/5` a `4/8`), junto con entrelazado diagonal (*interleaving*) que dispersa ráfagas de interferencia entre varios codewords.

#### Ecuaciones Exactas de Tiempo en el Aire (`ToA`, `Semtech SX1276` Sección 4.1.1.6)

Para dimensionar la cadencia de transmisión, el consumo de batería por paquete y el límite regulatorio de permanencia en canal (*dwell time*), la hoja de datos oficial **`SX1276` (Sección 4.1.1.6)** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) define el tiempo exacto en el aire (**`ToA`**):

1. **Duración de un símbolo `LoRa` ($T_{\text{sym}}$):**

$$
T_{\text{sym}} = \frac{2^{\text{SF}}}{BW}
$$

2. **Duración del preámbulo de sincronización ($T_{\text{preamble}}$, con $N_{\text{pre}} = 8$ *up-chirps* estándar + `2` palabras de sync + `2.25` *down-chirps* de alineación temporal/frecuencial):**

$$
T_{\text{preamble}} = \left(N_{\text{pre}} + 4.25\right) \cdot T_{\text{sym}}
$$

3. **Número exacto de símbolos de cabecera + carga útil + `CRC` ($N_{\text{payload}}$):**

$$
N_{\text{payload}} = 8 + \max\left(\left\lceil \frac{8\,\text{PL} - 4\,\text{SF} + 28 + 16\,\text{CRC} - 20\,\text{IH}}{4\left(\text{SF} - 2\,\text{DE}\right)} \right\rceil \left(\text{RDD} + 4\right),\; 0\right)
$$

4. **Tiempo Total en el Aire del Paquete ($\text{ToA}$):**

$$
\text{ToA} = T_{\text{preamble}} + N_{\text{payload}} \cdot T_{\text{sym}}
$$

Donde:
- $\text{PL}$: tamaño de la carga útil en bytes ($\text{B}$).
- $\text{CRC} \in \{0, 1\}$: `1` cuando el `CRC-16` de hardware está habilitado (siempre `1` en telemetría confiable).
- $\text{IH} \in \{0, 1\}$: `0` cuando la cabecera explícita (*Explicit Header*) está activa; `1` en cabecera implícita.
- $\text{DE} \in \{0, 1\}$: *Low Data Rate Optimization*; **obligatoriamente $\text{DE} = 1$ cuando $T_{\text{sym}} \ge 16\text{ ms}$** (p. ej. `SF11` y `SF12` a `125 kHz`), pues reduce 2 bits por bloque para evitar que la deriva térmica del cristal de cuarzo (`XTAL` de `32 MHz`) desplace la frecuencia más de medio bin durante un símbolo tan largo [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
- $\text{RDD} \in \{1, 2, 3, 4\}$: bits de redundancia `FEC` (`RDD = 1` para $\text{CR} = 4/5$).

#### Ejemplo Numérico Comparativo Real: Enviando `36 Bytes` de Telemetría Semilla (`SF7` vs `SF10` vs `SF12` a `BW = 125 kHz`)

Calculemos el `ToA` y el gasto energético exacto al transmitir la estructura **`TelemetryPayload` de `PL = 36 bytes`** de Semilla con $BW = 125\,000\text{ Hz}$, $N_{\text{pre}} = 8$, $\text{CRC} = 1$, $\text{IH} = 0$, $\text{RDD} = 1$ ($\text{CR} = 4/5$) y potencia `PA_BOOST = +20 dBm` ($I_{\text{TX}} = 120\text{ mA}$ sobre `+3.30 V` $\implies P_{\text{DC}} = 0.396\text{ W}$). Nota que el término constante del numerador vale $8(36) + 28 + 16(1) - 20(0) = \mathbf{332}$:

1. **Caso `SF = 7` (Corto/medio alcance rápido, $\text{DE} = 0$):**
   - $T_{\text{sym}} = \frac{2^7}{125\,000} = \frac{128}{125\,000} = \mathbf{1.024\text{ ms}}$; $T_{\text{preamble}} = 12.25 \times 1.024 = \mathbf{12.544\text{ ms}}$.
   - $N_{\text{payload}} = 8 + \left\lceil \frac{332 - 28}{4(7 - 0)} \right\rceil (1 + 4) = 8 + \lceil 10.857 \rceil \times 5 = 8 + 11 \times 5 = \mathbf{63\text{ símbolos}}$.
   - $\text{ToA}_{\text{SF7}} = 12.544\text{ ms} + 63 \times 1.024\text{ ms} = \mathbf{77.056\text{ ms}}$. Energía DC por paquete: $E_{\text{TX}} = 0.396\text{ W} \times 0.077056\text{ s} = \mathbf{30.51\text{ mJ}}$.

2. **Caso `SF = 10` (Enlace inter-comunitario medio-largo, $\text{DE} = 0$):**
   - $T_{\text{sym}} = \frac{1024}{125\,000} = \mathbf{8.192\text{ ms}}$; $T_{\text{preamble}} = 12.25 \times 8.192 = \mathbf{100.352\text{ ms}}$.
   - $N_{\text{payload}} = 8 + \left\lceil \frac{332 - 40}{4(10 - 0)} \right\rceil \times 5 = 8 + \lceil 7.30 \rceil \times 5 = 8 + 8 \times 5 = \mathbf{48\text{ símbolos}}$.
   - $\text{ToA}_{\text{SF10}} = 100.352\text{ ms} + 48 \times 8.192\text{ ms} = \mathbf{493.568\text{ ms}}$. Energía DC: $\mathbf{195.45\text{ mJ}}$.

3. **Caso `SF = 12` (Alcance extremo de montaña a montaña, $T_{\text{sym}} = 32.768\text{ ms} \ge 16\text{ ms} \implies \text{DE} = 1$):**
   - $T_{\text{preamble}} = 12.25 \times 32.768 = \mathbf{401.408\text{ ms}}$.
   - $N_{\text{payload}} = 8 + \left\lceil \frac{332 - 48}{4(12 - 2)} \right\rceil \times 5 = 8 + \left\lceil \frac{284}{40} \right\rceil \times 5 = 8 + \lceil 7.10 \rceil \times 5 = \mathbf{48\text{ símbolos}}$.
   - $\text{ToA}_{\text{SF12}} = 401.408\text{ ms} + 48 \times 32.768\text{ ms} = \mathbf{1974.272\text{ ms}\text{ (1.974 s)}}$. Energía DC: $\mathbf{781.81\text{ mJ}}$.

| Configuración (`PL = 36 B`, `BW = 125 kHz`, `CR = 4/5`) | $T_{\text{sym}}$ | `DE` | Símbolos Totales ($12.25 + N_{\text{pay}}$) | Tiempo en el Aire (`ToA`) | Sensibilidad `SX1276` [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | Energía por Paquete (`+20 dBm`) | Observación Regulatoria `FCC 15.247` [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) |
|---|---|---|---|---|---|---|---|
| **`SF7`** | `1.024 ms` | `0` | `75.25` | **`77.06 ms`** (`1.0×`) | `-123 dBm` (`SNR -7.5 dB`) | **`30.5 mJ`** | Cumple holgadamente `< 400 ms` *dwell time* FHSS. |
| **`SF10`** | `8.192 ms` | `0` | `60.25` | **`493.57 ms`** (`6.4×`) | `-132 dBm` (`SNR -15.0 dB`) | **`195.5 mJ`** | Supera `400 ms` a `125 kHz` (usar `SF9` o `BW=250/500 kHz` en modo DTS). |
| **`SF12`** | `32.768 ms` | `1` | `60.25` | **`1974.27 ms`** (`25.6×`) | `-136 dBm` (`SNR -20.0 dB`) | **`781.8 mJ`** | **`25.6×` más gasto energético**; reservar solo para alertas SOS extremas o `BW=500 kHz`. |

Esta tabla demuestra numéricamente una lección fundamental de telecomunicaciones: **"poner `SF12` por defecto porque llega más lejos" es un grave error de ingeniería**, pues ocupa el espectro casi **2 segundos completos por paquete**, gasta **`25.6 veces` más energía** y viola el *dwell time* de `400 ms` de salto de frecuencia en `902–928 MHz` si no se ensancha el ancho de banda a `500 kHz` (modo híbrido/DTS).

### 4.7.3 Teoría de Líneas de Transmisión a `50 Ω`, Coeficiente de Reflexión $\Gamma$, `VSWR` y Protección del `PA_BOOST`

A `915 MHz`, la longitud de onda en espacio libre es $\lambda_0 = \frac{c}{f} = \frac{2.9979 \times 10^8\text{ m/s}}{9.15 \times 10^8\text{ Hz}} = \mathbf{32.76\text{ cm}}$, por lo que un monopolo resonante de cuarto de onda sobre el plano de tierra del PCB mide $\frac{\lambda_0}{4} = \mathbf{8.19\text{ cm}}$ (enrollado compactamente en la antena helicoidal `ANT1` de tu módulo `SX1276`) [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

La red de acoplamiento LC de salida del amplificador **`PA_BOOST`** del `SX1276` está conjugadamente adaptada a una impedancia característica estándar **$Z_0 = 50\text{ }\Omega$** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Cuando una onda electromagnética incidente de amplitud compleja $V^+$ llega al pad `ANT` terminado en una impedancia de carga $Z_L$, las condiciones de frontera de tensión y corriente obligan a que se refleje hacia el interior del chip una onda regresiva $V^- = \Gamma V^+$ gobernada por el **Coeficiente de Reflexión Complejo $\Gamma$** y la **Relación de Onda Estacionaria de Voltaje (`VSWR`, *Voltage Standing Wave Ratio*)** [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
\Gamma = \frac{Z_L - Z_0}{Z_L + Z_0}, \qquad \text{VSWR} = \frac{1 + |\Gamma|}{1 - |\Gamma|}, \qquad \frac{P_{\text{rad}}}{P_{\text{inc}}} = 1 - |\Gamma|^2
$$

#### Demostración Cuantitativa: Por qué Transmitir a `+20 dBm` sin Antena Perforará el Transistor de Salida `PA_BOOST`

Cuando el `SX1276` transmite a potencia máxima $+20\text{ dBm} = 100\text{ mW} = 0.100\text{ W}$ sobre una línea adaptada $Z_0 = 50\text{ }\Omega$, la onda viajera saliente tiene una amplitud eficaz y pico de:

$$
V_{\text{rms}}^+ = \sqrt{P_{\text{inc}} \cdot Z_0} = \sqrt{0.100\text{ W} \times 50\text{ }\Omega} = 2.236\text{ V}_{\text{rms}} \implies V_{\text{pico}}^+ = \sqrt{2}\,V_{\text{rms}}^+ = \mathbf{3.162\text{ V}_{\text{pico}}}
$$

Comparemos ahora los dos escenarios físicos en el pad `ANT`:

1. **Con la antena `ANT1` de `915 MHz` correctamente soldada ($Z_L \approx 50\text{ }\Omega$, o antena real con $\text{VSWR} = 1.5 \implies |\Gamma| = 0.20$):**
   - En adaptación ideal ($\Gamma = 0$, $\text{VSWR} = 1.0$): el `100 %` de los `100 mW` escapa al aire (con $\text{VSWR} = 1.5$, se irradia $1 - 0.20^2 = \mathbf{96\text{ \%}}$ de la potencia y solo rebota el `4 %`). El drenador del transistor RF ve una excursión controlada alrededor de su polarización de `3.3 V`.
2. **Sin antena soldada en el pad `ANT` (circuito abierto, $Z_L \to \infty$):**

$$
\Gamma = \lim_{Z_L \to \infty} \frac{Z_L - 50}{Z_L + 50} = \mathbf{+1.00}, \qquad \text{VSWR} \to \infty, \qquad P_{\text{rad}} = 1 - 1^2 = \mathbf{0\text{ mW}}
$$

   - **El `100 %` de los `100 mW` rebota en fase ($\Gamma = +1$) hacia adentro del silicio**, superponiéndose constructivamente con la onda saliente y generando en los antinodos una **onda estacionaria con el DOBLE de tensión pico**:

$$
V_{\max(\text{abierto})} = V_{\text{pico}}^+ \left(1 + |\Gamma|\right) = 3.162\text{ V} \times (1 + 1) = \mathbf{6.325\text{ V}_{\text{pico}}}
$$

   Sumada a la polarización DC de `3.30 V`, la cresta instantánea de RF supera los **`9.6 V` pico** sobre el diminuto transistor CMOS/LDMOS de salida del `SX1276` (cuya hoja de datos especifica tensión máxima absoluta de suministro $V_{DD(\max)} = 3.7\text{ V}$ [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), provocando ruptura por avalancha / perforación del óxido de compuerta y disipación térmica concentrada de los `100 mW` reflejados dentro de micras cuadradas de silicio. Por ello, **soldar `ANT1` en el pad `ANT` es siempre el paso número uno antes de aplicar alimentación al módulo `SX1276`**.

---

[&larr; Capítulo 3: Disección del Código](./Capitulo_03_Diseccion_Completa_del_Codigo.md) · [Volver al Índice Maestro](./README.md) · [Capítulo 5: Esquemáticos IEEE y Montaje &rarr;](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md)
