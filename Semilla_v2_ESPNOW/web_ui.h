/* =====================================================================
 *  web_ui.h  —  Motor API Unificado (HTTP Wi-Fi + Bluetooth BLE)
 *               Cuentas por Carnet, Mensajes Privados DM, Servidor SD y Admin
 * ===================================================================== */
#pragma once
#include <Arduino.h>

void   webBegin();
void   webHandle();

// Despachador unificado llamado tambien por ble_bridge.cpp (Bluetooth BLE)
String webBleRpcDispatch(const String &path,
                         const String &token,
                         const String &body,
                         int &outCode);
