# Libro Técnico de Ingeniería — Proyecto Semilla (Fase I · v3.3)

**De los Fundamentos Físicos y Electrónicos a la Implementación Completa del Firmware y Hardware Modular**  
**Universidad Rafael Landívar (URL), Guatemala — Ingeniería Electrónica (Evolución Post-CONESCAPAN 2026)**

---

## Propósito de este Libro

Este documento está escrito con doble rigor:
1. **Como libro de texto formativo para Ingeniería Electrónica (desde 2.º año hasta nivel de Tesis):** ningún concepto se da por sentado. Cada bloque explica primero **qué fenómeno físico o electrónico ocurre** (ondas electromagnéticas, decibelios, inductores en conmutación, impedancia de capacitores, drenador abierto, MOSFETs, conversión analógica-digital, criptografía y sistemas operativos en tiempo real) con ecuaciones deducidas y ejemplos numéricos paso a paso.
2. **Como memoria de diseño 100 % fiel al sistema construido (`Semilla v3.3` — Fase I):** cada explicación aterriza directamente en los componentes reales adquiridos y en los archivos exactos `.h`, `.cpp` y `.js` del repositorio, dándote criterio propio para diagnosticar, modificar, quitar lo innecesario o ampliar la arquitectura en fases futuras.

---

## Estructura del Libro (Navegación por Capítulos)

| Capítulo | Título y Alcance Formativo | Lectura Directa |
|---|---|---|
| **Capítulo 1** | **Física de Radiofrecuencia, Ondas, Decibelios (`dBm`) y Teoría Profunda de la Malla `ESP-NOW`**<br>Ondas a `2.4 GHz` vs `915 MHz`, qué son los `dB` y `dBm`, ruido térmico, modulación `DSSS 1 Mbps`, ecuación de distancia en metros, por qué fallaba `nRF24L01+`, direccionamiento sin nodo maestro (`MAC`, `bootId`, `seq`), prevención de tormentas de difusión y colas de Calidad de Servicio (`QoS`). | [**Abrir Capítulo 1 &rarr;**](./Capitulo_01_Fundamentos_RF_y_Red_ESPNOW.md) |
| **Capítulo 2** | **Criptografía Aplicada (`AES-256-GCM`), Sistemas de Memoria (`Flash`, `NVS`, `FAT32`) y `Bluetooth BLE`**<br>De la compuerta `XOR` al cifrado autenticado `AES-256-GCM`, funciones *Hash* (`SHA-256`, `FNV-1a`), generador físico de números aleatorios (`TRNG`), `AAD` inmutable multi-salto, seguridad física por `eFuses`, diferencias físicas entre `SRAM`/`NOR Flash`/`PSRAM`/`MicroSD NAND`, *Store-and-Forward*, y coexistencia temporal de 1 sola antena para `Wi-Fi` + `ESP-NOW` + `BLE GATT`. | [**Abrir Capítulo 2 &rarr;**](./Capitulo_02_Criptografia_Seguridad_y_BLE.md) |
| **Capítulo 3** | **Disección Completa del Software: `FreeRTOS`, Punteros, Máscaras de Bits y Recorrido Archivo por Archivo**<br>Cómo funciona un sistema operativo en tiempo real (`FreeRTOS`) en los 2 núcleos del `ESP32-S3`, tareas, colas (`Queue`), semáforos (`Mutex`), estructuras empaquetadas en RAM, recorrido guiado por los **15 archivos del firmware C++** y la **App Web/Android** (`GZIP` en `PROGMEM`), y guía práctica de cómo modificar o agregar funciones sin romper la red. | [**Abrir Capítulo 3 &rarr;**](./Capitulo_03_Diseccion_Completa_del_Codigo.md) |
| **Capítulo 4** | **Electrónica Profunda: Potencia (`Boost` vs `LDO`), Física del MOSFET `BSS138`, Bus `I²C`, `ADC` y `LoRa`**<br>Química `Li-Po 1S` y protección `BMS`, ley de Faraday $V=L\frac{di}{dt}$ en el elevador síncrono `IP5310` (`500 kHz`) con *Power-Path*, filtrado lineal `AMS1117-3.3`, por qué se combinan capacitores de `100 µF` + `100 nF` ($X_C$ y `ESR`), salidas *Open-Drain* vs *Push-Pull*, constante $\tau = RC$ en `I²C`, análisis de voltajes del `BSS138`, matriz CMOS del `TCA9548A`, `ADC SAR` de 10 bits del `Arduino Nano 5 V` y física de antena/ondas estacionarias (`VSWR`) en el `SX1276 915 MHz`. | [**Abrir Capítulo 4 &rarr;**](./Capitulo_04_Electronica_Potencia_RF_e_I2C.md) |
| **Capítulo 5** | **Diagramas de Flujo, Esquemáticos bajo Norma `IEEE Std 315`, Guía de Montaje y Bibliografía Verificable**<br>Cómo leer planos bajo `IEEE Std 315 / ANSI Y32.2`, los 5 diagramas de flujo completos de software/hardware, las **4 hojas esquemáticas vectoriales SVG**, tablas maestras de conexión pin-a-pin, lista de materiales (`BOM`), protocolo de puesta en marcha con multímetro, diagnóstico de fallas y las **20 referencias técnicas primarias verificadas en formato IEEE**. | [**Abrir Capítulo 5 &rarr;**](./Capitulo_05_Esquematicos_IEEE_Montaje_y_Bibliografia.md) |

---

## Ruta de Estudio Recomendada (Para 2.º Año de Ingeniería Electrónica)

1. **Primera lectura (Intuición Física y Electrónica):** Lee el **Capítulo 1 (Secciones 1.1–1.4)** y el **Capítulo 4 completo**. Con tus bases de Física, Electromagnetismo y Circuitos Eléctricos entenderás por qué cada resistor, capacitor, inductor, MOSFET, regulador y antena tiene exactamente el valor elegido.
2. **Segunda lectura (Arquitectura Digital y Seguridad):** Lee el **Capítulo 1 (Secciones 1.5–1.8)** y el **Capítulo 2**. Verás cómo los bits se empaquetan en tramas de `250 bytes`, cómo viajan por varios saltos sin chocarse, cómo se cifran con `AES-256-GCM` y cómo conviven `ESP-NOW` y `Bluetooth` en la misma antena.
3. **Tercera lectura (Dominio Total del Código y Laboratorio):** Abre el **Capítulo 3** con `Semilla_v2_ESPNOW.ino` al lado en Arduino IDE para seguir cada archivo línea por línea, y usa el **Capítulo 5** en tu mesa de trabajo cuando lleguen los módulos para soldar y verificar con multímetro cada etapa siguiendo los planos `IEEE Std 315`.

---

## Acceso Rápido a las 4 Hojas Esquemáticas `IEEE Std 315`

- **Hoja 1 — Potencia, Carga y Regulación (`BT1 + IP5310 + AMS1117-3.3`):** [`esquematico_1_potencia_ieee.svg`](./diagramas_ieee/esquematico_1_potencia_ieee.svg)
- **Hoja 2 — Bus `I²C` Modular (`TCA9548A + BSS138 + Arduino Nano 5 V`):** [`esquematico_2_i2c_modular_ieee.svg`](./diagramas_ieee/esquematico_2_i2c_modular_ieee.svg)
- **Hoja 3 — Núcleo `ESP32-S3`, `SD_MMC 1-bit` y Radio `LoRa SX1276 915 MHz`:** [`esquematico_3_rf_lora_sd_ieee.svg`](./diagramas_ieee/esquematico_3_rf_lora_sd_ieee.svg)
- **Hoja 4 — Arquitectura Integrada del Nodo Semilla Completo:** [`esquematico_4_nodo_completo_ieee.svg`](./diagramas_ieee/esquematico_4_nodo_completo_ieee.svg)
