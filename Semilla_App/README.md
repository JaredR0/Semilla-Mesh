# Semilla App `v3.3` (Android BLE APK + iPhone Standalone PWA & Bluefy BLE)

Interfaz móvil y web unificada de **Semilla Mesh `v3.3`** (sin simulador; 100 % enfocada en operación física real).

## Formas de Uso

1. **Android (`Semilla-App.apk` con Bluetooth BLE nativo):**
   - Escanea el QR de descarga o baja `Semilla-App.apk` desde GitHub Releases.
   - Toca **Conectar por Bluetooth (BLE)** para enlazar directo con cualquier nodo `Semilla-X` cercano manteniendo tu Wi-Fi o datos móviles activos.
2. **iPhone con Bluetooth BLE (sin cambiar de Wi-Fi):**
   - Abre `https://JaredR0.github.io/Semilla-Mesh/` dentro del navegador gratuito **Bluefy** (App Store) y pulsa **Conectar por Bluetooth (BLE)**.
3. **iPhone / Android 100 % Sin Internet (Modo App Nativa Standalone):**
   - Conéctate al Wi-Fi `Semilla-<ID>` (clave `landivar2026`), abre `http://192.168.4.1` en Safari y toca **Compartir → Agregar a pantalla de inicio**. Se abrirá a pantalla completa sin barras de Safari.

## Flujo de Edición y Empaquetado al `ESP32-S3`

1. Edita únicamente los archivos fuente en `Semilla_App/www/` (`index.html`, `styles.css`, `app.js`).
2. Ejecuta desde la raíz del repositorio:
   ```bash
   python3 "Semilla_App/sync_to_esp32.py"
   ```
   Esto comprime `HTML + CSS + JS` con `GZIP` nivel 9 junto con `apple-touch-icon.png` dentro de `Semilla_v2_ESPNOW/app_bundle.h` (`PROGMEM`).
