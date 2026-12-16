// Host tests for CTaskCategories
// (source/game/Task/TaskCategories.cpp). Weak stubs only, for
// symbols already reversed elsewhere (CTask base bodies in
// Task/Task.cpp, CPed::IsPlayer in Peds/Ped.cpp), attribute in
// front of each out-of-line definition. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// assertion on any vptr value. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskCategories.h"

namespace {

// Fake task: scripted GetTaskType answers (last one repeats),
// flee-entity pointer at the original +0x18, and optional
// bool watches so tests can see the out-params were cleared
// before GetTaskType ran.
class FakeTask : public CTask {
public:
    int32 pad10[2] = {0, 0};           // 0x10
    const void* fleeEntity = nullptr;  // 0x18, as in 909/911
    int32 seq[3] = {0, 0, 0};
    mutable int typeCalls = 0;
    const bool* watchA = nullptr;
    const bool* watchB = nullptr;
    mutable bool seenA = true, seenB = true;

    explicit FakeTask(int32 type) { seq[0] = seq[1] = seq[2] = type; }
    FakeTask(int32 a, int32 b, int32 c) { seq[0] = a; seq[1] = b; seq[2] = c; }

    CTask* Clone() const override { return nullptr; }
    CTask* GetSubTask() const override { return nullptr; }
    bool IsSimpleTask() const override { return false; }
    int32 GetTaskType() const override {
        if (watchA) seenA = *watchA;
        if (watchB) seenB = *watchB;
        const int i = typeCalls < 2 ? typeCalls : 2;
        ++typeCalls;
        return seq[i];
    }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(FakeTask, fleeEntity) == 0x18,
              "fleeEntity offset");
#pragma GCC diagnostic pop

void SetFleeEntity(FakeTask& task, const void* entity) {
    task.fleeEntity = entity;
}

// Raw CEntity stand-in: only m_info at +0x5A is read.
struct FakeEntity {
    alignas(16) unsigned char b[0x60];
    explicit FakeEntity(unsigned infoByte) {
        std::memset(b, 0, sizeof(b));
        b[0x5A] = static_cast<unsigned char>(infoByte);
    }
};

// IsPlayer fake state.
const void* g_isPlayerSeen = nullptr;
int g_isPlayerCalls = 0;
bool g_isPlayerResult = false;
const bool* g_watchFirst = nullptr;
bool g_firstAtIsPlayer = false;

void ResetIsPlayer() {
    g_isPlayerSeen = nullptr;
    g_isPlayerCalls = 0;
    g_isPlayerResult = false;
    g_watchFirst = nullptr;
    g_firstAtIsPlayer = false;
}

} // namespace

// --- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) CTask::CTask() : m_pParent(nullptr) {}
__attribute__((weak)) CTask::~CTask() {}
__attribute__((weak)) void CTask::StopTimer(const CEvent*) {}
__attribute__((weak)) void CTask::Serialize() {}
// Class-specific pool delete (reversed in Task.cpp), needed
// by FakeTask's deleting destructor; not a global delete stub.
__attribute__((weak)) void CTask::operator delete(void*) {}

__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    g_isPlayerSeen = ped;
    if (g_watchFirst)
        g_firstAtIsPlayer = *g_watchFirst;
    return g_isPlayerResult;
}

int main() {
    using Cat = CTaskCategories;
    assert(sizeof(Cat) == 1);
    assert(Cat::TASK_CATEGORY_NONE == 0);
    assert(Cat::TASK_CATEGORY_AMBIENT == 1);
    assert(Cat::TASK_CATEGORY_PED_FOLLOWER == 2);
    assert(Cat::TASK_CATEGORY_PLAYER_FOLLOWER == 3);
    assert(Cat::TASK_CATEGORY_PED_KILLER == 4);
    assert(Cat::TASK_CATEGORY_PLAYER_KILLER == 5);
    assert(Cat::TASK_CATEGORY_PED_FLEEER == 6);
    assert(Cat::TASK_CATEGORY_PLAYER_FLEEER == 7);

    bool a, b;

    // --- IsKillPedTask: 1019..1021 set first only -------------
    for (int32 type : {1018, 1019, 1020, 1021, 1022, 0, -1, 909}) {
        FakeTask task(type);
        a = b = true;
        task.watchA = &a;
        task.watchB = &b;
        Cat::IsKillPedTask(&task, a, b);
        const bool hit = type >= 1019 && type <= 1021;
        assert(a == hit);
        assert(!b); // player bool never set
        assert(task.typeCalls == 1);
        assert(!task.seenA && !task.seenB); // cleared before call
    }
    // Aliased out-params: zeroed twice, then set on hit.
    {
        FakeTask task(1020);
        a = false;
        Cat::IsKillPedTask(&task, a, a);
        assert(a);
        FakeTask other(100);
        a = true;
        Cat::IsKillPedTask(&other, a, a);
        assert(!a);
    }

    // --- IsFollowPedTask: clears both, task untouched ---------
    {
        FakeTask task(1020);
        a = b = true;
        Cat::IsFollowPedTask(&task, a, b);
        assert(!a && !b);
        assert(task.typeCalls == 0);
        a = b = true;
        Cat::IsFollowPedTask(nullptr, a, b); // nullptr-safe
        assert(!a && !b);
    }

    // --- ComputeTaskCategory: stable type ---------------------
    for (int32 type : {1019, 1020, 1021}) {
        FakeTask task(type);
        assert(Cat::ComputeTaskCategory(&task) ==
               Cat::TASK_CATEGORY_PED_KILLER);
        assert(task.typeCalls == 3); // asked three times
    }
    for (int32 type : {0, 909, 911, 1018, 1022, -5}) {
        FakeTask task(type);
        assert(Cat::ComputeTaskCategory(&task) ==
               Cat::TASK_CATEGORY_AMBIENT);
        assert(task.typeCalls == 3);
    }
    // Changing answers expose the transient categories:
    // hit only on call 1 -> 5, call 2 -> 2, call 3 -> 4.
    {
        FakeTask t(1020, 100, 100);
        assert(Cat::ComputeTaskCategory(&t) ==
               Cat::TASK_CATEGORY_PLAYER_KILLER);
        FakeTask u(100, 1020, 100);
        assert(Cat::ComputeTaskCategory(&u) ==
               Cat::TASK_CATEGORY_PED_FOLLOWER);
        FakeTask v(100, 100, 1020);
        assert(Cat::ComputeTaskCategory(&v) ==
               Cat::TASK_CATEGORY_PED_KILLER);
        FakeTask w(1020, 1020, 100);
        assert(Cat::ComputeTaskCategory(&w) ==
               Cat::TASK_CATEGORY_PED_FOLLOWER);
        FakeTask x(1020, 100, 1020);
        assert(Cat::ComputeTaskCategory(&x) ==
               Cat::TASK_CATEGORY_PED_KILLER);
    }

    // --- IsFleePedTask ----------------------------------------
    // Non-flee types: cleared, flee entity never consulted.
    for (int32 type : {908, 910, 912, 1020, 0}) {
        FakeEntity ped(3);
        FakeTask task(type);
        SetFleeEntity(task, ped.b);
        ResetIsPlayer();
        a = b = true;
        Cat::IsFleePedTask(&task, a, b);
        assert(!a && !b);
        assert(task.typeCalls == 1);
        assert(g_isPlayerCalls == 0);
    }
    // 909/911 with null flee entity.
    for (int32 type : {909, 911}) {
        FakeTask task(type);
        SetFleeEntity(task, nullptr);
        ResetIsPlayer();
        a = b = true;
        Cat::IsFleePedTask(&task, a, b);
        assert(!a && !b);
        assert(g_isPlayerCalls == 0);
    }
    // 909/911, entity type != 3 (status bits must be masked).
    for (unsigned info : {0u, 1u, 2u, 4u, 7u, 0xFAu}) {
        FakeEntity entity(info);
        FakeTask task(911);
        SetFleeEntity(task, entity.b);
        ResetIsPlayer();
        a = b = true;
        Cat::IsFleePedTask(&task, a, b);
        assert(!a && !b);
        assert(g_isPlayerCalls == 0);
    }
    // Type 3 (incl. status bits set, 0xFB): ped set before
    // IsPlayer runs; player follows IsPlayer's answer.
    for (int32 type : {909, 911}) {
        for (unsigned info : {3u, 0xFBu}) {
            FakeEntity ped(info);
            FakeTask task(type);
            SetFleeEntity(task, ped.b);
            ResetIsPlayer();
            g_isPlayerResult = false;
            a = b = true;
            task.watchA = &a;
            task.watchB = &b;
            g_watchFirst = &a;
            Cat::IsFleePedTask(&task, a, b);
            assert(a && !b);
            assert(!task.seenA && !task.seenB); // cleared first
            assert(g_isPlayerCalls == 1);
            assert(g_isPlayerSeen == ped.b);
            assert(g_firstAtIsPlayer); // first set before call

            ResetIsPlayer();
            g_isPlayerResult = true;
            a = b = false;
            Cat::IsFleePedTask(&task, a, b);
            assert(a && b);
        }
    }
    // Aliased out-params on the flee path.
    {
        FakeEntity ped(3);
        FakeTask task(909);
        SetFleeEntity(task, ped.b);
        ResetIsPlayer();
        g_isPlayerResult = false;
        a = false;
        Cat::IsFleePedTask(&task, a, a);
        assert(a); // first set, player check does not clear
    }

    std::printf("test_task_categories: OK\n");
    return 0;
}
