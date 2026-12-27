# SPDX-License-Identifier: GPL-2.0-only
"""Build-time layout of the existing nx-fs-utf8 routines in each FS variant."""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "tools"))
from check_offsets import PROFILES

# Each row is independent of the exFAT build. The three columns give the
# directory branch, first CP932 converter and pattern reader respectively.
FAT = {
    "19.0.1": (0xd4a94, 0xecd20, 0xf9190),
    "20.2.0": (0xde654, 0xf7a90, 0x103ef0),
    "20.5.0": (0xde654, 0xf7a90, 0x103ef0),
    "21.2.0": (0xe4870, 0xfda70, 0x10a200),
    "22.0.0": (0xe6f80, 0x1001d0, 0x10c960),
    "22.5.0": (0xe6f80, 0x1001d0, 0x10c960),
    "23.0.1": (0xe9fa0, 0x1031f0, 0x10f980),
    "23.5.0": (0xe9fb0, 0x103200, 0x10f990),
    "23.6.0": (0xec120, 0x105370, 0x111b00),
}


def layout(key):
    version, driver = key.split('-')
    p = PROFILES["20.2.0" if version == "20.5.0" else version]
    if driver == "fat":
        directory, codec, pattern = FAT[version]
        # FAT-only lacks one intervening exFAT function in each of these gaps.
        path = pattern + (0x1280 if version[:2] in ("19", "20") else 0x1250)
        short = path + (0x1c0 if version[:2] in ("19", "20") else 0x1b0)
    elif driver == "ex":
        directory, codec, pattern = p["dir_hook"], p["codecvt"][0], p["pattern_next_char"]
        path, short = p["path_from_unicode"], p["parse_shortname_entry"]
    else:
        raise ValueError(key)
    slots = [codec + i - p["codecvt"][0] for i in p["codecvt"]]
    path_in = path + p["path_in_unicode"] - p["path_from_unicode"]
    targets = {k: directory + p[src] - p["dir_hook"] for k, src in
               (("dir_ascii", "dir_ascii_checks"), ("dir_next", "dir_scan_continue"),
                ("dir_reject", "dir_reject"))}
    # Keep the bodies separate. In particular, the codec called by the full
    # path converter is NOT the two-byte temporary-buffer callback.
    pattern_size = {"19": 0x290, "20": 0x290, "21": 0x260}.get(version[:2], 0x250)
    sections = [
        ("decode", slots[0], slots[1]-slots[0], "oem2unicode_utf8"),
        ("encode", slots[1], 0x1d0, "encode_temporary unicode2oem_utf8 dir_check"),
        ("width", slots[2], 0x40, "oem_char_width_utf8"),
        ("multi", slots[3], 0x50, "is_oem_mb_utf8"),
        ("wide", slots[4], 0x10, "unicode_char_width_utf8"),
        ("wide_mb", slots[5], 8, "is_unicode_mb_utf8"),
        ("pattern", pattern, pattern_size, "get_next_char_of_pattern_utf8 is_sfn_ascii _ZZ*utf8_dir_validate_cpp*"),
        ("from_u", path, path_in-path, "transform_from_unicode_to_normal_utf8"),
        ("to_u", path_in, 0xa0, "transform_in_unicode_utf8"),
        ("shortname", short, 0x690, "parse_short_name_utf8_fat next_name_codepoint "
          "_ZZ*next_name_codepoint* append_alias_part utf8_dir_validate_cpp"),
        ("directory", directory, 4, "dir_entry"),
    ]
    # Two former sanitizers fall inside replaced functions. Only the third
    # instruction is still executed. On 21.2 the KIP leaves all three alone.
    if p["sanitize"][2]:
        check = short + p["sanitize"][2] - p["parse_shortname_entry"]
        sections.append(("filter", check, 4, "allow_utf8"))
    return sections, targets, p["regs"]


def guard_ranges(key):
    sections, targets, _ = layout(key)
    for name, off, size, _ in sections:
        if name == "directory":
            lo = min(off-32, *targets.values())
            yield lo, max(off, *targets.values()) + 16 - lo
        elif name == "filter":
            yield off-16, 36
        else:
            yield off, size
