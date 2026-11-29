#!/usr/bin/env python3
"""Smoke-test the packaged Emscripten WebAssembly & WebGL2 bundle (dist/) in real headless Chrome."""

import functools
import http.server
import os
import shutil
import subprocess
import sys
import tempfile
import threading

SMOKE_SLUGS = [
    "001_catacomb_blitz",
    "008_clockwork_manor",
    "009_voxel_rail_tycoon",
    "101_giant_cleaner_mech",
    "102_portal_arena_mp",
    "103_living_wilds",
    "104_genesis_chronicles",
    "105_human_atelier",
]

FATAL_MARKERS = (
    "TypeError:",
    "ReferenceError:",
    "SyntaxError:",
    "RuntimeError:",
    "Aborted(",
    "Load Error:",
    "Boot failed",
    "[shader] Compile error",
    "[shader] Link error",
    "[render] hdr_fbo incomplete",
)


def find_chrome():
    for name in ("google-chrome", "google-chrome-stable", "chromium", "chromium-browser"):
        p = shutil.which(name)
        if p:
            return p
    return None


def run_case(chrome, url, out_png, label, extra_args=(), budget_ms=4000):
    cmd = [
        chrome, "--headless=new", "--no-sandbox", "--disable-dev-shm-usage",
        "--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader",
        "--enable-webgl", "--ignore-gpu-blocklist",
        f"--virtual-time-budget={budget_ms}", "--enable-logging=stderr",
        *extra_args, f"--screenshot={out_png}", url,
    ]
    res = subprocess.run(cmd, capture_output=True, text=True, timeout=90)
    for ln in (res.stderr or "").splitlines():
        if "CONSOLE" in ln and any(m in ln for m in FATAL_MARKERS):
            print(f"[WEB FAIL] {label}: {ln}", file=sys.stderr)
            return False
    if not os.path.isfile(out_png) or os.path.getsize(out_png) < 8192:
        print(f"[WEB FAIL] {label}: missing or blank screenshot", file=sys.stderr)
        return False
    print(f"[WEB PASS] {label} rendered cleanly in headless Chrome ({os.path.getsize(out_png)} bytes)")
    return True


def main():
    dist_dir = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "dist")
    install_md = os.path.join(dist_dir, "install.md")
    if not os.path.isfile(install_md) or os.path.getsize(install_md) < 200:
        print(f"[WEB FAIL] missing or empty {install_md}", file=sys.stderr)
        return 1
    mf_path = os.path.join(dist_dir, "manifests", "004_chrono_kart_64.json")
    if not os.path.isfile(mf_path) or '"touch_preset":"steering"' not in open(mf_path, encoding="utf-8").read():
        print(f"[WEB FAIL] manifest missing touch_preset metadata: {mf_path}", file=sys.stderr)
        return 1
    chrome = find_chrome()
    if not chrome:
        print("[SKIP] No Chrome/Chromium binary found for web smoke test")
        return 0

    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=dist_dir)
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
    port = srv.server_address[1]
    threading.Thread(target=srv.serve_forever, daemon=True).start()

    try:
        with tempfile.TemporaryDirectory() as tmp:
            for slug in SMOKE_SLUGS:
                out_png = os.path.join(tmp, f"{slug}.png")
                url = f"http://127.0.0.1:{port}/play.html?game={slug}"
                if not run_case(chrome, url, out_png, slug, ("--window-size=960,600",)):
                    return 1
            mobile_cases = [
                ("mobile-hub", f"http://127.0.0.1:{port}/index.html",
                 ("--window-size=390,844", "--force-device-scale-factor=2"), 1000),
                ("mobile-portrait-3x", f"http://127.0.0.1:{port}/play.html?game=001_catacomb_blitz&touch=1",
                 ("--window-size=390,844", "--force-device-scale-factor=3"), 600),
                ("mobile-landscape-dual-stick", f"http://127.0.0.1:{port}/play.html?game=105_human_atelier&touch=1",
                 ("--window-size=844,390", "--force-device-scale-factor=1"), 1800),
                ("mobile-portrait-steering", f"http://127.0.0.1:{port}/play.html?game=004_chrono_kart_64&touch=1",
                 ("--window-size=390,844", "--force-device-scale-factor=1"), 1800),
                ("mobile-portrait-dpad", f"http://127.0.0.1:{port}/play.html?game=002_sky_islands_vox&touch=1",
                 ("--window-size=390,844", "--force-device-scale-factor=1"), 1800),
            ]
            for label, url, extra, budget in mobile_cases:
                out_png = os.path.join(tmp, f"{label}.png")
                if not run_case(chrome, url, out_png, label, extra, budget_ms=budget):
                    return 1
    finally:
        srv.shutdown()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
