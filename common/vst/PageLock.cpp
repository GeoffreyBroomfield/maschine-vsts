// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH

#include "PageLock.h"

#if defined(__linux__)
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace lab::vst {

#if defined(__linux__)
namespace {

const char *mappingPath(const char *line, char *path, size_t pathSize)
{
    const char *p = line;
    for (int field = 0; field < 5; ++field) {
        while (*p == ' ' || *p == '\t')
            ++p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
            ++p;
    }
    while (*p == ' ' || *p == '\t')
        ++p;
    if (!*p || *p == '\n')
        return nullptr;
    const size_t length = std::min(std::strcspn(p, "\r\n"), pathSize - 1);
    std::memcpy(path, p, length);
    path[length] = '\0';
    return path;
}

void lockLibraryContaining(const void *anchor)
{
    FILE *maps = std::fopen("/proc/self/maps", "r");
    if (!maps)
        return;
    char line[1024];
    char libraryPath[512] = {};
    const uintptr_t address = reinterpret_cast<uintptr_t>(anchor);
    while (std::fgets(line, sizeof(line), maps)) {
        unsigned long start = 0;
        unsigned long end = 0;
        if (std::sscanf(line, "%lx-%lx", &start, &end) != 2)
            continue;
        if (address < start || address >= end)
            continue;
        mappingPath(line, libraryPath, sizeof(libraryPath));
        break;
    }
    auto lockMappings = [&](int pass) {
        if (!libraryPath[0])
            return;
        std::rewind(maps);
        while (std::fgets(line, sizeof(line), maps)) {
            unsigned long start = 0;
            unsigned long end = 0;
            unsigned long offset = 0;
            char perms[5] = {};
            if (std::sscanf(line, "%lx-%lx %4s %lx", &start, &end, perms, &offset) != 4 || perms[0] != 'r')
                continue;
            char path[512];
            if (!mappingPath(line, path, sizeof(path)) || std::strcmp(path, libraryPath) != 0)
                continue;
            const bool executable = perms[2] == 'x';
            const bool writable = perms[1] == 'w';
            // Code first, then relocations and data; the ELF header mapping is never read again.
            bool selected = false;
            if (pass == 0)
                selected = executable;
            else if (pass == 1)
                selected = writable && !executable;
            else
                selected = !executable && !writable && offset != 0;
            if (!selected)
                continue;
            // Best-effort: RLIMIT_MEMLOCK or a locked-down host can refuse the lock, and the
            // mapping stays usable either way.
            ::mlock(reinterpret_cast<const void *>(start), static_cast<size_t>(end - start));
        }
    };
    lockMappings(0);
    lockMappings(1);
    lockMappings(2);
    std::fclose(maps);
}

} // namespace
#endif

void lockLibraryPages()
{
#if defined(__linux__)
    static std::once_flag once;
    std::call_once(once, [] {
        static const char anchor = 0;
        lockLibraryContaining(&anchor);
    });
#endif
}

bool lockInstance(const void *object, size_t size)
{
#if defined(__linux__)
    if (!object || size == 0)
        return false;
    const long page = ::sysconf(_SC_PAGESIZE);
    if (page <= 0)
        return false;
    const uintptr_t base = reinterpret_cast<uintptr_t>(object) & ~(static_cast<uintptr_t>(page) - 1);
    const uintptr_t end =
        (reinterpret_cast<uintptr_t>(object) + size + static_cast<uintptr_t>(page) - 1) &
        ~(static_cast<uintptr_t>(page) - 1);
    // Best-effort under RLIMIT_MEMLOCK; false means the host did not grant the lock.
    return ::mlock(reinterpret_cast<const void *>(base), static_cast<size_t>(end - base)) == 0;
#else
    (void)object;
    (void)size;
    return false;
#endif
}

void unlockInstance(const void *object, size_t size)
{
#if defined(__linux__)
    if (!object || size == 0)
        return;
    const long page = ::sysconf(_SC_PAGESIZE);
    if (page <= 0)
        return;
    const uintptr_t base = reinterpret_cast<uintptr_t>(object) & ~(static_cast<uintptr_t>(page) - 1);
    const uintptr_t end =
        (reinterpret_cast<uintptr_t>(object) + size + static_cast<uintptr_t>(page) - 1) &
        ~(static_cast<uintptr_t>(page) - 1);
    ::munlock(reinterpret_cast<const void *>(base), static_cast<size_t>(end - base));
#else
    (void)object;
    (void)size;
#endif
}

} // namespace lab::vst
