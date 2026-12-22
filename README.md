# Semilla Mesh (Fase I · v3.3)

**Red Ciberfísica Descentralizada de Micro-Nodos Inteligentes (`ESP32-S3` · `ESP-NOW QoS` · `AES-256-GCM` · `Bluetooth BLE` · `MicroSD Hub` · `I²C Plug & Play`)**  
**Universidad Rafael Landívar (URL), Guatemala — Evolución Post-CONESCAPAN 2026**

---

## Estructura Limpia del Repositorio

| Carpeta / Archivo | Propósito |
|---|---|
| [`Semilla_v2_ESPNOW/`](./Semilla_v2_ESPNOW/) | **Firmware único `v3.3` para todas las placas `ESP32-S3 N16R8`** (malla sin maestro `ESP-NOW` con 3 colas `QoS`, cifrado `AES-256-GCM` + token `TRNG`, puente `Bluetooth BLE`, servidor de respaldo `MicroSD SD_MMC` integrado, escáner `I²C` `TCA9548A` + `Arduino Nano 5 V` activo y App Web `GZIP` embebida). |
| [`Semilla_Sensor_Nano/`](./Semilla_Sensor_Nano/) | **Firmware esclavo `I²C Semilla-Bus` (`0x20..0x27`) para `Arduino Nano / Pro Mini 5 V` (`ATmega328P`)**: 7 perfiles de sensores de `5 V` en 1 línea (humedad suelo, gas MQ, pH, UV, Hall/vibración, ultrasónico y prueba de banco), LED de actividad `I²C` y diagnóstico Serial `115200`. |
| [`Semilla_App/`](./Semilla_App/) | **Aplicación Móvil y Web Unificada** (`PWA Standalone` sin barras de Safari en iPhone, `Bluefy BLE` en iOS y `Semilla-App.apk` nativo con `SemillaBlePlugin` en Android). |
| [`Formatear_SD_ESP32S3/`](./Formatear_SD_ESP32S3/) | **Utilidad de formateo `FAT32`** directa desde la ranura `MicroSD` integrada del `ESP32-S3` (`SD_MMC 1-bit`: `CMD=38`, `CLK=39`, `D0=40`). |
| [`Manual_Tecnico_Fase1/`](./Manual_Tecnico_Fase1/) | **Libro Técnico de Ingeniería Completo ([`LIBRO_COMPLETO_SEMILLA_FASE1.md`](./Manual_Tecnico_Fase1/LIBRO_COMPLETO_SEMILLA_FASE1.md) en un solo archivo + 5 Capítulos + 4 Planos `IEEE Std 315`)** con toda la física RF, paquetes sin maestro, criptografía, código, electrónica, protocolo de montaje y 30 fuentes primarias verificadas. |
| [`Paper_Red_Micro_Nodos.md`](./Paper_Red_Micro_Nodos.md) | Artículo base presentado en CONESCAPAN 2026 (referencia histórica de partida). |

---

## Acceso Rápido a la App Móvil (`v3.3`)

| Web App / iPhone (`Bluefy BLE` o Guía Standalone) | Descarga Directa `Semilla-App.apk` (Android BLE Nativo) |
| :---: | :---: |
| ![QR Web](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://JaredR0.github.io/Semilla-Mesh/) | ![QR APK](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://github.com/JaredR0/Semilla-Mesh/releases/latest/download/Semilla-App.apk) |
| https://JaredR0.github.io/Semilla-Mesh/ | [Descargar `Semilla-App.apk`](https://github.com/JaredR0/Semilla-Mesh/releases/latest/download/Semilla-App.apk) |

---

## Carga del Firmware en Arduino IDE (`ESP32-S3 N16R8`)

1. Abre **`Semilla_v2_ESPNOW/Semilla_v2_ESPNOW.ino`** en Arduino IDE (paquete oficial **esp32 by Espressif** v3.x).
2. En **Herramientas**, configura:
   - **Board:** `ESP32S3 Dev Module`
   - **Flash Size:** `16MB (128Mb)`
   - **Partition Scheme:** `16M Flash (3MB APP/9.9MB FATFS)`
   - **PSRAM:** `OPI PSRAM`
   - **USB CDC On Boot:** `Enabled`
3. Sube **exactamente el mismo código** a todos tus nodos `ESP32-S3` (se autodireccionan por `MAC`, y en **1 solo nodo** inserta la tarjeta `MicroSD FAT32` para activar automáticamente el rol de **Servidor de Respaldo `SD Hub`**).
