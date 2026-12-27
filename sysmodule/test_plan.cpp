// SPDX-License-Identifier: GPL-2.0-only
// Runs the exact boot planner on copies of user-supplied .text images.
#include "plan.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace utf8;
#define MAKEHOSVERSION(a,b,c) ((a<<16)|(b<<8)|c)
#include "catalog.hpp"

struct Model {
    std::vector<uint8_t> data;
    int fault = -1, writes = 0;
    bool busy = false, stuck = false, corrupt = false;
    bool read(unsigned a, void *out, unsigned n) {
        if (a+n > data.size()) return false;
        std::memcpy(out, data.data()+a, n);
        return true;
    }
    bool write(unsigned a, const void *in, unsigned n) {
        assert(a+n <= data.size());
        if (writes++ == fault) {
            std::memcpy(data.data()+a, in, n);
            data[a] ^= 1;
            return corrupt; // successful return with wrong read-back
        }
        if (stuck && fault>=0 && writes>fault) return false;
        std::memcpy(data.data()+a, in, n);
        return true;
    }
    bool idle(const Profile &) { return !busy; }
};

int main() {
    Snapshot snap{};
    unsigned count = 0;
    for (const auto &p : profiles) {
        std::ifstream f(std::string("build/")+p.name+".text", std::ios::binary);
        if (!f) continue;
        Model m{{std::istreambuf_iterator<char>(f), {}}};
        const auto clean = m.data;
        assert(snap.matches(m, p));
        for (const auto &other : profiles)
            if (other.version==p.version && &other!=&p) assert(!snap.matches(m, other));
        m.busy = true;
        assert(snap.apply(m,p)==Outcome::Busy && m.writes==0);
        m.busy = false;
        for (unsigned i=0; i<p.count; ++i) {
            auto &s = p.parts[i];
            m.data[s.write_offset] ^= 1;
            m.writes = 0;
            assert(!snap.matches(m,p));
            assert(snap.apply(m,p)==Outcome::ReadError && m.writes==0);
            m.data = clean;
            for (bool corrupt : {false,true}) {
                m.fault=i;
                m.corrupt=corrupt;
                m.writes=0;
                assert(snap.apply(m,p)==Outcome::Restored && m.data==clean);
            }
        }
        m.fault=0;
        m.writes=0;
        m.stuck=true;
        assert(snap.apply(m,p)==Outcome::RestoreFailed);
        m.data=clean;
        m.fault=-1;
        m.writes=0;
        assert(snap.apply(m,p)==Outcome::Applied && m.writes==int(p.count));
        assert(!snap.matches(m,p));
        for (unsigned i=0;i<p.count;++i) {
            auto &s=p.parts[i];
            assert(!std::memcmp(m.data.data()+s.write_offset,s.bytes,s.write_size));
        }
        std::printf("PASS %s (%u parts)\n",p.name,p.count);
        ++count;
    }
    std::printf("Tested %u profiles\n", count);
    return count ? 0 : 1;
}
