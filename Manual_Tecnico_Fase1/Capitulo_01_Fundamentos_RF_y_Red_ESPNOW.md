# Capítulo 1 — Física Electromagnética de Radiofrecuencia, Teoría de Decibelios, Propagación Real y Arquitectura de Malla Sin Maestro `ESP-NOW`

[&larr; Volver al Índice del Libro](./README.md) · [Siguiente: Capítulo 2 (Criptografía, Memorias y BLE) &rarr;](./Capitulo_02_Criptografia_Seguridad_y_BLE.md)

---

> **Propósito formativo de este capítulo:** En la ingeniería electrónica aplicada a telecomunicaciones rurales, copiar una librería inalámbrica sin comprender qué ocurre en el espacio físico entre dos antenas conduce inevitablemente a enlaces intermitentes, colisiones invisibles y redes que colapsan apenas llueve o se apaga un nodo. Este capítulo desarrolla desde los primeros principios de las ecuaciones de Maxwell hasta las líneas exactas de C++ y JavaScript de **Semilla `v3.3`**: cómo nace una onda electromagnética, bajo qué criterios regulatorios y físicos un ingeniero escoge la frecuencia portadora en Guatemala, la matemática completa de los decibelios, los seis fenómenos físicos que tumban un enlace de radio en campo (con su protocolo de diagnóstico e intervención), la anatomía byte por byte de una trama `IEEE 802.11 / ESP-NOW` en el aire y la teoría algorítmica que permite a nuestra red operar sin un solo nodo maestro (*Masterless Peer-to-Peer Mesh*).

---

## 1.1 Física Electromagnética de la Radiación y Cómo se Escoge la Frecuencia de un Sistema Inalámbrico

### 1.1.1 De electrones acelerados en el cobre a campos acoplados $\vec{E}$ y $\vec{B}$ en el espacio

En un circuito de corriente continua (`DC`), los electrones libres derivan a velocidad constante por una pista de cobre: alrededor del conductor existe un campo eléctrico estático $\vec{E}$ y un campo magnético estático $\vec{B}$, pero la energía permanece confinada alrededor del cable y **no se desprende al espacio**. Para que exista radiación electromagnética es indispensable **acelerar y desacelerar cargas eléctricas** a muy alta frecuencia [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

Cuando la etapa de potencia de radiofrecuencia (`PA`, *Power Amplifier*) interna del `ESP32-S3` inyecta en su pin `LNA_IN` una corriente sinusoidal que invierte su sentido $2.437 \times 10^9$ veces por segundo (`2437 MHz`, Canal 6), los electrones en la pista metálica de la antena sufren aceleraciones intensas ($\partial \vec{J} / \partial t \neq 0$). De acuerdo con las leyes de **Faraday-Maxwell** y **Ampère-Maxwell** en un medio sin cargas libres:

$$
\nabla \times \vec{E} = -\frac{\partial \vec{B}}{\partial t}, \qquad \nabla \times \vec{H} = \varepsilon \frac{\partial \vec{E}}{\partial t}
$$

donde $\vec{E}$ es la intensidad de campo eléctrico $[\text{V/m}]$, $\vec{H} = \vec{B}/\mu$ es la intensidad de campo magnético $[\text{A/m}]$, $\varepsilon = \varepsilon_r \varepsilon_0$ es la permitividad eléctrica del medio $[\text{F/m}]$ y $\mu = \mu_r \mu_0$ es su permeabilidad magnética $[\text{H/m}]$. Esta pareja de ecuaciones diferenciales acopladas revela el mecanismo físico de una onda de radio:
1. La corriente alterna sobre el metal de la antena crea un campo magnético variable en el tiempo ($\partial \vec{B}/\partial t$).
2. Ese campo magnético cambiante induce en el espacio vecino un campo eléctrico rotacional ($\vec{E}$).
3. A su vez, ese campo eléctrico variable ($\partial \vec{E}/\partial t$, la *corriente de desplazamiento* de Maxwell) engendra un nuevo campo magnético un paso más adelante, desprendiéndose del conductor como una perturbación autosostenida donde $\vec{E} \perp \vec{H}$ y ambos son perpendiculares a la dirección de propagación $\hat{k}$ [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

En el vacío (y con excelente aproximación en el aire seco troposférico, donde $\varepsilon_r \approx 1.0006$ y $\mu_r \approx 1$), las constantes universales fijan tanto la **velocidad de fase ($c$)** como la **impedancia intrínseca del espacio libre ($\eta_0$)**:

$$
c = \frac{1}{\sqrt{\mu_0 \varepsilon_0}} \approx 2.9979 \times 10^8\text{ m/s}, \qquad \eta_0 = \frac{|\vec{E}|}{|\vec{H}|} = \sqrt{\frac{\mu_0}{\varepsilon_0}} = \sqrt{\frac{4\pi \times 10^{-7}\text{ H/m}}{8.8542 \times 10^{-12}\text{ F/m}}} \approx 376.73\text{ }\Omega \approx 377\text{ }\Omega
$$

> **Significado físico de $\eta_0 \approx 377\text{ }\Omega$ para el diseñador electrónico:** Dentro de la placa de circuito impreso (`PCB`), la potencia de RF sale del chip por una línea de transmisión microstrip diseñada a una impedancia característica de **$Z_0 = 50\text{ }\Omega$** [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). El espacio abierto, en cambio, presenta a las ondas planas una impedancia de **$377\text{ }\Omega$**. **Una antena no es un simple pedazo de alambre:** es un **transformador electromagnético de impedancias** y modos guiados a modos radiados que adapta los $50\text{ }\Omega$ del circuito electrónico a los $377\text{ }\Omega$ del aire sin que la energía rebote de regreso hacia el transmisor [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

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

El espacio alrededor de cualquier antena de dimensión máxima $D$ $[\text{m}]$ no se comporta igual a un milímetro que a diez metros. Según la teoría clásica de antenas de Balanis [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), existen tres regiones concéntricas definidas por la **distancia de Fraunhofer ($d_f$)**:

$$
d_f = \frac{2 D^2}{\lambda}
$$

*(sujeta además a las condiciones geométricas $d_f \gg D$ y $d_f \gg \lambda / (2\pi)$ para antenas eléctricamente pequeñas)*.

- **Campo cercano reactivo ($r < 0.62\sqrt{D^3/\lambda}$ o $r < \lambda / 2\pi$):** A `2437 MHz`, $\lambda / (2\pi) \approx \mathbf{1.96\text{ cm}}$. En esos primeros `~2 cm` alrededor de la antena impresa del `ESP32-S3-WROOM-1`, predomina energía reactiva almacenada (capacitiva e inductiva) que oscila de ida y vuelta entre el espacio y el cobre sin radiarse. **Implicación crítica de montaje:** Si pegas una batería Li-Ion, un tornillo de acero, un disipador o el plano de tierra del PCB principal a menos de `1.5–2.0 cm` de la antena del módulo [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), alteras directamente su capacitancia reactiva, **desintonizas su frecuencia de resonancia** y desperdicias entre `10 dB` y `20 dB` de potencia antes siquiera de salir al aire.
- **Campo cercano radiante o región de Fresnel ($\lambda/2\pi < r < d_f$):** Predomina ya la energía radiada, pero la forma angular del haz todavía depende de la distancia $r$.
- **Campo lejano o región de Fraunhofer ($r \ge \max(d_f, \lambda)$):** Para la antena `MIFA` del `ESP32-S3` ($D \approx 1.8\text{ cm}$, $d_f = 2(0.018)^2/0.123 \approx 0.53\text{ cm}$, dominada por la cota física $r > \lambda = 12.3\text{ cm}$) y para un dipolo `915 MHz` de media onda ($D = \lambda/2 = 16.38\text{ cm} \implies d_f = 2(0.1638)^2/0.3276 = \mathbf{16.38\text{ cm}}$), a partir de `~20–50 cm` las ondas son localmente planas ($\vec{E} \perp \vec{H}$ en fase, $|\vec{E}|/|\vec{H}| = 377\text{ }\Omega$) y la densidad de potencia decae rigurosamente con $1/d^2$. Todas las ecuaciones de enlace inalámbrico (Friis, `FSPL`, `RSSI`) son válidas únicamente en **campo lejano** [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[21]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

---

### 1.1.3 ¿Cómo escoge un ingeniero electrónico la frecuencia? Regulación `ISM` en Guatemala (UIT Región 2 y `47 CFR § 15.247`)

Un error común en proyectos estudiantiles es comprar módulos de radio en tiendas internacionales fijándose únicamente en el precio (por ejemplo, módulos baratos de `433 MHz` o `868 MHz`) sin verificar la **atribución legal del espectro radioeléctrico**. El espectro es un bien público finito administrado globalmente por la **Unión Internacional de Telecomunicaciones (`UIT / ITU`)**, que divide el planeta en tres regiones regulatorias:
- **Región 1:** Europa, África y Medio Oriente (donde `433.05–434.79 MHz` y `868 MHz` son bandas libres de corto alcance).
- **Región 2:** **Todo el continente americano, incluyendo Guatemala** (administrado localmente por la Superintendencia de Telecomunicaciones, `SIT`, armonizada técnicamente con la normativa norteamericana **`FCC Title 47 CFR Part 15`**) [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
- **Región 3:** Asia-Pacífico.

En Guatemala y el resto de la **Región 2**, operar un transmisor sin comprar una concesión estatal multimillonaria exige trabajar dentro de las bandas **`ISM`** (*Industrial, Scientific and Medical*) de uso libre bajo las reglas técnicas de espectro ensanchado y modulación digital de **`47 CFR § 15.247`** [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

1. **¿Por qué descartamos `433 MHz` y `868 MHz` para Semilla en Guatemala?**
   - `868 MHz` en América choca directamente con bandas celulares comerciales licitadas (`Cellular 850 MHz / Band 5`): transmitir ahí es ilegal y causa interferencia celular.
   - `433.92 MHz` **no es una banda ISM de alta potencia en la Región 2**; en América cae bajo `47 CFR § 15.231` (mandos de portones y telemetría esporádica), que prohíbe transmisiones continuas de datos, limita la potencia de campo a niveles minúsculos ($\sim -10\text{ a }0\text{ dBm}$ efectivos) e impone silencios obligatorios entre paquetes.
2. **Las dos bandas `ISM` legítimas elegidas en la arquitectura Semilla (`47 CFR § 15.247`)** [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
   - **Banda Sub-GHz `902–928 MHz` (centro en `915 MHz`, ancho total `26 MHz`):** Reservada en nuestra PCB mediante el bus `FSPI` exclusivo (`GPIO 10..14` + `DIO0 = GPIO 9` en `config.h`) para el transceptor **`Semtech SX1276 LoRa`** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) en enlaces troncales entre comunidades o valles agrícolas.
   - **Banda `2400–2483.5 MHz` (`2.4 GHz`, ancho total `83.5 MHz`):** Empleada por el **`ESP32-S3`** para nuestra malla instantánea **`ESP-NOW`**, el portal **`SoftAP Wi-Fi`** de respaldo y el puente **`Bluetooth Low Energy (BLE)`** hacia teléfonos móviles [[3]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[26]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
   - En ambas bandas, `47 CFR § 15.247(b)` permite hasta **`1 W` (`+30 dBm`)** de potencia máxima conducida al conector de antena y hasta **`4 W` (`+36 dBm EIRP`)** con antenas omnidireccionales de hasta `6 dBi` cuando se utiliza modulación digital de ancho $\ge 500\text{ kHz}$ o salto de frecuencia (`FHSS`) [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Con los **`+19.5 dBm` (`89.1 mW`)** del `ESP32-S3` y los **`+20 dBm` (`100 mW`)** del `SX1276`, Semilla opera con amplio margen dentro de la ley guatemalteca e internacional.

---

### 1.1.4 El Triángulo Físico de Compromiso al Elegir Frecuencia

Una vez dentro de las bandas legales, ¿por qué no existe una "frecuencia perfecta" que sirva para todo? Porque las leyes de la física imponen un **triángulo irreducible de compromiso** entre tres variables fundamentales:

#### Vértice 1 — Dimensiones físicas de una antena resonante eficiente ($\lambda / 4$)
Para que un monopolo o antena plegada irradie con alta eficiencia ($\eta_{\text{rad}} > 70\%$) sin requerir redes de adaptación con pérdidas óhmicas severas (límite fundamental de Chu-Wheeler [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), su longitud eléctrica debe ser del orden de un cuarto de longitud de onda ($\lambda / 4$):
- A **`2437 MHz`**: $\lambda / 4 = 12.30\text{ cm} / 4 = \mathbf{3.08\text{ cm}}$. Al plegarse en meandros sobre fibra de vidrio `FR-4` ($\varepsilon_{\text{eff}} > 1$), cabe completa en un área impresa de apenas **`18 mm × 6 mm`** en el borde del módulo `ESP32-S3-WROOM-1` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), costo cero y cero conectores mecánicos que se oxiden en el trópico.
- A **`915 MHz`**: $\lambda / 4 = 32.76\text{ cm} / 4 = \mathbf{8.19\text{ cm}}$ (o un dipolo completo $\lambda / 2 = \mathbf{16.38\text{ cm}}$), lo que obliga a usar un látigo externo (`SMA / IPEX`) o resorte helicoidal dedicado en el módulo `SX1276`.

#### Vértice 2 — Ancho de Banda Disponible y Teorema de Capacidad de Canal de Shannon-Hartley (1948)
En su artículo fundacional de la teoría de la información [[22]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), Claude Shannon demostró que la tasa máxima de información libre de errores $C$ $[\text{bits/s}]$ que puede atravesar un canal de ancho de banda $B$ $[\text{Hz}]$ perturbado por ruido blanco gaussiano aditivo (`AWGN`) con relación señal a ruido lineal $\text{SNR} = S/N$ es:

$$
C = B \cdot \log_2\left(1 + \frac{S}{N}\right)
$$

Observa la asimetría matemática entre $B$ (fuera del logaritmo, crecimiento **lineal**) y $S/N$ (adentro del logaritmo, crecimiento **logarítmico**):
- **En `2.4 GHz` (`83.5 MHz` de espectro libre):** Podemos asignar un canal ancho de **`B = 20 MHz`** (Canal 6: `2427–2447 MHz`). Incluso con una señal débil donde $\text{SNR} = 1$ ($0\text{ dB}$, señal igual al ruido), la capacidad teórica de Shannon sigue siendo $C = 20 \times 10^6 \cdot \log_2(1 + 1) = \mathbf{20\text{ Mbps}}$! Por eso en `2.4 GHz` nuestro `ESP32-S3` transmite tramas `ESP-NOW` de `222 bytes` a **`1 Mbps`** en apenas `~2 ms` de tiempo en el aire, sirve páginas web/JSON completas por `SoftAP` y mantiene un enlace interactivo `BLE` con un teléfono inteligente simultáneamente.
- **En `915 MHz` (`26 MHz` de espectro libre con `LoRa CSS`):** Para alcanzar varios kilómetros con solo `100 mW`, `LoRa` reduce drásticamente el ancho de banda del canal a **`B = 125 kHz`** ($160$ veces más angosto que Wi-Fi) para recortar el ruido térmico que entra al receptor en $10\log_{10}(20\,\text{MHz}/125\,\text{kHz}) = \mathbf{22.0\text{ dB}}$, y esparce cada símbolo con factores `SF7..SF12` [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[27]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). A cambio, su tasa binaria cae a **`0.3–5.5 kbps`** (un paquete de `222 bytes` a `SF12 / 125 kHz` tardaría más de **`4 segundos`** en el aire, haciendo inviable servir una interfaz interactiva multiusuario o `BLE` al celular).

#### Vértice 3 — Apertura efectiva de captura y penetración en obstáculos y vegetación
Como demostraremos rigurosamente en la Sección 1.3, cuanto menor es la frecuencia (mayor $\lambda$), mayor es el área física de captura $A_e \propto \lambda^2$ de una antena resonante, mayor es su capacidad de difractarse alrededor de colinas y menor es su absorción dieléctrica en muros de concreto y follaje húmedo [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[21]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[23]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

| Parámetro de Ingeniería | `433.92 MHz` (Sub-GHz) | `915 MHz` (`LoRa SX1276`) | `2.4 GHz` (`ESP-NOW` Canal 6) | `5.8 GHz` (`Wi-Fi 5 GHz`) |
|---|---|---|---|---|
| **Estatus legal en Guatemala (UIT Región 2)** | **Restringido** (`§ 15.231`, baja potencia, *duty cycle* severo) | **Banda `ISM` Libre** (`47 CFR § 15.247`, `902–928 MHz`) [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | **Banda `ISM` Libre** (`47 CFR § 15.247`, `2400–2483.5 MHz`) [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | **Banda `ISM / U-NII` Libre** (`5725–5850 MHz`) [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) |
| **Longitud de onda ($\lambda$ en aire)** | $69.09\text{ cm}$ | $32.76\text{ cm}$ | $12.30\text{ cm}$ ($2437\text{ MHz}$) | $5.17\text{ cm}$ ($5800\text{ MHz}$) |
| **Monopolo resonante ($\lambda / 4$)** | $17.27\text{ cm}$ (antena larga) | $8.19\text{ cm}$ (látigo/helicoidal) | $3.08\text{ cm}$ (cabe en PCB `WROOM-1`) | $1.29\text{ cm}$ (muy compacta) |
| **Ancho de banda total de la banda** | $1.74\text{ MHz}$ (en Región 1) | $26.0\text{ MHz}$ | $83.5\text{ MHz}$ | $125.0\text{ MHz}$ |
| **Ancho de canal típico ($BW$)** | $125\text{–}250\text{ kHz}$ | $125\text{–}500\text{ kHz}$ | $20\text{ MHz}$ (`802.11b`) / $2\text{ MHz}$ (`BLE`) | $20\text{–}80\text{ MHz}$ (`OFDM`) |
| **Tasa de datos típica** | $0.3\text{–}10\text{ kbps}$ | $0.3\text{–}37.5\text{ kbps}$ [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | **`1 Mbps`** (`ESP-NOW` largo alcance) a `54 Mbps` | $6\text{–}433+\text{ Mbps}$ |
| **`FSPL` a $d = 50\text{ m}$ (espacio libre)** | $59.17\text{ dB}$ | $65.65\text{ dB}$ | $74.16\text{ dB}$ | $81.70\text{ dB}$ |
| **Penetración en muros y vegetación húmeda** | Muy alta | **Alta** (baja absorción por agua) | **Media** (absorción dipolar del $\text{H}_2\text{O}$) | **Baja** (rebota y se atenúa rápido) |
| **Compatibilidad directa con Smartphones** | Ninguna (requiere hardware externo) | Ninguna (requiere puente local) | **Nativa universal (`BLE` + `Wi-Fi`)** | Nativa en gama media/alta (sin `BLE`) |
| **Rol en la Arquitectura Semilla** | Descartado por regulación Región 2 | **Backhaul / Troncal kilométrico** (bus `FSPI` reservado) | **Malla local Fase I + Acceso `BLE`/`HTTP`** | Descartado (menor alcance y sin `ESP32-S3`) |

> **Conclusión de diseño arquitectónico:** Ninguna banda sola resuelve ambos mundos. Por eso **Semilla Fase I** explota `2.4 GHz` en el `ESP32-S3` a `1 Mbps DSSS` (`+19.5 dBm`, sensibilidad `-98 dBm`) para lograr una malla local sin maestro de respuesta instantánea (`< 15 ms` por salto) directamente accesible por cualquier celular vía `BLE` o `Wi-Fi` sin accesorios adicionales, mientras deja físicamente ruteado y protegido en hardware el bus `FSPI` para el radio `SX1276` de `915 MHz` como puente troncal inter-aldea.

---

## 1.2 Teoría Completa de Decibelios (`dB`, `dBm`, `dBW`, `dBi`, `dBd`) y Cascada de Potencias

### 1.2.1 ¿Por qué la ingeniería de RF trabaja en escala logarítmica?

En electrónica digital o de potencia de baja frecuencia trabajamos cómodamente en unidades lineales porque las magnitudes varían en un factor de $10$ o $100$ (de $50\text{ mV}$ a $5\text{ V}$). En un enlace de radiofrecuencia, la potencia atraviesa **hasta 15 órdenes de magnitud** en unos cuantos metros:
- La etapa transmisora del `ESP32-S3` entrega a la pista de antena **$P_{\text{TX}} \approx 89.1\text{ mW} = 8.91 \times 10^{-2}\text{ W}$** (`+19.5 dBm`).
- En el límite de sensibilidad del receptor (`-98 dBm`), la potencia electromagnética capturada por la antena vecina es de apenas **$P_{\text{RX}} \approx 1.585 \times 10^{-13}\text{ W} = 0.1585\text{ picovatios}$** (¡casi **seiscientos mil millones de veces menor**!).
- En el radio `LoRa SX1276` (`-148 dBm` [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)), la potencia mínima decodificable baja hasta **$1.585 \times 10^{-18}\text{ W}$** (`1.585 attovatios`).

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

   Por ejemplo, el límite máximo conducido de `47 CFR § 15.247` ($1\text{ W}$) se escribe indistintamente como **`0 dBW`** o **`+30 dBm`** [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

4. **`dBi` vs. `dBd` (ganancia directiva de una antena pasiva):**
   Una antena de cobre o PCB es un elemento **100 % pasivo**: por conservación de la energía, no "crea" vatios adicionales. Lo que hace su geometría es **concentrar** en las direcciones útiles (por ejemplo, hacia el horizonte donde están los otros nodos Semilla) la energía que de otro modo se desperdiciaría hacia el cielo o hacia el subsuelo [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
   - **`dBi` (*decibels relative to an Isotropic radiator*):** Compara la intensidad de radiación en la dirección de máxima ganancia frente a un **radiador isotrópico ideal** (una fuente puntual hipotética que reparte su potencia uniformemente en las $4\pi$ estereorradianes de una esfera perfecta, con ganancia $G = 1 = 0\text{ dBi}$).
   - **`dBd` (*decibels relative to a half-wave Dipole*):** Compara la antena frente a un **dipolo resonante clásico de media onda ($\lambda/2$)** en el espacio libre. La solución analítica de Maxwell para un dipolo $\lambda/2$ sin pérdidas arroja una directividad máxima en su plano ecuatorial de $D_0 = 1.6409 \implies 10\log_{10}(1.6409) = \mathbf{2.15\text{ dBi}}$ [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Por consiguiente:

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
2. **Polarización lineal y Factor de Pérdida por Desalineación (`PLF`):** La polarización de una onda es la orientación espacial de su vector campo eléctrico $\vec{E}$. Una antena vertical emite polarización **vertical**; una horizontal emite polarización **horizontal**. Si la antena transmisora y la receptora forman un ángulo relativo $\psi$ entre sus ejes de polarización, el voltaje inducido en la receptora se proyecta como $V_{\text{RX}} \propto |\vec{E}| \cos\psi$, por lo que la pérdida de potencia por desalineación (*Polarization Loss Factor*) es [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
\text{PLF}_{[\text{dB}]} = 10 \cdot \log_{10}\left(\cos^2\psi\right) = 20 \cdot \log_{10}\left(|\cos\psi|\right)
$$

   - Si ambas están paralelas ($\psi = 0^\circ$): $\cos(0^\circ) = 1 \implies \mathbf{0\text{ dB}}$ de pérdida (acoplamiento óptimo).
   - Si una está inclinada a $\psi = 45^\circ$: $\cos^2(45^\circ) = 0.5 \implies \mathbf{-3.01\text{ dB}}$ (se pierde la mitad de la potencia).
   - Si están cruzadas perpendicularmente ($\psi = 90^\circ$, una vertical y otra acostada horizontal): en espacio libre ideal $\cos(90^\circ) = 0 \implies -\infty\text{ dB}$; en la práctica real, por despolarización en rebotes de paredes y suelo, **pierdes entre `-15 dB` y `-25 dB`** (¡equivalente a meter dos muros de concreto extra en medio!).
3. **¿Cómo irradia la antena `MIFA` impresa en el `ESP32-S3-WROOM-1`?**
   El módulo `ESP32-S3-WROOM-1` incorpora una antena **`MIFA`** (*Meandered Inverted-F Antenna*, variante impresa en PCB de la antena `PIFA`) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Consiste en una traza resonante en zig-zag de $\sim \lambda/4$ alimentada en un punto intermedio de `50 Ω` y cortocircuitada en un extremo al plano de tierra (`GND`) de la lata blindada del módulo.
   - **El plano de tierra del módulo es la otra mitad de la antena** (actúa como contra-antena o imagen eléctrica).
   - Su ganancia pico típica según la hoja de datos de Espressif es **$G \approx +2.0\text{ dBi}$** (con un patrón cuasi-omnidireccional que varía entre $-2\text{ dBi}$ y $+2\text{ dBi}$ según el ángulo azimutal y el tamaño de tu PCB base) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
   - **Regla de oro de diseño de PCB y gabinete [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):** La franja de antena sobresale en el extremo superior del `WROOM-1`. Debajo y a los lados inmediatos (`>= 15 mm`) de esa antena **NO debe haber cobre (`GND` ni pistas de señal), ni cables `I²C`, ni baterías, ni paredes metálicas**; lo ideal es que la antena del `ESP32-S3` asome justo en el borde exterior de la placa madre mirando hacia el plástico (`ABS`/`PLA`) de la caja.

---

### 1.2.5 Tabla Maestra de Conversión y Ejercicios Resueltos Paso a Paso

| Relación en `dB` | Factor de Potencia ($10^{\text{dB}/10}$) | Factor de Voltaje / Campo ($10^{\text{dB}/20}$) | Nivel Absoluto en `dBm` | Potencia Física Exacta | Voltaje RMS en $R = 50\text{ }\Omega$ ($V = \sqrt{P \cdot 50}$) | Referencia Real en Semilla / RF |
|---:|---:|---:|---:|---:|---:|---|
| **`+30 dB`** | $\times 1\,000$ | $\times 31.62$ | **`+30.0 dBm`** (`0 dBW`) | $1.000\text{ W}$ | $7.071\text{ V}_{\text{rms}}$ | Límite máximo conducido `FCC § 15.247` [[24]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) |
| **`+20 dB`** | $\times 100$ | $\times 10.00$ | **`+19.5 dBm`** | **$89.125\text{ mW}$** | **$2.111\text{ V}_{\text{rms}}$** | **Potencia TX `ESP32-S3` (`WIFI_POWER_19_5dBm`)** |
| **`+10 dB`** | $\times 10$ | $\times 3.162$ | **`+10.0 dBm`** | $10.00\text{ mW}$ | $707.1\text{ mV}_{\text{rms}}$ | Transmisor Bluetooth Clase 1 / Wi-Fi bajo consumo |
| **`+3 dB`** | $\times 2.00$ | $\times 1.414$ | **`+3.0 dBm`** | $1.995\text{ mW}$ | $315.8\text{ mV}_{\text{rms}}$ | El doble de $1\text{ mW}$ |
| **`0 dB`** | $\times 1.00$ | $\times 1.000$ | **`0.0 dBm`** (`-30 dBW`) | **$1.000\text{ mW}$** | **$223.6\text{ mV}_{\text{rms}}$** | **Referencia base de la escala `dBm`** |
| **`-3 dB`** | $\times 0.50$ ($\div 2$) | $\times 0.707$ | **`-40.0 dBm`** | $100.0\text{ nW}$ ($10^{-7}\text{ W}$) | $2.236\text{ mV}_{\text{rms}}$ | `RSSI` calibrado a $d = 1\text{ m}$ (`tx1m` en `app.js`) |
| **`-6 dB`** | $\times 0.25$ ($\div 4$) | $\times 0.500$ | **`-60.0 dBm`** | $1.000\text{ nW}$ ($10^{-9}\text{ W}$) | $223.6\text{ }\mu\text{V}_{\text{rms}}$ | Señal **Excelente** (`verdict = 3` si `>-62 dBm`) |
| **`-10 dB`** | $\times 0.10$ ($\div 10$) | $\times 0.316$ | **`-76.0 dBm`** | $25.12\text{ pW}$ | $35.44\text{ }\mu\text{V}_{\text{rms}}$ | Umbral inferior de zona **Óptima** (`verdict = 2`) |
| **`-20 dB`** | $\times 0.01$ ($\div 100$) | $\times 0.100$ | **`-85.0 dBm`** | $3.162\text{ pW}$ | $12.57\text{ }\mu\text{V}_{\text{rms}}$ | Corte de enlace útil en `Site-Survey` (`verdict = 0`) |
| **`-30 dB`** | $\times 0.001$ ($\div 1000$) | $\times 0.0316$ | **`-98.0 dBm`** | **$0.1585\text{ pW}$** | **$2.815\text{ }\mu\text{V}_{\text{rms}}$** | **Sensibilidad límite RX `ESP32-S3` @ `1 Mbps DSSS`** [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) |
| **`-50 dB`** | $10^{-5}$ | $3.16 \times 10^{-3}$ | **`-148.0 dBm`** | $1.585 \times 10^{-18}\text{ W}$ | $8.90\text{ nV}_{\text{rms}}$ | Sensibilidad extrema `LoRa SX1276` [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) |

#### Ejercicio Resuelto 1.1 — Cascada completa de potencias, `EIRP` y voltaje en el pin del receptor
**Planteamiento:** Un nodo Semilla de cabecera emplea la variante `ESP32-S3-WROOM-1U` (con conector coaxial `U.FL / IPEX` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)) configurada en firmware con `WiFi.setTxPower(WIFI_POWER_19_5dBm)` (`transport_espnow.cpp`, línea 78). Se conecta mediante un latiguillo (*pigtail*) coaxial `RG-178` de $15\text{ cm}$ que introduce una pérdida de inserción $L_{\text{cable}} = 0.8\text{ dB}$ a una antena colineal omnidireccional externa de fibra de vidrio de $G_{\text{TX}} = 5.0\text{ dBi}$. La onda viaja hacia otro nodo estándar `ESP32-S3-WROOM-1` (antena PCB integrada $G_{\text{RX}} = 2.0\text{ dBi}$, sin cable externo) sufriendo en el trayecto una pérdida total por distancia y un muro de ladrillo de $L_{\text{trayecto}} = 94.7\text{ dB}$.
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

## 1.3 Física de la Atenuación: Los 6 Fenómenos por los que Cae un Enlace y Cómo Mejorarlo en Campo

Cuando un estudiante instala dos nodos en un campus o en una comunidad agrícola y observa que el enlace se degrada o se corta, casi siempre piensa: *"le falta potencia al transmisor"*. Sin embargo, subir la potencia de `+19.5 dBm` al máximo legal `+30 dBm` (`1 W`, consumiendo diez veces más batería) apenas aporta `+10.5 dB`, mientras que **un solo error geométrico o de instalación puede estar robándole `-25 dB` a `-40 dB`**. A continuación estudiamos los **seis mecanismos físicos reales** que gobiernan un enlace de radio [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[21]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[23]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) y cómo diagnosticarlos.

---

### 1.3.1 Fenómeno 1 — Expansión Geométrica Esférica y Ecuación de Transmisión de Friis (1946)

Imaginemos dos antenas en el vacío absoluto, lejos del suelo y de todo obstáculo. Cuando el transmisor entrega una potencia $P_t$ $[\text{W}]$ a una antena con ganancia directiva $G_t$ (lineal), a una distancia $d$ $[\text{m}]$ en campo lejano esa energía se ha repartido sobre la superficie de una esfera de área $A_{\text{esfera}} = 4\pi d^2$. La **densidad de flujo de potencia** (magnitud media del vector de Poynting $\vec{S} = \frac{1}{2}\text{Re}\{\vec{E} \times \vec{H}^*\}$) en la dirección de máxima radiación vale:

$$
S = \frac{P_t \cdot G_t}{4\pi d^2} \quad \left[\frac{\text{W}}{\text{m}^2}\right]
$$

Observa que **$S$ NO depende de la frecuencia $f$**: en el espacio vacío, un frente de onda de `2.4 GHz` y uno de `915 MHz` emitidos con igual potencia y ganancia transportan **exactamente los mismos vatios por metro cuadrado** a $50\text{ m}$ de distancia.

¿De dónde sale entonces la famosa dependencia con la frecuencia? En su histórico artículo de dos páginas de 1946 [[21]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), Harald T. Friis introdujo el concepto de **apertura efectiva ($A_e$, en $[\text{m}^2]$)** de la antena receptora: la "red de mariposas electromagnética" con la que la antena intercepta esa lluvia de vatios por metro cuadrado ($P_r = S \cdot A_e$). Mediante termodinámica de radiación de cuerpo negro y reciprocidad electromagnética [[25]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), toda antena de ganancia lineal $G_r$ que opera a longitud de onda $\lambda$ posee una apertura efectiva universal:

$$
A_e = \frac{\lambda^2}{4\pi} G_r \quad [\text{m}^2]
$$

Multiplicando la densidad de potencia incidente $S$ por el área de captura $A_e$ obtenemos la **Ecuación de Transmisión de Friis** en forma lineal [[21]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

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

Cuando una onda abandona el aire ($\varepsilon_r \approx 1$) e incide sobre una pared de ladrillo, una losa de concreto armado, un árbol húmedo o el cuerpo de un operador, ocurren dos pérdidas simultáneas modeladas rigurosamente en la Recomendación **`ITU-R P.2040-3`** (*Effects of building materials and structures on radiowave propagation above about 100 MHz*) [[23]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

1. **Pérdida por reflexión de Fresnel en las interfaces aire–muro y muro–aire:** Debido al salto brusco de impedancia intrínseca entre el aire ($\eta_0 = 377\text{ }\Omega$) y el material de permitividad relativa compleja $\eta_{\text{mat}} = \varepsilon'_r - j\varepsilon''_r$ ($\eta_{\text{muro}} = \eta_0 / \sqrt{\varepsilon'_r - j\varepsilon''_r}$), una fracción de la onda rebota como en un espejo (en concreto típico con $\varepsilon'_r \approx 5.24$, la impedancia cae a $\sim 165\text{ }\Omega$). En una lámina metálica ($\sigma \sim 10^7\text{ S/m}$, techo de zinc/aluzinc o gabinete de acero), el coeficiente de reflexión es $|\Gamma| \approx 1$: la onda **no atraviesa el metal** (profundidad pelicular o *skin depth* $\delta = 1/\sqrt{\pi f \mu \sigma} \approx 1.3\text{ }\mu\text{m}$ en cobre a `2.4 GHz`).
2. **Atenuación óhmica y relajación dipolar dentro del espesor del material:** La `ITU-R P.2040-3` parametriza experimentalmente la parte real de la permitividad como $\varepsilon'_r(f) = a \cdot f_{\text{GHz}}^b$ y la conductividad efectiva equivalente del material como [[23]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
\sigma(f) = c \cdot \left(f_{[\text{GHz}]}\right)^d \quad [\text{S/m}]
$$

   Por ejemplo, para el **concreto** (`ITU-R P.2040-3`, Tabla 3), $a = 5.24, b = 0$, $c = 0.0462, d = 0.7822$: al subir la frecuencia de $0.915\text{ GHz}$ a $2.437\text{ GHz}$, la conductividad efectiva de pérdidas $\sigma(f)$ crece de $0.043\text{ S/m}$ a **$0.093\text{ S/m}$** (¡más del doble de disipación térmica por centímetro recorrido dentro del muro!).
3. **El papel crítico del agua ($\text{H}_2\text{O}$) cerca de `2.45 GHz`:** La molécula de agua es un dipolo eléctrico permanente. A frecuencias de microondas en torno a `2.45 GHz` (exactamente la frecuencia de diseño de los hornos de microondas domésticos) y hacia frecuencias superiores, el campo eléctrico alternante hace rotar las moléculas de agua líquida con fuerte fricción viscosa intermolecular ($\varepsilon''_r$ elevado). Por eso:
   - **Follaje denso húmedo** (cafetales, milpa alta o árboles mojados tras un aguacero en Guatemala) atenúa drásticamente más en `2.4 GHz` (`~0.5 a 1.2 dB/m` de copa húmeda) que en `915 MHz`.
   - **Sombra de cuerpo humano (*Body Shadowing*):** Un ser humano adulto ($\sim 65\text{–}70\%$ agua salina) interpuesto directamente a menos de `1–2 m` frente a la antena de un nodo Semilla bloquea entre **`6 dB` y `15 dB`** en `2.4 GHz` [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

| Material / Obstáculo Común en Guatemala (`ITU-R P.2040-3` / Mediciones RF [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[23]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)) | Atenuación Típica @ `900 / 915 MHz` | Atenuación Típica @ `2.4 GHz` (`2437 MHz`) | Impacto Físico sobre la Potencia Lineal @ `2.4 GHz` |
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

¿Por qué podemos escuchar ligeramente a un nodo que acaba de doblar la esquina de un edificio de concreto aunque no exista línea de vista óptica (`NLOS`, *Non-Line-of-Sight*)? Por el **Principio de Huygens-Fresnel**: todo punto de un frente de onda que pasa rozando el borde superior de una colina, tapia o esquina de edificio actúa como fuente secundaria de ondas esféricas que "se doblan" hacia la zona de sombra geométrica [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

La severidad de la pérdida por difracción depende exclusivamente del **parámetro adimensional de difracción de Fresnel-Kirchhoff ($\nu$)**:

$$
\nu = h_{\text{obs}} \sqrt{\frac{2 (d_1 + d_2)}{\lambda \cdot d_1 \cdot d_2}}
$$

donde $h_{\text{obs}}$ $[\text{m}]$ es la altura que sobresale la cresta del obstáculo por encima de la línea recta que une ambas antenas ($h_{\text{obs}} > 0$ cuando tapa la vista directa), y $d_1, d_2$ $[\text{m}]$ son las distancias del obstáculo al transmisor y al receptor [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
- Si la cresta apenas **toca** la línea visual directa ($h_{\text{obs}} = 0 \implies \nu = 0$), aunque tus ojos todavía alcancen a ver la otra antena rasando el muro, **ya perdiste exactamente `6.0 dB` (¡el 75 % de la potencia!)** porque el muro amputó la mitad inferior del frente de onda de Huygens!
- Como $\lambda$ está en el denominador dentro de la raíz ($\nu \propto 1/\sqrt{\lambda}$), para un mismo muro o loma física ($h_{\text{obs}}$ fijo), **una onda de `2.4 GHz` ($\lambda = 12.3\text{ cm}$) sufre un parámetro $\nu$ que es $\sqrt{32.76 / 12.30} = 1.63$ veces mayor —y por tanto cae mucho más abruptamente en la sombra detrás de edificios o cerros— que una onda de `915 MHz` ($\lambda = 32.8\text{ cm}$)**. En `2.4 GHz`, doblar una esquina de concreto gruesa cuesta fácilmente `15 a 25 dB`: la solución limpia en Semilla es colocar un nodo repetidor justo en la esquina con visión hacia ambos pasillos.

---

### 1.3.4 Fenómeno 4 — Zonas de Fresnel y Cancelación por Reflexión en el Suelo (*Two-Ray Ground Reflection*, caída en $1/d^4$)

Este es **el error de campo número uno** cuando estudiantes prueban radios dejando las placas o cajas apoyadas en el suelo, sobre el pasto o sobre una acera a `10 cm` de altura.

La energía de radio **no viaja como un rayo láser infinitamente delgado** entre las dos antenas; viaja ocupando un volumen tridimensional con forma de balón de fútbol americano alargado (elipsoide de revolución cuyos focos son las dos antenas) llamado **Primera Zona de Fresnel** [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). A distancias $d_1$ del transmisor y $d_2$ del receptor (con distancia total $d = d_1 + d_2 \gg r_1$), el radio transversal $r_1$ $[\text{m}]$ de la **1.ª Zona de Fresnel** es:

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

**Regla de ingeniería del `60 %` de la 1.ª Zona de Fresnel [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):** Para que la propagación se comporte casi como espacio libre sin pérdidas destructivas adicionales, al menos el **`60 %` del radio $r_1$** ($0.60 \times 1.11\text{ m} = \mathbf{0.67\text{ m}}$ en `2.4 GHz`, y $0.60 \times 1.81\text{ m} = \mathbf{1.09\text{ m}}$ en `915 MHz`) alrededor de la línea recta entre antenas debe estar completamente despejado del suelo, techos, vehículos y maleza.

**¿Qué ocurre físicamente si dejas dos nodos Semilla en el suelo ($h_t = h_r = 0.10\text{ m}$)?**
Entra en acción el **Modelo de Dos Rayos con Reflexión Terrestre (*Two-Ray Ground Reflection Model*)** [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
1. A la antena receptora llegan dos ondas: el **rayo directo** (recorrido $d_{\text{dir}} = \sqrt{d^2 + (h_t - h_r)^2}$) y el **rayo reflejado en el suelo** (recorrido $d_{\text{ref}} = \sqrt{d^2 + (h_t + h_r)^2}$).
2. Para ángulos rasantes pequeños ($d \gg h_t, h_r$), el coeficiente de reflexión del suelo ($\Gamma$) tiende a **`-1`**, lo que significa que **el rebote en tierra invierte la fase de la onda exactamente $180^\circ$ ($\pi\text{ rad}$)**!
3. Como los nodos están pegados al suelo ($h_t = h_r = 0.10\text{ m}$), la diferencia de camino geométrico $\Delta d = d_{\text{ref}} - d_{\text{dir}} \approx \frac{2 h_t h_r}{d}$ es milimétrica ($\Delta d \ll \lambda/2$), por lo que el rayo reflejado (invertido $180^\circ$) llega casi al mismo instante que el rayo directo y **lo cancela destructivamente**. Al desarrollar en serie de Taylor para $d > d_c = \frac{4 h_t h_r}{\lambda}$ (distancia crítica de cruce), la potencia recibida deja de caer con $1/d^2$ y **colapsa con la cuarta potencia de la distancia ($1/d^4$, es decir, `-40 dB` por década!)**, haciéndose independiente de $\lambda$ y proporcional al cuadrado de las alturas [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
P_r \approx P_t \cdot G_t \cdot G_r \cdot \frac{(h_t \cdot h_r)^2}{d^4} \qquad \Longrightarrow \qquad P_{r\,[\text{dBm}]} \propto +20\log_{10}(h_t) + 20\log_{10}(h_r) - 40\log_{10}(d)
$$

> **Impacto práctico inmediato y gratuito:** Mira el numerador $(h_t \cdot h_r)^2$ en régimen de dos rayos: si levantas ambos nodos de una caja en el piso ($h = 0.20\text{ m}$) y los fijas en un poste o pared alta a la altura de la vista ($h = 1.60\text{ m}$, un factor $\times 8$ en altura, donde para $d = 40\text{ m}$ ahora $d_c = \frac{4(1.6)(1.6)}{0.123} = \mathbf{83.2\text{ m}} > 40\text{ m}$, sacándolos por completo de la zona de colapso $1/d^4$ y despejando más del $100\%$ de $r_1 = 1.11\text{ m}$!), **recuperas entre `+10 dB` y `+18 dB` de señal real en el receptor sin gastar un solo miliamperio extra de batería**.

---

### 1.3.5 Fenómeno 5 — Desvanecimiento por Multitrayecto (*Multipath Fading*: Rayleigh vs. Rician) y la Regla de $\lambda/2 = 6.15\text{ cm}$

Dentro de un edificio universitario, bodega o vivienda, la señal del `ESP32-S3` no llega por uno ni por dos caminos: rebota simultáneamente en paredes de block, pizarrones metálicos, marcos de aluminio, piso y techo, llegando a la antena receptora como la suma fasorial de $N$ copias con distintas amplitudes $a_k$ y fases $\phi_k = -2\pi d_k / \lambda$ [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
E_{\text{total}} = \sum_{k=1}^{N} a_k \, e^{j\phi_k}
$$

- **Canal Rician (*con componente dominante `LOS`*):** Cuando existe vista directa clara entre ambos nodos más varios ecos secundarios débiles, la envolvente estadística sigue una **distribución de Rice** (caracterizada por el factor $K = P_{\text{LOS}} / P_{\text{ecos}}$): la señal es muy estable (bajo `jitterDb` en nuestro Modo Instalación).
- **Canal Rayleigh (*sin vista directa `NLOS`*):** Cuando hay paredes tapando el camino directo ($K \to 0$) y solo llegan ecos rebotados de magnitud parecida, la envolvente sigue una **distribución de Rayleigh** [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). En el espacio tridimensional del cuarto se forma un patrón estacionario de crestas constructivas y **"pozos ciegos" de interferencia destructiva (*deep nulls*)** donde dos ecos principales llegan desfasados $180^\circ$ (diferencia de recorrido de media longitud de onda), hundiendo la señal entre **`-15 dB` y `-25 dB`**.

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

*(Nota de coexistencia `BLE` [[26]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): Los tres canales primarios de anuncio de Bluetooth Low Energy —Canales 37, 38 y 39— fueron colocados estratégicamente por el Bluetooth SIG en **`2402 MHz`**, **`2426 MHz`** y **`2480 MHz`**, justo en los huecos guarda entre los canales Wi-Fi `1`, `6` y `11` para que `BLE` y `ESP-NOW` coexistan con mínima interferencia mutua!).*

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
   Verifica que todos los nodos estén montados en la **misma orientación** (por ejemplo, todos verticales con la antena del `ESP32-S3-WROOM-1` apuntando hacia arriba y asomando fuera del borde del PCB base) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). Abre la caja y comprueba que ni la batería `18650/LiPo`, ni el módulo `IP5310`, ni los cables Dupont `I²C` hayan quedado doblados encima de la pista en zig-zag de la antena del `ESP32-S3`, y que la caja sea de plástico (`ABS`, `PLA`, policarbonato), nunca metálica.
4. **Insertar un Nodo Repetidor en esquinas o vanos de ventana (Arquitectura Multi-Salto `TTL = 4`):**
   No intentes atravesar en diagonal tres muros de concreto armado (`3 × 15 dB = 45 dB` perdidos). Aprovecha que cada `ESP32-S3` de Semilla tiene `POL_RELAY` activo por defecto: coloca un nodo intermedio frente a una ventana o en el vértice en `"L"` del pasillo. Dos saltos limpios de `-62 dBm` tardan apenas `~25 ms` extra y entregan `PDR > 98 %`.
5. **Auditoría espectral y cambio al canal ortogonal más limpio (`Canal 1`, `6` u `11`):**
   Si el `RSSI` es fuerte (`-65 dBm`) pero el `PDR` cae al `60 %` y hay muchas retransmisiones (`g_stats.retries` sube), el problema **no es falta de señal sino interferencia co-canal** (por ejemplo, un Access Point universitario transmitiendo video pesado exactamente en el Canal 6). Escanea el espectro Wi-Fi con el celular y, si el Canal 1 (`2412 MHz`) o el Canal 11 (`2462 MHz`) están vacíos, cambia `MESH_WIFI_CHANNEL` en `config.h` para toda la malla.
6. **Migrar nodos exteriores críticos a `ESP32-S3-WROOM-1U` con antena externa de `50 Ω` (`+5 a +12 dB`):**
   Espressif fabrica dos versiones pin-a-pin idénticas del módulo `N16R8` [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): `WROOM-1` (antena PCB integrada `~2 dBi`) y **`WROOM-1U`** (sin antena PCB, con conector coaxial miniatura `U.FL / IPEX` de `50 Ω`). En nodos montados en postes exteriores o dentro de gabinetes estancos `IP65`, usar el `WROOM-1U` con un pigtail corto (`< 15 cm`) hacia una antena externa omnidireccional de `5–6 dBi` (o una antena directiva patch/Yagi de `9–12 dBi` apuntando de un edificio a otro) multiplica por `2×` a `4×` el alcance en campo abierto.
7. **Mantener anclada la capa física en `802.11b DSSS 1 Mbps` (`WIFI_PHY_RATE_1M_L`):**
   Nunca elimines el bloque `esp_now_set_peer_rate_config()` en `transport_espnow.cpp` (líneas 107–113): frente a la tasa por defecto de `OFDM` o `CCK 11 Mbps`, mantenerse en `1 Mbps` con preámbulo largo aporta entre `+10 dB` y `+16 dB` adicionales de sensibilidad en el receptor (`-98 dBm`) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).
8. **Salto troncal heterogéneo con `LoRa Semtech SX1276` a `915 MHz` (`+50.5 dB` adicionales de Link Budget):**
   Cuando haya que cruzar `1 km` a `5 km` de valle agrícola o bosque húmedo entre dos comunidades donde no hay dónde alimentar repetidores `2.4 GHz` cada `80–150 m`, se suelda el módulo `SX1276` (`915 MHz`) en el puerto `FSPI` ya reservado en nuestra placa (`NSS=10, MOSI=11, SCK=12, MISO=13, RST=14, DIO0=9`): su presupuesto de enlace sube de `117.5 dB` a **`168.0 dB`** [[14]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), uniendo dos islas completas de malla `ESP-NOW`.

---

## 1.4 Modulación `802.11b DSSS 1 Mbps` (Secuencia Barker de 11 Chips) y Estimación Matemática de Distancia en Metros

### 1.4.1 ¿Por qué `OFDM 64-QAM` se corta de golpe mientras `DBPSK + Barker 11-Chip DSSS` alcanza `-98 dBm`?

Una onda sinusoidal pura $\cos(2\pi f_c t)$ no transporta información: para enviar bits debemos **modular** su amplitud, frecuencia o fase. En Wi-Fi moderno (`802.11g/n`), las tasas altas (`54–150 Mbps`) usan **`OFDM` con constelación `64-QAM`**, empaquetando $6\text{ bits}$ en cada símbolo mediante 64 puntos diminutos de amplitud y fase. Para distinguir un punto de su vecino sin equivocarse, el receptor exige una relación señal a ruido alta ($\text{SNR} \ge 25\text{ dB}$, es decir, `RSSI >= -70 dBm`).

En **Semilla**, nuestros paquetes completos pesan a lo sumo `222 bytes` (`1776 bits`). No necesitamos `150 Mbps` para enviar `222 bytes`: necesitamos **robustez extrema tras muros de concreto**. Por eso, en `Semilla_v2_ESPNOW/transport_espnow.cpp` (líneas 106–113) forzamos explícitamente al hardware de banda base del `ESP32-S3` a usar la cláusula 15/16 del estándar **`IEEE Std 802.11-2020`** (`WIFI_PHY_MODE_11B`, `WIFI_PHY_RATE_1M_L`) [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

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

¿Cómo funciona físicamente **`1 Mbps DSSS` (*Direct-Sequence Spread Spectrum*)**? Combina dos escudos matemáticos [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
1. **Modulación Diferencial Binaria de Fase (`DBPSK`, *Differential Binary Phase-Shift Keying*):** Solo existen **dos estados de fase** separados por el máximo ángulo geométrico posible ($180^\circ$): mantener la fase respecto al símbolo anterior codifica un bit, e invertirla $180^\circ$ codifica el opuesto. Al ser *diferencial*, el receptor ni siquiera necesita mantener un lazo de fase absoluto inmune a derivas rápidas por multitrayecto.
2. **Ensanchamiento por Secuencia de Barker de 11 Chips ($11\text{ Mchips/s}$):** Cada bit individual de datos a $R_b = 1\text{ Mbps}$ ($T_b = 1\text{ }\mu\text{s}$) **no** se transmite como un único pulso, sino multiplicado (`XOR`) por el **código de Barker de longitud $N = 11$** especificado en `IEEE 802.11` [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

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

   Ahora cierra perfectamente el rompecabezas físico de la Sección 1.3.6: aunque el piso de ruido en los `20 MHz` del canal es de `-95.0 dBm`, al entrar una señal de **`-98.0 dBm`** ($3\text{ dB}$ enterrada bajo el ruido de banda ancha) el correlador Barker de 11 chips le suma $+10.41\text{ dB}$ de ganancia de procesamiento, emergiendo a la salida del integrador con una relación energía de bit a ruido $E_b / N_0 \approx -3.0 + 10.41 \approx \mathbf{+7.4\text{ dB}}$ (más el colapso de ancho de banda efectivo a $1\text{ MHz}$, superando los $\sim 10\text{ dB}$ requeridos por `DBPSK` para tasa de error de trama $< 8\%$) [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

---

### 1.4.2 Modelo *Log-Distance Path Loss* con *Shadowing* Gaussiano y Disección de `estMeters()` en `app.js`

En entornos terrestres reales con suelo, muebles y paredes, la pérdida media de trayecto a distancia $d \ge d_0$ se modela mediante la ley empírica-física **Log-Distance Path Loss con *Log-Normal Shadowing*** de Rappaport [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

$$
\text{PL}(d)_{[\text{dB}]} = \text{PL}(d_0)_{[\text{dB}]} + 10 \cdot n \cdot \log_{10}\left(\frac{d}{d_0}\right) + X_\sigma
$$

donde:
- $d_0 = 1\text{ m}$ es la distancia cercana de referencia en campo lejano.
- $P_{1\text{m}} = P_{\text{TX}} + G_{\text{TX}} + G_{\text{RX}} - \text{PL}(1\text{ m})$ es el `RSSI` promedio medido a **1 metro** libre. Veamos cuánto predice la física para dos `ESP32-S3-WROOM-1` ($P_{\text{TX}} = +19.5\text{ dBm}$, $G_t \approx G_r \approx +0.5\text{ a }+2.0\text{ dBi}$ promedio azimutal, $\text{FSPL}(1\text{ m}, 2437\text{ MHz}) = 0 + 67.74 - 27.55 = 40.19\text{ dB}$, más $\sim 1.5\text{ dB}$ de pérdidas de acople PCB/caja): $+19.5 + 1.0 + 1.0 - 40.2 - 1.3 = \mathbf{-40.0\text{ dBm}}$! Exactamente la constante `tx1m = -40` calibrada experimentalmente en `Semilla_App/www/app.js` (línea 531).
- $n$ es el **exponente de pérdida de trayecto** (*Path Loss Exponent*) [[6]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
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

## 1.5 Anatomía Completa de un Paquete en el Aire: Desde el Preámbulo Físico `802.11` hasta los Bytes de Semilla

Cuando `meshTick()` llama a `transportBroadcast(wire, totalLen)` (`mesh_net.cpp`, línea 1280), nuestros bytes no flotan desnudos en el éter: son encapsulados como una **muñeca rusa de cuatro niveles** por `crypto_mesh.cpp`, el driver `ESP-NOW` de Espressif [[3]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) y el módem de silicio `IEEE 802.11b` del `ESP32-S3` [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas).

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

Cada uno de los 10 tipos definidos en `enum PktType` (`packet.h`, líneas 20–31) cumple una responsabilidad específica y cabe holgadamente debajo del límite duro de **`250 bytes`** de `ESP-NOW` [[3]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):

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

Por ello, el hardware MAC del `ESP32-S3` ejecuta automáticamente la función de coordinación distribuida **`DCF / CSMA/CA` (*Carrier Sense Multiple Access with Collision Avoidance*)** de `IEEE 802.11` [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
1. **`CCA` (*Clear Channel Assessment*) + `DIFS` (*Distributed Inter-Frame Space*, $50\text{ }\mu\text{s}$ en `802.11b`):** Antes de transmitir, el receptor escucha el Canal 6. Si detecta energía RF o preámbulos `802.11` en curso, congela su transmisor. Solo cuando el aire permanece en silencio continuo durante `DIFS` pasa al siguiente paso.
2. **Conteo regresivo aleatorio (*Random Backoff*):** Si el canal estaba ocupado, el hardware sortea un entero uniforme $k \in [0, CW_{\text{mín}}]$ (con $CW_{\text{mín}} = 31$ ranuras de $20\text{ }\mu\text{s}$ en `802.11b`) y espera $k \times 20\text{ }\mu\text{s}$ escuchando entre cada ranura para que dos nodos que esperaban el final del mismo paquete no disparen juntos.

Sin embargo, `CSMA/CA` de Capa 2 tiene **dos limitaciones estructurales críticas** que justifican toda la ingeniería de Capa 3 que programamos en `mesh_net.cpp`:

1. **El Problema del Nodo Oculto (*Hidden Node Problem*):**
   Imagina `Nodo A` $\longleftrightarrow$ `Nodo B` $\longleftrightarrow$ `Nodo C`, donde `A` y `C` están separados por $60\text{ m}$ y muros gruesos: `A` escucha a `B` y `C` escucha a `B`, pero **`A` NO alcanza a escuchar a `C`**. Cuando `A` transmite hacia `B`, `C` ejecuta `CCA`, cree falsamente que el aire está libre, transmite al mismo tiempo y **destruye el paquete en la antena de `B`**! *(En tramas broadcast además no existe apretón `RTS/CTS` previo).*
2. **En `IEEE 802.11`, las tramas *Broadcast* (`RA = FF:FF:FF:FF:FF:FF`) PROHÍBEN el `ACK` automático de Capa 2 [[5]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):**
   ¿Por qué? Porque si frente al emisor hubiera 10 vecinos escuchando el *broadcast* y el estándar `802.11` los obligara a responder un `ACK` de hardware `10 µs` (`SIFS`) después, los 10 `ACK` chocarían simultáneamente en el aire garantizando una colisión del $100\%$!
   > **Atención crucial sobre `onEspNowSent(status)` (`transport_espnow.cpp`, líneas 42–53):** Cuando transmitimos a `BROADCAST_MAC` (`FF:FF:FF:FF:FF:FF`), `status == ESP_NOW_SEND_SUCCESS` confirma que **el módem local logró ganar acceso `CSMA/CA` y radiar limpia la trama al aire** (sin desbordamiento de buffers MAC ni bloqueo local), pero **NO garantiza que un nodo a 3 saltos de distancia la haya recibido libre de colisión de nodo oculto**. **Esa es la razón física exacta por la que `Semilla v3.3` construye su propio motor `QoS` en Capa 3 con *Passive ACK*, `PKT_ACK` explícito multi-salto y reintentos temporizados (`g_pending[]`)!**

---

## 1.6 Cómo Funciona Exactamente una Red de Malla SIN Nodo Maestro (*Masterless Peer-to-Peer Mesh*)

### 1.6.1 Comparación Arquitectónica: Árbol Jerárquico con Maestro Único (`RF24Mesh`) vs. Autómata Distribuido Simétrico (`Semilla v3.3`)

Para comprender por qué **Semilla** migró definitivamente del prototipo inicial de CONESCAPAN (basado en radios `nRF24L01+` con la pila `RF24Mesh` [[1]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[2]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)) hacia una arquitectura **100 % sin maestro sobre `ESP-NOW`**, comparemos ambas topologías desde la teoría de sistemas distribuidos:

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

| Dimensión Arquitectónica | `nRF24L01+` con `RF24Mesh` [[1]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[2]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) | `ESP32-S3` con `Semilla Mesh v3.3` (`ESP-NOW`) [[3]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[8]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas) |
|---|---|---|
| **Dependencia de un nodo central** | **Crítica (`Single Point of Failure`):** Exige un `Master (Node 0)` encendido siempre que actúa como servidor `DHCP` repartiendo direcciones octales de árbol (`RF24Network`). | **Cero (*Masterless*):** Todos los nodos son pares simétricos (`Peer-to-Peer`) con idéntico firmware compilado. Ningún nodo manda sobre el enrutamiento de los demás. |
| **Tiempo de arranque / reconexión** | Segundos de barrido de canales y solicitud `MESH_ADDR_REQUEST` hacia el `Node 0` antes de poder transmitir datos. | **`0 ms` de asociación:** Apenas `meshBegin()` inicializa el radio, el primer paquete es aceptado por cualquier vecino en alcance. |
| **Tamaño máximo de trama física** | **`32 bytes`** [[1]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): obliga a fragmentar un simple chat de 140 letras en 6–8 paquetes; perder 1 fragmento destruye todo el mensaje. | **`250 bytes`** [[3]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): un `PKT_CHAT` completo cifrado con `AES-256-GCM` (`222 B`) viaja atómicamente en **una sola trama de `2.31 ms`**. |
| **Topología frente a caída de un repetidor** | Árbol rígido padre-hijo: si cae el nodo padre `01`, sus hijos `011` y `021` quedan huérfanos hasta expirar timeouts y renegociar con `Node 0`. | Malla redundante por difusión controlada (*Managed Flooding*): si existen dos caminos físicos (`A-B-D` y `A-C-D`) y `B` muere, el paquete ya está fluyendo simultáneamente por `C` sin renegociar nada! |
| **Cifrado autenticado en hardware** | Sin cifrado en chip (texto plano en el aire salvo software lento). | Acelerador en silicio **`AES-256-GCM` + `TRNG`** (`crypto_mesh.cpp`), autenticando cabecera inmutable y cifrando carga en microsegundos [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[9]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). |
| **Acceso de usuario desde teléfono** | Requiere conectar por cable USB o construir hardware traductor aparte. | **Cada nodo es a la vez repetidor y punto de acceso** (`BLE GATT` + `SoftAP HTTP`) directo para cualquier teléfono Android o iPhone. |

---

### 1.6.2 Las 6 Preguntas Fundamentales que Resuelve nuestra Red Sin Maestro

Para un ingeniero que diseña protocolos distribuidos, afirmar *"no hay maestro"* obliga a responder matemáticamente seis preguntas difíciles. A continuación las resolvemos con las estructuras exactas de `mesh_net.cpp` y trazas sobre una red de **4 nodos (`A, B, C, D`)**.

---

#### Pregunta 1 — *¿Quién reparte los números de nodo (`1..250`) si no existe servidor DHCP ni jefe?*

En `config.h` (línea 11) definimos `#define NODE_ID 0` para grabar **exactamente el mismo binario compilado** en 10 o 15 placas `ESP32-S3` recién salidas de su bolsa antiestática. Al arrancar, `meshInitIdentity()` (`mesh_net.cpp`, líneas 996–1014) ejecuta una jerarquía determinista de dos niveles:

1. **Autodireccionamiento Zero-Config desde la `MAC` de fábrica (`eFuse`):**
   Cada `ESP32-S3` trae quemada de fábrica en sus fusibles `BLK0/BLK1` una dirección `MAC` IEEE única de 48 bits (`g_myMac[0..5]`), donde los primeros 3 bytes son el `OUI` de Espressif y los últimos 3 bytes (`g_myMac[3..5]`) identifican secuencialmente al chip individual [[4]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), [[7]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas). El firmware calcula:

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

En 2002, Tseng, Ni, Chen y Sheu publicaron su artículo clásico *"The Broadcast Storm Problem in a Mobile Ad Hoc Network"* [[8]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas), demostrando que la inundación ingenua (*blind flooding*) colapsa cualquier red inalámbrica por tres causas: **retransmisiones redundantes infinitas**, **contención simultánea** (todos los vecinos oyen el paquete en el mismo microsegundo e intentan reenviarlo a la vez) y **colisiones severas** (sin `RTS/CTS` ni `ACK` de Capa 2 en broadcast).

`Semilla v3.3` neutraliza los tres problemas simultáneamente mediante **tres mecanismos matemáticos en `mesh_net.cpp`**:

1. **Filtro de Deduplicación `g_dedup[128]` con Tupla de 5 Bytes `(originId, bootId, seq)` (`líneas 227–243`):**
   Todo paquete creado localmente o aceptado por primera vez se inscribe en el caché circular `g_dedup[128]`. Si `Nodo A` recibe de vuelta su propio eco o si `Nodo C` escucha el mismo paquete por dos rutas distintas (`via B1` y `via B2`), `dedupCheckAndAdd(originId, bootId, seq)` devuelve `true`, incrementa `g_stats.dupDropped++` y **corta en seco cualquier retransmisión duplicada**. Además, incluir `bootId` (`16 bits` de `esp_random()` sorteados en cada encendido) garantiza que si a un nodo se le cambia la batería y su contador `seq` reinicia en `1`, sus vecinos no confundan sus paquetes nuevos con los del encendido anterior.
2. **Acotamiento estricto de diámetro por `TTL` (`MESH_MAX_TTL = 4`):**
   En `scheduleForward()` (`líneas 367–393`), cada repetidor decrementa `f.hdr.ttl--` e incrementa `f.hdr.hops++`. Ningún paquete puede vivir más de `4 saltos` en la red.
3. **Relay Jitter Inversamente Proporcional al `RSSI` (Prioridad al Vecino Más Lejano según Tseng et al. [[8]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas)):**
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
   - Al darle la ventaja temporal de **`15..38 ms`** al vecino de borde lejano (`rxRssi < -75 dBm`), logramos **dos beneficios óptimos** demostrados por Tseng et al. [[8]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas):
     1. **Desincronización anti-colisión:** Dos vecinos (`B1` cerca y `B2` lejos) caen en ventanas de tiempo disjuntas (`[15, 38] ms` vs. `[38, 78] ms`), eliminando colisiones de nodo oculto al retransmitir.
     2. **Máximo avance geográfico por salto (*Greedy Spatial Progress*):** El paquete salta lo más lejos posible en el menor tiempo (`~25 ms` por salto), llegando al destino `D` antes de que los repetidores cercanos redundantes siquiera despierten su temporizador!

---

#### Pregunta 4 — *¿Cómo funciona un mensaje dirigido a 1 solo nodo (Unicast lógico como `PKT_ACK` o `PKT_ADMIN_CMD`) o un `DM` privado sobre un medio físico Broadcast?*

Como en una malla sin maestro no existen tablas rígidas de MAC siguiente salto, **en Capa 2 todas las tramas viajan a `FF:FF:FF:FF:FF:FF`**, pero Semilla implementa direccionamiento selectivo y privacidad en **tres anillos concéntricos**:

1. **Anillo Criptográfico de Red (`cryptoMeshOpen` — `AES-256-GCM`):** Cualquier dispositivo intruso (por ejemplo, una laptop con Wireshark en modo monitor en el Canal 6) captura los bytes en el aire, pero desconoce la llave de 256 bits derivada con `SHA-256(MESH_NET_PSK)` [[10]](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md#referencias-bibliograficas): para él, el payload es ruido pseudoaleatorio indistinguible y no puede inyectar ni alterar un solo bit de `aad[11]` sin fallar la verificación del `authTag` de 64 bits (`g_stats.authFailed++`).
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

---

[&larr; Volver al Índice del Libro](./README.md) · [Siguiente: Capítulo 2 (Criptografía, Memorias y BLE) &rarr;](./Capitulo_02_Criptografia_Seguridad_y_BLE.md)
