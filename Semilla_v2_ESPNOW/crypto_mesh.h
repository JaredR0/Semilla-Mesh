/* =====================================================================
 *  crypto_mesh.h  —  Cifrado Autenticado AES-256-GCM + Token por Mensaje
 *  Semilla Mesh v3.3 (Hardware-Accelerated mbedTLS en ESP32-S3)
 *
 *  Cada paquete que viaja por ESP-NOW lleva:
 *    - Header de malla (14 B) -> campos inmutables autenticados como AAD
 *    - msgToken (4 B, TRNG)   -> token criptografico unico por paquete
 *    - authTag  (8 B, GCM)    -> etiqueta de autenticacion anti-alteracion
 *    - payload cifrado        -> 100% ininteligible para cualquier sniffer
 * ===================================================================== */
#pragma once
#include <Arduino.h>
#include "packet.h"

#define MESH_CRYPTO_TOKEN_LEN  4
#define MESH_CRYPTO_TAG_LEN    8
#define MESH_CRYPTO_OVERHEAD   (MESH_CRYPTO_TOKEN_LEN + MESH_CRYPTO_TAG_LEN)  // 12 B

void   cryptoMeshInit();

// Cifra un MeshFrame en el buffer de salida raw (max 250 B). Devuelve longitud total o 0 si falla.
size_t cryptoMeshSeal(const MeshFrame &inFrame, uint8_t *outWire, size_t maxWireLen);

// Verifica autenticidad + descifra un paquete raw entrante en outFrame.
// Devuelve false si el paquete fue manipulado o usa otra clave.
bool   cryptoMeshOpen(const uint8_t *inWire, size_t wireLen, MeshFrame &outFrame);
