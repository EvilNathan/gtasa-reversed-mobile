// Host test for CEventFireNearby (reversed, not verified).
#include "../source/game/Events/EventFireNearby.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventFireNearby itself: base
// vtables come from defining the base member functions below.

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
    int findTaskCalls = 0;
    int findTaskType = -1;
    const void* findTaskManager = nullptr;
    int isAlive = 1, isAliveCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_find_active_task(
    const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_active_task(
    const void* taskManager, int type) {
    ++S.findTaskCalls;
    S.findTaskType = type;
    S.findTaskManager = taskManager;
    return S.activeTask;
}
extern "C" __attribute__((weak)) bool stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return S.isAlive != 0;
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone.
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
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    CEventEditableResponse* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

int main() {
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x100);
    at<void*>(ped, 0x538) = intelligence;
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    char* someTask = fakeObj(0x40);

    // ---- ctor / accessors / layout ----
    {
        CEventFireNearby ev(CVector(1.5f, -2.5f, 3.5f));
        CHECK(ev.m_vFirePos.x == 1.5f && ev.m_vFirePos.y == -2.5f &&
              ev.m_vFirePos.z == 3.5f);
        // m_vFirePos reuses the base tail padding at 0x14.
        CHECK(reinterpret_cast<char*>(&ev.m_vFirePos) -
                  reinterpret_cast<char*>(&ev) ==
              0x14);
        CHECK(sizeof(CEventFireNearby) == 0x20);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 59);
        CHECK(ev.GetEventPriority() == 17);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited
        // TakesPriorityOver is unconditional, even vs itself.
        CHECK(ev.TakesPriorityOver(ev));
    }

    // ---- AffectsPed: task 604 gate, then IsAlive only ----
    {
        // Fire position is irrelevant, however far away / NaN.
        CEventFireNearby ev(CVector(std::nanf(""), 1e30f, -1e30f));
        S.activeTask = nullptr;
        S.isAlive = 1;
        S.findTaskCalls = 0;
        S.isAliveCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.findTaskCalls == 1);
        CHECK(S.findTaskType == 604);
        CHECK(S.findTaskManager == intelligence + 0x08);
        CHECK(S.isAliveCalls == 1);
        // Dead ped: unaffected.
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        // Already extinguishing fires: unaffected, and the
        // task check runs before IsAlive (dead or alive).
        S.activeTask = someTask;
        S.isAlive = 1;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 0);
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 0);
        S.activeTask = nullptr;
        S.isAlive = 1;
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventFireNearby ev(CVector(4.0f, 5.0f, 6.0f));
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CEventFireNearby* c = static_cast<CEventFireNearby*>(clone);
        CHECK(c->m_vFirePos.x == 4.0f && c->m_vFirePos.y == 5.0f &&
              c->m_vFirePos.z == 6.0f);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->GetEventType() == 59);
        delete clone; // virtual dtor + pool delete
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(ped);
    std::free(intelligence);
    std::free(someTask);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
