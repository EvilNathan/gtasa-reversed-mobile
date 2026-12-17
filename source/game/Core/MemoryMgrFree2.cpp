#include "MemoryMgrFree2.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

// Same align-up scheme as CMemoryMgr::MallocAlign (MemoryMgr.cpp),
// but int arguments and direct libc calls (TERAMATI disasm:
// add w8,w19,w0; sxtw; bl malloc; sxtw align; and; stur base,-8).
void* mallocAlignPC(int size, int align) {
    const int32 total = static_cast<int32>(
        static_cast<uint32>(size) + static_cast<uint32>(align));
    void* base = std::malloc(
        static_cast<std::size_t>(static_cast<int64>(total)));
    const auto a = static_cast<std::uintptr_t>(
        static_cast<int64>(align));
    const auto aligned =
        (reinterpret_cast<std::uintptr_t>(base) + a) &
        (std::uintptr_t(0) - a);
    std::memcpy(reinterpret_cast<void*>(aligned - 8), &base,
                sizeof base);
    return reinterpret_cast<void*>(aligned);
}

void freeAlignPC(void* ptr) {
    void* base;
    std::memcpy(&base, static_cast<char*>(ptr) - 8, sizeof base);
    std::free(base);
}
