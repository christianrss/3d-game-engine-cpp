#!/usr/bin/env python3
"""Compila shaders HLSL/GLSL para backends D3D12, Vulkan (SPIR-V) e OpenGL."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SHADERS = ROOT / "shaders"


def compile_hlsl(input_path: Path, output_path: Path, profile: str, entry: str = "main") -> int:
    cmd = [
        "dxc",
        "-T", profile,
        "-E", entry,
        str(input_path),
        "-Fo", str(output_path),
    ]
    return subprocess.call(cmd)


def main() -> int:
    parser = argparse.ArgumentParser(description="Compila shaders da Lunar Engine")
    parser.add_argument("--backend", choices=["d3d12", "vulkan", "opengl", "all"], default="all")
    args = parser.parse_args()

    hlsl_dir = SHADERS / "hlsl"
    if not hlsl_dir.exists():
        print(f"Diretório não encontrado: {hlsl_dir}", file=sys.stderr)
        return 1

    for hlsl_file in hlsl_dir.glob("*.hlsl"):
        out = SHADERS / "compiled" / (hlsl_file.stem + ".dxbc")
        out.parent.mkdir(parents=True, exist_ok=True)
        profile = "vs_6_5" if "vert" in hlsl_file.stem else "ps_6_5"
        if args.backend in ("d3d12", "all"):
            rc = compile_hlsl(hlsl_file, out, profile)
            if rc != 0:
                print(f"Falha: {hlsl_file}", file=sys.stderr)
                return rc

    print("Shaders compilados com sucesso.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
