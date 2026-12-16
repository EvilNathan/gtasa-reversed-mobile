// Host test for CPedTaskPair::Flush (reversed, NOT verified
// on device). The task is a raw fake whose vtable slot 1
// (deleting destructor D0, TERAMATI at 0x59F858) records the
// pair's state while it runs; slot 0 (D1) must never be
// called by Flush. No stubs are needed: Flush has no other
// externals, and no libc/std::/global new/delete/vtable/
// typeinfo is stubbed.
#include "../source/game/Peds/PedTaskPair.h"

#include <cstdint>
#include <cstdio>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

struct FakeTask {
    void** vptr;
    char pad[8];
};

CPedTaskPair* observedPair = nullptr;
int d0Calls = 0;
int d1Calls = 0;
void* d0This = nullptr;
CPed* pedDuringDelete = nullptr;
CTask* taskDuringDelete = nullptr;
int32 slotDuringDelete = 0;
int32 matchDuringDelete = 0;
bool usedDuringDelete = false;

void fakeD1(void*) { ++d1Calls; }

void fakeD0(void* self) {
    ++d0Calls;
    d0This = self;
    pedDuringDelete = observedPair->m_pPed;
    taskDuringDelete = observedPair->m_pTask;
    slotDuringDelete = observedPair->m_iSlot;
    matchDuringDelete = observedPair->m_matchID;
    usedDuringDelete = observedPair->m_bUsedTask;
}

void* fakeVtable[2] = {reinterpret_cast<void*>(&fakeD1),
                       reinterpret_cast<void*>(&fakeD0)};

CPed* sentinelPed() {
    return reinterpret_cast<CPed*>(static_cast<uintptr_t>(0x1234));
}

} // namespace

int main() {
    // Full pair: task deleted via slot 1 exactly once, with
    // m_pPed already cleared but m_pTask/m_iSlot still stale
    // (TERAMATI order at 0x59F848-0x59F868); m_matchID and
    // m_bUsedTask survive the flush (quirk, TERAMATI).
    {
        FakeTask task{fakeVtable, {}};
        CPedTaskPair pair;
        pair.m_pPed = sentinelPed();
        pair.m_pTask = reinterpret_cast<CTask*>(&task);
        pair.m_iSlot = 7;
        pair.m_matchID = 42;
        pair.m_bUsedTask = true;
        observedPair = &pair;

        pair.Flush();

        CHECK(d0Calls == 1);
        CHECK(d1Calls == 0);
        CHECK(d0This == static_cast<void*>(&task));
        CHECK(pedDuringDelete == nullptr);
        CHECK(taskDuringDelete == reinterpret_cast<CTask*>(&task));
        CHECK(slotDuringDelete == 7);
        CHECK(matchDuringDelete == 42);
        CHECK(usedDuringDelete);
        CHECK(pair.m_pPed == nullptr);
        CHECK(pair.m_pTask == nullptr);
        CHECK(pair.m_iSlot == -1);
        CHECK(pair.m_matchID == 42);
        CHECK(pair.m_bUsedTask);

        // Second flush on the emptied pair: no double delete.
        pair.Flush();
        CHECK(d0Calls == 1);
        CHECK(d1Calls == 0);
        CHECK(pair.m_pPed == nullptr);
        CHECK(pair.m_pTask == nullptr);
        CHECK(pair.m_iSlot == -1);
        CHECK(pair.m_matchID == 42);
        CHECK(pair.m_bUsedTask);
    }

    // Null task: ped/slot still reset, quirk fields kept,
    // nothing deleted.
    {
        CPedTaskPair pair;
        pair.m_pPed = sentinelPed();
        pair.m_pTask = nullptr;
        pair.m_iSlot = 3;
        pair.m_matchID = -9;
        pair.m_bUsedTask = true;
        observedPair = &pair;

        pair.Flush();

        CHECK(d0Calls == 1);
        CHECK(d1Calls == 0);
        CHECK(pair.m_pPed == nullptr);
        CHECK(pair.m_pTask == nullptr);
        CHECK(pair.m_iSlot == -1);
        CHECK(pair.m_matchID == -9);
        CHECK(pair.m_bUsedTask);
    }

    if (failures == 0)
        std::printf("test_ped_task_pair: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
