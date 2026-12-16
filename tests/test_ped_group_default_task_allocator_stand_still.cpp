// Host tests for CPedGroupDefaultTaskAllocatorStandStill
// (reversed, NOT verified on device). The two externals the
// body calls are already reversed, so their stubs are weak
// (attribute in front of the out-of-line definition) and
// only record/allocate. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs: compile with -fno-rtti
// and -Wl,--unresolved-symbols=ignore-all so the
// CTaskComplexBeStill vtable reference (provided by its own
// TU at integration) resolves to null here; the stored
// vptr is therefore not asserted.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Peds/PedGroupDefaultTaskAllocatorStandStill.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

int g_newCalls = 0;
std::size_t g_lastNewSize = 0;
int g_complexCtorCalls = 0;
} // namespace

// --- strong stubs (Wave AK: --allow-multiple-definition, first wins) -------------------------
void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm"); // CTask::operator new 0x5D7414
void* StubTaskNew(std::size_t size) {
    ++g_newCalls;
    g_lastNewSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xA5, size); // poison: ctor must clear
    return p;
}
void StubComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev"); // 0x5D7500
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    // m_pParent (+0x8) and m_pSubTask (+0x10) cleared, as the
    // real base ctor leaves them.
    std::memset(static_cast<char*>(self) + 8, 0, 0x10);
}

namespace {
// Raw CPedGroup storage: only the default pair array at
// group+0x378 is touched by the code under test.
struct RawGroup {
    alignas(8) char b[0x4A0];
    RawGroup() { std::memset(b, 0, sizeof(b)); }
    CPedGroup* group() {
        return reinterpret_cast<CPedGroup*>(b);
    }
    CPedTaskPair& pair(int i) {
        return group()->m_intelligence.m_defaultPedTaskPairs[i];
    }
};

char g_pedA[8], g_pedB[8], g_pedC[8];
char g_sentinel[8];
CPed* Ped(char* p) { return reinterpret_cast<CPed*>(p); }
CTask* Sentinel() { return reinterpret_cast<CTask*>(g_sentinel); }

void ResetCounts() {
    g_newCalls = 0;
    g_lastNewSize = 0;
    g_complexCtorCalls = 0;
}
void FreeTask(CTask* t) {
    if (t && t != Sentinel())
        std::free(t);
}
} // namespace

int main() {
    CPedGroupDefaultTaskAllocatorStandStill alloc;
    const CPedGroupDefaultTaskAllocator& base = alloc;
    CHECK(base.GetType() == 2); // vtable slot 1

    // ped == nullptr: every non-null pair ped gets a fresh
    // task; null-ped pairs keep their (stale) task pointer.
    {
        RawGroup g;
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(1).m_pPed = nullptr;
        g.pair(2).m_pPed = Ped(g_pedB);
        g.pair(7).m_pPed = Ped(g_pedA); // duplicate ped
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_pTask = Sentinel();
            g.pair(i).m_iSlot = 100 + i;
            g.pair(i).m_matchID = 200 + i;
            g.pair(i).m_bUsedTask = true;
        }
        ResetCounts();
        base.AllocateDefaultTasks(g.group(), nullptr); // slot 0
        CHECK(g_newCalls == 3);
        CHECK(g_lastNewSize == 0x18);
        CHECK(g_complexCtorCalls == 3);
        CHECK(g.pair(0).m_pTask != Sentinel());
        CHECK(g.pair(2).m_pTask != Sentinel());
        CHECK(g.pair(7).m_pTask != Sentinel());
        // Separate task per pair, even for the same ped.
        CHECK(g.pair(0).m_pTask != g.pair(7).m_pTask);
        CHECK(g.pair(0).m_pTask != g.pair(2).m_pTask);
        for (int i : {1, 3, 4, 5, 6})
            CHECK(g.pair(i).m_pTask == Sentinel());
        // Pair bookkeeping fields untouched.
        for (int i = 0; i < 8; ++i) {
            CHECK(g.pair(i).m_iSlot == 100 + i);
            CHECK(g.pair(i).m_matchID == 200 + i);
            CHECK(g.pair(i).m_bUsedTask);
        }
        // Base-ctor-cleared fields of a fresh task.
        auto* t = reinterpret_cast<char*>(g.pair(0).m_pTask);
        void* parent = nullptr;
        void* sub = nullptr;
        std::memcpy(&parent, t + 8, sizeof(parent));
        std::memcpy(&sub, t + 0x10, sizeof(sub));
        CHECK(parent == nullptr);
        CHECK(sub == nullptr);
        for (int i = 0; i < 8; ++i)
            FreeTask(g.pair(i).m_pTask);
    }

    // ped != nullptr: only pairs holding that ped.
    {
        RawGroup g;
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(3).m_pPed = Ped(g_pedB);
        g.pair(5).m_pPed = Ped(g_pedB);
        for (int i = 0; i < 8; ++i)
            g.pair(i).m_pTask = Sentinel();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedB));
        CHECK(g_newCalls == 2);
        CHECK(g.pair(3).m_pTask != Sentinel());
        CHECK(g.pair(5).m_pTask != Sentinel());
        CHECK(g.pair(3).m_pTask != g.pair(5).m_pTask);
        CHECK(g.pair(0).m_pTask == Sentinel());
        for (int i = 0; i < 8; ++i)
            FreeTask(g.pair(i).m_pTask);

        // Ped not in the group: nothing allocated.
        for (int i = 0; i < 8; ++i)
            g.pair(i).m_pTask = Sentinel();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedC));
        CHECK(g_newCalls == 0);
        for (int i = 0; i < 8; ++i)
            CHECK(g.pair(i).m_pTask == Sentinel());
    }

    // Empty group, ped == nullptr: nothing allocated.
    {
        RawGroup g;
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(g_newCalls == 0);
        CHECK(g_complexCtorCalls == 0);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
