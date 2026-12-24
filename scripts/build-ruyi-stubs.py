#!/usr/bin/env python3
"""Build libRuyiStubs.a: inert definitions for ArmCpu's weak board hooks.

Runs as a [kernel] archives entry (device:scripts/build-ruyi-stubs.py)
with cwd = UniXNU tree. Compiles scripts/ruyi-stubs.cpp from the device
repo by replaying the IOPlatformExpert compile record, the same method
upstream build-arm-driver.py uses, so the object matches the kernel ABI
(arm64e). Output: build/ruyi-stubs/libRuyiStubs.a, linked via
CONFIG_XNU_EXTRA_LD_ARCHIVES in the ruyi defconfigs.
"""
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path.cwd()
device = Path(os.environ.get("UNIXNU_DEVICE", ROOT.parent / "device"))
source = device / "scripts" / "ruyi-stubs.cpp"
if not source.is_file():
    raise SystemExit(f"ruyi stubs source missing: {source}")

recipe = ROOT / "build/xnu/ios-obj/DEVELOPMENT_ARM64_BCM2837/iokit/DEVELOPMENT/IOPlatformExpert.cpo.json"
record = json.loads(recipe.read_text().strip().rstrip(","))
out = ROOT / "build" / "ruyi-stubs"
out.mkdir(parents=True, exist_ok=True)
destination = out / "RuyiStubs.o"

arguments = record["arguments"]
command = []
index = 0
while index < len(arguments):
    value = arguments[index]
    if value == record["file"]:
        command.append(str(source))
    elif value == "-o":
        command.extend(["-o", str(destination)])
        index += 1
    elif value == "-Xclang" and arguments[index + 1].startswith("-W"):
        index += 1
    elif not value.startswith("-W"):
        command.append(value)
    index += 1
command.extend(["-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter"])

result = subprocess.run(command, cwd=record["directory"],
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
(out / "compile.log").write_text(result.stdout)
if result.returncode:
    raise SystemExit(result.stdout[-3500:])

archive = out / "libRuyiStubs.a"
archive.unlink(missing_ok=True)
subprocess.run(["xcrun", "ar", "rcs", str(archive), str(destination)], check=True)
print(f"RuyiStubs: built {archive}")
