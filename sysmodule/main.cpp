// SPDX-License-Identifier: GPL-2.0-only
// One boot2 pass. Never use FS, SM, or the heap while FS is stopped.
#include <switch.h>
#include <cstdio>
#include "plan.hpp"

namespace {
using namespace utf8;
#include "catalog.hpp"

constexpr u64 FsProgramId = 0x0100000000000000ULL;
Snapshot snapshot;
const char *profile_name = "none";
Result last_error;
u32 version;
bool ready;

struct FsText {
    Handle debug;
    u64 base, size;

    bool read(u32 off, void *out, u32 n) {
        return off <= size && n <= size-off &&
               R_SUCCEEDED(last_error = svcReadDebugProcessMemory(out, debug, base+off, n));
    }
    bool write(u32 off, const void *in, u32 n) {
        return off <= size && n <= size-off &&
               R_SUCCEEDED(last_error = svcWriteDebugProcessMemory(debug, in, base+off, n));
    }
    bool idle(const Profile &p) {
        u64 ids[128];
        s32 n = 0;
        if (R_FAILED(last_error = svcGetThreadList(&n, ids, 128, debug)) || n <= 0 || n > 128)
            return false;
        for (int i=0; i<n; ++i) {
            ThreadContext context{};
            if (R_FAILED(last_error = svcGetDebugThreadContext(&context, debug, ids[i], RegisterGroup_CpuAll)))
                return false;
            for (unsigned j=0; j<p.count; ++j) {
                const auto &part = p.parts[j];
                const u64 start = base + part.offset;
                if (context.pc.x - start < part.length || context.lr - start < part.length)
                    return false;
            }
        }
        return true;
    }
};

Outcome patch_fs(Handle debug) {
    const Profile *found = nullptr;
    FsText text{};
    // emuMMC can prepend page-aligned code in the same executable mapping.
    u64 address = 0;
    do {
        MemoryInfo info{};
        u32 page = 0;
        if (R_FAILED(last_error = svcQueryDebugProcessMemory(&info, &page, debug, address)))
            return Outcome::ReadError;
        address = info.addr + info.size;
        if ((info.type & 0xff) != MemType_CodeStatic || info.perm != Perm_Rx ||
            info.size < 0x180000 || info.size > 0x400000) continue;
        for (u64 shift = 0; shift + 0x180000 <= info.size; shift += 0x1000) {
            FsText candidate{debug, info.addr + shift, info.size - shift};
            for (const auto &p : profiles) {
                if (p.version != version || !snapshot.matches(candidate, p)) continue;
                if (found) return Outcome::Ambiguous;
                found = &p;
                text = candidate;
            }
        }
    } while (address);
    if (!found) return Outcome::Unsupported;
    profile_name = found->name;
    return snapshot.apply(text, *found);
}

const char *run() {
    bool supported = false;
    for (const auto &p : profiles) supported |= p.version == version;
    if (!supported) return "unsupported_version";
    // FS is an initial KIP, outside pm:dmnt's list of launched applications.
    u64 lo = 0, hi = 0;
    if (R_FAILED(last_error = svcGetSystemInfo(&lo, SystemInfoType_InitialProcessIdRange,
            INVALID_HANDLE, InitialProcessIdRangeInfo_Minimum)) ||
        R_FAILED(last_error = svcGetSystemInfo(&hi, SystemInfoType_InitialProcessIdRange,
            INVALID_HANDLE, InitialProcessIdRangeInfo_Maximum)) || hi < lo || hi-lo >= 64)
        return "initial_process_range_failed";
    u64 known = 0;
    bool excluded[64]{};
    for (unsigned retry=0; retry<20; ++retry) {
        if (retry) svcSleepThread(150000000);
        for (u64 pid=lo; pid<=hi; ++pid) {
            if (excluded[pid-lo] || (known && known!=pid)) continue;
            Handle h = INVALID_HANDLE;
            if (R_FAILED(last_error = svcDebugActiveProcess(&h, pid))) continue;
            DebugEventInfo event{};
            const bool valid = R_SUCCEEDED(last_error = svcGetDebugEvent(&event, h)) &&
                               event.type == DebugEventType_CreateProcess;
            if (!valid || event.info.create_process.program_id != FsProgramId ||
                event.info.create_process.process_id != pid) {
                svcCloseHandle(h);
                excluded[pid-lo] = valid;
                continue;
            }
            known = pid;
            const auto result = patch_fs(h);
            svcCloseHandle(h);
            switch (result) {
                case Outcome::Busy: break;
                case Outcome::ReadError: return "preflight_failed";
                case Outcome::Unsupported: return "unknown_or_modified_fs";
                case Outcome::Ambiguous: return "multiple_matches";
                case Outcome::Applied: return "applied_verified";
                case Outcome::Restored: return "failed_rolled_back";
                case Outcome::RestoreFailed: return "rollback_failed";
            }
            break;
        }
    }
    return known ? "fs_busy" : "attach_failed";
}

constexpr char LogPath[FS_MAX_PATH] = "/config/nx-fs-utf8/status.ini";
constexpr char Other[FS_MAX_PATH] = "/atmosphere/contents/4200000066736370/flags/boot2.flag";
constexpr char Stop[FS_MAX_PATH] = "/config/nx-fs-utf8/disable.flag";
constexpr char Config[FS_MAX_PATH] = "/config";
constexpr char Folder[FS_MAX_PATH] = "/config/nx-fs-utf8";

bool absent(FsFileSystem &sd, const char *path) {
    FsDirEntryType type{};
    const Result rc = fsFsGetEntryType(&sd, path, &type);
    return R_VALUE(rc) == 0x202; // FS PathNotFound. Any other error fails closed.
}

bool report(FsFileSystem &sd, const char *status) {
    char line[256];
    const int n = std::snprintf(line, sizeof(line),
        "[boot]\nhos=%u.%u.%u\nprofile=%s\nstatus=%s\nlast_svc=0x%08x\n",
        HOSVER_MAJOR(version), HOSVER_MINOR(version), HOSVER_MICRO(version),
        profile_name, status, last_error);
    if (n<0 || static_cast<size_t>(n)>=sizeof(line)) return false;
    FsFile file{};
    if (R_FAILED(fsFsOpenFile(&sd, LogPath, FsOpenMode_Write, &file))) return false;
    const bool ok = R_SUCCEEDED(fsFileSetSize(&file, n)) &&
                    R_SUCCEEDED(fsFileWrite(&file, 0, line, n, FsWriteOption_Flush));
    fsFileClose(&file);
    return ok;
}
} // namespace

extern "C" {
u32 __nx_applet_type = AppletType_None;
u32 __nx_fs_num_sessions = 1;
void __libnx_initheap() {
    alignas(16) static char heap[0x4000];
    extern char *fake_heap_start, *fake_heap_end;
    fake_heap_start = heap;
    fake_heap_end = heap + sizeof(heap);
}
void __appInit() {
    if (R_FAILED(smInitialize())) return;
    if (R_SUCCEEDED(setsysInitialize())) {
        SetSysFirmwareVersion fw{};
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw))) {
            version = MAKEHOSVERSION(fw.major, fw.minor, fw.micro);
            hosversionSet(version);
        }
        setsysExit();
    }
    ready = R_SUCCEEDED(fsInitialize());
    smExit();
}
void __appExit() {
    if (ready) fsExit();
}
}

int main() {
    FsFileSystem sd{};
    if (!ready || R_FAILED(fsOpenSdCardFileSystem(&sd))) return 0;
    fsFsCreateDirectory(&sd, Config);
    fsFsCreateDirectory(&sd, Folder);
    fsFsCreateFile(&sd, LogPath, 0, 0);
    if (report(sd, "checking")) {
        const char *result = !absent(sd, Stop) ? "disabled_or_sd_error" :
                             !absent(sd, Other) ? "fs_codepage_flag_or_sd_error" : run();
        report(sd, result);
    }
    fsFsClose(&sd);
    return 0;
}
