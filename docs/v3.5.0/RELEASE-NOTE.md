# v3.5.0 — HOS 23.6.0 Support

**Status: test candidate.** The 23.6.0 profile has been checked against the
original FS image, but has **not** been tested on hardware.

Adds an FS Overlay profile for the **exFAT-capable FS driver** in HOS 23.6.0.
The UTF-8 conversion and existing profiles are unchanged from v3.4.0.

## What's new

- Add the 23.6.0 exFAT-capable FS offset table and opcode guards.
- Add the matching profile to `tools/check_offsets.py`.
- Retain the existing SysNAND and emuMMC overlay paths.

The reference 23.6.0 FS KIP has SHA-256 prefix `18A5C20ACA04AD0C`.
Compared with 23.5.0, the relevant hook regions move by `+0x2170`, while the
RTLD site remains at `0x2F530` and the directory rejection immediate changes.
The profile was checked against the actual image, not just inferred from a
uniform offset.

## Compatibility and limitations

The 23.6.0 profile targets the **exFAT-capable firmware FS driver**. It does
not target the FAT-only firmware FS driver. This describes the installed
firmware driver, not the SD card's format: a FAT32-formatted SD card can be
used with the exFAT-capable driver.

| HOS | SysNAND | emuMMC |
|---|---|---|
| 19.0.1 | offset verified | tested (3/3) |
| 20.2.0 | offset verified | tested (3/3) |
| 21.2.0 | offset verified | offset verified |
| 22.0.0 | offset verified | offset verified |
| 22.5.0 | offset verified | offset verified |
| 23.0.0 / 23.0.1 | tested (3/3) | tested (3/3) |
| 23.5.0 | offset verified | offset verified |
| **23.6.0** | **offset verified; hardware test pending** | **offset verified; hardware test pending** |

- **tested (3/3):** earlier real-hardware checks for CJK creation/path lookup
  and directory enumeration; this is not a new v3.5.0 regression result.
- **offset verified:** static checks against the corresponding FS image, not
  proof of successful boot or filesystem behavior on that configuration.

The 23.6.0 candidate matched all 20 recorded opcode guards against the
exFAT-capable reference image. It did not match the tested 23.5.0 or 23.6.0
FAT-only images. Boot, file creation, lookup and enumeration on 23.6.0 remain
unverified. Back up the SD card and emuMMC before testing.

## Requirements and installation

Use an Atmosphère build supporting HOS 23.6.0 and an overlay-aware loader such
as [hekate-fs-overlay](https://github.com/slankka/hekate-fs-overlay) with
23.6.0 support. On emuMMC, use a **relocatable** `emummc.kipm` with the
23.6.0 offsets. The upstream 23.6.0 FAT-only emuMMC table has duplicate GC and
NAND accessor offsets and needs further verification; do not rely on that
combination.

1. Put the candidate KIP at
   `bootloader/fsoverlays/fs_codecvt_dual_unpacked.kip`.
2. Ensure `bootloader/sys/emummc.kipm` is present even on SysNAND: the loader
   needs its capabilities when merging the overlay.
3. Configure `fsoverlay=` in `bootloader/hekate_ipl.ini`:

```ini
[CFW - FS UTF-8]
pkg3=atmosphere/package3
fsoverlay=bootloader/fsoverlays/fs_codecvt_dual_unpacked.kip
emummcforce=1
```

For SysNAND use `emummc_force_disable=1` instead of `emummcforce=1`. Do not
load the overlay with `kip1=`, combine `fsoverlay=` with `stock=1`, or add
`kip1patch=emummc`.

To roll back the overlay, remove the `fsoverlay=` line. The original FS image
on storage is not modified.

## Verification

To check the profile against your own 23.6.0 exFAT-capable FS image:

```sh
python tools/check_offsets.py <FS.kip1> --profile 23.6.0 --window 8
```

The previously built candidate bundled with hekate-fs-overlay
`v6.5.6-fs-patched` has these values:

```text
File:    fs_codecvt_23.6.0_unpacked.kip
Size:    11,508 bytes
SHA-256: 06e2c04fb57db0a9faafdfc1a2b50c5fd157619586f6618fd768f0df3a936d72
```

This checksum identifies that candidate only; it is not a checksum for a
future v3.5.0 release asset. Rebuilds can differ in their GNU build ID.

## Attribution

Copyright (c) 2026 slankka and contributors. Licensed under GPL-2.0-only; see
[LICENSE](../../LICENSE) and [NOTICE](../../NOTICE).
