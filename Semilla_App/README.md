# Semilla Mesh v2.1 — Firmware ESP-NOW QoS + App de Administración

Evolución del proyecto **Semilla** (CONESCAPAN 2026 — Universidad Rafael Landívar):

- **Firmware v2.1** ([Semilla_v2_ESPNOW/](Semilla_v2_ESPNOW/)): Malla descentralizada **ESP-NOW** con **QoS de 3 prioridades**, sin maestro único, API REST JSON pura (sin HTML embebido), autenticación (`admin` / `usuario`), administración remota de toda la red sobre la malla y módulo **I2C Plug-and-Play** listo y comentado (`ENABLE_I2C_PLUGPLAY 0`).
- **App Web & Android** ([Semilla_App/](Semilla_App/)): Dashboard interactivo de sensores, topología multi-salto en vivo, Ping de campo, Chat QoS con SOS y **Modo Administrador** remoto.
- **Respaldo Fase I** (raíz): Firmware original `Semilla_Prueba2.1.ino` y `Paper_Red_Micro_Nodos.md`.

---

## Descargar y abrir con Código QR

| App Web (GitHub Pages + Simulador) | APK Android (Conexión directa `http://192.168.4.1`) |
| :---: | :---: |
| ![QR Web](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://JaredR0.github.io/Semilla-Mesh/) | ![QR APK](https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https://github.com/JaredR0/Semilla-Mesh/releases/latest/download/Semilla-App.apk) |
| [Abrir Web App](https://JaredR0.github.io/Semilla-Mesh/) | [Descargar Semilla-App.apk](https://github.com/JaredR0/Semilla-Mesh/releases/latest/download/Semilla-App.apk) |

---

## Credenciales iniciales del ESP32-S3

- **Wi-Fi del nodo:** `Semilla-<ID>` · Contraseña: `landivar2026`
- **URL API del nodo:** `http://192.168.4.1`
- **Modo Administrador:** usuario `admin` · contraseña `semilla2026`
- **Modo Usuario:** usuario `usuario` · contraseña `landivar2026`

*(Todas las contraseñas, nombres, IDs, permisos de lectura/escritura y horarios se cambian desde la pestaña **Administrador** de la App y se guardan en memoria NVS sin volver a reprogramar.)*
