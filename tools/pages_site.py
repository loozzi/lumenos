#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build the GitHub Pages tree from an allowlist (user decision 2026-12-08, option A).

Pages serves only what Web Flash and the Pages OTA feed use: the web app, the current Full release
files at the top of releases/, the previous Full release folder, and the frozen Love Book feed with
its previous folder. Older versions stay in the repository's releases/ folder (raw URLs) and on
GitHub Releases; Pages stopped carrying them because the site exceeded the 1 GB Pages limit.

Usage: pages_site.py SOURCE_ROOT OUTPUT_DIR [--dry-run]
OUTPUT_DIR must be empty apart from an optional .git directory.
"""
from __future__ import annotations

import argparse
import json
import shutil
import sys
from pathlib import Path

LIMIT_BYTES = 1_000_000_000
# Pages-root copies kept for older clients and links. / 根目录副本，兼容旧客户端与链接。
ROOT_COPIES = ("dpReader_metalio47_firmware.bin", "dpReader_metalio47_full.bin",
               "metalio-s31-update.json", "SHA256SUMS.txt")
USB_ZIP = "dpReader-metalio47-{version}-USB.zip"


def _feed(folder: Path) -> dict:
    return json.loads((folder / "metalio-s31-update.json").read_text())


def plan(source: Path) -> list[tuple[Path, str]]:
    """Return (source file, served path) pairs."""
    releases = source / "releases"
    out: list[tuple[Path, str]] = []

    for path in sorted((source / "web").rglob("*")):
        if path.is_file():
            out.append((path, path.relative_to(source / "web").as_posix()))

    def channel(folder: Path, served: str) -> None:
        feed = _feed(folder)
        version, previous = feed["version"], feed.get("previous_version")
        for path in sorted(folder.iterdir()):
            if path.is_file() and not path.name.endswith(".zip"):
                out.append((path, f"{served}/{path.name}"))
        zip_path = folder / USB_ZIP.format(version=version)
        if not zip_path.is_file():
            raise SystemExit(f"missing current USB package {zip_path}")
        out.append((zip_path, f"{served}/{zip_path.name}"))
        if previous:
            prev = folder / previous
            if not (prev / "metalio-s31-update.json").is_file():
                raise SystemExit(f"previous_version folder missing: {prev}")
            for path in sorted(prev.rglob("*")):
                if path.is_file():
                    out.append((path, f"{served}/{previous}/{path.relative_to(prev).as_posix()}"))

    channel(releases, "releases")
    channel(releases / "love-book", "releases/love-book")
    for name in ROOT_COPIES:
        if (releases / name).is_file():
            out.append((releases / name, name))
    served = [s for _, s in out]
    if len(served) != len(set(served)):
        raise SystemExit("duplicate served path")
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    files = plan(args.source.resolve())
    total = sum(src.stat().st_size for src, _ in files)
    print(f"pages_site: {len(files)} files, {total / 2**20:.1f} MiB")
    if total >= LIMIT_BYTES:
        raise SystemExit(f"Pages tree {total} bytes reaches the {LIMIT_BYTES} byte limit")
    if args.dry_run:
        for _, served in files:
            print(served)
        return 0
    out = args.output
    out.mkdir(parents=True, exist_ok=True)
    leftovers = [p.name for p in out.iterdir() if p.name != ".git"]
    if leftovers:
        raise SystemExit(f"output not empty: {leftovers[:5]}")
    for src, served in files:
        dest = out / served
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dest)
    (out / ".nojekyll").touch()
    return 0


if __name__ == "__main__":
    sys.exit(main())
