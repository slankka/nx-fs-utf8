# nx-fs-utf8 — UTF-8 filenames for Nintendo Switch

`nx-fs-utf8` is a **Horizon OS (HOS) firmware patch** for the Nintendo Switch
filesystem module (`FS.kip1`). A compatible bootloader merges the patch into
the existing FS process at boot. Apps can use UTF-8 paths without linking a
library or recompiling.

The patch fixes both filename conversion and directory listing. An app can
create `中文目录/往返测试.txt`, reopen it by name and see both names in directory
listings. The SD card stores standard UTF-16 long filenames that Windows,
macOS and Linux can read.

## Choose one installation method

- **FS Overlay KIP** uses a compatible bootloader. Its support matrix and
  installation instructions follow below.
- **[Experimental Atmosphère sysmodule](sysmodule/README.md)** runs once at
  boot2 and needs no custom loader. Build with `make sysmodule`. It has its
  own FAT-only and exFAT-capable profiles. HOS 23.0.1 has passed filename
  tests on hardware; other supported versions have been tested offline only.

**Do not enable both, or combine either with fs-codepage.** Reboot after
switching methods. The KIP hardware results below apply only to the KIP.

## FS Overlay KIP support matrix

One FS Overlay KIP works on **sysMMC and emuMMC**. The columns show **SD card
formats**. For either format, select **FAT32 + exFAT** when installing HOS
with Daybreak.

| HOS version | exFAT | FAT32 |
|---|:---:|:---:|
| 19.0.0 / 19.0.1 | ✅ | ✅ |
| 20.2.0 / 20.5.0 | ✅ | ✅ |
| 21.2.0 | ✅ | ✅ |
| 22.0.0 | ✅ | ✅ |
| 22.5.0 | ✅ | ✅ |
| 23.0.0 / 23.0.1 | ✅ | ✅ |
| 23.5.0 | ✅ | ✅ |
| **23.6.0** | ✅ | ✅ |

**HOS 23.6.0 passed all three [filename tests](#test-program) on hardware.**

## How the patch fits into memory

On **emuMMC**, the bootloader shifts the emuMMC code and `FS.kip1` together
to make room for `fs_codecvt` at the start of the FS process. All three share
one address space. On **sysMMC**, the emuMMC code is absent, so `FS.kip1`
follows the patch directly.

![FS process layout from low to high addresses on emuMMC: fs_codecvt, emuMMC code, then FS.kip1](docs/fs-overlay-comic.png)

The diagram shows the layout at load time. The patch then installs its
filename hooks in memory, leaving the original `FS.kip1` on storage intact.

## Requirements

- **To run** — Atmosphère and an FS Overlay loader compatible with your HOS
  version, such as [hekate-fs-overlay](https://github.com/slankka/hekate-fs-overlay/releases).
- **To build** — devkitPro with devkitA64 and libnx, GNU Make and Python 3.9+.
  The repository includes the KIP packer.

## Build

```sh
export DEVKITPRO=/opt/devkitpro
make -j4
```

The build produces `fs_codecvt_dual.elf` and **`fs_codecvt_dual_unpacked.kip`**.
Deploy only the unpacked KIP. Run `make clean` to remove build outputs.

### Reproducibility

For a byte-for-byte comparison, use the same source revision, toolchain and
absolute checkout path. A different path can change the 20-byte GNU build ID
and the file hash even when the compiled code is identical.

## Deployment

Download `fs_codecvt_dual_unpacked.kip` from
[Releases](https://github.com/slankka/nx-fs-utf8/releases) or build it locally.

### Hekate with FS Overlay support

1. Copy the KIP to `sdmc:/bootloader/fsoverlays/`.
2. Keep the loader's matching `bootloader/sys/emummc.kipm` on the SD card.
   Hekate needs its process capabilities even on sysMMC.
3. Add this line to your existing Atmosphère boot entry in
   `bootloader/hekate_ipl.ini`.

```ini
fsoverlay=bootloader/fsoverlays/fs_codecvt_dual_unpacked.kip
```

Keep your existing sysMMC or emuMMC selection. **Never load the overlay with
`kip1=`**. It runs inside FS and cannot start as a separate process.
Omit `kip1patch=emummc` and `stock=1` from this entry.

### Fusee with FS Overlay support

Copy the KIP to `sdmc:/atmosphere/fs_overlays/fs_codecvt_dual_unpacked.kip`.

## Test program

Install the [test dependencies](test_program/README.md) and run
`bash test_program/build.sh`. Copy `test_program/sdmc2.nro` to `sdmc:/switch/`
and launch it from the Homebrew Menu after booting with the patch.

**Back up `sdmc:/ROM/中文目录/往返测试.txt` first.** The test overwrites this
file and leaves it on the card. Expect three `PASS` results for reading and
writing the file, finding `中文目录` in `/ROM` and finding `往返测试.txt` inside it.

## Limitations

- Filenames support Unicode's Basic Multilingual Plane only. Characters that
  need four UTF-8 bytes, including many emoji, are unsupported.
- FAT32's legacy 8.3 short names can still lose characters.

## Safety

Back up important data before testing. The overlay checks the FS build before
applying any hooks and skips them if the signatures do not match.

To disable the patch, remove the `fsoverlay=` line in Hekate or the overlay
KIP from Fusee's `fs_overlays/` directory, then reboot.

## License and credits

Copyright © 2026 slankka and contributors. Licensed under
[GPL-2.0-only](LICENSE).

The startup and runtime code derives from Atmosphère's emuMMC project by
m4xw and Atmosphere-NX. See [NOTICE](NOTICE) for attribution and the
maintainer's statement on AI-assisted development.
