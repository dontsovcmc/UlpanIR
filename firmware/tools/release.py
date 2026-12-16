#!/usr/bin/env python3
"""Release files for the firmware update page (openspec/changes/archive/2026-12-16-add-web-fw-update, design.md decision 7).

    python3 tools/release.py --version 0.5.0 --build build/ulpanir --out build/release [--notes notes.md]

Writes to --out:
    ulpanir-<v>-slotA.bin, ulpanir-<v>-slotB.bin   images for the update over BLE (into the inactive slot)
    ulpanir-<v>-full.bin                            bootloader + slot A, written by cable from address 0
    ulpanir-<v>.sha256                              `shasum -a 256` lines of the three images
    latest.json                                     what the page reads: version, notes, size and SHA-256 per slot

Standard library only: runs in CI and on the Mac the same way.
"""
import argparse
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

SLOT_SIZE = 208 * 1024  # src/slot.h


def version_from_config(config: Path) -> str:
    text = config.read_text()
    parts = [re.search(rf"#define FW_VERSION_{k}\s+(\d+)", text) for k in ("MAJOR", "MINOR", "PATCH")]
    if not all(parts):
        sys.exit(f"release: no FW_VERSION_* in {config}")
    return ".".join(m.group(1) for m in parts)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", type=Path, required=True, help="build directory with remote-A.bin, remote-B.bin, remote.bin")
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--config", type=Path, default=Path("src/config.h"))
    ap.add_argument("--version", help="must equal FW_VERSION_* of src/config.h (CI passes the tag without 'v')")
    ap.add_argument("--notes", type=Path, help="release notes, plain text or Markdown")
    a = ap.parse_args()

    version = version_from_config(a.config)
    if a.version and a.version != version:
        sys.exit(f"release: version {a.version} does not match src/config.h ({version})")

    a.out.mkdir(parents=True, exist_ok=True)
    files = {}
    for src, name in (("remote-A.bin", f"ulpanir-{version}-slotA.bin"),
                      ("remote-B.bin", f"ulpanir-{version}-slotB.bin"),
                      ("remote.bin", f"ulpanir-{version}-full.bin")):
        p = a.build / src
        if not p.is_file():
            sys.exit(f"release: {p} not found, run make first")
        shutil.copyfile(p, a.out / name)
        files[src] = a.out / name

    for key in ("remote-A.bin", "remote-B.bin"):
        size = files[key].stat().st_size
        if not 0 < size <= SLOT_SIZE:
            sys.exit(f"release: {files[key].name} is {size} bytes, slot holds {SLOT_SIZE}")

    (a.out / f"ulpanir-{version}.sha256").write_text(
        "".join(f"{sha256(p)}  {p.name}\n" for p in files.values()))

    notes = a.notes.read_text().strip() if a.notes and a.notes.is_file() else ""
    latest = {
        "version": version,
        "notes": notes,
        "slots": {
            slot: {"file": files[key].name, "size": files[key].stat().st_size, "sha256": sha256(files[key])}
            for slot, key in (("A", "remote-A.bin"), ("B", "remote-B.bin"))
        },
    }
    (a.out / "latest.json").write_text(json.dumps(latest, ensure_ascii=False, indent=2) + "\n")
    print(f"release {version}: " + ", ".join(sorted(p.name for p in a.out.iterdir())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
