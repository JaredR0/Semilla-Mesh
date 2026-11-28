# Semilla Mesh v2.2 — 100% Sin Internet (iPhone + Android) & Asistente de Instalación

## Cómo funciona SIN INTERNET en iPhone (y Android)

La App completa (`Semilla_App/www/`) se compila y comprime en **22 KB GZIP** (`app_bundle.h`) dentro de cada **ESP32-S3** mediante `python3 Semilla_App/sync_to_esp32.py`.

1. **En iPhone (100% sin internet, cero bloqueos HTTPS):**
   - Conecta tu iPhone al Wi-Fi `Semilla-<ID>` (contraseña `landivar2026`).
   - El portal cautivo abre la App automáticamente, o abre **Safari** en `http://192.168.4.1`.
   - En Safari pulsa **Compartir (↑) → Agregar a pantalla de inicio**: queda como un ícono nativo en tu iPhone que funciona siempre sin internet.
2. **En Android:**
   - Igual que iPhone en `http://192.168.4.1`, **o** escanea el QR para descargar `Semilla-App.apk`.
3. **En GitHub Pages (Simulador / Demo online):**
   - Abre https://jaredr0.github.io/Semilla-Mesh/ y pulsa **Modo Simulador** para probar el Dashboard, Topología, Modo Instalación (con control deslizable de distancia/paredes) y Modo Administrador sin hardware.

| App Web (GitHub Pages + Simulador) | APK Android |
| :---: | :---: |
| ![QR Web](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://JaredR0.github.io/Semilla-Mesh/) | ![QR APK](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://github.com/JaredR0/Semilla-Mesh/releases/latest/download/Semilla-App.apk) |

---

## Nuevo: Modo Instalación en Campo (Site-Survey RF en vivo)

1. Coloca el **Nodo 1 (Base)** en el primer punto y enciéndelo.
2. Lleva el siguiente ESP32-S3 con batería/powerbank, conecta tu **iPhone** a su Wi-Fi e inicia sesión (`admin` / `semilla2026`).
3. Abre la pestaña **Instalar** y pulsa **Iniciar Medición en Vivo** (opcional: activa **Audio Guía** para escuchar pitidos mientras caminas).
4. El nodo sondea la red cada **0.6 s** y te muestra un semáforo en vivo:
   - 🔵 **Excelente (`> -62 dBm`, `PDR ≥ 90%`)**: Muy cerca — puedes alejarte más.
   - 🟢 **ÓPTIMO (`-62 a -76 dBm`, `PDR ≥ 85%`)**: **¡Punto ideal para instalar!** Pulsa **Fijar y Registrar este Nodo aquí**.
   - 🟡 **Límite / Inestable (`-77 a -84 dBm` o `PDR 60–84%`)**: Retrocede 3–10 m para evitar desconexiones.
   - 🔴 **Sin enlace (`≤ -85 dBm` o `PDR < 60%`)**: Regresa hacia el último nodo o agrega un repetidor intermedio.
