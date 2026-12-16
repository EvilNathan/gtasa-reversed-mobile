#include "TaskAllocator.h"

#include "../Peds/PedGroupIntelligence.h" // CPedTaskPair layout

#include <cstddef>

// See header. All addresses/offsets TERAMATI from the arm64
// disassembly of the locked build unless marked otherwise.
// The only external is CPools::ms_pTaskAllocatorPool
// (_ZN6CPools21ms_pTaskAllocatorPoolE @ 0xBC3C10, defined
// by the already-reversed Core/Pools.cpp). Core/Pools.h
// cannot be included here: the TaskAllocatorAttack.h chain
// pulls Collision/ColModel.h, whose minimal CPools /
// struct CColModelPool conflict with it (integration
// conflict, TERAMATI by compile error). The pool is
// therefore reached through a local layout struct (CPool
// fields TERAMATI from Pools.h/DWARF: storage 0x00, flags
// 0x08, size 0x10, free index 0x14) and an asm-labelled
// extern for the global.
struct TaskAllocatorPoolLayout {
    void* m_aStorage;  // 0x00
    uint8* m_aFlags;   // 0x08
    int32 m_nSize;     // 0x10
    int32 m_nFreeIndex; // 0x14
};
extern TaskAllocatorPoolLayout* taskAllocatorPool
    asm("_ZN6CPools21ms_pTaskAllocatorPoolE");
VALIDATE_OFFSET(TaskAllocatorPoolLayout, m_aStorage, 0x0);
VALIDATE_OFFSET(TaskAllocatorPoolLayout, m_aFlags, 0x8);
VALIDATE_OFFSET(TaskAllocatorPoolLayout, m_nSize, 0x10);
VALIDATE_OFFSET(TaskAllocatorPoolLayout, m_nFreeIndex, 0x14);

// D2 0x66AE14 (empty `ret`); D0 0x66AD1C is the bare
// `brk #1` trap clang emits for a pure-virtual destructor.
// No D1 symbol exists in the locked build (TERAMATI, nm);
// clang emits D1 as an alias of D2 here, which is the one
// extra symbol this TU produces (BELUM TERBUKTI whether the
// original D1 was merged away or never emitted). The
// original D0/D2 are weak (inline in the original header,
// INFERENSI); this out-of-line definition is strong, same
// as CTask's precedent in Task.cpp.
CTaskAllocator::~CTaskAllocator() = default;

// 0x668C08 — inlined CPool::New on ms_pTaskAllocatorPool
// (slot stride 0x30). The size argument is ignored and a
// full pool returns nullptr instead of throwing (quirks
// TERAMATI); the reused declaration in
// TaskAllocatorAttack.h is not noexcept, so neither is this
// definition (mangling unchanged either way).
void* CTaskAllocator::operator new(std::size_t /*size*/) {
    TaskAllocatorPoolLayout* pool = taskAllocatorPool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        pool->m_nFreeIndex = index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped) {
                void* null = nullptr;
                return null;
            }
            index = 0;
            wrapped = true;
        }
        const int8 flag = static_cast<int8>(pool->m_aFlags[index]);
        if (flag < 0) { // bit 7 set: free slot
            pool->m_aFlags[index] =
                static_cast<uint8>(flag & 0x7F);
            // Reloaded via m_nFreeIndex, not the local index
            // (quirk TERAMATI; they are always equal here).
            // Generation low 7 bits incremented, bit 7 kept.
            const int32 freeIndex = pool->m_nFreeIndex;
            const uint8 taken = pool->m_aFlags[freeIndex];
            pool->m_aFlags[freeIndex] = static_cast<uint8>(
                (taken & 0x80) | ((taken + 1) & 0x7F));
            return reinterpret_cast<char*>(pool->m_aStorage) +
                   freeIndex * 0x30;
        }
    }
}

// 0x668C8C — inlined CPool::Delete. The index sequence is
// the locked build's exactly: ((ptr - storage) >> 4)
// multiplied by 0xAAAAAAAAAAAAAAAB (the modular inverse of
// 3 = 0x30/0x10), low 32 bits taken as the index. For a
// valid slot start this is the slot index; anything else
// (including nullptr) wraps through the same arithmetic
// with no checks (quirk TERAMATI). The free index only
// moves down (signed compare, TERAMATI).
void CTaskAllocator::operator delete(void* ptr) {
    TaskAllocatorPoolLayout* pool = taskAllocatorPool;
    const int64 diff = reinterpret_cast<char*>(ptr) -
                       reinterpret_cast<char*>(pool->m_aStorage);
    // Signed shift + 64-bit multiply in the source, as in
    // the original (asr/mul, TERAMATI); clang narrows this
    // to lsr + 32-bit mul, which yields the identical low
    // 32 bits (hence identical index) for every ptr.
    const int64 scaled =
        (diff >> 4) * static_cast<int64>(0xAAAAAAAAAAAAAAABULL);
    const int32 index = static_cast<int32>(scaled);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

// 0x6696F0 — true exactly when all 8 primary task pointers
// (m_pedTaskPairs[i].m_pTask, intel+0x20..0x100 step 0x20)
// are null, checked in slot order with short-circuit.
// Secondary/script/default pairs are not consulted, `this`
// is unused, and intel is dereferenced with no null check
// (quirks TERAMATI). Return is bool (1/0 in w0).
bool CTaskAllocator::IsFinished(CPedGroupIntelligence* intel) {
    for (int32 i = 0; i < 8; ++i) {
        if (intel->m_pedTaskPairs[i].m_pTask)
            return false;
    }
    return true;
}

// 0x66AD20 — weak in the locked build (inline in the
// original header, INFERENSI), hence the weak attribute.
// Always returns nullptr, not `this`; both arguments are
// unused (quirk TERAMATI).
__attribute__((weak)) CTaskAllocator* CTaskAllocator::ProcessGroup(
    CPedGroupIntelligence* /*intel*/) {
    return nullptr;
}

// 0x66AD28 — weak in the locked build (see ProcessGroup).
// Empty body.
__attribute__((weak)) void CTaskAllocator::Abort() {}
