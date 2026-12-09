/* =====================================================================
 *  ble_bridge.h  —  Puente Bluetooth Low Energy (BLE 5.0) para Semilla v3
 *
 *  Permite conectar la App (Android APK, Chrome, o Bluefy en iPhone)
 *  directamente al nodo ESP32-S3 SIN cambiar de Wi-Fi ni perder internet!
 *
 *  Servicio GATT (Nordic UART Service estandar):
 *    Service UUID : 6E400001-B5A3-F393-E0A9-E50E24DCCA9E
 *    RX (Write)   : 6E400002-B5A3-F393-E0A9-E50E24DCCA9E  (App -> ESP32)
 *    TX (Notify)  : 6E400003-B5A3-F393-E0A9-E50E24DCCA9E  (ESP32 -> App)
 *
 *  Protocolo de linea (chunking automatico a 180 B):
 *    App -> ESP32 : REQ|<reqId>|<path>|<token>|<urlEncodedBody>\n
 *    ESP32 -> App : RES|<reqId>|<httpCode>|<jsonBody>\n
 * ===================================================================== */
#pragma once
#include <Arduino.h>

typedef String (*BleRpcHandler)(const String &path,
                                const String &token,
                                const String &body,
                                int &outCode);

void bleBridgeBegin(const char *deviceName, BleRpcHandler handler);
void bleBridgeHandle();
bool bleBridgeConnected();
