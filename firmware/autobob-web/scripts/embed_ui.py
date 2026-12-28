#!/usr/bin/env python3
"""Embed web/index.html into autobob_web/web_ui.h as a PROGMEM string."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "web" / "index.html"
DST = ROOT / "autobob_web" / "web_ui.h"

html = SRC.read_text(encoding="utf-8")
if ")HTML\"" in html:
    raise SystemExit("index.html contains the raw-string terminator )HTML\"")

header = """#pragma once

#include <Arduino.h>

// Generated from web/index.html by scripts/embed_ui.py.
// Arduino IDE users do not need to run the generator; this header is committed.

static const char INDEX_HTML[] PROGMEM = R"HTML(
""" + html + """
)HTML";
"""

DST.write_text(header, encoding="utf-8")
print(f"Wrote {DST} ({len(html)} bytes of HTML)")
