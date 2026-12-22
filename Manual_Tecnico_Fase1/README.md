# Libro Técnico de Ingeniería — Proyecto Semilla (Fase I · v3.3)

**De los Fundamentos Físicos, Electromagnéticos y Electrónicos a la Implementación Completa del Firmware y Hardware Modular**  
**Universidad Rafael Landívar (URL), Guatemala — Ingeniería Electrónica (Evolución Post-CONESCAPAN 2026)**

---

> [!IMPORTANT]
> ### 📖 Lectura Continua en un Solo Archivo (Recomendado en GitHub)
> Para leer **todo el libro de principio a fin sin cambiar de capítulo** (con índice interactivo completo, todas las deducciones físicas, diagramas, las 4 hojas esquemáticas `IEEE Std 315` y las 30 fuentes primarias en una sola página):  
> 👉 **[Abrir `LIBRO_COMPLETO_SEMILLA_FASE1.md` (Volumen Único Completo) &rarr;](./LIBRO_COMPLETO_SEMILLA_FASE1.md)**

---

## Propósito de este Libro

Este documento está escrito con doble rigor:
1. **Como libro de texto formativo para Ingeniería Electrónica (desde 2.º año hasta nivel de Tesis):** ningún concepto se da por sentado. Cada bloque desarrolla **(a) la intuición física**, **(b) la ley matemática deducida desde primeros principios** (`Friis`, `Shannon-Hartley`, `ITU-R P.2040-3`, zonas de `Fresnel`, reflexión de dos rayos, multitrayecto, `CSMA/CA`, `AES-256-GCM`, `FreeRTOS`, `TI SLVA372D`, `NXP UM10204`, `Microchip AVR121`, `Semtech AN1200.22`), **(c) ejemplos numéricos resueltos paso a paso** y **(d) guías reales de diagnóstico en campo y laboratorio** (*por qué se cae un enlace o se bloquea un bus y cómo resolverlo*).
2. **Como memoria de diseño 100 % fiel al sistema auditado (`Semilla v3.3` — Fase I):** cada explicación aterriza en los componentes reales adquiridos y en los archivos exactos de [`Semilla_v2_ESPNOW/`](../Semilla_v2_ESPNOW/), [`Semilla_Sensor_Nano/`](../Semilla_Sensor_Nano/) y [`Semilla_App/`](../Semilla_App/).

---

## Navegación Individual por Capítulos

| Archivo | Título y Alcance Formativo | Lectura |
|---|---|---|
| **Volumen Único** | **Libro Completo Unificado (Capítulos 1 al 5 + Esquemáticos IEEE + 30 Fuentes)**<br>Lectura continua con índice interactivo sin cambiar de página en GitHub. | [**Abrir Libro Completo &rarr;**](./LIBRO_COMPLETO_SEMILLA_FASE1.md) |
| **Capítulo 1** | **Física Electromagnética, Selección de Frecuencia, Decibelios, Atenuación, Caída/Mejora de Enlaces, Paquetes y Malla Sin Maestro (`ESP-NOW`)**<br>Espectro `ISM` en Guatemala (`47 CFR § 15.247`), `Shannon-Hartley`, `dB`/`dBm`/`dBi`/`EIRP`, ecuación de `Friis`, absorción `ITU-R P.2040-3`, difracción, zonas de `Fresnel`, modelo de 2 rayos en suelo, multitrayecto ($\lambda/2 = 6.15\text{ cm}$), manual de 8 acciones para rescatar enlaces caídos, trama `802.11` byte a byte, `CSMA/CA` y operación distribuida sin `Master`. | [**Abrir Capítulo 1 &rarr;**](./Capitulo_01_Fundamentos_RF_y_Red_ESPNOW.md) |
| **Capítulo 2** | **Criptografía Aplicada (`AES-256-GCM`), Física de Memorias (`SRAM`, `PSRAM`, `NOR/NAND Flash`) y Radiofísica `Bluetooth BLE 5.3`**<br>Modelo de 6 amenazas, `Two-Time Pad`, trazas de `FNV-1a` y `SHA-256`, rondas `AES-256` en $GF(2^8)$ + `GHASH` en $GF(2^{128})$, `TRNG` térmico, `AAD` multi-salto, `eFuses`, túnel Fowler-Nordheim, *wear-leveling*, canales `BLE` `37/38/39` entre canales Wi-Fi `1/6/11` y coexistencia `TDM`. | [**Abrir Capítulo 2 &rarr;**](./Capitulo_02_Criptografia_Seguridad_y_BLE.md) |
| **Capítulo 3** | **Disección Completa del Software: Arquitectura de Memoria, `FreeRTOS` Dual-Core, `Semilla_v2_ESPNOW`, `Semilla_Sensor_Nano` y App**<br>Mapa `IRAM`/`DRAM`/`PROGMEM` vs arquitectura Harvard AVR (`F()`), `volatile`, planificador apropiativo `1 kHz`, los 4 Mutexes (`muxNet`, `muxFS`, `g_i2cMux`, `muxChat`), recorrido por los 14 módulos del `ESP32-S3`, disección completa del esclavo `Arduino Nano 5 V` (`ATmega328P`), compresión `GZIP` Zero-RAM y 5 recetas de expansión. | [**Abrir Capítulo 3 &rarr;**](./Capitulo_03_Diseccion_Completa_del_Codigo.md) |
| **Capítulo 4** | **Electrónica Profunda: Batería `Li-Po` + `BMS`, Potencia Conmutada `Boost` (`IP5310`), `LDO` (`AMS1117`), Física `I²C`, `BSS138`, `ADC Oversampling` y `LoRa SX1276`**<br>Modelo Thévenin y *voltage sag*, `DW01A + FS8205A`, dimensionamiento completo `CCM` (`TI SLVA372D`), *Power-Path*, `PSRR` e impedancia `RLC` (`100 µF` + `100 nF`, $f_{\text{SRF}}$), formas de onda `I²C`, *clock stretching* y destrabe con 9 pulsos `SCL` (`NXP UM10204`), `BSS138`, `TCA9548A`, *oversampling* $4^n$ (`AVR121`), `Time-on-Air` `LoRa` (`AN1200.22`) y `VSWR` a `50 Ω`. | [**Abrir Capítulo 4 &rarr;**](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md) |
| **Capítulo 5** | **Curso de Simbología `IEEE Std 315`, Diagramas de Flujo, 4 Hojas Esquemáticas, Montaje por Etapas y 30 Referencias Verificadas**<br>Lectura de planos `IEEE Std 315 / ANSI Y32.2`, 5 diagramas Mermaid, las 4 hojas vectoriales `.svg`, tablas maestras pin-a-pin (`ESP32-S3` y `Arduino Nano`), `BOM`, protocolo de laboratorio con multímetro, prueba *loopback* y las **30 fuentes técnicas primarias en formato IEEE**. | [**Abrir Capítulo 5 &rarr;**](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md) |

---

## Acceso Rápido a las 4 Hojas Esquemáticas `IEEE Std 315`

- **Hoja 1 — Potencia, Carga y Regulación (`BT1 + IP5310 + AMS1117-3.3`):** [`esquematico_1_potencia_ieee.svg`](./diagramas_ieee/esquematico_1_potencia_ieee.svg)
- **Hoja 2 — Bus `I²C` Modular (`TCA9548A + BSS138 + Arduino Nano 5 V`):** [`esquematico_2_i2c_modular_ieee.svg`](./diagramas_ieee/esquematico_2_i2c_modular_ieee.svg)
- **Hoja 3 — Núcleo `ESP32-S3`, `SD_MMC 1-bit` y Radio `LoRa SX1276 915 MHz`:** [`esquematico_3_rf_lora_sd_ieee.svg`](./diagramas_ieee/esquematico_3_rf_lora_sd_ieee.svg)
- **Hoja 4 — Arquitectura Integrada del Nodo Semilla Completo:** [`esquematico_4_nodo_completo_ieee.svg`](./diagramas_ieee/esquematico_4_nodo_completo_ieee.svg)
