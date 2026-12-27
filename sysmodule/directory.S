/* SPDX-License-Identifier: GPL-2.0-only
 * Directory::Read, same three continuations as source/main.cpp.
 * Live registers differ between FS builds. No FP/SIMD in the codec.
 */
.section .text.dir_check, "ax"
.global dir_check
dir_check:
    sub sp, sp, #160
    stp x0, x1, [sp]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x9, x10, [sp, #64]
    stp x11, x12, [sp, #80]
    stp x13, x14, [sp, #96]
    stp x15, x16, [sp, #112]
    stp x17, x18, [sp, #128]
    str x30, [sp, #144]
    mov w0, BYTE_REG
    mov x1, x8
    mov x2, NAME_REG
    mov x3, LIMIT_REG
    bl utf8_dir_validate_cpp
    mov x8, x0
    cmp w1, #1
    ldp x0, x1, [sp]
    ldp x2, x3, [sp, #16]
    ldp x4, x5, [sp, #32]
    ldp x6, x7, [sp, #48]
    ldp x9, x10, [sp, #64]
    ldp x11, x12, [sp, #80]
    ldp x13, x14, [sp, #96]
    ldp x15, x16, [sp, #112]
    ldp x17, x18, [sp, #128]
    ldr x30, [sp, #144]
    add sp, sp, #160
    b.lo dir_reject
    b.eq dir_ascii
    b dir_next

.section .text.dir_entry, "ax"
    b dir_check

.section .text.allow_utf8, "ax"
    nop
