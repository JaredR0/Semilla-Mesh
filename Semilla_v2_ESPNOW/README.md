# Semilla Firmware `v3.3` (`Semilla_v2_ESPNOW`)

Firmware unificado *Zero-Config* para los micro-nodos **`ESP32-S3-WROOM-1 (N16R8)`** de la red **Semilla**.

## Características Activas en `v3.3`

- **Malla `ESP-NOW` sin nodo maestro (`802.11b DSSS 1 Mbps`, `+19.5 dBm`, Canal 6):** autodireccionamiento desde `MAC` (`1..250`), inundación controlada con *relay jitter*, deduplicación por `(originId, bootId, seq)` y 3 colas estrictas de Calidad de Servicio (`QoS`).
- **Seguridad `AES-256-GCM` + Token `TRNG` por paquete (`crypto_mesh.cpp`):** cifrado autenticado acelerado por hardware `mbedTLS` con `AAD` inmutable de 11 bytes a través de múltiples saltos, límite anti-fuerza bruta y actualización `OTA` protegida por clave de Administrador.
- **Puente `Bluetooth BLE` (`ble_bridge.cpp`) + `SoftAP` Offline (`web_ui.cpp`):** coexistencia en una sola antena (`WIFI_PS_MIN_MODEM`) sirviendo el mismo motor API REST por `BLE GATT` (`MTU 512`, *chunks* de `180 B`) y por `http://192.168.4.1` (`PWA GZIP` en `PROGMEM` con ícono PNG para iPhone Standalone).
- **Servidor de Respaldo `MicroSD` Integrado (`storage.cpp`):** autodetección prioritaria en la ranura `SD_MMC 1-bit` integrada (`CMD=38, CLK=39, D0=40`), manteniendo el bus `FSPI` (`GPIO 10..13`, `RST=14`, `DIO0=9`) libre y protegido (`NSS=HIGH`) para el radio `LoRa SX1276 915 MHz`.
- **Modo `Instalar` Pre-Login con Auto-Sincronización:** medición RF en vivo cada `600 ms` y descarga automática de cuentas/mensajes al estabilizarse el enlace (`verdict >= 2`).
- **Arquitectura `I²C Plug & Play` (`i2c_plugplay.cpp`):** activa por defecto (`ENABLE_I2C_PLUGPLAY 1`, hot-plug cada `10 s`, timeout `40 ms` y diagnóstico de bus atascado); detecta automáticamente el multiplexor **`TCA9548A` (`0x70`)** (o escanea el bus directo `SDA=15, SCL=16`), sensores nativos `3.3 V` (`BME280/BMP280`, `AHT20`, `MPU6050`, `RTC`) y esclavos **`Arduino Nano 5 V`** (`0x20..0x27`, protocolo `Semilla-Bus` de 8 bytes Little-Endian).

## Parámetros de Compilación en Arduino IDE

- **Board:** `ESP32S3 Dev Module`
- **Flash Size:** `16MB (128Mb)`
- **Partition Scheme:** `8M with spiffs (3MB APP/1.5MB SPIFFS)` *(requerido para montar `LittleFS` + mantener `OTA`)*
- **PSRAM:** `OPI PSRAM`
- **USB CDC On Boot:** `Enabled`
