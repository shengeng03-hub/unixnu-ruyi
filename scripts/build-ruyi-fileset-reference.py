#!/usr/bin/env python3
"""Ruyi wrapper for upstream build-fileset-release-reference.py.

Runs as a [kernel] archives entry
(device:scripts/build-ruyi-fileset-reference.py --tree . --lto) with
cwd = UniXNU tree, same contract as the upstream script it replaces.

Why: the upstream RELEASE reference link stubs undefined weak-import
board hooks by regex, but only for native_/sheng_/boot_* prefixes --
the symbols sheng's board XNU patch would otherwise provide. Ruyi's
minimal set also leaves ArmCpu's arm64_platform_*_hook pointers
undefined in the reference link (the device stub archive is not in
the script's hardcoded forced-archive list), and the RELEASE
BCM2837 config force-exports Apple DART/SPTM/IOMMU symbols
(sptm_gen3dart_*, t6000/t8020/t8110dart_*, uat_*, sart_*,
pmap_*_iommu_*) that no archive here defines. Run #13 failed the
reference link on exactly those 36 symbols. The comparison kernel
never runs; prelink only reads its layout, so inert `long` stubs
(the upstream script's own mechanism) are semantically fine.

This wrapper patches the stub-prefix alternation in a private copy
of the upstream script and execs it with the original arguments.
If upstream changes the regex shape, fail loudly instead of
silently building without the extra stubs.
"""
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path.cwd()
upstream = ROOT / "scripts" / "build-fileset-release-reference.py"
if not upstream.is_file():
    raise SystemExit(f"upstream fileset reference script missing: {upstream}")

source = upstream.read_text()
anchor = "native_[a-z0-9_]+|sheng_[a-z0-9_]+"
extra = (
    "arm64_platform_[a-z0-9_]+|sptm_[a-z0-9_]+|"
    "t6000dart_[a-z0-9_]+|t8020dart_[a-z0-9_]+|t8110dart_[a-z0-9_]+|"
    "uat_[a-z0-9_]+|sart_[a-z0-9_]+|pmap_[a-z0-9_]*iommu[a-z0-9_]*"
)
if anchor not in source:
    raise SystemExit(
        "upstream stub regex anchor not found; "
        "build-ruyi-fileset-reference.py needs updating"
    )
patched = source.replace(anchor, extra + "|" + anchor, 1)

out = ROOT / "build" / "ruyi-fileset-reference"
out.mkdir(parents=True, exist_ok=True)
script = out / "build-fileset-release-reference.py"
script.write_text(patched)

result = subprocess.run([sys.executable, str(script), *sys.argv[1:]],
                        cwd=ROOT, env=dict(os.environ))
raise SystemExit(result.returncode)
