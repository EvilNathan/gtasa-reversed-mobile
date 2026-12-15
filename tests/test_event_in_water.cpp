// Host test for CEventInWater (reversed, not verified).
#include "../source/game/Events/EventInWater.h"
#include "../source/game/Task/Task.h" // canonical CTask

#undef NDEBUG
#include <cassert>
#include <cmath>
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

// CEvent, CTask, CTaskManager::GetActiveTask, CPed::IsPlayer
// and CPed::IsAlive are already reversed elsewhere
// (Events/Event.cpp, Task/Task.cpp, Task/TaskManager.cpp,
// Peds/Ped.cpp): weak definitions here so this test links
// standalone, real ones win when linked together. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs
// for CEventInWater itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int getActiveCalls = 0, isPlayerCalls = 0, isAliveCalls = 0;
static const void* lastTaskManagerThis = nullptr;
static const void* lastIsPlayerThis = nullptr;
static const void* lastIsAliveThis = nullptr;
static CTask* stubActiveTask = nullptr;
// Returned as raw words: the implementation tests bit 0
// only, so values like 2 (bit 0 clear) and 3 (bit 0 set)
// pin that down.
static void* stubIsPlayer = nullptr;
static void* stubIsAlive = reinterpret_cast<void*>(uintptr_t{1});

__attribute__((weak)) CTask* stub_GetActiveTask(const void* self)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) CTask* stub_GetActiveTask(const void* self) {
    ++getActiveCalls;
    lastTaskManagerThis = self;
    return stubActiveTask;
}
__attribute__((weak)) void* stub_IsPlayer(const void* self)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) void* stub_IsPlayer(const void* self) {
    ++isPlayerCalls;
    lastIsPlayerThis = self;
    return stubIsPlayer;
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

// Fake CPed storage: only ped+0x538 (m_pPedIntelligence) is
// read; the task-manager receiver must be intelligence+0x08.
alignas(8) char pedStorage[0x600];
alignas(8) char intelStorage[0x100];

template <typename T>
T& at(char* base, int offset) {
    return *reinterpret_cast<T*>(base + offset);
}

CPed* fakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelStorage, 0, sizeof(intelStorage));
    at<char*>(pedStorage, 0x538) = intelStorage;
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
    int32 type;
    int32 priority;
    mutable int typeCalls = 0;
    mutable int priorityCalls = 0;
    FakeEvent(int32 t, int32 p) : type(t), priority(p) {}
    int32 GetEventType() const override {
        ++typeCalls;
        return type;
    }
    int32 GetEventPriority() const override {
        ++priorityCalls;
        return priority;
    }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

void* word(uintptr_t v) { return reinterpret_cast<void*>(v); }

} // namespace

int main() {
    CPed* ped = fakePed();

    // Ctor stores the fraction verbatim; inline virtuals and
    // inherited behaviour.
    {
        CEventInWater e(0.25f);
        CHECK(e.m_fBuoyancyFraction == 0.25f);
        CHECK(e.GetBuoyancyFraction() == 0.25f);
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(e.GetEventType() == 66);
        CHECK(e.GetEventPriority() == 62);
        CHECK(e.GetLifeTime() == 0);
        CHECK(!e.HasEditableResponse());
        CHECK(!e.CanBeInterruptedBySameEvent());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        CEventInWater neg(-3.5f); // no clamping
        CHECK(neg.m_fBuoyancyFraction == -3.5f);
    }

    // AffectsPed: no active task -> IsPlayer is still asked
    // (quirk), then exactly IsAlive decides.
    {
        CEventInWater e(0.5f);
        stubActiveTask = nullptr;
        stubIsPlayer = word(0);
        stubIsAlive = word(1);
        const int playerBefore = isPlayerCalls;
        CHECK(e.AffectsPed(ped));
        CHECK(isPlayerCalls == playerBefore + 1);
        CHECK(lastTaskManagerThis == intelStorage + 0x08);
        CHECK(lastIsPlayerThis == pedStorage);
        CHECK(lastIsAliveThis == pedStorage);
        CHECK(getActiveCalls >= 1);
        stubIsAlive = word(0);
        CHECK(!e.AffectsPed(ped));
        // Only bit 0 of the IsAlive result counts.
        stubIsAlive = word(2);
        CHECK(!e.AffectsPed(ped));
        stubIsAlive = word(3);
        CHECK(e.AffectsPed(ped));
    }

    // AffectsPed: active in-water task (268) suppresses a
    // non-player outright, without consulting IsAlive.
    {
        CEventInWater e(0.5f);
        FakeTask inWater(268);
        stubActiveTask = &inWater;
        stubIsPlayer = word(0);
        stubIsAlive = word(1);
        const int aliveBefore = isAliveCalls;
        CHECK(!e.AffectsPed(ped));
        CHECK(inWater.typeCalls == 1);
        CHECK(isAliveCalls == aliveBefore);
        // Bit 0 clear (value 2) still counts as non-player.
        stubIsPlayer = word(2);
        CHECK(!e.AffectsPed(ped));
        CHECK(isAliveCalls == aliveBefore);
        // A player is never suppressed, and GetTaskType is
        // not even asked on that path.
        stubIsPlayer = word(1);
        const int typeBefore = inWater.typeCalls;
        CHECK(e.AffectsPed(ped));
        CHECK(inWater.typeCalls == typeBefore);
        CHECK(isAliveCalls == aliveBefore + 1);
        stubIsAlive = word(0);
        CHECK(!e.AffectsPed(ped)); // dead player
        // Any other task type falls through to IsAlive.
        FakeTask other(267);
        stubActiveTask = &other;
        stubIsPlayer = word(0);
        stubIsAlive = word(1);
        CHECK(e.AffectsPed(ped));
        CHECK(other.typeCalls == 1);
        stubActiveTask = nullptr;
    }

    // Clone carries only the fraction; accumulated time and
    // persistence reset (quirk). Delete runs D0.
    {
        CEventInWater e(1.75f);
        e.m_iAccumulatedTime = 999;
        e.m_bIsPersistent = true;
        const int newsBefore = eventNewCalls;
        CEvent* cloneBase = e.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(eventNewCalls == newsBefore + 1);
        auto* clone = static_cast<CEventInWater*>(cloneBase);
        CHECK(clone->m_fBuoyancyFraction == 1.75f);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 66);
        const int deletesBefore = eventDeleteCalls;
        delete cloneBase;
        CHECK(eventDeleteCalls == deletesBefore + 1);
    }

    // TakesPriorityOver: types 8 and 9 lose outright, however
    // high their priority; GetEventType is re-asked per test.
    {
        CEventInWater e(0.5f);
        FakeEvent knockOffBike(8, 999);
        CHECK(e.TakesPriorityOver(knockOffBike));
        CHECK(knockOffBike.typeCalls == 1);
        CHECK(knockOffBike.priorityCalls == 0);
        FakeEvent damage(9, 999);
        CHECK(e.TakesPriorityOver(damage));
        CHECK(damage.typeCalls == 2);
        CHECK(damage.priorityCalls == 0);
        // Type 93 with fraction > 1.0f loses outright.
        CEventInWater deep(1.5f);
        FakeEvent stuck(93, 999);
        CHECK(deep.TakesPriorityOver(stuck));
        CHECK(stuck.typeCalls == 3);
        CHECK(stuck.priorityCalls == 0);
        // Exactly 1.0f is not > 1.0f: priority compare, >=.
        CEventInWater edge(1.0f);
        FakeEvent stuck62(93, 62);
        CHECK(edge.TakesPriorityOver(stuck62)); // 62 >= 62
        CHECK(stuck62.typeCalls == 3);
        CHECK(stuck62.priorityCalls == 1);
        FakeEvent stuck63(93, 63);
        CHECK(!edge.TakesPriorityOver(stuck63));
        // NaN fraction also falls through to the compare.
        CEventInWater nanEvent(std::nanf(""));
        FakeEvent stuckLow(93, 61);
        CHECK(nanEvent.TakesPriorityOver(stuckLow));
        FakeEvent stuckHigh(93, 63);
        CHECK(!nanEvent.TakesPriorityOver(stuckHigh));
        // Shallow fraction: compare decides both ways.
        FakeEvent stuckShallow(93, 63);
        CHECK(!e.TakesPriorityOver(stuckShallow));
        // Unrelated type: three type asks, then compare.
        FakeEvent other62(10, 62);
        CHECK(e.TakesPriorityOver(other62));
        CHECK(other62.typeCalls == 3);
        CHECK(other62.priorityCalls == 1);
        FakeEvent other63(10, 63);
        CHECK(!e.TakesPriorityOver(other63));
    }

    std::printf("test_event_in_water OK\n");
    return 0;
}
