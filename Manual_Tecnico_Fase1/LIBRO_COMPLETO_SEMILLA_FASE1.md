<a id="indice-general"></a>
# LIBRO TÉCNICO DE INGENIERÍA — PROYECTO SEMILLA (FASE I · v3.3)

**Volumen Único de Lectura Continua: Física de Radiofrecuencia, Redes de Malla sin Nodo Maestro, Criptografía `AES-256-GCM`, Sistemas en Tiempo Real `FreeRTOS`, Electrónica de Potencia/Analógica/RF, Esquemáticos `IEEE Std 315` y 30 Fuentes Primarias Verificadas**  
**Universidad Rafael Landívar (URL), Guatemala — Ingeniería Electrónica (Evolución Post-CONESCAPAN 2026)**

> [!TIP]
> **Modo de Lectura Continua:** Este archivo reúne en un solo documento `.md` la totalidad de los **5 Capítulos expandidos** y las **4 Hojas Esquemáticas `IEEE Std 315`** para que puedas leer, buscar (`Ctrl+F` / `Cmd+F`) y saltar a cualquier ecuación o referencia bibliográfica `[1]..[30]` sin cambiar de página en GitHub. Si prefieres abrir un capítulo por separado, vuelve al [Índice por Capítulos (`README.md`)](./README.md).

---

## Índice General Interactivo

- [**Capítulo 1 — Física Electromagnética de Radiofrecuencia, Teoría de Decibelios, Propagación Real y Arquitectura de Malla Sin Maestro `ESP-NOW`**](#cap1)
  - [1.1 Física Electromagnética de la Radiación y Cómo se Escoge la Frecuencia de un Sistema Inalámbrico](#sec-1-1)
  - [1.2 Teoría Completa de Decibelios (`dB`, `dBm`, `dBW`, `dBi`, `dBd`) y Cascada de Potencias](#sec-1-2)
  - [1.3 Física de la Atenuación: Los 6 Fenómenos por los que Cae un Enlace y Cómo Mejorarlo en Campo](#sec-1-3)
  - [1.4 Modulación `802.11b DSSS 1 Mbps` (Secuencia Barker de 11 Chips) y Estimación Matemática de Distancia en Metros](#sec-1-4)
  - [1.5 Anatomía Completa de un Paquete en el Aire: Desde el Preámbulo Físico `802.11` hasta los Bytes de Semilla](#sec-1-5)
  - [1.6 Cómo Funciona Exactamente una Red de Malla SIN Nodo Maestro (*Masterless Peer-to-Peer Mesh*)](#sec-1-6)
  - [1.7 Planificación Estricta de Calidad de Servicio (`QoS`) y Métricas Cuantitativas de Red (`PDR`, `RTT`, `Jitter`)](#sec-1-7)
- [**Capítulo 2 — Criptografía Aplicada (`AES-256-GCM`), Física de Memorias (`SRAM`, `PSRAM`, `Flash`, `FAT32`) y Coexistencia `Bluetooth BLE`**](#cap2)
  - [2.1 Modelo de Amenazas en Redes Inalámbricas Abiertas y Fundamentos desde Lógica Digital (`XOR`)](#sec-2-1)
  - [2.2 Funciones *Hash* Criptográficas y No Criptográficas (`SHA-256` vs `FNV-1a`)](#sec-2-2)
  - [2.3 Teoría y Funcionamiento Interno de `AES-256-GCM` (`FIPS 197` + `SP 800-38D`) y `TRNG` en Silicio](#sec-2-3)
  - [2.4 Seguridad Física y de Firmware en el `ESP32-S3`: *Rate-Limiting*, `OTA` Autenticado y `eFuses`](#sec-2-4)
  - [2.5 Física Electrónica de las 4 Memorias del Nodo (`6T SRAM`, `1T1C PSRAM`, `NOR Flash`, `NAND FAT32`)](#sec-2-5)
  - [2.6 Radiofísica y Protocolo `Bluetooth Low Energy (BLE 5.0)` y Coexistencia en Una Sola Antena](#sec-2-6)
- [**Capítulo 3 — Disección Completa del Software: C++ Embebido, `FreeRTOS` Dual-Core, Maestro `ESP32-S3`, Esclavo `ATmega328P` y App Móvil**](#cap3)
  - [3.1 Fundamentos Profundos de C++ Embebido y Arquitectura de Memoria (`ESP32-S3` vs `ATmega328P`)](#sec-3-1)
  - [3.2 Ingeniería de Sistemas Operativos en Tiempo Real (`FreeRTOS`) en Doble Núcleo (`Xtensa LX7`)](#sec-3-2)
  - [3.3 Disección Completa Archivo por Archivo del Maestro `Semilla_v2_ESPNOW/` (Los 14 Módulos)](#sec-3-3)
  - [3.4 Disección Completa del Firmware Esclavo `Semilla_Sensor_Nano/Semilla_Sensor_Nano.ino` (`ATmega328P 5 V`)](#sec-3-4)
  - [3.5 Disección de `Semilla_App/` y Empaquetado `GZIP` en `PROGMEM`](#sec-3-5)
  - [3.6 Guía Maestra de Modificación y Expansión Paso a Paso (5 Recetas Prácticas con Código Real)](#sec-3-6)
- [**Capítulo 4 — Electrónica Profunda: Electroquímica, Potencia Conmutada (`Boost` vs `LDO`), Física `I²C`, `MOSFET BSS138`, `ADC SAR` + *Oversampling* y Radio `LoRa 915 MHz`**](#cap4)
  - [4.1 Electroquímica, Modelo Equivalente de Thévenin y Protección `BMS 1S` de la Celda `Li-Po 4000 mAh`](#sec-4-1)
  - [4.2 Electrónica de Potencia Conmutada Profunda: El Convertidor *Boost* Síncrono `Injoinic IP5310` (`TI SLVA372D` + Datasheet `IP5310`)](#sec-4-2)
  - [4.3 Regulación Lineal `LDO` (`AMS1117-3.3`) y Física de Impedancia en Frecuencia del Desacoplo (`100 µF` + `100 nF`)](#sec-4-3)
  - [4.4 Física Eléctrica y Temporal del Bus `I²C` (`NXP UM10204`)](#sec-4-4)
  - [4.5 Análisis Transitorio de los 3 Estados del Traductor Bidireccional `MOSFET BSS138` (`NXP AN97055 / AN10441` y `onsemi BSS138`)](#sec-4-5)
  - [4.6 Matriz de Compuertas de Transmisión CMOS (`TCA9548A`), `ADC SAR` de 10 Bits + Teoría de *Oversampling* (`Microchip AVR121`) y Protocolo `Semilla-Bus`](#sec-4-6)
  - [4.7 Transceptor Sub-GHz `Semtech SX1276` (`915 MHz`), Tiempo en el Aire (`Semtech AN1200.22`) y Física de Líneas de Transmisión (`VSWR`)](#sec-4-7)
- [**Capítulo 5 — Curso de Esquemáticos `IEEE Std 315`, Diagramas de Flujo, Guía de Montaje en Laboratorio y Bibliografía Verificable**](#cap5)
  - [5.1 Curso Completo de Lectura de Diagramas Esquemáticos bajo Norma `IEEE Std 315 / ANSI Y32.2`](#sec-5-1)
  - [5.2 Los 5 Diagramas de Flujo Lógicos Completos de Software y Hardware (`Semilla v3.3`)](#sec-5-2)
  - [5.3 Las 4 Hojas Esquemáticas Vectoriales bajo Norma `IEEE Std 315` (Recorrido Nodo por Nodo y Malla por Malla)](#sec-5-3)
  - [5.4 Tablas Maestras de Conexión Pin-a-Pin y Lista Consolidada de Materiales (`BOM`)](#sec-5-4)
  - [5.5 Protocolo de Laboratorio de Ingeniería: Soldadura, Puesta en Marcha (*Bring-Up*) en 5 Etapas, Prueba `Loopback` y Diagnóstico](#sec-5-5)
  - [5.6 Bibliografía Técnica Primaria y Fuentes Verificables (`[1]` a `[30]` en Formato `IEEE`)](#sec-5-6)

---

<a id="cap1"></a>

# Capítulo 1 — Física Electromagnética de Radiofrecuencia, Teoría de Decibelios, Propagación Real y Arquitectura de Malla Sin Maestro `ESP-NOW`


---

> **Propósito formativo de este capítulo:** En la ingeniería electrónica aplicada a telecomunicaciones rurales, copiar una librería inalámbrica sin comprender qué ocurre en el espacio físico entre dos antenas conduce inevitablemente a enlaces intermitentes, colisiones invisibles y redes que colapsan apenas llueve o se apaga un nodo. Este capítulo desarrolla desde los primeros principios de las ecuaciones de Maxwell hasta las líneas exactas de C++ y JavaScript de **Semilla `v3.3`**: cómo nace una onda electromagnética, bajo qué criterios regulatorios y físicos un ingeniero escoge la frecuencia portadora en Guatemala, la matemática completa de los decibelios, los seis fenómenos físicos que tumban un enlace de radio en campo (con su protocolo de diagnóstico e intervención), la anatomía byte por byte de una trama `IEEE 802.11 / ESP-NOW` en el aire y la teoría algorítmica que permite a nuestra red operar sin un solo nodo maestro (*Masterless Peer-to-Peer Mesh*).

---

<a id="sec-1-1"></a>

## 1.1 Física Electromagnética de la Radiación y Cómo se Escoge la Frecuencia de un Sistema Inalámbrico

### 1.1.1 De electrones acelerados en el cobre a campos acoplados $\vec{E}$ y $\vec{B}$ en el espacio

En un circuito de corriente continua (`DC`), los electrones libres derivan a velocidad constante por una pista de cobre: alrededor del conductor existe un campo eléctrico estático $\vec{E}$ y un campo magnético estático $\vec{B}$, pero la energía permanece confinada alrededor del cable y **no se desprende al espacio**. Para que exista radiación electromagnética es indispensable **acelerar y desacelerar cargas eléctricas** a muy alta frecuencia [[25]](#referencias-bibliograficas).

Cuando la etapa de potencia de radiofrecuencia (`PA`, *Power Amplifier*) interna del `ESP32-S3` inyecta en su pin `LNA_IN` una corriente sinusoidal que invierte su sentido $2.437 \times 10^9$ veces por segundo (`2437 MHz`, Canal 6), los electrones en la pista metálica de la antena sufren aceleraciones intensas ($\partial \vec{J} / \partial t \neq 0$). De acuerdo con las leyes de **Faraday-Maxwell** y **Ampère-Maxwell** en un medio sin cargas libres:

$$
\nabla \times \vec{E} = -\frac{\partial \vec{B}}{\partial t}, \qquad \nabla \times \vec{H} = \varepsilon \frac{\partial \vec{E}}{\partial t}
$$

donde $\vec{E}$ es la intensidad de campo eléctrico $[\text{V/m}]$, $\vec{H} = \vec{B}/\mu$ es la intensidad de campo magnético $[\text{A/m}]$, $\varepsilon = \varepsilon_r \varepsilon_0$ es la permitividad eléctrica del medio $[\text{F/m}]$ y $\mu = \mu_r \mu_0$ es su permeabilidad magnética $[\text{H/m}]$. Esta pareja de ecuaciones diferenciales acopladas revela el mecanismo físico de una onda de radio:
1. La corriente alterna sobre el metal de la antena crea un campo magnético variable en el tiempo ($\partial \vec{B}/\partial t$).
2. Ese campo magnético cambiante induce en el espacio vecino un campo eléctrico rotacional ($\vec{E}$).
3. A su vez, ese campo eléctrico variable ($\partial \vec{E}/\partial t$, la *corriente de desplazamiento* de Maxwell) engendra un nuevo campo magnético un paso más adelante, desprendiéndose del conductor como una perturbación autosostenida donde $\vec{E} \perp \vec{H}$ y ambos son perpendiculares a la dirección de propagación $\hat{k}$ [[25]](#referencias-bibliograficas).

En el vacío (y con excelente aproximación en el aire seco troposférico, donde $\varepsilon_r \approx 1.0006$ y $\mu_r \approx 1$), las constantes universales fijan tanto la **velocidad de fase ($c$)** como la **impedancia intrínseca del espacio libre ($\eta_0$)**:

$$
c = \frac{1}{\sqrt{\mu_0 \varepsilon_0}} \approx 2.9979 \times 10^8\text{ m/s}, \qquad \eta_0 = \frac{|\vec{E}|}{|\vec{H}|} = \sqrt{\frac{\mu_0}{\varepsilon_0}} = \sqrt{\frac{4\pi \times 10^{-7}\text{ H/m}}{8.8542 \times 10^{-12}\text{ F/m}}} \approx 376.73\text{ }\Omega \approx 377\text{ }\Omega
$$

> **Significado físico de $\eta_0 \approx 377\text{ }\Omega$ para el diseñador electrónico:** Dentro de la placa de circuito impreso (`PCB`), la potencia de RF sale del chip por una línea de transmisión microstrip diseñada a una impedancia característica de **$Z_0 = 50\text{ }\Omega$** [[4]](#referencias-bibliograficas). El espacio abierto, en cambio, presenta a las ondas planas una impedancia de **$377\text{ }\Omega$**. **Una antena no es un simple pedazo de alambre:** es un **transformador electromagnético de impedancias** y modos guiados a modos radiados que adapta los $50\text{ }\Omega$ del circuito electrónico a los $377\text{ }\Omega$ del aire sin que la energía rebote de regreso hacia el transmisor [[25]](#referencias-bibliograficas).

La distancia espacial que recorre un frente de onda durante un período completo de oscilación ($T = 1/f$) define la **longitud de onda ($\lambda$)**:

$$
\lambda = v_p \cdot T = \frac{c}{f \sqrt{\varepsilon_r}} \approx \frac{c}{f} \quad (\text{en el aire})
$$

donde $\lambda$ se expresa en metros $[\text{m}]$, $c \approx 2.9979 \times 10^8\text{ m/s}$ y $f$ es la frecuencia portadora en hercios $[\text{Hz}]$. Para las dos bandas que coexisten en la arquitectura de hardware de **Semilla**:

1. **Malla local `ESP-NOW`, `SoftAP Wi-Fi` y `BLE` en Canal 6 ($f_c = 2437\text{ MHz} = 2.437 \times 10^9\text{ Hz}$):**

$$
\lambda_{2437} = \frac{2.9979 \times 10^8\text{ m/s}}{2.437 \times 10^9\text{ Hz}} = 0.12302\text{ m} = \mathbf{12.30\text{ cm}}
$$

2. **Enlace troncal Sub-GHz `LoRa Semtech SX1276` ($f_c = 915\text{ MHz} = 9.15 \times 10^8\text{ Hz}$):**

$$
\lambda_{915} = \frac{2.9979 \times 10^8\text{ m/s}}{9.15 \times 10^8\text{ Hz}} = 0.32764\text{ m} = \mathbf{32.76\text{ cm}}
$$

### 1.1.2 Campo Cercano (*Near-Field*) vs. Campo Lejano (*Far-Field* de Fraunhofer)

El espacio alrededor de cualquier antena de dimensión máxima $D$ $[\text{m}]$ no se comporta igual a un milímetro que a diez metros. Según la teoría clásica de antenas de Balanis [[25]](#referencias-bibliograficas), existen tres regiones concéntricas definidas por la **distancia de Fraunhofer ($d_f$)**:

$$
d_f = \frac{2 D^2}{\lambda}
$$

*(sujeta además a las condiciones geométricas $d_f \gg D$ y $d_f \gg \lambda / (2\pi)$ para antenas eléctricamente pequeñas)*.

- **Campo cercano reactivo ($r < 0.62\sqrt{D^3/\lambda}$ o $r < \lambda / 2\pi$):** A `2437 MHz`, $\lambda / (2\pi) \approx \mathbf{1.96\text{ cm}}$. En esos primeros `~2 cm` alrededor de la antena impresa del `ESP32-S3-WROOM-1`, predomina energía reactiva almacenada (capacitiva e inductiva) que oscila de ida y vuelta entre el espacio y el cobre sin radiarse. **Implicación crítica de montaje:** Si pegas una batería Li-Ion, un tornillo de acero, un disipador o el plano de tierra del PCB principal a menos de `1.5–2.0 cm` de la antena del módulo [[4]](#referencias-bibliograficas), alteras directamente su capacitancia reactiva, **desintonizas su frecuencia de resonancia** y desperdicias entre `10 dB` y `20 dB` de potencia antes siquiera de salir al aire.
- **Campo cercano radiante o región de Fresnel ($\lambda/2\pi < r < d_f$):** Predomina ya la energía radiada, pero la forma angular del haz todavía depende de la distancia $r$.
- **Campo lejano o región de Fraunhofer ($r \ge \max(d_f, \lambda)$):** Para la antena `MIFA` del `ESP32-S3` ($D \approx 1.8\text{ cm}$, $d_f = 2(0.018)^2/0.123 \approx 0.53\text{ cm}$, dominada por la cota física $r > \lambda = 12.3\text{ cm}$) y para un dipolo `915 MHz` de media onda ($D = \lambda/2 = 16.38\text{ cm} \implies d_f = 2(0.1638)^2/0.3276 = \mathbf{16.38\text{ cm}}$), a partir de `~20–50 cm` las ondas son localmente planas ($\vec{E} \perp \vec{H}$ en fase, $|\vec{E}|/|\vec{H}| = 377\text{ }\Omega$) y la densidad de potencia decae rigurosamente con $1/d^2$. Todas las ecuaciones de enlace inalámbrico (Friis, `FSPL`, `RSSI`) son válidas únicamente en **campo lejano** [[6]](#referencias-bibliograficas), [[21]](#referencias-bibliograficas).

---

### 1.1.3 ¿Cómo escoge un ingeniero electrónico la frecuencia? Regulación `ISM` en Guatemala (UIT Región 2 y `47 CFR § 15.247`)

Un error común en proyectos estudiantiles es comprar módulos de radio en tiendas internacionales fijándose únicamente en el precio (por ejemplo, módulos baratos de `433 MHz` o `868 MHz`) sin verificar la **atribución legal del espectro radioeléctrico**. El espectro es un bien público finito administrado globalmente por la **Unión Internacional de Telecomunicaciones (`UIT / ITU`)**, que divide el planeta en tres regiones regulatorias:
- **Región 1:** Europa, África y Medio Oriente (donde `433.05–434.79 MHz` y `868 MHz` son bandas libres de corto alcance).
- **Región 2:** **Todo el continente americano, incluyendo Guatemala** (administrado localmente por la Superintendencia de Telecomunicaciones, `SIT`, armonizada técnicamente con la normativa norteamericana **`FCC Title 47 CFR Part 15`**) [[24]](#referencias-bibliograficas).
- **Región 3:** Asia-Pacífico.

En Guatemala y el resto de la **Región 2**, operar un transmisor sin comprar una concesión estatal multimillonaria exige trabajar dentro de las bandas **`ISM`** (*Industrial, Scientific and Medical*) de uso libre bajo las reglas técnicas de espectro ensanchado y modulación digital de **`47 CFR § 15.247`** [[24]](#referencias-bibliograficas):

1. **¿Por qué descartamos `433 MHz` y `868 MHz` para Semilla en Guatemala?**
   - `868 MHz` en América choca directamente con bandas celulares comerciales licitadas (`Cellular 850 MHz / Band 5`): transmitir ahí es ilegal y causa interferencia celular.
   - `433.92 MHz` **no es una banda ISM de alta potencia en la Región 2**; en América cae bajo `47 CFR § 15.231` (mandos de portones y telemetría esporádica), que prohíbe transmisiones continuas de datos, limita la potencia de campo a niveles minúsculos ($\sim -10\text{ a }0\text{ dBm}$ efectivos) e impone silencios obligatorios entre paquetes.
2. **Las dos bandas `ISM` legítimas elegidas en la arquitectura Semilla (`47 CFR § 15.247`)** [[24]](#referencias-bibliograficas):
   - **Banda Sub-GHz `902–928 MHz` (centro en `915 MHz`, ancho total `26 MHz`):** Reservada en nuestra PCB mediante el bus `FSPI` exclusivo (`GPIO 10..14` + `DIO0 = GPIO 9` en `config.h`) para el transceptor **`Semtech SX1276 LoRa`** [[14]](#referencias-bibliograficas) en enlaces troncales entre comunidades o valles agrícolas.
   - **Banda `2400–2483.5 MHz` (`2.4 GHz`, ancho total `83.5 MHz`):** Empleada por el **`ESP32-S3`** para nuestra malla instantánea **`ESP-NOW`**, el portal **`SoftAP Wi-Fi`** de respaldo y el puente **`Bluetooth Low Energy (BLE)`** hacia teléfonos móviles [[3]](#referencias-bibliograficas), [[4]](#referencias-bibliograficas), [[26]](#referencias-bibliograficas).
   - En ambas bandas, `47 CFR § 15.247(b)` permite hasta **`1 W` (`+30 dBm`)** de potencia máxima conducida al conector de antena y hasta **`4 W` (`+36 dBm EIRP`)** con antenas omnidireccionales de hasta `6 dBi` cuando se utiliza modulación digital de ancho $\ge 500\text{ kHz}$ o salto de frecuencia (`FHSS`) [[24]](#referencias-bibliograficas). Con los **`+19.5 dBm` (`89.1 mW`)** del `ESP32-S3` y los **`+20 dBm` (`100 mW`)** del `SX1276`, Semilla opera con amplio margen dentro de la ley guatemalteca e internacional.

---

### 1.1.4 El Triángulo Físico de Compromiso al Elegir Frecuencia

Una vez dentro de las bandas legales, ¿por qué no existe una "frecuencia perfecta" que sirva para todo? Porque las leyes de la física imponen un **triángulo irreducible de compromiso** entre tres variables fundamentales:

#### Vértice 1 — Dimensiones físicas de una antena resonante eficiente ($\lambda / 4$)
Para que un monopolo o antena plegada irradie con alta eficiencia ($\eta_{\text{rad}} > 70\%$) sin requerir redes de adaptación con pérdidas óhmicas severas (límite fundamental de Chu-Wheeler [[25]](#referencias-bibliograficas)), su longitud eléctrica debe ser del orden de un cuarto de longitud de onda ($\lambda / 4$):
- A **`2437 MHz`**: $\lambda / 4 = 12.30\text{ cm} / 4 = \mathbf{3.08\text{ cm}}$. Al plegarse en meandros sobre fibra de vidrio `FR-4` ($\varepsilon_{\text{eff}} > 1$), cabe completa en un área impresa de apenas **`18 mm × 6 mm`** en el borde del módulo `ESP32-S3-WROOM-1` [[4]](#referencias-bibliograficas), costo cero y cero conectores mecánicos que se oxiden en el trópico.
- A **`915 MHz`**: $\lambda / 4 = 32.76\text{ cm} / 4 = \mathbf{8.19\text{ cm}}$ (o un dipolo completo $\lambda / 2 = \mathbf{16.38\text{ cm}}$), lo que obliga a usar un látigo externo (`SMA / IPEX`) o resorte helicoidal dedicado en el módulo `SX1276`.

#### Vértice 2 — Ancho de Banda Disponible y Teorema de Capacidad de Canal de Shannon-Hartley (1948)
En su artículo fundacional de la teoría de la información [[22]](#referencias-bibliograficas), Claude Shannon demostró que la tasa máxima de información libre de errores $C$ $[\text{bits/s}]$ que puede atravesar un canal de ancho de banda $B$ $[\text{Hz}]$ perturbado por ruido blanco gaussiano aditivo (`AWGN`) con relación señal a ruido lineal $\text{SNR} = S/N$ es:

$$
C = B \cdot \log_2\left(1 + \frac{S}{N}\right)
$$

Observa la asimetría matemática entre $B$ (fuera del logaritmo, crecimiento **lineal**) y $S/N$ (adentro del logaritmo, crecimiento **logarítmico**):
- **En `2.4 GHz` (`83.5 MHz` de espectro libre):** Podemos asignar un canal ancho de **`B = 20 MHz`** (Canal 6: `2427–2447 MHz`). Incluso con una señal débil donde $\text{SNR} = 1$ ($0\text{ dB}$, señal igual al ruido), la capacidad teórica de Shannon sigue siendo $C = 20 \times 10^6 \cdot \log_2(1 + 1) = \mathbf{20\text{ Mbps}}$! Por eso en `2.4 GHz` nuestro `ESP32-S3` transmite tramas `ESP-NOW` de `222 bytes` a **`1 Mbps`** en apenas `~2 ms` de tiempo en el aire, sirve páginas web/JSON completas por `SoftAP` y mantiene un enlace interactivo `BLE` con un teléfono inteligente simultáneamente.
- **En `915 MHz` (`26 MHz` de espectro libre con `LoRa CSS`):** Para alcanzar varios kilómetros con solo `100 mW`, `LoRa` reduce drásticamente el ancho de banda del canal a **`B = 125 kHz`** ($160$ veces más angosto que Wi-Fi) para recortar el ruido térmico que entra al receptor en $10\log_{10}(20\,\text{MHz}/125\,\text{kHz}) = \mathbf{22.0\text{ dB}}$, y esparce cada símbolo con factores `SF7..SF12` [[14]](#referencias-bibliograficas), [[27]](#referencias-bibliograficas). A cambio, su tasa binaria cae a **`0.3–5.5 kbps`** (un paquete de `222 bytes` a `SF12 / 125 kHz` tardaría más de **`4 segundos`** en el aire, haciendo inviable servir una interfaz interactiva multiusuario o `BLE` al celular).

#### Vértice 3 — Apertura efectiva de captura y penetración en obstáculos y vegetación
Como demostraremos rigurosamente en la Sección 1.3, cuanto menor es la frecuencia (mayor $\lambda$), mayor es el área física de captura $A_e \propto \lambda^2$ de una antena resonante, mayor es su capacidad de difractarse alrededor de colinas y menor es su absorción dieléctrica en muros de concreto y follaje húmedo [[6]](#referencias-bibliograficas), [[21]](#referencias-bibliograficas), [[23]](#referencias-bibliograficas).

| Parámetro de Ingeniería | `433.92 MHz` (Sub-GHz) | `915 MHz` (`LoRa SX1276`) | `2.4 GHz` (`ESP-NOW` Canal 6) | `5.8 GHz` (`Wi-Fi 5 GHz`) |
|---|---|---|---|---|
| **Estatus legal en Guatemala (UIT Región 2)** | **Restringido** (`§ 15.231`, baja potencia, *duty cycle* severo) | **Banda `ISM` Libre** (`47 CFR § 15.247`, `902–928 MHz`) [[24]](#referencias-bibliograficas) | **Banda `ISM` Libre** (`47 CFR § 15.247`, `2400–2483.5 MHz`) [[24]](#referencias-bibliograficas) | **Banda `ISM / U-NII` Libre** (`5725–5850 MHz`) [[24]](#referencias-bibliograficas) |
| **Longitud de onda ($\lambda$ en aire)** | $69.09\text{ cm}$ | $32.76\text{ cm}$ | $12.30\text{ cm}$ ($2437\text{ MHz}$) | $5.17\text{ cm}$ ($5800\text{ MHz}$) |
| **Monopolo resonante ($\lambda / 4$)** | $17.27\text{ cm}$ (antena larga) | $8.19\text{ cm}$ (látigo/helicoidal) | $3.08\text{ cm}$ (cabe en PCB `WROOM-1`) | $1.29\text{ cm}$ (muy compacta) |
| **Ancho de banda total de la banda** | $1.74\text{ MHz}$ (en Región 1) | $26.0\text{ MHz}$ | $83.5\text{ MHz}$ | $125.0\text{ MHz}$ |
| **Ancho de canal típico ($BW$)** | $125\text{–}250\text{ kHz}$ | $125\text{–}500\text{ kHz}$ | $20\text{ MHz}$ (`802.11b`) / $2\text{ MHz}$ (`BLE`) | $20\text{–}80\text{ MHz}$ (`OFDM`) |
| **Tasa de datos típica** | $0.3\text{–}10\text{ kbps}$ | $0.3\text{–}37.5\text{ kbps}$ [[14]](#referencias-bibliograficas) | **`1 Mbps`** (`ESP-NOW` largo alcance) a `54 Mbps` | $6\text{–}433+\text{ Mbps}$ |
| **`FSPL` a $d = 50\text{ m}$ (espacio libre)** | $59.17\text{ dB}$ | $65.65\text{ dB}$ | $74.16\text{ dB}$ | $81.70\text{ dB}$ |
| **Penetración en muros y vegetación húmeda** | Muy alta | **Alta** (baja absorción por agua) | **Media** (absorción dipolar del $\text{H}_2\text{O}$) | **Baja** (rebota y se atenúa rápido) |
| **Compatibilidad directa con Smartphones** | Ninguna (requiere hardware externo) | Ninguna (requiere puente local) | **Nativa universal (`BLE` + `Wi-Fi`)** | Nativa en gama media/alta (sin `BLE`) |
| **Rol en la Arquitectura Semilla** | Descartado por regulación Región 2 | **Backhaul / Troncal kilométrico** (bus `FSPI` reservado) | **Malla local Fase I + Acceso `BLE`/`HTTP`** | Descartado (menor alcance y sin `ESP32-S3`) |

> **Conclusión de diseño arquitectónico:** Ninguna banda sola resuelve ambos mundos. Por eso **Semilla Fase I** explota `2.4 GHz` en el `ESP32-S3` a `1 Mbps DSSS` (`+19.5 dBm`, sensibilidad `-98 dBm`) para lograr una malla local sin maestro de respuesta instantánea (`< 15 ms` por salto) directamente accesible por cualquier celular vía `BLE` o `Wi-Fi` sin accesorios adicionales, mientras deja físicamente ruteado y protegido en hardware el bus `FSPI` para el radio `SX1276` de `915 MHz` como puente troncal inter-aldea.

---

<a id="sec-1-2"></a>

## 1.2 Teoría Completa de Decibelios (`dB`, `dBm`, `dBW`, `dBi`, `dBd`) y Cascada de Potencias

### 1.2.1 ¿Por qué la ingeniería de RF trabaja en escala logarítmica?

En electrónica digital o de potencia de baja frecuencia trabajamos cómodamente en unidades lineales porque las magnitudes varían en un factor de $10$ o $100$ (de $50\text{ mV}$ a $5\text{ V}$). En un enlace de radiofrecuencia, la potencia atraviesa **hasta 15 órdenes de magnitud** en unos cuantos metros:
- La etapa transmisora del `ESP32-S3` entrega a la pista de antena **$P_{\text{TX}} \approx 89.1\text{ mW} = 8.91 \times 10^{-2}\text{ W}$** (`+19.5 dBm`).
- En el límite de sensibilidad del receptor (`-98 dBm`), la potencia electromagnética capturada por la antena vecina es de apenas **$P_{\text{RX}} \approx 1.585 \times 10^{-13}\text{ W} = 0.1585\text{ picovatios}$** (¡casi **seiscientos mil millones de veces menor**!).
- En el radio `LoRa SX1276` (`-148 dBm` [[14]](#referencias-bibliograficas)), la potencia mínima decodificable baja hasta **$1.585 \times 10^{-18}\text{ W}$** (`1.585 attovatios`).

El uso del **decibelio (`dB`)** —décima parte de un *Bel* ($\text{B}$), nombrado en honor a Alexander Graham Bell en los laboratorios telefónicos Bell— resuelve dos problemas simultáneos:
1. **Compresión numérica de rango dinámico:** Comprime cocientes de $10^{15}:1$ en números manejables de dos o tres cifras (`0` a `150 dB`).
2. **Álgebra de sistemas en cascada:** Por la identidad fundamental de los logaritmos $\log_{10}(A \cdot B / C) = \log_{10}(A) + \log_{10}(B) - \log_{10}(C)$, toda cadena de transmisor $\to$ cable $\to$ antena TX $\to$ aire $\to$ paredes $\to$ antena RX se reduce a **sumar ganancias y restar pérdidas** con aritmética elemental.

---

### 1.2.2 Deducción formal: ¿Por qué la potencia usa factor `10` y el voltaje o campo eléctrico usa factor `20`?

Por definición estricta, el **decibelio (`dB`)** es **siempre una razón adimensional de potencias** ($P_2$ respecto a una potencia de referencia $P_1$):

$$
G_{[\text{dB}]} \triangleq 10 \cdot \log_{10}\left(\frac{P_2}{P_1}\right) \qquad \Longleftrightarrow \qquad \frac{P_2}{P_1} = 10^{\left(\frac{G_{[\text{dB}]}}{10}\right)}
$$

Ahora bien, ¿qué sucede cuando en un osciloscopio, analizador vectorial o ecuación de onda medimos **voltaje eficaz ($V_{\text{rms}}$)** sobre una línea de impedancia resistiva $R$ (en RF estándar, $R = Z_0 = 50\text{ }\Omega$), o **intensidad de campo eléctrico ($|\vec{E}|$)** en el espacio libre de impedancia $\eta_0 = 377\text{ }\Omega$? Por la Ley de Joule-Ohm, la potencia disipada o transportada es proporcional al **cuadrado** de la amplitud de voltaje o campo:

$$
P_1 = \frac{V_1^2}{R_1}, \qquad P_2 = \frac{V_2^2}{R_2}
$$

Sustituyendo ambas expresiones en la definición original de decibelio:

$$
G_{[\text{dB}]} = 10 \cdot \log_{10}\left(\frac{V_2^2 / R_2}{V_1^2 / R_1}\right) = 10 \cdot \log_{10}\left(\frac{V_2}{V_1}\right)^2 + 10 \cdot \log_{10}\left(\frac{R_1}{R_2}\right)
$$

Si —y **solo si**— ambas mediciones se realizan sobre **la misma impedancia** ($R_1 = R_2 = 50\text{ }\Omega$ en circuitos, o $\eta_1 = \eta_2 = 377\text{ }\Omega$ en el aire), el segundo término vale $10\log_{10}(1) = 0$, y el exponente cuadrático baja multiplicando al $10$ por propiedad logarítmica ($\log(x^2) = 2\log x$):

$$
G_{[\text{dB}]} = 20 \cdot \log_{10}\left(\frac{V_2}{V_1}\right) = 20 \cdot \log_{10}\left(\frac{|\vec{E}_2|}{|\vec{E}_1|}\right) \qquad (\text{válido para } R_1 = R_2)
$$

> **Regla conceptual inolvidable:** No existen "dos tipos distintos de decibelios". Un cambio de **`-6 dB`** significa **siempre** la misma realidad física: el **voltaje** (o el campo eléctrico $|\vec{E}|$) cayó a la **mitad** ($20\log_{10}(0.5) = -6.02\text{ dB}$), y como $P = V^2/R$, al reducirse el voltaje a la mitad la **potencia** cayó a la **cuarta parte** ($10\log_{10}(0.25) = -6.02\text{ dB}$). Esta es también la razón exacta por la cual cuando una onda en el espacio libre pierde densidad de potencia con $1/d^2$, en decibelios aparece $10\log_{10}(d^2) = \mathbf{20\log_{10}(d)}$.

---

### 1.2.3 Familia completa de unidades: `dB`, `dBm`, `dBW`, `dBi`, `dBd` y `EIRP` (*PIRE*)

Para evitar errores dimensionales graves en una tesis de ingeniería, debemos distinguir rigurosamente entre **unidades relativas** y **unidades absolutas**:

1. **`dB` (relativo, adimensional):** Expresa ganancia ($+\text{dB}$) o pérdida/atenuación ($-\text{dB}$). *Se puede sumar o restar a una potencia en `dBm`*.
2. **`dBm` (potencia absoluta referida a $P_{\text{ref}} = 1\text{ mW} = 10^{-3}\text{ W}$):** Unidad estándar en radiocomunicaciones móviles, Wi-Fi, BLE y LoRa:

$$
P_{[\text{dBm}]} = 10 \cdot \log_{10}\left(\frac{P_{[\text{mW}]}}{1\text{ mW}}\right) \qquad \Longleftrightarrow \qquad P_{[\text{mW}]} = 1\text{ mW} \cdot 10^{\left(\frac{P_{[\text{dBm}]}}{10}\right)}
$$

   - **Atención física:** **`0 dBm` NO es cero potencia**; `0 dBm` es exactamente $10^0 = \mathbf{1\text{ mW}}$. Cero vatios ($0\text{ mW}$) correspondería matemáticamente a $-\infty\text{ dBm}$.
   - **Prohibición algebraica:** **Jamás se suman dos `dBm` entre sí** (`10 dBm + 10 dBm` **NO** es `20 dBm` = `100 mW`; si combinas en fase no coherente dos fuentes de `10 mW`, obtienes `20 mW` = **`13.01 dBm`**!). En cambio:
     - `dBm + dB = dBm` *(potencia inicial más ganancia o menos pérdida da la nueva potencia absoluta)*.
     - `dBm - dBm = dB` *(la diferencia entre dos potencias absolutas da una relación o margen adimensional en `dB`)*.

3. **`dBW` (potencia absoluta referida a $P_{\text{ref}} = 1\text{ W} = 1000\text{ mW}$):** Usada en enlaces satelitales y transmisores de radiodifusión. Como $1\text{ W} = 10^3\text{ mW}$, la conversión exacta es:

$$
P_{[\text{dBm}]} = P_{[\text{dBW}]} + 30
$$

   Por ejemplo, el límite máximo conducido de `47 CFR § 15.247` ($1\text{ W}$) se escribe indistintamente como **`0 dBW`** o **`+30 dBm`** [[24]](#referencias-bibliograficas).

4. **`dBi` vs. `dBd` (ganancia directiva de una antena pasiva):**
   Una antena de cobre o PCB es un elemento **100 % pasivo**: por conservación de la energía, no "crea" vatios adicionales. Lo que hace su geometría es **concentrar** en las direcciones útiles (por ejemplo, hacia el horizonte donde están los otros nodos Semilla) la energía que de otro modo se desperdiciaría hacia el cielo o hacia el subsuelo [[25]](#referencias-bibliograficas).
   - **`dBi` (*decibels relative to an Isotropic radiator*):** Compara la intensidad de radiación en la dirección de máxima ganancia frente a un **radiador isotrópico ideal** (una fuente puntual hipotética que reparte su potencia uniformemente en las $4\pi$ estereorradianes de una esfera perfecta, con ganancia $G = 1 = 0\text{ dBi}$).
   - **`dBd` (*decibels relative to a half-wave Dipole*):** Compara la antena frente a un **dipolo resonante clásico de media onda ($\lambda/2$)** en el espacio libre. La solución analítica de Maxwell para un dipolo $\lambda/2$ sin pérdidas arroja una directividad máxima en su plano ecuatorial de $D_0 = 1.6409 \implies 10\log_{10}(1.6409) = \mathbf{2.15\text{ dBi}}$ [[25]](#referencias-bibliograficas). Por consiguiente:

$$
G_{[\text{dBi}]} = G_{[\text{dBd}]} + 2.15\text{ dB}
$$

   > **Advertencia práctica al leer hojas de datos comerciales:** Muchos fabricantes de antenas omnidireccionales tipo látigo publicitan `"3 dBi"` o `"5 dBi"` (y otros especifican `"3 dBd"`, que equivalen a `5.15 dBi`). En las ecuaciones de Friis y de presupuesto de enlace **siempre debes convertir todas las ganancias de antena a `dBi`**.

5. **`EIRP` (*Effective Isotropic Radiated Power*, o `PIRE`, Potencia Isotrópica Radiada Equivalente):**
   Es la potencia que tendría que emitir un radiador isotrópico ideal para producir la misma densidad de flujo de potencia en la dirección de máxima radiación de nuestro sistema transmisor:

$$
\text{EIRP}_{[\text{dBm}]} = P_{\text{TX [dBm]}} - L_{\text{cable/conector [dB]}} + G_{\text{TX [dBi]}}
$$

---

### 1.2.4 Patrón de Radiación Real, Polarización ($\cos^2\psi$) y la Antena `MIFA` del `ESP32-S3-WROOM-1`

Ninguna antena real irradia como una esfera perfecta (Teorema de la Bola Peluda de Poincaré-Brouwer para campos vectoriales tangentes continuos sobre una esfera). Comprender la forma tridimensional del campo evita errores fatales al atornillar las cajas de los nodos:

```text
   VISTA LATERAL (Corte Vertical de un Dipolo / Monopolo Vertical)        DESALINEACIÓN DE POLARIZACIÓN (ψ)
                 Eje del conductor (NULO / Cono Ciego!)
                              ▲  (0 W/m² hacia arriba)                    Antena TX     Antena RX (girada ψ)
                              │                                               ▲                ╱
                   ╭──────────┼──────────╮                                    │  E_TX         ╱  E_RX = E_TX·cos(ψ)
                ╭──╯          │          ╰──╮                                 │              ╱
               │     Lóbulo   █   Lóbulo     │  ◄── Máxima radiación          │   ψ         ╱
               │   Principal  █  Principal   │      hacia el horizonte        │───╮        ╱
                ╰──╮         (Antena)    ╭──╯       (θ = 90°, "Dona")         │    ╲      ╱
                   ╰──────────┼──────────╯                                    ▼          ↙
                              ▼  (NULO hacia abajo)                       PLF [dB] = 20·log10(|cos ψ|)
```

1. **La "dona toroidal" y el cono ciego axial:** En un dipolo o monopolo vertical, la radiación máxima sale perpendicular al conductor (hacia el horizonte, formando una rosquilla o toroide $360^\circ$ alrededor del nodo), mientras que **en la dirección de la punta del alambre ($\theta = 0^\circ$ y $180^\circ$) la radiación es teóricamente CERO (nulo axial)**. Si apuntas la punta de una antena látigo directamente hacia el nodo vecino en lugar de poner ambas antenas paralelas entre sí, estás apuntándole tu punto ciego.
2. **Polarización lineal y Factor de Pérdida por Desalineación (`PLF`):** La polarización de una onda es la orientación espacial de su vector campo eléctrico $\vec{E}$. Una antena vertical emite polarización **vertical**; una horizontal emite polarización **horizontal**. Si la antena transmisora y la receptora forman un ángulo relativo $\psi$ entre sus ejes de polarización, el voltaje inducido en la receptora se proyecta como $V_{\text{RX}} \propto |\vec{E}| \cos\psi$, por lo que la pérdida de potencia por desalineación (*Polarization Loss Factor*) es [[25]](#referencias-bibliograficas):

$$
\text{PLF}_{[\text{dB}]} = 10 \cdot \log_{10}\left(\cos^2\psi\right) = 20 \cdot \log_{10}\left(|\cos\psi|\right)
$$

   - Si ambas están paralelas ($\psi = 0^\circ$): $\cos(0^\circ) = 1 \implies \mathbf{0\text{ dB}}$ de pérdida (acoplamiento óptimo).
   - Si una está inclinada a $\psi = 45^\circ$: $\cos^2(45^\circ) = 0.5 \implies \mathbf{-3.01\text{ dB}}$ (se pierde la mitad de la potencia).
   - Si están cruzadas perpendicularmente ($\psi = 90^\circ$, una vertical y otra acostada horizontal): en espacio libre ideal $\cos(90^\circ) = 0 \implies -\infty\text{ dB}$; en la práctica real, por despolarización en rebotes de paredes y suelo, **pierdes entre `-15 dB` y `-25 dB`** (¡equivalente a meter dos muros de concreto extra en medio!).
3. **¿Cómo irradia la antena `MIFA` impresa en el `ESP32-S3-WROOM-1`?**
   El módulo `ESP32-S3-WROOM-1` incorpora una antena **`MIFA`** (*Meandered Inverted-F Antenna*, variante impresa en PCB de la antena `PIFA`) [[4]](#referencias-bibliograficas). Consiste en una traza resonante en zig-zag de $\sim \lambda/4$ alimentada en un punto intermedio de `50 Ω` y cortocircuitada en un extremo al plano de tierra (`GND`) de la lata blindada del módulo.
   - **El plano de tierra del módulo es la otra mitad de la antena** (actúa como contra-antena o imagen eléctrica).
   - Su ganancia pico típica según la hoja de datos de Espressif es **$G \approx +2.0\text{ dBi}$** (con un patrón cuasi-omnidireccional que varía entre $-2\text{ dBi}$ y $+2\text{ dBi}$ según el ángulo azimutal y el tamaño de tu PCB base) [[4]](#referencias-bibliograficas).
   - **Regla de oro de diseño de PCB y gabinete [[4]](#referencias-bibliograficas):** La franja de antena sobresale en el extremo superior del `WROOM-1`. Debajo y a los lados inmediatos (`>= 15 mm`) de esa antena **NO debe haber cobre (`GND` ni pistas de señal), ni cables `I²C`, ni baterías, ni paredes metálicas**; lo ideal es que la antena del `ESP32-S3` asome justo en el borde exterior de la placa madre mirando hacia el plástico (`ABS`/`PLA`) de la caja.

---

### 1.2.5 Tabla Maestra de Conversión y Ejercicios Resueltos Paso a Paso

| Relación en `dB` | Factor de Potencia ($10^{\text{dB}/10}$) | Factor de Voltaje / Campo ($10^{\text{dB}/20}$) | Nivel Absoluto en `dBm` | Potencia Física Exacta | Voltaje RMS en $R = 50\text{ }\Omega$ ($V = \sqrt{P \cdot 50}$) | Referencia Real en Semilla / RF |
|---:|---:|---:|---:|---:|---:|---|
| **`+30 dB`** | $\times 1\,000$ | $\times 31.62$ | **`+30.0 dBm`** (`0 dBW`) | $1.000\text{ W}$ | $7.071\text{ V}_{\text{rms}}$ | Límite máximo conducido `FCC § 15.247` [[24]](#referencias-bibliograficas) |
| **`+20 dB`** | $\times 100$ | $\times 10.00$ | **`+19.5 dBm`** | **$89.125\text{ mW}$** | **$2.111\text{ V}_{\text{rms}}$** | **Potencia TX `ESP32-S3` (`WIFI_POWER_19_5dBm`)** |
| **`+10 dB`** | $\times 10$ | $\times 3.162$ | **`+10.0 dBm`** | $10.00\text{ mW}$ | $707.1\text{ mV}_{\text{rms}}$ | Transmisor Bluetooth Clase 1 / Wi-Fi bajo consumo |
| **`+3 dB`** | $\times 2.00$ | $\times 1.414$ | **`+3.0 dBm`** | $1.995\text{ mW}$ | $315.8\text{ mV}_{\text{rms}}$ | El doble de $1\text{ mW}$ |
| **`0 dB`** | $\times 1.00$ | $\times 1.000$ | **`0.0 dBm`** (`-30 dBW`) | **$1.000\text{ mW}$** | **$223.6\text{ mV}_{\text{rms}}$** | **Referencia base de la escala `dBm`** |
| **`-3 dB`** | $\times 0.50$ ($\div 2$) | $\times 0.707$ | **`-40.0 dBm`** | $100.0\text{ nW}$ ($10^{-7}\text{ W}$) | $2.236\text{ mV}_{\text{rms}}$ | `RSSI` calibrado a $d = 1\text{ m}$ (`tx1m` en `app.js`) |
| **`-6 dB`** | $\times 0.25$ ($\div 4$) | $\times 0.500$ | **`-60.0 dBm`** | $1.000\text{ nW}$ ($10^{-9}\text{ W}$) | $223.6\text{ }\mu\text{V}_{\text{rms}}$ | Señal **Excelente** (`verdict = 3` si `>-62 dBm`) |
| **`-10 dB`** | $\times 0.10$ ($\div 10$) | $\times 0.316$ | **`-76.0 dBm`** | $25.12\text{ pW}$ | $35.44\text{ }\mu\text{V}_{\text{rms}}$ | Umbral inferior de zona **Óptima** (`verdict = 2`) |
| **`-20 dB`** | $\times 0.01$ ($\div 100$) | $\times 0.100$ | **`-85.0 dBm`** | $3.162\text{ pW}$ | $12.57\text{ }\mu\text{V}_{\text{rms}}$ | Corte de enlace útil en `Site-Survey` (`verdict = 0`) |
| **`-30 dB`** | $\times 0.001$ ($\div 1000$) | $\times 0.0316$ | **`-98.0 dBm`** | **$0.1585\text{ pW}$** | **$2.815\text{ }\mu\text{V}_{\text{rms}}$** | **Sensibilidad límite RX `ESP32-S3` @ `1 Mbps DSSS`** [[4]](#referencias-bibliograficas) |
| **`-50 dB`** | $10^{-5}$ | $3.16 \times 10^{-3}$ | **`-148.0 dBm`** | $1.585 \times 10^{-18}\text{ W}$ | $8.90\text{ nV}_{\text{rms}}$ | Sensibilidad extrema `LoRa SX1276` [[14]](#referencias-bibliograficas) |

#### Ejercicio Resuelto 1.1 — Cascada completa de potencias, `EIRP` y voltaje en el pin del receptor
**Planteamiento:** Un nodo Semilla de cabecera emplea la variante `ESP32-S3-WROOM-1U` (con conector coaxial `U.FL / IPEX` [[4]](#referencias-bibliograficas)) configurada en firmware con `WiFi.setTxPower(WIFI_POWER_19_5dBm)` (`transport_espnow.cpp`, línea 78). Se conecta mediante un latiguillo (*pigtail*) coaxial `RG-178` de $15\text{ cm}$ que introduce una pérdida de inserción $L_{\text{cable}} = 0.8\text{ dB}$ a una antena colineal omnidireccional externa de fibra de vidrio de $G_{\text{TX}} = 5.0\text{ dBi}$. La onda viaja hacia otro nodo estándar `ESP32-S3-WROOM-1` (antena PCB integrada $G_{\text{RX}} = 2.0\text{ dBi}$, sin cable externo) sufriendo en el trayecto una pérdida total por distancia y un muro de ladrillo de $L_{\text{trayecto}} = 94.7\text{ dB}$.
Calcule: **(a)** la potencia `EIRP` radiada en `dBm` y en milivatios (verificando si cumple `FCC § 15.247`), **(b)** el `RSSI` que reportará el nodo receptor, y **(c)** el voltaje eficaz en microvoltios en la entrada de `50 Ω` del amplificador de bajo ruido (`LNA`) del receptor.

**Solución paso a paso:**
1. **Cálculo de la `EIRP` del nodo emisor:**

$$
\text{EIRP}_{[\text{dBm}]} = P_{\text{TX}} - L_{\text{cable}} + G_{\text{TX}} = +19.5\text{ dBm} - 0.8\text{ dB} + 5.0\text{ dBi} = \mathbf{+23.7\text{ dBm}}
$$

   Convirtiendo a milivatios y a `dBW`:

$$
\text{EIRP}_{[\text{mW}]} = 1\text{ mW} \cdot 10^{23.7 / 10} = 10^{2.37} \approx \mathbf{234.4\text{ mW}} \quad (\text{o } 23.7 - 30 = \mathbf{-6.3\text{ dBW}})
$$

   Como $+23.7\text{ dBm} \ll +36.0\text{ dBm}$ (`4000 mW`, límite `EIRP` de `47 CFR § 15.247`), **cumple holgadamente la norma legal en Guatemala**.

2. **Potencia recibida (`RSSI`) en el pin de antena del segundo `ESP32-S3`:**

$$
P_{\text{RX [dBm]}} = \text{EIRP}_{[\text{dBm}]} - L_{\text{trayecto [dB]}} + G_{\text{RX [dBi]}} = +23.7\text{ dBm} - 94.7\text{ dB} + 2.0\text{ dBi} = \mathbf{-69.0\text{ dBm}}
$$

   *(En el Modo Instalación de Semilla, `-69 dBm` supera el umbral `-76 dBm`, encendiendo el indicador verde **ÓPTIMO** con $29\text{ dB}$ de margen sobre `-98 dBm`)*.

3. **Potencia en vatios y voltaje RMS sobre $R = 50\text{ }\Omega$:**

$$
P_{\text{RX [W]}} = 10^{-3}\text{ W} \cdot 10^{-69.0 / 10} = 10^{-9.9}\text{ W} \approx 1.259 \times 10^{-10}\text{ W} = \mathbf{125.9\text{ pW}}
$$

$$
V_{\text{RX,rms}} = \sqrt{P_{\text{RX [W]}} \cdot R} = \sqrt{1.259 \times 10^{-10}\text{ W} \times 50\text{ }\Omega} = \sqrt{6.295 \times 10^{-9}}\text{ V} \approx \mathbf{79.3\text{ }\mu\text{V}_{\text{rms}}}
$$

   Observa la maravilla física de la microelectrónica RF moderna: el `LNA` CMOS del `ESP32-S3` amplifica y demodula sin un solo bit erróneo una oscilación de $2.437\text{ GHz}$ cuya amplitud es menor a **80 millonésimas de voltio**.

---

<a id="sec-1-3"></a>

## 1.3 Física de la Atenuación: Los 6 Fenómenos por los que Cae un Enlace y Cómo Mejorarlo en Campo

Cuando un estudiante instala dos nodos en un campus o en una comunidad agrícola y observa que el enlace se degrada o se corta, casi siempre piensa: *"le falta potencia al transmisor"*. Sin embargo, subir la potencia de `+19.5 dBm` al máximo legal `+30 dBm` (`1 W`, consumiendo diez veces más batería) apenas aporta `+10.5 dB`, mientras que **un solo error geométrico o de instalación puede estar robándole `-25 dB` a `-40 dB`**. A continuación estudiamos los **seis mecanismos físicos reales** que gobiernan un enlace de radio [[6]](#referencias-bibliograficas), [[21]](#referencias-bibliograficas), [[23]](#referencias-bibliograficas) y cómo diagnosticarlos.

---

### 1.3.1 Fenómeno 1 — Expansión Geométrica Esférica y Ecuación de Transmisión de Friis (1946)

Imaginemos dos antenas en el vacío absoluto, lejos del suelo y de todo obstáculo. Cuando el transmisor entrega una potencia $P_t$ $[\text{W}]$ a una antena con ganancia directiva $G_t$ (lineal), a una distancia $d$ $[\text{m}]$ en campo lejano esa energía se ha repartido sobre la superficie de una esfera de área $A_{\text{esfera}} = 4\pi d^2$. La **densidad de flujo de potencia** (magnitud media del vector de Poynting $\vec{S} = \frac{1}{2}\text{Re}\{\vec{E} \times \vec{H}^*\}$) en la dirección de máxima radiación vale:

$$
S = \frac{P_t \cdot G_t}{4\pi d^2} \quad \left[\frac{\text{W}}{\text{m}^2}\right]
$$

Observa que **$S$ NO depende de la frecuencia $f$**: en el espacio vacío, un frente de onda de `2.4 GHz` y uno de `915 MHz` emitidos con igual potencia y ganancia transportan **exactamente los mismos vatios por metro cuadrado** a $50\text{ m}$ de distancia.

¿De dónde sale entonces la famosa dependencia con la frecuencia? En su histórico artículo de dos páginas de 1946 [[21]](#referencias-bibliograficas), Harald T. Friis introdujo el concepto de **apertura efectiva ($A_e$, en $[\text{m}^2]$)** de la antena receptora: la "red de mariposas electromagnética" con la que la antena intercepta esa lluvia de vatios por metro cuadrado ($P_r = S \cdot A_e$). Mediante termodinámica de radiación de cuerpo negro y reciprocidad electromagnética [[25]](#referencias-bibliograficas), toda antena de ganancia lineal $G_r$ que opera a longitud de onda $\lambda$ posee una apertura efectiva universal:

$$
A_e = \frac{\lambda^2}{4\pi} G_r \quad [\text{m}^2]
$$

Multiplicando la densidad de potencia incidente $S$ por el área de captura $A_e$ obtenemos la **Ecuación de Transmisión de Friis** en forma lineal [[21]](#referencias-bibliograficas):

$$
P_r = S \cdot A_e = \left(\frac{P_t G_t}{4\pi d^2}\right) \left(\frac{\lambda^2}{4\pi} G_r\right) = P_t \cdot G_t \cdot G_r \cdot \left(\frac{\lambda}{4\pi d}\right)^2
$$

> **Desmitificación física clave para tu defensa de tesis:** **El aire limpio y seco NO "absorbe" más las ondas de `2.4 GHz` que las de `915 MHz`** (las bandas de absorción molecular del oxígeno y del vapor de agua atmosférico recién son significativas a `22.2 GHz` y `60 GHz`). En la fórmula de Friis aparece $(\lambda / 4\pi d)^2 = (c / 4\pi d f)^2$ porque **al mantener constante la ganancia omnidireccional ($G_r \approx 2\text{ dBi}$), una antena resonante de `2.4 GHz` ($\lambda/4 = 3.08\text{ cm}$) es físicamente 2.66 veces más corta en cada dimensión —y por tanto tiene un área de captura $A_e \propto \lambda^2$ que es $2.663^2 = \mathbf{7.09\text{ veces más pequeña}}$— que una antena resonante de `915 MHz` ($\lambda/4 = 8.19\text{ cm}$)!** Si en `2.4 GHz` usaras una antena parabólica del mismo tamaño físico en centímetros cuadrados que en `915 MHz`, su ganancia $G_r$ subiría en $f^2$ y recibirías aún más potencia en `2.4 GHz` (pero dejaría de ser omnidireccional).

Definimos la **Pérdida en el Espacio Libre (`FSPL`, *Free-Space Path Loss*)** como el inverso del factor geométrico isotrópico ($G_t = G_r = 1$):

$$
\text{FSPL}_{\text{lineal}} = \left(\frac{4\pi d}{\lambda}\right)^2 = \left(\frac{4\pi d f}{c}\right)^2
$$

Tomando $10 \log_{10}(\cdot)$ y sustituyendo $d$ en metros $[\text{m}]$ y la frecuencia en megahercios ($f = f_{[\text{MHz}]} \times 10^6\text{ Hz}$), con $c = 2.99792458 \times 10^8\text{ m/s}$:

$$
\text{FSPL}_{[\text{dB}]} = 20\log_{10}\left(d_{[\text{m}]}\right) + 20\log_{10}\left(f_{[\text{MHz}]}\right) + \underbrace{20\log_{10}\left(\frac{4\pi \times 10^6}{2.99792458 \times 10^8}\right)}_{20\log_{10}(0.0419169) \,=\, -27.552\text{ dB}}
$$

De aquí nace la célebre constante **`-27.55`** que verás en todos los manuales de ingeniería de microondas:

$$
\text{FSPL}_{[\text{dB}]} = 20\log_{10}\left(d_{[\text{m}]}\right) + 20\log_{10}\left(f_{[\text{MHz}]}\right) - 27.55
$$

#### Comparación numérica exacta a $d = 50\text{ m}$ (`2437 MHz` vs. `915 MHz`):
Con $20\log_{10}(50) = 33.98\text{ dB}$:
- **En `ESP-NOW` Canal 6 ($f = 2437\text{ MHz}$, $20\log_{10}(2437) = 67.74\text{ dB}$):**

$$
\text{FSPL}_{2437}(50\text{ m}) = 33.98 + 67.74 - 27.55 = \mathbf{74.16\text{ dB}}
$$

- **En `LoRa SX1276` ($f = 915\text{ MHz}$, $20\log_{10}(915) = 59.23\text{ dB}$):**

$$
\text{FSPL}_{915}(50\text{ m}) = 33.98 + 59.23 - 27.55 = \mathbf{65.65\text{ dB}}
$$

- **Diferencia pura por apertura efectiva:** $\Delta \text{FSPL} = 74.16 - 65.65 = 20\log_{10}(2437/915) = \mathbf{8.51\text{ dB}}$ a favor de `915 MHz` (más de $7$ veces más potencia capturada a igual distancia libre).

---

### 1.3.2 Fenómeno 2 — Absorción Dieléctrica y Conductiva en Materiales (`ITU-R P.2040-3`) y Cuerpo Humano

Cuando una onda abandona el aire ($\varepsilon_r \approx 1$) e incide sobre una pared de ladrillo, una losa de concreto armado, un árbol húmedo o el cuerpo de un operador, ocurren dos pérdidas simultáneas modeladas rigurosamente en la Recomendación **`ITU-R P.2040-3`** (*Effects of building materials and structures on radiowave propagation above about 100 MHz*) [[23]](#referencias-bibliograficas):

1. **Pérdida por reflexión de Fresnel en las interfaces aire–muro y muro–aire:** Debido al salto brusco de impedancia intrínseca entre el aire ($\eta_0 = 377\text{ }\Omega$) y el material de permitividad relativa compleja $\eta_{\text{mat}} = \varepsilon'_r - j\varepsilon''_r$ ($\eta_{\text{muro}} = \eta_0 / \sqrt{\varepsilon'_r - j\varepsilon''_r}$), una fracción de la onda rebota como en un espejo (en concreto típico con $\varepsilon'_r \approx 5.24$, la impedancia cae a $\sim 165\text{ }\Omega$). En una lámina metálica ($\sigma \sim 10^7\text{ S/m}$, techo de zinc/aluzinc o gabinete de acero), el coeficiente de reflexión es $|\Gamma| \approx 1$: la onda **no atraviesa el metal** (profundidad pelicular o *skin depth* $\delta = 1/\sqrt{\pi f \mu \sigma} \approx 1.3\text{ }\mu\text{m}$ en cobre a `2.4 GHz`).
2. **Atenuación óhmica y relajación dipolar dentro del espesor del material:** La `ITU-R P.2040-3` parametriza experimentalmente la parte real de la permitividad como $\varepsilon'_r(f) = a \cdot f_{\text{GHz}}^b$ y la conductividad efectiva equivalente del material como [[23]](#referencias-bibliograficas):

$$
\sigma(f) = c \cdot \left(f_{[\text{GHz}]}\right)^d \quad [\text{S/m}]
$$

   Por ejemplo, para el **concreto** (`ITU-R P.2040-3`, Tabla 3), $a = 5.24, b = 0$, $c = 0.0462, d = 0.7822$: al subir la frecuencia de $0.915\text{ GHz}$ a $2.437\text{ GHz}$, la conductividad efectiva de pérdidas $\sigma(f)$ crece de $0.043\text{ S/m}$ a **$0.093\text{ S/m}$** (¡más del doble de disipación térmica por centímetro recorrido dentro del muro!).
3. **El papel crítico del agua ($\text{H}_2\text{O}$) cerca de `2.45 GHz`:** La molécula de agua es un dipolo eléctrico permanente. A frecuencias de microondas en torno a `2.45 GHz` (exactamente la frecuencia de diseño de los hornos de microondas domésticos) y hacia frecuencias superiores, el campo eléctrico alternante hace rotar las moléculas de agua líquida con fuerte fricción viscosa intermolecular ($\varepsilon''_r$ elevado). Por eso:
   - **Follaje denso húmedo** (cafetales, milpa alta o árboles mojados tras un aguacero en Guatemala) atenúa drásticamente más en `2.4 GHz` (`~0.5 a 1.2 dB/m` de copa húmeda) que en `915 MHz`.
   - **Sombra de cuerpo humano (*Body Shadowing*):** Un ser humano adulto ($\sim 65\text{–}70\%$ agua salina) interpuesto directamente a menos de `1–2 m` frente a la antena de un nodo Semilla bloquea entre **`6 dB` y `15 dB`** en `2.4 GHz` [[6]](#referencias-bibliograficas).

| Material / Obstáculo Común en Guatemala (`ITU-R P.2040-3` / Mediciones RF [[6]](#referencias-bibliograficas), [[23]](#referencias-bibliograficas)) | Atenuación Típica @ `900 / 915 MHz` | Atenuación Típica @ `2.4 GHz` (`2437 MHz`) | Impacto Físico sobre la Potencia Lineal @ `2.4 GHz` |
|---|---:|---:|---|
| Puerta interior de madera seca o tablayeso (*drywall*, $3\text{–}5\text{ cm}$) | $1.5\text{ – }2.5\text{ dB}$ | $2.5\text{ – }4.0\text{ dB}$ | Pasa el $40\%\text{ – }56\%$ de la potencia (obstáculo leve). |
| Ventana de vidrio claro estándar ($4\text{–}6\text{ mm}$, sin película metálica) | $1.0\text{ – }2.0\text{ dB}$ | $2.0\text{ – }3.0\text{ dB}$ | Excelente vía de salida para ondas desde un aula. *(Ojo: vidrio polarizado `Low-E` metalizado pierde `15–25 dB`!)*. |
| Pared de ladrillo de barro cocido o block hueco ($12\text{–}15\text{ cm}$) | $3.5\text{ – }6.0\text{ dB}$ | $6.0\text{ – }10.0\text{ dB}$ | Pierde entre $\frac{3}{4}$ y $\frac{9}{10}$ de la energía por pared. |
| **Muro o losa de concreto armado ($10\text{–}20\text{ cm}$ con varilla de hierro)** | $8.0\text{ – }13.0\text{ dB}$ | **$12.0\text{ – }20.0\text{ dB}$** | Deja pasar solo el **$1\%\text{ – }6\%$** de la potencia; **dos losas seguidas (`-35 dB`) obligan a poner un nodo repetidor**. |
| Cuerpo humano interpuesto en la línea de vista cercana | $3.0\text{ – }6.0\text{ dB}$ | **$6.0\text{ – }15.0\text{ dB}$** | Causa caídas transitorias cuando pasan grupos de personas por un pasillo si el nodo está a altura de cintura. |
| Árbol frondoso húmedo (copa de $4\text{–}6\text{ m}$) | $2.0\text{ – }5.0\text{ dB}$ | **$6.0\text{ – }12.0\text{ dB}$** | Aumenta varios `dB` durante lluvia intensa; exige margen de desvanecimiento. |
| Techo de lámina galvanizada / aluzinc o gabinete metálico cerrado | $> 30\text{ dB}$ (bloqueo) | **$> 35\text{ – }45\text{ dB}$ (jaula de Faraday)** | **Bloqueo casi total**; jamás encerrar el `ESP32-S3` en caja metálica sin sacar antena externa. |

---

### 1.3.3 Fenómeno 3 — Difracción de Filo de Cuchillo (*Knife-Edge Diffraction* de Huygens-Fresnel)

¿Por qué podemos escuchar ligeramente a un nodo que acaba de doblar la esquina de un edificio de concreto aunque no exista línea de vista óptica (`NLOS`, *Non-Line-of-Sight*)? Por el **Principio de Huygens-Fresnel**: todo punto de un frente de onda que pasa rozando el borde superior de una colina, tapia o esquina de edificio actúa como fuente secundaria de ondas esféricas que "se doblan" hacia la zona de sombra geométrica [[6]](#referencias-bibliograficas).

La severidad de la pérdida por difracción depende exclusivamente del **parámetro adimensional de difracción de Fresnel-Kirchhoff ($\nu$)**:

$$
\nu = h_{\text{obs}} \sqrt{\frac{2 (d_1 + d_2)}{\lambda \cdot d_1 \cdot d_2}}
$$

donde $h_{\text{obs}}$ $[\text{m}]$ es la altura que sobresale la cresta del obstáculo por encima de la línea recta que une ambas antenas ($h_{\text{obs}} > 0$ cuando tapa la vista directa), y $d_1, d_2$ $[\text{m}]$ son las distancias del obstáculo al transmisor y al receptor [[6]](#referencias-bibliograficas).
- Si la cresta apenas **toca** la línea visual directa ($h_{\text{obs}} = 0 \implies \nu = 0$), aunque tus ojos todavía alcancen a ver la otra antena rasando el muro, **ya perdiste exactamente `6.0 dB` (¡el 75 % de la potencia!)** porque el muro amputó la mitad inferior del frente de onda de Huygens!
- Como $\lambda$ está en el denominador dentro de la raíz ($\nu \propto 1/\sqrt{\lambda}$), para un mismo muro o loma física ($h_{\text{obs}}$ fijo), **una onda de `2.4 GHz` ($\lambda = 12.3\text{ cm}$) sufre un parámetro $\nu$ que es $\sqrt{32.76 / 12.30} = 1.63$ veces mayor —y por tanto cae mucho más abruptamente en la sombra detrás de edificios o cerros— que una onda de `915 MHz` ($\lambda = 32.8\text{ cm}$)**. En `2.4 GHz`, doblar una esquina de concreto gruesa cuesta fácilmente `15 a 25 dB`: la solución limpia en Semilla es colocar un nodo repetidor justo en la esquina con visión hacia ambos pasillos.

---

### 1.3.4 Fenómeno 4 — Zonas de Fresnel y Cancelación por Reflexión en el Suelo (*Two-Ray Ground Reflection*, caída en $1/d^4$)

Este es **el error de campo número uno** cuando estudiantes prueban radios dejando las placas o cajas apoyadas en el suelo, sobre el pasto o sobre una acera a `10 cm` de altura.

La energía de radio **no viaja como un rayo láser infinitamente delgado** entre las dos antenas; viaja ocupando un volumen tridimensional con forma de balón de fútbol americano alargado (elipsoide de revolución cuyos focos son las dos antenas) llamado **Primera Zona de Fresnel** [[6]](#referencias-bibliograficas). A distancias $d_1$ del transmisor y $d_2$ del receptor (con distancia total $d = d_1 + d_2 \gg r_1$), el radio transversal $r_1$ $[\text{m}]$ de la **1.ª Zona de Fresnel** es:

$$
r_1 = \sqrt{\frac{\lambda \cdot d_1 \cdot d_2}{d_1 + d_2}}
$$

```text
                             Radio máximo en el centro (d₁ = d₂ = d/2)
                                      r₁ = ½ · √(λ · d)
                         _.-'‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾▲‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾'-._
         Antena TX   _.-'                    │ r₁                 '-._   Antena RX
            📡─────●─────────────────────────┼─────────────────────────●─────📡  Línea de Vista (LOS)
            │       '-._        Rayo Directo │ d = d₁ + d₂         _.-'       │
          h_t            '-._                ▼                _.-'           h_r
            │                 '-.____________●____________.-'                 │
  ══════════╧════════════════════════════▲════════════════════════════════════╧══════════  Suelo / Piso
                                         └── Rebote en el suelo (Γ ≈ -1 → ¡Desfase de 180°!)
```

#### Ejemplo numérico revelador a $d = 40\text{ m}$ (punto medio $d_1 = d_2 = 20\text{ m}$):
- **En `2.4 GHz` ($\lambda = 0.1230\text{ m}$):**

$$
r_{1\,(2.4\text{G})} = \sqrt{\frac{0.1230 \times 20 \times 20}{40}} = \sqrt{1.230} \approx \mathbf{1.11\text{ metros}}
$$

- **En `915 MHz` ($\lambda = 0.3276\text{ m}$):**

$$
r_{1\,(915\text{M})} = \sqrt{\frac{0.3276 \times 20 \times 20}{40}} = \sqrt{3.276} \approx \mathbf{1.81\text{ metros}}
$$

**Regla de ingeniería del `60 %` de la 1.ª Zona de Fresnel [[6]](#referencias-bibliograficas):** Para que la propagación se comporte casi como espacio libre sin pérdidas destructivas adicionales, al menos el **`60 %` del radio $r_1$** ($0.60 \times 1.11\text{ m} = \mathbf{0.67\text{ m}}$ en `2.4 GHz`, y $0.60 \times 1.81\text{ m} = \mathbf{1.09\text{ m}}$ en `915 MHz`) alrededor de la línea recta entre antenas debe estar completamente despejado del suelo, techos, vehículos y maleza.

**¿Qué ocurre físicamente si dejas dos nodos Semilla en el suelo ($h_t = h_r = 0.10\text{ m}$)?**
Entra en acción el **Modelo de Dos Rayos con Reflexión Terrestre (*Two-Ray Ground Reflection Model*)** [[6]](#referencias-bibliograficas):
1. A la antena receptora llegan dos ondas: el **rayo directo** (recorrido $d_{\text{dir}} = \sqrt{d^2 + (h_t - h_r)^2}$) y el **rayo reflejado en el suelo** (recorrido $d_{\text{ref}} = \sqrt{d^2 + (h_t + h_r)^2}$).
2. Para ángulos rasantes pequeños ($d \gg h_t, h_r$), el coeficiente de reflexión del suelo ($\Gamma$) tiende a **`-1`**, lo que significa que **el rebote en tierra invierte la fase de la onda exactamente $180^\circ$ ($\pi\text{ rad}$)**!
3. Como los nodos están pegados al suelo ($h_t = h_r = 0.10\text{ m}$), la diferencia de camino geométrico $\Delta d = d_{\text{ref}} - d_{\text{dir}} \approx \frac{2 h_t h_r}{d}$ es milimétrica ($\Delta d \ll \lambda/2$), por lo que el rayo reflejado (invertido $180^\circ$) llega casi al mismo instante que el rayo directo y **lo cancela destructivamente**. Al desarrollar en serie de Taylor para $d > d_c = \frac{4 h_t h_r}{\lambda}$ (distancia crítica de cruce), la potencia recibida deja de caer con $1/d^2$ y **colapsa con la cuarta potencia de la distancia ($1/d^4$, es decir, `-40 dB` por década!)**, haciéndose independiente de $\lambda$ y proporcional al cuadrado de las alturas [[6]](#referencias-bibliograficas):

$$
P_r \approx P_t \cdot G_t \cdot G_r \cdot \frac{(h_t \cdot h_r)^2}{d^4} \qquad \Longrightarrow \qquad P_{r\,[\text{dBm}]} \propto +20\log_{10}(h_t) + 20\log_{10}(h_r) - 40\log_{10}(d)
$$

> **Impacto práctico inmediato y gratuito:** Mira el numerador $(h_t \cdot h_r)^2$ en régimen de dos rayos: si levantas ambos nodos de una caja en el piso ($h = 0.20\text{ m}$) y los fijas en un poste o pared alta a la altura de la vista ($h = 1.60\text{ m}$, un factor $\times 8$ en altura, donde para $d = 40\text{ m}$ ahora $d_c = \frac{4(1.6)(1.6)}{0.123} = \mathbf{83.2\text{ m}} > 40\text{ m}$, sacándolos por completo de la zona de colapso $1/d^4$ y despejando más del $100\%$ de $r_1 = 1.11\text{ m}$!), **recuperas entre `+10 dB` y `+18 dB` de señal real en el receptor sin gastar un solo miliamperio extra de batería**.

---

### 1.3.5 Fenómeno 5 — Desvanecimiento por Multitrayecto (*Multipath Fading*: Rayleigh vs. Rician) y la Regla de $\lambda/2 = 6.15\text{ cm}$

Dentro de un edificio universitario, bodega o vivienda, la señal del `ESP32-S3` no llega por uno ni por dos caminos: rebota simultáneamente en paredes de block, pizarrones metálicos, marcos de aluminio, piso y techo, llegando a la antena receptora como la suma fasorial de $N$ copias con distintas amplitudes $a_k$ y fases $\phi_k = -2\pi d_k / \lambda$ [[6]](#referencias-bibliograficas):

$$
E_{\text{total}} = \sum_{k=1}^{N} a_k \, e^{j\phi_k}
$$

- **Canal Rician (*con componente dominante `LOS`*):** Cuando existe vista directa clara entre ambos nodos más varios ecos secundarios débiles, la envolvente estadística sigue una **distribución de Rice** (caracterizada por el factor $K = P_{\text{LOS}} / P_{\text{ecos}}$): la señal es muy estable (bajo `jitterDb` en nuestro Modo Instalación).
- **Canal Rayleigh (*sin vista directa `NLOS`*):** Cuando hay paredes tapando el camino directo ($K \to 0$) y solo llegan ecos rebotados de magnitud parecida, la envolvente sigue una **distribución de Rayleigh** [[6]](#referencias-bibliograficas). En el espacio tridimensional del cuarto se forma un patrón estacionario de crestas constructivas y **"pozos ciegos" de interferencia destructiva (*deep nulls*)** donde dos ecos principales llegan desfasados $180^\circ$ (diferencia de recorrido de media longitud de onda), hundiendo la señal entre **`-15 dB` y `-25 dB`**.

¿A qué distancia espacial está un pozo destructivo de un máximo constructivo en `2.4 GHz`? Exactamente a un cuarto / media longitud de onda:

$$
\frac{\lambda_{2437}}{2} = \frac{12.30\text{ cm}}{2} = \mathbf{6.15\text{ cm}}
$$

> **Por qué mover el nodo apenas `6 a 10 cm` hace "magia" en interiores:** Si clavas un nodo Semilla a ciegas en un punto de la pared que por mala suerte coincide con un nulo de Rayleigh, verás `RSSI = -86 dBm` (rojo/amarillo) e inestabilidad alta. Si activas la pestaña **Instalar (`Site-Survey`)** de la App Semilla y desplazas la caja apenas **`6 a 10 cm` hacia la izquierda, derecha o arriba**, sales físicamente del nodo de cancelación de fase de `6.15 cm` y no es raro ver saltar el `RSSI` instantáneamente de `-86 dBm` a **`-68 dBm`** (`+18 dB` ganados moviendo un clavo `8 cm`!).

---

### 1.3.6 Fenómeno 6 — Piso de Ruido Térmico, Interferencia Co-Canal en `2.4 GHz`, `SNR` y Margen de Desvanecimiento (*Fade Margin*)

¿Qué impide finalmente decodificar una trama cuando el `RSSI` cae por debajo de `-98 dBm`? Dos enemigos sumados en el denominador de la relación **`SINR`** (*Signal-to-Interference-plus-Noise Ratio*):

#### A. El Piso Físico de Ruido Térmico de Johnson-Nyquist + Figura de Ruido ($NF$)
Cualquier resistencia o antena en equilibrio térmico a temperatura absoluta $T_0 = 290\text{ K}$ ($16.85\text{ }^\circ\text{C}$, estándar IEEE) entrega a una carga adaptada una potencia de agitación térmica de electrones libres igual a $N_{\text{térm}} = k_B \cdot T_0 \cdot BW$, donde $k_B = 1.380649 \times 10^{-23}\text{ J/K}$ es la constante de Boltzmann. Para $BW = 1\text{ Hz}$, la densidad espectral de ruido térmico es:

$$
N_0 = 10\log_{10}\left(\frac{1.380649 \times 10^{-23} \times 290}{10^{-3}\text{ W}}\right) = 10\log_{10}\left(4.0039 \times 10^{-18}\right) \approx \mathbf{-174.0\text{ dBm/Hz}}
$$

Al abrir el filtro del receptor a un ancho de banda $BW$ $[\text{Hz}]$ y sumar el ruido electrónico propio de los transistores del `LNA` y mezclador del chip —cuantificado por su **Figura de Ruido ($NF$, *Noise Figure*, típicamente $NF \approx 5\text{–}6\text{ dB}$ en CMOS `2.4 GHz`)**—, el **Piso de Ruido del Receptor ($N$)** es:

$$
N_{[\text{dBm}]} = -174.0\text{ dBm/Hz} + 10\log_{10}\left(BW_{[\text{Hz}]}\right) + NF_{[\text{dB}]}
$$

- Para un canal `802.11` de $BW = 20\text{ MHz} = 2 \times 10^7\text{ Hz}$ ($10\log_{10}(2\times 10^7) = 73.01\text{ dB}$) con $NF = 6.0\text{ dB}$:

$$
N_{20\text{MHz}} = -174.0 + 73.0 + 6.0 = \mathbf{-95.0\text{ dBm}}
$$

*(En la Sección 1.4 veremos cómo la ganancia de procesamiento $+10.41\text{ dB}$ del código Barker de 11 chips permite al `ESP32-S3` rescatar señales a **`-98.0 dBm`**, ¡$3\text{ dB}$ por debajo del piso de ruido de banda ancha de $20\text{ MHz}$!).*

#### B. Interferencia Co-Canal y Canales No Solapados `1, 6 y 11` en `2.4 GHz`
Aunque el estándar `802.11` numera canales del `1` al `13` separados apenas `5 MHz` entre centros ($f_c(ch) = 2407 + 5 \cdot ch\text{ [MHz]}$), cada portadora Wi-Fi ocupa **`20–22 MHz` de ancho**. Por tanto, en América (`Canales 1 al 11`) **solo existen tres canales ortogonales que no se pisan entre sí**:
- **Canal 1:** centro en `2412 MHz` (`2401–2423 MHz`).
- **Canal 6 (`MESH_WIFI_CHANNEL = 6` en `config.h`):** centro en **`2437 MHz`** (`2426–2448 MHz`).
- **Canal 11:** centro en `2462 MHz` (`2451–2473 MHz`).

*(Nota de coexistencia `BLE` [[26]](#referencias-bibliograficas): Los tres canales primarios de anuncio de Bluetooth Low Energy —Canales 37, 38 y 39— fueron colocados estratégicamente por el Bluetooth SIG en **`2402 MHz`**, **`2426 MHz`** y **`2480 MHz`**, justo en los huecos guarda entre los canales Wi-Fi `1`, `6` y `11` para que `BLE` y `ESP-NOW` coexistan con mínima interferencia mutua!).*

#### C. Presupuesto de Enlace (*Link Budget*) y Margen de Desvanecimiento (*Fade Margin*)
El **Margen de Desvanecimiento ($FM$)** es el "colchón de seguridad" en decibelios entre la potencia real promedio recibida ($\text{RSSI}_{\text{prom}}$) y la sensibilidad mínima de corte del receptor ($S_{\text{mín}} = -98\text{ dBm}$):

$$
FM_{[\text{dB}]} = \text{RSSI}_{\text{prom [dBm]}} - S_{\text{mín [dBm]}}
$$

- **¿Por qué un enlace instalado con $FM = 2\text{ dB}$ (`RSSI = -96 dBm`) fracasa en la vida real?** Porque funciona apenas en un laboratorio vacío y seco a medianoche, pero a la mañana siguiente cuando entran estudiantes al pasillo (`-8 dB` de sombra humana), cae un aguacero sobre los árboles (`-5 dB`) o se enciende un router vecino elevando el piso de interferencia (`+6 dB`), el enlace entra en déficit negativo y pierde el $90\%$ de los paquetes.
- **Justificación matemática de los umbrales de `meshInstallGetReport()` (`mesh_net.cpp`, líneas 1626–1634):**
  En Semilla `v3.3`, el asistente de instalación rechaza como *Límite/Inestable* (`verdict = 1`, amarillo) cualquier ubicación con `avgRssi <= -77 dBm`, `pdrPct < 85%` o fluctuación `jitterDb > 15 dB`, y solo otorga veredicto **ÓPTIMO (`verdict = 2`, verde)** cuando **`avgRssi >= -76 dBm`** con **`PDR >= 85 %`**. Ese umbral garantiza físicamente:

$$
FM_{\text{Semilla}} = (-76.0\text{ dBm}) - (-98.0\text{ dBm}) \ge \mathbf{22.0\text{ dB}} \quad (\text{un colchón de factor } \ge 158\times \text{ en potencia})
$$

  capaz de absorber lluvia tropical, paso de personas y variaciones térmicas sin perder conectividad.

---

### 1.3.7 Manual Práctico de Ingeniería: *"¿Por qué se cayó mi enlace y qué hago paso a paso para mejorarlo?"*

Cuando estés desplegando nodos Semilla en un campus universitario o comunidad rural y un enlace marque rojo (`verdict = 0`, `RSSI <= -85 dBm` o `PDR < 60 %`) o amarillo (`verdict = 1`), aplica en orden estricto estas **ocho intervenciones de ingeniería**, de menor costo a mayor impacto estructural:

1. **Elevar ambos nodos para despejar el `60 %` de la 1.ª Zona de Fresnel (`+10 a +18 dB` gratis):**
   Jamás instales un nodo a nivel del piso, sobre bancas bajas ni a altura de cintura (`< 1 m`), donde el rebote terrestre de dos rayos ($1/d^4$) y los cuerpos humanos aniquilan la señal. Sube la caja a **`1.8 m – 2.5 m`** de altura (sobre el dintel de puertas o en postes altos).
2. **Micro-desplazamiento espacial de $\lambda/2 \approx 6\text{–}12\text{ cm}$ guiado por `Site-Survey` (`+8 a +18 dB` en interiores):**
   Antes de taladrar la pared, abre en tu teléfono la pestaña **Instalar** (que dispara sondas `PKT_PING` reales cada `600 ms` y emite pitidos de `210 Hz` a `980 Hz` según el veredicto) y barre lentamente la posición del nodo en un círculo de `10 a 25 cm`. Salir de un nulo de multitrayecto de Rayleigh cuesta cero quetzales y estabiliza `jitterDb < 8 dB`.
3. **Alinear polarizaciones y respetar la zona de exclusión (*Keep-Out*) de `15–20 mm` de la antena PCB (`+6 a +20 dB`):**
   Verifica que todos los nodos estén montados en la **misma orientación** (por ejemplo, todos verticales con la antena del `ESP32-S3-WROOM-1` apuntando hacia arriba y asomando fuera del borde del PCB base) [[4]](#referencias-bibliograficas). Abre la caja y comprueba que ni la batería `18650/LiPo`, ni el módulo `IP5310`, ni los cables Dupont `I²C` hayan quedado doblados encima de la pista en zig-zag de la antena del `ESP32-S3`, y que la caja sea de plástico (`ABS`, `PLA`, policarbonato), nunca metálica.
4. **Insertar un Nodo Repetidor en esquinas o vanos de ventana (Arquitectura Multi-Salto `TTL = 4`):**
   No intentes atravesar en diagonal tres muros de concreto armado (`3 × 15 dB = 45 dB` perdidos). Aprovecha que cada `ESP32-S3` de Semilla tiene `POL_RELAY` activo por defecto: coloca un nodo intermedio frente a una ventana o en el vértice en `"L"` del pasillo. Dos saltos limpios de `-62 dBm` tardan apenas `~25 ms` extra y entregan `PDR > 98 %`.
5. **Auditoría espectral y cambio al canal ortogonal más limpio (`Canal 1`, `6` u `11`):**
   Si el `RSSI` es fuerte (`-65 dBm`) pero el `PDR` cae al `60 %` y hay muchas retransmisiones (`g_stats.retries` sube), el problema **no es falta de señal sino interferencia co-canal** (por ejemplo, un Access Point universitario transmitiendo video pesado exactamente en el Canal 6). Escanea el espectro Wi-Fi con el celular y, si el Canal 1 (`2412 MHz`) o el Canal 11 (`2462 MHz`) están vacíos, cambia `MESH_WIFI_CHANNEL` en `config.h` para toda la malla.
6. **Migrar nodos exteriores críticos a `ESP32-S3-WROOM-1U` con antena externa de `50 Ω` (`+5 a +12 dB`):**
   Espressif fabrica dos versiones pin-a-pin idénticas del módulo `N16R8` [[4]](#referencias-bibliograficas): `WROOM-1` (antena PCB integrada `~2 dBi`) y **`WROOM-1U`** (sin antena PCB, con conector coaxial miniatura `U.FL / IPEX` de `50 Ω`). En nodos montados en postes exteriores o dentro de gabinetes estancos `IP65`, usar el `WROOM-1U` con un pigtail corto (`< 15 cm`) hacia una antena externa omnidireccional de `5–6 dBi` (o una antena directiva patch/Yagi de `9–12 dBi` apuntando de un edificio a otro) multiplica por `2×` a `4×` el alcance en campo abierto.
7. **Mantener anclada la capa física en `802.11b DSSS 1 Mbps` (`WIFI_PHY_RATE_1M_L`):**
   Nunca elimines el bloque `esp_now_set_peer_rate_config()` en `transport_espnow.cpp` (líneas 107–113): frente a la tasa por defecto de `OFDM` o `CCK 11 Mbps`, mantenerse en `1 Mbps` con preámbulo largo aporta entre `+10 dB` y `+16 dB` adicionales de sensibilidad en el receptor (`-98 dBm`) [[4]](#referencias-bibliograficas), [[5]](#referencias-bibliograficas).
8. **Salto troncal heterogéneo con `LoRa Semtech SX1276` a `915 MHz` (`+50.5 dB` adicionales de Link Budget):**
   Cuando haya que cruzar `1 km` a `5 km` de valle agrícola o bosque húmedo entre dos comunidades donde no hay dónde alimentar repetidores `2.4 GHz` cada `80–150 m`, se suelda el módulo `SX1276` (`915 MHz`) en el puerto `FSPI` ya reservado en nuestra placa (`NSS=10, MOSI=11, SCK=12, MISO=13, RST=14, DIO0=9`): su presupuesto de enlace sube de `117.5 dB` a **`168.0 dB`** [[14]](#referencias-bibliograficas), uniendo dos islas completas de malla `ESP-NOW`.

---

<a id="sec-1-4"></a>

## 1.4 Modulación `802.11b DSSS 1 Mbps` (Secuencia Barker de 11 Chips) y Estimación Matemática de Distancia en Metros

### 1.4.1 ¿Por qué `OFDM 64-QAM` se corta de golpe mientras `DBPSK + Barker 11-Chip DSSS` alcanza `-98 dBm`?

Una onda sinusoidal pura $\cos(2\pi f_c t)$ no transporta información: para enviar bits debemos **modular** su amplitud, frecuencia o fase. En Wi-Fi moderno (`802.11g/n`), las tasas altas (`54–150 Mbps`) usan **`OFDM` con constelación `64-QAM`**, empaquetando $6\text{ bits}$ en cada símbolo mediante 64 puntos diminutos de amplitud y fase. Para distinguir un punto de su vecino sin equivocarse, el receptor exige una relación señal a ruido alta ($\text{SNR} \ge 25\text{ dB}$, es decir, `RSSI >= -70 dBm`).

En **Semilla**, nuestros paquetes completos pesan a lo sumo `222 bytes` (`1776 bits`). No necesitamos `150 Mbps` para enviar `222 bytes`: necesitamos **robustez extrema tras muros de concreto**. Por eso, en `Semilla_v2_ESPNOW/transport_espnow.cpp` (líneas 106–113) forzamos explícitamente al hardware de banda base del `ESP32-S3` a usar la cláusula 15/16 del estándar **`IEEE Std 802.11-2020`** (`WIFI_PHY_MODE_11B`, `WIFI_PHY_RATE_1M_L`) [[5]](#referencias-bibliograficas):

```cpp
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 2, 0)
  esp_now_rate_config_t rateCfg = {};
  rateCfg.phymode = WIFI_PHY_MODE_11B;
  rateCfg.rate    = WIFI_PHY_RATE_1M_L;   // 1 Mbps DSSS con Preámbulo Largo
  rateCfg.ersu    = false;
  rateCfg.dcm     = false;
  esp_now_set_peer_rate_config(BROADCAST_MAC, &rateCfg);
#endif
```

*(Observa la elegancia de esta llamada de `ESP-IDF 5.2+`: aplica `1 Mbps DSSS` exclusivamente al `BROADCAST_MAC` de nuestra malla `ESP-NOW`, sin frenar la velocidad `802.11n` con la que el `SoftAP` sirve la aplicación web a un iPhone conectado localmente!).*

¿Cómo funciona físicamente **`1 Mbps DSSS` (*Direct-Sequence Spread Spectrum*)**? Combina dos escudos matemáticos [[5]](#referencias-bibliograficas):
1. **Modulación Diferencial Binaria de Fase (`DBPSK`, *Differential Binary Phase-Shift Keying*):** Solo existen **dos estados de fase** separados por el máximo ángulo geométrico posible ($180^\circ$): mantener la fase respecto al símbolo anterior codifica un bit, e invertirla $180^\circ$ codifica el opuesto. Al ser *diferencial*, el receptor ni siquiera necesita mantener un lazo de fase absoluto inmune a derivas rápidas por multitrayecto.
2. **Ensanchamiento por Secuencia de Barker de 11 Chips ($11\text{ Mchips/s}$):** Cada bit individual de datos a $R_b = 1\text{ Mbps}$ ($T_b = 1\text{ }\mu\text{s}$) **no** se transmite como un único pulso, sino multiplicado (`XOR`) por el **código de Barker de longitud $N = 11$** especificado en `IEEE 802.11` [[5]](#referencias-bibliograficas):

$$
\mathbf{b}_{11} = \left[+1,\; -1,\; +1,\; +1,\; -1,\; +1,\; +1,\; +1,\; -1,\; -1,\; -1\right]
$$

   Esta secuencia específica de $+1$ y $-1$ posee una propiedad matemática extraordinaria en su función de **autocorrelación aperiódica** $R_{bb}[k] = \sum_{i} b_i b_{i+k}$:
   - Cuando el correlador del receptor se alinea exactamente con el bit ($k = 0$), los 11 chips se suman coherentemente en voltaje dando un pico gigante de altura **`+11`** (potencia proporcional a $11^2 = 121$).
   - Para **cualquier** eco desplazado por rebotes en paredes ($k \neq 0$), los signos positivos y negativos se cancelan entre sí dejando lóbulos laterales de apenas **`0` o `-1`** ($|R_{bb}[k \neq 0]| \le 1$, ¡un rechazo de ecos de $20\log_{10}(11/1) = \mathbf{20.8\text{ dB}}$!).
   - Frente al ruido térmico aleatorio (que no está correlacionado chip a chip, por lo que su potencia solo suma linealmente $\times 11$ mientras la señal suma coherentemente $\times 11^2$), el correlador entrega una **Ganancia de Procesamiento ($G_p$)** de:

$$
G_p = 10 \cdot \log_{10}(11) \approx \mathbf{+10.41\text{ dB}}
$$

   Ahora cierra perfectamente el rompecabezas físico de la Sección 1.3.6: aunque el piso de ruido en los `20 MHz` del canal es de `-95.0 dBm`, al entrar una señal de **`-98.0 dBm`** ($3\text{ dB}$ enterrada bajo el ruido de banda ancha) el correlador Barker de 11 chips le suma $+10.41\text{ dB}$ de ganancia de procesamiento, emergiendo a la salida del integrador con una relación energía de bit a ruido $E_b / N_0 \approx -3.0 + 10.41 \approx \mathbf{+7.4\text{ dB}}$ (más el colapso de ancho de banda efectivo a $1\text{ MHz}$, superando los $\sim 10\text{ dB}$ requeridos por `DBPSK` para tasa de error de trama $< 8\%$) [[4]](#referencias-bibliograficas), [[5]](#referencias-bibliograficas).

---

### 1.4.2 Modelo *Log-Distance Path Loss* con *Shadowing* Gaussiano y Disección de `estMeters()` en `app.js`

En entornos terrestres reales con suelo, muebles y paredes, la pérdida media de trayecto a distancia $d \ge d_0$ se modela mediante la ley empírica-física **Log-Distance Path Loss con *Log-Normal Shadowing*** de Rappaport [[6]](#referencias-bibliograficas):

$$
\text{PL}(d)_{[\text{dB}]} = \text{PL}(d_0)_{[\text{dB}]} + 10 \cdot n \cdot \log_{10}\left(\frac{d}{d_0}\right) + X_\sigma
$$

donde:
- $d_0 = 1\text{ m}$ es la distancia cercana de referencia en campo lejano.
- $P_{1\text{m}} = P_{\text{TX}} + G_{\text{TX}} + G_{\text{RX}} - \text{PL}(1\text{ m})$ es el `RSSI` promedio medido a **1 metro** libre. Veamos cuánto predice la física para dos `ESP32-S3-WROOM-1` ($P_{\text{TX}} = +19.5\text{ dBm}$, $G_t \approx G_r \approx +0.5\text{ a }+2.0\text{ dBi}$ promedio azimutal, $\text{FSPL}(1\text{ m}, 2437\text{ MHz}) = 0 + 67.74 - 27.55 = 40.19\text{ dB}$, más $\sim 1.5\text{ dB}$ de pérdidas de acople PCB/caja): $+19.5 + 1.0 + 1.0 - 40.2 - 1.3 = \mathbf{-40.0\text{ dBm}}$! Exactamente la constante `tx1m = -40` calibrada experimentalmente en `Semilla_App/www/app.js` (línea 531).
- $n$ es el **exponente de pérdida de trayecto** (*Path Loss Exponent*) [[6]](#referencias-bibliograficas):
  - Espacio libre puro: $n = 2.0$.
  - Exteriores / patio abierto con suelo y objetos dispersos (`rfEnv === 'open'` en `app.js`): **$n = 2.2$**.
  - Interiores con muros de mampostería/concreto (`rfEnv === 'indoor'` en `app.js`): **$n = 3.1$** (en edificios muy densos puede llegar a $3.5\text{–}4.0$).
- $X_\sigma \sim \mathcal{N}(0, \sigma^2)$ es una variable aleatoria gaussiana en `dB` de media cero y desviación estándar $\sigma \approx 4\text{ a }8\text{ dB}$ que representa el **ensombrecimiento (*Shadowing*)**: dos puntos situados exactamente a $8\text{ m}$ del transmisor pueden tener diferente número de columnas o armarios en el medio.

Tomando el valor esperado ($X_\sigma = 0$), el `RSSI` medio a distancia $d$ es $\text{RSSI}(d) = P_{1\text{m}} - 10 n \log_{10}(d)$. Despejando $d$ en metros obtenemos el estimador inverso programado en `Semilla_App/www/app.js` (líneas 529–537):

$$
\hat{d}_{[\text{m}]} = 10^{\left(\frac{P_{1\text{m}} - \text{RSSI}}{10 \cdot n}\right)}
$$

```javascript
  // Semilla_App/www/app.js (líneas 529–537)
  function estMeters(rssi) {
    if (rssi === undefined || rssi === null || rssi <= -115) return '--';
    const tx1m = -40; // RSSI calibrado a 1 m (ESP32-S3 +19.5 dBm antena PCB)
    const n = (rfEnv === 'open') ? 2.2 : 3.1; // 2.2 campo abierto | 3.1 interiores/paredes
    const d = Math.pow(10, (tx1m - rssi) / (10 * n));
    if (d < 1) return '<1 m';
    if (d < 10) return `~${d.toFixed(1)} m`;
    return `~${Math.round(d)} m`;
  }
```

#### Límites físicos de `estMeters()` (análisis de sensibilidad de ingeniería):
¿Por qué la interfaz antecede siempre una tilde (`~5.1 m`, `~28 m`) y nunca afirma precisión centimétrica? Derivemos el efecto de una perturbación $\Delta\text{RSSI}$ causada por *Shadowing* o multitrayecto ($X_\sigma = \pm 6\text{ dB}$):

$$
\frac{\hat{d}_{\text{perturbado}}}{\hat{d}_{\text{real}}} = 10^{\left(\frac{\pm X_\sigma}{10 \cdot n}\right)}
$$

Para $n = 3.1$ y una variación típica de $X_\sigma = \pm 6\text{ dB}$, el factor multiplicativo es $10^{\pm 6/31} = 10^{\pm 0.1935} \implies \mathbf{[0.64\times,\; 1.56\times]}$ (un nodo real a $10\text{ m}$ puede estimarse entre `~6.4 m` y `~15.6 m` según si está detrás de una puerta de madera o de una columna de concreto). En ingeniería de RF, para medir distancia con precisión de $\pm 10\text{ cm}$ no se usa `RSSI` (amplitud), sino tiempo de vuelo (`ToF / IEEE 802.11mc FTM` o `UWB`); el estimador por `RSSI` de Semilla cumple una función operativa de **orden de magnitud topológico** para el administrador en campo sin hardware adicional.

| `RSSI` Medido | Distancia Estimada `Entorno: Paredes` ($n = 3.1$) | Distancia Estimada `Entorno: Abierto` ($n = 2.2$) | Interpretación Operativa en `Semilla v3.3` |
|---:|---:|---:|---|
| **`-40 dBm`** | `1.0 m` | `1.0 m` | Nodos sobre la misma mesa de laboratorio. |
| **`-55 dBm`** | `~3.0 m` | `~4.8 m` | Mismo salón o patio cercano (`verdict = 3`, Excelente). |
| **`-62 dBm`** | `~5.1 m` | `~10 m` | Cruce de 1–2 muros interiores o patio medio (inicio de zona Óptima). |
| **`-72 dBm`** | `~11 m` | `~28 m` | Punto dulce de máxima cobertura estable (`verdict = 2`, Óptimo, $FM = 26\text{ dB}$). |
| **`-76 dBm`** | `~15 m` | `~43 m` | Frontera de instalación recomendada (`FM = 22 dB`). |
| **`-85 dBm`** | `~28 m` | `~111 m` | Límite de corte en `Site-Survey` (`verdict = 0`: instalar nodo repetidor antes!). |

---

<a id="sec-1-5"></a>

## 1.5 Anatomía Completa de un Paquete en el Aire: Desde el Preámbulo Físico `802.11` hasta los Bytes de Semilla

Cuando `meshTick()` llama a `transportBroadcast(wire, totalLen)` (`mesh_net.cpp`, línea 1280), nuestros bytes no flotan desnudos en el éter: son encapsulados como una **muñeca rusa de cuatro niveles** por `crypto_mesh.cpp`, el driver `ESP-NOW` de Espressif [[3]](#referencias-bibliograficas) y el módem de silicio `IEEE 802.11b` del `ESP32-S3` [[5]](#referencias-bibliograficas).

### 1.5.1 Diagrama de Encapsulación Byte por Byte en el Aire (`IEEE 802.11b` + `ESP-NOW` + `Semilla v3.3`)

```text
====================================================================================================
 NIVEL 1: CAPA FÍSICA PLCP IEEE 802.11b (WIFI_PHY_RATE_1M_L — 192 bits = 192 µs @ 1 Mbps DBPSK)
====================================================================================================
+----------------------------------------------+---------------------------------------------------+
| PLCP Preamble (144 bits = 18 B equiv.)       | PLCP Header (48 bits = 6 B equiv.)                |
| • SYNC: 128 bits scrambled '1's (AGC + reloj)| • SIGNAL : 0x0A (8b -> indica tasa 1.0 Mbps)      |
| • SFD : 0xF3A0 (16 bits Start Frame Delim.)  | • SERVICE: 0x00 (8b)                              |
|                                              | • LENGTH : 16b (µs que dura la MPDU en el aire)   |
|                                              | • CRC-16 : 16b (protección de cabecera física)    |
+----------------------------------------------+---------------------------------------------------+
                                               │
                                               ▼
====================================================================================================
 NIVEL 2: TRAMA MAC IEEE 802.11 — MANAGEMENT ACTION FRAME (MPDU transmitida a 1 Mbps Barker DSSS)
====================================================================================================
 [A] CABECERA MAC IEEE 802.11 (24 Bytes)
+------------------+------------------+-------------------------+-------------------------+
| Frame Control    | Duration / ID    | Address 1 (RA / DA)     | Address 2 (TA / SA)     |
| 2 B: 0x00D0      | 2 B: 0x0000      | 6 B: FF:FF:FF:FF:FF:FF  | 6 B: MAC WIFI_IF_STA    |
| (Type=00 Mgmt,   | (Broadcast: sin  | (Broadcast físico a     | del ESP32-S3 emisor     |
|  Sub=1101 Action,|  reserva NAV de  |  todos los vecinos en   | (de aquí sale src_addr  |
|  ToDS=0,FromDS=0)|  ACK Capa 2)     |  Canal 6 = 2437 MHz)    |  y rx_ctrl->rssi [dBm]) |
+------------------+------------------+-------------------------+-------------------------+
| Address 3 (BSSID)         | Sequence Control |
| 6 B: FF:FF:FF:FF:FF:FF    | 2 B (Frag + Seq  |
| (Sin AP asociado!)        |  del silicio MAC)|
+---------------------------+------------------+
                                               │
 [B] ENVOLTURA VENDOR-SPECIFIC ESP-NOW (15 Bytes antes del Body) [Ref. 3]
+--------------+-----------------+------------------+----------------------------------------------+
| Category     | OUI Espressif   | Random Values    | Vendor-Specific IE (7 B cabecera + Body N B) |
| 1 B: 0x7F    | 3 B: 18:FE:34   | 4 B: aleatorios  | • Element ID : 1 B = 0xDD (221)              |
| (Vendor-Spec |                 | del driver Wi-Fi | • Length     : 1 B = (5 + N)                 |
|  Action)     |                 |                  | • OUI        : 3 B = 18:FE:34                |
|              |                 |                  | • Type       : 1 B = 0x04 (Protocolo ESP-NOW)|
|              |                 |                  | • Version    : 1 B = 0x01 (ESP-NOW v1)       |
+--------------+-----------------+------------------+----------------------------------------------+
                                               │
 [C] BODY ESP-NOW = ARREGLO wire[0..N-1] DE SEMILLA v3.3 (N <= 250 B; máx real N = 222 B en Chat)
+--------------------------------------------------------------------------------------------------+
| 1. MeshHeader (14 Bytes en claro: 11 B inmutables autenticados como AAD + 3 B mutables por salto)|
|    [0]magic='S'(0x53) [1]ver=3 [2]type [3]qos [4]originId [5]lastHopId* [6]dstId                 |
|    [7]ttl*            [8]hops* [9]flags       [10..11]bootId (LE)       [12..13]seq (LE)         |
+---------------------------------+---------------------------------+------------------------------+
| 2. msgToken (4 Bytes)           | 3. authTag (8 Bytes = 64 bits)  | 4. Payload Cifrado (L Bytes) |
|    Offsets [14..17]: esp_random |    Offsets [18..25]: Etiqueta   |    Offsets [26..26+L-1]:     |
|    TRNG físico único por envío  |    AEAD AES-256-GCM anti-fraude |    AES-256-GCM (6 a 196 B)   |
+---------------------------------+---------------------------------+------------------------------+
                                               │
 [D] COLA DE INTEGRIDAD FÍSICA MAC IEEE 802.11 (4 Bytes)
+--------------------------------------------------------------------------------------------------+
| FCS — Frame Check Sequence (4 Bytes = Polinomio CRC-32 IEEE 802.11)                              |
| Calculado al transmitir y verificado en silicio al recibir: si 1 solo bit se corrompe por ruido, |
| la banda base descarta la trama en hardware antes de invocar onEspNowRecv().                     |
+--------------------------------------------------------------------------------------------------+
```

#### Cálculo exacto del tiempo de ocupación del canal (*Airtime*) de un mensaje de Chat máximo:
Para el paquete más grande de todo el protocolo Semilla (`PKT_CHAT`: $14\text{ B hdr} + 12\text{ B crypto} + 196\text{ B payload} = \mathbf{222\text{ B}}$ de Body `ESP-NOW`):
- Tamaño total de la `MPDU` MAC `802.11`: $24\text{ B (MAC Hdr)} + 15\text{ B (ESP-NOW Hdr)} + 222\text{ B (Semilla)} + 4\text{ B (FCS CRC-32)} = \mathbf{265\text{ bytes}} = 2120\text{ bits}$.
- Tiempo total en el aire a `1.0 Mbps` incluyendo el preámbulo físico `PLCP` de $192\text{ }\mu\text{s}$:

$$
t_{\text{aire,chat}} = 192\text{ }\mu\text{s} + \frac{2120\text{ bits}}{1 \times 10^6\text{ bits/s}} = 192\text{ }\mu\text{s} + 2120\text{ }\mu\text{s} = \mathbf{2312\text{ }\mu\text{s}} \approx \mathbf{2.31\text{ milisegundos}}
$$

Y para una confirmación `PKT_ACK` ($14 + 12 + 6 = \mathbf{32\text{ B}}$ Semilla $\implies 75\text{ B}$ `MPDU` $= 600\text{ bits}$): $t_{\text{aire,ack}} = 192 + 600 = \mathbf{0.79\text{ milisegundos}}$!

---

### 1.5.2 Disección Byte por Byte de los 14 Bytes de `MeshHeader` (`packet.h`)

La estructura `MeshHeader` se declara con `__attribute__((packed))` y está blindada en tiempo de compilación mediante `static_assert(sizeof(MeshHeader) == 14, ...)` (`packet.h`, líneas 88–103) para evitar que el compilador `xtensa-esp32s3-elf-g++` inserte bytes invisibles de alineación (*padding*). Como el procesador `Xtensa LX7` del `ESP32-S3` es **Little-Endian**, los enteros de 16 bits (`bootId`, `seq`) colocan primero su byte menos significativo (`LSB`) y luego el más significativo (`MSB`).

| Offset (Byte) | Campo en `MeshHeader` | Tipo C++ | Tamaño | Autenticado en `AAD` (`11 B`) | Función Exacta en el Motor de Malla (`mesh_net.cpp` / `crypto_mesh.cpp`) |
|---:|---|---|---:|:---:|---|
| **`0`** | `magic` | `uint8_t` | `1 B` | Sí (`aad[0]`) | Firma mágica **`0x53` (`'S'`)**. Descarta en $O(1)$ tramas `ESP-NOW` ajenas que compartan el Canal 6. |
| **`1`** | `version` | `uint8_t` | `1 B` | Sí (`aad[1]`) | Versión del protocolo binario (**`3`** = `MESH_PROTO_VERSION`). |
| **`2`** | `type` | `uint8_t` | `1 B` | Sí (`aad[2]`) | Identificador del tipo de carga (`1..10`, `enum PktType`); también forma `iv[1]` del Nonce `AES-GCM`. |
| **`3`** | `qos` | `uint8_t` | `1 B` | Sí (`aad[3]`) | Prioridad estricta de tráfico: `0 = QOS_CRITICAL`, `1 = QOS_HIGH`, `2 = QOS_NORMAL`. |
| **`4`** | `originId` | `uint8_t` | `1 B` | Sí (`aad[4]`) | ID lógico (`1..250`) del nodo que **creó originalmente** el paquete (jamás cambia en los saltos). |
| **`5`** | `lastHopId` | `uint8_t` | `1 B` | **No** *(mutable)* | ID del último nodo que emitió esta copia al aire. Al reenviar, cada repetidor escribe `f.hdr.lastHopId = g_myId`, permitiendo saber por cuál vecino llegó (`viaNodeId`) y medir el `directRssi` real de ese enlace. |
| **`6`** | `dstId` | `uint8_t` | `1 B` | Sí (`aad[5]`) | Destinatario lógico: `0xFF (255)` = `MESH_DST_BROADCAST` (toda la malla), o `1..250` = Unicast lógico multi-salto. |
| **`7`** | `ttl` | `uint8_t` | `1 B` | **No** *(mutable)* | *Time-To-Live* de saltos: nace en `MESH_MAX_TTL = 4` y cada repetidor ejecuta `f.hdr.ttl--`. Al llegar a `0` muere, impidiendo bucles infinitos. |
| **`8`** | `hops` | `uint8_t` | `1 B` | **No** *(mutable)* | Contador de saltos recorridos: nace en `0` (`Directo`) y cada repetidor ejecuta `f.hdr.hops++`. |
| **`9`** | `flags` | `uint8_t` | `1 B` | Sí (`aad[6]`) | Máscara de bits: `0x01 = MFLAG_NEED_ACK`, `0x02 = MFLAG_IS_SOS`, `0x04 = MFLAG_REPLAYED` (*Store-and-Forward*). |
| **`10..11`** | `bootId` | `uint16_t` | `2 B` | Sí (`aad[7..8]`) | ID aleatorio de encendido de 16 bits (`esp_random()`, `1..65535`) del nodo origen; distingue reinicios de batería. |
| **`12..13`** | `seq` | `uint16_t` | `2 B` | Sí (`aad[9..10]`) | Número de secuencia monotónico (`1..65535`) generado por `nextSeq()` en el nodo origen. |

---

### 1.5.3 Catálogo Completo de los 10 Tipos de Paquete de `Semilla v3.3`

Cada uno de los 10 tipos definidos en `enum PktType` (`packet.h`, líneas 20–31) cumple una responsabilidad específica y cabe holgadamente debajo del límite duro de **`250 bytes`** de `ESP-NOW` [[3]](#referencias-bibliograficas):

| ID | Constante `PktType` | Estructura C++ (`packet.h`) | Payload (`L`) | Bytes en Semilla (`14 + 12 + L`) | Cola `QoS` | Destino Típico (`dstId`) | Misión en la Red Descentralizada |
|---:|---|---|---:|---:|---|---|---|
| **`1`** | `PKT_BEACON` | `BeaconPayload` | `44 B` | **`70 B`** | `QOS_NORMAL (2)` | `0xFF` (Broadcast) | Anuncio cada `4000 ms`: nombre, `uptime`, batería, `PDR`, hasta 4 vecinos con `RSSI`, políticas, máscara `I²C`, reloj `RTC` y anuncio de Servidor MicroSD (`hasSdHub`). |
| **`2`** | `PKT_TELEMETRY` | `TelemetryPayload` | `36 B` | **`62 B`** | `QOS_NORMAL (2)` | `0xFF` (Broadcast) | Difusión cada `6000 ms` de variables ambientales/eléctricas, estado de batería, RAM libre y `PDR`; se registra en CSV local y en el `SD Hub`. |
| **`3`** | `PKT_CHAT` | `ChatPayload` | `196 B` | **`222 B`** *(máx)* | `QOS_HIGH (1)` o `QOS_CRITICAL (0)` si `SOS` | `0xFF` (o nodo en sync) | Mensajería humana (hasta `149 chars`), alertas `SOS` y mensajes privados `DM` (`fromCarnet -> toCarnet`), con flag `MFLAG_NEED_ACK`. |
| **`4`** | `PKT_ACK` | `AckPayload` | `6 B` | **`32 B`** | `QOS_HIGH (1)` | `originId` (`1..250`) | Confirmación explícita extremo-a-extremo (`ackOriginId, ackHops, ackBootId, ackSeq`) que enciende la doble verificación `✓✓`. |
| **`5`** | `PKT_PING` | `PingPayload` | `12 B` | **`38 B`** | `QOS_HIGH (1)` | `0xFF` (Broadcast) | Sonda de diagnóstico manual (`Red & QoS`) y sonda rápida cada `600 ms` del asistente de instalación RF (`Site-Survey`). |
| **`6`** | `PKT_PONG` | `PingPayload` | `12 B` | **`38 B`** | `QOS_HIGH (1)` | `originId` del Ping | Respuesta inmediata devolviendo `originMs` intacto (para medir `RTT` exacto sin relojes sincronizados), `rxRssi` y `rxHops`. |
| **`7`** | `PKT_ADMIN_CMD` | `AdminCmdPayload` | `32 B` | **`58 B`** | `QOS_CRITICAL (0)` | `targetId` o `0xFF` | Reconfiguración remota autenticada (`MESH_ADMIN_SECRET = 0x53454D33UL`): cambiar ID, nombre, permisos `POL_*`, horario o reiniciar. |
| **`8`** | `PKT_TIME_SYNC` | `TimeSyncPayload` | `8 B` | **`34 B`** | `QOS_HIGH (1)` | `0xFF` (Broadcast) | Propaga la hora `unixEpoch` y huso horario (`UTC-6 = -360 min` en Guatemala) a todos los nodos y actualiza módulos `RTC I²C`. |
| **`9`** | `PKT_USER_SYNC` | `UserSyncPayload` | `36 B` | **`62 B`** | `QOS_HIGH (1)` | `0xFF` o nodo en sync | Replicación distribuida de cuentas de usuario (`carnet`, `name`, `passHash`, máscara de permisos `UPERM_*`). |
| **`10`** | `PKT_SYNC_REQ` | `SyncReqPayload` | `6 B` | **`32 B`** | `QOS_HIGH (1)` | `g_sdHubId` o `0xFF` | Petición automática de un nodo recién encendido o recuperado para recibir en goteo cuentas e historial reciente. |

---

### 1.5.4 Acceso al Medio `CSMA/CA`, el Problema del Nodo Oculto y Por Qué el Broadcast `802.11` NO Tiene `ACK` de Capa 2

Como todos los nodos Semilla comparten exactamente la misma frecuencia (`2437 MHz`), si dos nodos cercanos transmiten en el mismo milisegundo sus ondas se superponen en la antena de un tercer receptor y ambas tramas se destruyen (**colisión RF**). A diferencia de Ethernet por cable (`CSMA/CD`, que detecta colisiones mientras transmite), un radio transceptor **no puede escuchar el aire mientras transmite** porque sus propios `+19.5 dBm` ciegan por completo sus `-98 dBm` de recepción ($117.5\text{ dB}$ de diferencia!).

Por ello, el hardware MAC del `ESP32-S3` ejecuta automáticamente la función de coordinación distribuida **`DCF / CSMA/CA` (*Carrier Sense Multiple Access with Collision Avoidance*)** de `IEEE 802.11` [[5]](#referencias-bibliograficas):
1. **`CCA` (*Clear Channel Assessment*) + `DIFS` (*Distributed Inter-Frame Space*, $50\text{ }\mu\text{s}$ en `802.11b`):** Antes de transmitir, el receptor escucha el Canal 6. Si detecta energía RF o preámbulos `802.11` en curso, congela su transmisor. Solo cuando el aire permanece en silencio continuo durante `DIFS` pasa al siguiente paso.
2. **Conteo regresivo aleatorio (*Random Backoff*):** Si el canal estaba ocupado, el hardware sortea un entero uniforme $k \in [0, CW_{\text{mín}}]$ (con $CW_{\text{mín}} = 31$ ranuras de $20\text{ }\mu\text{s}$ en `802.11b`) y espera $k \times 20\text{ }\mu\text{s}$ escuchando entre cada ranura para que dos nodos que esperaban el final del mismo paquete no disparen juntos.

Sin embargo, `CSMA/CA` de Capa 2 tiene **dos limitaciones estructurales críticas** que justifican toda la ingeniería de Capa 3 que programamos en `mesh_net.cpp`:

1. **El Problema del Nodo Oculto (*Hidden Node Problem*):**
   Imagina `Nodo A` $\longleftrightarrow$ `Nodo B` $\longleftrightarrow$ `Nodo C`, donde `A` y `C` están separados por $60\text{ m}$ y muros gruesos: `A` escucha a `B` y `C` escucha a `B`, pero **`A` NO alcanza a escuchar a `C`**. Cuando `A` transmite hacia `B`, `C` ejecuta `CCA`, cree falsamente que el aire está libre, transmite al mismo tiempo y **destruye el paquete en la antena de `B`**! *(En tramas broadcast además no existe apretón `RTS/CTS` previo).*
2. **En `IEEE 802.11`, las tramas *Broadcast* (`RA = FF:FF:FF:FF:FF:FF`) PROHÍBEN el `ACK` automático de Capa 2 [[5]](#referencias-bibliograficas):**
   ¿Por qué? Porque si frente al emisor hubiera 10 vecinos escuchando el *broadcast* y el estándar `802.11` los obligara a responder un `ACK` de hardware `10 µs` (`SIFS`) después, los 10 `ACK` chocarían simultáneamente en el aire garantizando una colisión del $100\%$!
   > **Atención crucial sobre `onEspNowSent(status)` (`transport_espnow.cpp`, líneas 42–53):** Cuando transmitimos a `BROADCAST_MAC` (`FF:FF:FF:FF:FF:FF`), `status == ESP_NOW_SEND_SUCCESS` confirma que **el módem local logró ganar acceso `CSMA/CA` y radiar limpia la trama al aire** (sin desbordamiento de buffers MAC ni bloqueo local), pero **NO garantiza que un nodo a 3 saltos de distancia la haya recibido libre de colisión de nodo oculto**. **Esa es la razón física exacta por la que `Semilla v3.3` construye su propio motor `QoS` en Capa 3 con *Passive ACK*, `PKT_ACK` explícito multi-salto y reintentos temporizados (`g_pending[]`)!**

---

<a id="sec-1-6"></a>

## 1.6 Cómo Funciona Exactamente una Red de Malla SIN Nodo Maestro (*Masterless Peer-to-Peer Mesh*)

### 1.6.1 Comparación Arquitectónica: Árbol Jerárquico con Maestro Único (`RF24Mesh`) vs. Autómata Distribuido Simétrico (`Semilla v3.3`)

Para comprender por qué **Semilla** migró definitivamente del prototipo inicial de CONESCAPAN (basado en radios `nRF24L01+` con la pila `RF24Mesh` [[1]](#referencias-bibliograficas), [[2]](#referencias-bibliograficas)) hacia una arquitectura **100 % sin maestro sobre `ESP-NOW`**, comparemos ambas topologías desde la teoría de sistemas distribuidos:

```text
  ARQUITECTURA JERÁRQUICA CON MAESTRO (RF24Mesh)          AUTÓMATA SIMÉTRICO SIN MAESTRO (Semilla v3.3)
             [ NODO 0: MASTER / DHCP ]                             [Nodo A] ◄══════════► [Nodo B]
                /                 \                                   ▲  ╲                 ╱  ▲
       (01) [Nodo 1]           [Nodo 2] (02)                          ║    ╲  Cualquier  ╱    ║
              /                     \                                 ║      ╲  camino ╱      ║
     (011) [Nodo 3]             [Nodo 4] (012)                        ▼        ╲     ╱        ▼
                                                                   [Nodo C] ◄══════════► [Nodo D (SD)]
  • Si el Nodo 0 se apaga, ningún nodo nuevo obtiene        • TODOS corren el MISMO binario (NODE_ID = 0).
    dirección octal ni puede renovar ruta -> COLAPSO.       • Si se apaga A, B, C o incluso D, el resto
  • Payload físico máx = 32 Bytes [Ref. 1] (fragmentación).   sigue hablando sin interrupción (< 1 ms).
```

| Dimensión Arquitectónica | `nRF24L01+` con `RF24Mesh` [[1]](#referencias-bibliograficas), [[2]](#referencias-bibliograficas) | `ESP32-S3` con `Semilla Mesh v3.3` (`ESP-NOW`) [[3]](#referencias-bibliograficas), [[8]](#referencias-bibliograficas) |
|---|---|---|
| **Dependencia de un nodo central** | **Crítica (`Single Point of Failure`):** Exige un `Master (Node 0)` encendido siempre que actúa como servidor `DHCP` repartiendo direcciones octales de árbol (`RF24Network`). | **Cero (*Masterless*):** Todos los nodos son pares simétricos (`Peer-to-Peer`) con idéntico firmware compilado. Ningún nodo manda sobre el enrutamiento de los demás. |
| **Tiempo de arranque / reconexión** | Segundos de barrido de canales y solicitud `MESH_ADDR_REQUEST` hacia el `Node 0` antes de poder transmitir datos. | **`0 ms` de asociación:** Apenas `meshBegin()` inicializa el radio, el primer paquete es aceptado por cualquier vecino en alcance. |
| **Tamaño máximo de trama física** | **`32 bytes`** [[1]](#referencias-bibliograficas): obliga a fragmentar un simple chat de 140 letras en 6–8 paquetes; perder 1 fragmento destruye todo el mensaje. | **`250 bytes`** [[3]](#referencias-bibliograficas): un `PKT_CHAT` completo cifrado con `AES-256-GCM` (`222 B`) viaja atómicamente en **una sola trama de `2.31 ms`**. |
| **Topología frente a caída de un repetidor** | Árbol rígido padre-hijo: si cae el nodo padre `01`, sus hijos `011` y `021` quedan huérfanos hasta expirar timeouts y renegociar con `Node 0`. | Malla redundante por difusión controlada (*Managed Flooding*): si existen dos caminos físicos (`A-B-D` y `A-C-D`) y `B` muere, el paquete ya está fluyendo simultáneamente por `C` sin renegociar nada! |
| **Cifrado autenticado en hardware** | Sin cifrado en chip (texto plano en el aire salvo software lento). | Acelerador en silicio **`AES-256-GCM` + `TRNG`** (`crypto_mesh.cpp`), autenticando cabecera inmutable y cifrando carga en microsegundos [[7]](#referencias-bibliograficas), [[9]](#referencias-bibliograficas). |
| **Acceso de usuario desde teléfono** | Requiere conectar por cable USB o construir hardware traductor aparte. | **Cada nodo es a la vez repetidor y punto de acceso** (`BLE GATT` + `SoftAP HTTP`) directo para cualquier teléfono Android o iPhone. |

---

### 1.6.2 Las 6 Preguntas Fundamentales que Resuelve nuestra Red Sin Maestro

Para un ingeniero que diseña protocolos distribuidos, afirmar *"no hay maestro"* obliga a responder matemáticamente seis preguntas difíciles. A continuación las resolvemos con las estructuras exactas de `mesh_net.cpp` y trazas sobre una red de **4 nodos (`A, B, C, D`)**.

---

#### Pregunta 1 — *¿Quién reparte los números de nodo (`1..250`) si no existe servidor DHCP ni jefe?*

En `config.h` (línea 11) definimos `#define NODE_ID 0` para grabar **exactamente el mismo binario compilado** en 10 o 15 placas `ESP32-S3` recién salidas de su bolsa antiestática. Al arrancar, `meshInitIdentity()` (`mesh_net.cpp`, líneas 996–1014) ejecuta una jerarquía determinista de dos niveles:

1. **Autodireccionamiento Zero-Config desde la `MAC` de fábrica (`eFuse`):**
   Cada `ESP32-S3` trae quemada de fábrica en sus fusibles `BLK0/BLK1` una dirección `MAC` IEEE única de 48 bits (`g_myMac[0..5]`), donde los primeros 3 bytes son el `OUI` de Espressif y los últimos 3 bytes (`g_myMac[3..5]`) identifican secuencialmente al chip individual [[4]](#referencias-bibliograficas), [[7]](#referencias-bibliograficas). El firmware calcula:

   ```cpp
   uint8_t defaultId = 1 + (g_myMac[5] % 250);
   ```
   Esto mapea cualquier placa al rango válido **`1..250`** (dejando `0` como *"no asignado"* y `255 = 0xFF` como `MESH_DST_BROADCAST`).
2. **Análisis matemático de probabilidad de colisión (Paradoja del Cumpleaños) y asignación persistente en `NVS`:**
   ¿Podrían dos placas compradas al azar tener el mismo residuo `g_myMac[5] % 250`? Calculemos la probabilidad exacta para un despliegue típico de $k = 6$ nodos sobre un espacio de $M = 250$ IDs:

$$
P_{\text{sin colisión}}(k=6) = \prod_{i=0}^{5} \frac{250 - i}{250} = 1 \times \frac{249}{250} \times \frac{248}{250} \times \frac{247}{250} \times \frac{246}{250} \times \frac{245}{250} \approx 0.9412 \implies P_{\text{colisión}} \approx \mathbf{5.88\%}
$$

   Para $k = 4$ nodos, la probabilidad de colisión espontánea es de apenas **$2.38\%$**; pero para $k = 16$ nodos (`MAX_MESH_NODES`) sube al $38.6\%$. Por eso el autodireccionamiento por `MAC` es la etapa de **encendido instantáneo (*bootstrap*)**, complementada inmediatamente por `g_cfg.nodeIdOverride` almacenado en la partición no volátil **`NVS` (`namespace "semilla3"`, clave `"nid"`)**: cuando el instalador fija cada nodo con el asistente de **Modo Instalación** o **Modo Administrador**, le asigna por `BLE` o `PKT_ADMIN_CMD` su número definitivo (`#1 Entrada`, `#2 Laboratorio`, `#3 Cafetal`, `#4 Servidor SD`). Ese ID queda grabado en Flash `NVS` y prevalece en todos los reinicios futuros con **0 % de colisión**.

---

#### Pregunta 2 — *¿Cómo se descubren los nodos al encender en cualquier orden y cómo distingue cada uno vecinos directos de nodos lejanos?*

Supongamos que instalamos cuatro nodos en cadena a lo largo de `120 metros` con edificios de por medio:
**`Nodo A (#1)` $\longleftrightarrow$ `Nodo B (#2)` $\longleftrightarrow$ `Nodo C (#3)` $\longleftrightarrow$ `Nodo D (#4)`**, donde cada nodo solo alcanza por radio directo a sus vecinos adyacentes. Se encienden en orden arbitrario (`C`, luego `A`, luego `D`, por último `B`):

1. **Latido periódico `PKT_BEACON` cada `4000 ms` (`BEACON_PERIOD_MS`):**
   Sin pedir permiso a nadie, cada nodo llama a `sendBeacon()` al iniciar `meshBegin()` y luego cada `4.0 s` (`mesh_net.cpp`, línea 1295), emitiendo un `BeaconPayload` de `44 B` con `ttl = 4` y `hops = 0`.
2. **Aprendizaje dual en `g_nodes[16]` (`handleIncomingFrame`, líneas 486–540):**
   Cada vez que un nodo (digamos **`Nodo A`**) recibe *cualquier* trama válida (`Beacon`, `Telemetry`, `Chat`, `Pong`), actualiza **dos registros topológicos distintos** dentro de su tabla local `g_nodes[MAX_MESH_NODES]`:
   - **Del vecino físico inmediato (`h.lastHopId`):** Actualiza `hopNode->directSeenMs = millis()` y `hopNode->directRssi = rx.rxRssi`. Así, `Nodo A` sabe con certeza física qué nodos están a **1 salto real de radio** y con cuántos `dBm` directos los escucha.
   - **Del creador original del paquete (`h.originId`):** Actualiza `orig->lastSeenMs = millis()`, `orig->hops = h.hops` y `orig->viaNodeId = h.lastHopId`. Cuando a `Nodo A` le llega el beacon del lejano `Nodo D (#4)` reenviado por `C` y luego por `B`, `Nodo A` descubre automáticamente a `Nodo D` y muestra en la App: **`2 salto(s) via #2`**!
   - Además, cada `BeaconPayload` transporta los arreglos `linkIds[4]` y `linkRssi[4]` con los vecinos directos de quien lo emitió, permitiendo a la pestaña **Red & Topología** de la App reconstruir y dibujar el **grafo completo de enlaces de toda la malla** desde cualquier nodo al que esté conectado el teléfono.
3. **Máquina de estados de salud temporal de cada vecino (`config.h`, líneas 109–110):**
   Sea $\Delta t = \text{millis}() - \text{lastSeenMs}$ la edad desde el último paquete escuchado de un nodo:
   - **`online` (LED verde):** $\Delta t < 20\,000\text{ ms}$ (`NODE_DEGRADED_MS = 20 s`, ha respondido dentro de los últimos 5 ciclos de beacon).
   - **`degraded` (LED ámbar):** $20\,000\text{ ms} \le \Delta t < 45\,000\text{ ms}$ (se han perdido $\ge 5$ beacons seguidos; enlace sufriendo obstrucción temporal).
   - **`offline` (LED gris / excluido de `totalNodes`):** $\Delta t \ge 45\,000\text{ ms}$ (`NODE_OFFLINE_MS = 45 s`, más de 11 beacons perdidos; si era vecino directo, `directNeighbors` baja automáticamente activando protecciones *Store-and-Forward*).

---

#### Pregunta 3 — *¿Cómo viaja un mensaje de `A` hasta `D` en múltiples saltos sin tablas centrales y sin desatar una Tormenta de Broadcast (*Broadcast Storm*)?*

En 2002, Tseng, Ni, Chen y Sheu publicaron su artículo clásico *"The Broadcast Storm Problem in a Mobile Ad Hoc Network"* [[8]](#referencias-bibliograficas), demostrando que la inundación ingenua (*blind flooding*) colapsa cualquier red inalámbrica por tres causas: **retransmisiones redundantes infinitas**, **contención simultánea** (todos los vecinos oyen el paquete en el mismo microsegundo e intentan reenviarlo a la vez) y **colisiones severas** (sin `RTS/CTS` ni `ACK` de Capa 2 en broadcast).

`Semilla v3.3` neutraliza los tres problemas simultáneamente mediante **tres mecanismos matemáticos en `mesh_net.cpp`**:

1. **Filtro de Deduplicación `g_dedup[128]` con Tupla de 5 Bytes `(originId, bootId, seq)` (`líneas 227–243`):**
   Todo paquete creado localmente o aceptado por primera vez se inscribe en el caché circular `g_dedup[128]`. Si `Nodo A` recibe de vuelta su propio eco o si `Nodo C` escucha el mismo paquete por dos rutas distintas (`via B1` y `via B2`), `dedupCheckAndAdd(originId, bootId, seq)` devuelve `true`, incrementa `g_stats.dupDropped++` y **corta en seco cualquier retransmisión duplicada**. Además, incluir `bootId` (`16 bits` de `esp_random()` sorteados en cada encendido) garantiza que si a un nodo se le cambia la batería y su contador `seq` reinicia en `1`, sus vecinos no confundan sus paquetes nuevos con los del encendido anterior.
2. **Acotamiento estricto de diámetro por `TTL` (`MESH_MAX_TTL = 4`):**
   En `scheduleForward()` (`líneas 367–393`), cada repetidor decrementa `f.hdr.ttl--` e incrementa `f.hdr.hops++`. Ningún paquete puede vivir más de `4 saltos` en la red.
3. **Relay Jitter Inversamente Proporcional al `RSSI` (Prioridad al Vecino Más Lejano según Tseng et al. [[8]](#referencias-bibliograficas)):**
   Mira con ojos de físico la línea 386 de `mesh_net.cpp`:

   ```cpp
   // mesh_net.cpp (líneas 386–388)
   uint32_t jitterMs = (rx.hdr.qos == QOS_CRITICAL)
                       ? ((rx.rxRssi < -75) ? random(8, 22)  : random(20, 45))
                       : ((rx.rxRssi < -75) ? random(15, 38) : random(38, 78));
   ```

   **¿Por qué programamos que el vecino con señal MÁS DÉBIL (`rxRssi < -75 dBm`) retransmita ANTES (`8..22 ms` en `SOS` / `15..38 ms` normal) que el vecino con señal FUERTE (`rxRssi >= -75 dBm`, que espera `20..45 ms` / `38..78 ms`)?**
   ¡Porque por pérdida de trayecto $\text{RSSI}(d) = P_{1\text{m}} - 10 n \log_{10}(d)$, **un vecino que recibió el paquete con `-82 dBm` está físicamente en el borde lejano de cobertura del emisor**, mientras que un vecino que lo recibió con `-52 dBm` está parado apenas a `2 metros` del emisor!
   - Si el vecino cercano (`2 m`) retransmitiera primero, su onda cubriría casi exactamente el **mismo círculo geográfico** que ya cubrió el emisor original (avance espacial casi nulo).
   - Al darle la ventaja temporal de **`15..38 ms`** al vecino de borde lejano (`rxRssi < -75 dBm`), logramos **dos beneficios óptimos** demostrados por Tseng et al. [[8]](#referencias-bibliograficas):
     1. **Desincronización anti-colisión:** Dos vecinos (`B1` cerca y `B2` lejos) caen en ventanas de tiempo disjuntas (`[15, 38] ms` vs. `[38, 78] ms`), eliminando colisiones de nodo oculto al retransmitir.
     2. **Máximo avance geográfico por salto (*Greedy Spatial Progress*):** El paquete salta lo más lejos posible en el menor tiempo (`~25 ms` por salto), llegando al destino `D` antes de que los repetidores cercanos redundantes siquiera despierten su temporizador!

---

#### Pregunta 4 — *¿Cómo funciona un mensaje dirigido a 1 solo nodo (Unicast lógico como `PKT_ACK` o `PKT_ADMIN_CMD`) o un `DM` privado sobre un medio físico Broadcast?*

Como en una malla sin maestro no existen tablas rígidas de MAC siguiente salto, **en Capa 2 todas las tramas viajan a `FF:FF:FF:FF:FF:FF`**, pero Semilla implementa direccionamiento selectivo y privacidad en **tres anillos concéntricos**:

1. **Anillo Criptográfico de Red (`cryptoMeshOpen` — `AES-256-GCM`):** Cualquier dispositivo intruso (por ejemplo, una laptop con Wireshark en modo monitor en el Canal 6) captura los bytes en el aire, pero desconoce la llave de 256 bits derivada con `SHA-256(MESH_NET_PSK)` [[10]](#referencias-bibliograficas): para él, el payload es ruido pseudoaleatorio indistinguible y no puede inyectar ni alterar un solo bit de `aad[11]` sin fallar la verificación del `authTag` de 64 bits (`g_stats.authFailed++`).
2. **Anillo de Unicast Lógico de Nodo (`h.dstId` en `handleIncomingFrame`, líneas 542 y 804):**
   Cuando `Nodo D (#4)` envía un `PKT_ACK` dirigido a `Nodo A (#1)`, pone `hdr.dstId = 1`.
   - Cuando `Nodo C (#3)` y `Nodo B (#2)` reciben ese paquete, evalúan `bool forMe = (h.dstId == MESH_DST_BROADCAST || h.dstId == g_myId);` $\to$ **`false`**. Por tanto, **no lo procesan localmente**, pero en la línea 804 evalúan `if (h.ttl > 0 && h.dstId != g_myId) scheduleForward(rx);` $\to$ **`true`**, ayudando solidariamente a encaminarlo hacia `Nodo A`!
   - Cuando el paquete alcanza finalmente a **`Nodo A (#1)`**, `forMe` es **`true`** (procesa su `PKT_ACK`), y en la línea 804 `h.dstId != g_myId` es **`false`**: **`Nodo A` absorbe el paquete y detiene su propagación** (ahorrando aire en el resto de la malla!).
   *(Detalle vital de ingeniería en línea 372: `PKT_ADMIN_CMD`, `PKT_TIME_SYNC` y `PKT_ACK` se marcan como `isMgmt = true` y **siempre** se reenvían aunque a un nodo intermedio se le haya apagado `POL_RELAY`, garantizando que el Administrador jamás quede incomunicado de un nodo remoto!).*
3. **Anillo de Mensaje Privado `DM` por Cuenta de Usuario (`toCarnet`):**
   Un estudiante con carnet `1045222` puede caminar por el campus: hoy está conectado por `BLE` al `Nodo A`, y diez minutos después al `Nodo D`. Como la red no tiene servidor central que rastree en qué nodo está sentado cada humano, un Mensaje Directo (`toCarnet = "1045222"`) se propaga cifrado con `dstId = 0xFF` (y es respaldado por el `SD Hub`), pero el servidor API/UI aplica control de acceso estricto por sesión autenticada: **únicamente el remitente (`fromCarnet`), el destinatario (`toCarnet`) —esté conectado al nodo que esté— y auditoría administrativa pueden visualizar esa conversación privada**.

---

#### Pregunta 5 — *¿Cómo sabe el emisor que su mensaje sí llegó sin maestro central? (Trazado en milisegundos de `A -> B -> C -> D`)*

Sigamos con cronómetro en mano lo que ocurre en `mesh_net.cpp` cuando una usuaria conectada al **`Nodo A (#1)`** presiona *Enviar* en un mensaje de chat (`seq = 42`, `QOS_HIGH`, `QOS_CHAT_RETRIES = 3`, `QOS_ACK_TIMEOUT_MS = 450 ms`) en nuestra cadena de 4 nodos **`A` $\leftrightarrow$ `B` $\leftrightarrow$ `C` $\leftrightarrow$ `D`**:

```text
Tiempo    Nodo A (#1, Origen)        Nodo B (#2, Relay 1)       Nodo C (#3, Relay 2)       Nodo D (#4, Lejano)
──────    ───────────────────        ────────────────────       ────────────────────       ───────────────────
t = 0 ms  execSendChat(seq=42)
          Estado: MSG_SENDING (⏳)
          g_pending[0]: retries=3,
          timeout = 450 ms.
          ──[TX PKT_CHAT ttl=4,h=0]──► (Recibe RSSI=-78 dBm)
t = 2.3ms                              AES-GCM OK, dedup nuevo!
                                       Guarda chat + genera su
                                       PKT_ACK(dst=1). Agenda
                                       fwd jitter=21 ms (ttl=3,h=1)
t = 4.0ms ◄──[TX PKT_ACK de B, dst=1]──┘
          (A recibe ACK directo: si
           llegara primero el eco fwd:)
t = 23 ms ◄══[B retransmite CHAT ttl=3,h=1]════════════════════► (Recibe RSSI=-76 dBm)
          ¡PASSIVE ACK en A! (lín.502:                           AES-GCM OK, dedup nuevo!
          originId==1 && seq==42 ->                              Agenda fwd jitter=24 ms
          gotPassiveAck=true, marca                              (ttl=2, h=2) + PKT_ACK(dst=1)
          ✓ MSG_IN_MESH sin costo RF!)
t = 47 ms                              (B ignora eco: dedup!)  ◄═[C retransmite CHAT ttl=2,h=2]══► (Recibe RSSI=-71 dBm)
                                                                                                   AES-GCM OK, chatAdd()!
                                                                                                   Encola PKT_ACK(dst=1,ttl=4)
t = 50 ms                                                      ◄──[D transmite PKT_ACK dst=1]──────┘
t = 76 ms                              ◄──[C reenvía PKT_ACK dst=1]─┘
t = 104ms ◄──[B reenvía PKT_ACK dst=1]─┘
          ¡EXPLICIT ACK multi-salto!
          (lín. 698: chatMarkState ->
          ✓✓ MSG_DELIVERED, ackCount++,
          g_pending[0].active = false!)
```

Observa qué ocurre si en $t = 2.3\text{ ms}$ una interferencia fuerte destruye la primera transmisión de `Nodo A`:
1. Ni `B` retransmite (no hay *Passive ACK*) ni regresa ningún `PKT_ACK`.
2. En **$t = 450\text{ ms}$**, `meshTick()` (paso 3, líneas 1234–1258) detecta el vencimiento de `nextRetryMs`, decrementa `retriesLeft` ($3 \to 2$), reprograma el siguiente intento con jitter anti-sincronización **`450 ms + random(20, 90) ms`** (`470..540 ms`) y vuelve a inyectar la trama en `qTx[QOS_HIGH]` (`g_stats.retries++`).
3. En un botón de emergencia **`SOS`** (`QOS_CRITICAL`, `QOS_SOS_RETRIES = 4`), observa un detalle de altísima confiabilidad en las líneas 703–705 y 1237–1240: **incluso después de recibir el primer `PKT_ACK` de un vecino cercano, un `SOS` NO cancela prematuramente su slot `g_pending`**, asegurando difusión redundante máxima para que la alerta de vida o muerte alcance hasta el último rincón de la malla!
4. Solo si se agotan todos los reintentos y **jamás** se escuchó ni un *Passive ACK* ni un *Explicit ACK* (`!gotExplicitAck && !gotPassiveAck`, línea 1253), el mensaje pasa honestamente a **`MSG_FAILED` (`✕`)** para no engañar nunca al usuario.

---

#### Pregunta 6 — *¿Qué pasa cuando un nodo se apaga 2 horas y regresa, o cuando se apaga el nodo que tenía la MicroSD?*

Una red rural real sufre cortes de energía y nodos aislados temporalmente. `Semilla v3.3` mantiene consistencia eventual sin maestro mediante **dos motores complementarios de persistencia**:

1. **Reconciliación Automática por Goteo (`PKT_SYNC_REQ` $\to$ `160 ms/trama`, líneas 575–580, 655–670 y 1393–1433):**
   - Supongamos que el `Nodo C` estuvo apagado 2 horas mientras en la red se registraron 3 nuevos estudiantes (`PKT_USER_SYNC`) y se enviaron 12 mensajes de chat.
   - Al encender, `Nodo C` escucha el primer `PKT_BEACON` de la red donde `b.hasSdHub == 1` (o alcanza enlace estable en Modo Instalación) y dispara automáticamente un **`PKT_SYNC_REQ`** (`6 B`).
   - **¿Y qué pasa si justo hoy alguien apagó el nodo que tenía la tarjeta MicroSD de 32 GB?** ¡Mira la línea 657 de `mesh_net.cpp`!
     ```cpp
     if ((storageHasSd() || storageSavedMsgCount() > 0 || storageUserCount() > 0) && !g_hubSyncActive)
     ```
     **La red NO depende siquiera del `SD Hub` para sobrevivir:** todo `ESP32-S3` sin tarjeta MicroSD guarda también en su memoria Flash interna **`LittleFS`** hasta `MAX_USERS_CACHE = 48` cuentas (`/users.bin`) y `MAX_SAVED_MSGS_FS = 60` mensajes (`/msgs.bin`). Si el `SD Hub` está presente (`g_sdHubId > 0`), `PKT_SYNC_REQ` se dirige por Unicast a él; si no hay `SD Hub`, se envía en Broadcast y **cualquier nodo vecino con caché en `LittleFS` toma el relevo y sincroniza al recién llegado**!
   - Para no saturar el canal de radio ni bloquear mensajes nuevos, el nodo donante activa una máquina de estados no bloqueante (`g_hubSyncActive`) que envía **1 paquete cada `160 ms`** en `QOS_NORMAL` (`UserSyncPayload` primero, seguido de los últimos `SYNC_BATCH_MSGS = 15` mensajes con `c.isSync = 1`). Sincronizar 10 cuentas y 15 mensajes consume apenas $25 \times 0.16\text{ s} = \mathbf{4.0\text{ segundos}}$ de goteo suave en segundo plano.

2. **Cola *Store-and-Forward* para Sensores Aislados (`storageBuffer` / `storagePop`, líneas 1090–1098 y 1355–1390):**
   Si un nodo sensor en un invernadero lejano pierde contacto con todos sus vecinos (`g_stats.directNeighbors == 0`), `meshPublishTelemetry()` no desperdicia sus lecturas: las encola en disco Flash (`/buffer.bin`, hasta `MAX_BUFFERED_PKTS = 500` registros) e incrementa `g_stats.buffered++`. Apenas un vecino vuelve a encenderse (`directNeighbors > 0`), el paso 6 de `meshTick()` drena suavemente **1 registro histórico cada `300 ms`** marcado con el bit `MFLAG_REPLAYED (0x04)` (`g_stats.replayed++`).

---

<a id="sec-1-7"></a>

## 1.7 Planificación Estricta de Calidad de Servicio (`QoS`) y Métricas Cuantitativas de Red (`PDR`, `RTT`, `Jitter`)

### 1.7.1 El Despachador de Prioridad Estricta (`Strict Priority Scheduler`) en `meshTick()`

En un sistema ciberfísico donde conviven telemetría periódica, ráfagas de resincronización y alertas humanas de emergencia, usar una única cola `FIFO` (*First-In, First-Out*) provocaría **bloqueo de cabecera de línea (*Head-of-Line Blocking*)**: si el `SD Hub` encola 15 paquetes de historial antiguo, una alerta crítica `SOS` tendría que esperar detrás de todos ellos.

En `meshBegin()` (`mesh_net.cpp`, líneas 1043–1045) instanciamos tres colas independientes de FreeRTOS (`qTx[0]`, `qTx[1]`, `qTx[2]`), y en cada ciclo de `meshTick()` (`líneas 1260–1292`, ejecutado en `TaskNetwork` con presupuesto `txBudget = 3` tramas por iteración) el despachador evalúa estrictamente en orden $q = 0 \to 1 \to 2$:

```cpp
  // mesh_net.cpp (líneas 1263–1292) — Strict Priority Queuing (0 > 1 > 2)
  while (txBudget > 0) {
    bool found = false;
    for (uint8_t q = 0; q < 3; q++) {
      if (qTx[q] && xQueueReceive(qTx[q], &out, 0) == pdTRUE) {
        uint8_t wire[250];
        size_t totalLen = cryptoMeshSeal(out, wire, sizeof(wire));
        if (totalLen > 0 && transportBroadcast(wire, totalLen)) {
          // Contabiliza g_stats.txByQos[q]++
        }
        found = true;
        txBudget--;
        break; // ¡Reinicia siempre desde q = 0 (QOS_CRITICAL)!
      }
    }
    if (!found) break;
  }
```

Observa el efecto determinista del `break` interno: **mientras exista aunque sea 1 paquete en `qTx[0]` (`QOS_CRITICAL`), ningún paquete de `qTx[1]` ni de `qTx[2]` puede adelantársele**. Y como el goteo de sincronización SD se inyecta espaciado cada `160 ms` en `qTx[2]` (`QOS_NORMAL`), jamás causa inanición (*starvation*) ni sobre el chat interactivo (`qTx[1]`) ni sobre emergencias (`qTx[0]`).

| Cola FreeRTOS | Prioridad `QosLevel` | Profundidad (`MeshFrame`) | Tipos de Paquete Asignados | Reintentos + Ventana `ACK` | Garantía de Servicio |
|---|---|---:|---|---|---|
| **`qTx[0]`** | `QOS_CRITICAL (0)` | `6 slots` | `PKT_CHAT` con `isSos = 1` y `PKT_ADMIN_CMD`. | **`4 reintentos`** (`QOS_SOS_RETRIES`), $450\text{ ms} + U(20,90)\text{ ms}$ | **Latencia mínima garantizada** + difusión multi-eco redundante en `SOS`. |
| **`qTx[1]`** | `QOS_HIGH (1)` | `10 slots` | `PKT_CHAT` / `DM`, `PKT_ACK`, `PKT_PING`, `PKT_PONG`, `PKT_TIME_SYNC`, `PKT_USER_SYNC`, `PKT_SYNC_REQ`. | **`3 reintentos`** en Chat/DM (`QOS_CHAT_RETRIES`), *Passive + Explicit ACK* | Entrega confiable extremo-a-extremo para interacción humana y control. |
| **`qTx[2]`** | `QOS_NORMAL (2)` | `14 slots` | `PKT_BEACON` (`4 s`), `PKT_TELEMETRY` (`6 s`), goteo SD (`160 ms`), vaciado *Store-and-Forward* (`300 ms`). | `0 reintentos` de radio (*Best-Effort* periódico + respaldo en disco) | Uso eficiente del espectro sin entorpecer tráfico urgente. |

---

### 1.7.2 Definición Formal de las Métricas de Ingeniería que Reporta `Semilla v3.3`

Para evaluar objetivamente la red en pruebas de laboratorio y campo (y reportar tablas experimentales rigurosas en un documento de tesis), el firmware calcula en tiempo real cuatro indicadores cuantitativos:

1. **Tasa de Entrega de Paquetes (`PDR`, *Packet Delivery Ratio*):**
   - **En capa física local (`computeLocalPdrX10`, `mesh_net.cpp` línea 310):** Mide la fracción de tramas entregadas limpiamente al medio inalámbrico por el controlador MAC `802.11` (`txPdr_x10` en décimas de porcentaje, $0..1000 \equiv 0.0\%..100.0\%$):

$$
\text{PDR}_{\text{PHY [\%]}} = \frac{g_{\text{phyTxOk}}}{g_{\text{phyTxOk}} + g_{\text{phyTxFail}}} \times 100\%
$$

   - **En extremo-a-extremo bidireccional (`meshInstallGetReport`, `mesh_net.cpp` línea 1605):** Mucho más estricta, evalúa sobre una ventana deslizante de las últimas $W = 20$ sondas (`INSTALL_WIN_LEN = 20`, `12 segundos` a `600 ms/sonda`) cuántas completaron el viaje de **ida (`PKT_PING`) y vuelta (`PKT_PONG`)** a través de $H$ saltos con `CRC-32` y `AES-256-GCM` íntegros:

$$
\text{PDR}_{\text{E2E [\%]}} = \frac{N_{\text{PONG recibidos}}}{N_{\text{PING enviados}}} \times 100\%
$$

   *(Nota probabilística multi-salto: si un enlace individual tiene probabilidad de éxito $p = 0.95$, en $H = 3$ saltos lineales sin rutas paralelas la probabilidad de ida y vuelta en un solo intento es $p^{2H} = 0.95^6 = \mathbf{73.5\%}$; si cada enlace se instala en zona verde con $p = 0.99$, $0.99^6 = \mathbf{94.1\%}$, y con los 3 reintentos `QoS` la probabilidad de entrega de un mensaje de chat supera $1 - (1 - 0.99^3)^4 = \mathbf{99.9999\%}$!).*

2. **Tiempo de Ida y Vuelta (`RTT`, *Round-Trip Time*, en milisegundos):**
   En una malla descentralizada donde los osciladores de cristal de dos nodos distintos derivan unos pocos microsegundos por segundo, **no se puede restar el reloj de `D` menos el reloj de `A`** para medir latencia de ida (*One-Way Delay*). Por eso `PKT_PING` estampa `p.originMs = millis()` del reloj local de `A`, el nodo `D` copia ese mismo entero de 32 bits sin tocarlo dentro de `pong.originMs = p.originMs` (`línea 737`), y cuando el `PKT_PONG` regresa a `A`, el propio reloj de `A` calcula sin error de sincronización (`línea 753`):

$$
\text{RTT}_{[\text{ms}]} = t_{\text{RX, local (A)}} - \text{pong.originMs}_{\text{(A)}}
$$

   - En **salto directo ($H = 0$ `hops` intermedios)**: $\text{RTT} \approx \mathbf{4\text{ a }12\text{ ms}}$ (`2 × ~1.1 ms` de aire + cifrado/descifrado `AES-GCM` + colas FreeRTOS).
   - Por **cada salto repetidor adicional ($H \ge 1$)**: se suma el *Relay Jitter* de ida más el de vuelta (`2 × ~25 ms`), resultando típicamente $\text{RTT}(H) \approx 8\text{ ms} + 50 \cdot H\text{ [ms]}$ (ej. `~55–70 ms` a 1 salto intermedio, `~110–140 ms` a 2 saltos).

3. **Fluctuación de Nivel de Señal (`jitterDb`, Estabilidad del Canal RF, línea 1610):**
   Sobre las respuestas válidas de la ventana deslizante de `20` muestras, mide la excursión pico-a-pico de potencia en decibelios:

$$
\text{Jitter}_{\text{RF [dB]}} = \text{RSSI}_{\text{máx}} - \text{RSSI}_{\text{mín}}
$$

   Un `jitterDb <= 6 dB` certifica un canal **Rician** limpio con Zona de Fresnel despejada; un `jitterDb > 15 dB` delata un canal **Rayleigh** con desvanecimiento severo por multitrayecto u obstáculos móviles (disparando automáticamente `verdict = 1` en `línea 1628` para advertir al instalador que desplace el nodo unos centímetros).

4. **Índice Compuesto de Calidad de Instalación (`score`, $0..100$, líneas 1622–1623):**
   Combina ponderadamente un **$60\%$ de margen de potencia `RSSI`** (mapeando linealmente `[-95 dBm, -50 dBm]` $\to$ `[0, 100]`) y un **$40\%$ de confiabilidad bidireccional `PDR`**:

$$
S_{\text{RSSI}} = \text{clamp}_{[0,100]}\left(\frac{(\overline{\text{RSSI}} + 95) \times 100}{45}\right), \qquad \text{Score} = \left\lfloor 0.60 \cdot S_{\text{RSSI}} + 0.40 \cdot \text{PDR}_{\text{E2E}} \right\rfloor
$$

   sintetizando toda la física electromagnética, el ruido térmico y el protocolo sin maestro de este capítulo en un solo instrumento cuantitativo de ingeniería en manos del instalador.


[&uarr; Volver al Índice General del Libro](#indice-general)


---

<a id="cap2"></a>

# Capítulo 2 — Criptografía Aplicada (`AES-256-GCM`), Física de Memorias (`SRAM`, `PSRAM`, `Flash`, `FAT32`) y Coexistencia `Bluetooth BLE`


---

<a id="sec-2-1"></a>

## 2.1 Modelo de Amenazas en Redes Inalámbricas Abiertas y Fundamentos desde Lógica Digital (`XOR`)

### (a) Intuición Física: El Canal Radioeléctrico como Medio No Confinado
Cuando conectas dos microcontroladores mediante una pista de cobre en un circuito impreso, un atacante necesita acceso físico directo con puntas de osciloscopio o un analizador lógico para espiar los bits. En cambio, como demostramos en el Capítulo 1, cada trama `ESP-NOW` irradia desde la antena impresa del `ESP32-S3` a `+19.5 dBm` ($\approx 89.1\text{ mW}$) como una onda electromagnética esférica a $f_c = 2437\text{ MHz}$ (`Canal 6`). Esa energía atraviesa muros de ladrillo y concreto hacia la calle o aulas vecinas [[6]](#referencias-bibliograficas), [[23]](#referencias-bibliograficas).

En el protocolo `IEEE 802.11-2020` [[5]](#referencias-bibliograficas), `ESP-NOW` encapsula nuestros datos dentro de **tramas de gestión de acción específicas del fabricante (*Vendor-Specific Action Frames*, OUI `18:FE:34`)** [[3]](#referencias-bibliograficas) dirigidas en nuestro diseño a la dirección MAC de difusión `FF:FF:FF:FF:FF:FF`. Aunque el estándar `ESP-NOW` contempla cifrado CCMP por pares unicast, dicho mecanismo de hardware en la tabla de *peers* del `ESP32-S3` tiene dos limitaciones fatales para una malla ad-hoc sin maestro:
1. Soporta un número muy reducido de pares cifrados simultáneos en RAM de radio y **no cifra tramas *broadcast*** (`peer.encrypt = false` en `transport_espnow.cpp`, línea 93).
2. Sin protección en capa de red, cualquier computadora portátil a 60 metros con una tarjeta Wi-Fi en **modo monitor / promiscuo** (*Wireshark*, `tcpdump`, `airmon-ng`) captura cada byte del aire, y cualquier otro `ESP32` barato podría transmitir tramas falsificadas en el Canal 6.

### Matriz de los 6 Ataques Reales y su Neutralización en `Semilla v3.3`

En ingeniería de seguridad ciberfísica no se diseña "a ciegas", sino a partir de un **Modelo de Amenazas (*Threat Model*)** concreto. La Tabla 2.1 documenta los seis ataques reales contra una red malla autónoma en campus o campo rural y la contramedida exacta implementada en `Semilla v3.3`:

| # | Vector de Ataque Real | Mecánica Física / Protocolaria del Atacante | Defensa Exacta en `Semilla v3.3` (Archivo y Mecanismo) |
|---|---|---|---|
| **1** | ***Sniffing / Eavesdropping* en modo promiscuo** | Tarjeta `802.11` en modo monitor en `2437 MHz` captura tramas `ESP-NOW` para leer carnets, mensajes privados (`DM`) o telemetría. | **Confidencialidad `AES-256-GCM`** (`crypto_mesh.cpp`): todo payload viaja cifrado con llave de `256 bits` + `Nonce` único de `96 bits` alimentado por `TRNG` físico (`msgToken` de `32 bits`). |
| **2** | **Inyección de paquetes falsos (*Packet Spoofing*)** | Un `ESP32` intruso transmite un `PKT_CHAT` con `isSos = 1` o un `PKT_ADMIN_CMD` con `ACMD_REBOOT` fingiendo ser `originId = 1`. | **Autenticación `GHASH` (`authTag` de `64 bits`)** + secreto `MESH_ADMIN_SECRET = 0x53454D33UL`. Sin la llave `g_aesKey`, la probabilidad de acertar el sello es $2^{-64}$; el paquete muere en `cryptoMeshOpen()` (`g_stats.authFailed++`). |
| **3** | **Alteración *Bit-Flipping* en tránsito** | Un nodo malicioso captura una trama válida en el aire, invierte bits específicos de la cabecera (ej. `flags |= MFLAG_IS_SOS` o cambia `originId`) o del texto cifrado y la retransmite. | **`AAD` Inmutable de `11 bytes` + Polinomio `GHASH` en $GF(2^{128})$** [[9]](#referencias-bibliograficas): alterar **1 solo bit** de los `11 B` protegidos de `MeshHeader` o del payload cifrado invalida el `authTag` antes de procesar el paquete. |
| **4** | **Ataque de Repetición (*Replay Attack*)** | El atacante graba una trama cifrada auténtica (ej. una alerta `SOS` o comando `Admin` legítimo de hace 10 minutos) y vuelve a inyectarla tal cual al aire (su `authTag` sigue siendo matemáticamente válido). | **Caché Circular de Deduplicación `g_dedup[128]`** (`mesh_net.cpp`, línea 227) sobre la tupla `(originId, bootId, seq)`. `g_myBootId` cambia aleatoriamente por `TRNG` en cada encendido y `seq` avanza `1..65535`: toda copia repetida es descartada (`g_stats.dupDropped++`). |
| **5** | **Fuerza bruta de credenciales (`HTTP / BLE`)** | Un script automatizado conectado al Wi-Fi `Semilla-X` o vía `BLE` prueba miles de contraseñas por minuto contra `/api/login`. | ***Rate-Limiting* con ventana de bloqueo** (`web_ui.cpp`, líneas 38–39 y 367–386): tras `LOGIN_MAX_FAILS = 5` fallos se bloquea el endpoint durante `LOGIN_LOCKOUT_MS = 30000 ms` (`HTTP 429`), más `ADMIN_MOBILE_ONLY = 1` y tokens de sesión de `128 bits` (`esp_random()`). |
| **6** | **Firmware malicioso (`OTA`) o extracción física USB** | Intento de subir un `.bin` troyano por Wi-Fi a `/api/admin/ota`, o abrir la caja en campo y ejecutar `esptool.py read_flash` por el puerto USB-C. | **En aire:** `handleOtaUpload()` exige doble factor (`ROLE_ADMIN` activo + `cfg.adminPass` explícita). **En silicio para unidades cerradas:** arquitectura de `eFuses` OTP del `ESP32-S3` (`Flash Encryption AES-XTS` + `Secure Boot v2 RSA-3072`) [[7]](#referencias-bibliograficas). |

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
4. **Balance Estadístico Perfecto (Teorema de Shannon [[22]](#referencias-bibliograficas)):** Si $M \in \{0,1\}$ tiene cualquier distribución sesgada (por ejemplo, texto ASCII en español donde el bit más significativo casi siempre es `0`), pero el bit de llave $K \in \{0,1\}$ es uniforme e independiente con $P(K=1) = 0.5$, entonces el bit cifrado $C = M \oplus K$ tiene probabilidad exacta $P(C=1) = 0.5$ e información mutua nula con el mensaje sin la llave: $I(M; C) = 0$.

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

<a id="sec-2-2"></a>

## 2.2 Funciones *Hash* Criptográficas y No Criptográficas (`SHA-256` vs `FNV-1a`)

### (a) Intuición Física y Propiedades Matemáticas Formales
Una función *hash* es un operador determinista de compresión $H: \{0,1\}^* \to \{0,1\}^n$ que recibe un bloque de datos de longitud arbitraria y produce un resumen (*digest*) de longitud fija de $n$ bits. Imagina una licuadora industrial de alta velocidad: si introduces una manzana entera obtienes un patrón único de pulpa, pero a partir del vaso de pulpa es termodinámicamente imposible reconstruir la manzana original.

Para que una función *hash* sea **criptográficamente segura** (como `SHA-256`, $n = 256\text{ bits}$ [[10]](#referencias-bibliograficas)), debe satisfacer cuatro propiedades matemáticas cuantificables:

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

Internamente, el acelerador hardware `SHA` del `ESP32-S3` [[7]](#referencias-bibliograficas) aplica el estándar **`NIST FIPS 180-4`** [[10]](#referencias-bibliograficas) en cuatro etapas exactas:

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

<a id="sec-2-3"></a>

## 2.3 Teoría y Funcionamiento Interno de `AES-256-GCM` (`FIPS 197` + `SP 800-38D`) y `TRNG` en Silicio

### 1. Física del Generador de Números Aleatorios Verdaderos (`TRNG` — `esp_random()`)
Un generador por software como `rand()` o `random()` es un **PRNG (*Pseudo-Random Number Generator*)**: una ecuación aritmética determinista $X_{n+1} = (a X_n + c) \bmod m$. Si dos nodos arrancan desde cero con la misma semilla inicial, `rand()` escupe exactamente la misma secuencia de números, arruinando la seguridad de los `Nonces`.

Por el contrario, cuando `Semilla v3.3` invoca `esp_random()` (en `meshInitIdentity()` para `g_myBootId`, en `createSession()` para tokens de sesión de `128 bits` y en `cryptoMeshSeal()` para el `msgToken` de cada paquete), lee el registro hardware `RNG_DATA_REG` del **TRNG (*True Random Number Generator*)** del `ESP32-S3` [[7]](#referencias-bibliograficas). Su entropía proviene de dos fenómenos físicos cuántico-térmicos irreproducibles en silicio:
1. **Ruido Térmico de Johnson-Nyquist en el Subsistema RF / `SAR ADC`:** Cuando el módem Wi-Fi / BLE está encendido, el front-end analógico de alta frecuencia muestrea el ruido térmico de agitación electrónica en sus resistencias internas, cuya tensión cuadrática media viene dada por:

$$
v_{n,\text{rms}} = \sqrt{4 k_B T R \Delta f}
$$

   donde $k_B = 1.380649 \times 10^{-23}\text{ J/K}$ es la constante de Boltzmann, $T$ la temperatura absoluta del silicio en kelvin ($\approx 315\text{ K}$), $R$ la impedancia equivalente de entrada y $\Delta f$ el ancho de banda de muestreo. Los bits menos significativos de esta tensión térmica fluctúan caóticamente y alimentan un blanqueador criptográfico (*entropy conditioner*) en hardware.
2. **Ruido de Fase (*Clock Jitter*) de Osciladores Asíncronos:** Además, el circuito muestrea la deriva de fase térmica entre el oscilador interno `RC_FAST_CLK` (`~17.5 MHz`) y el cristal maestro `XTAL` de `40 MHz`.

> **Regla de ingeniería verificada en `Semilla_v2_ESPNOW.ino`:** Según el *ESP32-S3 Technical Reference Manual* [[7]](#referencias-bibliograficas), `esp_random()` alcanza su máxima tasa de entropía física certificada cuando el subsistema RF (`Wi-Fi` o `BLE`) ya está energizado. Observa en `meshInitIdentity()` (`mesh_net.cpp`, líneas 995–1013) que ejecutamos `WiFi.mode(WIFI_AP_STA)` **antes** de pedir `g_myBootId = (uint16_t)(esp_random() & 0xFFFF)`, garantizando entropía física real desde el primer milisegundo.

---

### 2. Anatomía Interna de un Bloque `AES-256` (`NIST FIPS 197`)
El cifrador de bloques **AES (*Advanced Encryption Standard*, algoritmo Rijndael, `NIST FIPS 197`)** [[30]](#referencias-bibliograficas) opera siempre sobre bloques de **`128 bits` (`16 bytes`)** organizados como una **matriz de estado (*State Array*)** $S$ de $4 \times 4\text{ bytes}$ en orden columna-mayor (*column-major*). En su variante de máxima seguridad **`AES-256`**, el algoritmo expande la llave de `256 bits` (`32 bytes`) mediante su *Key Schedule* en **15 subclaves de ronda** ($K_0, K_1, \dots, K_{14}$, cada una de `16 bytes` = `240 bytes` totales) y somete la matriz de estado a una suma inicial `AddRoundKey` ($K_0$) seguida de **14 rondas** algebraicas:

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

El estándar **`NIST SP 800-38D` (`AES-GCM`)** [[9]](#referencias-bibliograficas) resuelve confidencialidad e integridad simultáneamente (*Authenticated Encryption with Associated Data, AEAD*) combinando dos motores paralelizables en silicio:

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
`NIST SP 800-38D` (Sección 5.2.1.2 y Apéndice C) [[9]](#referencias-bibliograficas) autoriza truncar la etiqueta GCM a $t = 64\text{ bits}$ (`8 bytes`) en enlaces de paquetes cortos con ancho de banda restringido. La probabilidad de que un paquete falsificado o alterado al azar pase la validación `cryptoMeshOpen()` en un intento es:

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

<a id="sec-2-4"></a>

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

Para unidades de producción definitivas, el silicio del `ESP32-S3` incorpora un banco de **`4,096 bits` de memoria OTP (*One-Time Programmable*) basados en `eFuses`** (`BLOCK0` a `BLOCK10`) [[7]](#referencias-bibliograficas):
- **Física del `eFuse`:** Cada bit es un micro-filamento conductor de polisilicio/metal en la oblea CMOS. En fábrica vale `0` (filamento íntegro). Al activar una función de seguridad, un pulso controlado de alta densidad de corriente funde el filamento por **electromigración térmica controlada**, cambiando su estado permanentemente a `1` sin posibilidad física de reversión.
- **`Flash Encryption` (`AES-XTS` de 256/512 bits):** Se quema una llave aleatoria en un bloque `BLOCK_KEYn` cuyo bit de protección de lectura por software también se quema en `BLOCK0`. Solo el motor hardware `AES-XTS` cableado entre la caché `MMU` y el bus `SPI0/1` puede usar esa llave. El modo `XTS` (*XEX-based Tweaked-codebook mode with ciphertext Stealing*) mezcla la dirección física de cada bloque de `16 B` de la Flash en el cifrado, impidiendo que un atacante copie un bloque cifrado de una dirección a otra. Al leer por USB con `esptool.py`, el atacante solo obtiene ruido blanco indistinguible del azar.
- **`Secure Boot v2` (`RSA-3072 PSS` con `SHA-256`):** Se quema en `eFuse` el resumen `SHA-256` de la llave pública RSA-3072 del laboratorio. En cada encendido (`t = 0 ms`), la **`Boot ROM` inmutable grabada por litografía en fábrica** verifica la firma digital RSA-PSS del *bootloader* y de la partición `APP` antes de saltar a ejecutar código: cualquier firmware no firmado con tu llave privada `.pem` detiene el arranque en seco.
- **Criterio de Ingeniería en Laboratorio Universitario:** Quemar `eFuses` en modo *Release* deshabilita la carga libre por USB/JTAG. Por ello, durante toda la etapa de desarrollo, calibración de sensores y docencia en la URL los `eFuses` **se mantienen vírgenes**, documentando el procedimiento exacto de sellado únicamente para despliegues permanentes no supervisados.

---

<a id="sec-2-5"></a>

## 2.5 Física Electrónica de las 4 Memorias del Nodo (`6T SRAM`, `1T1C PSRAM`, `NOR Flash`, `NAND FAT32`)

### (a) y (b) Física Microelectrónica de 1 Bit en las 4 Tecnologías del `ESP32-S3-WROOM-1 (N16R8)`

El sufijo **`N16R8`** del módulo `ESP32-S3-WROOM-1` [[4]](#referencias-bibliograficas) significa **`N`ormal temperature + `16` MB Quad-SPI NOR Flash + `8` MB Octal-SPI (`OPI`) PSRAM**, que se suman a los **`512 KB` de `SRAM` interna** del SoC y a la tarjeta **`MicroSDHC` (`NAND Flash`, hasta `32 GB FAT32`)** del nodo Servidor Hub. Entender cómo almacena físicamente **1 bit** cada tecnología explica su velocidad, volatilidad y envejecimiento:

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
   - **Advertencia física de hardware [[4]](#referencias-bibliograficas):** En el módulo `N16R8`, el bus Octal DDR de 8 líneas de datos de esta `PSRAM` ocupa internamente **`GPIO 33..37`** (específicamente `GPIO 35, 36, 37` expuestos en pines laterales de algunas placas DevKit). **Si conectas cualquier sensor o cable a `GPIO 35, 36 o 37`, corrompes el bus Octal y provocas un `Guru Meditation Error / Cache error` inmediato.** Por eso nuestro `config.h` ubica `SD_MMC` en `GPIO 38/39/40`, `FSPI LoRa` en `GPIO 10..14` e `I²C` en `GPIO 15/16`, dejando intactos `GPIO 35..37`!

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
   Conecta celdas de compuerta flotante en cadenas serie tipo `NAND` (altísima densidad de gigabytes por milímetro cuadrado) administradas por un procesador interno propio dentro de la tarjeta MicroSD (*Flash Translation Layer, FTL*, que ejecuta *wear-leveling* global y corrección de errores `BCH / LDPC`). El `ESP32-S3` se comunica con ella a través de su **controlador hardware dedicado `SD/MMC Host` en modo `1-bit` a `20 MHz`** (`PIN_SDMMC_CMD = 38`, `PIN_SDMMC_CLK = 39`, `PIN_SDMMC_D0 = 40`) [[7]](#referencias-bibliograficas).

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
1. **Aislamiento de Buses `SD_MMC` vs `FSPI` (`storageBegin()`, líneas 139–162):** Antes de tocar cualquier periférico, `storageBegin()` ejecuta `pinMode(PIN_LORA_NSS, OUTPUT); digitalWrite(PIN_LORA_NSS, HIGH);` (`GPIO 10 = HIGH`) y mantiene `ENABLE_SD_SPI_FALLBACK = 0`. Así, el transceptor `SX1276 LoRa` soldado en el bus `FSPI` (`GPIO 10/11/12/13`) [[14]](#referencias-bibliograficas) permanece en alta impedancia (`MISO` flotante) mientras la MicroSD opera de forma 100 % independiente en el bus `SD_MMC` (`GPIO 38/39/40`).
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

<a id="sec-2-6"></a>

## 2.6 Radiofísica y Protocolo `Bluetooth Low Energy (BLE 5.0)` y Coexistencia en Una Sola Antena

### (a) Intuición de Red: ¿Por qué `BLE` No Corta el Internet del Teléfono como un `SoftAP` Wi-Fi?
Cuando conectas un iPhone o Android a la red Wi-Fi abierta `Semilla-1` (`192.168.4.1`), el servidor DHCP del `ESP32-S3` entrega una IP en la subred `192.168.4.0/24`. El sistema operativo móvil asume que la interfaz `wlan0` es su nueva puerta de enlace predeterminada (*default route* `0.0.0.0/0`), desviando o congelando el tráfico de datos celulares (`4G/5G`) o desconectándote del router Wi-Fi del campus.

Por el contrario, **`Bluetooth Low Energy (`BLE 5.0 / 5.3`)`** [[26]](#referencias-bibliograficas) opera sobre una pila de protocolos completamente separada de `TCP/IP` (`PHY -> Link Layer -> L2CAP -> ATT -> GATT`). El teléfono conserva intacta su conexión Wi-Fi institucional o sus datos móviles `4G/5G` mientras intercambia comandos RPC JSON con el nodo Semilla a pocos metros de distancia y con una fracción del consumo energético.

---

### (b) Arquitectura Espectral de `BLE` y el Diseño Maestro de los Canales `37, 38 y 39`

Según la **`Bluetooth Core Specification v5.3` (Vol. 6, Part B, Sección 1.4.1)** [[26]](#referencias-bibliograficas), `BLE` divide la banda ISM de `2.4 GHz` en **`40 canales RF`** ($k = 0, 1, \dots, 39$) espaciados $\Delta f = 2\text{ MHz}$, utilizando modulación **`GFSK` (*Gaussian Frequency-Shift Keying*)** a `1 Msps` (índice de modulación $0.45 \le h \le 0.55$, producto ancho de banda-tiempo $BT = 0.5$, desviación pico $\ge \pm 185\text{ kHz}$):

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
En la especificación Bluetooth [[26]](#referencias-bibliograficas), `connInterval` se codifica en múltiplos de **$1.25\text{ ms}$**: `0x06` equivale a $6 \times 1.25\text{ ms} = 7.5\text{ ms}$ (el intervalo más rápido aceptado por el stack CoreBluetooth de Apple en iPhone) y `0x12` a $18 \times 1.25\text{ ms} = 22.5\text{ ms}$, logrando latencias de interfaz casi instantáneas.

---

### (c) Pila `ATT / GATT`, `CCCD 0x2902`, `MTU = 512` y Ejemplo Numérico de Rendimiento RPC

Sobre la capa de enlace, `BLE` organiza los datos mediante el protocolo **`ATT` (*Attribute Protocol*)** y el perfil jerárquico **`GATT` (*Generic Attribute Profile*, Vol. 3, Parts F y G)** [[26]](#referencias-bibliograficas). En `ble_bridge.cpp` implementamos el servicio estándar **Nordic UART Service (`NUS`)**:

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

Si en `transport_espnow.cpp` dejáramos `esp_wifi_set_ps(WIFI_PS_NONE)`, el baseband Wi-Fi secuestraría el sintetizador `PLL` en `2437 MHz` el 100 % del tiempo: el módem BLE jamás podría sintonizar los canales `37/38/39` ni los saltos `AFH`, provocando un *abort* o desconexión `GATT status 133 / 0x08 (Connection Timeout)`. Para que los tres protocolos convivan sin colapsar se cumplen dos reglas estrictas de hardware [[7]](#referencias-bibliograficas):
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


[&uarr; Volver al Índice General del Libro](#indice-general)


---

<a id="cap3"></a>

# Capítulo 3 — Disección Completa del Software: C++ Embebido, `FreeRTOS` Dual-Core, Maestro `ESP32-S3`, Esclavo `ATmega328P` y App Móvil


---

<a id="sec-3-1"></a>

## 3.1 Fundamentos Profundos de C++ Embebido y Arquitectura de Memoria (`ESP32-S3` vs `ATmega328P`)

### (a) Intuición Física: ¿Dónde Viven Exactamente tu Código y tus Variables Cuando Encendemos el Nodo?
Cuando programas en una computadora de escritorio con `16 GB` de RAM, rara vez piensas si un texto o un arreglo vive en la pila, en el montículo o en el disco. En un sistema ciberfísico autónomo como `Semilla v3.3`, en cambio, convivimos con **dos microcontroladores radicalmente distintos** comunicados entre sí:
- El **Maestro de Red `ESP32-S3-WROOM-1 (N16R8)`** [[4]](#referencias-bibliograficas), [[7]](#referencias-bibliograficas): procesador **Xtensa® Dual-Core LX7 de 32 bits a `240 MHz`** con unidad de punto flotante (`FPU`), caché `MMU`, `512 KB` de `SRAM` interna, `8 MB` de `OPI PSRAM` y `16 MB` de `Flash`.
- El **Coprocesador Esclavo de Sensores `Arduino Nano / Pro Mini` (`ATmega328P`)** [[15]](#referencias-bibliograficas): microcontrolador **AVR RISC de 8 bits a `16 MHz`** sin `FPU`, con `32 KB` de `Flash` y apenas **`2,048 bytes` (`2 KB`) de `SRAM`** total!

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
   La mayor parte del programa compilado (`.text` en `IROM`) se ejecuta leyendo la `NOR Flash` externa a través de una caché `MMU` de alta velocidad. Sin embargo, como vimos en la Sección 2.5, cuando `LittleFS` o `NVS` borran un sector de `4 KB` en la Flash, el chip Flash queda ocupado durante varios milisegundos y **el controlador suspende temporalmente la caché `MMU`**. Si en ese preciso microsegundo ocurre una interrupción de hardware (temporizador, radio o GPIO) cuya función vive en Flash, el procesador aborta con `Guru Meditation Error: Cache disabled but cached memory region accessed` [[7]](#referencias-bibliograficas). Las rutinas críticas del kernel y drivers de interrupción se colocan en `IRAM` (`SRAM` interna de instrucciones) para ejecutarse a `240 MHz` incluso mientras la Flash está borrando sectores.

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
   - En el **`ATmega328P` (`Semilla_Sensor_Nano.ino`)**, la CPU tiene **arquitectura Harvard estricta** [[15]](#referencias-bibliograficas): las instrucciones normales de lectura de datos (`LD`) solo ven direcciones de `SRAM` (`0x0100..0x08FF`), jamás la `Flash`. Por eso, si escribes `Serial.println("Texto largo")`, el compilador `avr-gcc` copia `"Texto largo"` a la `SRAM` antes de entrar a `setup()`. En `Semilla_Sensor_Nano.ino` (líneas 458–639) envolvemos **todas** las cadenas diagnósticas con **`F("...")`**, lo que obliga al compilador a dejarlas exclusivamente en `Flash` y leerlas byte a byte con la instrucción especial `LPM` (*Load Program Memory*). Resultado real medido: **todo el firmware del Nano gasta apenas `405 bytes` (`19 %`) de sus `2,048 bytes` de `SRAM`**!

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

<a id="sec-3-2"></a>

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

<a id="sec-3-3"></a>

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
  4. *Retransmisión con Jitter inverso al RSSI (`scheduleForward()`, lín. 386–388):* un nodo lejano (`rxRssi < -75 dBm`) espera menos tiempo (`8..22 ms` en crítico, `15..38 ms` en normal) que un nodo pegado al emisor (`20..45 ms` / `38..78 ms`), priorizando a los repetidores que logran mayor avance geográfico y mitigando el *Broadcast Storm Problem* [[8]](#referencias-bibliograficas).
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
   Según la especificación oficial **`NXP UM10204` (Sección 3.1.16)** [[16]](#referencias-bibliograficas), si el `ESP32-S3` se reinicia justo mientras un sensor esclavo estaba enviando un bit `'0'` en `SDA`, el esclavo queda esperando pulsos de reloj y retiene `SDA = LOW` indefinidamente (*bus lockup*). Antes de llamar a `Wire.begin(15, 16)`, nuestro código activa `INPUT_PULLUP`, verifica si `SDA == LOW && SCL == HIGH` e inyecta hasta **9 pulsos manuales de `SCL` a `~83 kHz`** (`6 µs LOW / 6 µs INPUT_PULLUP`) hasta que el esclavo suelta `SDA = HIGH`, fijando además **`Wire.setTimeOut(40)`** (`40 ms`) para que un cable arrancado en campo jamás congele `TaskSensors`!
2. **Conmutación Transparente `TCA9548A (0x70)` y Desambiguación en `0x68` (`scanSingleBus()`):**
   Si `i2cProbe(0x70)` responde `ACK`, `i2cPlugPlayScan()` barre los 8 canales aislados `CH0..CH7` escribiendo la máscara `1U << ch` en el `TCA9548A` [[13]](#referencias-bibliograficas) y al terminar cierra todos los interruptores (`tcaSelect(-1)` $\to$ `0x00`) para minimizar capacitancia parásita. Si no hay multiplexor, escanea el bus directo (`ch = -1`). Además, como tanto el acelerómetro **`MPU-6050`** como el reloj **`RTC DS3231`** comparten la dirección **`0x68`**, `scanSingleBus()` (líneas 300–310) lee primero el registro `WHO_AM_I (0x75)`: solo si devuelve `0x68/0x70/0x71/0x73` lo clasifica como IMU (`MPU6050/6500/9250`); de lo contrario lo registra limpiamente como `RTC DS3231`!
3. **El Escollo Clásico del Datasheet Bosch `BME280`: Extensión de Signo de 12 Bits en `dig_H4` y `dig_H5`:**
   En el sensor **`BME280`** [[30]](#referencias-bibliograficas), Bosch empaquetó dos coeficientes de calibración de humedad **con signo de 12 bits en complemento a dos** (`dig_H4` y `dig_H5`) compartiendo los dos nibbles del registro intermedio `0xE5` (`h[4]`):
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

<a id="sec-3-4"></a>

## 3.4 Disección Completa del Firmware Esclavo `Semilla_Sensor_Nano/Semilla_Sensor_Nano.ino` (`ATmega328P 5 V`)

### (a) Propósito Electrónico y Arquitectónico del Coprocesador `5 V`
Muchos sensores clásicos de instrumentación agrícola, ambiental y ultrasónica (`HC-SR04`, sondas analógicas `PH4502C`, calefactores de óxido metálico `MQ-135 / MQ-2`, sensores Hall ratiométricos `49E`) exigen alimentación y excursión analógica de **`0 a 5.0 V`**. Conectar una señal de `5.0 V` a un pin del `ESP32-S3` (cuyo máximo absoluto en hoja de datos es $V_{DD} + 0.3\text{ V} = 3.6\text{ V}$ [[4]](#referencias-bibliograficas)) destruiría la etapa de entrada CMOS.

El firmware **`Semilla_Sensor_Nano.ino`** (`663 líneas`, compilando en apenas **`5,972 B` (`19 %` de Flash)** y **`405 B` (`19 %` de SRAM)** sobre `Arduino Nano / Pro Mini 5 V`) transforma al `ATmega328P` en un **transductor inteligente autodescriptivo inspirado en `IEEE Std 1451.4 TEDS`** [[19]](#referencias-bibliograficas), enlazado al canal `CH0` del `TCA9548A` mediante el desplazador de nivel bidireccional MOSFET `BSS138` [[17]](#referencias-bibliograficas), [[18]](#referencias-bibliograficas).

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
1. **Tiempo de establecimiento del capacitor `Sample-and-Hold` (`14 pF`):** El datasheet del `ATmega328P` (Sección 24.6.1) [[15]](#referencias-bibliograficas) especifica que la entrada del conversor `SAR` conecta la fuente analógica a un capacitor interno $C_{\text{S/H}} = 14\text{ pF}$. Con sondas de alta impedancia (como electrodos de pH o divisores resistivos $> 10\text{ k}\Omega$), la primera conversión tras seleccionar el canal retiene carga residual previa; descartarla con `(void)analogRead(pin)` más `100 µs` garantiza equilibrio electrostático completo.
2. **Ganancia de Procesamiento por *Oversampling* (`Microchip AN8003 / AVR121` [[29]](#referencias-bibliograficas)):** En presencia de ruido térmico gaussiano no correlacionado ($\sigma_n \ge 0.5\text{ LSB}$, presente de forma natural en el riel de `5 V`), al promediar $M = 16 = 4^2$ muestras la potencia de señal coherente crece con $M^2$ mientras la varianza del ruido crece solo con $M$, reduciendo la desviación estándar del ruido por $\sqrt{16} = 4$ (equivalente a **$w = \log_4(16) = +2\text{ bits}$ extra de resolución efectiva de ruido**, $\Delta\text{SNR} = 10\log_{10}(16) = +12.04\text{ dB}$). Finalmente, sumar `8UL` antes de desplazar `>> 4` implementa redondeo simétrico exacto:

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

<a id="sec-3-5"></a>

## 3.5 Disección de `Semilla_App/` y Empaquetado `GZIP` en `PROGMEM`

### 1. Empaquetador `Semilla_App/sync_to_esp32.py` y Entrega *Zero-RAM*
El script `sync_to_esp32.py` fusiona `www/index.html`, `www/styles.css` y `www/app.js` en un solo documento HTML5 autocontenido de **`113,141 bytes`**, elimina enlaces externos innecesarios en modo aislado, aplica compresión **`GZIP` nivel 9** (algoritmo `DEFLATE`: diccionario deslizante `LZ77` + árboles de Huffman) reduciéndolo a **`30,025 bytes` (`26.5 %` del tamaño original)**, y genera `Semilla_v2_ESPNOW/app_bundle.h` junto con `APP_ICON_PNG` (`17,830 B`) en `PROGMEM`. En `web_ui.cpp` (`handleRoot()`, lín. 914–921), `server.send_P()` transmite esos `30.0 KB` directo desde la memoria `Flash` con la cabecera `Content-Encoding: gzip`, delegando la descompresión a la CPU gigahertz del smartphone y gastando **`0 bytes` de `Heap` de descompresión en el `ESP32-S3`**.

### 2. Cliente Unificado `Semilla_App/www/app.js` (`1,315 líneas`)
- **Enrutador Transparente de Doble Transporte (`apiGet` / `apiPost`):** Si `bleConnected === true`, serializa cualquier petición REST en una línea `REQ|<id>|<path>|<token>|<body>\n` vía `bleRpc()`, registrando una `Promise` en el diccionario `blePending = new Map()` con timeout de `6,500 ms` que se resuelve en cuanto `handleBleLine()` reensambla la línea `RES|<id>|<code>|<json>\n`. Si está en Wi-Fi local (`http://192.168.4.1`), invoca `fetch()` con la cabecera `X-Auth-Token`. El resto de la interfaz gráfica no necesita saber por qué medio físico viajan los bytes!
- **Física RF Interactiva y Asistente de Instalación:** `estMeters()` aplica el modelo *Log-Distance Path Loss* [[6]](#referencias-bibliograficas) ($d = 10^{(-40 - \text{RSSI})/(10 n)}$ con $n = 3.1$ para interiores y $n = 2.2$ para campo abierto) y sintetiza tonos acústicos en tiempo real con `AudioContext` cuya frecuencia sube conforme mejora el `score` (`0..100`), permitiendo posicionar nodos mirando la pared o el poste sin mirar la pantalla.

### 3. Plugin Nativo Android `SemillaBlePlugin.java` (`Capacitor`)
Resuelve tres desafíos reales del stack Bluetooth de Android (`Lines 63–256`):
1. **Bifurcación de Permisos por Nivel de API (`Build.VERSION.SDK_INT >= S`):** En `Android 12+ (API 31+)` solicita exclusivamente `BLUETOOTH_SCAN` y `BLUETOOTH_CONNECT` (sin exigir GPS); en `Android <= 11` solicita `ACCESS_FINE_LOCATION`.
2. **Secuencia Estricta Asíncrona GATT:** Android prohíbe encadenar operaciones GATT en la misma llamada porque su cola interna despacha 1 comando a la vez. El plugin encadena estrictamente los callbacks: `onConnectionStateChange(STATE_CONNECTED)` $\to$ `g.requestMtu(512)` $\to$ `onMtuChanged` $\to$ `g.discoverServices()` $\to$ `onServicesDiscovered` $\to$ `g.writeDescriptor(CCCD 0x2902 = ENABLE_NOTIFICATION_VALUE)` $\to$ **`onDescriptorWrite()`** (recién aquí resuelve `pendingConnectCall.resolve({connected: true})` hacia JavaScript, evitando que el primer comando `REQ|` salga antes de que las notificaciones `TX` estén armadas!).
3. **Reensamblado Thread-Safe (`synchronized (rxBuffer)`):** Concatena los fragmentos UTF-8 recibidos en `onCharacteristicChanged()` y emite eventos `bleLine` completos por cada `\n`.

---

<a id="sec-3-6"></a>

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
2. Como todos nuestros paquetes cifrados miden `<= 222 bytes` (por debajo del FIFO físico de `255 bytes` del `SX1276` [[14]](#referencias-bibliograficas)), **`crypto_mesh.cpp`, `packet.h`, `storage.cpp`, `chat.cpp`, `web_ui.cpp` y `ble_bridge.cpp` funcionan sin cambiar ni una sola coma**!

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


[&uarr; Volver al Índice General del Libro](#indice-general)


---

<a id="cap4"></a>

# Capítulo 4 — Electrónica Profunda: Electroquímica, Potencia Conmutada (`Boost` vs `LDO`), Física `I²C`, `MOSFET BSS138`, `ADC SAR` + *Oversampling* y Radio `LoRa 915 MHz`


---

> **Propósito formativo de este capítulo:** Un nodo autónomo de comunicaciones de emergencia y telemetría rural solo es tan confiable como la física analógica que sostiene sus voltajes, sus flancos de reloj y sus ondas electromagnéticas. En este capítulo analizaremos desde primeros principios —con nivel de libro de texto universitario de Electrónica de Potencia, Microelectrónica CMOS y Líneas de Transmisión— cada subsistema físico del hardware **Semilla (Fase I · v3.3)**, conectando cada ecuación directamente con el comportamiento medible en laboratorio y con las rutinas reales del firmware auditado (`Semilla_v2_ESPNOW/` y `Semilla_Sensor_Nano/`).

---

<a id="sec-4-1"></a>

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
   El `ESP32-S3` transmite una trama `ESP-NOW` a `WIFI_POWER_19_5dBm` (`340 mA` según hoja de datos `ESP32-S3-WROOM-1` [[4]](#referencias-bibliograficas)) mientras el `Arduino Nano` y sensores consumen `42 mA` y el `SX1276` transmite por `PA_BOOST` (`120 mA` [[14]](#referencias-bibliograficas)), sumando $I_{\text{5V(pico)}} = 0.502\text{ A}$ (`2.51 W` de salida). Con $\eta = 0.89$ a baja tensión, el `IP5310` exige a la celda un escalón brusco de:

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

Por ello, el cargador síncrono integrado dentro del **`Injoinic IP5310`** [[11]](#referencias-bibliograficas) ejecuta estrictamente tres etapas físicas:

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

<a id="sec-4-2"></a>

## 4.2 Electrónica de Potencia Conmutada Profunda: El Convertidor *Boost* Síncrono `Injoinic IP5310` (`TI SLVA372D` + Datasheet `IP5310`)

El corazón energético del nodo Semilla es el SoC **`Injoinic IP5310`** (`U1` en el Esquemático IEEE Hoja 1) [[11]](#referencias-bibliograficas). Su misión es tomar el voltaje variable y descendente de la celda `Li-Po` ($V_{\text{in}} \in [3.10\text{ V}, 4.20\text{ V}]$) y elevarlo con alta eficiencia a un riel regulado de **$V_{\text{out}} = 5.00\text{ V}$** capaz de entregar hasta `3.1 A`. Deduzcamos su operación completa aplicando las ecuaciones clásicas de diseño de etapas *Boost* de **`Texas Instruments SLVA372D`** (Brigitte Hauke) [[28]](#referencias-bibliograficas).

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

Sin embargo, en un convertidor físico real existen caídas óhmicas en la resistencia serie del devanado del inductor (`DCR`), en $R_{DS(\text{on})}$ de los MOSFETs y pérdidas dinámicas de conmutación, sintetizadas en la **eficiencia global de conversión $\eta = \frac{P_{\text{out}}}{P_{\text{in}}} \in (0, 1)$**. Para compensar la energía disipada en calor y seguir entregando exactamente $V_{\text{out}} = 5.00\text{ V}$, el controlador PWM interno del `IP5310` debe mantener cerrado `Q_LS` una fracción ligeramente mayor del ciclo. Tal como establece **`TI SLVA372D` (Ecuación 1)** [[28]](#referencias-bibliograficas), el ciclo de trabajo real de diseño es:

$$
D = 1 - \frac{V_{\text{in}} \cdot \eta}{V_{\text{out}}}
$$

Observa el sentido físico de esta expresión: si $\eta = 1$ (convertidor sin pérdidas), recuperamos $D = 1 - V_{\text{in}}/V_{\text{out}}$; conforme $\eta < 1$ disminuye o $V_{\text{in}}$ cae al descargarse la batería, **$D$ aumenta**, alcanzando el peor esfuerzo magnético y térmico cuando la batería está en su tensión mínima $V_{\text{in(min)}}$.

### 4.2.2 Cálculos Completos de Ingeniería de la Etapa de Potencia del `IP5310` ($f_s = 500\text{ kHz}$, $L = 1.0\text{ }\mu\text{H}$)

Apliquemos las ecuaciones de **`TI SLVA372D`** [[28]](#referencias-bibliograficas) y la hoja de datos del **`Injoinic IP5310`** [[11]](#referencias-bibliograficas) con los parámetros reales del módulo morado de Semilla:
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

A diferencia de un convertidor reductor (*Buck*) —donde la corriente del inductor fluye de forma continua hacia la salida—, en un convertidor **Boost** la corriente hacia el nodo de salida es **pulsante** (cero durante $DT$, y un trapecio de altura $I_{L}$ durante $(1-D)T$). Por tanto, el rizado pico a pico sobre el riel `+5V0` suma la descarga capacitiva durante $DT$ más el salto instantáneo sobre la resistencia serie equivalente (`ESR`) de los capacitores de salida [[28]](#referencias-bibliograficas):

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

El **`IP5310`** resuelve esto integrando una matriz **Power-Path (*Load Sharing*)** [[11]](#referencias-bibliograficas): cuando detecta `5 V` en `J1 (USB-C)`, abre una ruta directa desde `VIN_5V` hacia `VOUT (+5.0 V)` para alimentar al nodo Semilla mientras un **puente síncrono independiente mide exclusivamente la corriente que entra a `B+`** de la celda `BT1`, ejecutando un corte `C/20` exacto y conmutando en microsegundos sin reiniciar el `ESP32-S3` si se desconecta el cable USB-C.

#### Verificación del Umbral de *Light-Load Auto-Standby* (`~50 mA` durante `32 s`)

Según la hoja de datos del `IP5310` [[11]](#referencias-bibliograficas), si la corriente extraída de `VOUT (+5.0 V)` permanece por debajo de **`I_standby ≈ 45 mA – 50 mA` durante `t_standby ≈ 32 s`**, el SoC apaga el convertidor *Boost* para ahorrar batería en *power banks* comerciales. Sumemos el presupuesto real de corriente reflejada al riel `+5V0` en un nodo Semilla v3.3 activo (teniendo presente que en un regulador lineal `LDO` como `U2 AMS1117-3.3`, la corriente de entrada desde `+5V0` es igual a la corriente de salida en `+3V3` más su corriente quiescente $I_Q \approx 5\text{ mA}$):

| Subsistema Físico del Nodo Semilla v3.3 | Dominio de Tensión | Corriente Media Reflejada en `+5V0` | Pico Transitorio |
|---|---|---|---|
| `U5 ESP32-S3-WROOM-1` (`ESP-NOW` RX continuo + `BLE` + `SoftAP` + `WIFI_PS_MIN_MODEM`) [[4]](#referencias-bibliograficas) | `+5V0` (`VIN`) | `~95 mA` | `340 mA` (`TX +19.5 dBm`) |
| `U4 Arduino Nano` (`ATmega328P @ 16 MHz`, `5 V`, `ADC` activo + LED power) [[15]](#referencias-bibliograficas) | `+5V0` | `~19 mA` | `25 mA` |
| `U6 Semtech SX1276` (`915 MHz` en escucha / espera vía `U2 AMS1117-3.3`) [[14]](#referencias-bibliograficas) | `+3V3` &rarr; `+5V0` (1:1) | `~12 mA` | `120 mA` (`PA_BOOST +20 dBm`) |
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

<a id="sec-4-3"></a>

## 4.3 Regulación Lineal `LDO` (`AMS1117-3.3`) y Física de Impedancia en Frecuencia del Desacoplo (`100 µF` + `100 nF`)

### 4.3.1 Lazo de Retroalimentación Negativa, Voltaje de *Dropout* ($V_{DO}$) y `PSRR` (`~65 dB`)

Si el `ESP32-S3` ya trae en su placa de desarrollo un pequeño regulador de `3.3 V`, ¿por qué el Esquemático IEEE Hoja 1 incorpora un regulador lineal dedicado **`U2 (AMS1117-3.3)`** [[12]](#referencias-bibliograficas) alimentado desde `+5V0` para sostener al radio `LoRa SX1276`, al multiplexor `TCA9548A` y a los sensores `I²C`? Por dos razones físicas críticas: **presupuesto de corriente sin *brownout*** (evitar sumar los `120 mA` del `SX1276` a las ráfagas de `340 mA` del `ESP32-S3` en un solo regulador miniatura) y **pureza espectral de radiofrecuencia (`PSRR`)**.

Internamente, el **`AMS1117-3.3`** es un sistema clásico de control analógico en lazo cerrado continuo (sin conmutación):
1. **Referencia *Bandgap* de Silicio ($V_{\text{ref}} = 1.250\text{ V}$):** Suma un voltaje base-emisor $V_{BE}$ (coeficiente térmico negativo, $-2\text{ mV/}^\circ\text{C}$) con un voltaje proporcional a la temperatura absoluta $V_{\text{PTAT}} = \frac{kT}{q}\ln N$ (coeficiente positivo), logrando $\frac{\partial V_{\text{ref}}}{\partial T} \approx 0$ entre $-40\text{ }^\circ\text{C}$ y $+125\text{ }^\circ\text{C}$.
2. **Divisor de Muestreo y Amplificador de Error:** Dos resistencias internas ajustadas por láser ($R_a, R_b$) muestrean $V_{\text{fb}} = V_{\text{out}} \frac{R_b}{R_a + R_b}$. Un amplificador operacional de alta ganancia compara $V_{\text{fb}}$ contra $1.250\text{ V}$ y modula continuamente la corriente de base de un **elemento de paso serie cuasi-LDO (`PNP` excitando un transistor de potencia `NPN`)** para forzar:

$$
V_{\text{out}} = V_{\text{ref}}\left(1 + \frac{R_a}{R_b}\right) = \mathbf{3.30\text{ V} \pm 1\text{ \%}}
$$

#### Verificación del Margen de *Dropout* ($V_{DO}$)

Para que ese transistor de paso `NPN` permanezca en su región activa lineal (y no se sature perdiendo la regulación), requiere una caída mínima colector-emisor denominada **Voltaje de *Dropout* ($V_{DO}$)**. Según la hoja de datos de Advanced Monolithic Systems [[12]](#referencias-bibliograficas), a `800 mA` el `AMS1117` presenta $V_{DO(\text{típ})} = 1.10\text{ V}$ ($1.30\text{ V}$ máximo garantizado en todo el rango térmico; $\approx 1.00\text{ V}$ a `130 mA`). Verifiquemos nuestra condición de operación en Semilla:

$$
\Delta V_{\text{headroom}} = V_{\text{in}} - V_{\text{out}} = 5.00\text{ V} - 3.30\text{ V} = \mathbf{1.70\text{ V}} > V_{DO(\max)} = 1.30\text{ V}
$$

Disponemos de **`+400 mV` a `+600 mV` de margen neto** por encima del *dropout* incluso bajo caídas de cableado. *(Esta misma ecuación demuestra por qué jamás podrías alimentar un `AMS1117-3.3` directamente desde la batería `Li-Po` de `3.7 V` sin pasar primero por el `IP5310`: se requeriría $V_{\text{bat}} \ge 3.30 + 1.10 = 4.40\text{ V}$, imposible para una celda `1S` cuyo máximo es `4.20 V`!).*

#### Rechazo de Rizado de Fuente (`PSRR`) para Proteger los `-137 dBm` del `SX1276`

Un receptor `LoRa` operando a `-137 dBm` sobre $Z_0 = 50\text{ }\Omega$ está detectando en su entrada de antena una tensión eficaz de apenas **$V_{\text{ant}} = \sqrt{10^{-13.7}\times 10^{-3}\text{ W} \times 50\text{ }\Omega} \approx 0.0316\text{ }\mu\text{V}_{\text{rms}}$ (`31.6 nanovoltios`)** [[14]](#referencias-bibliograficas). Si conectáramos directamente un riel conmutado con $\Delta V_{\text{in}} = 40\text{ mV}_{\text{pp}}$ al sintetizador `PLL` del radio, modularíamos sus osciladores locales con espurias laterales.

La **Relación de Rechazo de Fuente de Alimentación (`PSRR`)** del `AMS1117-3.3` es de **`~65 dB`** (`60–75 dB` en banda baja [[12]](#referencias-bibliograficas), complementada en `500 kHz` por el polo pasivo de salida `C3 + C4`):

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

Para el encapsulado `SOT-223` soldado sobre cobre estándar ($R_{\theta JA} \approx 90\text{ }^\circ\text{C/W}$ [[12]](#referencias-bibliograficas)), la elevación de temperatura de la unión de silicio es $\Delta T_{J(\text{prom})} = 0.0624 \times 90 = \mathbf{5.6\text{ }^\circ\text{C}}$ en reposo y $\Delta T_{J(\text{pico})} = 0.246 \times 90 = \mathbf{22.1\text{ }^\circ\text{C}}$ en transmisión continua. Incluso bajo el sol de Zacapa o Petén a $T_A = 40\text{ }^\circ\text{C}$, la unión alcanza como máximo $T_J = 62.1\text{ }^\circ\text{C} \ll T_{J(\max)} = 125\text{ }^\circ\text{C}$, operando sin necesidad de disipador externo.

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

<a id="sec-4-4"></a>

## 4.4 Física Eléctrica y Temporal del Bus `I²C` (`NXP UM10204`)

El bus **`I²C` (*Inter-Integrated Circuit*)**, especificado oficialmente en **`NXP UM10204` (Rev. 7.0)** [[16]](#referencias-bibliograficas), comunica al `ESP32-S3` (`GPIO 15 = SDA`, `GPIO 16 = SCL`) con hasta 8 ramas de sensores mediante solo dos hilos activos.

### 4.4.1 Topología Drenador Abierto (*Open-Drain / Wired-AND*) y Dimensionamiento Exacto de $R_p$

En una salida digital **Push-Pull** ordinaria (como `SPI`), un `PMOS` superior conecta el pin a `+3.3 V` para emitir un `1` y un `NMOS` inferior lo conecta a `GND` para emitir un `0`. En un bus bidireccional compartido por múltiples chips en el mismo cable `SDA`, usar *Push-Pull* provocaría un **cortocircuito destructivo de `VCC` a `GND`** cada vez que un chip mantuviera `1` mientras otro respondiera `0` (`ACK`) o durante el arbitraje.

Por ello, `NXP UM10204` prohíbe el transistor superior: **todo puerto `I²C` es exclusivamente Drenador Abierto (*Open-Drain*)**:
- Ningún integrado puede inyectar corriente hacia arriba; solo puede **cerrar su `NMOS` a `GND`** (forzando `0` lógico) o **apagar su `NMOS` en alta impedancia (`Hi-Z`)**.
- Las resistencias externas de **Pull-Up ($R_p$)** hacia `+3V3` elevan pasivamente el bus al `1` lógico cuando **todos** los dispositivos están en `Hi-Z`, realizando físicamente en el cobre una compuerta **`AND` cableada (*Wired-AND*)**: basta que uno solo jale a `GND` para que la línea valga `0` sin cortocircuito alguno.

#### Deducción de los Límites $R_{p(\min)}$ y $R_{p(\max)}$ (`NXP UM10204` Sección 7.1)

1. **Límite Inferior $R_{p(\min)}$ (Capacidad de hundimiento de corriente $I_{OL}$):**
   En `Standard-Mode` (`100 kHz`) y `Fast-Mode` (`400 kHz`), el estándar garantiza que el `NMOS` interno de cualquier sensor puede hundir hasta $I_{OL(\max)} = 3.0\text{ mA}$ manteniendo un cero lógico válido $V_{OL(\max)} = 0.40\text{ V}$ [[16]](#referencias-bibliograficas). Aplicando la Ley de Ohm a $V_{DD} = 3.30\text{ V}$:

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
   - ¿Cómo logra un `Arduino Nano` de `16 MHz` preparar 8 bytes en software si el reloj `SCL` de `100 kHz` avanza cada `10 µs`? Gracias a que `SCL` **también es Open-Drain** [[15]](#referencias-bibliograficas), [[16]](#referencias-bibliograficas): apenas el periférico `TWI` del `ATmega328P` reconoce `0x20 + Read` y envía el bit `ACK`, su hardware interno activa la bandera `TWINT` y **retiene `SCL` clavado en `LOW`**.
   - El controlador `I²C` del `ESP32-S3` intenta subir `SCL` para pedir el primer bit de `0x53`, pero al leer físicamente que `SCL` sigue en `LOW`, **entra en espera automática** hasta que el esclavo lo suelte.
   - Durante esos pocos microsegundos de pausa segura, el `ATmega328P` ejecuta `onI2CRequest()` (`Semilla_Sensor_Nano.ino`, líneas 242–250), copia instantáneamente los 8 bytes precalculados de `g_txFrame[]` al buffer TWI mediante `Wire.write(snap, 8)` (que carga el primer byte en el registro `TWDR` y limpia `TWINT`), liberando `SCL` para despachar la ráfaga completa sin perder un solo bit.
   - **Protección contra cuelgues por *Clock Stretching* infinito:** Si un cable roto o un sensor averiado dejara `SCL` pegado a `GND`, el maestro esperaría eternamente congelando `TaskSensors`. Por eso `i2cPlugPlayBegin()` ejecuta `Wire.setTimeOut(40);` (`i2c_plugplay.cpp` línea 362), abortando limpiamente cualquier transacción que supere `40 ms`.

### 4.4.3 Bloqueo del Bus `I²C` (*Stuck Bus*) y Destrabe por 9 Pulsos de `SCL` (`NXP UM10204` Sección 3.1.16)

Uno de los fallos más desconcertantes en sistemas embebidos reales ocurre cuando el microcontrolador maestro (`ESP32-S3`) sufre un reinicio asíncrono (por botón `RESET`, actualización `OTA` o microcorte de energía) **justo a la mitad de la lectura de un byte** desde un sensor `I²C` (`BME280`, `DS3231` o `Arduino Nano`) que **no se reinició** porque su alimentación siguió presente:

1. **Mecanismo físico del bloqueo:** Supón que el esclavo estaba enviando el bit 3 del byte y ese bit valía **`0`**, por lo que el esclavo tiene su transistor `NMOS` de **`SDA` cerrado a `GND`**. De pronto el `ESP32-S3` se reinicia y deja de enviar pulsos `SCL`. El registro de desplazamiento del sensor queda congelado esperando el siguiente flanco de `SCL` para pasar al bit 4. Cuando el `ESP32-S3` arranca de nuevo e intenta iniciar `Wire.begin()`, observa **`SCL = HIGH` pero `SDA = LOW` permanente**: el hardware `I²C` del `ESP32-S3` interpreta que otro maestro tiene ocupado el bus (*Bus Busy / Arbitration Lost*) y **queda muerto hasta quitar la batería**.
2. **Solución oficial `NXP UM10204` (Sección 3.1.16 — *Bus Clear*)** [[16]](#referencias-bibliograficas): Antes de entregar los pines al periférico `Wire`, el maestro debe tomar `SCL` temporalmente como GPIO manual y generar **hasta 9 pulsos de reloj `SCL`** manteniendo `SDA` libre en `INPUT_PULLUP`. Esos pulsos hacen avanzar la máquina de estados del esclavo trabado a través de los bits restantes del byte interrumpido hasta llegar al 9.º pulso, donde el esclavo lee `SDA = HIGH` (`NACK`), aborta su transmisión y **suelta `SDA` de regreso a `HIGH`**.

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

<a id="sec-4-5"></a>

## 4.5 Análisis Transitorio de los 3 Estados del Traductor Bidireccional `MOSFET BSS138` (`NXP AN97055 / AN10441` y `onsemi BSS138`)

### 4.5.1 Incompatibilidad de Niveles CMOS entre `ESP32-S3` (`3.3 V`) y `ATmega328P` (`5.0 V`)

¿Qué sucede si conectas directamente `GPIO 15/16` del `ESP32-S3` a `A4/A5` del `Arduino Nano`?
1. **Con pull-ups a `+5.0 V`:** El `ESP32-S3` especifica un máximo absoluto en GPIO de $V_{\text{IO}(\max)} = 3.6\text{ V}$ [[4]](#referencias-bibliograficas). Aplicar `5.0 V` polariza en directa los diodos internos de protección `ESD` hacia el riel de `3.3 V` y degrada irreversiblemente el óxido de compuerta CMOS.
2. **Con pull-ups a `+3.3 V`:** Según la hoja de datos del **`Microchip ATmega328P` (Sección 29.7, *Two-Wire Serial Interface Characteristics*)** [[15]](#referencias-bibliograficas), el periférico `TWI` exige un nivel alto mínimo de entrada de **$V_{IH(\min)} = 0.7\,V_{CC}$**. Con $V_{CC} = 5.00\text{ V}$, se requiere **$V_{IH(\min)} = 3.50\text{ V}$**: ¡un riel de `3.30 V` queda **`200 mV` por debajo del mínimo garantizado** (margen de ruido negativo), provocando pérdida errática de tramas ante cualquier vibración térmica o rizado!

### 4.5.2 Parámetros de Silicio del `onsemi BSS138` y Análisis Transitorio en 3 Estados (`NXP AN97055 / AN10441`)

Herman Schutte propuso en **`Philips AN97055`** (actualizada como **`NXP AN10441`** [[17]](#referencias-bibliograficas)) resolver esta traslación bidireccional sin pin de dirección usando un único **MOSFET Canal-N de enriquecimiento de nivel lógico `BSS138`** por línea (`Q1` para `SDA`, `Q2` para `SCL` en Hoja 2). De la hoja de datos oficial **`onsemi BSS138/D`** [[18]](#referencias-bibliograficas) tomamos sus parámetros críticos:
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

<a id="sec-4-6"></a>

## 4.6 Matriz de Compuertas de Transmisión CMOS (`TCA9548A`), `ADC SAR` de 10 Bits + Teoría de *Oversampling* (`Microchip AVR121`) y Protocolo `Semilla-Bus`

### 4.6.1 Física de las *Transmission Gates* CMOS Complementarias en el `TCA9548A` (`0x70`)

El multiplexor **`Texas Instruments TCA9548A`** (`U3` en Hoja 2, dirección `0x70` con `A0 = A1 = A2 = GND`) [[13]](#referencias-bibliograficas) permite conectar hasta 8 canales `I²C` independientes (`CH0..CH7`), resolviendo colisiones de sensores con dirección fija (por ejemplo, varios `BME280` en `0x76` o varios `AHT20` en `0x38`).

¿Cómo construye internamente el `TCA9548A` un interruptor analógico bidireccional sin distorsión de nivel? Si usara un solo transistor de paso `NMOS` con su compuerta a $V_{DD} = 3.3\text{ V}$, al subir la señal `SDA` hacia `3.3 V`, su tensión $V_{GS} = V_{DD} - V_{\text{SDA}}$ caería por debajo de $V_{\text{th},n}$, disparando su resistencia a infinito y recortando los niveles altos. Si usara solo un `PMOS` (compuerta a `0 V`), fallaría simétricamente cerca de `0 V`, incapaz de transmitir ceros lógicos.

Por ello, cada uno de los 16 interruptores internos (`SD0..SD7` y `SC0..SC7`) es una **Compuerta de Transmisión CMOS Complementaria (*CMOS Transmission Gate*)**: un **`NMOS`** (controlado por `EN = 3.3 V`) conectado **en paralelo** con un **`PMOS`** (controlado por $\overline{\text{EN}} = 0\text{ V}$):

$$
R_{\text{on}}(V_{\text{sig}}) = \frac{1}{G_{\text{NMOS}}(V_{\text{sig}}) + G_{\text{PMOS}}(V_{\text{sig}})} = R_{\text{on},n} \parallel R_{\text{on},p} \approx \mathbf{8\text{ }\Omega\text{ a }15\text{ }\Omega}
$$

Cuando $V_{\text{sig}} \approx 0\text{ V}$, el `NMOS` conduce con fuerza máxima; cuando $V_{\text{sig}} \approx 3.3\text{ V}$, el `PMOS` toma el relevo; y a mitad de escala (`1.65 V`) ambos conducen en paralelo, manteniendo una curva $R_{\text{on}} \approx 10\text{ }\Omega$ prácticamente plana de riel a riel.

**Aislamiento de Capacitancias Parásitas:** Además de evitar colisiones de dirección, `NXP UM10204` prohíbe superar $C_{b(\max)} = 400\text{ pF}$ en un bus [[16]](#referencias-bibliograficas). Si unieras 8 cables largos de sensores de `75 pF` cada uno en estrella directa, sumarías $600\text{ pF} > 400\text{ pF}$, deformando los pulsos. Como `tcaSelect(ch)` en `i2c_plugplay.cpp` (líneas 98–103) escribe `1U << ch` activando **un solo canal a la vez** (y cierra todos con `0x00` al terminar en la línea 407 y 658), el `ESP32-S3` solo ve la capacitancia del ramal activo ($C_{b,\text{activo}} \approx 40\text{ pF} + 18\text{ pF}_{\text{mux}} + 75\text{ pF} = \mathbf{133\text{ pF}} \ll 400\text{ pF}$).

### 4.6.2 Arquitectura Interna del `ADC SAR` de 10 Bits del `ATmega328P` (`16 MHz`, `5.0 V`)

El firmware `Semilla_Sensor_Nano/Semilla_Sensor_Nano.ino` (`5 972 bytes` de Flash = `19 %`, `405 bytes` de SRAM = `19 %`) digitaliza señales analógicas completas de `0.000 V` a `5.000 V` mediante el **Convertidor Analógico-Digital de Aproximaciones Sucesivas (`SAR ADC`) de 10 bits** del `ATmega328P` [[15]](#referencias-bibliograficas):

1. **Reloj `ADC` con Prescaler `128` (`125 kHz`):** El núcleo `SAR` requiere un reloj entre `50 kHz` y `200 kHz` para que su escalera capacitiva interna se estabilice con precisión de `10 bits` (`DS40002061B` Sec. 24.4 [[15]](#referencias-bibliograficas)). A partir del cristal de $f_{\text{CPU}} = 16\text{ MHz}$, el divisor por `128` (`ADPS2:0 = 111`) fija:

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

¿Por qué `readAdcOversampled16()` en `Semilla_Sensor_Nano.ino` (líneas 168–178) acumula exactamente **16 muestras** separadas `100 µs` en lugar de llamar una sola vez a `analogRead(A0)`? La respuesta proviene de la teoría de procesamiento digital de señales formalizada para microcontroladores AVR en **`Microchip / Atmel AVR121 (AN8003)`** [[29]](#referencias-bibliograficas).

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

Igualando esta ganancia con los $6.02\,n\text{ dB} = 10 \log_{10}(4^n)\text{ dB}$ requeridos para obtener **$n$ bits adicionales de resolución efectiva**, deducimos la célebre **Ley $4^n$ de Sobremuestreo (`AVR121` Ec. 3-1)** [[29]](#referencias-bibliograficas):

$$
M = 4^n \quad \Longleftrightarrow \quad n = \frac{1}{2}\log_2(M)\text{ bits adicionales}
$$

- Para $n = +1\text{ bit}$ (`11 bits` efectivos, `+6.02 dB` SNR): $M = 4^1 = \mathbf{4\text{ muestras}}$.
- Para **$n = +2\text{ bits}$ (`12 bits` efectivos, `+12.04 dB` SNR / reducción de ruido RMS a la cuarta parte $\frac{\sigma}{\sqrt{16}} = \frac{\sigma}{4}$)**: $M = 4^2 = \mathbf{16\text{ muestras}}$!
- Para $n = +3\text{ bits}$ (`13 bits` efectivos, `+18.06 dB` SNR): $M = 4^3 = \mathbf{64\text{ muestras}}$.

> **Conexión exacta con `readAdcOversampled16()` en `Semilla_Sensor_Nano.ino`:**
> En la línea 173 sumamos $M = 16$ lecturas en `uint32_t acc` (rango `0..16368`, equivalente a `14 bits` crudos). Según `AVR121`, desplazar `acc >> 2` (*decimation* por $2^n = 2^2 = 4$) entrega una palabra de `12 bits` (`0..4092`, resolución virtual de `1.22 mV`). En Semilla desplazamos `(acc + 8UL) >> 4` (división redondeada entre `16` de vuelta a la escala estándar `0..1023`) para conservar compatibilidad directa con las constantes de calibración de `10 bits` (`SOIL_RAW_DRY = 850`, `SOIL_RAW_WET = 350`) mientras aprovechamos íntegramente los **`+12.04 dB` de rechazo de varianza** (reduciendo el parpadeo aleatorio a $\sigma / 4$) en apenas `~3.4 ms` de adquisición cada `100 ms`.

### 4.6.4 Especificación Completa de la Trama `Semilla-Bus` (`IEEE Std 1451.4 TEDS`) y Atomicidad en AVR de 8 Bits

Inspirado en las Hojas de Datos Electrónicas de Transductor (**`IEEE Std 1451.4-2004 TEDS`**) [[19]](#referencias-bibliograficas), todo esclavo `Semilla_Sensor_Nano` en `0x20..0x27` publica en su doble buffer `g_txFrame[8]` una estructura binaria autodescriptiva de **8 bytes *Little-Endian*** validada rigurosamente en `Semilla_v2_ESPNOW/i2c_plugplay.cpp` (líneas 583–656):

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
El `ATmega328P` tiene una `ALU` y bus de datos de **8 bits** [[15]](#referencias-bibliograficas). Escribir los 8 bytes de una trama requiere múltiples instrucciones `STS` / `ST` en ensamblador. Si la interrupción hardware `TWI_vect` (`onI2CRequest()`) se disparara cuando `loop()` apenas llevaba copiados 4 de los 8 bytes, el `ESP32-S3` recibiría mitad de trama nueva y mitad de trama vieja (*data tearing*), fallando el `checksumXor`! Por eso `publishSemillaFrame()` (`Semilla_Sensor_Nano.ino`, líneas 208–236) ensambla y calcula primero el `XOR` en un arreglo local `nextFrame[8]` en la pila y luego copia los 8 bytes hacia `g_txFrame[8]` dentro de una sección crítica ultracorta (`< 2 µs`) protegida por `noInterrupts() / interrupts()`.

*(De igual modo, observa en `i2c_plugplay.cpp` líneas 168–169 otro detalle de maestría a nivel de bits al leer el sensor `Bosch BME280` [[30]](#referencias-bibliograficas): los coeficientes de fábrica `dig_H4` y `dig_H5` vienen empacados compartiendo mitades de un registro de **12 bits con signo en complemento a 2**; el cast explícito `(int16_t)(((uint16_t)(int16_t)(int8_t)h[3] << 4) | (h[4] & 0x0F))` fuerza la extensión del bit de signo desde el bit 11 hasta el bit 15, evitando errores catastróficos de humedad relativa cuando un lote de fábrica trae coeficientes negativos!).*

---

<a id="sec-4-7"></a>

## 4.7 Transceptor Sub-GHz `Semtech SX1276` (`915 MHz`), Tiempo en el Aire (`Semtech AN1200.22`) y Física de Líneas de Transmisión (`VSWR`)

### 4.7.1 Aislamiento Arquitectónico de Buses: `SD_MMC 1-bit` vs `FSPI` Exclusivo y Reserva `OPI PSRAM`

En la placa **`ESP32-S3-WROOM-1 (N16R8)`** coexisten tres subsistemas síncronos de alta velocidad cuya separación física en `config.h` y `storage.cpp` evita los bloqueos clásicos de proyectos amateur:

1. **Pines Prohibidos de Silicio (`GPIO 26` al `GPIO 37`):** En los módulos con sufijo **`N16R8`** (`16 MB` Quad/Octal Flash + `8 MB` **Octal SPI `PSRAM`** a `80/120 MHz DDR`), los GPIOs `26..37` están cableados internamente dentro del blindaje metálico hacia los chips de memoria [[4]](#referencias-bibliograficas). Conectar cualquier sensor o resistencia a esos pines provoca un *Kernel Panic / IllegalInstruction* inmediato.
2. **Autopista Independiente `SD_MMC 1-bit` (`CMD = GPIO 38`, `CLK = GPIO 39`, `D0 = GPIO 40`):** Las tarjetas `MicroSD` tardan internamente de `5 ms` a `120 ms` en borrar páginas NAND Flash mientras retienen líneas de estado. Al usar el controlador periférico dedicado **`SD/MMC Host`** del `ESP32-S3` (`storage.cpp`, líneas 151–160) [[7]](#referencias-bibliograficas), el tráfico de archivos `/semilla/users.bin`, `/semilla/msgs.bin` y `/semilla/telemetry.csv` jamás pisa el bus `SPI`.
3. **Bus `FSPI` 100 % Puro para el `Semtech SX1276` (`GPIO 9..14`):** Los pines `NSS = GPIO 10`, `MOSI = GPIO 11`, `SCK = GPIO 12`, `MISO = GPIO 13`, `RST = GPIO 14` y `DIO0 = GPIO 9` quedan dedicados en exclusiva al radio `LoRa`. Más aún: en `storageBegin()` (`storage.cpp`, líneas 139–142) ponemos inmediatamente `pinMode(PIN_LORA_NSS, OUTPUT); digitalWrite(PIN_LORA_NSS, HIGH);` y fijamos `ENABLE_SD_SPI_FALLBACK = 0` en `config.h` (línea 76), garantizando que el `SX1276` soldado en el nodo nunca escuche ruido ni corrompa `MISO` durante el arranque.

### 4.7.2 Matemática de Modulación `LoRa CSS` y Ecuación Exacta de Tiempo en el Aire (*Time-on-Air*, `ToA`)

Mientras la malla local `ESP-NOW` opera a `2.437 GHz` (`1 Mbps DSSS`, baja latencia de pocos milisegundos para chat y sincronización a cientos de metros), el **`Semtech SX1276`** [[14]](#referencias-bibliograficas) opera en la banda `ISM` Sub-GHz de Región 2 UIT (Américas y Guatemala, **`902–928 MHz`**, centrada en **`915 MHz`** bajo **`FCC 47 CFR § 15.247`** [[24]](#referencias-bibliograficas)), donde la menor frecuencia triplica la longitud de onda ($\lambda_{915} = 32.76\text{ cm}$ vs $\lambda_{2437} = 12.30\text{ cm}$), reduciendo en **`8.5 dB`** las pérdidas de espacio libre de Friis [[21]](#referencias-bibliograficas) y atravesando follaje denso cafetalero o bosques nubosos con mucha menor absorción.

Según **`Semtech AN1200.22` (*LoRa Modulation Basics*)** [[27]](#referencias-bibliograficas), `LoRa` utiliza **Espectro Ensanchado por Chirps (`CSS`, *Chirp Spread Spectrum*)**:
- Dado un ancho de banda $BW \in \{125, 250, 500\}\text{ kHz}$ y un **Factor de Ensanchamiento $\text{SF} \in \{7, 8, 9, 10, 11, 12\}$**, cada símbolo codifica exactamente $\text{SF}$ bits eligiendo uno de $2^{\text{SF}}$ desplazamientos cíclicos iniciales posibles $k \in \{0, 1, \dots, 2^{\text{SF}}-1\}$.
- La frecuencia instantánea del símbolo *up-chirp* barre linealmente todo el ancho de banda $BW$ a tasa constante $\mu = \frac{BW}{T_{\text{sym}}} = \frac{BW^2}{2^{\text{SF}}}\text{ [Hz/s]}$ envolviéndose módulo $BW$:

$$
f_k(t) = f_{\min} + \left[\left(k\frac{BW}{2^{\text{SF}}} + \frac{BW}{T_{\text{sym}}}\,t\right) \bmod BW\right], \qquad 0 \le t < T_{\text{sym}}
$$

- **Ortogonalidad entre `SF7..SF12` y Ganancia de Procesamiento:** Al multiplicar la señal recibida en el receptor por el complejo conjugado de un *down-chirp* base ($e^{+j\pi \mu t^2}$) y calcular una **`FFT` de $2^{\text{SF}}$ puntos**, toda la energía dispersada durante $T_{\text{sym}}$ colapsa en un único pico espectral agudo en el bin $k$, logrando decodificar señales hasta **`20 dB` por debajo del piso de ruido térmico** ($\text{SNR}_{\min} = -7.5\text{ dB}$ en `SF7` hasta **$-20.0\text{ dB}$ en `SF12`**). Además, chirps con distinta pendiente $\mu$ (distinto `SF`) son casi ortogonales entre sí, permitiendo que dos transmisiones en el mismo canal `915 MHz` con diferente `SF` se decodifiquen simultáneamente sin destruirse.
- **Corrección de Errores Hacia Adelante (`FEC`):** Se añade redundancia de Hamming con tasa $\text{CR} = \frac{4}{4 + \text{RDD}}$, donde $\text{RDD} \in \{1, 2, 3, 4\}$ (`CR = 4/5` a `4/8`), junto con entrelazado diagonal (*interleaving*) que dispersa ráfagas de interferencia entre varios codewords.

#### Ecuaciones Exactas de Tiempo en el Aire (`ToA`, `Semtech SX1276` Sección 4.1.1.6)

Para dimensionar la cadencia de transmisión, el consumo de batería por paquete y el límite regulatorio de permanencia en canal (*dwell time*), la hoja de datos oficial **`SX1276` (Sección 4.1.1.6)** [[14]](#referencias-bibliograficas) define el tiempo exacto en el aire (**`ToA`**):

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
- $\text{DE} \in \{0, 1\}$: *Low Data Rate Optimization*; **obligatoriamente $\text{DE} = 1$ cuando $T_{\text{sym}} \ge 16\text{ ms}$** (p. ej. `SF11` y `SF12` a `125 kHz`), pues reduce 2 bits por bloque para evitar que la deriva térmica del cristal de cuarzo (`XTAL` de `32 MHz`) desplace la frecuencia más de medio bin durante un símbolo tan largo [[14]](#referencias-bibliograficas).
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

| Configuración (`PL = 36 B`, `BW = 125 kHz`, `CR = 4/5`) | $T_{\text{sym}}$ | `DE` | Símbolos Totales ($12.25 + N_{\text{pay}}$) | Tiempo en el Aire (`ToA`) | Sensibilidad `SX1276` [[14]](#referencias-bibliograficas) | Energía por Paquete (`+20 dBm`) | Observación Regulatoria `FCC 15.247` [[24]](#referencias-bibliograficas) |
|---|---|---|---|---|---|---|---|
| **`SF7`** | `1.024 ms` | `0` | `75.25` | **`77.06 ms`** (`1.0×`) | `-123 dBm` (`SNR -7.5 dB`) | **`30.5 mJ`** | Cumple holgadamente `< 400 ms` *dwell time* FHSS. |
| **`SF10`** | `8.192 ms` | `0` | `60.25` | **`493.57 ms`** (`6.4×`) | `-132 dBm` (`SNR -15.0 dB`) | **`195.5 mJ`** | Supera `400 ms` a `125 kHz` (usar `SF9` o `BW=250/500 kHz` en modo DTS). |
| **`SF12`** | `32.768 ms` | `1` | `60.25` | **`1974.27 ms`** (`25.6×`) | `-136 dBm` (`SNR -20.0 dB`) | **`781.8 mJ`** | **`25.6×` más gasto energético**; reservar solo para alertas SOS extremas o `BW=500 kHz`. |

Esta tabla demuestra numéricamente una lección fundamental de telecomunicaciones: **"poner `SF12` por defecto porque llega más lejos" es un grave error de ingeniería**, pues ocupa el espectro casi **2 segundos completos por paquete**, gasta **`25.6 veces` más energía** y viola el *dwell time* de `400 ms` de salto de frecuencia en `902–928 MHz` si no se ensancha el ancho de banda a `500 kHz` (modo híbrido/DTS).

### 4.7.3 Teoría de Líneas de Transmisión a `50 Ω`, Coeficiente de Reflexión $\Gamma$, `VSWR` y Protección del `PA_BOOST`

A `915 MHz`, la longitud de onda en espacio libre es $\lambda_0 = \frac{c}{f} = \frac{2.9979 \times 10^8\text{ m/s}}{9.15 \times 10^8\text{ Hz}} = \mathbf{32.76\text{ cm}}$, por lo que un monopolo resonante de cuarto de onda sobre el plano de tierra del PCB mide $\frac{\lambda_0}{4} = \mathbf{8.19\text{ cm}}$ (enrollado compactamente en la antena helicoidal `ANT1` de tu módulo `SX1276`) [[25]](#referencias-bibliograficas).

La red de acoplamiento LC de salida del amplificador **`PA_BOOST`** del `SX1276` está conjugadamente adaptada a una impedancia característica estándar **$Z_0 = 50\text{ }\Omega$** [[14]](#referencias-bibliograficas). Cuando una onda electromagnética incidente de amplitud compleja $V^+$ llega al pad `ANT` terminado en una impedancia de carga $Z_L$, las condiciones de frontera de tensión y corriente obligan a que se refleje hacia el interior del chip una onda regresiva $V^- = \Gamma V^+$ gobernada por el **Coeficiente de Reflexión Complejo $\Gamma$** y la **Relación de Onda Estacionaria de Voltaje (`VSWR`, *Voltage Standing Wave Ratio*)** [[25]](#referencias-bibliograficas):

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

   Sumada a la polarización DC de `3.30 V`, la cresta instantánea de RF supera los **`9.6 V` pico** sobre el diminuto transistor CMOS/LDMOS de salida del `SX1276` (cuya hoja de datos especifica tensión máxima absoluta de suministro $V_{DD(\max)} = 3.7\text{ V}$ [[14]](#referencias-bibliograficas)), provocando ruptura por avalancha / perforación del óxido de compuerta y disipación térmica concentrada de los `100 mW` reflejados dentro de micras cuadradas de silicio. Por ello, **soldar `ANT1` en el pad `ANT` es siempre el paso número uno antes de aplicar alimentación al módulo `SX1276`**.


[&uarr; Volver al Índice General del Libro](#indice-general)


---

<a id="cap5"></a>

# Capítulo 5 — Curso de Esquemáticos `IEEE Std 315`, Diagramas de Flujo, Guía de Montaje en Laboratorio y Bibliografía Verificable


---

> **Propósito formativo de este capítulo:** Un diseño electrónico no está terminado cuando funciona sobre la mesa del autor; está terminado únicamente cuando otro ingeniero o estudiante puede **leer sus planos normalizados sin ambigüedad, ensamblarlo sin quemar un solo integrado, ponerlo en marcha por etapas medibles con multímetro y verificar cada ecuación en su fuente bibliográfica primaria**. Este capítulo cierra el Libro Técnico de la Fase I (`v3.3`) integrando la lectura formal de planos bajo **`IEEE Std 315 / ANSI Y32.2`**, la arquitectura lógica completa en diagramas `Mermaid`, las 4 hojas esquemáticas vectoriales nodo por nodo, el protocolo de *Bring-Up* en 5 etapas y las **30 referencias primarias verificadas**.

---

<a id="sec-5-1"></a>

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

<a id="sec-5-2"></a>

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

<a id="sec-5-3"></a>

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

<a id="sec-5-4"></a>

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

<a id="sec-5-5"></a>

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
<a id="sec-5-6"></a>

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


[&uarr; Volver al Índice General del Libro](#indice-general)

