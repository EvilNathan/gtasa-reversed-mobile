// Host tests for
// CTaskSimpleWaitUntilLeaderAreaCodesMatch
// (source/game/Task/
// TaskSimpleWaitUntilLeaderAreaCodesMatch.cpp). Fake peds
// are raw buffers: +0x28 CEntity flags qword (bit 0
// bUsesCollision), +0x4B area code, +0x538 intelligence
// pointer (task manager at +8), +0x585 flag byte (bit 0
// in vehicle). Stubs for already-reversed symbols (base
// CTaskSimpleWaitUntilAreaCodesMatch ctor/dtor,
// CTaskSimpleStandStill::ProcessPed, CEntity reference
// helpers, CTask new/delete/StopTimer, CTaskSimple vtable
// entries, CPools::GetPed,
// CTaskManager::FindActiveTaskByType, save/load work
// buffer) are weak, attribute in front of the out-of-line
// definition; the not-yet-reversed externals
// (GettPoolPedRef, AddDataFence, ClassSerializeError) are
// strong. No libc/libm/std::/global new/delete/vtable/
// typeinfo stubs for this class (the base-class typeinfo
// data is provided like the other task tests), and the
// vptr is never asserted. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimpleWaitUntilLeaderAreaCodesMatch.h"

#define CHECK(cond)                                            \
    do {                                                       \
        if (!(cond)) {                                         \
            std::printf("CHECK failed %s:%d: %s\n", __FILE__,  \
                        __LINE__, #cond);                      \
            std::fflush(stdout);                               \
            std::abort();                                      \
        }                                                      \
    } while (0)

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

using Self = CTaskSimpleWaitUntilLeaderAreaCodesMatch;

alignas(8) char g_pedRaw[0x600];
alignas(8) char g_leaderRaw[0x600];
alignas(8) char g_intelRaw[0x100];

CPed* MakePed(uint8 areaCode, uint8 flags585,
              uint64 entityFlags) {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    std::memset(g_intelRaw, 0, sizeof(g_intelRaw));
    Put<uint64>(g_pedRaw, 0x28, entityFlags);
    Put<uint8>(g_pedRaw, 0x4B, areaCode);
    Put<void*>(g_pedRaw, 0x538, g_intelRaw);
    Put<uint8>(g_pedRaw, 0x585, flags585);
    return reinterpret_cast<CPed*>(g_pedRaw);
}
CPed* MakeLeader(uint8 areaCode) {
    std::memset(g_leaderRaw, 0, sizeof(g_leaderRaw));
    Put<uint8>(g_leaderRaw, 0x4B, areaCode);
    return reinterpret_cast<CPed*>(g_leaderRaw);
}

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorLeader = nullptr;
int g_standStillCalls = 0;
void* g_standStillPed = nullptr;
bool g_standStillResult = false;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_poolRefCalls = 0;
void* g_poolRefPed = nullptr;
int g_getPedCalls = 0;
int32 g_getPedRef = -2;
void* g_getPedResult = nullptr;
int g_findCalls = 0;
const void* g_findManager = nullptr;
int32 g_findType = -1;
void* g_findResult = nullptr;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
uint8 g_loadQueue[64];
int g_loadLen = 0, g_loadPos = 0;
int g_loadCalls = 0;
int32 g_loadSizes[8];
uint8 g_loadFenceSeen[8];

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorLeader = nullptr;
    g_standStillCalls = 0;
    g_standStillPed = nullptr;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_poolRefCalls = 0;
    g_poolRefPed = nullptr;
    g_getPedCalls = 0;
    g_getPedRef = -2;
    g_findCalls = 0;
    g_findManager = nullptr;
    g_findType = -1;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
    g_loadLen = g_loadPos = 0;
    g_loadCalls = 0;
}

void QueueLoadInt32(int32 value) {
    std::memcpy(g_loadQueue + g_loadLen, &value, 4);
    g_loadLen += 4;
}
void QueueLoadFence() {
    const uint16 fence = 0xBEEF;
    std::memcpy(g_loadQueue + g_loadLen, &fence, 2);
    g_loadLen += 2;
}

bool BytesAre(const void* p, int offset, int count,
              uint8 byte) {
    const uint8* b = static_cast<const uint8*>(p) + offset;
    for (int i = 0; i < count; ++i)
        if (b[i] != byte)
            return false;
    return true;
}
} // namespace

// --- data globals the .cpp reaches by asm label -----------
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
__attribute__((weak)) int32 g_exitEnterState
    asm("_ZN17CEntryExitManager17ms_exitEnterStateE") = 0;
char g_baseTypeInfo[32]
    asm("_ZTI34CTaskSimpleWaitUntilAreaCodesMatch");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void StubRegisterReference(
    void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegisterReference(
    void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
extern "C" __attribute__((weak)) void StubCleanUpOldReference(
    void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanUpOldReference(
    void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
extern "C" __attribute__((weak)) void StubBaseCtor(void* self,
                                                   void* leader)
    asm("_ZN34CTaskSimpleWaitUntilAreaCodesMatchC2EP4CPed");
extern "C" __attribute__((weak)) void StubBaseCtor(void* self,
                                                   void* leader) {
    ++g_baseCtorCalls;
    g_baseCtorLeader = leader;
    // Mirror the real base ctor's field writes:
    // StandStill(1000, true, false, 8.0f) + target +
    // RegisterReference.
    Put<void*>(self, 0x8, nullptr); // m_pParent
    Put<int32>(self, 0x10, 1000);
    Put<int32>(self, 0x14, 0); // timer start
    Put<int32>(self, 0x18, 0); // timer duration
    Put<uint8>(self, 0x1C, 0); // timer active
    Put<uint8>(self, 0x1D, 0); // timer stopped
    Put<uint8>(self, 0x20, 1); // m_bForever
    Put<uint8>(self, 0x21, 0); // m_bTillStopped
    Put<float>(self, 0x24, 8.0f);
    Put<void*>(self, 0x28, leader);
    if (leader)
        StubRegisterReference(
            leader,
            reinterpret_cast<void**>(
                static_cast<char*>(self) + 0x28));
}
extern "C" __attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN34CTaskSimpleWaitUntilAreaCodesMatchD2Ev");
extern "C" __attribute__((weak)) void StubBaseDtor(void* self) {
    ++g_baseDtorCalls;
    void* leader = Get<void*>(self, 0x28);
    if (leader)
        StubCleanUpOldReference(
            leader,
            reinterpret_cast<void**>(
                static_cast<char*>(self) + 0x28));
}
extern "C" __attribute__((weak)) bool
StubStandStillProcessPed(void*, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) bool
StubStandStillProcessPed(void*, void* ped) {
    ++g_standStillCalls;
    g_standStillPed = ped;
    return g_standStillResult;
}
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
extern "C" __attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}
extern "C" __attribute__((weak)) void*
StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
extern "C" __attribute__((weak)) void*
StubGetSubTask(const void*) {
    return nullptr;
}
extern "C" __attribute__((weak)) bool
StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
extern "C" __attribute__((weak)) bool StubIsSimple(const void*) {
    return true;
}
extern "C" __attribute__((weak)) bool
StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
extern "C" __attribute__((weak)) bool
StubSetPedPosition(void*, void*) {
    return false;
}
extern "C" __attribute__((weak)) void*
StubGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
extern "C" __attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_getPedRef = ref;
    return g_getPedResult;
}
extern "C" __attribute__((weak)) void*
StubFindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void*
StubFindActiveTaskByType(const void* manager, int32 type) {
    ++g_findCalls;
    g_findManager = manager;
    g_findType = type;
    return g_findResult;
}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}
extern "C" __attribute__((weak)) void StubLoadData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubLoadData(void* data,
                                                   int32 size) {
    if (g_loadCalls < 8) {
        g_loadSizes[g_loadCalls] = size;
        g_loadFenceSeen[g_loadCalls] = g_useDataFence;
    }
    ++g_loadCalls;
    std::memcpy(data, g_loadQueue + g_loadPos, size);
    g_loadPos += size;
}

// --- strong stubs (not yet reversed) ----------------------
extern "C" {
int32 StubGettPoolPedRef(void* ped)
    asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void* ped) {
    ++g_poolRefCalls;
    g_poolRefPed = ped;
    return 42;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize/ProcessPed virtual-type paths need a lying
// GetTaskType.
class BadTask : public Self {
public:
    mutable int typeCalls = 0;
    explicit BadTask(CPed* leader) : Self(leader) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    g_useDataFence = 0;
    g_exitEnterState = 0;
    ResetRecords();
    CPed* leader = MakeLeader(7);
    CPed* ped = MakePed(7, 0, 0x10);

    // Ctor with leader: base built with the leader
    // (reference registered by the base), grabbed/m_b
    // cleared, m_vStartPos left untouched (quirk), type
    // 278.
    alignas(8) char raw[0x48];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self(leader);
    CHECK(g_baseCtorCalls == 1 && g_baseCtorLeader == leader);
    CHECK(task->m_iDuration == 1000 && task->m_bForever &&
          !task->m_bTillStopped &&
          task->m_fIdleBlendDelta == 8.0f);
    CHECK(task->m_pTargetPed == leader);
    CHECK(g_registerCalls == 1 &&
          g_registerEntity == leader &&
          g_registerRef ==
              reinterpret_cast<void**>(&task->m_pTargetPed));
    CHECK(!task->m_bGrabbedStartPos && !task->m_b);
    // m_vStartPos untouched is checked on the heap
    // allocations in Clone/CreateTask below (a stack
    // buffer's indeterminate bytes may be reused by the
    // compiler).
    CHECK(task->GetTaskType() == 278);

    // MakeAbortable: only priority exactly 2, and it sets
    // the ped's bUsesCollision bit keeping other bits.
    CHECK(!task->MakeAbortable(ped, 0, nullptr));
    CHECK(!task->MakeAbortable(ped, 1, nullptr));
    CHECK(!task->MakeAbortable(ped, 3, nullptr));
    CHECK(!task->MakeAbortable(nullptr, -2, nullptr));
    CHECK(Get<uint64>(ped, 0x28) == 0x10);
    CHECK(task->MakeAbortable(ped, 2, nullptr));
    CHECK(Get<uint64>(ped, 0x28) == 0x11);

    // Matching area codes, state 0: finished, flag bit
    // set, base ProcessPed / FindActive not reached.
    ResetRecords();
    ped = MakePed(7, 0, 0x10);
    CHECK(task->ProcessPed(ped));
    CHECK(Get<uint64>(ped, 0x28) == 0x11);
    CHECK(g_standStillCalls == 0 && g_findCalls == 0);

    // Differing codes on foot, StandStill unfinished, no
    // active task of this type: false, m_b stays clear,
    // flag untouched; FindActive got intelligence+8 and
    // the virtual type 278.
    ped = MakePed(3, 0, 0x11);
    g_standStillResult = false;
    g_findResult = nullptr;
    CHECK(!task->ProcessPed(ped));
    CHECK(g_standStillCalls == 1 && g_standStillPed == ped);
    CHECK(g_findCalls == 1 &&
          g_findManager == g_intelRaw + 8 && g_findType == 278);
    CHECK(!task->m_b);
    CHECK(Get<uint64>(ped, 0x28) == 0x11);

    // Active task found: m_b set, bUsesCollision cleared,
    // still false. Next call m_b short-circuits: no
    // FindActive, flag left as-is.
    g_findResult = task;
    CHECK(!task->ProcessPed(ped));
    CHECK(g_findCalls == 2 && task->m_b);
    CHECK(Get<uint64>(ped, 0x28) == 0x10);
    Put<uint64>(ped, 0x28, 0x11);
    CHECK(!task->ProcessPed(ped));
    CHECK(g_findCalls == 2);
    CHECK(Get<uint64>(ped, 0x28) == 0x11);
    task->m_b = false;

    // Differing codes in a vehicle: StandStill not
    // consulted, straight to the m_b logic.
    ped = MakePed(3, 0x01, 0x11);
    g_findResult = nullptr;
    CHECK(!task->ProcessPed(ped));
    CHECK(g_standStillCalls == 3); // unchanged by this call
    CHECK(g_findCalls == 3 && !task->m_b);
    // Other flag bits do not count as in-vehicle.
    ped = MakePed(3, 0xFE, 0x10);
    g_standStillResult = true;
    CHECK(task->ProcessPed(ped)); // StandStill finished
    CHECK(g_standStillCalls == 4);
    CHECK(Get<uint64>(ped, 0x28) == 0x11);
    CHECK(g_findCalls == 3);

    // Nonzero exit/enter state skips the area test:
    // matching codes no longer finish (quirk).
    ped = MakePed(7, 0, 0x10);
    g_exitEnterState = 2;
    g_standStillResult = false;
    g_findResult = nullptr;
    CHECK(!task->ProcessPed(ped));
    CHECK(g_standStillCalls == 5 && g_findCalls == 4);
    g_exitEnterState = 0;
    ped = MakePed(7, 0x01, 0x10); // match wins in vehicle
    CHECK(task->ProcessPed(ped));
    CHECK(g_standStillCalls == 5);
    CHECK(Get<uint64>(ped, 0x28) == 0x11);

    // ProcessPed asks FindActive for the *virtual* type.
    ResetRecords();
    alignas(8) char badRaw[sizeof(BadTask)];
    std::memset(badRaw, 0xAB, sizeof(badRaw));
    BadTask* bad = ::new (badRaw) BadTask(leader);
    ped = MakePed(3, 0x01, 0x10);
    g_findResult = nullptr;
    CHECK(!bad->ProcessPed(ped));
    CHECK(g_findCalls == 1 && g_findType == 999);

    // Clone: 0x48 alloc, leader copied and re-registered,
    // fields reset instead of copied (quirk), m_vStartPos
    // untouched; deleting it cleans up + base dtor +
    // operator delete.
    task->m_iDuration = 555;
    task->m_bGrabbedStartPos = true;
    task->m_b = true;
    ResetRecords();
    CTask* clone = task->Clone();
    CHECK(clone != nullptr && clone != task);
    CHECK(g_taskNewCalls == 1 && g_lastAllocSize == 0x48);
    CHECK(g_baseCtorCalls == 1 && g_baseCtorLeader == leader);
    Self* cloneSelf = static_cast<Self*>(clone);
    CHECK(cloneSelf->m_pTargetPed == leader);
    CHECK(cloneSelf->m_iDuration == 1000);
    CHECK(!cloneSelf->m_bGrabbedStartPos && !cloneSelf->m_b);
    CHECK(BytesAre(clone, 0x34, 12, 0xAB));
    CHECK(g_registerCalls == 1 &&
          g_registerEntity == leader &&
          g_registerRef ==
              reinterpret_cast<void**>(
                  &cloneSelf->m_pTargetPed));
    CHECK(clone->GetTaskType() == 278);
    delete clone;
    CHECK(g_cleanupCalls == 1 && g_cleanupEntity == leader);
    CHECK(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);
    task->m_bGrabbedStartPos = false;
    task->m_b = false;

    // Serialize with leader: type then pool ref, fence
    // honoured before each save; nothing else saved.
    ResetRecords();
    task->Serialize();
    CHECK(g_fenceCalls == 0 && g_errorCalls == 0);
    CHECK(g_savedLen == 8);
    CHECK(Get<int32>(g_saved, 0) == 278);
    CHECK(Get<int32>(g_saved, 4) == 42);
    CHECK(g_poolRefCalls == 1 && g_poolRefPed == leader);
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    CHECK(g_fenceCalls == 2 && g_savedLen == 8);
    CHECK(Get<int32>(g_saved, 0) == 278);
    CHECK(Get<int32>(g_saved, 4) == 42);
    g_useDataFence = 0;

    // Serialize with a lying GetTaskType: the wrong type
    // is saved, then ClassSerializeError(278, 999) after a
    // third GetTaskType call; no pool ref is saved.
    ResetRecords();
    bad->typeCalls = 0;
    bad->Serialize();
    CHECK(g_savedLen == 4);
    CHECK(Get<int32>(g_saved, 0) == 999);
    CHECK(g_poolRefCalls == 0);
    CHECK(g_errorCalls == 1);
    CHECK(g_errorExpected == 278 && g_errorActual == 999);
    CHECK(bad->typeCalls == 3);
    bad->~BadTask();
    CHECK(g_cleanupCalls == 1);

    // CreateTask: ref 42 goes through CPools::GetPed,
    // leader registered, grabbed/m_b cleared, m_vStartPos
    // untouched.
    ResetRecords();
    QueueLoadInt32(42);
    g_getPedResult = leader;
    CTask* created = Self::CreateTask();
    CHECK(g_loadCalls == 1 && g_loadSizes[0] == 4);
    CHECK(g_getPedCalls == 1 && g_getPedRef == 42);
    CHECK(g_taskNewCalls == 1 && g_lastAllocSize == 0x48);
    Self* createdSelf = static_cast<Self*>(created);
    CHECK(createdSelf->m_pTargetPed == leader);
    CHECK(!createdSelf->m_bGrabbedStartPos &&
          !createdSelf->m_b);
    CHECK(BytesAre(created, 0x34, 12, 0xAB));
    CHECK(g_registerCalls == 1);
    CHECK(created->GetTaskType() == 278);
    delete created;
    CHECK(g_cleanupCalls == 1 && g_baseDtorCalls == 1 &&
          g_taskDeleteCalls == 1);

    // CreateTask with fence on: 2-byte fence loaded with
    // UseDataFence cleared (and restored), then the ref;
    // ref -1 means no leader and GetPed is not called.
    ResetRecords();
    QueueLoadFence();
    QueueLoadInt32(-1);
    g_useDataFence = 1;
    created = Self::CreateTask();
    CHECK(g_useDataFence == 1);
    CHECK(g_loadCalls == 2 && g_loadSizes[0] == 2 &&
          g_loadSizes[1] == 4);
    CHECK(g_loadFenceSeen[0] == 0 && g_loadFenceSeen[1] == 1);
    CHECK(g_getPedCalls == 0);
    createdSelf = static_cast<Self*>(created);
    CHECK(createdSelf->m_pTargetPed == nullptr);
    CHECK(g_registerCalls == 0);
    // No leader: ProcessPed finishes at once (ped still
    // dereferenced for the flag), Serialize saves -1.
    ped = MakePed(3, 0x01, 0x10);
    CHECK(createdSelf->ProcessPed(ped));
    CHECK(Get<uint64>(ped, 0x28) == 0x11);
    CHECK(g_standStillCalls == 0 && g_findCalls == 0);
    g_useDataFence = 0;
    createdSelf->Serialize();
    CHECK(g_savedLen == 8);
    CHECK(Get<int32>(g_saved, 0) == 278);
    CHECK(Get<int32>(g_saved, 4) == -1);
    CHECK(g_poolRefCalls == 0);
    delete created;
    CHECK(g_cleanupCalls == 0 && g_baseDtorCalls == 1 &&
          g_taskDeleteCalls == 1);

    // Explicit dtor cleans up the reference once and runs
    // the base dtor.
    ResetRecords();
    task->~Self();
    CHECK(g_cleanupCalls == 1 && g_cleanupEntity == leader &&
          g_cleanupRef ==
              reinterpret_cast<void**>(&task->m_pTargetPed));
    CHECK(g_baseDtorCalls == 1);

    std::printf("test_task_simple_wait_until_leader_area_"
                "codes_match: OK\n");
    return 0;
}
