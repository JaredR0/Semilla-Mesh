# Semilla v2 — Malla Descentralizada ESP-NOW + QoS

Evolución del proyecto **Semilla** (CONESCAPAN 2026) que elimina la dependencia del módulo `nRF24L01+PA+LNA` y del nodo maestro único (`NODE_ID 0`), utilizando **ESP-NOW** nativo del **ESP32-S3** con una capa de transporte modular lista para integrar **LoRa SX1262** en la siguiente etapa.

---

## 1. Qué mejora respecto a Fase I

- **Cero cables de radio:** No requiere nRF24, ni bus SPI, ni capacitores de 100 µF ni regulador AMS1117.
- **Zero-Config (un solo firmware para todos los nodos):** Con `NODE_ID 0` en `config.h`, cada ESP32-S3 toma automáticamente un ID único de su MAC (`1..250`) y levanta su propio Wi-Fi `Semilla-<ID>`. Solo graba el mismo código en tus 4 placas y enciéndelas.
- **Sin punto único de falla (sin maestro):** Todos los nodos son pares (*Managed Flooding* con TTL, deduplicación por `(originId, bootId, seq)` y jitter ponderado por RSSI). Si apagas cualquier nodo, los demás siguen operando sin cortes.
- **Todos ven a todos:** Al conectarte al Wi-Fi de *cualquier* semilla, ves el estado, RSSI (dBm), saltos, topología, sensores y chat de **toda la red**.
- **Calidad de Servicio (QoS real):**
  - `QoS 0 — Crítico (SOS)`: máxima prioridad, 4 reintentos + ACK explícito y eco pasivo.
  - `QoS 1 — Alto (Chat / ACK / Ping-Pong)`: 3 reintentos + confirmación visible (`✓ En malla` / `✓✓ Entregado`).
  - `QoS 2 — Normal (Telemetría / Beacons)`: best-effort + buffer en flash (*store-and-forward*) si queda aislado.
- **Todos los bugs de Fase I resueltos:** Mutexes en LittleFS/Chat/Red, `bootId` aleatorio contra duplicados tras reinicios, mensajes de hasta **159 caracteres**, badge de no leídos corregido, `pmPoll()` cada 50 ms, auto-detección BME280 vs BMP280 y `analogReadMilliVolts()` en RMS.
- **Dashboard Web v2 + Portal Cautivo:** Al conectarte al Wi-Fi `Semilla-<ID>` (contraseña `landivar2026`) se abre automáticamente (o en `http://192.168.4.1/`), con 3 pestañas: **Dashboard**, **Red & QoS (Topología SVG + Ping multi-salto)** y **Mensajes (Chat + SOS)**.

---

## 2. Cómo compilar y cargar en Arduino IDE

1. Abrir `Semilla_v2_ESPNOW/Semilla_v2_ESPNOW.ino`.
2. **No necesitas instalar ninguna librería externa** para las pruebas de red (solo el paquete oficial **esp32 by Espressif** v2.x o v3.x).
3. En **Herramientas**:
   - Placa: **ESP32S3 Dev Module**
   - Flash Size: **16MB (128Mb)**
   - Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)** *(o `Default 4MB with spiffs` si usas otra placa de 4MB)*
   - PSRAM: **OPI PSRAM**
   - USB CDC On Boot: **Enabled**
4. Graba el mismo firmware en cada placa ESP32-S3.

---

## 3. Protocolo rápido de pruebas (sin sensores)

1. **Encendido y auto-descubrimiento:** Enciende 2, 3 o 4 ESP32-S3 (solo alimentados por USB o powerbank). En < 5 s deben aparecer todos en la pestaña **Dashboard** de cualquiera de ellos.
2. **Renombrar nodos:** Desde el botón **Renombrar** del encabezado web, asigna nombres claros (ej. `Sala`, `Patio`, `Pasillo`, `Azotea`). Se guardan en memoria NVS y se propagan automáticamente a los demás nodos.
3. **Probar Dashboard con datos:** Presiona **Demo Sensores** en uno o varios nodos para visualizar tarjetas con rangos, barras y gráficas SVG en tiempo real.
4. **Probar Multi-salto y Paredes:**
   - Coloca Nodo A en un extremo, Nodo B en medio y Nodo C lejos (detrás de paredes donde A no escuche directo a C).
   - Abre la pestaña **Red & QoS** en A: verás la topología SVG con línea punteada `1 salto via #B` y el contador **Reenviados** subiendo.
   - Pulsa **Lanzar Ping** para ver el RTT en ms, saltos y RSSI real en dBm.
5. **Probar Resiliencia (sin maestro):** Apaga cualquiera de los nodos; el resto sigue chateando y compartiendo datos sin interrupción.
6. **Probar QoS Chat y SOS:** Envía mensajes largos (hasta 159 caracteres) y alertas **SOS**; verifica las marcas `✓ En malla` / `✓✓ Entregado (N)`.
