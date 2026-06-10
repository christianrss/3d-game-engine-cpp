#!/usr/bin/env python3
"""Baixa assets do vertical slice urbano (manifest_urban.json)."""

from __future__ import annotations

import io
import json
import shutil
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "manifest_urban.json"
POLYHAVEN_API = "https://api.polyhaven.com/files"
AMBIENTCG_URL = "https://ambientcg.com/get?file={id}_{res}.zip"


def log(msg: str) -> None:
    print(msg, flush=True)


def download_bytes(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": "UrbanSliceFetcher/1.0"})
    with urllib.request.urlopen(req, timeout=180) as resp:
        return resp.read()


def download_file(url: str, dest: Path) -> None:
    if dest.exists() and dest.stat().st_size > 0:
        log(f"  [skip] {dest.relative_to(ROOT)}")
        return
    dest.parent.mkdir(parents=True, exist_ok=True)
    log(f"  [download] {dest.relative_to(ROOT)}")
    try:
        dest.write_bytes(download_bytes(url))
    except Exception as exc:
        log(f"  [warn] falhou {dest.name}: {exc}")


def polyhaven_hdr(asset_id: str, resolution: str) -> str | None:
    api = json.loads(download_bytes(f"{POLYHAVEN_API}/{asset_id}").decode())
    for key in ("hdri", "HDR"):
        entry = api.get(key, {}).get(resolution, {})
        if "hdr" in entry:
            return entry["hdr"]["url"]
    return None


def fetch_polyhaven(item: dict) -> None:
    try:
        url = polyhaven_hdr(item["id"], item.get("resolution", "2k"))
    except Exception as exc:
        log(f"  [warn] Poly Haven falhou '{item['id']}': {exc}")
        return
    if not url:
        log(f"  [warn] HDRI não encontrado: {item['id']}")
        return
    download_file(url, ROOT / item["path"])


def fetch_ambientcg(item: dict) -> None:
    url = AMBIENTCG_URL.format(id=item["id"], res=item["resolution"])
    dest_zip = ROOT / item["path"] / f"{item['id']}.zip"
    if not dest_zip.exists():
        download_file(url, dest_zip)
    if not dest_zip.exists() or dest_zip.stat().st_size == 0:
        return
    out_dir = ROOT / item["path"]
    out_dir.mkdir(parents=True, exist_ok=True)
    try:
        with zipfile.ZipFile(dest_zip) as zf:
            for name in zf.namelist():
                if name.lower().endswith((".jpg", ".png")):
                    target = out_dir / Path(name).name
                    if not target.exists():
                        target.write_bytes(zf.read(name))
    except Exception as exc:
        log(f"  [warn] unzip {item['id']}: {exc}")


def extract_kenney_colormap(zf: zipfile.ZipFile, dest_root: Path) -> None:
    for name in zf.namelist():
        if not name.replace("\\", "/").endswith("Textures/colormap.png"):
            continue
        out = dest_root / "Textures" / "colormap.png"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(zf.read(name))
        log(f"  [extract] {out.relative_to(ROOT)}")
        return


def fetch_kenney_zip(item: dict) -> None:
    data = download_bytes(item["url"])
    dest_root = ROOT / item["dest"]
    dest_root.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(io.BytesIO(data)) as zf:
        if "extract_glb" in item:
            for member in item["extract_glb"]:
                name = member.replace("\\", "/")
                if name not in zf.namelist():
                    log(f"  [warn] ausente no zip: {name}")
                    continue
                out = dest_root / Path(name).name
                if not out.exists():
                    out.write_bytes(zf.read(name))
                    log(f"  [extract] {out.relative_to(ROOT)}")
        if "extract_glb_prefix" in item:
            prefix = item["extract_glb_prefix"]
            for name in zf.namelist():
                if name.startswith(prefix) and name.endswith(".glb"):
                    out = dest_root / Path(name).name
                    if not out.exists():
                        out.write_bytes(zf.read(name))
            log(f"  [extract] {dest_root.relative_to(ROOT)}/*.glb")
        extract_kenney_colormap(zf, dest_root)


def write_city_layout() -> None:
    layout_path = ROOT / "assets" / "urban" / "map" / "city_layout.json"
    if layout_path.exists():
        log(f"  [skip] {layout_path.relative_to(ROOT)}")
        return
    layout = {
        "size_m": 1000,
        "roads": [
            {"id": "main_ew", "points": [[-450, 0, 0], [450, 0, 0]], "lanes": 2},
            {"id": "main_ns", "points": [[0, 0, -450], [0, 0, 450]], "lanes": 2},
            {"id": "ring_n", "points": [[-300, 0, 200], [300, 0, 200]], "lanes": 1},
            {"id": "ring_s", "points": [[-300, 0, -200], [300, 0, -200]], "lanes": 1},
        ],
        "sidewalks": [
            {"id": "sw_n", "points": [[-320, 0, 215], [320, 0, 215]]},
            {"id": "sw_s", "points": [[-320, 0, -215], [320, 0, -215]]},
            {"id": "sw_e", "points": [[215, 0, -320], [215, 0, 320]]},
            {"id": "sw_w", "points": [[-215, 0, -320], [-215, 0, 320]]},
        ],
        "building_slots": [
            {"mesh": "assets/urban/meshes/kenney/buildings/building-a.glb", "pos": [-120, 0, 120], "scale": [2.5, 2.5, 2.5]},
            {"mesh": "assets/urban/meshes/kenney/buildings/building-b.glb", "pos": [120, 0, 120], "scale": [2.2, 2.2, 2.2]},
            {"mesh": "assets/urban/meshes/kenney/buildings/building-c.glb", "pos": [-120, 0, -120], "scale": [2.0, 2.0, 2.0]},
            {"mesh": "assets/urban/meshes/kenney/buildings/building-d.glb", "pos": [120, 0, -120], "scale": [2.4, 2.4, 2.4]},
            {"mesh": "assets/urban/meshes/kenney/buildings/building-skyscraper-a.glb", "pos": [-250, 0, 250], "scale": [3.0, 3.0, 3.0]},
            {"mesh": "assets/urban/meshes/kenney/buildings/building-skyscraper-b.glb", "pos": [250, 0, 250], "scale": [3.0, 3.0, 3.0]},
        ],
        "road_tiles": [
            {"mesh": "assets/urban/meshes/kenney/roads/road-straight.glb", "pos": [x, 0, 0], "rot_y": 0}
            for x in range(-400, 401, 40)
        ]
        + [
            {"mesh": "assets/urban/meshes/kenney/roads/road-straight.glb", "pos": [0, 0, z], "rot_y": 90}
            for z in range(-400, 401, 40)
        ],
    }
    layout_path.parent.mkdir(parents=True, exist_ok=True)
    layout_path.write_text(json.dumps(layout, indent=2), encoding="utf-8")
    log(f"  [write] {layout_path.relative_to(ROOT)}")


def write_licenses() -> None:
    path = ROOT / "assets" / "urban" / "LICENSES.txt"
    if path.exists():
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        """Urban Slice — licenças (aprendizado)

Kenney Car Kit, City Kit Roads, City Kit Commercial — CC0 (Kenney.nl / OpenGameArt)
CesiumMan — CC-BY 4.0 (Khronos glTF Sample Models)
Poly Haven HDRIs — CC0
ambientCG textures — CC0
""",
        encoding="utf-8",
    )


def main() -> int:
    log("=== Urban Slice — fetch assets ===")
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    for item in manifest.get("polyhaven", []):
        log(f"[polyhaven] {item['id']}")
        fetch_polyhaven(item)
    for item in manifest.get("ambientcg", []):
        log(f"[ambientcg] {item['id']}")
        fetch_ambientcg(item)
    for item in manifest.get("kenney_zips", []):
        log(f"[kenney] {item['url'].split('/')[-1]}")
        fetch_kenney_zip(item)
    for item in manifest.get("direct", []):
        log(f"[direct] {item['path']}")
        download_file(item["url"], ROOT / item["path"])
    log("[map] city_layout.json")
    write_city_layout()
    write_licenses()
    log("Concluído.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
