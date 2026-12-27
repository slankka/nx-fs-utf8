#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Verify a local stock image against a reviewed profile. Nothing is installed."""
import argparse
import json
import zlib
from pathlib import Path
from layout import HERE, guard_ranges, layout
from check_offsets import load_text

def verify(key, image):
    text = load_text(image)
    guards = list(guard_ranges(key))
    expected = json.loads((HERE/'checksums.json').read_text())[key]
    if len(expected) != len(guards):
        raise ValueError("wrong guard count")
    for section, (off, size), crc in zip(layout(key)[0], guards, expected):
        if len(text) < off+size or zlib.crc32(text[off:off+size]) != int(crc, 16):
            raise ValueError(f"{key}: mismatch in {section[0]}")
    print(f"{key}: PASS ({len(guards)} regions)")
    return text

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key", choices=json.loads((HERE/'checksums.json').read_text()))
    parser.add_argument("image", type=Path)
    parser.add_argument("--fixture", action="store_true", help="save .text in ignored build/ for test_plan")
    args = parser.parse_args()
    data = verify(args.key, args.image)
    if args.fixture:
        folder = HERE/'build'
        folder.mkdir(exist_ok=True)
        (folder/(args.key+'.text')).write_bytes(data)
