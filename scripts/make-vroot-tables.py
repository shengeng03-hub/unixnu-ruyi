#!/usr/bin/env python3
"""Generate raw .vroot block-hash tables for the SHNGROOT v2 image.

Each table is the concatenation of SHA-256 digests of every
4096-byte block of the raw window image (last block zero-padded if
short). No header: the signed 544-byte VerifiedRoot header lives in
the payload root-policies bundle and commits to this table; prepending
it here was a real bug on another port (75,104,800 vs 75,104,256).

Usage:
    make-vroot-tables.py OS=<raw-os-window> SystemOS=<raw-systemos-window> --out DIR
    make-vroot-tables.py --from-image <userdata-root.img> --out DIR

--from-image reads the window offsets/sizes from the SHNGROOT
manifest of a first-pass image built without objects, so CI does
not need the raw windows extracted separately (the table input is
the raw disk bytes, exactly what the image windows hold).

Refuses a window whose size differs from the ipados-27.0.1-24A446
policy pins. Prints each table's size and SHA-256 for comparison
against the signed header during the CI run.
"""
import argparse
import hashlib
import struct
from pathlib import Path

BLOCK = 4096
PINS = {
    "OS": 9613344768,
    "SystemOS": 6016729088,
}


def make_table(source: Path, target: Path, offset: int = 0, size: int | None = None) -> str:
    digest = hashlib.sha256()
    blocks = 0
    remaining = size
    with source.open("rb") as fin, target.open("wb") as fout:
        fin.seek(offset)
        while remaining is None or remaining > 0:
            want = BLOCK if remaining is None else min(BLOCK, remaining)
            chunk = fin.read(want)
            if not chunk:
                break
            if remaining is not None:
                remaining -= len(chunk)
            if len(chunk) < BLOCK:
                chunk = chunk.ljust(BLOCK, b"\0")
            entry = hashlib.sha256(chunk).digest()
            fout.write(entry)
            digest.update(entry)
            blocks += 1
    return f"{blocks} blocks, {blocks * 32} bytes, sha256 {digest.hexdigest()}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("windows", nargs="*", metavar="NAME=PATH")
    parser.add_argument("--from-image", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.from_image:
        with args.from_image.open("rb") as fin:
            header = fin.read(4096)
        if header[:8] != b"SHNGROOT":
            raise SystemExit(f"{args.from_image}: no SHNGROOT manifest")
        _version, count, _total = struct.unpack_from("<IIQ", header, 8)
        for index in range(count):
            name, offset, size = struct.unpack_from("<32sQQ", header, 24 + 128 * index)
            name = name.split(b"\0")[0].decode()
            if name not in PINS:
                continue
            if size != PINS[name]:
                raise SystemExit(f"{name}: size {size} != policy pin {PINS[name]}")
            target = args.out / f"{name}.vroot"
            print(f"{name}: {make_table(args.from_image, target, offset, size)} -> {target}")
        return
    if not args.windows:
        parser.error("give NAME=PATH windows or --from-image")
    for spec in args.windows:
        name, _, path = spec.partition("=")
        source = Path(path)
        size = source.stat().st_size
        pin = PINS.get(name)
        if pin is not None and size != pin:
            raise SystemExit(f"{name}: size {size} != policy pin {pin}")
        target = args.out / f"{name}.vroot"
        print(f"{name}: {make_table(source, target)} -> {target}")


if __name__ == "__main__":
    main()
