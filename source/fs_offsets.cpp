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
 * Offset tables for each supported FS version (exFAT variants, 19.0.0–23.6.0).
 *
 * Offsets derived from nx-filesystem-utf8 project's build_patches22.py.
 * All values are relative to the decompressed FS .text section. The KIP1
 * header is not part of the runtime mapping addressed by fs_code_base.
 */

#include "fs_offsets.h"

/* SHA-256 hash prefixes (first 8 bytes) — matches fusee_stratosphere.cpp */
const u8 g_fs_hashes[FsVer_Count][8] = {
    /* FsVer_19_0_0_Exfat */
    { 0xED, 0xA8, 0x78, 0x68, 0xA4, 0x49, 0x07, 0x50 },
    /* FsVer_20_2_0_Exfat — FS_proper.nso SHA256 ADEDF4BC5886210C... */
    { 0xAD, 0xED, 0xF4, 0xBC, 0x58, 0x86, 0x21, 0x0C },
    /* FsVer_21_2_0_Exfat */
    { 0x56, 0x25, 0x17, 0xA1, 0x92, 0xC3, 0xC8, 0xF0 },
    /* FsVer_22_0_0_Exfat */
    { 0xFB, 0x0B, 0x68, 0xDB, 0x24, 0x03, 0xD1, 0x19 },
    /* FsVer_22_5_0_Exfat */
    { 0xD4, 0x45, 0x28, 0x29, 0x5B, 0x41, 0x92, 0xBA },
    /* FsVer_23_0_1_Exfat — FS.kip1 SHA256 FDAF163288E10805... (fw 23.0.1,
     * shared by 23.0.0). Structurally 22.5.0 shifted by +0x3030. */
    { 0xFD, 0xAF, 0x16, 0x32, 0x88, 0xE1, 0x08, 0x05 },
    /* FsVer_23_5_0_Exfat — FS.kip1 SHA256 7B902837F2002749...
     * (BootImagePackageExFAT 010000000000081b, SDK 23.3.0.0). */
    { 0x7B, 0x90, 0x28, 0x37, 0xF2, 0x00, 0x27, 0x49 },
    /* FsVer_19_0_1_Fat32 — FAT-only FS.kip1 SHA256 D94C6815F8F50A20...
     * (BootImagePackage 0100000000000819). Verified 16/16 guards against
     * FS_proper.nso (NOS0, .text 0x1BF8A4). */
    { 0xD9, 0x4C, 0x68, 0x15, 0xF8, 0xF5, 0x0A, 0x20 },
    /* FsVer_23_6_0_Exfat — FS.kip1 SHA256 18A5C20ACA04AD0C... */
    { 0x18, 0xA5, 0xC2, 0x0A, 0xCA, 0x04, 0xAD, 0x0C },
};

/*
 * Size of the unicode2oem replacement code (~0x130 bytes).
 * This determines where the NOP cave starts.
 */
#define UNI2OEM_CODE_SIZE 0x130

/*
 * Offset tables. Register usage:
 *   19.x/20.x:   name_reg=25 (X25), bound_reg=19 (X19), byte_reg=9 (W9)
 *   21.2.0:      name_reg=28 (X28), bound_reg=9  (X9),  byte_reg=10 (W10)
 *   22.x+:       name_reg=26 (X26), bound_reg=24 (X24), byte_reg=9 (W9)
 */
const FsCodecvtOffsets g_fs_codecvt_offsets[FsVer_Count] = {
    /* FsVer_19_0_0_Exfat */
    {
        { 0xFEAC0, 0xFEC30, 0xFEE00, 0xFEE40, 0xFEE90, 0xFEEA0 },
        { 0xF5888, 0xF5B48, 0xF6638 },
        0xD4AF4, 0xD4A90, 0xD4AF8, 0xD4B20,
        25, 19, 9, 0,
        0xFEC30 + UNI2OEM_CODE_SIZE,  /* cave */
        0xFEE00 - (0xFEC30 + UNI2OEM_CODE_SIZE), /* cave_size */
        { 0x39C00008, 0x12001D0A }, 0x54FFFCE3,
        /* High-level UTF-8/FAT32 path hooks, instruction-aligned against the
         * 19.0.1 ExFAT-capable FS image (FS_proper.nso SHA256 04CC7A78...). */
        0xF5840, 0xF5960, 0xD10143FF, 0xA9BC7BFD,
        0xF44E0, 0xD10103FF,
        {
            { 0xF4D68, 0x54000261 },
            { 0xF5EE0, 0xF9400F48 },
            { 0xF5EE4, 0xD63F0100 },
            { 0x108510, 0x97FFB288 },
            { 0x1085A8, 0x2A0003F5 },
            { 0x1086BC, 0x52800055 },
        },
        0xF5AC0, 0xA9BA7BFD,
        /* F59: no exFAT anchor. PrFILE2 source proves codeset is CP932-only,
         * never flipped at mount (p_setcode called once from InitModule), so
         * a mount anchor cannot work. Dispatcher is fixed: slot0 full / slot1
         * bounded. */
        0x0, 0x0, 0x0,
        /* rtld */
        0x275F0, -0x50, 0x54FFFD81,
    },
    /* FsVer_20_2_0_Exfat */
    {
        { 0x109440, 0x1095B0, 0x109780, 0x1097C0, 0x109810, 0x109820 },
        { 0x100618, 0x1008D8, 0x1013C8 },
        0xDE6B4, 0xDE650, 0xDE6B8, 0xDE6E0,
        25, 19, 9, 0,
        0x1095B0 + UNI2OEM_CODE_SIZE,
        0x109780 - (0x1095B0 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0A }, 0x54FFFCE3,
        0x1005D0, 0x1006F0, 0xD10143FF, 0xA9BC7BFD,
        0xFF270, 0xD10103FF,
        {
            { 0x1005D4, 0xA9017BFD },
            { 0x1005E4, 0x910043FD },
            { 0x100704, 0x39400028 },
            { 0xFF2A0, 0x7100053F },
            { 0x10086C, 0xD108C3FF },
            { 0x100890, 0x940363A0 },
        },
        /* F59: no exFAT anchor (see 19.0.1 note). */
        0x100850, 0xA9BA7BFD,
        0x0, 0x0, 0x0,
        /* rtld */
        0x2B594, -0x4C, 0x54FFFDA1,
    },
    /* FsVer_21_2_0_Exfat — full codecvt + dir hook (capstone-verified).
     * Dir hook at 0xE48D0 (b.lo→0xE4864), byte in W10 (ldrb w10,[x28,x8]).
     * Control flow: W10/X8/X28/W20, differs from 22.x W9/X8/X26/X24. */
    {
        { 0x10ECC0, 0x10EE10, 0x10EFE0, 0x10F020, 0x10F070, 0x10F080 },
        { 0, 0, 0 },
        0xE48D0, 0xE4864, 0xE48D4, 0xE48C0,
        28, 9, 10, 0,
        0x10EE10 + UNI2OEM_CODE_SIZE,
        0x10EFE0 - (0x10EE10 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0B }, 0x54FFFCA3,
        0x105ED0, 0x105FE0, 0xD10103FF, 0xA9BC7BFD,
        0x104BA0, 0xD10103FF,
        {
            { 0x105ED4, 0xA9017BFD },
            { 0x105EE4, 0x528005C8 },
            { 0x105FF4, 0x39400028 },
            { 0x104BC4, 0x7100053F },
            { 0x10615C, 0xD10903FF },
            { 0x106180, 0x94035E70 },
        },
        0x106140, 0xA9BA7BFD,
        0x0, 0x0, 0x0,  /* F59: no exFAT anchor */
        /* rtld */
        0x2E1C0, -0x4C, 0x54FFFDA1,
    },
    /* FsVer_22_0_0_Exfat */
    {
        { 0x111520, 0x111670, 0x111840, 0x111880, 0x1118D0, 0x1118E0 },
        { 0x108784, 0x108A30, 0x109584 },
        0xE7040, 0xE70C0, 0xE7044, 0xE7088,
        26, 24, 9, 0,
        0x111670 + UNI2OEM_CODE_SIZE,
        0x111840 - (0x111670 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0B }, 0x54000409,
        0x108740, 0x108850, 0xD10103FF, 0xA9BC7BFD,
        0x107410, 0xD10103FF,
        {
            { 0x108744, 0xA9017BFD },
            { 0x108754, 0x528005C8 },
            { 0x108864, 0x39400028 },
            { 0x107434, 0x7100053F },
            { 0x1089CC, 0xD10903FF },
            { 0xE70C0, 0xD29FBEE1 },
        },
        0x1089B0, 0xA9BA7BFD,
        0x0, 0x0, 0x0,  /* F59: no exFAT anchor */
        /* rtld */
        0x2DED0, -0x4C, 0x54FFFDA1,
    },
    /* FsVer_22_5_0_Exfat — identical to 22.0.0 */
    {
        { 0x111520, 0x111670, 0x111840, 0x111880, 0x1118D0, 0x1118E0 },
        { 0x108784, 0x108A30, 0x109584 },
        0xE7040, 0xE70C0, 0xE7044, 0xE7088,
        26, 24, 9, 0,
        0x111670 + UNI2OEM_CODE_SIZE,
        0x111840 - (0x111670 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0B }, 0x54000409,
        0x108740, 0x108850, 0xD10103FF, 0xA9BC7BFD,
        0x107410, 0xD10103FF,
        {
            { 0x108744, 0xA9017BFD },
            { 0x108754, 0x528005C8 },
            { 0x108864, 0x39400028 },
            { 0x107434, 0x7100053F },
            { 0x1089CC, 0xD10903FF },
            { 0xE70C0, 0xD28A9041 },
        },
        0x1089B0, 0xA9BA7BFD,
        0x0, 0x0, 0x0,  /* F59: no exFAT anchor */
        /* rtld */
        0x2DED0, -0x4C, 0x54FFFDA1,
    },
    /* FsVer_23_0_1_Exfat — fw 23.0.1 FS.kip1 (SHA256 FDAF163288E10805...).
     * Equals the 22.5.0 table shifted by +0x3030: a single ~0x3030-byte code
     * insertion before dir_hook, verified byte-identical at every hook anchor
     * (all 6 codecvt slots, dir_hook/ascii/scan, path_from/in, pattern, SFN,
     * sanitize TBNZ sites, and the 0x153-byte cave).  The ONLY field that is
     * not a pure shift is identity_checks[5] — the MOV immediate sitting at
     * dir_reject (0xE70C0 -> 0xEA0F0): 0xD28A9041 -> 0xD2822461. */
    {
        { 0x114550, 0x1146A0, 0x114870, 0x1148B0, 0x114900, 0x114910 },
        { 0x10B7B4, 0x10BA60, 0x10C5B4 },
        0xEA070, 0xEA0F0, 0xEA074, 0xEA0B8,
        26, 24, 9, 0,
        0x1146A0 + UNI2OEM_CODE_SIZE,
        0x114870 - (0x1146A0 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0B }, 0x54000409,
        0x10B770, 0x10B880, 0xD10103FF, 0xA9BC7BFD,
        0x10A440, 0xD10103FF,
        {
            { 0x10B774, 0xA9017BFD },
            { 0x10B784, 0x528005C8 },
            { 0x10B894, 0x39400028 },
            { 0x10A464, 0x7100053F },
            { 0x10B9FC, 0xD10903FF },
            { 0xEA0F0, 0xD2822461 },
        },
        0x10B9E0, 0xA9BA7BFD,
        0x0, 0x0, 0x0,  /* F59: no exFAT anchor */
        /* rtld */
        0x2F530, -0x4C, 0x54FFFDA1,
    },
    /* FsVer_23_5_0_Exfat — fw 23.5.0 FS.kip1 (SHA256 7B902837F2002749...).
     *
     * NOT a constant shift of the whole image.  Byte-level alignment of the
     * 23.0.1 and 23.5.0 .text gives four bands:
     *   [0x00000..0x576B8)  97.96% identical at delta 0
     *   [0x576B8..0x58E28)  genuinely rewritten (string/path helpers)
     *   [0x58E28..0x1E65AC) 95.19% identical at delta +0x10 -- one extra
     *                        4-instruction prologue was inserted early in
     *                        the image, so everything after it moved by 0x10
     *   [0x1E65AC..0x1E92A4) 99.20% identical at delta 0 (tail realigned)
     *
     * Every fs_codecvt anchor sits inside the +0x10 band and was re-derived
     * individually from the disassembly (same mnemonic, same operands, same
     * neighbours) -- not by blindly adding 0x10.  The 0xA0-byte code cave
     * (0x1147E0) is byte-identical, and Directory::Read still keeps the
     * contract the trampoline relies on: name=X26, bound=X24, byte=W9,
     * scan index=X8.
     *
     * The only non-shift field is identity_checks[5], the MOV immediate at
     * dir_reject: 0xD2822461 (mov x1,#0x1123) -> 0xD28F7C81 (mov x1,#0x7be4).
     * 22.5.0 had 0xD28A9041 in the same slot, so this immediate changes on
     * every release and is the most reliable version fingerprint we have. */
    {
        { 0x114560, 0x1146B0, 0x114880, 0x1148C0, 0x114910, 0x114920 },
        { 0x10B7C4, 0x10BA70, 0x10C5C4 },
        0xEA080, 0xEA100, 0xEA084, 0xEA0C8,
        26, 24, 9, 0,
        0x1146B0 + UNI2OEM_CODE_SIZE,
        0x114880 - (0x1146B0 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0B }, 0x54000409,
        0x10B780, 0x10B890, 0xD10103FF, 0xA9BC7BFD,
        0x10A450, 0xD10103FF,
        {
            { 0x10B784, 0xA9017BFD },
            { 0x10B794, 0x528005C8 },
            { 0x10B8A4, 0x39400028 },
            { 0x10A474, 0x7100053F },
            { 0x10BA0C, 0xD10903FF },
            { 0xEA100, 0xD28F7C81 },
        },
        0x10B9F0, 0xA9BA7BFD,
        0x0, 0x0, 0x0,  /* F59: no exFAT anchor */
        /* rtld */
        0x2F530, -0x4C, 0x54FFFDA1,
    },
    /* FsVer_19_0_1_Fat32 — FAT-only FS (BootImagePackage 0819).
     * Values cross-checked against AMS-19.0.1/FAT/pk2_out/ini1_out/FS_proper.nso
     * (NOS0 text @0x1000 size 0x1BF8A4, SHA256 D94C6815...): all 16 guards pass.
     *
     * FAT32 has no NOP region, so the code cave sits INSIDE the dead body of
     * unicode2oem (entry 0xECE90 is overwritten with a B, making everything
     * after it unreachable).  The trampoline installer writes there. */
    {
        { 0xECD20, 0xECE90, 0xED060, 0xED0A0, 0xED0F0, 0xED100 },
        { 0xFA458, 0xFA658, 0xFB148 },
        0xD4A94, 0xD4A30, 0xD4A98, 0xD4AC0,
        25, 19, 9, 0,
        0xECF44,                          /* cave: verified in patches.ini */
        0xED060 - 0xECF44,                /* cave_size = 0x11C */
        { 0x39C00008, 0x12001D0A }, 0x54FFFCE3,
        0xFA410, 0xFA530, 0xD10143FF, 0xA9BC7BFD,
        0xF9190, 0xD10103FF,
        {
            { 0xF9938, 0x54000261 },
            { 0xFA9F0, 0xF9400F48 },
            { 0xFA9F4, 0xD63F0100 },
            { 0xF5D5C, 0x94000F69 },
            { 0xF5DF4, 0x2A0003F5 },
            { 0xF5EB0, 0x52800055 },
        },
        0xFA5D0, 0xA9BA7BFD,
        0x0, 0x0, 0x0,  /* F59: no exFAT anchor */
        /* rtld */
        0x275F0, -0x50, 0x54FFFD81,
    },
    /* FsVer_23_6_0_Exfat — hook regions moved by +0x2170 from 23.5.0;
     * RTLD did not move, and the directory rejection immediate changed. */
    {
        { 0x1166D0, 0x116820, 0x1169F0, 0x116A30, 0x116A80, 0x116A90 },
        { 0x10D934, 0x10DBE0, 0x10E734 },
        0xEC1F0, 0xEC270, 0xEC1F4, 0xEC238,
        26, 24, 9, 0,
        0x116820 + UNI2OEM_CODE_SIZE,
        0x1169F0 - (0x116820 + UNI2OEM_CODE_SIZE),
        { 0x39C00008, 0x12001D0B }, 0x54000409,
        0x10D8F0, 0x10DA00, 0xD10103FF, 0xA9BC7BFD,
        0x10C5C0, 0xD10103FF,
        {
            { 0x10D8F4, 0xA9017BFD },
            { 0x10D904, 0x528005C8 },
            { 0x10DA14, 0x39400028 },
            { 0x10C5E4, 0x7100053F },
            { 0x10DB7C, 0xD10903FF },
            { 0xEC270, 0xD2911BC1 },
        },
        0x10DB60, 0xA9BA7BFD,
        0x0, 0x0, 0x0,
        0x2F530, -0x4C, 0x54FFFDA1,
    },
};
