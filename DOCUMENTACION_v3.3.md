# Semilla Mesh v3.3 — Documentación Técnica de Hito (Pre-v4.0)

**Proyecto:** Semilla — Red Ciberfísica Descentralizada de Micro-Nodos Inteligentes  
**Institución:** Universidad Rafael Landívar · Evolución Post-CONESCAPAN 2026  
**Versión documentada:** `v3.3` *(cierre de arquitectura de red, seguridad criptográfica, BLE, MicroSD Hub y App móvil antes de v4.0)*  
**Repositorio:** https://github.com/JaredR0/Semilla-Mesh

---

## 1. Arquitectura General (v3.3)

Todos los nodos ESP32-S3 ejecutan **exactamente el mismo binario** (`Semilla_v2_ESPNOW/`). No existe punto único de fallo ni nodo maestro obligatorio: cualquier nodo puede recibir, retransmitir (multi-salto con control de duplicados y TTL) y entregar tráfico priorizado por **3 colas QoS** (`QoS 0 Crítico/SOS/Admin`, `QoS 1 Alto/Chat/DM/ACK`, `QoS 2 Normal/Sensores/Beacons`).

| Capa | Tecnología en v3.3 | Propósito |
|---|---|---|
| Radio de Malla | **ESP-NOW** (canal Wi-Fi 6, 250 B/trama) | Enlace descentralizado multi-salto sin router ni internet |
| Cifrado en el Aire | **AES-256-GCM (AEAD) + Token TRNG de 32 bits** | Confidencialidad + integridad + anti-replay por paquete |
| Acceso desde Teléfono | **Bluetooth BLE (GATT Nordic UART)** + **Wi-Fi SoftAP** | BLE sin perder Wi-Fi/internet; SoftAP como respaldo 100 % offline |
| Respaldo Persistente | **MicroSD integrada (`SD_MMC` 1-bit `38/39/40`)** + LittleFS | 1 solo nodo con MicroSD actúa automáticamente como **SD Hub** |
| App Cliente | **PWA Standalone iPhone** (sin barras Safari) + **APK Android** | Interfaz rediseñada con Lazyweb, sin simulador, separación por rol |

---

## 2. Seguridad Inalámbrica y Física (v3.3)

### 2.1 Seguridad Inalámbrica Activa (ya operando en v3.3)
Implementada en `Semilla_v2_ESPNOW/crypto_mesh.h` y `crypto_mesh.cpp` con aceleración por hardware (`mbedTLS` del ESP32-S3):

1. **Cifrado autenticado AES-256-GCM en el 100 % del tráfico de malla:**
   - La clave de 256 bits se deriva mediante `SHA-256` a partir de `MESH_NET_PSK` (`config.h`).
   - Cada paquete genera un **token criptográfico aleatorio único de 32 bits** (`esp_random()`, generador TRNG del silicio) incrustado en el Nonce de 96 bits (`originId + type + bootId + seq + msgToken + "S3"`).
   - **Resultado:** enviar el mismo mensaje dos veces produce dos textos cifrados completamente distintos. Un atacante capturando tramas 802.11/ESP-NOW no puede leer mensajes, carnets, hashes ni comandos administrativos.
2. **Integridad AAD + Anti-Replay:**
   - Los 11 bytes inmutables de `MeshHeader` van autenticados como **AAD**; cualquier bit alterado en ruta invalida la etiqueta GCM de 64 bits (comparada en tiempo constante) y el paquete se descarta incrementando `authFailed` (visible en **Admin → Malla/QoS**).
   - La tabla `dedup` (`originId + bootId + seq`) impide ataques de repetición (*replay*).
3. **Protección de Accesos y Actualización OTA:**
   - Bloqueo temporal anti fuerza bruta en `/api/login` (**5 intentos fallidos → bloqueo de 30 s**, HTTP `429`).
   - **Actualización OTA protegida (`POST /api/admin/ota`):** exige sesión `Admin` activa + re-confirmación explícita de la contraseña de Administrador antes de aceptar un binario `.bin` por Wi-Fi Local.

### 2.2 Seguridad Física del ESP32-S3 (Protección contra Lectura y Escritura USB)

> **Nota técnica importante sobre el silicio ESP32-S3:**  
> El cargador USB de fábrica vive en la memoria ROM inmutable del chip; ningún sketch de Arduino puede pedir una "contraseña" en la ROM USB. La protección física real contra clonación o carga de código no autorizado en ESP32-S3 se realiza con **eFuses de hardware** (via **ESP-IDF / `espefuse.py` / `espsecure.py`**), y **es irreversible**:
>
> 1. **Flash Encryption (AES-256 XTS en eFuse):** cifra toda la memoria Flash de 16 MB; si alguien intenta leer el código con `esptool read_flash`, solo obtiene bytes cifrados inútiles.
> 2. **Secure Boot v2 (firma RSA-3072 / ECDSA):** el chip solo arranca firmware firmado con tu llave privada `.pem` (nadie puede flashear código propio por USB).
> 3. **Security Download Mode (`ENABLE_SECURITY_DOWNLOAD` / `DIS_DOWNLOAD_MODE`):** bloquea la extracción de memoria y restringe o cierra el puerto USB de flasheo.
>
> **Regla de despliegue:** **NO quemar eFuses todavía en v3.3.** Mantén los nodos abiertos durante el montaje de sensores y pruebas de v4.0, y aplica el sellado de eFuses únicamente al congelar la versión de producción final (cuando ya solo se actualice vía OTA firmada).

---

## 3. Validaciones, Auto-Sincronización, Roles y Distancia

### 3.1 Validaciones Estrictas (App + ESP32-S3)
- **Carnet:** estrictamente **numérico (`0–9`)**, entre **4 y 7 dígitos máximo** (`maxlength="7"`, filtro en vivo en JS y validación `isValidCarnetDigits()` en `web_ui.cpp`).
- **Nombre:** estrictamente **solo letras y espacios** (incluye tildes y `ñ`/`Ñ`, bloquea números y símbolos tanto en JS como en `isValidLettersName()` en `web_ui.cpp`).
- **Cuenta duplicada:** al registrar un carnet ya existente, el ESP32 devuelve HTTP `409` con el aviso exacto: *"Esta cuenta ya ha sido creada. Inicia sesión con tu carnet y contraseña."*

### 3.2 Modo `Instalar` Pre-Login con Auto-Sincronización
- Disponible en la pantalla de acceso (`Carnet | Cuenta | Instalar | Admin`) **sin requerir inicio de sesión** (`/api/install*` y `/api/sync` abiertos antes de autenticar).
- Al caminar con un nodo nuevo y alcanzar **zona estable** (`ÓPTIMO` / `EXCELENTE`: `RSSI ≥ -76 dBm`, `PDR ≥ 85 %`), el ESP32 solicita y completa la **sincronización automática** con el **Nodo Servidor MicroSD** sin botón manual, pasando automáticamente a **`✔ Sincronizado con la red`**.

### 3.3 Separación de Vistas y Gestión de Usuarios en Admin
- **Usuario por Carnet:** solo ve **Sensores** y **Chat** (sin métricas técnicas de RF, RAM, PDR, Topología, QoS ni SD Hub).
- **Modo Administrador (`Admin` / `Landivar2026`):**
  - Acceso completo a métricas de red, SD Hub, Topología, QoS, Ping, Instalar + Fijar ID/Nombre, Seguridad/OTA y **Usuarios Registrados y Permisos**.
  - **Control granular por usuario** (replicado a toda la malla y MicroSD vía `PKT_USER_SYNC`):
    - `Sensores` (`0x01`)
    - `Chat General` (`0x02`)
    - `Enviar Msgs` (`0x04`, apagado = solo lectura)
    - `Privados DM` (`0x08`)
    - **`Borrar`**: elimina la cuenta en toda la malla y revoca sesiones activas al instante.

### 3.4 Estimación de Distancia en Metros entre Nodos (Admin)
Visible en **Nodos Activos**, **Topología Multi-Salto** y **Ping Multi-Salto** mediante el modelo **Log-Distance Path Loss**:

$$d \approx 10^{\frac{P_{1\text{m}} - \text{RSSI}}{10 \cdot n}}$$

- $P_{1\text{m}} = -40\text{ dBm}$ (calibrado a 1 m en ESP32-S3 con antena PCB).
- Selector de entorno en Admin: **Paredes / Interiores** ($n = 3.1$) o **Campo Abierto** ($n = 2.2$).
- *(Nota técnica: la distancia es una estimación RF aproximada; para precisión submétrica sin GPS se requiere hardware UWB en futuras fases).*

---

## 4. Configuración de Flasheo (Arduino IDE)

| Parámetro | Valor obligatorio |
|---|---|
| Placa | `ESP32S3 Dev Module` |
| Flash Size | `16MB (128Mb)` |
| Partition Scheme | **`16M Flash (3MB APP/9.9MB FATFS)`** |
| PSRAM | `OPI PSRAM` |
| USB CDC On Boot | `Enabled` (puerto `USB`) / `Disabled` (puerto `COM`) |

- **MicroSD Servidor Hub (solo 1 nodo):** ranura integrada `SD_MMC` 1-bit (`CMD=38, CLK=39, D0=40`), formateada en **FAT32** (utilidad `Formatear_SD_ESP32S3/Formatear_SD_ESP32S3.ino`). Respaldo automático SPI (`10/11/12/13`).

---

## 5. Hoja de Ruta hacia Semilla v4.0 (Siguiente Fase)

1. **Integración Física de Sensores Modulares (al llegar componentes de Temu):**
   - Activar `ENABLE_I2C_PLUGPLAY 1` en `config.h`, integrar bus I²C con `TCA9548A` + `BSS138` + alimentación `IP5310` y co-procesador Arduino Nano esclavo I²C para sensores analógicos 5 V.
2. **Puente a la Nube (Cloud Sync Gateway):**
   - Habilitar subida asíncrona desde 1 nodo Gateway (o desde la App cuando tenga conexión) hacia base de datos en la nube (Firebase / Supabase / MQTT) sincronizando el histórico de la MicroSD.
3. **Integración con ESP-Claw:**
   - Conectar un agente autónomo (**ESP-Claw**) sobre el Gateway/nube para alertas inteligentes, resumen automático de telemetría ambiental, diagnóstico predictivo de nodos y control conversacional de la red Semilla.
