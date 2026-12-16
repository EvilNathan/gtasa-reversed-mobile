// Host tests for CTaskAllocator
// (source/game/Task/TaskAllocator.cpp). The only external is
// CPools::ms_pTaskAllocatorPool, already defined by the
// reversed Core/Pools.cpp, so its stub here is weak
// (attribute in front, out-of-line). No libc/libm/std:: or
// new/delete/vtable/typeinfo stubs, and no vptr asserts.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Peds/PedGroupIntelligence.h"
#include "game/Task/TaskAllocator.h"

#define CHECK(x) assert(x)

// Local layout struct mirroring CPool (Core/Pools.h cannot
// be included with the TaskAllocatorAttack.h chain; see
// the .cpp), fields at 0x00/0x08/0x10/0x14.
struct PoolLayout {
    void* m_aStorage;
    uint8* m_aFlags;
    int32 m_nSize;
    int32 m_nFreeIndex;
    bool m_bOwnsArrays;
    bool m_bDealWithNoMemory;
};
// Weak: already defined by reversed Core/Pools.cpp. The
// asm label gives it the original mangled name.
__attribute__((weak)) PoolLayout* g_poolPtr
    asm("_ZN6CPools21ms_pTaskAllocatorPoolE") = nullptr;

namespace {

// Concrete subclass: overrides only the pure virtuals, so
// ProcessGroup/IsFinished/Abort dispatch to the base bodies
// under test.
class TestAllocator : public CTaskAllocator {
public:
    void AllocateTasks(CPedGroupIntelligence*) override {}
    int32 GetType() const override { return -1; }
};

// Task-allocator pool fixture: 8 slots of 0x30.
alignas(16) char g_storage[0x30 * 8];
uint8 g_flags[8];
PoolLayout g_pool;

void ResetPool(int32 size = 8, int32 freeIndex = 0) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (uint8& flag : g_flags)
        flag = 0x80;
    g_pool.m_aStorage = g_storage;
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = size;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    g_poolPtr = &g_pool;
}
char* Slot(int index) { return g_storage + index * 0x30; }

volatile std::uintptr_t g_fullAddr = 1;
__attribute__((noinline)) bool FullAddrIsZero() {
    return g_fullAddr == 0;
}

} // namespace


int main() {
    // --- pool operator new/delete ---------------------------
    ResetPool(4, 0);
    g_flags[0] = 0x80;
    g_flags[1] = 0x00; // occupied
    g_flags[2] = 0x81; // free, generation 1
    g_flags[3] = 0x80;
    void* slot = CTaskAllocator::operator new(999); // size ignored
    CHECK(slot == Slot(2));
    CHECK(g_flags[2] == 2); // free bit cleared, generation 1->2
    CHECK(g_pool.m_nFreeIndex == 2);
    // Next allocation continues from the free index.
    CHECK(CTaskAllocator::operator new(8) == Slot(3));
    CHECK(g_flags[3] == 1);
    CHECK(g_pool.m_nFreeIndex == 3);
    // Wrap: index 4 == size resets to 0 and takes slot 0.
    CHECK(CTaskAllocator::operator new(8) == Slot(0));
    CHECK(g_flags[0] == 1);
    CHECK(g_pool.m_nFreeIndex == 0);
    // Generation wraps within the low 7 bits.
    ResetPool(2, 0);
    g_flags[1] = 0xFF; // free, generation 127
    CHECK(CTaskAllocator::operator new(8) == Slot(1));
    CHECK(g_flags[1] == 0); // 127 -> 0, free bit cleared
    // Full pool: wraps once, then nullptr, free index left 0.
    ResetPool(2, 0);
    g_flags[0] = g_flags[1] = 0x00;
    // Opaque check: the reused declaration is not noexcept,
    // so the compiler would otherwise fold a direct
    // nullptr comparison to false (throwing operator new
    // never returns null). At dedupe the declaration should
    // gain noexcept like CTask's.
    g_fullAddr = reinterpret_cast<std::uintptr_t>(
        CTaskAllocator::operator new(16));
    CHECK(FullAddrIsZero());
    CHECK(g_pool.m_nFreeIndex == 0);
    // Delete: sets the free bit, free index only moves down.
    ResetPool(4, 3);
    g_flags[1] = 0x05;
    g_flags[3] = 0x07;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfree-nonheap-object"
    { void* p = Slot(3); CTaskAllocator::operator delete(p); }
    CHECK(g_flags[3] == 0x87);
    CHECK(g_pool.m_nFreeIndex == 3); // 3 > 3 is false: unchanged
    { void* p = Slot(1); CTaskAllocator::operator delete(p); }
#pragma GCC diagnostic pop
    CHECK(g_flags[1] == 0x85);
    CHECK(g_pool.m_nFreeIndex == 1);

    // --- IsFinished / ProcessGroup / Abort ------------------
    TestAllocator alloc;
    CTaskAllocator* base = &alloc;
    alignas(8) char intelBuf[sizeof(CPedGroupIntelligence)];
    std::memset(intelBuf, 0, sizeof(intelBuf));
    auto* intel =
        reinterpret_cast<CPedGroupIntelligence*>(intelBuf);
    // All 8 primary task pointers null: finished.
    CHECK(base->IsFinished(intel));
    // A non-null primary task in any slot: not finished.
    for (int i = 0; i < 8; ++i) {
        intel->m_pedTaskPairs[i].m_pTask =
            reinterpret_cast<CTask*>(intelBuf);
        CHECK(!base->IsFinished(intel));
        intel->m_pedTaskPairs[i].m_pTask = nullptr;
    }
    CHECK(base->IsFinished(intel));
    // Secondary/script/default pairs and ped pointers are
    // not consulted (quirk).
    intel->m_secondaryPedTaskPairs[0].m_pTask =
        reinterpret_cast<CTask*>(intelBuf);
    intel->m_scriptCommandPedTaskPairs[7].m_pTask =
        reinterpret_cast<CTask*>(intelBuf);
    intel->m_defaultPedTaskPairs[3].m_pTask =
        reinterpret_cast<CTask*>(intelBuf);
    intel->m_pedTaskPairs[0].m_pPed =
        reinterpret_cast<CPed*>(intelBuf);
    CHECK(base->IsFinished(intel));
    // Base ProcessGroup returns nullptr, not this.
    CHECK(base->ProcessGroup(intel) == nullptr);
    CHECK(base->ProcessGroup(nullptr) == nullptr);
    // Base Abort is a no-op (must simply return).
    base->Abort();
    // Pure-virtual overrides still dispatch normally.
    CHECK(base->GetType() == -1);
    base->AllocateTasks(intel);

    std::printf("test_task_allocator OK\n");
    return 0;
}
