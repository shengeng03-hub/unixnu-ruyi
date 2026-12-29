#!/usr/bin/env python3
"""Fetch the source-storage board runtime and signed root-policy headers.

build-sheng-source-storage.py (reached via component:ShengUfs on arm64e)
compiles board sources that live in the device package
(SourceStorage.cpp, SourceRootPolicies.cpp, SourceRootBinding.cpp,
BootLog.c, BootReset.c and the iOS 27 stub units) and authenticates the
root windows against signed policy headers in
scripts/policies/<os_profile>/{OS,SystemOS}/.

Ruyi does not carry copies of either. The runtime is sheng's board
package (BSD-2-Clause-Patent, UniXNU contributors) and the policy
headers are the ones sheng ships for ipados-27.0.1-24A446; reusing the
headers is correct rather than convenient because the OS profile pins
the same restore images, so image digests, volume UUIDs and the owner
anchor match exactly (vermeer precedent). This script downloads the
pinned UniXNU-sheng tarball in CI, extracts only package/ and the
policy directory into the device checkout (never committed), and
verifies every policy pin before the kernel build sees them.

Run before `./unixnu build kernel`:
    python3 device/scripts/fetch-storage-runtime.py --device device
"""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import tarfile
import urllib.request

COMMIT = "5f4c6cc02a9e8c7616d0d56ffba5e57ffb1ca1ae"
URL = f"https://codeload.github.com/UniXNU/UniXNU-sheng/tar.gz/{COMMIT}"
PROFILE = "ipados-27.0.1-24A446"

# Pins from the OS profile [root] table / sheng verification records.
WINDOWS = {
    "OS": {
        "image_sha256": "8a12cdad43f8f0d33dadcf01a800a560222baf40c05f71374c460ba57ba3a739",
        "volume_uuid": "2F8E6EED-68D5-4261-B8A3-12571BAA2DD4",
        "image_bytes": 9613344768,
    },
    "SystemOS": {
        "image_sha256": "d5b4873d35c85f96eaafaa31c59602b485afe33b5067eff1af67ba31204cdb4a",
        "volume_uuid": "F914C62A-AD00-47C6-8281-5746291C339A",
        "image_bytes": 6016729088,
    },
}
TRUSTED_KEY_SHA256 = "73090c0a8fb76a83742486247e32ab2f77dc781723c8f798a7c1e73836c45945"

REQUIRED_PACKAGE = [
    "SourceStorage.cpp",
    "SourceRootPolicies.cpp",
    "SourceRootBinding.cpp",
    "BootLog.c",
    "BootReset.c",
    "BootProcessProbe.c",
    "BootUiTraceProbe.c",
    "BootProcessWorker.c",
    "BootWatchdogPolicy.c",
    "BootDiagExport.c",
    "WifiFirmware.c",
    "BluetoothFirmware.c",
]


# Dual-boot partition selection. ShengUfs RootLayout.h hardcodes the GPT
# name "userdata"; ruyi dual-boot (user decision 2026-12-26) puts the
# SHNGROOT image in a dedicated "unixnu" partition carved from userdata,
# keeping Android intact. The component checkout lives in the UniXNU
# tree (drivers/ShengUfs), which the device repo cannot commit into, so
# patch it here exactly like the XnuPrelink fixture above. Prefer
# "unixnu", fall back to "userdata": before the split the read-only
# probe keeps its step-3 diagnostic, after the split the same image
# boots from the new partition. Data store and log reserve windows are
# partition-relative in NativeUfs.cpp, so they follow automatically.
# Anchored on the exact upstream segment; fail loud if it drifts.
ROOT_LAYOUT_OLD = '  static const char wanted[] = "userdata";\n  bool found = false;\n  for (uint32_t index = 0; index < count; index++) {\n    const uint8_t *entry = gScratch + index * 128;\n    if (!rootEntryUsed (entry)) continue;\n    uint64_t entryFirst = le64 (entry + 32), entryLast = le64 (entry + 40);\n    if (entryFirst < first || entryLast < entryFirst || entryLast > last) {\n      *why = "GPT partition bounds";\n      return false;\n    }\n    for (uint32_t prior = 0; prior < index; ++prior) {\n      const uint8_t *other = gScratch + prior * 128;\n      if (rootEntryUsed (other) && entryFirst <= le64 (other + 40) && le64 (other + 32) <= entryLast) {\n        *why = "GPT partition overlap";\n        return false;\n      }\n    }\n    bool match = true;\n    for (unsigned c = 0; c < sizeof (wanted); c++) {\n      if (entry[56 + 2 * c] != static_cast<uint8_t> (wanted[c]) || entry[57 + 2 * c] != 0) {\n        match = false;\n        break;\n      }\n    }\n    if (match) {\n      if (found) {\n        *why = "duplicate userdata partition";\n        return false;\n      }\n      layout->userdataFirst = le64 (entry + 32);\n      layout->userdataLast = le64 (entry + 40);\n      found = true;\n    }\n  }\n  if (!found || layout->userdataLast < layout->userdataFirst) {\n    *why = "no userdata partition";\n    return false;\n  }\n'
ROOT_LAYOUT_NEW = '  // Ruyi dual-boot (2026-12-26): prefer a dedicated "unixnu" GPT\n  // partition when the split exists, fall back to "userdata" so the\n  // pre-split read-only probe keeps its step-3 diagnostic. Everything\n  // downstream (manifest, Data store window, log reserve) is relative\n  // to the chosen partition, so no other change is needed.\n  bool found = false, foundFallback = false;\n  uint64_t fallbackFirst = 0, fallbackLast = 0;\n  for (uint32_t index = 0; index < count; index++) {\n    const uint8_t *entry = gScratch + index * 128;\n    if (!rootEntryUsed (entry)) continue;\n    uint64_t entryFirst = le64 (entry + 32), entryLast = le64 (entry + 40);\n    if (entryFirst < first || entryLast < entryFirst || entryLast > last) {\n      *why = "GPT partition bounds";\n      return false;\n    }\n    for (uint32_t prior = 0; prior < index; ++prior) {\n      const uint8_t *other = gScratch + prior * 128;\n      if (rootEntryUsed (other) && entryFirst <= le64 (other + 40) && le64 (other + 32) <= entryLast) {\n        *why = "GPT partition overlap";\n        return false;\n      }\n    }\n    static const char wanted[] = "unixnu";\n    static const char fallback[] = "userdata";\n    bool match = true, matchFallback = true;\n    for (unsigned c = 0; c < sizeof (wanted); c++) {\n      if (entry[56 + 2 * c] != static_cast<uint8_t> (wanted[c]) || entry[57 + 2 * c] != 0) {\n        match = false;\n        break;\n      }\n    }\n    for (unsigned c = 0; c < sizeof (fallback); c++) {\n      if (entry[56 + 2 * c] != static_cast<uint8_t> (fallback[c]) || entry[57 + 2 * c] != 0) {\n        matchFallback = false;\n        break;\n      }\n    }\n    if (match) {\n      if (found) {\n        *why = "duplicate unixnu partition";\n        return false;\n      }\n      layout->userdataFirst = entryFirst;\n      layout->userdataLast = entryLast;\n      found = true;\n    }\n    if (matchFallback) {\n      if (foundFallback) {\n        *why = "duplicate userdata partition";\n        return false;\n      }\n      fallbackFirst = entryFirst;\n      fallbackLast = entryLast;\n      foundFallback = true;\n    }\n  }\n  if (!found && foundFallback) {\n    layout->userdataFirst = fallbackFirst;\n    layout->userdataLast = fallbackLast;\n    found = true;\n  }\n  if (!found || layout->userdataLast < layout->userdataFirst) {\n    *why = "no unixnu/userdata partition";\n    return false;\n  }\n'


def patch_root_layout(device):
    # ShengUfs is not a UniXNU submodule: components.toml declares it at
    # drivers/ShengUfs, but ./unixnu fetch materialises it under the
    # assembled build tree (out/<device>/tree/drivers/ShengUfs, a symlink
    # to the fetched source), so UniXNU/drivers/ShengUfs/RootLayout.h
    # does not exist in CI (build #39). Search the whole CI workspace
    # (device's parent: device/, UniXNU/, uefi-ruyi/) following symlinks,
    # and patch every RootLayout.h that carries the exact anchor.
    root = device.parent
    candidates = {}
    visited = set()
    for dirpath, dirnames, filenames in os.walk(root, followlinks=True):
        real = os.path.realpath(dirpath)
        if real in visited:
            dirnames[:] = []
            continue
        visited.add(real)
        dirnames[:] = [name for name in dirnames if name != ".git"]
        if "RootLayout.h" in filenames:
            header = Path(dirpath) / "RootLayout.h"
            candidates.setdefault(header.resolve(), header)
    if not candidates:
        raise SystemExit(
            f"ShengUfs RootLayout.h not found anywhere under {root} "
            "(expected ./unixnu fetch to have materialised ShengUfs "
            "before this step)")
    patched = 0
    for header in sorted(candidates.values()):
        text = header.read_text()
        if ROOT_LAYOUT_NEW in text:
            print(f"RootLayout.h dual-boot patch already applied: {header}")
            patched += 1
            continue
        if text.count(ROOT_LAYOUT_OLD) != 1:
            print(f"skipping {header}: anchor not found exactly once")
            continue
        header.write_text(text.replace(ROOT_LAYOUT_OLD, ROOT_LAYOUT_NEW))
        print(f"patched {header}: prefer unixnu partition, "
              "fall back to userdata")
        patched += 1
    if not patched:
        raise SystemExit(
            "RootLayout.h anchor not found exactly once in any of "
            f"{sorted(str(h) for h in candidates.values())}; upstream "
            "partition lookup drifted, re-derive the dual-boot patch")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--device", type=Path, required=True,
                        help="device repository checkout to populate")
    args = parser.parse_args()
    device = args.device.resolve()

    print(f"fetch {URL}")
    with urllib.request.urlopen(URL) as response:
        blob = response.read()
    print(f"tarball {len(blob)} bytes sha256 {hashlib.sha256(blob).hexdigest()}")

    prefixes = {
        "package/": device / "package",
        # Legacy-display ABI fixture for build-ruyi-legacy-display-27.py
        # (storage12); extracted to device/scripts/, copied into the
        # assembled tree scripts/ by the builder like other scripts.
        "scripts/legacy-display-24A446.json": device / "scripts",
        f"scripts/policies/{PROFILE}/": device / "scripts" / "policies" / PROFILE,
    }
    extracted = []
    with tarfile.open(fileobj=io.BytesIO(blob), mode="r:gz") as tar:
        for member in tar.getmembers():
            # Strip the UniXNU-sheng-<commit>/ top directory.
            relative = member.name.partition("/")[2]
            for prefix, destination in prefixes.items():
                if not relative.startswith(prefix) or not member.isfile():
                    continue
                tail = relative[len(prefix):] or Path(prefix).name
                if not tail or ".." in Path(tail).parts:
                    continue
                target = destination / tail
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(tar.extractfile(member).read())
                extracted.append(str(target.relative_to(device)))
    print(f"extracted {len(extracted)} files")

    missing = [name for name in REQUIRED_PACKAGE
               if not (device / "package" / name).is_file()]
    if missing:
        raise SystemExit(f"package sources missing after fetch: {missing}")

    for window, pin in WINDOWS.items():
        directory = device / "scripts" / "policies" / PROFILE / window
        record = json.loads((directory / "verification.json").read_text())
        key = (directory / "trusted-key.bin").read_bytes()
        header = (directory / "manifest.header.bin").read_bytes()
        checks = [
            len(key) == 395,
            hashlib.sha256(key).hexdigest() == TRUSTED_KEY_SHA256,
            len(header) == 544,
            header[56:88].hex() == pin["image_sha256"],
            record.get("real_c_signature_and_block_verification") is True,
            record.get("original_image_modified") is False,
            record.get("image_sha256") == pin["image_sha256"],
            record.get("volume_uuid") == pin["volume_uuid"],
            record.get("image_bytes") == pin["image_bytes"],
            record.get("trusted_key_sha256") == TRUSTED_KEY_SHA256,
            record.get("blocks_verified") == (pin["image_bytes"] + 4095) // 4096,
        ]
        if not all(checks):
            raise SystemExit(f"{window}: policy pins do not match {checks}")
        print(f"{window}: policy header verified "
              f"({record['blocks_verified']} blocks, {pin['image_bytes']} bytes)")
    # Install ruyi's reviewed XnuPrelink fixture. emit_prelink only loads
    # fixtures from kits/XnuPrelink/fixtures/ in the UniXNU checkout, and
    # the device repository cannot commit into that tree, so copy it here
    # (CI runs this before the kernel build, with UniXNU as a sibling of
    # the device checkout). The fixture pins IOStorageFamily's
    # bdevsw_isfree GOT slot to the native symbol: diag2 mapped it, but
    # adding the source-storage archive changed the matcher composition
    # and storage1 regressed to unixnu_fileset_unmapped at the same
    # caller (hardware panic 2026-12-26).
    fixture = device / "ci" / "xnuprelink" / "fileset-24A446-ruyi-symbols.json"
    fixtures_dir = device.parent / "UniXNU" / "kits" / "XnuPrelink" / "fixtures"
    if not fixture.is_file():
        raise SystemExit(f"reviewed fixture missing: {fixture}")
    if not fixtures_dir.is_dir():
        raise SystemExit(
            f"XnuPrelink fixtures dir not found: {fixtures_dir} "
            "(expected UniXNU checkout next to the device checkout)")
    shutil.copyfile(fixture, fixtures_dir / fixture.name)
    print(f"installed reviewed fixture {fixture.name} into {fixtures_dir}")

    patch_root_layout(device)

    print("storage runtime + policies ready")


if __name__ == "__main__":
    main()
