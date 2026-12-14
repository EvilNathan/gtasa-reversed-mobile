// Host test for CEventScriptCommand (reversed, not verified).
#include "../source/game/Events/EventScriptCommand.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Weak stubs (attribute in front, out-of-line) for symbols
// already reversed elsewhere: CEvent base, CTask base and
// CPed::IsAlive. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs: vtables/typeinfo come from defining the members below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int alive = 1;
    int isAliveCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    int taskNewCalls = 0, taskDeleteCalls = 0;
    int taskCtorCalls = 0, taskDtorCalls = 0;
    int cloneCalls = 0, getTaskTypeCalls = 0;
};
static State S;

extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    ++S.isAliveCalls;
    return reinterpret_cast<void*>(static_cast<uintptr_t>(S.alive));
}

// ---- CEvent base (reversed elsewhere): weak definitions ----------
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const { return 0; }
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return false; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(const CEvent&) const {
    return false;
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- CTask base (declared external): weak definitions ------------
__attribute__((weak)) CTask::CTask() : m_pParent(nullptr) {
    ++S.taskCtorCalls;
}
__attribute__((weak)) CTask::~CTask() { ++S.taskDtorCalls; }
__attribute__((weak)) void* CTask::operator new(std::size_t size) {
    ++S.taskNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CTask::operator delete(void* ptr) {
    ++S.taskDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) CTask* CTask::Clone() const { return nullptr; }
__attribute__((weak)) CTask* CTask::GetSubTask() const { return nullptr; }
__attribute__((weak)) bool CTask::IsSimpleTask() const { return false; }
__attribute__((weak)) int32 CTask::GetTaskType() const { return -1; }
__attribute__((weak)) void CTask::StopTimer(const CEvent*) {}
__attribute__((weak)) bool CTask::MakeAbortable(CPed*, int32,
                                                const CEvent*) {
    return false;
}
__attribute__((weak)) void CTask::Serialize() {}

// Fake derived task: byte at +0x18 is the flag byte the original
// reads for task type 401.
struct FakeTask : CTask {
    int32 type = -1;      // 0x10
    uint8 pad14[4] = {};  // 0x14
    uint8 flags18 = 0;    // 0x18
    uint8 pad19[7] = {};  // 0x19
    CTask* cloneResult = nullptr;
    CTask* Clone() const override {
        ++S.cloneCalls;
        return cloneResult;
    }
    int32 GetTaskType() const override {
        ++S.getTaskTypeCalls;
        return type;
    }
};

// Fake other event for TakesPriorityOver.
struct FakeEvent : CEvent {
    int32 type = 0, priority = 0;
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

int main() {
    char pedBuf[16] = {};
    auto* ped = reinterpret_cast<CPed*>(pedBuf);

    // Ctor + type/lifetime.
    S = State{};
    {
        auto* task = new FakeTask;
        CEventScriptCommand e(3, task, false);
        CHECK(e.m_iScriptCommand == 3 && e.m_pTask == task);
        CHECK(!e.m_bForcePriority);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.GetEventType() == 32 && e.GetLifeTime() == 0);
        CHECK(sizeof(e) == 0x28);
    } // dtor deletes the owned task
    CHECK(S.taskDtorCalls == 1 && S.taskDeleteCalls == 1);

    // Null task: dtor, CloneScriptTask, priority.
    S = State{};
    {
        CEventScriptCommand e(7, nullptr, false);
        CHECK(e.CloneScriptTask() == nullptr);
        CHECK(e.GetEventPriority() == 53);
        CEventScriptCommand f(7, nullptr, true);
        CHECK(f.GetEventPriority() == 75);
    }
    CHECK(S.taskDtorCalls == 0);

    // Clone: task cloned first, fields copied, fresh base state.
    S = State{};
    {
        auto* task = new FakeTask;
        auto* clonedTask = new FakeTask;
        task->cloneResult = clonedTask;
        CEventScriptCommand e(9, task, true);
        e.m_iAccumulatedTime = 123;
        e.m_bIsPersistent = true;
        CEvent* clone = e.Clone();
        CHECK(clone != nullptr && S.cloneCalls == 1);
        CHECK(S.eventNewCalls == 1);
        auto* c = static_cast<CEventScriptCommand*>(clone);
        CHECK(c->m_iScriptCommand == 9 && c->m_pTask == clonedTask);
        CHECK(c->m_bForcePriority);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        delete clone; // D0: pool delete + owned cloned task
        CHECK(S.eventDeleteCalls == 1 && S.taskDtorCalls == 1);
    }
    CHECK(S.taskDtorCalls == 2); // original task too

    // IsValid: ped -> IsAlive only; no ped -> persistent/lifetime.
    S = State{};
    {
        CEventScriptCommand e(3, nullptr, false);
        S.alive = 1;
        CHECK(e.IsValid(ped));
        S.alive = 0;
        CHECK(!e.IsValid(ped));
        e.m_bIsPersistent = true; // ignored when ped present (quirk)
        CHECK(!e.IsValid(ped));
        CHECK(e.IsValid(nullptr)); // persistent
        e.m_bIsPersistent = false;
        e.m_iAccumulatedTime = 0;
        CHECK(e.IsValid(nullptr)); // 0 <= life time 0
        e.m_iAccumulatedTime = 1;
        CHECK(!e.IsValid(nullptr));
    }

    // AffectsPed: alive always, dead only with the flag.
    S = State{};
    {
        CEventScriptCommand e(3, nullptr, false);
        CEventScriptCommand f(3, nullptr, true);
        S.alive = 1;
        CHECK(e.AffectsPed(ped) && f.AffectsPed(ped));
        S.alive = 0;
        CHECK(!e.AffectsPed(ped) && f.AffectsPed(ped));
    }

    // GetEventPriority task-type table + repeated GetTaskType.
    S = State{};
    {
        auto* task = new FakeTask;
        CEventScriptCommand e(3, task, false);
        for (int32 t : {212, 217, 1304, 1600}) {
            task->type = t;
            CHECK(e.GetEventPriority() == 71);
        }
        task->type = 401;
        task->flags18 = 0x2;
        CHECK(e.GetEventPriority() == 71);
        task->flags18 = 0x1; // bit 1 clear: falls through to 53
        S.getTaskTypeCalls = 0;
        CHECK(e.GetEventPriority() == 53);
        CHECK(S.getTaskTypeCalls == 5); // re-called per comparison
        task->type = 999;
        S.getTaskTypeCalls = 0;
        CHECK(e.GetEventPriority() == 53);
        CHECK(S.getTaskTypeCalls == 5);
        task->type = 212;
        S.getTaskTypeCalls = 0;
        CHECK(e.GetEventPriority() == 71);
        CHECK(S.getTaskTypeCalls == 2); // 401 check, then 212 hit
    }

    // TakesPriorityOver: flag beats types 9/10, else priority >=.
    S = State{};
    {
        CEventScriptCommand e(3, nullptr, true);  // priority 75
        CEventScriptCommand f(3, nullptr, false); // priority 53
        FakeEvent other;
        other.type = 10;
        other.priority = 999;
        CHECK(e.TakesPriorityOver(other));
        CHECK(!f.TakesPriorityOver(other));
        other.type = 9;
        CHECK(e.TakesPriorityOver(other));
        other.type = 11;
        CHECK(!e.TakesPriorityOver(other)); // 75 < 999
        other.priority = 75;
        CHECK(e.TakesPriorityOver(other)); // tie won
        other.priority = 53;
        CHECK(f.TakesPriorityOver(other));
        other.priority = 54;
        CHECK(!f.TakesPriorityOver(other));
    }

    if (failures == 0)
        std::printf("test_event_script_command: all checks passed\n");
    return failures ? 1 : 0;
}
