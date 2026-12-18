#include "MemoryMgr.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "../Animation/MemoryHeap.h"

// Reimplemented from arm64 disassembly 0x6F7900..0x6F7F3C in the
// locked target build. Quirks are preserved and marked TERAMATI.
// CMemoryHeap (already reversed) provides the heap machinery;
// libc provides the public allocation entry points, exactly as
// the PLT tail-jumps in the original do.

// Scratch backing store, owned by another TU (0xD2D638); only
// the first 0x4000 bytes are handed to the scratch heap.
extern char ext_PC_Scratch[] asm("PC_Scratch");
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
int32 memMoved asm("memMoved"); // 0xD28368 .bss

namespace {

// File-static heaps (TERAMATI: _ZL9gMainHeap 0xD28370,
// _ZL10gSmallHeap 0xD283E8, _ZL15gScratchPadHeap 0xD28460,
// constructed by _GLOBAL__sub_I_MemoryMgr.cpp 0x239D50). Only
// the scratch heap is ever Init'ed in this build.
CMemoryHeap gMainHeap;
CMemoryHeap gSmallHeap;
CMemoryHeap gScratchPadHeap;

// CMemoryHeap member offsets touched through inlined accessors
// in the original (layout in Animation/MemoryHeap.h).
constexpr int kHeapBase = 0x00;   // m_pHeap
constexpr int kHeapEnd = 0x08;    // m_pHeapEnd
constexpr int kHeapLargestFree = 0x58; // m_endFreeBlock.m_pPrevFreeBlock
constexpr int kHeapRestrict = 0x68;    // m_restrictMemoryMove
constexpr int kHeapId = 0x70;          // m_id

template <typename T>
T ReadHeap(const CMemoryHeap& heap, int offset) {
    T v;
    std::memcpy(&v, reinterpret_cast<const char*>(&heap) + offset,
                sizeof v);
    return v;
}
template <typename T>
void WriteHeap(CMemoryHeap& heap, int offset, T v) {
    std::memcpy(reinterpret_cast<char*>(&heap) + offset, &v,
                sizeof v);
}

bool InHeap(const CMemoryHeap& heap, const void* ptr) {
    // base <= ptr < end, unsigned (TERAMATI cmp/b.hi/b.ls).
    const auto p = reinterpret_cast<std::uintptr_t>(ptr);
    return p >= reinterpret_cast<std::uintptr_t>(
                    ReadHeap<void*>(heap, kHeapBase)) &&
           p < reinterpret_cast<std::uintptr_t>(
                   ReadHeap<void*>(heap, kHeapEnd));
}

// Align-up shared by MallocAlign/MallocAlignFromScratchPad:
// (p + align) & -align, original pointer stored at result - 8.
// No null check and no power-of-two validation (quirk TERAMATI:
// align 0 stores p at p - 8).
void* AlignPtr(void* p, unsigned long align) {
    const auto base = reinterpret_cast<std::uintptr_t>(p);
    const auto aligned =
        (base + align) & (std::uintptr_t(0) - align);
    std::memcpy(reinterpret_cast<void*>(aligned - 8), &p, sizeof p);
    return reinterpret_cast<void*>(aligned);
}

} // namespace

// --- static storage ---------------------------------------------------
uint32 CMemoryMgr::m_minLargeAllocation = 0;
uint32 CMemoryMgr::m_largeAllocation = 0;
int32 CMemoryMgr::m_idCapture = 0;
int32 CMemoryMgr::m_memUsed = 0;
MemIdStack CMemoryMgr::m_idStack = {};
int32 CMemoryMgr::m_id = 0;
int32* CMemoryMgr::m_pMemUsedArray = nullptr;
int32 CMemoryMgr::m_blocksUsed = 0;
int32* CMemoryMgr::m_pBlockArray = nullptr;
bool CMemoryMgr::m_bMallocHintDebugging = false;

// --- empty in this build (plain ret, TERAMATI) ------------------------
void CMemoryMgr::Init() {}
void CMemoryMgr::Shutdown() {}
void CMemoryMgr::LockScratchPad() {}
void CMemoryMgr::ReleaseScratchPad() {}
void CMemoryMgr::PrintFrequencies() {}

// --- public allocation: straight to libc (PLT tail-jumps) -------------
void* CMemoryMgr::Malloc(unsigned long size) {
    return std::malloc(size);
}
void* CMemoryMgr::Calloc(unsigned long count, unsigned long size) {
    return std::calloc(count, size);
}
void* CMemoryMgr::Realloc(void* ptr, unsigned long size) {
    return std::realloc(ptr, size);
}
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }

void* CMemoryMgr::MallocAlign(unsigned long size,
                              unsigned long align) {
    return AlignPtr(std::malloc(size + align), align);
}

void CMemoryMgr::FreeAlign(void* ptr) {
    // No null check (quirk TERAMATI: FreeAlign(nullptr) faults).
    void* base;
    std::memcpy(&base, static_cast<char*>(ptr) - 8, sizeof base);
    std::free(base);
}

// --- scratch pad --------------------------------------------------------
void CMemoryMgr::InitScratchPad() {
    gScratchPadHeap.Init(ext_PC_Scratch, 0x4000, false);
}

void* CMemoryMgr::MallocFromScratchPad(unsigned long size) {
    void* ptr = gScratchPadHeap.Malloc(size);
    // RegisterMalloc inlined here in the original, with no null
    // check on the heap result (quirk TERAMATI).
    RegisterMalloc(ptr);
    return ptr;
}

void* CMemoryMgr::MallocAlignFromScratchPad(unsigned long size,
                                            unsigned long align) {
    void* ptr = gScratchPadHeap.Malloc(size + align);
    RegisterMalloc(ptr); // inlined in the original, unchecked
    return AlignPtr(ptr, align);
}

// --- internal heap allocation -------------------------------------------
void* CMemoryMgr::InternalMalloc(unsigned long size) {
    // Small heap first for requests up to 0x800, main heap as
    // fallback (and the only choice above 0x800). Neither heap
    // is initialised in this build; see header note.
    if (size <= 0x800) {
        if (void* ptr = gSmallHeap.Malloc(size))
            return ptr;
    }
    return gMainHeap.Malloc(size);
}

void* CMemoryMgr::InternalRealloc(void* ptr, unsigned long size) {
    if (InHeap(gScratchPadHeap, ptr))
        return gScratchPadHeap.Realloc(ptr, size);
    void* fresh;
    if (InHeap(gSmallHeap, ptr)) {
        if (size <= 0x800)
            return gSmallHeap.Realloc(ptr, size);
        fresh = gMainHeap.Malloc(size);
    } else if (size < 0x801) {
        // Main-heap (or foreign) block shrinking into the small
        // heap, main heap as fallback.
        fresh = gSmallHeap.Malloc(size);
        if (!fresh)
            fresh = gMainHeap.Malloc(size);
    } else {
        return gMainHeap.Realloc(ptr, size);
    }
    if (!fresh)
        return nullptr; // old block left untouched
    // Cross-heap move. Copy length is min(size, old blockSize)
    // computed in float (quirk TERAMATI: ucvtf/scvtf/fminnm/
    // fcvtzu, so sizes above 2^24 round), reading the low 32
    // bits of the HeapBlockDesc header at ptr - 0x18. The old
    // block is released with libc free, not heap Free (quirk
    // TERAMATI — only correct for libc-allocated ptr).
    int32 oldSize;
    std::memcpy(&oldSize, static_cast<char*>(ptr) - 0x18,
                sizeof oldSize);
    const float copyF =
        std::fmin(static_cast<float>(size),
                  static_cast<float>(oldSize));
    const std::size_t copy =
        copyF <= 0.0f ? 0 : static_cast<std::size_t>(copyF);
    std::memcpy(fresh, ptr, copy);
    std::free(ptr);
    return fresh;
}

// --- move / restrict ------------------------------------------------------
void* CMemoryMgr::MoveMemory(void* ptr) { return ptr; }
void* CMemoryMgr::MoveMemory(void* ptr, void**, int32) { return ptr; }

void CMemoryMgr::SetRestrictMemoryMove(bool restrict) {
    // Main and small heaps only; the scratch heap is not set
    // (quirk TERAMATI).
    const uint8 v = restrict ? 1 : 0;
    WriteHeap(gMainHeap, kHeapRestrict, v);
    WriteHeap(gSmallHeap, kHeapRestrict, v);
}

uint32 CMemoryMgr::GetLargestFreeBlock() {
    // Low 32 bits of the largest (last) free block's size in the
    // main heap; faults on the uninitialised heap (see header).
    const void* largest =
        ReadHeap<void*>(gMainHeap, kHeapLargestFree);
    uint32 size;
    std::memcpy(&size, largest, sizeof size);
    return size;
}

uint32 CMemoryMgr::GetSizeOfHoles() {
    return static_cast<uint32>(gMainHeap.GetSizeOfHoles() +
                               gSmallHeap.GetSizeOfHoles());
}

// --- memory tracking ------------------------------------------------------
// Header fields read at fixed negative offsets (HeapBlockDesc at
// ptr - 0x18: blockSize low 32 bits, refId int16 at +0xA).
// RegisterMalloc has no null check; RegisterFree does (quirk
// TERAMATI). refId -1 counts toward the totals only.
void CMemoryMgr::RegisterMalloc(void* ptr) {
    int32 size;
    int16 refId;
    std::memcpy(&size, static_cast<char*>(ptr) - 0x18, sizeof size);
    std::memcpy(&refId, static_cast<char*>(ptr) - 0xE, sizeof refId);
    size += 0x18;
    m_memUsed += size;
    ++m_blocksUsed;
    if (refId != -1) {
        m_pMemUsedArray[refId] += size;
        ++m_pBlockArray[refId];
    }
}

void CMemoryMgr::RegisterFree(void* ptr) {
    if (!ptr)
        return;
    int32 size;
    int16 refId;
    std::memcpy(&size, static_cast<char*>(ptr) - 0x18, sizeof size);
    std::memcpy(&refId, static_cast<char*>(ptr) - 0xE, sizeof refId);
    size += 0x18;
    m_memUsed -= size;
    --m_blocksUsed;
    if (refId != -1) {
        m_pMemUsedArray[refId] -= size;
        --m_pBlockArray[refId];
    }
}

void CMemoryMgr::InitMemoryTracking(int32 numIds) {
    // PushMemId(1) inlined, with the heap id writes deferred
    // until after the array allocations (TERAMATI order).
    m_idStack.m_data[m_idStack.m_count] = m_id;
    ++m_idStack.m_count;
    m_idStack.m_data[m_idStack.m_count] = 1;
    const int32 count = m_idStack.m_count;
    m_memUsed = 0; // m_blocksUsed is NOT reset (quirk TERAMATI)
    const auto bytes =
        static_cast<std::size_t>(static_cast<int64>(numIds) * 4);
    m_pMemUsedArray = static_cast<int32*>(std::malloc(bytes));
    m_pBlockArray = static_cast<int32*>(std::malloc(bytes));
    m_idStack.m_count = count;
    const int32 id = m_idStack.m_data[count];
    m_id = id;
    WriteHeap(gMainHeap, kHeapId, id);
    WriteHeap(gSmallHeap, kHeapId, id);
    // Zero both arrays; numIds < 1 skips this entirely (and the
    // mallocs above already received a huge/zero size).
    for (int32 i = 0; i < numIds; ++i) {
        m_pMemUsedArray[i] = 0;
        m_pBlockArray[i] = 0;
    }
}

int32 CMemoryMgr::GetMemoryUsed(int32 id) {
    return m_pMemUsedArray[id]; // unchecked (TERAMATI)
}
int32 CMemoryMgr::GetBlocksUsed(int32 id) {
    return m_pBlockArray[id]; // unchecked (TERAMATI)
}

void CMemoryMgr::PushMemId(int32 id) {
    // No stack bounds check (quirk TERAMATI: the 17th push writes
    // over m_count). Scratch heap id is not set.
    const int32 old = m_id;
    m_id = id;
    WriteHeap(gMainHeap, kHeapId, id);
    m_idStack.m_data[m_idStack.m_count] = old;
    WriteHeap(gSmallHeap, kHeapId, id);
    ++m_idStack.m_count;
}

void CMemoryMgr::PopMemId() {
    // No underflow check (quirk TERAMATI).
    --m_idStack.m_count;
    const int32 id = m_idStack.m_data[m_idStack.m_count];
    WriteHeap(gMainHeap, kHeapId, id);
    WriteHeap(gSmallHeap, kHeapId, id);
    m_id = id;
}
