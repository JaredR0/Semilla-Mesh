/* =====================================================================
 *  crypto_mesh.cpp  —  AES-256-GCM (AEAD) + Token por Mensaje (TRNG)
 * ===================================================================== */
#include "crypto_mesh.h"
#include "config.h"
#include <mbedtls/gcm.h>
#include <mbedtls/sha256.h>
#include <string.h>

static uint8_t g_aesKey[32];
static bool    g_keyReady = false;

void cryptoMeshInit() {
  // Derivar clave fija de 256 bits mediante SHA-256 desde MESH_NET_PSK
  const char *psk = MESH_NET_PSK;
  mbedtls_sha256(reinterpret_cast<const unsigned char *>(psk), strlen(psk), g_aesKey, 0);
  g_keyReady = true;
  Serial.println("[CRYPTO] AES-256-GCM + Token TRNG por mensaje ACTIVO");
}

static void buildImmutableAad(const MeshHeader &h, uint8_t aad[11]) {
  // Campos inmutables extremo-a-extremo (lastHopId, ttl y hops mutan por salto)
  aad[0]  = h.magic;
  aad[1]  = h.version;
  aad[2]  = h.type;
  aad[3]  = h.qos;
  aad[4]  = h.originId;
  aad[5]  = h.dstId;
  aad[6]  = h.flags;
  aad[7]  = (uint8_t)(h.bootId & 0xFF);
  aad[8]  = (uint8_t)(h.bootId >> 8);
  aad[9]  = (uint8_t)(h.seq & 0xFF);
  aad[10] = (uint8_t)(h.seq >> 8);
}

static void buildNonce(const MeshHeader &h, const uint8_t token[4], uint8_t iv[12]) {
  iv[0]  = h.originId;
  iv[1]  = h.type;
  iv[2]  = (uint8_t)(h.bootId & 0xFF);
  iv[3]  = (uint8_t)(h.bootId >> 8);
  iv[4]  = (uint8_t)(h.seq & 0xFF);
  iv[5]  = (uint8_t)(h.seq >> 8);
  iv[6]  = token[0];
  iv[7]  = token[1];
  iv[8]  = token[2];
  iv[9]  = token[3];
  iv[10] = 'S';
  iv[11] = '3';
}

size_t cryptoMeshSeal(const MeshFrame &inFrame, uint8_t *outWire, size_t maxWireLen) {
  if (!g_keyReady) cryptoMeshInit();
  size_t total = sizeof(MeshHeader) + MESH_CRYPTO_OVERHEAD + inFrame.payloadLen;
  if (total > maxWireLen || inFrame.payloadLen > MAX_PAYLOAD_LEN) return 0;

  // 1. Copiar cabecera
  memcpy(outWire, &inFrame.hdr, sizeof(MeshHeader));

  // 2. Generar token criptografico unico por paquete (hardware TRNG del ESP32-S3)
  uint8_t token[MESH_CRYPTO_TOKEN_LEN];
  uint32_t rnd = esp_random();
  memcpy(token, &rnd, 4);
  memcpy(outWire + sizeof(MeshHeader), token, MESH_CRYPTO_TOKEN_LEN);

  // 3. AAD + Nonce de 96 bits
  uint8_t aad[11];
  uint8_t iv[12];
  buildImmutableAad(inFrame.hdr, aad);
  buildNonce(inFrame.hdr, token, iv);

  // 4. Cifrado AES-256-GCM + tag de autenticacion
  uint8_t *tagPtr    = outWire + sizeof(MeshHeader) + MESH_CRYPTO_TOKEN_LEN;
  uint8_t *cipherPtr = tagPtr + MESH_CRYPTO_TAG_LEN;
  uint8_t fullTag[16];

  mbedtls_gcm_context gcm;
  mbedtls_gcm_init(&gcm);
  int rc = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, g_aesKey, 256);
  if (rc == 0) {
    rc = mbedtls_gcm_crypt_and_tag(&gcm, MBEDTLS_GCM_ENCRYPT,
                                   inFrame.payloadLen,
                                   iv, sizeof(iv),
                                   aad, sizeof(aad),
                                   inFrame.payload, cipherPtr,
                                   sizeof(fullTag), fullTag);
  }
  mbedtls_gcm_free(&gcm);
  if (rc != 0) return 0;

  memcpy(tagPtr, fullTag, MESH_CRYPTO_TAG_LEN);
  return total;
}

bool cryptoMeshOpen(const uint8_t *inWire, size_t wireLen, MeshFrame &outFrame) {
  if (!g_keyReady) cryptoMeshInit();
  if (wireLen < sizeof(MeshHeader) + MESH_CRYPTO_OVERHEAD) return false;

  memcpy(&outFrame.hdr, inWire, sizeof(MeshHeader));
  if (outFrame.hdr.magic != MESH_MAGIC || outFrame.hdr.version != MESH_PROTO_VERSION) {
    return false;
  }

  size_t payLen = wireLen - sizeof(MeshHeader) - MESH_CRYPTO_OVERHEAD;
  if (payLen > MAX_PAYLOAD_LEN) return false;

  const uint8_t *token     = inWire + sizeof(MeshHeader);
  const uint8_t *tagPtr    = token + MESH_CRYPTO_TOKEN_LEN;
  const uint8_t *cipherPtr = tagPtr + MESH_CRYPTO_TAG_LEN;

  uint8_t aad[11];
  uint8_t iv[12];
  buildImmutableAad(outFrame.hdr, aad);
  buildNonce(outFrame.hdr, token, iv);

  // Descifrar y verificar etiqueta GCM de 64 bits
  uint8_t calcTag[16];
  mbedtls_gcm_context gcm;
  mbedtls_gcm_init(&gcm);
  int rc = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, g_aesKey, 256);
  if (rc == 0) {
    rc = mbedtls_gcm_crypt_and_tag(&gcm, MBEDTLS_GCM_DECRYPT,
                                   payLen,
                                   iv, sizeof(iv),
                                   aad, sizeof(aad),
                                   cipherPtr, outFrame.payload,
                                   sizeof(calcTag), calcTag);
  }
  mbedtls_gcm_free(&gcm);
  if (rc != 0) return false;

  // Comparacion en tiempo constante de los 8 bytes de tag
  uint8_t diff = 0;
  for (size_t i = 0; i < MESH_CRYPTO_TAG_LEN; i++) {
    diff |= (calcTag[i] ^ tagPtr[i]);
  }
  if (diff != 0) return false;

  outFrame.payloadLen = (uint16_t)payLen;
  return true;
}
