#!/usr/bin/env python3
"""Baixa assets listados em assets/manifest.json (Poly Haven, NASA, etc.)."""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "manifest.json"


def main() -> int:
    if not MANIFEST.exists():
        print(f"Manifest não encontrado: {MANIFEST}", file=sys.stderr)
        return 1

    with MANIFEST.open(encoding="utf-8") as f:
        manifest = json.load(f)

    print("Assets a obter (download manual ou via APIs):")
    for category in ("meshes", "textures", "hdri"):
        for item in manifest.get(category, []):
            print(f"  [{category}] {item['id']}: {item['source']}")
            print(f"           → {item['path']} ({item['license']})")

    print("\nVerifique licenças CC0/CC-BY antes de distribuir.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
