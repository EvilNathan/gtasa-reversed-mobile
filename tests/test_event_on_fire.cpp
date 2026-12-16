// Host test for CEventOnFire (reversed, not verified).
#include "../source/game/Events/EventOnFire.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventOnFire itself: the base
// vtable comes from defining the base member functions
// below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    void* activeTask = nullptr;
    void* secondaryTask = nullptr;
    int activeCalls = 0, secondaryCalls = 0, secondarySlot = -1;
    const void* activeManager = nullptr;
    const void* secondaryManager = nullptr;
    int isAlive = 1, isAliveCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}

// Fake CTask: vtable slot 5 (GetTaskType) reads the type
// stored at +0x08 in the object.
static int fakeGetTaskType(const void* task) {
    return at<const int>(const_cast<void*>(task), 0x08);
}
static void* fakeTaskVtable[6] = {nullptr, nullptr, nullptr,
                                  nullptr, nullptr,
                                  reinterpret_cast<void*>(
                                      &fakeGetTaskType)};
static char* fakeTask(int type) {
    char* task = fakeObj(0x40);
    at<void*>(task, 0) = fakeTaskVtable;
    at<int>(task, 0x08) = type;
    return task;
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_get_active_task(
    const void*) asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_get_active_task(
    const void* taskManager) {
    ++S.activeCalls;
    S.activeManager = taskManager;
    return S.activeTask;
}
extern "C" __attribute__((weak)) void* stub_get_task_secondary(
    const void*, int) asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
extern "C" __attribute__((weak)) void* stub_get_task_secondary(
    const void* taskManager, int slot) {
    ++S.secondaryCalls;
    S.secondarySlot = slot;
    S.secondaryManager = taskManager;
    return S.secondaryTask;
}
extern "C" __attribute__((weak)) bool stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return S.isAlive != 0;
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.eventNewSize = size;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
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

int main() {
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x100);
    at<void*>(ped, 0x538) = intelligence;
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    char* fire = fakeObj(0x40);

    // ---- ctor / accessors / layout ----
    {
        CEventOnFire ev;
        CHECK(sizeof(CEventOnFire) == 0x10);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 58);
        CHECK(ev.GetEventPriority() == 66);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.GetLocalSoundLevel() == 60.0f);
        CHECK(!ev.HasEditableResponse()); // inherited CEvent
        CHECK(!ev.CanBeInterruptedBySameEvent()); // inherited
    }

    // ---- AffectsPed gates, in original order ----
    {
        CEventOnFire ev;
        S.isAlive = 1;

        // Not on fire: unaffected, nothing else consulted.
        at<void*>(ped, 0x900) = nullptr;
        S.activeCalls = S.secondaryCalls = S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.activeCalls == 0 && S.secondaryCalls == 0);
        CHECK(S.isAliveCalls == 0);

        // On fire but flame-proof (byte 0x66 bit 3): same.
        at<void*>(ped, 0x900) = fire;
        at<unsigned char>(ped, 0x66) = 0x08;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.activeCalls == 0 && S.isAliveCalls == 0);
        // Neighbouring bits do not gate.
        at<unsigned char>(ped, 0x66) = 0xF7;
        S.activeTask = nullptr;
        S.secondaryTask = nullptr;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.activeCalls == 1);
        CHECK(S.activeManager == intelligence + 0x08);
        CHECK(S.secondaryCalls == 1);
        CHECK(S.secondarySlot == 4);
        CHECK(S.secondaryManager == intelligence + 0x08);
        CHECK(S.isAliveCalls == 1);
        at<unsigned char>(ped, 0x66) = 0;

        // Dead ped past every gate: unaffected.
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 1;

        // Active task 250 (already reacting): unaffected,
        // secondary query and IsAlive not reached.
        char* onFireTask = fakeTask(250);
        S.activeTask = onFireTask;
        S.secondaryCalls = S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.secondaryCalls == 0 && S.isAliveCalls == 0);
        // Other active task types pass through.
        at<int>(onFireTask, 0x08) = 249;
        CHECK(ev.AffectsPed(pedPtr));
        S.activeTask = nullptr;

        // Secondary slot-4 task 255: unaffected, IsAlive
        // not reached. Other types pass through.
        char* playerOnFire = fakeTask(255);
        S.secondaryTask = playerOnFire;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 0);
        at<int>(playerOnFire, 0x08) = 254;
        CHECK(ev.AffectsPed(pedPtr));
        S.secondaryTask = nullptr;
        std::free(onFireTask);
        std::free(playerOnFire);
    }

    // ---- Clone resets base fields (quirk) ----
    {
        CEventOnFire ev;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        S.eventNewCalls = 0;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == 0x10);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 58);
        CHECK(clone->GetLocalSoundLevel() == 60.0f);
        S.eventDeleteCalls = 0;
        delete clone; // virtual dtor + pool delete
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(ped);
    std::free(intelligence);
    std::free(fire);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
