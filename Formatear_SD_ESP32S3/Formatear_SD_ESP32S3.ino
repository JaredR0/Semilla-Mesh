/* =====================================================================
 *  Formatear_SD_ESP32S3.ino — Inspeccionar y Formatear MicroSD a FAT32
 *  Ranura MicroSD INTEGRADA en ESP32-S3 N16R8 (SD_MMC 1-bit)
 *  Proyecto Semilla (URL / CONESCAPAN 2026)
 *
 *  Pines integrados en la placa (NO necesitas cables ni modulo externo):
 *    CMD -> GPIO 38
 *    CLK -> GPIO 39
 *    D0  -> GPIO 40
 *
 *  Uso:
 *    1. Inserta la microSD (4 GB o 32 GB) en la ranura integrada del ESP32-S3.
 *    2. Sube este sketch y abre el Monitor Serial a 115200 baudios (NL).
 *    3. Si el Monitor estaba cerrado al subir, escribe REVISAR y da Enter
 *       (o presiona el boton RST de la placa).
 *    4. Escribe FORMATEAR y presiona Enter para borrar todo y dejar FAT32 limpio.
 *    5. Para cambiar a la otra tarjeta (ej. de 4 GB a 32 GB), escribe DESMONTAR,
 *       cambia la microSD, escribe REVISAR y luego FORMATEAR.
 * ===================================================================== */

#include <Arduino.h>
#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>

#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"

static const int PIN_SDMMC_CMD = 38;
static const int PIN_SDMMC_CLK = 39;
static const int PIN_SDMMC_D0  = 40;

static const char *MOUNT_POINT = "/sdcard";

static bool          g_mounted = false;
static sdmmc_card_t *g_card    = nullptr;

static void unmountCard() {
  if (g_mounted && g_card) {
    esp_vfs_fat_sdcard_unmount(MOUNT_POINT, g_card);
    g_card = nullptr;
    g_mounted = false;
    Serial.println("[SD] Tarjeta desmontada de forma segura. Ya puedes retirarla o cambiarla.");
  }
}

static void printCardInfo() {
  if (!g_card) return;
  uint64_t sizeMB = ((uint64_t)g_card->csd.capacity) * g_card->csd.sector_size / (1024ULL * 1024ULL);
  Serial.println("--------------------------------------------------");
  Serial.printf("  Tarjeta : %s (SD_MMC 1-bit integrado)\n", g_card->cid.name);
  Serial.printf("  Tamano  : %llu MB (~%.2f GB)\n", sizeMB, (double)sizeMB / 1024.0);
  Serial.printf("  Sector  : %u bytes\n", g_card->csd.sector_size);

  uint64_t totalB = 0, freeB = 0;
  if (esp_vfs_fat_info(MOUNT_POINT, &totalB, &freeB) == ESP_OK) {
    Serial.printf("  FAT32   : %.2f MB totales | %.2f MB libres\n",
                  (double)totalB / (1024.0 * 1024.0),
                  (double)freeB  / (1024.0 * 1024.0));
  }
  Serial.println("--------------------------------------------------");
}

static void listRootFiles() {
  DIR *dir = opendir(MOUNT_POINT);
  if (!dir) {
    Serial.println("[SD] No se pudo abrir el directorio raiz.");
    return;
  }
  Serial.println("[SD] Contenido actual en la raiz:");
  int count = 0;
  struct dirent *ent;
  while ((ent = readdir(dir)) != nullptr) {
    count++;
    if (count <= 25) {
      Serial.printf("   - %s%s\n", ent->d_name, (ent->d_type == DT_DIR) ? "/" : "");
    }
  }
  closedir(dir);
  if (count == 0) {
    Serial.println("   (Tarjeta completamente vacia)");
  } else if (count > 25) {
    Serial.printf("   ... y %d elementos mas.\n", count - 25);
  }
}

static bool mountCard(bool formatIfFailed) {
  unmountCard();

  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  host.max_freq_khz = SDMMC_FREQ_DEFAULT;  // 20 MHz estable

  sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
  slot_config.width = 1;
  slot_config.clk = (gpio_num_t)PIN_SDMMC_CLK;
  slot_config.cmd = (gpio_num_t)PIN_SDMMC_CMD;
  slot_config.d0  = (gpio_num_t)PIN_SDMMC_D0;
  slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

  esp_vfs_fat_sdmmc_mount_config_t mount_config = {};
  mount_config.format_if_mount_failed = formatIfFailed;
  mount_config.max_files = 5;
  mount_config.allocation_unit_size = 32 * 1024;  // 32 KB clusters optimos para 4GB-32GB

  esp_err_t ret = esp_vfs_fat_sdmmc_mount(MOUNT_POINT, &host, &slot_config, &mount_config, &g_card);
  if (ret == ESP_OK) {
    g_mounted = true;
    return true;
  }

  Serial.printf("[SD] Montaje fallo: %s (0x%x)\n", esp_err_to_name(ret), ret);
  if (ret == ESP_FAIL) {
    Serial.println("     -> La tarjeta SI fue detectada en la ranura, pero NO esta en FAT32 (puede ser exFAT/NTFS/corrupta).");
    Serial.println("     -> Escribe FORMATEAR y presiona Enter para crearle FAT32 limpio ahora mismo.");
  } else {
    Serial.println("     -> Verifica que la MicroSD haga clic bien hasta el fondo de la ranura y vuelve a escribir REVISAR.");
  }
  return false;
}

static void runVerifyTest() {
  const char *testPath = "/sdcard/semilla_test.txt";
  FILE *f = fopen(testPath, "w");
  if (!f) {
    Serial.println("[TEST] ERROR: no se pudo crear archivo de prueba.");
    return;
  }
  fprintf(f, "Semilla v3.0 FAT32 OK\n");
  fclose(f);

  f = fopen(testPath, "r");
  char buf[64] = {};
  if (f) {
    fgets(buf, sizeof(buf), f);
    fclose(f);
  }
  remove(testPath);
  if (strstr(buf, "Semilla v3.0 FAT32 OK")) {
    Serial.println("[TEST] Lectura y escritura verificadas OK -> ¡Tarjeta lista para Semilla v3.0!");
  } else {
    Serial.println("[TEST] ERROR al leer el archivo de prueba.");
  }
}

static void inspectCard() {
  Serial.println("\n[SD] Revisando MicroSD en ranura integrada (CMD=38, CLK=39, D0=40)...");
  if (mountCard(false)) {
    Serial.println("[SD] ¡Tarjeta detectada y montada en FAT32!");
    printCardInfo();
    listRootFiles();
    Serial.println("Comandos: escribe FORMATEAR (borra todo y deja FAT32 limpia), DESMONTAR o REVISAR.");
  }
}

static void formatCardToFat32() {
  Serial.println("\n[SD] INICIANDO FORMATEO A FAT32... (tarda ~10 a 35 s, NO desconectes!)");
  esp_err_t ret = ESP_FAIL;

  if (g_mounted && g_card) {
    esp_vfs_fat_mount_config_t cfg = {};
    cfg.format_if_mount_failed = true;
    cfg.max_files = 5;
    cfg.allocation_unit_size = 32 * 1024;
    ret = esp_vfs_fat_sdcard_format_cfg(MOUNT_POINT, g_card, &cfg);
  } else {
    if (mountCard(true)) {
      ret = ESP_OK;
    }
  }

  if (ret == ESP_OK) {
    Serial.println("[OK] ¡MicroSD formateada a FAT32 limpia con exito!");
    printCardInfo();
    runVerifyTest();
    Serial.println("Para hacer la otra tarjeta (ej. la de 32 GB), escribe DESMONTAR antes de sacarla.");
  } else {
    Serial.printf("[ERROR] Fallo el formateo: %s (0x%x)\n", esp_err_to_name(ret), ret);
  }
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);

  Serial.println("\n==================================================");
  Serial.println("  FORMATEADOR MICROSD FAT32 - ESP32-S3 INTEGRADA");
  Serial.println("  SD_MMC 1-bit: CMD=38 | CLK=39 | D0=40");
  Serial.println("==================================================");

  inspectCard();
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "FORMATEAR") {
      formatCardToFat32();
    } else if (cmd == "REVISAR") {
      inspectCard();
    } else if (cmd == "DESMONTAR") {
      unmountCard();
      Serial.println("Inserta la siguiente MicroSD y escribe REVISAR.");
    } else if (cmd.length() > 0) {
      Serial.println("Comandos validos: REVISAR | FORMATEAR | DESMONTAR");
    }
  }
  delay(20);
}
