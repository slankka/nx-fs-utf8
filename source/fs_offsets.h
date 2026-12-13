/*
 * Copyright (c) 2026 slankka
 * SPDX-License-Identifier: GPL-2.0-only
 */

/*
 * Copyright (c) 2024 Atmosphere-NX
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * PF_CHARCODE slot offsets and utf8dir hook offsets for each FS version.
 * All offsets are relative to the decompressed FS .text section. They do not
 * include the 0x100-byte KIP1 file header.
 */

#pragma once
#include "utils/types.h"

/* FS version enum — matches fusee's FsVersion ordering */
enum FsVersion : u32 {
    /* exFAT variants */
    FsVer_19_0_0_Exfat  = 0,
    FsVer_20_2_0_Exfat  = 1,
    FsVer_21_2_0_Exfat  = 2,
    FsVer_22_0_0_Exfat  = 3,
    FsVer_22_5_0_Exfat  = 4,
    FsVer_23_0_1_Exfat  = 5,
    FsVer_23_5_0_Exfat  = 6,

    /* FAT-only variants (BootImagePackage 0100000000000819).
     * Distinct binaries from the exFAT-capable ones: they do not merely differ
     * by a displacement, so they need their own table. */
    FsVer_19_0_1_Fat32  = 7,

    FsVer_23_6_0_Exfat  = 8,
    FsVer_Count         = 9,
};

struct FsOpcodeCheck {
    u32 offset;
    u32 opcode;
};

/* Complete offsets for one FS version.
 * codecvt[6]: function entry offsets for the 6 PF_CHARCODE slots.
 * sanitize[3]: TBNZ→NOP sites in the ASCII filter.
 * dir_hook/dir_reject/dir_ascii_checks/dir_scan_continue: utf8dir hook points.
 * name_reg: 25 for 19.x/20.x, 28 for 21.2.0, 26 for 22.x+
 * bound_reg: 19 for 19.x/20.x, 9 for 21.2.0, 24 for 22.x+
 * byte_reg: register holding the current filename byte (9=W9, 10=W10)
 */
struct FsCodecvtOffsets {
    u32 codecvt[6];        /* oem2u, uni2oem, oem_char_width,
                               is_oem_mb, uni_char_width, is_uni_mb */
    u32 sanitize[3];
    u32 dir_hook;
    u32 dir_reject;
    u32 dir_ascii_checks;
    u32 dir_scan_continue;
    u8  name_reg;          /* name base register (25/28/26) */
    u8  bound_reg;         /* loop bound register (19/9/24) */
    u8  byte_reg;          /* filename byte register (9=W9, 10=W10) */
    u8  _pad;              /* explicit padding to keep u32 alignment */
    u32 cave;              /* computed: uni2oem + sizeof(uni2oem_replacement) */
    u32 cave_size;         /* computed: aux[0] - cave */
    u32 codecvt_entry[2];  /* exact original first two instructions */
    u32 dir_hook_opcode;   /* exact original instruction at dir_hook */
    u32 path_from_unicode; /* VFiPFPATH_transformFromUnicodeToNormal */
    u32 path_in_unicode;   /* VFiPFPATH_transformInUnicode */
    u32 path_from_entry;   /* exact original first instruction */
    u32 path_in_entry;     /* exact original first instruction */
    u32 pattern_next_char; /* VFiPFPATH_GetNextCharOfPattern */
    u32 pattern_entry;     /* exact original first instruction */
    FsOpcodeCheck identity_checks[6]; /* additional exact-image guards */
    u32 parse_shortname_entry;  /* VFiPFPATH_parseShortName entry */
    u32 parse_shortname_entry_opcode; /* exact original prologue */
    u32 exfat_mount_entry;   /* exFAT boot-checksum verify fn entry (anchor).
                              * Fires ONLY on the exFAT mount success path
                              * (ams-reverse-engineering-agent, fw19.0.1:
                              * 0x0E2BA0).  Set to fs_codecvt_note_exfat_path. */
    u32 exfat_mount_opcode;  /* exact original first instruction (guard) */
    u32 exfat_cave;          /* writable+executable dead spot for the probe
                              * machine code (0 = skip anchor hooking) */

    /* --- rtld hook (required after prepending, see docs/sysnand-rtld-hook.md) ---
     *
     * Once FS is shifted, its RTLD walk over `.dynamic` fails its final
     * check for one entry and FS aborts before main(). emuMMC carries a
     * workaround for exactly this: it overwrites the trailing `b.cond` of
     * that loop with an unconditional branch, so the entry is skipped.
     *
     * rtld           : offset of that `b.cond` inside .text
     * rtld_delta     : signed byte delta from the branch to its target.
     *                  Read from the instruction itself at runtime, so this
     *                  field is a documentation/verification aid only.
     * rtld_opcode    : exact original instruction (guard) */
    u32 rtld;
    s32 rtld_delta;
    u32 rtld_opcode;
};

/* SHA-256 hash prefix (first 8 bytes) for each supported FS version.
 * These identify the exact FS binary. */
extern const u8 g_fs_hashes[FsVer_Count][8];

/* Offset table for each supported FS version. */
extern const FsCodecvtOffsets g_fs_codecvt_offsets[FsVer_Count];
