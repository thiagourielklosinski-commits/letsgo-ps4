#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

/*
 * Orbis implementation of the guest address-space allocator.
 *
 * FreeBSD mmap/mprotect replace Win32 VirtualAlloc/VirtualProtect. Orbis has
 * no GetWriteWatch equivalent, so mem_written conservatively reports tracked
 * heap/alias ranges as dirty; this preserves correctness at the cost of extra
 * texture refresh work until a native page-dirty tracker is implemented.
 */
#include <cerrno>
#include <cstring>
#include <map>
#include <mutex>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

#include "rt.h"

namespace rt {
namespace {
std::mutex g_mem;
struct Region { uint64_t size; uint32_t type, perm; };
std::map<uint64_t, Region> g_map;
uint64_t g_heap_size;
uint64_t g_tls_next = kTlsBase;
uint64_t g_used;

constexpr uint64_t kPage = 0x1000;

uint64_t page_down(uint64_t value) { return value & ~(kPage - 1); }
uint64_t page_up(uint64_t value) { return (value + kPage - 1) & ~(kPage - 1); }

bool decommit(uint64_t addr, uint64_t size) {
    /* Replace committed pages with fresh inaccessible pages, releasing backing. */
    void* mapped = mmap(reinterpret_cast<void*>(addr), static_cast<size_t>(size),
                        PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
    return mapped == reinterpret_cast<void*>(addr);
}

void reserve(uint64_t base, uint64_t size, const char* what) {
    void* p = mmap(reinterpret_cast<void*>(base), static_cast<size_t>(size),
                   PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (p == MAP_FAILED) {
        fatal("could not reserve the %s region at 0x%llx (+0x%llx): errno %d",
              what, (unsigned long long)base, (unsigned long long)size, errno);
    }
    if (reinterpret_cast<uint64_t>(p) != base) {
        munmap(p, static_cast<size_t>(size));
        fatal("Orbis mmap placed the %s region at 0x%llx instead of 0x%llx",
              what, (unsigned long long)reinterpret_cast<uint64_t>(p),
              (unsigned long long)base);
    }
}

void untrack_locked(uint64_t addr, uint64_t size) {
    const uint64_t end = addr + size;
    auto it = g_map.upper_bound(addr);
    if (it != g_map.begin()) --it;
    while (it != g_map.end() && it->first < end) {
        const uint64_t start = it->first, stop = start + it->second.size;
        const Region region = it->second;
        if (stop <= addr) { ++it; continue; }
        it = g_map.erase(it);
        if (start < addr) g_map[start] = {addr - start, region.type, region.perm};
        if (stop > end) g_map[end] = {stop - end, region.type, region.perm};
    }
}
} // namespace

void mem_init() {
    reserve(kHeapBase, kHeapRegionSize, "heap");
    reserve(kAliasBase, kAliasSize, "alias");
    reserve(kStackBase, kStackSize, "stack");
    reserve(kTlsBase, kTlsSize, "TLS");
}

bool mem_written(uint64_t addr, uint64_t size) {
    (void)addr;
    (void)size;
    /* Safe fallback: do not miss CPU writes on a platform without write-watch. */
    return true;
}

bool mem_commit(uint64_t addr, uint64_t size) {
    if (!size || addr + size < addr) return false;
    const uint64_t start = page_down(addr);
    const uint64_t end = page_up(addr + size);
    return mprotect(reinterpret_cast<void*>(start), static_cast<size_t>(end - start),
                    PROT_READ | PROT_WRITE) == 0;
}

void mem_track(uint64_t addr, uint64_t size, uint32_t type, uint32_t perm) {
    std::lock_guard<std::mutex> lock(g_mem);
    untrack_locked(addr, size);
    g_map[addr] = {size, type, perm};
}

void mem_untrack(uint64_t addr, uint64_t size) {
    std::lock_guard<std::mutex> lock(g_mem);
    untrack_locked(addr, size);
}

MemInfo mem_query(uint64_t addr) {
    std::lock_guard<std::mutex> lock(g_mem);
    MemInfo info{};
    auto it = g_map.upper_bound(addr);
    const uint64_t free_end = it == g_map.end() ? (1ull << 39) : it->first;
    if (it != g_map.begin()) {
        auto previous = std::prev(it);
        if (addr < previous->first + previous->second.size) {
            info.addr = previous->first;
            info.size = previous->second.size;
            info.type = previous->second.type;
            info.perm = previous->second.perm;
            return info;
        }
        info.addr = previous->first + previous->second.size;
    }
    info.size = free_end - info.addr;
    info.type = kMemFree;
    return info;
}

uint64_t mem_heap_set_size(uint64_t size) {
    std::lock_guard<std::mutex> lock(g_mem);
    if (size > kHeapRegionSize) return 0;
    if (size > g_heap_size) {
        const uint64_t start = kHeapBase + g_heap_size;
        if (mprotect(reinterpret_cast<void*>(start), static_cast<size_t>(size - g_heap_size),
                     PROT_READ | PROT_WRITE) != 0) return 0;
    } else if (size < g_heap_size) {
        const uint64_t start = kHeapBase + size;
        const uint64_t length = g_heap_size - size;
        if (!decommit(start, length)) return 0;
    }
    untrack_locked(kHeapBase, kHeapRegionSize);
    if (size) g_map[kHeapBase] = {size, kMemHeap, 3};
    g_heap_size = size;
    return kHeapBase;
}

uint64_t mem_heap_size() { return g_heap_size; }

uint64_t mem_readable(uint64_t addr) {
    const MemInfo info = mem_query(addr);
    if (info.type == kMemFree || !(info.perm & 1) || addr < info.addr) return 0;
    return info.size - (addr - info.addr);
}

uint64_t mem_used() { return g_used + g_heap_size; }

uint32_t mem_map_alias(uint64_t dst, uint64_t src, uint64_t size) {
    if (!mem_commit(dst, size)) return 0xD401;
    std::memcpy(reinterpret_cast<void*>(dst), reinterpret_cast<const void*>(src),
                static_cast<size_t>(size));
    const uint64_t start = page_down(src);
    const uint64_t end = page_up(src + size);
    if (mprotect(reinterpret_cast<void*>(start), static_cast<size_t>(end - start), PROT_NONE) != 0) {
        decommit(page_down(dst), page_up(dst + size) - page_down(dst));
        return 0xD401;
    }
    const MemInfo info = mem_query(dst);
    (void)info;
    mem_track(dst, size,
              dst >= kStackBase && dst < kStackBase + kStackSize ? kMemStack : kMemAlias, 3);
    return 0;
}

uint32_t mem_unmap_alias(uint64_t dst, uint64_t src, uint64_t size) {
    const uint64_t start = page_down(src);
    const uint64_t end = page_up(src + size);
    if (mprotect(reinterpret_cast<void*>(start), static_cast<size_t>(end - start),
                 PROT_READ | PROT_WRITE) != 0) return 0xD401;
    std::memcpy(reinterpret_cast<void*>(src), reinterpret_cast<const void*>(dst),
                static_cast<size_t>(size));
    const uint64_t dst_start = page_down(dst);
    const uint64_t dst_end = page_up(dst + size);
    if (!decommit(dst_start, dst_end - dst_start)) return 0xD401;
    mem_untrack(dst, size);
    return 0;
}

uint64_t mem_alloc_tlr() {
    std::lock_guard<std::mutex> lock(g_mem);
    const uint64_t addr = g_tls_next;
    g_tls_next += 0x200;
    if ((addr & 0xFFF) == 0) {
        if (mprotect(reinterpret_cast<void*>(addr), 0x1000, PROT_READ | PROT_WRITE) != 0)
            fatal("could not commit Orbis TLS page at 0x%llx", (unsigned long long)addr);
        untrack_locked(addr, 0x1000);
        g_map[addr] = {0x1000, kMemTls, 3};
    }
    std::memset(reinterpret_cast<void*>(addr), 0, 0x200);
    return addr;
}

} // namespace rt
