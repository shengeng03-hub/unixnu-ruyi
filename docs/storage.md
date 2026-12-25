# Storage stack (stage 3)

2026-12-25 diag2 proved the kernel bring-up: entry probe green/blue/
magenta, IOStorageFamily passed (bdevsw_isfree fix), then panic
"Failed to mount root device @IOKitBSDInit.cpp:1001" — no block device,
because the storage stack was disabled in run #4's fallback.

## What is wired now (iPadOS 27 profile only)

- `[components]` += ShengUfs, VerifiedRoot, RamBlock (ShengUfs pulls
  VirtioMmioBlock + VerifiedRoot as dependencies; RamBlock must be
  selected because build-sheng-source-storage.py compiles
  NativeRamBlock.cpp unconditionally).
- `[kernel] archives` += component:ShengUfs, component:RamBlock.
  On arm64e component:ShengUfs routes to build-sheng-source-storage.py:
  deferred IOBlockStorageDevice adapter + SourceStorage runtime +
  NativeUfs + NativeRamBlock + VerifiedRoot, authenticated against
  signed policy headers.
- defconfig: SOURCE_STORAGE=y, SOURCE_STORAGE_TABLES="userdata",
  OWNER_ROOT_AUDIT/TRUST=y (without them a mounted source root panics
  "rootvp not authenticated"), NATIVE_RAM_BLOCK=y, EXTRA_LD_ARCHIVES
  force_loads libShengSourceStorage.a. NATIVE_UFS stays unset
  (personality matching before deferred registration; sheng-27 shape).
- `[payload] root_policies` = the VROOTB01 header bundle;
  kernel_args += native-source-storage=1, native-ufs-root=1.
- patches/ruyi-source-storage.patch calls native_source_storage_start()
  from bsd_init after vfsinit() (weak import; macOS profile skips it).
- macOS profile overrides keep the minimal set until macOS root
  policies (OS/SystemOS/App) exist.

## Board runtime + policy headers (CI fetch, not committed)

build-sheng-source-storage.py needs device-package sources
(SourceStorage.cpp, SourceRootPolicies.cpp, SourceRootBinding.cpp,
BootLog.c, BootReset.c, iOS 27 stub units) and
scripts/policies/ipados-27.0.1-24A446/{OS,SystemOS}/
{manifest.header.bin (544 B), trusted-key.bin (395 B),
verification.json}.

The policy is a signed manifest over the OS root *images*, not over
device geometry: the OS profile pins the same restore images for every
board, so sheng's headers are the correct ones here too (image digests
8a12cdad…/d5b4873d…, volume UUIDs, owner anchor 73090c0a… all match;
vermeer precedent). Ruyi's 512GB userdata geometry only decides where
the userdata image sits, not the policy.

CI must run, before `./unixnu build kernel`:

    python3 device/scripts/fetch-storage-runtime.py --device device

It downloads the pinned UniXNU-sheng tarball, extracts package/ and
the policy directory into the device checkout, and verifies every
policy pin. Nothing fetched is committed to this repository.
Alternative for later: generate ruyi's own owner key + headers with
upstream scripts/make-root-policies.py from the decrypted IPSW images
(private key never committed; tables then match the new headers).

## Expected next boot (no root image installed)

fastboot boot only, userdata read-only. The runtime should panic
fail-loud naming the step, e.g. "SourceStorage: UFS start failed
(root step N: …)": step 1 host bring-up (clocks, controller map,
SMMU, NOP OUT, LUN ready), step 2 findRootLayout (LUN 0 GPT,
userdata partition, SHNGROOT manifest), step 3 window preparation
(capacity vs signed headers, <window>.vroot tables, vr_open).
Android's userdata has no SHNGROOT manifest, so step 2/3 failure is
the expected diagnostic. SM8650 unknowns: ShengUfs constants are
SM8550 (GCC clocks, apps-SMMU stream); ufshc@1d84000/ufsphy@1d80000
match ruyi, stream/clock IDs are unverified.

## Userdata image (prepare only — flashing needs separate confirmation)

Layout (SHNGROOT v2): 1 MiB manifest, OS window 9,613,344,768 B,
SystemOS window 6,016,729,088 B, data objects OS.vroot
(2,347,008 blocks × 32 B = 75,104,256 B) and SystemOS.vroot
(1,468,928 × 32 B = 47,005,696 B). Total 15,753,232,384 B
(≈14.7 GiB before 1 MiB window alignment), far inside the
516,245,401,600 B userdata partition. The .vroot tables are the
deterministic SHA-256 list of each image's 4096-byte blocks, committed
by the signed header's table_hash — computable from the decrypted
images without any private key, and vr_open accepts exactly the
matching table.

Dry-run first (writes nothing):

    ./unixnu build userdata --dry-run --os ipados-27

Then build with tables as objects (table generation script still to
write, vermeer build-vermeer-root-tables.py is the model), convert to
Android sparse for fastboot, and STOP: flashing userdata erases
Android data. Dual-boot split vs full wipe is a user decision with
backup first; nothing in this stage writes any partition.
