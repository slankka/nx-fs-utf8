#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build the boot2 sysmodule with devkitA64, libnx and switch-tools."""
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import zipfile

from layout import HERE, guard_ranges, layout

BUILD = HERE / 'build'
DIST = HERE / 'dist'
SDK = Path(os.environ['DEVKITPRO'])
NX = SDK / 'libnx'
PREFIX = str(SDK / 'devkitA64/bin/aarch64-none-elf-')
TOOLS = SDK / 'tools/bin'
FLAGS = ['-std=gnu++17', '-Os', '-Wall', '-Wextra', '-Werror', '-fno-rtti',
         '-fno-exceptions', '-fno-stack-protector', '-ffunction-sections',
         '-fdata-sections', '-march=armv8-a', '-mtune=cortex-a57']


def run(*args):
    subprocess.run(args, cwd=HERE, check=True)


def sections(elf):
    """Read the linked ELF64 section table without extra Python dependencies."""
    data = elf.read_bytes()
    if data[:6] != b'\x7fELF\x02\x01' or data[18:20] != b'\xb7\x00':
        raise ValueError(elf)
    offset, = struct.unpack_from('<Q', data, 40)
    stride, count, names = struct.unpack_from('<HHH', data, 58)
    table = [struct.unpack_from('<IIQQQQIIQQ', data, offset+i*stride) for i in range(count)]
    for n, kind, flags, addr, off, size, *_ in table:
        if not (flags & 2) or not size:
            continue
        if kind != 1 or flags & 1 or not flags & 4:
            raise ValueError(f'Unexpected non-code section in {elf}')
        k = table[names][4]+n
        yield data[k:data.index(0, k)].decode(), (addr, data[off:off+size])


def compile_codec():
    for src, out in [('../source/codecvt_utf8.cpp', 'codec'), ('bounded.cpp', 'bounded')]:
        obj = BUILD / (out+'.o')
        run(PREFIX+'g++', *FLAGS, '-I../source', '-mgeneral-regs-only', '-ffreestanding',
            '-fno-jump-tables', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables',
            '-fno-pic', '-c', src, '-o', obj)
        relocs = subprocess.check_output([PREFIX+'objdump', '-r', obj], text=True)
        for reloc in re.findall(r'R_AARCH64_\w+', relocs):
            if reloc not in ('R_AARCH64_CALL26','R_AARCH64_JUMP26','R_AARCH64_PREL32'):
                raise ValueError(f'Unsupported codec relocation {reloc}')


def link(key):
    entries, targets, regs = layout(key)
    obj = BUILD / (key+'.o')
    run(PREFIX+'gcc', f'-DNAME_REG=x{regs[0]}', f'-DLIMIT_REG=x{regs[1]}',
        f'-DBYTE_REG=w{regs[2]}', '-c', 'directory.S', '-o', obj)
    script = BUILD / (key+'.ld')
    lines = [f'{name} = {addr};' for name, addr in targets.items()] + ['SECTIONS {']
    end = 0
    for name, addr, limit, symbols in sorted(entries, key=lambda e:e[1]):
        if addr < end:
            raise ValueError(f'{key} {name} overlaps preceding function')
        end = addr + limit
        parts = ' '.join('*(.text.'+s+')' for s in symbols.split())
        lines.append(f'.{name} {addr} : {{ {parts} }}')
    lines.extend(['/DISCARD/ : { *(.text.oem2unicode_dbcs_safe) *(.text.allow_utf8) *(.eh_frame*) }','}'])
    script.write_text('\n'.join(lines)+'\n')
    elf = BUILD / (key+'.elf')
    run(PREFIX+'ld', '-T', script, '-o', elf, BUILD/'codec.o', BUILD/'bounded.o', obj)
    code = dict(sections(elf))
    for name, addr, limit, symbols in entries:
        start, body = code.pop('.'+name)
        if start != addr or not body or len(body)>limit or len(body)%4:
            raise ValueError(f'{key} {name}: {len(body)} bytes, limit {limit}')
        yield addr, body
    if code:
        raise ValueError(f'Unassigned sections: {list(code)}')


def catalog():
    checks = json.loads((HERE/'checksums.json').read_text())
    lines, variants, arrays = [], [], {}
    for number, (key, crcs) in enumerate(checks.items()):
        edits, guards = list(link(key)), list(guard_ranges(key))
        if len(edits) != len(guards) or len(guards) != len(crcs) or sum(n for _, n in guards)>6144:
            raise ValueError(key)
        rows = []
        for (addr, payload), (off, size), crc in zip(edits, guards, crcs):
            if not (off <= addr and addr+len(payload) <= off+size):
                raise ValueError(f'Unverified write for {key}')
            if payload not in arrays:
                arrays[payload] = 'bytes'+str(len(arrays))
                lines.append('static const uint8_t '+arrays[payload]+'[] = {' +
                             ','.join(map(str,payload))+'};')
            rows.append(f'{{{off},{size},0x{crc}u,{addr},{len(payload)},{arrays[payload]}}}')
        lines.append(f'static const Part parts{number}[] = {{'+','.join(rows)+'};')
        ver = key.split('-')[0].replace('.',',')
        variants.append(f'{{"{key}",MAKEHOSVERSION({ver}),parts{number},{len(rows)}}}')
    lines.append('static const Profile profiles[] = {\n'+',\n'.join(variants)+'\n};')
    (BUILD/'catalog.hpp').write_text('\n'.join(lines)+'\n')
    print(f'{len(variants)} FS profiles, {sum(map(len, arrays))} bytes of distinct code')


def package():
    exe = BUILD/'exefs'
    exe.mkdir(exist_ok=True)
    tid = json.loads((HERE/'module.json').read_text())['program_id'][2:]
    run(PREFIX+'g++', *FLAGS, '-mtp=soft', '-fPIE', '-D__SWITCH__', '-Ibuild',
        '-isystem', NX/'include', '-specs='+str(NX/'switch.specs'),
        'main.cpp', '-L'+str(NX/'lib'), '-lnx', '-o', BUILD/'nx-fs-utf8.elf')
    run(TOOLS/'elf2nso', BUILD/'nx-fs-utf8.elf', exe/'main')
    run(TOOLS/'npdmtool', 'module.json', exe/'main.npdm')
    root = DIST/'atmosphere/contents'/tid
    (root/'flags').mkdir(parents=True, exist_ok=True)
    (root/'flags/boot2.flag').write_bytes(b'')
    (root/'toolbox.json').write_text(json.dumps(dict(name='nx-fs-utf8',tid=tid,requires_reboot=True,version='0.1.0'),indent=2)+'\n')
    if set(os.listdir(exe)) != {'main','main.npdm'}:
        raise ValueError('Unexpected files in build/exefs')
    run(TOOLS/'build_pfs0', exe, root/'exefs.nsp')
    out = DIST/'nx-fs-utf8-sysmodule.zip'
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        def add(path, name):
            info = zipfile.ZipInfo(str(name).replace(os.sep, '/'))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            info.create_system = 3
            z.writestr(info, path.read_bytes())

        for filename in ['exefs.nsp','toolbox.json','flags/boot2.flag']:
            add(root/filename, (root/filename).relative_to(DIST))
        for path in [HERE/'README.md', HERE.parent/'NOTICE', HERE.parent/'LICENSE']:
            add(path, 'nx-fs-utf8-docs/'+path.name)
    print(out, hashlib.sha256(out.read_bytes()).hexdigest())


if __name__ == '__main__':
    BUILD.mkdir(exist_ok=True)
    compile_codec()
    catalog()
    package()
