# Semilla Mesh v3.0 — Bluetooth BLE + Servidor MicroSD 32 GB + Cuentas & DM

## Novedades de la versión 3.0

1. **Conexión directa por Bluetooth (BLE) sin soltar tu Wi-Fi:**
   - **Android (`Semilla-App.apk`)**: Plugin nativo `SemillaBlePlugin` con escaneo automático y conexión GATT directa al nodo (`Semilla-XXXX`) sin perder internet ni cambiar de red Wi-Fi.
   - **iPhone (BLE)**: Abre https://jaredr0.github.io/Semilla-Mesh/ en el navegador gratuito **Bluefy** (App Store) para conectarte por Bluetooth BLE.
   - **iPhone / Android (100% sin internet, respaldo Wi-Fi SoftAP)**: Conéctate al Wi-Fi `Semilla-<ID>` (contraseña `landivar2026`) y abre **Safari** en `http://192.168.4.1` (pulsa Compartir → Agregar a pantalla de inicio).
2. **Servidor de Respaldo MicroSD (hasta 32 GB FAT32) en 1 solo nodo:**
   - Conecta un lector MicroSD SPI en **un solo ESP32-S3** (`SCK=12, MISO=13, MOSI=11, CS=10, VCC, GND`).
   - El nodo se autoproclama **SD Hub** automáticamente en la malla ESP-NOW y guarda:
     - Cuentas de usuario (`/semilla/users.tsv`)
     - Mensajes globales y privados DM (`/semilla/messages.tsv`)
     - Histórico CSV de telemetría (`/semilla/telemetry.csv`)
   - Si cualquier otro nodo se cae o apaga y vuelve a entrar a la malla, sincroniza automáticamente las cuentas y mensajes perdidos con el nodo SD Hub.
3. **Cuentas por Carnet + Chat Privado (DM) + Modo Admin:**
   - **Estudiantes / Usuarios:** Crea tu cuenta con **Número de Carnet + Nombre + Contraseña** (o ingresa solo con nombre en modo rápido). Con cuenta puedes enviar **mensajes privados 1 a 1 (DM)** a cualquier otro carnet registrado.
   - **Modo Administrador:** Usuario `Admin` · Contraseña `Landivar2026` (solo desde teléfono en Fase I; desde computadora entra como visor de Dashboard).

| App Web (GitHub Pages + Simulador / Bluefy BLE) | APK Android v3.0 (BLE Nativo + Auto-WiFi) |
| :---: | :---: |
| ![QR Web](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://JaredR0.github.io/Semilla-Mesh/) | ![QR APK](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://github.com/JaredR0/Semilla-Mesh/releases/latest/download/Semilla-App.apk) |

---

## Configuración obligatoria en Arduino IDE (ESP32-S3)

Al incluir Wi-Fi + ESP-NOW + Bluetooth BLE + SD + LittleFS en el mismo firmware, selecciona en **Herramientas**:

| Opción | Valor obligatorio |
|---|---|
| Placa | **ESP32S3 Dev Module** |
| Flash Size | **16MB (128Mb)** |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| PSRAM | **OPI PSRAM** |
| USB CDC On Boot | **Enabled** |

## Ranura MicroSD (solo en 1 nodo Hub)

- **Placas ESP32-S3 N16R8 con ranura integrada (detección automática prioritaria, cero cables):** usa `SD_MMC` 1-bit en `CMD=GPIO 38`, `CLK=GPIO 39`, `D0=GPIO 40`.
- **Respaldo con módulo lector SPI externo (si la placa no trae ranura integrada):** `CS=GPIO 10`, `MOSI=GPIO 11`, `SCK=GPIO 12`, `MISO=GPIO 13`, `VCC`, `GND`.
