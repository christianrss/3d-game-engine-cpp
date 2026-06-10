#!/usr/bin/env python3
"""Baixa assets listados em assets/manifest.json (Poly Haven API, URLs diretas, glTF procedural)."""

from __future__ import annotations

import argparse
import base64
import json
import math
import random
import struct
import sys
import urllib.error
import urllib.request
import wave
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


def terrain_height(px: float, pz: float) -> float:
    return (
        math.sin(px * 0.12) * math.cos(pz * 0.10) * 1.2
        + math.sin(px * 0.31 + 1.1) * math.cos(pz * 0.27 + 0.4) * 0.55
        + math.sin(px * 0.07) * math.sin(pz * 0.09) * 0.35
        + math.sin(px * 0.55 + pz * 0.41) * 0.18
    )


def generate_plane(size_x: float, size_z: float, subdivisions: int) -> tuple[list, list]:
    verts: list[tuple] = []
    indices: list[int] = []
    half_x = size_x * 0.5
    half_z = size_z * 0.5
    cell_x = size_x / subdivisions
    cell_z = size_z / subdivisions
    grid: list[tuple[float, float, float]] = []
    for z in range(subdivisions + 1):
        for x in range(subdivisions + 1):
            u = x / subdivisions
            v = z / subdivisions
            px = -half_x + u * size_x
            pz = -half_z + v * size_z
            py = terrain_height(px, pz)
            grid.append((px, py, pz))
    for z in range(subdivisions + 1):
        for x in range(subdivisions + 1):
            idx = z * (subdivisions + 1) + x
            px, py, pz = grid[idx]
            u = x / subdivisions
            v = z / subdivisions
            h_l = terrain_height(px - cell_x, pz)
            h_r = terrain_height(px + cell_x, pz)
            h_d = terrain_height(px, pz - cell_z)
            h_u = terrain_height(px, pz + cell_z)
            nx = h_l - h_r
            ny = 2.0 * min(cell_x, cell_z)
            nz = h_d - h_u
            length = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
            verts.append((px, py, pz, nx / length, ny / length, nz / length, u * 24.0, v * 24.0))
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
    return generate_lander_from_boxes(boxes)


def generate_weapon() -> tuple[list, list]:
    boxes = [
        ((-0.05, -0.05, -0.2), (0.05, 0.05, 0.3)),
        ((-0.04, -0.08, 0.1), (0.04, 0.0, 0.35)),
        ((-0.03, -0.03, -0.35), (0.03, 0.03, -0.2)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_laser_weapon() -> tuple[list, list]:
    boxes = [
        ((0.01, -0.19, -0.1), (0.13, 0.17, 0.06)),
        ((0.03, -0.41, -0.05), (0.13, -0.31, 0.04)),
        ((0.0, -0.11, -0.58), (0.44, -0.01, -0.34)),
        ((0.44, -0.1, -0.59), (0.58, -0.0, -0.33)),
        ((0.58, -0.08, -0.59), (0.64, -0.0, -0.33)),
        ((0.22, -0.06, -0.42), (0.27, -0.01, -0.24)),
        ((0.1, -0.07, -0.22), (0.15, -0.0, -0.17)),
        ((0.29, -0.05, -0.54), (0.39, -0.01, -0.52)),
        ((0.14, 0.0, -0.36), (0.18, 0.03, -0.24)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_drone() -> tuple[list, list]:
    boxes = [
        ((-0.32, -0.12, -0.32), (0.32, 0.12, 0.32)),
        ((-0.12, 0.02, 0.18), (0.12, 0.16, 0.38)),
        ((-0.05, 0.08, 0.34), (0.05, 0.14, 0.42)),
        ((0.48, 0.05, 0.48), (0.92, 0.11, 0.56)),
        ((-0.92, 0.05, 0.48), (-0.48, 0.11, 0.56)),
        ((0.48, 0.05, -0.56), (0.92, 0.11, -0.48)),
        ((-0.92, 0.05, -0.56), (-0.48, 0.11, -0.48)),
        ((0.48, 0.16, 0.48), (0.78, 0.19, 0.78)),
        ((-0.78, 0.16, 0.48), (-0.48, 0.19, 0.78)),
        ((0.48, 0.16, -0.78), (0.78, 0.19, -0.48)),
        ((-0.78, 0.16, -0.78), (-0.48, 0.19, -0.48)),
        ((0.70, 0.11, 0.50), (0.74, 0.15, 0.54)),
        ((-0.74, 0.11, 0.50), (-0.70, 0.15, 0.54)),
        ((0.70, 0.11, -0.54), (0.74, 0.15, -0.50)),
        ((-0.74, 0.11, -0.54), (-0.70, 0.15, -0.50)),
        ((-0.07, -0.16, -0.07), (0.07, -0.09, 0.07)),
        ((-0.04, -0.04, -0.42), (0.04, 0.04, -0.28)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_fps_arm() -> tuple[list, list]:
    boxes = [
        ((0.02, -0.20, -0.10), (0.14, 0.18, 0.07)),
        ((0.04, -0.42, -0.05), (0.14, -0.30, 0.05)),
        ((0.06, -0.30, -0.04), (0.12, -0.22, 0.06)),
        ((0.00, -0.12, -0.60), (0.46, -0.01, -0.33)),
        ((0.46, -0.11, -0.61), (0.60, 0.01, -0.32)),
        ((0.60, -0.09, -0.61), (0.66, 0.01, -0.32)),
        ((0.24, -0.07, -0.44), (0.29, -0.01, -0.22)),
        ((0.11, -0.08, -0.24), (0.16, -0.01, -0.16)),
        ((0.30, -0.05, -0.56), (0.40, -0.01, -0.50)),
        ((0.15, 0.01, -0.38), (0.19, 0.04, -0.24)),
        ((0.08, -0.06, -0.18), (0.12, -0.02, -0.12)),
        ((-0.07, -0.19, -0.09), (0.03, 0.03, 0.03)),
        ((-0.05, -0.30, -0.05), (0.01, -0.10, 0.05)),
        ((0.18, -0.04, -0.30), (0.22, 0.02, -0.26)),
        ((0.04, -0.14, -0.08), (0.08, -0.10, -0.04)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_bunker() -> tuple[list, list]:
    boxes = [
        ((-2.8, 0.0, -2.2), (2.8, 1.3, 2.2)),
        ((-2.4, 1.3, -1.8), (2.4, 2.1, 1.8)),
        ((-0.7, 0.9, 1.6), (0.7, 1.5, 2.3)),
        ((-3.0, 0.0, -2.5), (-1.6, 0.55, -1.1)),
        ((1.6, 0.0, -2.5), (3.0, 0.55, -1.1)),
        ((-3.0, 0.0, 1.1), (-1.6, 0.55, 2.5)),
        ((1.6, 0.0, 1.1), (3.0, 0.55, 2.5)),
        ((-0.25, 2.1, -0.25), (0.25, 2.6, 0.25)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_barrier() -> tuple[list, list]:
    boxes = [
        ((-1.1, 0.0, -0.38), (1.1, 0.18, 0.38)),
        ((-0.95, 0.18, -0.32), (0.95, 0.58, 0.32)),
        ((-0.65, 0.58, -0.24), (0.65, 1.0, 0.24)),
        ((-0.35, 1.0, -0.16), (0.35, 1.15, 0.16)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_antenna() -> tuple[list, list]:
    boxes = [
        ((-0.1, 0.0, -0.1), (0.1, 5.2, 0.1)),
        ((-0.9, 4.8, -0.9), (0.9, 5.0, 0.9)),
        ((-0.02, 5.0, -0.65), (0.02, 5.18, 0.65)),
        ((-0.35, 5.5, -0.1), (0.35, 5.65, 0.1)),
        ((-1.4, 0.0, -1.4), (1.4, 0.25, 1.4)),
        ((-0.6, 0.25, -0.6), (0.6, 0.45, 0.6)),
        ((-0.15, 5.65, -0.15), (0.15, 5.85, 0.15)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_rock() -> tuple[list, list]:
    return generate_sphere(0.85, 12, 9)


def generate_pebble() -> tuple[list, list]:
    return generate_sphere(0.25, 8, 6)


def generate_granite_rock() -> tuple[list, list]:
    return generate_sphere(0.55, 14, 10)


def generate_split_rock() -> tuple[list, list]:
    return generate_sphere(0.4, 10, 8)


def generate_explosive_rock() -> tuple[list, list]:
    return generate_sphere(0.45, 12, 9)


def generate_colored_block(color: tuple, size: float = 1.0) -> tuple[list, list]:
    verts, indices = generate_lander_from_boxes([((-size * 0.5, 0.0, -size * 0.5), (size * 0.5, size, size * 0.5))])
    return verts, indices


def generate_barrel_shape() -> tuple[list, list]:
    boxes = [
        ((-0.35, 0.0, -0.35), (0.35, 0.9, 0.35)),
        ((-0.38, 0.15, -0.38), (0.38, 0.2, 0.38)),
        ((-0.38, 0.65, -0.38), (0.38, 0.7, 0.38)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_target_dummy() -> tuple[list, list]:
    boxes = [
        ((-0.15, 0.0, -0.08), (0.15, 0.6, 0.08)),
        ((-0.35, 0.55, -0.05), (0.35, 0.65, 0.05)),
        ((-0.08, 0.6, -0.08), (0.08, 1.4, 0.08)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_ground_plane_mesh() -> tuple[list, list]:
    return generate_plane(40.0, 40.0, 4)


def generate_relay_tower() -> tuple[list, list]:
    boxes = [
        ((-1.2, 0.0, -1.2), (1.2, 0.3, 1.2)),
        ((-0.18, 0.3, -0.18), (0.18, 3.9, 0.18)),
        ((-0.8, 3.7, -0.8), (0.8, 3.78, 0.8)),
        ((-0.25, 4.0, -0.25), (0.25, 4.5, 0.25)),
        ((0.45, 2.5, -0.04), (0.53, 4.7, 0.04)),
        ((-0.53, 2.5, -0.04), (-0.45, 4.7, 0.04)),
        ((-0.04, 2.5, 0.45), (0.04, 4.7, 0.53)),
        ((-0.04, 2.5, -0.53), (0.04, 4.7, -0.45)),
    ]
    return generate_lander_from_boxes(boxes)


def generate_crate() -> tuple[list, list]:
    return generate_lander_from_boxes([((-0.45, 0.0, -0.45), (0.45, 0.9, 0.45))])


def add_box(verts: list, indices: list, mn: tuple, mx: tuple) -> None:
    x0, y0, z0 = mn
    x1, y1, z1 = mx
    faces = [
        ((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), (0.0, 0.0, 1.0)),
        ((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (0.0, 0.0, -1.0)),
        ((x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (0.0, 1.0, 0.0)),
        ((x0, y0, z1), (x1, y0, z1), (x1, y0, z0), (x0, y0, z0), (0.0, -1.0, 0.0)),
        ((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (1.0, 0.0, 0.0)),
        ((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), (-1.0, 0.0, 0.0)),
    ]
    for face in faces:
        corners = face[:4]
        nx, ny, nz = face[4]
        base = len(verts)
        for px, py, pz in corners:
            verts.append((px, py, pz, nx, ny, nz, 0.0, 0.0))
        indices.extend([base, base + 1, base + 2, base, base + 2, base + 3])


def generate_lander_from_boxes(boxes: list) -> tuple[list, list]:
    verts: list[tuple] = []
    indices: list[int] = []
    for mn, mx in boxes:
        add_box(verts, indices, mn, mx)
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
    elif gen == "laser_weapon":
        verts, indices = generate_laser_weapon()
        material = {"baseColor": [0.12, 0.14, 0.18, 1.0], "metallic": 0.75, "roughness": 0.22}
    elif gen == "drone":
        verts, indices = generate_drone()
        material = {"baseColor": [0.55, 0.14, 0.12, 1.0], "metallic": 0.65, "roughness": 0.32}
    elif gen == "fps_arm":
        verts, indices = generate_fps_arm()
        material = {"baseColor": [0.55, 0.58, 0.62, 1.0], "metallic": 0.35, "roughness": 0.45}
    elif gen == "rock":
        verts, indices = generate_rock()
        material = {"baseColor": [0.38, 0.35, 0.32, 1.0], "metallic": 0.05, "roughness": 0.88}
    elif gen == "pebble":
        verts, indices = generate_pebble()
        material = {"baseColor": [0.42, 0.4, 0.38, 1.0], "metallic": 0.05, "roughness": 0.9}
    elif gen == "granite":
        verts, indices = generate_granite_rock()
        material = {"baseColor": [0.35, 0.34, 0.33, 1.0], "metallic": 0.08, "roughness": 0.85}
    elif gen == "split_rock":
        verts, indices = generate_split_rock()
        material = {"baseColor": [0.4, 0.38, 0.35, 1.0], "metallic": 0.05, "roughness": 0.88}
    elif gen == "explosive_rock":
        verts, indices = generate_explosive_rock()
        material = {"baseColor": [0.55, 0.25, 0.15, 1.0], "metallic": 0.2, "roughness": 0.6}
    elif gen == "block_stone":
        verts, indices = generate_colored_block((0.5, 0.48, 0.45))
        material = {"baseColor": [0.5, 0.48, 0.45, 1.0], "metallic": 0.05, "roughness": 0.85}
    elif gen == "block_wood":
        verts, indices = generate_colored_block((0.55, 0.4, 0.25))
        material = {"baseColor": [0.55, 0.4, 0.25, 1.0], "metallic": 0.0, "roughness": 0.75}
    elif gen == "block_glass":
        verts, indices = generate_colored_block((0.7, 0.85, 0.95))
        material = {"baseColor": [0.7, 0.85, 0.95, 0.7], "metallic": 0.0, "roughness": 0.15}
    elif gen == "barrel":
        verts, indices = generate_barrel_shape()
        material = {"baseColor": [0.6, 0.2, 0.15, 1.0], "metallic": 0.3, "roughness": 0.5}
    elif gen == "target_dummy":
        verts, indices = generate_target_dummy()
        material = {"baseColor": [0.85, 0.75, 0.65, 1.0], "metallic": 0.0, "roughness": 0.7}
    elif gen == "ground_plane":
        verts, indices = generate_ground_plane_mesh()
        material = {"baseColor": [0.45, 0.42, 0.38, 1.0], "metallic": 0.0, "roughness": 0.92}
    elif gen == "relay_tower":
        verts, indices = generate_relay_tower()
        material = {"baseColor": [0.62, 0.64, 0.68, 1.0], "metallic": 0.7, "roughness": 0.38}
    elif gen == "crate":
        verts, indices = generate_crate()
        material = {"baseColor": [0.48, 0.52, 0.38, 1.0], "metallic": 0.2, "roughness": 0.65}
    elif gen == "bunker":
        verts, indices = generate_bunker()
        material = {"baseColor": [0.42, 0.44, 0.46, 1.0], "metallic": 0.15, "roughness": 0.82}
    elif gen == "barrier":
        verts, indices = generate_barrier()
        material = {"baseColor": [0.55, 0.56, 0.58, 1.0], "metallic": 0.1, "roughness": 0.78}
    elif gen == "antenna":
        verts, indices = generate_antenna()
        material = {"baseColor": [0.58, 0.60, 0.64, 1.0], "metallic": 0.72, "roughness": 0.35}
    else:
        log(f"  [warn] gerador desconhecido: {gen}")
        return
    gltf, bin_data = build_gltf(verts, indices, material)
    save_gltf(path, gltf, bin_data, dry_run)


def synthesize_samples(profile: str, duration: float, sample_rate: int = 44100) -> list[float]:
    count = int(duration * sample_rate)
    rng = random.Random(42)
    samples: list[float] = []
    for i in range(count):
        t = i / count
        env = math.exp(-t * {"laser_shot": 10.0, "laser_impact": 14.0, "footstep": 8.0,
                             "reload": 5.0, "gunshot": 12.0, "rock_throw": 9.0,
                             "rock_impact_heavy": 7.0, "rock_impact_light": 12.0,
                             "structure_collapse": 4.0, "target_hit": 10.0}.get(profile, 8.0))
        noise = (rng.random() * 2.0 - 1.0)
        if profile == "laser_shot":
            freq = 1400.0 - 900.0 * t
            tone = math.sin(2.0 * math.pi * freq * i / sample_rate)
            sample = (tone * 0.45 + noise * 0.25) * env * 0.55
        elif profile == "laser_impact":
            freq = 900.0 - 650.0 * t
            tone = math.sin(2.0 * math.pi * freq * i / sample_rate)
            sample = (tone * 0.3 + noise * 0.5) * env * 0.5
        elif profile == "footstep":
            thump = math.sin(2.0 * math.pi * (95.0 - 45.0 * t) * i / sample_rate)
            sample = (thump * 0.55 + noise * 0.35) * env * 0.42
        elif profile == "reload":
            click = math.sin(2.0 * math.pi * (280.0 - 120.0 * t) * i / sample_rate)
            clack = 1.0 if 0.35 < t < 0.38 or 0.72 < t < 0.75 else 0.0
            sample = (click * 0.35 + noise * 0.2 + clack * noise * 0.6) * env * 0.48
        elif profile == "rock_throw":
            freq = 180.0 - 80.0 * t
            tone = math.sin(2.0 * math.pi * freq * i / sample_rate)
            sample = (tone * 0.25 + noise * 0.35) * env * 0.5
        elif profile == "rock_impact_heavy":
            thump = math.sin(2.0 * math.pi * (60.0 - 30.0 * t) * i / sample_rate)
            sample = (thump * 0.65 + noise * 0.45) * env * 0.7
        elif profile == "rock_impact_light":
            thump = math.sin(2.0 * math.pi * (120.0 - 60.0 * t) * i / sample_rate)
            sample = (thump * 0.4 + noise * 0.35) * env * 0.45
        elif profile == "structure_collapse":
            thump = math.sin(2.0 * math.pi * (45.0 - 20.0 * t) * i / sample_rate)
            sample = (thump * 0.5 + noise * 0.6) * env * 0.65
        elif profile == "target_hit":
            freq = 350.0 - 200.0 * t
            tone = math.sin(2.0 * math.pi * freq * i / sample_rate)
            sample = (tone * 0.35 + noise * 0.4) * env * 0.55
        else:
            freq = 200.0 - 130.0 * t
            tone = math.sin(2.0 * math.pi * freq * i / sample_rate)
            sample = (tone * 0.4 + noise * 0.55) * env * 0.6
        samples.append(max(-1.0, min(1.0, sample)))
    return samples


def write_wav(path: Path, profile: str, duration: float, dry_run: bool) -> None:
    if dry_run:
        log(f"  [dry-run] wav -> {path.relative_to(ROOT)}")
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    samples = synthesize_samples(profile, duration)
    with wave.open(str(path), "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(44100)
        frames = b"".join(struct.pack("<h", int(s * 32767)) for s in samples)
        wf.writeframes(frames)
    log(f"  [audio] {path.relative_to(ROOT)}")


def generate_audio(item: dict, dry_run: bool) -> None:
    write_wav(ROOT / item["path"], item["profile"], item.get("duration", 0.1), dry_run)


def parse_mtl_map(mtl_text: str) -> str | None:
    for line in mtl_text.splitlines():
        parts = line.strip().split()
        if len(parts) >= 2 and parts[0] == "map_Kd":
            return parts[1]
    return None


def triangulate_face(indices: list[int]) -> list[tuple[int, int, int]]:
    if len(indices) < 3:
        return []
    tris: list[tuple[int, int, int]] = []
    for i in range(1, len(indices) - 1):
        tris.append((indices[0], indices[i], indices[i + 1]))
    return tris


def load_obj_mesh(obj_text: str) -> tuple[list[tuple], list[int]]:
    positions: list[tuple[float, float, float]] = []
    normals: list[tuple[float, float, float]] = []
    uvs: list[tuple[float, float]] = []
    verts: list[tuple] = []
    indices: list[int] = []
    vert_map: dict[tuple, int] = {}

    def parse_idx(value: str, size: int) -> int:
        idx = int(value)
        if idx > 0:
            return idx - 1
        return size + idx

    def get_vert(pi: int, ti: int | None, ni: int | None) -> int:
        key = (pi, ti, ni)
        if key in vert_map:
            return vert_map[key]
        px, py, pz = positions[pi]
        if ni is not None and 0 <= ni < len(normals):
            nx, ny, nz = normals[ni]
        else:
            nx, ny, nz = 0.0, 1.0, 0.0
        u, v = uvs[ti] if ti is not None and 0 <= ti < len(uvs) else (0.0, 0.0)
        vert_map[key] = len(verts)
        verts.append((px, py, pz, nx, ny, nz, u, v))
        return vert_map[key]

    for raw in obj_text.splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        tag = parts[0]
        if tag == "v" and len(parts) >= 4:
            positions.append((float(parts[1]), float(parts[2]), float(parts[3])))
        elif tag == "vn" and len(parts) >= 4:
            normals.append((float(parts[1]), float(parts[2]), float(parts[3])))
        elif tag == "vt" and len(parts) >= 3:
            uvs.append((float(parts[1]), float(parts[2])))
        elif tag == "f" and len(parts) >= 4:
            face_idx: list[int] = []
            for corner in parts[1:]:
                chunks = corner.split("/")
                pi = parse_idx(chunks[0], len(positions))
                ti = parse_idx(chunks[1], len(uvs)) if len(chunks) > 1 and chunks[1] else None
                ni = parse_idx(chunks[2], len(normals)) if len(chunks) > 2 and chunks[2] else None
                face_idx.append(get_vert(pi, ti, ni))
            for a, b, c in triangulate_face(face_idx):
                indices.extend([a, b, c])

    # Recompute smooth normals when OBJ had none
    if not normals:
        for i in range(0, len(indices), 3):
            ia, ib, ic = indices[i], indices[i + 1], indices[i + 2]
            ax, ay, az, *_ = verts[ia]
            bx, by, bz, *_ = verts[ib]
            cx, cy, cz, *_ = verts[ic]
            ux, uy, uz = bx - ax, by - ay, bz - az
            vx, vy, vz = cx - ax, cy - ay, cz - az
            nx = uy * vz - uz * vy
            ny = uz * vx - ux * vz
            nz = ux * vy - uy * vx
            length = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
            nx, ny, nz = nx / length, ny / length, nz / length
            for idx in (ia, ib, ic):
                *rest, u, v = verts[idx]
                verts[idx] = (rest[0], rest[1], rest[2], nx, ny, nz, u, v)

    return verts, indices


def convert_zip_obj(item: dict, dry_run: bool) -> None:
    dest = ROOT / item["path"]
    if dest.exists() and dest.stat().st_size > 0 and not dry_run:
        log(f"  [skip] {dest.relative_to(ROOT)}")
        return
    if dry_run:
        log(f"  [dry-run] zip_obj -> {dest.relative_to(ROOT)}")
        return

    req = urllib.request.Request(item["zip_url"], headers={"User-Agent": "Mozilla/5.0 MoonOps"})
    with urllib.request.urlopen(req, timeout=180) as resp:
        zip_bytes = resp.read()

    import zipfile
    import io as io_mod

    zf = zipfile.ZipFile(io_mod.BytesIO(zip_bytes))
    obj_text = zf.read(item["obj_in_zip"]).decode("utf-8", errors="replace")
    obj_dir = Path(item["obj_in_zip"]).parent

    mtl_file = None
    for line in obj_text.splitlines():
        if line.startswith("mtllib "):
            mtl_file = line.split()[1]
            break

    texture_name = None
    if mtl_file:
        mtl_zip = str(obj_dir / mtl_file).replace("\\", "/")
        if mtl_zip in zf.namelist():
            texture_name = parse_mtl_map(zf.read(mtl_zip).decode("utf-8", errors="replace"))

    dest.parent.mkdir(parents=True, exist_ok=True)
    material = {"metallic": item.get("metallic", 0.35), "roughness": item.get("roughness", 0.45)}
    if texture_name:
        tex_candidates = [
            str(obj_dir.parent / "Textures" / texture_name).replace("\\", "/"),
            str(obj_dir / texture_name).replace("\\", "/"),
            str(obj_dir / "Textures" / texture_name).replace("\\", "/"),
        ]
        for tex_zip_path in tex_candidates:
            if tex_zip_path in zf.namelist():
                tex_dest = dest.parent / Path(texture_name).name
                tex_dest.write_bytes(zf.read(tex_zip_path))
                material["albedo"] = tex_dest.name
                break

    verts, indices = load_obj_mesh(obj_text)
    gltf, bin_data = build_gltf(verts, indices, material)
    save_gltf(dest, gltf, bin_data, dry_run=False)
    log(f"  [obj->gltf] {dest.relative_to(ROOT)} ({len(verts)} verts)")


def download_cc0_asset(item: dict, dry_run: bool) -> None:
    if item.get("source") == "zip_obj":
        convert_zip_obj(item, dry_run)
        return
    download_url(item["url"], ROOT / item["path"], dry_run)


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
    parser = argparse.ArgumentParser(description="Baixa assets Moon Ops / Stone Siege")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--manifest", type=str, default="assets/manifest.json",
                        help="Caminho do manifest JSON")
    args = parser.parse_args()

    manifest_path = ROOT / args.manifest
    if not manifest_path.exists():
        print(f"Manifest não encontrado: {manifest_path}", file=sys.stderr)
        return 1

    with manifest_path.open(encoding="utf-8") as f:
        manifest = json.load(f)

    project = manifest.get("project", manifest.get("description", "assets"))
    log(f"=== {project} — download de assets ===")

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

    for item in manifest.get("audio", []):
        log(f"[audio] {item['id']}")
        generate_audio(item, args.dry_run)

    for item in manifest.get("downloads", []):
        log(f"[downloads] {item['id']}")
        try:
            download_cc0_asset(item, args.dry_run)
        except urllib.error.URLError as e:
            log(f"  [erro] download CC0: {e}")

    log("\nConcluído. Verifique licenças CC0/CC-BY antes de distribuir.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
