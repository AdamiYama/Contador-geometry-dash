# Regenera src/OverlayHtml.hpp a partir de overlay/overlay.html.
# Uso: python tools/embed_overlay.py
from pathlib import Path

root = Path(__file__).resolve().parent.parent
html = (root / "overlay" / "overlay.html").read_text(encoding="utf-8")
assert ")OVL\"" not in html

# MSVC limita cada literal a ~16 KB, así que se parte en trozos.
chunks = [html[i:i + 8000] for i in range(0, len(html), 8000)]
parts = "\n".join(f'        out += R"OVL({c})OVL";' for c in chunks)
hpp = f"""// Archivo generado por tools/embed_overlay.py - no editar a mano.
#pragma once
#include <string>

namespace overlay_html {{
    inline std::string get() {{
        std::string out;
{parts}
        return out;
    }}
}}
"""
(root / "src" / "OverlayHtml.hpp").write_text(hpp, encoding="utf-8", newline="\n")
print(f"OK: {len(html)} bytes en {len(chunks)} trozos")
