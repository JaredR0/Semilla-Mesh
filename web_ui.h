/* =====================================================================
 *  web_ui.h  —  Capa Fog: acceso local sin internet
 *
 *  El ESP32 levanta un Access Point propio y sirve una pagina web.
 *  Cualquier celular se conecta al SSID y ve los datos en el navegador,
 *  sin router, sin internet y sin instalar ninguna aplicacion.
 *
 *  Esto sustituye a la "App Master" del paper con una fraccion del
 *  esfuerzo de desarrollo y demuestra exactamente la misma propiedad:
 *  la telemetria es accesible localmente aunque la nube no exista.
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

void webBegin();
void webHandle();

/* Publica la ultima lectura propia para mostrarla en la pagina. */
void webSetLocal(const SemillaPacket &pkt);

/* Solo en el gateway: registra la ultima lectura de cada semilla. */
void webSetRemote(const SemillaPacket &pkt);

/* Cola por la que la pagina web entrega mensajes a la tarea de red.
   Se asigna desde setup(): solo la tarea de red toca la radio. */
void webSetMsgQueue(QueueHandle_t q);
