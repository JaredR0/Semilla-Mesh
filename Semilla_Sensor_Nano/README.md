# `Semilla_Sensor_Nano` — Esclavo I²C Inteligente `Semilla-Bus` (5 V)

Firmware listo para producción para **Arduino Nano 5 V** y **Arduino Pro Mini 5 V / 16 MHz (`ATmega328P`)**. Convierte sensores analógicos y digitales de `5.0 V` en un módulo Plug-and-Play I²C **100 % compatible bit a bit** con el maestro `ESP32-S3` (`Semilla_v2_ESPNOW/i2c_plugplay.cpp`), sin requerir ninguna librería externa (solo `<Wire.h>` estándar de Arduino IDE).

---

## 1. Conexión Exacta Pin a Pin (`Arduino Nano / Pro Mini 5V ↔ BSS138 ↔ TCA9548A CH0`)

> **ADVERTENCIA ELÉCTRICA:** Los pines `A4 (SDA)` y `A5 (SCL)` del `ATmega328P` trabajan a **`5.0 V`**. **NUNCA** los conectes directamente al `TCA9548A` ni al `ESP32-S3` (`3.3 V`) sin pasar por el traductor bidireccional **`BSS138`**.

### A. Bus I²C de 5 V (`Arduino Nano / Pro Mini 5V ↔ BSS138 Lado HV`)

| Arduino Nano / Pro Mini 5 V | Módulo `BSS138` (Lado `HV` 5 V) | Destino / Función |
|---|---|---|
| `5V` (`VCC`) | `HV` | Referencia de alto voltaje (`+5.0 V` desde riel `+5V0`) |
| `GND` | `GND` (lado `HV`) | Tierra común obligatoria (`0 V`) |
| `A4` (`SDA`) | `HV1` | Línea de datos `I²C` en dominio `5.0 V` |
| `A5` (`SCL`) | `HV2` | Línea de reloj `I²C` en dominio `5.0 V` |

### B. Traductor `BSS138` Lado `LV` (`3.3 V`) ↔ Multiplexor `TCA9548A` (`0x70`, Canal 0) ↔ `ESP32-S3`

| Módulo `BSS138` (Lado `LV` 3.3 V) | `TCA9548A` (`0x70`) | `ESP32-S3-WROOM-1` | Notas de Ingeniería |
|---|---|---|---|
| `LV` | `VIN` (`+3.3 V`) | Riel `+3V3` (`AMS1117-3.3`) | Referencia de bajo voltaje (`3.3 V`) |
| `GND` (lado `LV`) | `GND`, `A0`, `A1`, `A2` | `GND` | `A0=A1=A2=GND` fija `TCA9548A` en `0x70` |
| `LV1` | `SD0` (Canal 0 `SDA`) | — | Bus del `Nano` aislado en `CH0` |
| `LV2` | `SC0` (Canal 0 `SCL`) | — | Reloj del `Nano` aislado en `CH0` |
| — | `SDA` (entrada) | `GPIO 15` (`PIN_I2C_SDA`) | Pull-up `4.7 kΩ` a `+3V3` |
| — | `SCL` (entrada) | `GPIO 16` (`PIN_I2C_SCL`) | Pull-up `4.7 kΩ` a `+3V3` |
| — | `RST` | `+3V3` vía `10 kΩ` | Mantiene el multiplexor activo |

*(Si pruebas sin `TCA9548A`, conecta `LV1` directo a `GPIO 15` y `LV2` directo a `GPIO 16` del `ESP32-S3`: `i2c_plugplay.cpp` detecta automáticamente el bus directo).*

### C. Pines de Sensores en el `Arduino Nano / Pro Mini 5V`

| Pin del Arduino | Uso | Perfiles que lo utilizan |
|---|---|---|
| `A0` | Entrada analógica `0..5.0 V` (ADC SAR 10-bit, promedio 16×) | Suelo, `MQ-135`/`MQ-2`, `PH4502C`, `ML8511`, Hall/Vib, Loopback |
| `D2` (`INT0`) | Entrada digital de pulsos (`INPUT_PULLUP`, interrupción `FALLING`) | `PROFILE_HALL_VIB` (`SW-420`, Hall digital) |
| `D4` | `TRIG` ultrasónico (pulso `10 µs`) | `PROFILE_ULTRASONIC` (`HC-SR04`) |
| `D5` | `ECHO` ultrasónico (timeout `25 ms`) | `PROFILE_ULTRASONIC` (`HC-SR04`) |
| `D6, D7, D8` | Jumpers opcionales de dirección `I²C` (`0x20..0x27`) | Todos |
| `D13` (`LED_BUILTIN`) | Indicador visual de actividad `I²C` | Todos |

---

## 2. Cómo Cambiar de Sensor en 1 Sola Línea

Abre [`Semilla_Sensor_Nano.ino`](./Semilla_Sensor_Nano.ino) en Arduino IDE, busca la línea `#define SENSOR_PROFILE` (sección `1`) y sustituye el perfil deseado:

```cpp
#define SENSOR_PROFILE  PROFILE_SOIL_MOISTURE
```

| Perfil (`#define SENSOR_PROFILE`) | Tipo `Semilla-Bus` (`byte[1]`) | Campo en `ESP32-S3` | Pin(es) | Escala / Unidad |
|---|---|---|---|---|
| `PROFILE_LOOPBACK_TEST` *(default)* | `3` (`SB_AIR_MQ`) | `mq135_raw` | `A0` | `0..4995 mV` (prueba con potenciómetro o cable a `3.3V`/`GND`) |
| `PROFILE_SOIL_MOISTURE` | `1` (`SB_SOIL_OR_TH`) | `hum_x100` (`val2=0`) | `A0` | `0..10000` (`0.00..100.00 %`, calibrable `SOIL_RAW_DRY`/`WET`) |
| `PROFILE_GAS_MQ` | `3` (`SB_AIR_MQ`) | `mq135_raw` | `A0` | `0..4995 mV` + bandera `WARMING_UP` los primeros `20 s` |
| `PROFILE_WATER_PH` | `5` (`SB_WATER_PH`) | `ph_x100` | `A0` | `0..1400` (`0.00..14.00 pH`, calibración lineal `4.00`/`6.86`) |
| `PROFILE_UV_LIGHT` | `6` (`SB_UV_LIGHT`) | `uv_x100` | `A0` | `0..30000` (`0.00..300.00 mW/cm²`, `ML8511`) |
| `PROFILE_HALL_VIB` | `8` (`SB_VIB_HALL`) | `vib_mg` | `A0` y `D2` | Intensidad analógica + pulsos por interrupción (`INT0`) |
| `PROFILE_ULTRASONIC` | `8` (`SB_VIB_HALL`) o `1` | `vib_mg` (`mm`) o `hum_x100` (`%`) | `D4`/`D5` | Distancia en `mm` (o `%` de tanque con `US_REPORT_AS_TANK_PCT 1`) |

> **Recuerda en el `ESP32-S3`:** Para que el maestro escanee el bus `I²C`, asegúrate de tener `#define ENABLE_I2C_PLUGPLAY 1` en `Semilla_v2_ESPNOW/config.h`.

---

## 3. Dirección `I²C` sin Recompilar (Jumpers en `D6, D7, D8`)

Los pines `D6`, `D7` y `D8` usan `INPUT_PULLUP`. Si los dejas sin conectar, la dirección es **`0x20`**. Para conectar varios Arduino Nano simultáneamente en el bus, puentea a `GND` según esta tabla:

| `D8` (+4) | `D7` (+2) | `D6` (+1) | Dirección `I²C` |
|---|---|---|---|
| Abierto | Abierto | Abierto | **`0x20`** *(defecto)* |
| Abierto | Abierto | `GND` | **`0x21`** |
| Abierto | `GND` | Abierto | **`0x22`** |
| Abierto | `GND` | `GND` | **`0x23`** |
| `GND` | Abierto | Abierto | **`0x24`** |
| `GND` | Abierto | `GND` | **`0x25`** |
| `GND` | `GND` | Abierto | **`0x26`** |
| `GND` | `GND` | `GND` | **`0x27`** |

---

## 4. Diagnóstico de Laboratorio (`LED D13` y Monitor Serial `115200`)

### A. Cómo interpretar el LED integrado (`D13` / `LED_BUILTIN`)

| Patrón del LED `D13` | Significado |
|---|---|
| **2 destellos rápidos al energizar** | El `ATmega328P` arrancó correctamente con `5.0 V` y abrió el bus `I²C`. |
| **1 destello breve (`60 ms`) cada ciclo de telemetría (~6 s)** | **Enlace perfecto:** el `ESP32-S3` está consultando y recibiendo los 8 bytes del Arduino. |
| **Apagado permanentemente tras el arranque** | El Arduino funciona, pero **no ha recibido ninguna lectura `I²C` del `ESP32-S3`**. Revisa el Monitor Serial. |

### B. Cómo interpretar el Monitor Serial (`115200 baudios`)

Cada `2 segundos`, el Arduino imprime una línea de diagnóstico completa:

```text
[Semilla-Bus 0x20] Loopback A0=3301mV (raw=676) | Flags=0x01 (RDY) | Polls ESP32=14 | Trama[8]: 53 03 E5 0C A4 02 01 1E
```

Desglose de `Trama[8]` (`53 03 E5 0C A4 02 01 1E`):
- `53` → Magic `'S'` (`0x53`, `MESH_MAGIC`)
- `03` → `sensorType` (`3 = SB_AIR_MQ`)
- `E5 0C` → `val1` Little-Endian = `0x0CE5` = `3301` (`3301 mV`)
- `A4 02` → `val2` Little-Endian = `0x02A4` = `676` (`raw ADC`)
- `01` → `statusFlags` (`bit0 = READY`, `bit1 = WARMING_UP`, `bit2 = ALERT`)
- `1E` → `checksumXor` (`0x53 ^ 0x03 ^ 0xE5 ^ 0x0C ^ 0xA4 ^ 0x02 ^ 0x01 = 0x1E`)

Si **`Polls ESP32=0`**, aparecerá el aviso automático:
```text
[!] Esperando consultas I2C del ESP32-S3 -> revisa A4(SDA), A5(SCL), BSS138 LV/HV y GND comun!
```
Verifica en orden:
1. Continuidad de **`GND` común** entre `ESP32-S3`, `TCA9548A`, `BSS138` y `Arduino Nano`.
2. Voltajes en el **`BSS138`**: `LV = 3.3 V` y `HV = 5.0 V` (nunca cruzados).
3. Cables **`A4 (SDA)` ↔ `HV1` / `LV1` ↔ `SD0`** y **`A5 (SCL)` ↔ `HV2` / `LV2` ↔ `SC0`** (no invertidos).
4. En `ESP32-S3`, confirmar que `ENABLE_I2C_PLUGPLAY` esté en `1` y que el Monitor Serial del ESP32 imprima `mask=0x20` (`I2C_DEV_SEMILLA_BUS`).
