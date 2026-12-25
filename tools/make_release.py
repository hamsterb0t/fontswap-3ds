"""Put the files for the SD card together (after building app/ and plugin/):

  python -I tools/make_release.py --version 1.3

-> dist/sd/ (copy its contents to the root of the SD card) and dist/fontswap-3ds-v<version>.zip
"""
from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--version", required=True)
    a = ap.parse_args()
    sd = ROOT / "dist" / "sd"
    if sd.exists():
        shutil.rmtree(sd)
    # the plugin loader of Luma3DS reads .3gx files, so the program made by plugin/Makefile is packed first
    subprocess.run([sys.executable, "-I", "-X", "utf8", str(ROOT / "tools" / "mk3gx.py"), str(ROOT / "plugin" / "build" / "fontswap.elf"),
                    str(ROOT / "plugin" / "fontswap.3gx")], check=True)
    for src, dst in (("plugin/fontswap.3gx", "luma/plugins/default.3gx"), ("app/fontswap.3dsx", "3ds/fontswap.3dsx"),
                     ("LICENSE", "3ds/fontswap/LICENSE.txt"), ("THIRD_PARTY.md", "3ds/fontswap/THIRD_PARTY.md")):
        (sd / dst).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / src, sd / dst)
    zp = ROOT / "dist" / f"fontswap-3ds-v{a.version}.zip"
    with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(p for p in sd.rglob("*") if p.is_file()):
            i = zipfile.ZipInfo(f.relative_to(sd).as_posix(), (2026, 1, 1, 0, 0, 0))    # no clock or PC details in the file
            i.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(i, f.read_bytes())
    print(zp, zp.stat().st_size)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
