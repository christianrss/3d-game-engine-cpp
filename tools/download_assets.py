#!/usr/bin/env python3
"""Baixa assets listados em assets/manifest.json (Poly Haven API, URLs diretas, glTF procedural)."""

from __future__ import annotations

import argparse
import base64
import json
import math
import struct
import sys
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "manifest.json"
POLYHAVEN_API = "https://api.polyhaven.com/files"


def log(msg: str) -> None:
    print(msg, flush=True)


def download_url(url: str, dest: Path, dry_run: bool = False) -> bool:
    if dest.exists() and dest.stat().st_size > 0:
        log(f"  [skip] {dest.relative_to(ROOT)}")
        return True
    if dry_run:
        log(f"  [dry-run] {url} -> {dest}")
        return True
    dest.parent.mkdir(parents=True, exist_ok=True)
    log(f"  [download] {dest.relative_to(ROOT)}")
    req = urllib.request.Request(url, headers={"User-Agent": "MoonOpsAssetDownloader/1.0"})
    with urllib.request.urlopen(req, timeout=120) as resp:
        dest.write_bytes(resp.read())
    return True


POLYHAVEN_MAP_ALIASES = {
    "diff": ["Diffuse", "diff", "diffuse"],
    "nor_gl": ["nor_gl", "NormalGL"],
    "rough": ["Rough", "rough", "roughness"],
    "hdri": ["hdri", "HDR"],
}


def polyhaven_url(asset_id: str, map_name: str, resolution: str) -> str | None:
    api_url = f"{POLYHAVEN_API}/{asset_id}"
    req = urllib.request.Request(api_url, headers={"User-Agent": "MoonOpsAssetDownloader/1.0"})
    with urllib.request.urlopen(req, timeout=60) as resp:
        data = json.loads(resp.read().decode())

    candidates = POLYHAVEN_MAP_ALIASES.get(map_name, [map_name])
    preferred_ext = ("hdr",) if map_name == "hdri" else ("jpg", "png", "exr", "hdr")
    for key in candidates:
        entry = data.get(key, {})
        res_entry = entry.get(resolution, {})
        for ext in preferred_ext:
            if ext in res_entry:
                return res_entry[ext]["url"]
    return None


def download_polyhaven(item: dict, dry_run: bool) -> None:
    asset_id = item["polyhaven_id"]
    out_dir = ROOT / item["path"]
    resolution = item.get("resolution", "2k")
    for map_name in item.get("maps", ["hdr"]):
        if map_name == "hdr" or str(item.get("path", "")).endswith(".hdr"):
            url = polyhaven_url(asset_id, "hdri", resolution)
            dest = ROOT / item["path"]
        else:
            url = polyhaven_url(asset_id, map_name, resolution)
            dest = out_dir / f"{map_name}_{resolution}.jpg"
        if not url:
            log(f"  [warn] mapa '{map_name}' não encontrado em Poly Haven '{asset_id}'")
            continue
        if dest.exists() and (map_name == "hdr" or str(dest).endswith(".hdr")):
            header = dest.read_bytes()[:10]
            if not header.startswith(b"#?RADIANCE") and not header.startswith(b"#?RGBE"):
                dest.unlink(missing_ok=True)
                log(f"  [fix] HDR inválido, baixando novamente: {dest.name}")
        download_url(url, dest, dry_run)


def write_bin(path: Path, data: bytes, dry_run: bool) -> str:
    if dry_run:
        return "mesh.bin"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return path.name


def pack_vertices(vertices: list[tuple]) -> bytes:
    buf = bytearray()
    for px, py, pz, nx, ny, nz, u, v in vertices:
        buf.extend(struct.pack("<3f3f2f", px, py, pz, nx, ny, nz, u, v))
    return bytes(buf)


def pack_indices(indices: list[int]) -> bytes:
    return struct.pack(f"<{len(indices)}I", *indices)


def save_gltf(gltf_path: Path, gltf: dict, bin_data: bytes, dry_run: bool) -> None:
    if dry_run:
        log(f"  [dry-run] glTF -> {gltf_path.relative_to(ROOT)}")
        return
    gltf_path.parent.mkdir(parents=True, exist_ok=True)
    bin_name = gltf_path.stem + ".bin"
    (gltf_path.parent / bin_name).write_bytes(bin_data)
    gltf["buffers"][0]["uri"] = bin_name
    gltf_path.write_text(json.dumps(gltf, indent=2), encoding="utf-8")
    log(f"  [gltf] {gltf_path.relative_to(ROOT)}")


def generate_plane(size_x: float, size_z: float, subdivisions: int) -> tuple[list, list]:
    verts: list[tuple] = []
    indices: list[int] = []
    half_x = size_x * 0.5
    half_z = size_z * 0.5
    for z in range(subdivisions + 1):
        for x in range(subdivisions + 1):
            u = x / subdivisions
            v = z / subdivisions
            px = -half_x + u * size_x
            pz = -half_z + v * size_z
            noise = math.sin(px * 0.08) * math.cos(pz * 0.06) * 0.4
            verts.append((px, noise, pz, 0.0, 1.0, 0.0, u * 16.0, v * 16.0))
    for z in range(subdivisions):
        for x in range(subdivisions):
            i0 = z * (subdivisions + 1) + x
            i1 = i0 + 1
            i2 = i0 + subdivisions + 1
            i3 = i2 + 1
            indices.extend([i0, i2, i1, i1, i2, i3])
    return verts, indices


def generate_sphere(radius: float, segments: int, rings: int) -> tuple[list, list]:
    verts: list[tuple] = []
    indices: list[int] = []
    for ring in range(rings + 1):
        v = ring / rings
        theta = v * math.pi
        sin_t = math.sin(theta)
        cos_t = math.cos(theta)
        for seg in range(segments + 1):
            u = seg / segments
            phi = u * 2.0 * math.pi
            sin_p = math.sin(phi)
            cos_p = math.cos(phi)
            nx = sin_t * cos_p
            ny = cos_t
            nz = sin_t * sin_p
            px = nx * radius
            py = ny * radius
            pz = nz * radius
            verts.append((px, py, pz, nx, ny, nz, u, v))
    for ring in range(rings):
        for seg in range(segments):
            i0 = ring * (segments + 1) + seg
            i1 = i0 + 1
            i2 = i0 + segments + 1
            i3 = i2 + 1
            indices.extend([i0, i2, i1, i1, i2, i3])
    return verts, indices


def generate_lander() -> tuple[list, list]:
    boxes = [
        ((-0.6, 0.3, -0.6), (0.6, 0.8, 0.6)),
        ((-0.3, 0.8, -0.3), (0.3, 1.4, 0.3)),
        ((-1.0, 0.0, -1.0), (-0.7, 0.3, -0.7)),
        ((0.7, 0.0, -1.0), (1.0, 0.3, -0.7)),
        ((-1.0, 0.0, 0.7), (-0.7, 0.3, 1.0)),
        ((0.7, 0.0, 0.7), (1.0, 0.3, 1.0)),
    ]
    verts: list[tuple] = []
    indices: list[int] = []
    faces = [
        (0, 0, 1, 0, 1, 1, 1, 0, 1),
        (1, 0, 1, 1, 1, 1, 0, 0, 1),
        (0, 0, 0, 1, 0, 0, 1, 1, 0),
        (0, 0, 0, 1, 1, 0, 0, 1, 0),
        (0, 1, 0, 0, 1, 1, 1, 1, 1),
        (0, 1, 0, 1, 1, 1, 1, 1, 0),
        (0, 0, 0, 0, 0, 1, 0, 1, 1),
        (0, 0, 0, 0, 1, 1, 0, 1, 0),
        (1, 0, 0, 1, 1, 0, 1, 1, 1),
        (1, 0, 0, 1, 1, 1, 1, 0, 1),
        (0, 0, 0, 1, 0, 0, 1, 0, 1),
        (0, 0, 0, 1, 0, 1, 0, 0, 1),
    ]
    for (mn, mx) in boxes:
        base = len(verts)
        corners = [
            (mn[0], mn[1], mn[2]), (mx[0], mn[1], mn[2]), (mx[0], mx[1], mn[2]), (mn[0], mx[1], mn[2]),
            (mn[0], mn[1], mx[2]), (mx[0], mn[1], mx[2]), (mx[0], mx[1], mx[2]), (mn[0], mx[1], mx[2]),
        ]
        for c in corners:
            verts.append((*c, 0.0, 1.0, 0.0, 0.0, 0.0))
        for f in faces:
            indices.extend([base + f[0], base + f[1], base + f[2]])
    return verts, indices


def generate_weapon() -> tuple[list, list]:
    boxes = [
        ((-0.05, -0.05, -0.2), (0.05, 0.05, 0.3)),
        ((-0.04, -0.08, 0.1), (0.04, 0.0, 0.35)),
        ((-0.03, -0.03, -0.35), (0.03, 0.03, -0.2)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_lander_from_boxes(boxes: list) -> tuple[list, list]:
    verts: list[tuple] = []
    indices: list[int] = []
    faces = [
        (0, 0, 1, 0, 1, 1, 1, 0, 1), (1, 0, 1, 1, 1, 1, 0, 0, 1),
        (0, 0, 0, 1, 0, 0, 1, 1, 0), (0, 0, 0, 1, 1, 0, 0, 1, 0),
        (0, 1, 0, 0, 1, 1, 1, 1, 1), (0, 1, 0, 1, 1, 1, 1, 1, 0),
        (0, 0, 0, 0, 0, 1, 0, 1, 1), (0, 0, 0, 0, 1, 1, 0, 1, 0),
        (1, 0, 0, 1, 1, 0, 1, 1, 1), (1, 0, 0, 1, 1, 1, 1, 0, 1),
        (0, 0, 0, 1, 0, 0, 1, 0, 1), (0, 0, 0, 1, 0, 1, 0, 0, 1),
    ]
    for (mn, mx) in boxes:
        base = len(verts)
        corners = [
            (mn[0], mn[1], mn[2]), (mx[0], mn[1], mn[2]), (mx[0], mx[1], mn[2]), (mn[0], mx[1], mn[2]),
            (mn[0], mn[1], mx[2]), (mx[0], mn[1], mx[2]), (mx[0], mx[1], mx[2]), (mn[0], mx[1], mx[2]),
        ]
        for c in corners:
            verts.append((*c, 0.0, 1.0, 0.0, 0.0, 0.0))
        for f in faces:
            indices.extend([base + f[0], base + f[1], base + f[2]])
    return verts, indices


def build_gltf(vertices: list, indices: list, material: dict | None = None) -> tuple[dict, bytes]:
    v_bytes = pack_vertices(vertices)
    i_bytes = pack_indices(indices)
    bin_data = v_bytes + i_bytes
    mat = {
        "pbrMetallicRoughness": {
            "baseColorFactor": material.get("baseColor", [1, 1, 1, 1]) if material else [1, 1, 1, 1],
            "metallicFactor": material.get("metallic", 0.0) if material else 0.0,
            "roughnessFactor": material.get("roughness", 0.8) if material else 0.8,
        }
    }
    if material and "albedo" in material:
        mat["pbrMetallicRoughness"]["baseColorTexture"] = {"index": 0}
    gltf = {
        "asset": {"version": "2.0", "generator": "MoonOps download_assets.py"},
        "buffers": [{"byteLength": len(bin_data)}],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": len(v_bytes), "byteStride": 32, "target": 34962},
            {"buffer": 0, "byteOffset": len(v_bytes), "byteLength": len(i_bytes), "target": 34963},
        ],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": len(vertices), "type": "VEC3",
             "byteOffset": 0, "min": [-200, -1, -200], "max": [200, 2, 200]},
            {"bufferView": 0, "componentType": 5126, "count": len(vertices), "type": "VEC3", "byteOffset": 12},
            {"bufferView": 0, "componentType": 5126, "count": len(vertices), "type": "VEC2", "byteOffset": 24},
            {"bufferView": 1, "componentType": 5125, "count": len(indices), "type": "SCALAR"},
        ],
        "materials": [mat],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
                                    "indices": 3, "material": 0}]}],
        "nodes": [{"mesh": 0}],
        "scenes": [{"nodes": [0]}],
        "scene": 0,
    }
    if material and "albedo" in material:
        albedo_rel = material["albedo"].replace("\\", "/")
        gltf["images"] = [{"uri": str(Path(albedo_rel).as_posix())}]
        gltf["textures"] = [{"source": 0}]
    return gltf, bin_data


def generate_mesh(item: dict, dry_run: bool) -> None:
    gen = item.get("generator")
    path = ROOT / item["path"]
    material = None
    if item.get("albedo"):
        material = {
            "albedo": item["albedo"],
            "metallic": item.get("metallic", 0.0),
            "roughness": item.get("roughness", 0.8),
        }
    if gen == "plane":
        sx, sz = item.get("size", [200.0, 200.0])
        subdiv = item.get("subdivisions", 64)
        verts, indices = generate_plane(sx, sz, subdiv)
    elif gen == "sphere":
        verts, indices = generate_sphere(item.get("radius", 1.0), item.get("segments", 48), item.get("rings", 32))
    elif gen == "lander":
        verts, indices = generate_lander()
        material = {"baseColor": [0.75, 0.75, 0.78, 1.0], "metallic": 0.6, "roughness": 0.35}
    elif gen == "weapon":
        verts, indices = generate_weapon()
        material = {"baseColor": [0.2, 0.2, 0.22, 1.0], "metallic": 0.4, "roughness": 0.5}
    else:
        log(f"  [warn] gerador desconhecido: {gen}")
        return
    gltf, bin_data = build_gltf(verts, indices, material)
    save_gltf(path, gltf, bin_data, dry_run)


def write_material(item: dict, dry_run: bool) -> None:
    path = ROOT / item["path"]
    tex_dir = Path(item["texture_dir"])
    resolution = "2k"
    mat = {
        "albedo": str((tex_dir / f"diff_{resolution}.jpg").as_posix()),
        "normal": str((tex_dir / f"nor_gl_{resolution}.jpg").as_posix()),
        "metallicRoughness": str((tex_dir / f"rough_{resolution}.jpg").as_posix()),
        "metallic": item.get("metallic", 0.0),
        "roughness": item.get("roughness", 0.9),
    }
    if dry_run:
        log(f"  [dry-run] material -> {path.relative_to(ROOT)}")
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(mat, indent=2), encoding="utf-8")
    log(f"  [material] {path.relative_to(ROOT)}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Baixa assets Moon Ops")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()

    if not MANIFEST.exists():
        print(f"Manifest não encontrado: {MANIFEST}", file=sys.stderr)
        return 1

    with MANIFEST.open(encoding="utf-8") as f:
        manifest = json.load(f)

    log("=== Moon Ops — download de assets ===")

    for item in manifest.get("textures", []):
        log(f"[textures] {item['id']}")
        if "polyhaven_id" in item:
            try:
                download_polyhaven(item, args.dry_run)
            except urllib.error.URLError as e:
                log(f"  [erro] Poly Haven: {e}")
        elif "url" in item:
            download_url(item["url"], ROOT / item["path"], args.dry_run)

    for item in manifest.get("hdri", []):
        log(f"[hdri] {item['id']}")
        try:
            download_polyhaven({**item, "maps": ["hdri"]}, args.dry_run)
        except urllib.error.URLError as e:
            log(f"  [erro] Poly Haven HDR: {e}")

    for item in manifest.get("materials", []):
        log(f"[materials] {item['id']}")
        write_material(item, args.dry_run)

    for item in manifest.get("meshes", []):
        log(f"[meshes] {item['id']}")
        generate_mesh(item, args.dry_run)

    log("\nConcluído. Verifique licenças CC0/CC-BY antes de distribuir.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
