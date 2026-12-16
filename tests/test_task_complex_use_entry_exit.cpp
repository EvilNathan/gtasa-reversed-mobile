// Host tests for CTaskComplexUseEntryExit
// (source/game/Task/TaskComplexUseEntryExit.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base symbols are strong
// and live only here. No libc/libm/std::/global new/delete
// or vtable/typeinfo stubs (compile with -fno-rtti; vptr
// is never asserted). Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexUseEntryExit.h"

namespace {
using Task = CTaskComplexUseEntryExit;

int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) \
    Check(std::fabs((a) - (b)) < 1e-5f, #a, __LINE__)

struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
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

Raw g_ped, g_door, g_sub;
CEntryExit g_entry, g_linked;
void* g_pedVtable[16];
void* g_subVtable[16];

// Event order log: 1 teleport, 2 world remove, 3 world add,
// 4 register reference, 5 find nearest door.
std::vector<int> g_events;
std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_simpleCtorCalls = 0;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_teleportCalls = 0, g_teleportArg = -1;
void* g_teleportSelf = nullptr;
float g_teleportPos[3] = {};
int g_removeCalls = 0, g_addCalls = 0;
void* g_removeArg = nullptr;
void* g_addArg = nullptr;
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_doorResult = nullptr;
int g_findDoorCalls = 0;
const void* g_findDoorEntry = nullptr;
float g_findDoorRange = 0;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
void* g_subAbortPed = nullptr;

void FakeTeleport(void* self, float x, float y, float z,
                  int32 arg) {
    ++g_teleportCalls;
    g_events.push_back(1);
    g_teleportSelf = self;
    g_teleportPos[0] = x;
    g_teleportPos[1] = y;
    g_teleportPos[2] = z;
    g_teleportArg = arg;
}
bool FakeSubAbort(void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_door.b, 0, sizeof(g_door.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(&g_entry, 0, sizeof(g_entry));
    std::memset(&g_linked, 0, sizeof(g_linked));
    for (auto& slot : g_pedVtable)
        slot = nullptr;
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_pedVtable[0x78 / 8] =
        reinterpret_cast<void*>(&FakeTeleport);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_events.clear();
    g_allocSizes.clear();
    g_taskDeletes = 0;
    g_simpleCtorCalls = 0;
    g_complexCtorCalls = 0;
    g_complexDtorCalls = 0;
    g_teleportCalls = 0;
    g_teleportArg = -1;
    g_teleportSelf = nullptr;
    g_removeCalls = 0;
    g_addCalls = 0;
    g_removeArg = nullptr;
    g_addArg = nullptr;
    g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_doorResult = nullptr;
    g_findDoorCalls = 0;
    g_findDoorEntry = nullptr;
    g_findDoorRange = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_subAbortPed = nullptr;
    // Source entry-exit: rect (2,10)-(6,4), pz 7, spawn
    // (100,200,30) facing 90 degrees, area code 5.
    g_entry.rect = {2.0f, 10.0f, 6.0f, 4.0f};
    g_entry.pz = 7.0f;
    g_entry.spawnx = 100.0f;
    g_entry.spawny = 200.0f;
    g_entry.spawnz = 30.0f;
    g_entry.spawnrot = 90.0f;
    g_entry.areacode = 5;
    // Linked target: spawn (-1,-2,-3) facing 180, area 9.
    g_linked.spawnx = -1.0f;
    g_linked.spawny = -2.0f;
    g_linked.spawnz = -3.0f;
    g_linked.spawnrot = 180.0f;
    g_linked.areacode = 9;
}
} // namespace

// --- weak stubs (already reversed) -------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_events.push_back(4);
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubWorldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void StubWorldRemove(void* entity) {
    ++g_removeCalls;
    g_events.push_back(2);
    g_removeArg = entity;
}
__attribute__((weak)) void StubWorldAdd(void* entity)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void StubWorldAdd(void* entity) {
    ++g_addCalls;
    g_events.push_back(3);
    g_addArg = entity;
}
__attribute__((weak)) void* StubFindDoor(const void* entry,
                                         float range)
    asm("_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf");
__attribute__((weak)) void* StubFindDoor(const void* entry,
                                         float range) {
    ++g_findDoorCalls;
    g_events.push_back(5);
    g_findDoorEntry = entry;
    g_findDoorRange = range;
    return g_doorResult;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base not yet reversed) ------------------
extern "C" {
void StubSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void*) { ++g_simpleCtorCalls; }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
} // extern "C"

namespace {

void CheckTeleport(const CEntryExit& target) {
    CHECK(g_teleportCalls == 1);
    CHECK(g_teleportSelf == g_ped.b);
    CHECK_F(g_teleportPos[0], target.spawnx);
    CHECK_F(g_teleportPos[1], target.spawny);
    CHECK_F(g_teleportPos[2], target.spawnz);
    CHECK(g_teleportArg == 0);
    CHECK(Get<uint8>(g_ped.b, 0x4B) == target.areacode);
    // Source entry-exit, not the target (quirk).
    CHECK(Get<void*>(g_ped.b, 0x970) == &g_entry);
    const float heading =
        target.spawnrot * 3.1415927f / 180.0f;
    CHECK_F(Get<float>(g_ped.b, 0x6C4), heading);
    CHECK_F(Get<float>(g_ped.b, 0x6C8), heading);
    CHECK(g_removeCalls == 1 && g_removeArg == g_ped.b);
    CHECK(g_addCalls == 1 && g_addArg == g_ped.b);
    CHECK((Get<uint64>(g_ped.b, 0x28) & 0x40000) != 0);
}

void TestCtorCloneDtor() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(&g_entry);
    CHECK(task->GetTaskType() == 938);
    CHECK(task->m_pEntryExit == &g_entry);
    CHECK(task->m_pTargetEntryExit == nullptr);
    // Bit0 cleared. Bits1-7 are padding: the original
    // binary preserves them (byte RMW), but a host compiler
    // inlining this ctor may clobber padding, so only the
    // clone path below asserts the full byte.
    CHECK((Get<uint8>(task, 0x28) & 0x1) == 0);
    CHECK(!task->m_bUsed);

    // Clone re-runs the ctor: target/used reset even after
    // they were set on the original.
    task->m_pTargetEntryExit = &g_linked;
    task->m_bUsed = true;
    CTask* clone = task->Clone();
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
    auto* cloneTask = static_cast<Task*>(clone);
    CHECK(cloneTask->m_pEntryExit == &g_entry);
    CHECK(cloneTask->m_pTargetEntryExit == nullptr);
    CHECK(Get<uint8>(cloneTask, 0x28) == (0xAB & 0xFE));
    delete cloneTask;
    CHECK(g_taskDeletes == 1);
    CHECK(g_complexDtorCalls == 1);
    task->~Task();
    CHECK(g_complexDtorCalls == 2);
}

void TestCreateFirst() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(&g_entry);
    // Ped ignored entirely (nullptr pins it).
    CTask* sub = task->CreateFirstSubTask(nullptr);
    CHECK(sub != nullptr);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    CHECK(g_simpleCtorCalls == 1);
    CHECK(Get<int32>(sub, 0x10) == 6); // move state
    CHECK_F(Get<float>(sub, 0x14), 4.0f); // rect centre x
    CHECK_F(Get<float>(sub, 0x18), 7.0f); // rect centre y
    CHECK_F(Get<float>(sub, 0x1C), 7.0f); // pz
    CHECK_F(Get<float>(sub, 0x20), 0.5f); // radius
    // Fresh allocation was 0xAB: flag bytes masked only.
    CHECK(Get<uint8>(sub, 0x24) == (0xAB & 0xC0));
    CHECK(Get<uint8>(sub, 0x25) == (0xAB & 0xE0));
    CHECK(Get<uint8>(sub, 0x26) == 0xAB);
    std::free(sub);
    task->~Task();
}

void TestCreateNextDoor() {
    ResetFakes();
    g_entry.pLink = &g_linked;
    g_doorResult = g_door.b;
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(&g_entry);
    CTask* sub = task->CreateNextSubTask(Ped());
    CHECK(sub != nullptr);
    CHECK(task->m_bUsed);
    CHECK(task->m_pTargetEntryExit == &g_linked);
    // Door searched around the source, range 10.
    CHECK(g_findDoorCalls == 1);
    CHECK(g_findDoorEntry == &g_entry);
    CHECK_F(g_findDoorRange, 10.0f);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
    CHECK(g_complexCtorCalls == 2); // task + door subtask
    CHECK(Get<void*>(sub, 0x18) == g_door.b);
    CHECK(g_registerCalls == 1);
    CHECK(g_registerEntity == g_door.b);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(
              static_cast<char*>(static_cast<void*>(sub)) +
              0x18));
    // Timer zeroed, flags upper nibble kept + bit0.
    CHECK(Get<uint64>(sub, 0x38) == 0);
    CHECK(Get<uint16>(sub, 0x40) == 0);
    CHECK(Get<uint8>(sub, 0x44) == ((0xAB & 0xF0) | 0x1));
    // Approach/through vectors untouched.
    CHECK(Get<uint8>(sub, 0x20) == 0xAB);
    CHECK(Get<uint8>(sub, 0x37) == 0xAB);
    CHECK(g_teleportCalls == 0);
    CHECK(g_removeCalls == 0 && g_addCalls == 0);
    std::free(sub);
    task->~Task();
}

void TestCreateNextTeleport() {
    // No link, no door: target is the entry itself.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x28, 0x3); // flags preserved + bit
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(&g_entry);
    CHECK(task->CreateNextSubTask(Ped()) == nullptr);
    CHECK(task->m_bUsed);
    CHECK(task->m_pTargetEntryExit == &g_entry);
    CHECK(g_findDoorCalls == 1);
    CheckTeleport(g_entry);
    CHECK(Get<uint64>(g_ped.b, 0x28) == (0x3 | 0x40000));
    // Order: find door, teleport, remove, add.
    CHECK(g_events.size() == 4);
    CHECK(g_events[0] == 5 && g_events[1] == 1);
    CHECK(g_events[2] == 2 && g_events[3] == 3);

    // Second call: no new door search, teleports again.
    g_events.clear();
    CHECK(task->CreateNextSubTask(Ped()) == nullptr);
    CHECK(g_findDoorCalls == 1);
    CHECK(g_teleportCalls == 2);
    CHECK(g_events.size() == 3);
    task->~Task();

    // Linked, no door: teleport to the linked spawn, but
    // ped +0x970 still gets the source (quirk).
    ResetFakes();
    g_entry.pLink = &g_linked;
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(&g_entry);
    CHECK(task->CreateNextSubTask(Ped()) == nullptr);
    CHECK(task->m_pTargetEntryExit == &g_linked);
    CheckTeleport(g_linked);
    task->~Task();
}

void TestUseEntryExit() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(&g_entry);
    task->m_pTargetEntryExit = &g_linked;
    task->UseEntryExit(Ped());
    CheckTeleport(g_linked);
    // Used bit and door search untouched.
    CHECK(!task->m_bUsed);
    CHECK(g_findDoorCalls == 0);
    task->~Task();
}

void TestMakeAbortableAndControl() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(&g_entry);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    char event[8];

    CHECK(task->ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(g_sub.b));
    CHECK(!task->MakeAbortable(Ped(), 1, nullptr));
    CHECK(!task->MakeAbortable(Ped(), 3, nullptr));
    CHECK(g_subAbortCalls == 0);
    CHECK(task->MakeAbortable(
        Ped(), 2, reinterpret_cast<CEvent*>(event)));
    CHECK(g_subAbortCalls == 1);
    CHECK(g_subAbortPed == g_ped.b);
    CHECK(g_subAbortPriority == 2);
    CHECK(g_subAbortEvent == event);
    g_subAbort = false;
    CHECK(!task->MakeAbortable(Ped(), 2, nullptr));
    task->m_pSubTask = nullptr;
    CHECK(task->ControlSubTask(Ped()) == nullptr);
    task->~Task();
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateFirst();
    TestCreateNextDoor();
    TestCreateNextTeleport();
    TestUseEntryExit();
    TestMakeAbortableAndControl();
    if (g_failures == 0)
        std::printf("test_task_complex_use_entry_exit: OK\n");
    return g_failures == 0 ? 0 : 1;
}
