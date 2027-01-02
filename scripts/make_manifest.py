#!/usr/bin/env python3
"""Create the GitHub OTA manifest for the GitHub OTA updater.

Reads the version that scripts/version.py stamped into src/build_version.h and
hashes the app-only image that Update.h writes to the inactive OTA slot:
  atom -> dist/firmware.bin     -> dist/firmware.json    ("file": "firmware.bin")
  s3   -> dist/firmware-s3.bin  -> dist/firmware-s3.json ("file": "firmware-s3.bin")
Upload each manifest next to its app image in the GitHub release; the Atom Lite
and ESP32-S3 SuperMini firmware check their own pair via the stable
/releases/latest/download/ URLs.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION_HEADER = ROOT / "src" / "build_version.h"
VERSION_RE = re.compile(r'#define\s+LABELBUDDY_VERSION\s+"([^"]+)"')

VARIANTS = {
    "atom": {
        "firmware": "firmware.bin",
        "manifest": "firmware.json",
        "ota_file": "firmware.bin",
        "chip": "esp32",
        "board": "m5stack-atom",
    },
    "s3": {
        "firmware": "firmware-s3.bin",
        "manifest": "firmware-s3.json",
        "ota_file": "firmware-s3.bin",
        "chip": "esp32s3",
        "board": "esp32-s3-supermini",
    },
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--variant", choices=sorted(VARIANTS), default="atom")
    args = parser.parse_args()
    variant = VARIANTS[args.variant]
    firmware = ROOT / "dist" / variant["firmware"]
    out = ROOT / "dist" / variant["manifest"]

    if not VERSION_HEADER.exists():
        print(f"error: {VERSION_HEADER} not found - run the firmware build first", file=sys.stderr)
        return 1
    if not firmware.exists():
        print(f"error: {firmware} not found - copy the built firmware binary to dist/ first", file=sys.stderr)
        return 1
    m = VERSION_RE.search(VERSION_HEADER.read_text(encoding="utf-8"))
    if not m:
        print(f"error: no LABELBUDDY_VERSION in {VERSION_HEADER}", file=sys.stderr)
        return 1
    version = m.group(1)
    data = firmware.read_bytes()
    manifest = {
        "version": version,
        "file": variant["ota_file"],
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "chip": variant["chip"],
        "board": variant["board"],
    }
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(f"wrote {out.relative_to(ROOT)}: {json.dumps(manifest)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
