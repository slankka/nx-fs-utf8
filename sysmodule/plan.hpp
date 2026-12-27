// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>
#include <cstring>

namespace utf8 {
struct Part {
    uint32_t offset, length, crc, write_offset, write_size;
    const uint8_t *bytes;
};
struct Profile {
    const char *name;
    uint32_t version;
    const Part *parts;
    unsigned count;
};

enum class Outcome { Unsupported, Ambiguous, Busy, ReadError, Applied, Restored, RestoreFailed };
constexpr unsigned Capacity = 6144;
struct Snapshot {
    uint8_t original[Capacity], verify[Capacity];
    // CRC is an exact-build compatibility check, not an authentication mechanism.
    static uint32_t checksum(const uint8_t *p, unsigned size) {
        uint32_t r = ~0u;
        while (size--) {
            r ^= *p++;
            for (int i = 0; i < 8; ++i)
                r = (r >> 1) ^ (0xedb88320u & (0u - (r & 1)));
        }
        return ~r;
    }

    template<class Memory>
    bool matches(Memory &mem, const Profile &p) {
        for (unsigned i = 0; i < p.count; ++i) {
            auto &s = p.parts[i];
            if (s.length > Capacity || s.write_offset < s.offset ||
                s.write_offset - s.offset + s.write_size > s.length ||
                !mem.read(s.offset, original, s.length) ||
                checksum(original, s.length) != s.crc) return false;
        }
        return true;
    }

    template<class Memory>
    Outcome apply(Memory &mem, const Profile &p) {
        // Snapshot every original range before changing any of them.
        unsigned used = 0;
        for (unsigned i = 0; i < p.count; ++i) {
            auto &s = p.parts[i];
            if (s.length > Capacity - used || s.write_offset < s.offset ||
                s.write_offset - s.offset + s.write_size > s.length ||
                !mem.read(s.offset, original + used, s.length) ||
                checksum(original + used, s.length) != s.crc) return Outcome::ReadError;
            used += s.length;
        }
        if (!mem.idle(p)) return Outcome::Busy;
        unsigned done = 0;
        for (unsigned i = 0; i < p.count; ++i) {
            auto &s = p.parts[i];
            done += s.length;
            if (mem.write(s.write_offset, s.bytes, s.write_size) &&
                mem.read(s.write_offset, verify, s.write_size) &&
                !std::memcmp(verify, s.bytes, s.write_size)) continue;

            // Include the failed write. A short/failed transfer may have touched bytes.
            bool restored = true;
            for (unsigned j = i+1; j; --j) {
                auto &r = p.parts[j-1];
                done -= r.length;
                const auto *old = original + done + (r.write_offset - r.offset);
                mem.write(r.write_offset, old, r.write_size);
                if (!mem.read(r.write_offset, verify, r.write_size) ||
                    std::memcmp(verify, old, r.write_size)) restored = false;
            }
            return restored ? Outcome::Restored : Outcome::RestoreFailed;
        }
        return Outcome::Applied;
    }
};
} // namespace utf8
