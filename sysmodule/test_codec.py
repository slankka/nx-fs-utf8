# SPDX-License-Identifier: GPL-2.0-only
"""Run the final linked AArch64 routines at a non-zero load address with Unicorn."""
import json
from struct import pack, unpack
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM
from unicorn.arm64_const import (UC_ARM64_REG_X0, UC_ARM64_REG_LR,
                                 UC_ARM64_REG_PC, UC_ARM64_REG_SP)
from build import BUILD, HERE, sections, layout

BASE, END, SRC, DST, STR, STACK = 0x7100000000, 0x400000, 0x401000, 0x402000, 0x403000, 0x410000


def check(key):
    uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    uc.mem_map(BASE, 0x200000)
    uc.mem_map(END, 0x10000)
    code = dict(sections(BUILD/(key+'.elf')))
    for offset, body in code.values():
        uc.mem_write(BASE+offset, body)
    _, targets, regs = layout(key)

    def call(name, a, b):
        for i, val in enumerate([a,b]):
            uc.reg_write(UC_ARM64_REG_X0+i, val)
        uc.reg_write(UC_ARM64_REG_SP, STACK)
        uc.reg_write(UC_ARM64_REG_LR, END)
        uc.emu_start(BASE+code['.'+name][0], END, count=100000)
        assert uc.reg_read(UC_ARM64_REG_PC)==END
        assert uc.reg_read(UC_ARM64_REG_SP)==STACK
        return uc.reg_read(UC_ARM64_REG_X0)

    for text in ('', 'ASCII', 'café', '中文目录', '往返测试.txt', '日本語한글', '中'*150):
        a, b = text.encode()+b'\0', (text+'\0').encode('utf-16le')
        uc.mem_write(SRC, a)
        uc.mem_write(DST, b'\xcc'*1024)
        assert call('to_u', DST, SRC)==len(text)
        assert uc.mem_read(DST, len(b))==b
        uc.mem_write(SRC, b)
        uc.mem_write(DST, b'\xcc'*1024)
        assert call('from_u', DST, SRC)==0
        assert uc.mem_read(DST, len(a))==a
    for c in 'Aé中':
        b = c.encode()
        uc.mem_write(SRC, c.encode('utf-16le'))
        uc.mem_write(DST, b'\xcc'*8)
        assert call('encode', SRC, DST)==(len(b)<<16)|2
        assert uc.mem_read(DST, min(2,len(b)))==b[:2]
        assert uc.mem_read(DST+2, 1)==b'\xcc'
        uc.mem_write(SRC,b+b'\0')
        assert call('decode', SRC,DST)==(len(b)<<16)|2
        assert uc.mem_read(DST,2)==c.encode('utf-16le')
        assert call('width', SRC,0)==len(b)
        assert call('multi', b[0],1)==int(len(b)>1)
        assert call('wide',SRC,0)==2 and call('wide_mb',ord(c),0)==0
    for name, expected in [('AB.TXT',b'AB.TXT'),('中文.txt',b'__~1.TXT')]:
        b=name.encode()
        uc.mem_write(SRC,b+b'\0')
        uc.mem_write(STR,pack('<QQII',SRC,SRC+len(b),1,0))
        assert call('shortname',DST,STR)==int(name!='AB.TXT')
        assert uc.mem_read(DST,len(expected)+1)==expected+b'\0'
        assert call('pattern',STR,1)==ord(name[0])
        assert unpack('<Q',uc.mem_read(STR,8))[0]==SRC+len(name[0].encode())
    for seq, dest, advance in [(b'a','dir_ascii',0),('中'.encode(),'dir_next',3),
                               (b'\xe4\xb8','dir_reject',0),(b'\x7f','dir_reject',0)]:
        uc.mem_write(SRC,seq)
        for i in range(29):
            uc.reg_write(UC_ARM64_REG_X0+i,0x1230+i)
        for reg,val in zip((*regs,8),(SRC,len(seq),seq[0],0)):
            uc.reg_write(UC_ARM64_REG_X0+reg,val)
        saved = [uc.reg_read(UC_ARM64_REG_X0+i) for i in range(29)]
        target = BASE+targets[dest]
        uc.emu_start(BASE+code['.directory'][0],target,count=1000)
        assert uc.reg_read(UC_ARM64_REG_PC)==target
        saved[8]=advance
        assert [uc.reg_read(UC_ARM64_REG_X0+i) for i in range(29)]==saved
        assert uc.reg_read(UC_ARM64_REG_SP)==STACK
    print('PASS',key)


if __name__ == '__main__':
    for profile in json.loads((HERE/'checksums.json').read_text()):
        check(profile)
