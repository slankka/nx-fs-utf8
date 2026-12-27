// SPDX-License-Identifier: GPL-2.0-only
#include "codecvt_bounded.hpp"
extern "C" pf_s32 encode_temporary(const pf_u16* src, pf_s8* dst) {
    return unicode2oem_bounded_utf8(src, dst);
}
