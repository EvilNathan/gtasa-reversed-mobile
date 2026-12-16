// Host tests for CPedScriptedTaskRecord (reversed, NOT
// verified on device). Already-reversed externals are weak
// stubs with controllable behaviour; the one unreversed base
// (CScriptedBrainTaskStore::GetTask, ledger unmapped) is a
// strong inert stub. No libc/std::/new/delete/vtable stubbed:
// fake events/tasks carry hand-built vtable pointers (the
// vptr itself is never asserted).
#include "../source/game/Peds/PedScriptedTaskRecord.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

#define WEAK __attribute__((weak))

// ---- controllable stub state ----
static bool g_hasEvent = true;
static void* g_group = nullptr;
static void* g_groupTask = nullptr;
static void* g_brainTask = nullptr;
static int32 g_pedRef = 77;
static void* g_pedFromRef = nullptr;
static void* g_createdTask = nullptr;
static int g_eventCtorCalls = 0;
static int32 g_eventCtorCommand = -99;
static void* g_eventCtorTask = nullptr;
static int g_eventDtorCalls = 0;
static int g_flushCalls = 0;
static std::vector<uint8> g_buffer;
static std::size_t g_readPos = 0;

uint8 UseDataFence = 0;
int32 currentSaveFenceCount = 0;
uint16 DataFence = 0;

// ---- weak stubs for reversed externals ----
WEAK void stub_DataCtor(void* self)
    asm("_ZN26CPedScriptedTaskRecordDataC1Ev");
WEAK void stub_DataCtor(void* self) {
    auto* r = static_cast<CPedScriptedTaskRecordData*>(self);
    r->m_iScriptCommand = -1;
    r->m_pEvent = nullptr;
    r->m_pTask = nullptr;
    r->m_pPed = nullptr;
    r->m_iStatus = 3;
}
WEAK void stub_DataCtor2(void* self)
    asm("_ZN26CPedScriptedTaskRecordDataC2Ev");
WEAK void stub_DataCtor2(void* self) { stub_DataCtor(self); }

WEAK void stub_Flush(void* self)
    asm("_ZN26CPedScriptedTaskRecordData5FlushEv");
WEAK void stub_Flush(void* self) {
    g_flushCalls++;
    auto* r = static_cast<CPedScriptedTaskRecordData*>(self);
    r->m_pEvent = nullptr;
    r->m_pTask = nullptr;
    r->m_pPed = nullptr;
    r->m_iStatus = 3;
    r->m_iScriptCommand = -1;
}

WEAK bool stub_HasEvent(const void*, const void*)
    asm("_ZNK11CEventGroup8HasEventEPK6CEvent");
WEAK bool stub_HasEvent(const void*, const void*) {
    return g_hasEvent;
}

WEAK void* stub_GetActiveTask(const void* tm)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
WEAK void* stub_GetActiveTask(const void* tm) {
    auto* slots = static_cast<void* const*>(tm);
    for (int i = 0; i < 5; ++i)
        if (slots[i])
            return slots[i];
    return nullptr;
}

WEAK bool stub_HasTaskSecondary(const void* tm, const void* task)
    asm("_ZNK12CTaskManager16HasTaskSecondaryEPK5CTask");
WEAK bool stub_HasTaskSecondary(const void* tm, const void* task) {
    auto* slots = reinterpret_cast<void* const*>(
        static_cast<const char*>(tm) + 0x28);
    for (int i = 0; i < 6; ++i)
        if (slots[i] == task)
            return true;
    return false;
}

WEAK void* stub_GetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
WEAK void* stub_GetPedsGroup(const void*) { return g_group; }

WEAK void* stub_GetTaskScriptCommand(const void*, void*)
    asm("_ZNK21CPedGroupIntelligence20GetTaskScriptCommandEP4CPed");
WEAK void* stub_GetTaskScriptCommand(const void*, void*) {
    return g_groupTask;
}

WEAK int32 stub_GetPedRef(void*) asm("_ZN6CPools9GetPedRefEP4CPed");
WEAK int32 stub_GetPedRef(void*) { return g_pedRef; }

WEAK void* stub_GetPed(int32) asm("_ZN6CPools6GetPedEi");
WEAK void* stub_GetPed(int32) { return g_pedFromRef; }

WEAK void stub_SaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
WEAK void stub_SaveData(void* data, int32 size) {
    auto* p = static_cast<uint8*>(data);
    g_buffer.insert(g_buffer.end(), p, p + size);
}

WEAK void stub_LoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
WEAK void stub_LoadData(void* data, int32 size) {
    std::memcpy(data, g_buffer.data() + g_readPos, size);
    g_readPos += size;
}

WEAK void stub_EventCtor(void*, int32 command, void* task, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
WEAK void stub_EventCtor(void*, int32 command, void* task, bool) {
    g_eventCtorCalls++;
    g_eventCtorCommand = command;
    g_eventCtorTask = task;
}

WEAK void stub_EventDtor(void*)
    asm("_ZN19CEventScriptCommandD1Ev");
WEAK void stub_EventDtor(void*) { g_eventDtorCalls++; }

WEAK void* stub_CreateTask() asm("_ZN5CTask10CreateTaskEv");
WEAK void* stub_CreateTask() { return g_createdTask; }

// ---- strong inert stub: unreversed base ----
void* stub_BrainGetTask(const void*)
    asm("_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed");
void* stub_BrainGetTask(const void*) { return g_brainTask; }

// ---- fakes ----
struct FakePed {
    alignas(8) uint8 ped[0x600];
    alignas(8) uint8 intelligence[0x440];
    FakePed() {
        std::memset(ped, 0, sizeof(ped));
        std::memset(intelligence, 0, sizeof(intelligence));
        *reinterpret_cast<void**>(ped + 0x538) = intelligence;
    }
    CPed* get() { return reinterpret_cast<CPed*>(ped); }
    void** primary() {
        return reinterpret_cast<void**>(intelligence + 0x8);
    }
    void** secondary() {
        return reinterpret_cast<void**>(intelligence + 0x8 + 0x28);
    }
};

static int g_serializeCalls = 0;
static void FakeSerialize(void*) { g_serializeCalls++; }
static int32 g_eventType = 32;
static int32 FakeGetEventType(const void*) { return g_eventType; }

struct FakeTask {
    alignas(8) uint8 buf[0x10];
    void* vtable[9];
    FakeTask() {
        std::memset(buf, 0, sizeof(buf));
        std::memset(vtable, 0, sizeof(vtable));
        vtable[8] = reinterpret_cast<void*>(&FakeSerialize);
        *reinterpret_cast<void**>(buf) = vtable;
    }
    CTask* get() { return reinterpret_cast<CTask*>(buf); }
};

struct FakeEvent {
    alignas(8) uint8 buf[0x28];
    void* vtable[3];
    explicit FakeEvent(CTask* task) {
        std::memset(buf, 0, sizeof(buf));
        std::memset(vtable, 0, sizeof(vtable));
        vtable[2] = reinterpret_cast<void*>(&FakeGetEventType);
        *reinterpret_cast<void**>(buf) = vtable;
        *reinterpret_cast<CTask**>(buf + 0x18) = task;
    }
    CEventScriptCommand* get() {
        return reinterpret_cast<CEventScriptCommand*>(buf);
    }
};

using Record = CPedScriptedTaskRecord;
static auto& Records() { return Record::ms_scriptedTasks; }

static void ResetRecords() {
    for (auto& r : Records()) {
        r.m_iScriptCommand = -1;
        r.m_pEvent = nullptr;
        r.m_pTask = nullptr;
        r.m_pPed = nullptr;
        r.m_iStatus = 3;
    }
    g_flushCalls = 0;
}

int main() {
    CHECK(sizeof(Record) == 1);
    CHECK(sizeof(Records()) == 5120);
    ResetRecords();

    // Vacant / associated / status on empty table; nullptr
    // matches the first empty slot (quirk).
    CHECK(Record::GetVacantSlot() == 0);
    CHECK(Record::GetRecordAssociatedWithEvent(nullptr) ==
          &Records()[0]);
    CHECK(Record::GetRecordAssociatedWithTask(nullptr) ==
          &Records()[0]);
    FakePed ped;
    CHECK(!Record::GetStatus(ped.get()));
    CHECK(Record::GetStatus(ped.get(), -1) == -1);

    Records()[0].m_pPed = ped.get();
    Records()[0].m_iScriptCommand = 42;
    Records()[0].m_iStatus = 6;
    CHECK(Record::GetVacantSlot() == 1);
    CHECK(Record::GetStatus(ped.get()));
    CHECK(Record::GetStatus(ped.get(), -1) == 6);
    CHECK(Record::GetStatus(ped.get(), 42) == 6);
    CHECK(Record::GetStatus(ped.get(), 41) == -1);
    // Full table: no vacant slot.
    for (auto& r : Records())
        r.m_pPed = ped.get();
    CHECK(Record::GetVacantSlot() == -1);
    ResetRecords();

    FakeTask task, other;
    Records()[5].m_pTask = task.get();
    CHECK(Record::GetRecordAssociatedWithTask(task.get()) ==
          &Records()[5]);
    CHECK(Record::GetRecordAssociatedWithTask(other.get()) ==
          nullptr);
    ResetRecords();

    // Process: ped-only record untouched; no-ped flushed.
    Records()[0].m_pPed = ped.get();
    Records()[0].m_iStatus = 9;
    Records()[1].m_pTask = task.get();
    Record::Process();
    CHECK(Records()[0].m_iStatus == 9);
    CHECK(Records()[1].m_pTask == nullptr);
    CHECK(Records()[1].m_iStatus == 3);
    ResetRecords();

    // Process event: status forced 0, flush when event gone.
    FakeEvent event(task.get());
    Records()[0].m_pPed = ped.get();
    Records()[0].m_pEvent = event.get();
    Records()[0].m_iStatus = 9;
    g_hasEvent = true;
    Record::Process();
    CHECK(Records()[0].m_iStatus == 0);
    CHECK(Records()[0].m_pEvent == event.get());
    g_hasEvent = false;
    Record::Process();
    CHECK(Records()[0].m_pEvent == nullptr);
    CHECK(Records()[0].m_iStatus == 3);
    ResetRecords();

    // Process task: active -> 1, other primary -> 2,
    // secondary -> 6, absent -> flush.
    auto setupTask = [&](int32 status) {
        ResetRecords();
        std::memset(ped.intelligence, 0, sizeof(ped.intelligence));
        Records()[0].m_pPed = ped.get();
        Records()[0].m_pTask = task.get();
        Records()[0].m_iStatus = status;
    };
    setupTask(9);
    ped.primary()[2] = task.get(); // first non-null = active
    Record::Process();
    CHECK(Records()[0].m_iStatus == 1);

    setupTask(9);
    ped.primary()[0] = other.get();
    ped.primary()[3] = task.get();
    Record::Process();
    CHECK(Records()[0].m_iStatus == 2);

    // Primary-scan quirk: task in slot 2 is skipped when
    // slot 0 is occupied by another task -> flushed.
    setupTask(9);
    ped.primary()[0] = other.get();
    ped.primary()[2] = task.get();
    Record::Process();
    CHECK(Records()[0].m_pTask == nullptr);
    CHECK(Records()[0].m_iStatus == 3);

    setupTask(9);
    ped.primary()[0] = other.get();
    ped.secondary()[4] = task.get();
    Record::Process();
    CHECK(Records()[0].m_iStatus == 6);

    setupTask(9);
    Record::Process();
    CHECK(Records()[0].m_pTask == nullptr);

    // Group (4) / attractor (5): survive only on exact match,
    // status unchanged.
    alignas(8) static uint8 groupBuf[0x4A0];
    setupTask(4);
    g_group = groupBuf;
    g_groupTask = task.get();
    Record::Process();
    CHECK(Records()[0].m_iStatus == 4);
    CHECK(Records()[0].m_pTask == task.get());
    g_groupTask = other.get();
    Record::Process();
    CHECK(Records()[0].m_pTask == nullptr);
    setupTask(4);
    g_group = nullptr;
    Record::Process();
    CHECK(Records()[0].m_pTask == nullptr);

    setupTask(5);
    g_brainTask = task.get();
    Record::Process();
    CHECK(Records()[0].m_iStatus == 5);
    g_brainTask = nullptr;
    Record::Process();
    CHECK(Records()[0].m_pTask == nullptr);
    ResetRecords();

    // Save with fences: vacant = -1 only; occupied writes
    // command/status/pedRef/eventType, serializing a type-32
    // event's task. Each value is fence(2) + int32(4).
    Records()[0].m_pPed = ped.get();
    Records()[0].m_pEvent = event.get();
    Records()[0].m_iScriptCommand = 42;
    Records()[0].m_iStatus = 0;
    Records()[1].m_pTask = task.get(); // no ped, no event
    Records()[1].m_iScriptCommand = 7;
    Records()[1].m_iStatus = 1;
    g_buffer.clear();
    g_serializeCalls = 0;
    g_eventType = 32;
    UseDataFence = 1;
    DataFence = 0x100;
    currentSaveFenceCount = 5;
    Record::Save();
    const int32 numValues = 126 + 4 + 4;
    CHECK(g_buffer.size() ==
          static_cast<std::size_t>(numValues) * 6);
    CHECK(currentSaveFenceCount == 5 + numValues);
    CHECK(UseDataFence == 1);
    CHECK(g_serializeCalls == 1);
    uint16 firstFence;
    std::memcpy(&firstFence, g_buffer.data(), 2);
    CHECK(firstFence == 0x105);
    int32 firstValue;
    std::memcpy(&firstValue, g_buffer.data() + 2, 4);
    CHECK(firstValue == 42);

    // Load the same stream back: fields restored, but the
    // event is built on the stack (command 3) and dropped —
    // record event/task stay null (quirk).
    ResetRecords();
    g_readPos = 0;
    g_pedFromRef = ped.get();
    g_createdTask = task.get();
    g_eventCtorCalls = 0;
    g_eventDtorCalls = 0;
    Record::Load();
    CHECK(g_readPos == g_buffer.size());
    CHECK(Records()[0].m_iScriptCommand == 42);
    CHECK(Records()[0].m_iStatus == 0);
    CHECK(Records()[0].m_pPed == ped.get());
    CHECK(Records()[0].m_pEvent == nullptr);
    CHECK(Records()[0].m_pTask == nullptr);
    CHECK(Records()[1].m_iScriptCommand == 7);
    CHECK(Records()[1].m_iStatus == 1);
    CHECK(Records()[1].m_pPed == nullptr); // ref -1
    CHECK(Records()[2].m_iScriptCommand == -1);
    CHECK(Records()[2].m_iStatus == 3);
    CHECK(g_eventCtorCalls == 1);
    CHECK(g_eventCtorCommand == 3);
    CHECK(g_eventCtorTask == task.get());
    CHECK(g_eventDtorCalls == 1);
    UseDataFence = 0;

    if (failures == 0)
        std::printf("OK\n");
    return failures ? 1 : 0;
}
