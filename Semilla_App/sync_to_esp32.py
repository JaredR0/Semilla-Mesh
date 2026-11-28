#!/usr/bin/env python3
"""
Empaqueta Semilla_App/www/ (HTML + CSS + JS + SVG icon) en un unico archivo
comprimido con GZIP dentro de Semilla_v2_ESPNOW/app_bundle.h (PROGMEM).

Beneficio:
  - La App se edita limpiamente en Semilla_App/www/ (nunca HTML dentro de C++).
  - El ESP32-S3 sirve la App completa en ~12 KB gzip desde http://192.168.4.1/
    con 100% compatibilidad en iPhone (Safari + Agregar a pantalla de inicio),
    Android y Mac/PC, 100% SIN INTERNET y sin bloqueos HTTPS/Mixed-Content.
"""
import gzip
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
WWW  = ROOT / "Semilla_App" / "www"
OUT  = ROOT / "Semilla_v2_ESPNOW" / "app_bundle.h"

html = (WWW / "index.html").read_text(encoding="utf-8")
css  = (WWW / "styles.css").read_text(encoding="utf-8")
sim  = (WWW / "simulator.js").read_text(encoding="utf-8")
app  = (WWW / "app.js").read_text(encoding="utf-8")

# Inlinear CSS y JS en un solo documento autocontenido 100% offline
html = html.replace('<link rel="stylesheet" href="./styles.css">', f"<style>\n{css}\n</style>")
html = html.replace('<script src="./simulator.js"></script>', f"<script>\n{sim}\n</script>")
html = html.replace('<script src="./app.js"></script>', f"<script>\n{app}\n</script>")

# Quitar manifest externo en el bundle embebido (para evitar 404 innecesario en offline)
html = re.sub(r'\s*<link rel="manifest"[^>]*>', '', html)

raw_bytes = html.encode("utf-8")
gz_bytes  = gzip.compress(raw_bytes, compresslevel=9)

hex_lines = []
for i in range(0, len(gz_bytes), 16):
    chunk = gz_bytes[i:i+16]
    hex_lines.append("  " + ", ".join(f"0x{b:02X}" for b in chunk))

hex_body = ",\n".join(hex_lines)

header = f"""/* =====================================================================
 *  app_bundle.h  —  Generado automaticamente por Semilla_App/sync_to_esp32.py
 *  NO EDITAR A MANO: edita Semilla_App/www/ y ejecuta sync_to_esp32.py.
 *
 *  Original: {len(raw_bytes)} bytes -> GZIP: {len(gz_bytes)} bytes ({100.0*len(gz_bytes)/len(raw_bytes):.1f}%)
 *  Sirve la App completa en http://192.168.4.1/ para iPhone/Android
 *  100% SIN INTERNET y sin errores HTTPS Mixed-Content.
 * ===================================================================== */
#pragma once
#include <Arduino.h>

static const size_t APP_BUNDLE_GZ_LEN = {len(gz_bytes)};
static const uint8_t APP_BUNDLE_GZ[] PROGMEM = {{
{hex_body}
}};
"""

OUT.write_text(header, encoding="utf-8")
print(f"[OK] app_bundle.h generado: {len(raw_bytes)} B -> {len(gz_bytes)} B gzip ({OUT})")
