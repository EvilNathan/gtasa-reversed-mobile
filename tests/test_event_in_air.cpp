// Host test for CEventInAir (reversed, not verified).
#include "../source/game/Events/EventInAir.h"
#include "../source/game/Task/Task.h" // canonical CTask

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

// CEvent, CTask, CTaskManager::GetActiveTask /
// GetSimplestActiveTask, CPedGeometryAnalyser::IsInAir and
// CPed::IsAlive are already reversed elsewhere
// (Events/Event.cpp, Task/Task.cpp, Task/TaskManager.cpp,
// Peds/PedGeometryAnalyser.cpp, Peds/Ped.cpp): weak
// definitions here so this test links standalone, real ones
// win when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for CEventInAir itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int getActiveCalls = 0, getSimplestCalls = 0;
static int isInAirCalls = 0, isAliveCalls = 0;
static const void* lastActiveThis = nullptr;
static const void* lastSimplestThis = nullptr;
static const void* lastIsInAirThis = nullptr;
static const void* lastIsAliveThis = nullptr;
static CTask* stubActiveTask = nullptr;
static CTask* stubSimplestTask = nullptr;
// Returned as raw words: the implementation tests bit 0
// only, so values like 2 (bit 0 clear) and 3 (bit 0 set)
// pin that down.
static void* stubIsInAir = reinterpret_cast<void*>(uintptr_t{1});
static void* stubIsAlive = reinterpret_cast<void*>(uintptr_t{1});

__attribute__((weak)) CTask* stub_GetActiveTask(const void* self)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) CTask* stub_GetActiveTask(const void* self) {
    ++getActiveCalls;
    lastActiveThis = self;
    return stubActiveTask;
}
__attribute__((weak)) CTask* stub_GetSimplestActiveTask(
    const void* self)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) CTask* stub_GetSimplestActiveTask(
    const void* self) {
    ++getSimplestCalls;
    lastSimplestThis = self;
    return stubSimplestTask;
}
__attribute__((weak)) void* stub_IsInAir(const void* self)
    asm("_ZN20CPedGeometryAnalyser7IsInAirERK4CPed");
__attribute__((weak)) void* stub_IsInAir(const void* self) {
    ++isInAirCalls;
    lastIsInAirThis = self;
    return stubIsInAir;
}
__attribute__((weak)) void* stub_IsAlive(const void* self)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) void* stub_IsAlive(const void* self) {
    ++isAliveCalls;
    lastIsAliveThis = self;
    return stubIsAlive;
}

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const {
    return false;
}
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

__attribute__((weak)) CTask::CTask() : m_pParent(nullptr) {}
__attribute__((weak)) CTask::~CTask() = default;
__attribute__((weak)) void* CTask::operator new(
    std::size_t size) noexcept {
    return std::calloc(1, size);
}
__attribute__((weak)) void CTask::operator delete(void* ptr) {
    std::free(ptr);
}
__attribute__((weak)) void CTask::StopTimer(const CEvent*) {}
__attribute__((weak)) void CTask::Serialize() {}

namespace {

// Fake CPed storage at the DWARF offsets the implementation
// reads: ped+0x538 m_pPedIntelligence (task manager at
// intelligence+0x08), ped+0x128 m_pDamageEntity, ped+0x28
// m_nFlags bit 0 (bUsesCollision), ped+0x150
// m_pAttachToEntity.
alignas(8) char pedStorage[0x600];
alignas(8) char intelStorage[0x100];

template <typename T>
T& at(char* base, int offset) {
    return *reinterpret_cast<T*>(base + offset);
}

// Happy-path ped: uses collision, no damage/attach entity.
CPed* fakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelStorage, 0, sizeof(intelStorage));
    at<char*>(pedStorage, 0x538) = intelStorage;
    at<unsigned char>(pedStorage, 0x28) = 1; // bUsesCollision
    return reinterpret_cast<CPed*>(pedStorage);
}

struct FakeTask : CTask {
    int32 type;
    mutable int typeCalls = 0;
    explicit FakeTask(int32 t) : type(t) {}
    CTask* Clone() const override { return nullptr; }
    CTask* GetSubTask() const override { return nullptr; }
    bool IsSimpleTask() const override { return false; }
    int32 GetTaskType() const override {
        ++typeCalls;
        return type;
    }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
};

struct FakeEvent : CEvent {
    int32 priority;
    explicit FakeEvent(int32 p) : priority(p) {}
    int32 GetEventType() const override { return 0; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

void* word(uintptr_t v) { return reinterpret_cast<void*>(v); }

} // namespace

int main() {
    CPed* ped = fakePed();

    // Ctor clears the base fields; inline virtuals and
    // inherited behaviour.
    {
        CEventInAir e;
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(e.GetEventType() == 33);
        CHECK(e.GetEventPriority() == 61);
        CHECK(e.GetLifeTime() == 0);
        CHECK(!e.HasEditableResponse());
        CHECK(!e.CanBeInterruptedBySameEvent());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        // Inherited TakesPriorityOver compares with >=.
        FakeEvent same(61), higher(62);
        CHECK(e.TakesPriorityOver(same));
        CHECK(!e.TakesPriorityOver(higher));
    }

    // AffectsPed happy path: no tasks, in air, alive. Both
    // task-manager queries use intelligence+0x08.
    {
        CEventInAir e;
        stubActiveTask = nullptr;
        stubSimplestTask = nullptr;
        stubIsInAir = word(1);
        stubIsAlive = word(1);
        CHECK(e.AffectsPed(ped));
        CHECK(lastActiveThis == intelStorage + 0x08);
        CHECK(lastSimplestThis == intelStorage + 0x08);
        CHECK(lastIsInAirThis == pedStorage);
        CHECK(lastIsAliveThis == pedStorage);
        // Only bit 0 of the IsInAir / IsAlive results counts.
        stubIsInAir = word(2);
        CHECK(!e.AffectsPed(ped));
        stubIsInAir = word(3);
        CHECK(e.AffectsPed(ped));
        stubIsAlive = word(2);
        CHECK(!e.AffectsPed(ped));
        stubIsAlive = word(3);
        CHECK(e.AffectsPed(ped));
        stubIsInAir = word(1);
        stubIsAlive = word(1);
    }

    // AffectsPed: suppressing active-task types, with
    // GetTaskType re-asked per test (quirk): 108 stops after
    // one ask, 513 after two, 240 after three. IsInAir and
    // IsAlive are never consulted on those paths.
    {
        CEventInAir e;
        const int inAirBefore = isInAirCalls;
        const int aliveBefore = isAliveCalls;
        FakeTask swatRope(108);
        stubActiveTask = &swatRope;
        CHECK(!e.AffectsPed(ped));
        CHECK(swatRope.typeCalls == 1);
        FakeTask dive(513);
        stubActiveTask = &dive;
        CHECK(!e.AffectsPed(ped));
        CHECK(dive.typeCalls == 2);
        FakeTask inAirAndLand(240);
        stubActiveTask = &inAirAndLand;
        CHECK(!e.AffectsPed(ped));
        CHECK(inAirAndLand.typeCalls == 3);
        CHECK(isInAirCalls == inAirBefore);
        CHECK(isAliveCalls == aliveBefore);
        // Any other active type is asked three times, then
        // the remaining checks decide.
        FakeTask other(241);
        stubActiveTask = &other;
        CHECK(e.AffectsPed(ped));
        CHECK(other.typeCalls == 3);
        stubActiveTask = nullptr;
    }

    // AffectsPed: simplest active task type 207 suppresses;
    // other simplest types fall through.
    {
        CEventInAir e;
        FakeTask getUp(207);
        stubSimplestTask = &getUp;
        const int aliveBefore = isAliveCalls;
        CHECK(!e.AffectsPed(ped));
        CHECK(getUp.typeCalls == 1);
        CHECK(isAliveCalls == aliveBefore);
        FakeTask other(206);
        stubSimplestTask = &other;
        CHECK(e.AffectsPed(ped));
        CHECK(other.typeCalls == 1);
        stubSimplestTask = nullptr;
    }

    // AffectsPed: damage entity, no collision use, and
    // attach entity each suppress before IsInAir is asked.
    // Other flag bits do not substitute for bUsesCollision.
    {
        CEventInAir e;
        const int inAirBefore = isInAirCalls;
        at<char*>(pedStorage, 0x128) = pedStorage;
        CHECK(!e.AffectsPed(ped));
        at<char*>(pedStorage, 0x128) = nullptr;
        at<unsigned char>(pedStorage, 0x28) = 0xFE;
        CHECK(!e.AffectsPed(ped));
        at<unsigned char>(pedStorage, 0x28) = 0xFF;
        CHECK(e.AffectsPed(ped)); // bit 0 set among others
        at<char*>(pedStorage, 0x150) = pedStorage;
        CHECK(!e.AffectsPed(ped));
        at<char*>(pedStorage, 0x150) = nullptr;
        CHECK(isInAirCalls == inAirBefore + 1);
        ped = fakePed(); // restore happy-path storage
        CHECK(e.AffectsPed(ped));
    }

    // Clone resets accumulated time and persistence (quirk).
    // Delete runs D0.
    {
        CEventInAir e;
        e.m_iAccumulatedTime = 999;
        e.m_bIsPersistent = true;
        const int newsBefore = eventNewCalls;
        CEvent* cloneBase = e.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(eventNewCalls == newsBefore + 1);
        auto* clone = static_cast<CEventInAir*>(cloneBase);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 33);
        CHECK(clone->GetEventPriority() == 61);
        const int deletesBefore = eventDeleteCalls;
        delete cloneBase;
        CHECK(eventDeleteCalls == deletesBefore + 1);
    }

    std::printf("test_event_in_air OK\n");
    return 0;
}
