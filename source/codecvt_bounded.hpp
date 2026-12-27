// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "codecvt_utf8.hpp"

static inline pf_s32 unicode2oem_bounded_utf8(const pf_u16* src, pf_s8* dst) {
    const pf_u16 u = src[0];
    if (u < 0x80) { /* ASCII: 1 byte + NUL fits a u16 temp */
        dst[0] = static_cast<pf_s8>(u);
        dst[1] = 0;
        return (1 << 16) | 2;
    }
    if (u < 0x800) { /* 2-byte UTF-8: 2 bytes without a trailing NUL */
        dst[0] = static_cast<pf_s8>(0xC0 | (u >> 6));
        dst[1] = static_cast<pf_s8>(0x80 | (u & 0x3F));
        return (2 << 16) | 2;
    }
    /* 3-byte UTF-8 cannot fit a two-byte DBCS temporary: write only two bytes
     * (never overflow) but report the true 3-byte width so length/bound
     * accounting stays UTF-8-correct.  Byte-level SFN/pattern matching treats
     * the lead byte like a DBCS lead via is_oem_mb (same classification). */
    dst[0] = static_cast<pf_s8>(0xE0 | (u >> 12));
    dst[1] = static_cast<pf_s8>(0x80 | ((u >> 6) & 0x3F));
    return (3 << 16) | 2;
}
