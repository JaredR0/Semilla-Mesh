#!/usr/bin/env python3
"""
Empaqueta Semilla_App/www/ (HTML + CSS + JS + apple-touch-icon.png) en
Semilla_v2_ESPNOW/app_bundle.h (PROGMEM), sin simulador.
"""
import gzip
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
WWW  = ROOT / "Semilla_App" / "www"
OUT  = ROOT / "Semilla_v2_ESPNOW" / "app_bundle.h"

html = (WWW / "index.html").read_text(encoding="utf-8")
css  = (WWW / "styles.css").read_text(encoding="utf-8")
app  = (WWW / "app.js").read_text(encoding="utf-8")
png_bytes = (WWW / "apple-touch-icon.png").read_bytes()

# Inlinear CSS y JS en un solo documento autocontenido 100% offline
html = html.replace('<link rel="stylesheet" href="./styles.css">', f"<style>\n{css}\n</style>")
html = html.replace('<script src="./app.js"></script>', f"<script>\n{app}\n</script>")

# Quitar manifest externo en el bundle embebido (evita 404 innecesario offline)
html = re.sub(r'\s*<link rel="manifest"[^>]*>', '', html)

raw_bytes = html.encode("utf-8")
gz_bytes  = gzip.compress(raw_bytes, compresslevel=9)

def to_hex_lines(buf):
    lines = []
    for i in range(0, len(buf), 16):
        chunk = buf[i:i+16]
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in chunk))
    return ",\n".join(lines)

gz_hex  = to_hex_lines(gz_bytes)
png_hex = to_hex_lines(png_bytes)

header = f"""/* =====================================================================
 *  app_bundle.h  —  Generado automaticamente por Semilla_App/sync_to_esp32.py
 *  NO EDITAR A MANO: edita Semilla_App/www/ y ejecuta sync_to_esp32.py.
 *
 *  Semilla v3.1 (sin simulador + icono PNG iPhone Standalone)
 *  HTML+CSS+JS: {len(raw_bytes)} B -> GZIP: {len(gz_bytes)} B ({100.0*len(gz_bytes)/len(raw_bytes):.1f}%)
 *  Icono PNG iOS: {len(png_bytes)} B
 * ===================================================================== */
#pragma once
#include <Arduino.h>

static const size_t APP_BUNDLE_GZ_LEN = {len(gz_bytes)};
static const uint8_t APP_BUNDLE_GZ[] PROGMEM = {{
{gz_hex}
}};

static const size_t APP_ICON_PNG_LEN = {len(png_bytes)};
static const uint8_t APP_ICON_PNG[] PROGMEM = {{
{png_hex}
}};
"""

OUT.write_text(header, encoding="utf-8")
print(f"[OK] app_bundle.h generado: HTML {len(raw_bytes)} B -> {len(gz_bytes)} B gzip + PNG {len(png_bytes)} B")
