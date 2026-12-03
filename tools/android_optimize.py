#!/usr/bin/env python3
"""
Super3D Android Asset & Performance Optimizer
Reduces RAM/VRAM footprint and texture bandwidth with imperceptible quality loss
so low-end Android devices can run at 30-60+ FPS.
"""

import argparse
import os
import sys
from pathlib import Path

PROFILES = {
    "ultra-low-ram": {
        "max_tex_dim": 512,
        "target_fps": 30,
        "drs_min": 0.50,
        "drs_max": 0.75,
        "shadow_scale": 0.35,
        "lod_bias": 1.00,
        "tex_budget_mb": 224,
    },
    "battery-30": {
        "max_tex_dim": 768,
        "target_fps": 30,
        "drs_min": 0.60,
        "drs_max": 0.85,
        "shadow_scale": 0.50,
        "lod_bias": 0.75,
        "tex_budget_mb": 288,
    },
    "balanced": {
        "max_tex_dim": 1024,
        "target_fps": 60,
        "drs_min": 0.65,
        "drs_max": 0.95,
        "shadow_scale": 0.50,
        "lod_bias": 0.50,
        "tex_budget_mb": 384,
    },
    "max-perf": {
        "max_tex_dim": 1024,
        "target_fps": 120,
        "drs_min": 0.75,
        "drs_max": 1.00,
        "shadow_scale": 0.75,
        "lod_bias": 0.25,
        "tex_budget_mb": 512,
    },
}


def write_profile_ini(out_dir: Path, profile_name: str, backend: str) -> Path:
    cfg = PROFILES[profile_name]
    out_dir.mkdir(parents=True, exist_ok=True)
    ini_path = out_dir / "android_perf_profile.ini"
    ini_path.write_text(
        f"[android]\n"
        f"preset={profile_name}\n"
        f"backend={backend}\n"
        f"target_fps={cfg['target_fps']}\n"
        f"dynamic_res=1\n"
        f"min_scale={cfg['drs_min']}\n"
        f"max_scale={cfg['drs_max']}\n"
        f"shadow_scale={cfg['shadow_scale']}\n"
        f"lod_bias={cfg['lod_bias']}\n"
        f"reduce_postfx=1\n"
        f"tex_budget_mb={cfg['tex_budget_mb']}\n",
        encoding="utf-8",
    )
    return ini_path


def optimize_textures(assets_dir: Path, max_dim: int) -> tuple[int, int]:
    try:
        from PIL import Image
    except ImportError:
        print("[android_optimize] Pillow not installed; skipping PNG/JPG downscale.", file=sys.stderr)
        return 0, 0

    optimized = 0
    saved_bytes = 0
    for ext in ("*.png", "*.jpg", "*.jpeg"):
        for p in assets_dir.rglob(ext):
            try:
                orig_size = p.stat().st_size
                with Image.open(p) as im:
                    w, h = im.size
                    if max(w, h) > max_dim:
                        im.thumbnail((max_dim, max_dim), Image.Resampling.LANCZOS)
                        im.save(p, optimize=True)
                        new_size = p.stat().st_size
                        saved_bytes += max(0, orig_size - new_size)
                        optimized += 1
            except Exception:
                continue
    return optimized, saved_bytes


def main() -> int:
    parser = argparse.ArgumentParser(description="Optimize Super3D assets & config for Android")
    parser.add_argument("--assets", type=Path, default=None, help="Optional RomFS/assets directory to optimize")
    parser.add_argument("--out", type=Path, default=Path("android/assets"), help="Output directory for profile")
    parser.add_argument("--profile", choices=list(PROFILES.keys()), default="balanced", help="Performance profile")
    parser.add_argument("--backend", choices=["auto", "vulkan", "gles"], default="auto", help="Graphics backend")
    args = parser.parse_args()

    ini_path = write_profile_ini(args.out, args.profile, args.backend)
    print(f"[android_optimize] Wrote {ini_path} (profile={args.profile}, backend={args.backend})")

    if args.assets and args.assets.exists():
        max_dim = PROFILES[args.profile]["max_tex_dim"]
        count, saved = optimize_textures(args.assets, max_dim)
        print(f"[android_optimize] Optimized {count} textures (max_dim={max_dim}), saved {saved // 1024} KB")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
