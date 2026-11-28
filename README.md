# Semilla — Firmware Fase I

Red de Micro-Nodos para Monitoreo Ambiental y Comunicación de Emergencia
Universidad Rafael Landívar · CONESCAPAN 2026

---

## 1. Instalación

### Placa
Arduino IDE → Preferencias → URL de gestor de tarjetas:

```
https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

Gestor de tarjetas → instalar **esp32 by Espressif** (v3.x).
Seleccionar **ESP32S3 Dev Module**.

**Configuración obligatoria en Herramientas:**

| Opción | Valor |
|---|---|
| Flash Size | **16MB (128Mb)** |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| PSRAM | **OPI PSRAM** |
| USB CDC On Boot | **Enabled** |

> Si `Partition Scheme` no reserva espacio de datos, LittleFS no monta y el store-and-forward no funciona.

### Librerías

Gestor de librerías:

- **RF24** (nRF24/RF24) — v1.4.8 o superior
- **RF24Network**
- **RF24Mesh**
- **Adafruit BME280 Library** (arrastra Adafruit Unified Sensor)

---

## 2. Cableado

### nRF24L01+ PA/LNA

| nRF24 | ESP32-S3 |
|---|---|
| VCC | **3.3 V** (nunca 5 V) |
| GND | GND |
| CE | GPIO 18 |
| CSN | GPIO 17 |
| SCK | GPIO 12 |
| MOSI | GPIO 11 |
| MISO | GPIO 13 |
| IRQ | sin conectar |

> ⚠️ **Capacitor de 100 µF soldado directamente entre VCC y GND del módulo**, no en el protoboard. Sin esto la versión PA/LNA provoca caídas de tensión y el ESP32 se reinicia al transmitir. Es la causa número uno de fallas con estos módulos.
>
> Si aun así falla, alimentar el nRF24 desde un AMS1117-3.3 independiente.

### I2C

| Sensor | SDA | SCL | Dirección |
|---|---|---|---|
| BME280 | GPIO 15 | GPIO 16 | 0x76 o 0x77 |
| MPU-6050 | GPIO 15 | GPIO 16 | 0x68 |

Pull-ups de 4.7 kΩ a 3.3 V si los módulos no los traen.

### ADC — solo ADC1 (GPIO 1–10)

| Señal | GPIO | Acondicionamiento |
|---|---|---|
| ZMPT101B | 1 | Salida del módulo (ajustar pot. a ~1.65 V en reposo) |
| ACS712-5A | 2 | **Divisor 10k/20k** (5 V → 3.3 V) |
| ML8511 | 3 | Directo (3.3 V) |
| PH4502C | 4 | **Divisor 10k/20k** |
| Batería | 5 | **Divisor 100k/100k** |
| MQ-135 | 6 | **Divisor 10k/20k** |

> El ADC2 queda inutilizable con WiFi activo. Esta restricción del silicio es la razón del mapa de pines y conviene mencionarla en el paper.

### H8300B

| H8300B | ESP32-S3 |
|---|---|
| VCC | 5 V |
| GND | GND |
| TX | GPIO 21 |

TX del sensor a 3.3 V confirmado → conexión directa, sin divisor.

---

## 3. Grabar los 5 nodos

**Solo se edita `config.h`.** Para cada nodo, cambiar `NODE_ID`, `NODE_NAME` y los `#define HAS_*`.

| Nodo | NODE_ID | Sensores habilitados |
|---|---|---|
| N1 Gateway | **0** | `HAS_BME280`, `HAS_MPU6050` |
| N2 Eléctrico | 1 | `HAS_BME280`, `HAS_ZMPT101B`, `HAS_ACS712` |
| N3 Aire | 2 | `HAS_BME280`, `HAS_H8300B`, `HAS_MQ135`, `HAS_ML8511` |
| N4 Agua | 3 | `HAS_BME280`, `HAS_PH4502C`, `HAS_MQ135` |
| N5 Repetidor | 4 | *(ninguno)* |

> `NODE_ID 0` es obligatorio y único: es el maestro que reparte direcciones. Encenderlo primero.

---

## 4. Acceso local (capa Fog)

Cada nodo levanta su propio Access Point:

- **SSID:** `Semilla-<ID>`
- **Contraseña:** `landivar2026`
- **Dashboard:** http://192.168.4.1/
- **API JSON:** http://192.168.4.1/api
- **CSV histórico:** http://192.168.4.1/csv ← **de aquí salen las gráficas del paper**

---

## 5. Calibración

### ZMPT101B

1. Ajustar el potenciómetro del módulo hasta leer ~1.65 V en reposo
2. Conectar a la red con la lámpara como carga
3. Anotar `adcRms` que imprime el monitor serial
4. Medir Vrms real con el multímetro
5. `ZMPT_CAL = Vrms_real / adcRms`

### ACS712-5A

Sensibilidad 185 mV/A. Con divisor 10k/20k (factor 0.667) → **123.3 mV/A**.
Verificar con una carga de corriente conocida y ajustar `ACS712_MV_PER_AMP`.

### PH4502C

1. Enjuagar el electrodo con agua destilada
2. Sumergir en buffer **4.00**, esperar estabilización, anotar mV → `PH_MV_AT_400`
3. Enjuagar, sumergir en buffer **6.86**, anotar mV → `PH_MV_AT_686`

> El electrodo no se guarda seco. Sin buffers, la lectura no tiene significado físico.

---

## 6. Datos para responder a los revisores

### Presupuesto de enlace

El nRF24L01+ **no entrega RSSI real** — solo tiene el RPD, que es un único bit. Por eso la caracterización del enlace usa:

- **PDR** (Packet Delivery Ratio) — en el dashboard
- **ARC** (retransmisiones automáticas) — en el dashboard

**Procedimiento:** alejar N2 del gateway en pasos de 25 m, esperar 20 muestras en cada punto, anotar PDR y ARC. Graficar PDR vs distancia y ajustar el exponente de pérdida de trayectoria. Ese exponente medido a 2.4 GHz es el que después se extrapola analíticamente a 915 MHz para el link budget de LoRaWAN.

### Presupuesto de energía

1. Medir corriente con el multímetro en serie: reposo, muestreo, transmisión
2. Calcular consumo promedio ponderado por el ciclo de trabajo
3. Autonomía = 4000 mAh / consumo promedio
4. Contrastar con la energía diaria del panel de 2 W

### Duty cycle y time-on-air

El payload es de **32 bytes exactos**. Ese dato alimenta directamente el cálculo de time-on-air y duty cycle de LoRaWAN para Fase II.

### Prueba de resiliencia

1. Con la red estable, **apagar el gateway**
2. Verificar en el dashboard de N2 que `pending` sube
3. Volver a encender el gateway
4. Verificar que los paquetes llegan marcados `[diferido]`

Esa secuencia es la evidencia directa del Data Logger autónomo que afirma el paper.

---

## 7. Problemas frecuentes

| Síntoma | Causa | Solución |
|---|---|---|
| `nRF24 no responde` | SPI mal cableado o sin desacoplo | Verificar pines; capacitor 100 µF en el módulo |
| Reinicios al transmitir | Caída de tensión con PA/LNA | Capacitor; AMS1117 independiente |
| `printPrettyDetails` en ceros | MISO/MOSI invertidos | Intercambiar GPIO 11 y 13 |
| Nunca se asocia a la malla | Gateway apagado o canal distinto | Encender N1 primero; mismo `NRF_CHANNEL` |
| LittleFS no monta | Partición sin espacio de datos | Cambiar Partition Scheme |
| Vrms errático | Falta ajuste de offset | Ajustar potenciómetro a 1.65 V |
| BME280 `FALLO` | Dirección o pull-ups | Probar 0x77; añadir 4.7 kΩ |

---

## ⚠️ Seguridad

El ZMPT101B y el ACS712 trabajan sobre **120 V AC**, y el ACS712 es invasivo.

- Cablear siempre con el circuito **desenergizado**
- Usar la extensión con lámpara como carga de prueba, nunca la instalación del edificio
- Con supervisión de un docente. Nadie trabaja solo en esa parte
