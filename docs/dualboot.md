# Dual-boot split runbook (prepare only — nothing here is executed)

User decision 2026-12-26: dual-boot split, keep Android. This file is
the plan; **every destructive step needs its own explicit user
confirmation before it runs**. No step below has been performed.

State: storage3 hardware probe panicked at root step 3 (manifest
rejected) — UFS + GPT + userdata read all pass on SM8650. The runtime
now prefers a GPT partition named `unixnu` and falls back to
`userdata` (fetch-storage-runtime.py patches ShengUfs RootLayout.h in
CI; host-tested against upstream tests/RootLayout.cpp plus
unixnu-only / unixnu-preferred / duplicate-userdata cases). Before
the split, probes behave exactly as storage3; after the split, the
same boot image finds `unixnu` first. Data store and log-reserve
windows are partition-relative (NativeUfs.cpp), so they follow.

## Sizes (recommendation)

Root image 15,753,805,824 B ≈ 14.67 GiB + 1 GiB log reserve
(log-reserve default 1024 MiB; keep it for the whole life of the
install — changing it moves the Data store) + 4 MiB guard.

| Partition | data_gib | Slack | Needs free |
| --- | ---: | ---: | ---: |
| **128 GiB (recommended)** | **96** | ≈16 GiB | ≥ ~150 GB real free |
| 64 GiB (fallback) | 32 | ≈16 GiB | ≥ ~80 GB real free |

data_gib is `[payload.runtime] data_gib` (sheng iPadOS uses 215 on a
480 GiB userdata). Ruyi board has no runtime section yet; add it with
the chosen value when the payload runtime is wired — do not add it
blind, an unvalidated key may fail payload build. The store window is
refused if it overlaps root image + guard, so oversizing fails loud
at boot, not silently.

## Step 0 — confirm free space (read-only, user runs)

    su -c 'df -h /data; df -B1 /data'
    su -c 'cat /proc/mounts | grep /data'   # F2FS options: encryption, checkpoint
    su -c 'dumpsys diskstats'               # cross-check vs Settings stats bug

Real free was estimated ~240 GB from the corrected screenshot
(app data 213.56 GB) but never df-confirmed; Settings headline is
known-wrong (+200 GB). Gate: ≥150 GB → 128 GiB plan; 80–150 GB →
64 GiB plan; <80 GB → stop, clean up first.

## Step 1 — backups (read-only, before anything destructive)

- GPT both copies, off-device:
  `su -c 'dd if=/dev/block/sda of=/sdcard/gpt-primary.bin bs=4096 count=34'`
  plus backup GPT at disk end (count from sgdisk -p / parted print);
  also `sgdisk --backup` if available in recovery. Verify sizes and
  copy to the vivo host. Record `fastboot getvar all` output
  (includes max-download-size, still uncollected).
- Partition table dump: `su -c 'ls -l /dev/block/by-name/; cat /proc/partitions'`
  (userdata = sda33, super = sda32 per recon; re-confirm).
- Userdata: media/DCIM, app data exports, authenticator seeds, chat
  backups, root module list + configs. Full /data backup if space
  allows on vivo.
- Current slot boot/init_boot/vendor_boot/recovery images (already in
  ~/workspace/ruyi-ota for stock; re-dump patched init_boot).
- Stock ROM OS4.0.3.0.XNICNXM reachable from vivo; recovery entry
  rehearsed; battery > 80%.

## Step 2 — shrink F2FS (DESTRUCTIVE, separate confirmation)

Android /data is F2FS with metadata encryption (file-based +
metadata). Shrinking is the riskiest step:

- `resize.f2fs` shrink support is limited: upstream resize.f2fs can
  shrink only in restricted cases and refuses many encrypted /
  checkpointed volumes; a failed shrink can corrupt metadata.
  Verify exact behavior on this f2fs-tools version first, offline,
  in recovery with /data unmounted. Never shrink mounted.
- Safer alternative if shrink refuses: backup /data, format userdata
  smaller (mkfs.f2fs with same encryption flags), restore. That is
  effectively a wipe+restore — needs its own confirmation and a
  verified backup.
- Shrink target: leave Android ≥ 32 GiB headroom above current use
  after carving the unixnu partition. Align new partition start to
  1 MiB (256 × 4 KiB LBA).
- After shrink: boot Android once, confirm /data mounts, apps and
  encryption intact, df matches expectation. Do not proceed on any
  F2FS fsck error.

## Step 3 — GPT edit (DESTRUCTIVE, separate confirmation)

In recovery / fastbootd or root shell with userdata unmounted:

- Shrink `userdata` GPT entry end LBA to the shrunk F2FS size.
- Add new entry named exactly `unixnu` (runtime matches UTF-16LE
  name), type GUID Linux filesystem (0FC63DAF-8483-4772-8E79-3D69D8477DE4)
  or basic data; unique GUID fresh. Runtime validates: entry bounds
  inside usable range, no overlaps, no duplicate unixnu/userdata.
- Keep entry count ≤128 and entries LBA geometry unchanged
  (runtime rejects entriesLba outside 2..64).
- Update both primary and backup GPT + CRCs (sgdisk does this).
- Risks: ABL/OTA/recovery may expect stock layout; OTA can fail or
  revert; recovery "format data" must not touch unixnu. vbmeta/AVB
  does not cover userdata, so no vbmeta change.
- Verify: reboot Android, /data intact; `ls -l /dev/block/by-name/`
  shows unixnu; fastboot boot storage3 image — panic should now be
  step 3 against the empty unixnu partition (manifest rejected),
  proving selection switched. That probe is read-only.

## Step 4 — flash root image (DESTRUCTIVE, separate confirmation)

- Image from CI (ci/build-userdata.yml.draft; dry-run first, see
  docs/userdata-plan.md): 15,753,805,824 B in <2 GiB pieces,
  reassemble + SHA-256 verify on vivo/Flip before flashing.
- `fastboot flash unixnu userdata-root.img` from vivo host.
  Unproven: max-download-size, host app limits for 15.7 GB raw.
  Sparse-split (img2simg) if needed; each chunk < max-download-size.
  Root `dd` to /dev/block/by-name/unixnu is possible but bypasses
  fastboot checks — not for first install.
- First boot: fastboot boot the kernel image, menu Boot xnu.
  Expect root mount past step 3; Data store first opens read-only
  (data-persist=1) before enabling writes (data-persist=2) — kernel
  args change is its own step.

## Rollback

- Before Step 2: nothing to roll back.
- After GPT edit, Android intact: restore GPT backup (both copies),
  grow F2FS back (resize.f2fs grow is the supported direction),
  reboot, verify df.
- After flashing unixnu: GPT restore + grow as above; unixnu
  contents abandoned. Android data untouched throughout if Steps
  2–3 went clean.
- If F2FS shrink corrupts /data: restore from Step 1 backup /
  stock ROM reflash. This is the worst case and why Step 1 gates
  everything.

## Open items

- df-confirmed free space (Step 0) — decides 128 vs 64 GiB.
- resize.f2fs shrink viability on this volume (test in recovery,
  read-only checks first: `fsck.f2fs -n` equivalent).
- max-download-size + vivo free space for image staging.
- payload runtime wiring + data_gib value; root_match_volume_uuid
  ADT key question (docs/userdata-plan.md).
- Remaining 25 unmapped prelink slots may still be hit after root
  mount; handle by caller decode as before.
