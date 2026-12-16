// Host test for CEventVehicleDied (reversed, not verified).
#include "../source/game/Events/EventVehicleDied.h"

#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventVehicleDied itself: the base
// vtable comes from defining the base member functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int registerRef = 0, cleanUpRef = 0;
    const void* registerRefThis = nullptr;
    const void* registerRefAddr = nullptr;
    int isAlive = 1, isAliveCalls = 0;
    void* task = nullptr;
    int findTaskCalls = 0;
    const void* findTaskManager = nullptr;
    int findTaskType = -1;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* ref) {
    ++S.registerRef;
    S.registerRefThis = self;
    S.registerRefAddr = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(
    const void* manager, int type) {
    ++S.findTaskCalls;
    S.findTaskManager = manager;
    S.findTaskType = type;
    return S.task;
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone.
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

int main() {
    char* vehicle = fakeObj();
    char* otherVehicle = fakeObj();
    char* ped = fakeObj();
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    char* intelligence = fakeObj(0x100);
    at<void*>(ped, 0x538) = intelligence;
    char* someTask = fakeObj(0x10);

    // ---- ctor / dtor / accessors ----
    {
        CEventVehicleDied ev(reinterpret_cast<CVehicle*>(vehicle));
        CHECK(S.registerRef == 1);
        CHECK(S.registerRefThis == vehicle);
        CHECK(S.registerRefAddr == &ev.m_pDeadVehicle);
        CHECK(ev.m_pDeadVehicle ==
              reinterpret_cast<CVehicle*>(vehicle));
        CHECK(!ev.m_bLeavingVehicle);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 35);
        CHECK(ev.GetEventPriority() == 72);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(!ev.HasEditableResponse()); // inherited, not editable
    }
    CHECK(S.cleanUpRef == 1);
    {
        // Quirk: ctor registers even a null vehicle; dtor does
        // not clean up a null vehicle.
        CEventVehicleDied ev(nullptr);
        CHECK(S.registerRef == 2);
        CHECK(S.registerRefThis == nullptr);
        CHECK(S.registerRefAddr == &ev.m_pDeadVehicle);
        // Null dead vehicle never affects, even in-vehicle.
        at<uint8>(ped, 0x585) = 1;
        at<void*>(ped, 0x708) = nullptr;
        S.task = someTask;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(ev.m_bLeavingVehicle); // cache still written
        at<uint8>(ped, 0x585) = 0;
        S.task = nullptr;
    }
    CHECK(S.cleanUpRef == 1);

    // ---- AffectsPed: alive gate first ----
    {
        CEventVehicleDied ev(reinterpret_cast<CVehicle*>(vehicle));
        at<void*>(ped, 0x708) = vehicle;
        at<uint8>(ped, 0x585) = 1;
        S.isAlive = 0;
        S.findTaskCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findTaskCalls == 0); // dead ped short-circuits
        CHECK(!ev.m_bLeavingVehicle);
        S.isAlive = 1;
    }

    // ---- AffectsPed: no leave task, in-vehicle flag decides ----
    {
        CEventVehicleDied ev(reinterpret_cast<CVehicle*>(vehicle));
        at<void*>(ped, 0x708) = vehicle;
        at<uint8>(ped, 0x585) = 0;
        S.task = nullptr;
        S.findTaskCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // not leaving, not in vehicle
        CHECK(S.findTaskCalls == 1);
        CHECK(S.findTaskManager == intelligence + 0x08);
        CHECK(S.findTaskType == 704);
        CHECK(!ev.m_bLeavingVehicle); // false cached, rechecked
        at<uint8>(ped, 0x585) = 1;
        CHECK(ev.AffectsPed(pedPtr)); // in the dead vehicle
        CHECK(S.findTaskCalls == 2);  // rechecked while false
        // In a different vehicle: unaffected.
        at<void*>(ped, 0x708) = otherVehicle;
        CHECK(!ev.AffectsPed(pedPtr));
        // No recorded vehicle: unaffected despite the flag.
        at<void*>(ped, 0x708) = nullptr;
        CHECK(!ev.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 0;
    }

    // ---- AffectsPed: leave task caches true, then sticks ----
    {
        CEventVehicleDied ev(reinterpret_cast<CVehicle*>(vehicle));
        at<void*>(ped, 0x708) = vehicle;
        at<uint8>(ped, 0x585) = 0; // flag clear: task path only
        S.task = someTask;
        S.findTaskCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(ev.m_bLeavingVehicle);
        CHECK(S.findTaskCalls == 1);
        // Cached true: task gone and flag clear, still affected
        // while +0x708 matches, and no recheck happens (quirk).
        S.task = nullptr;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.findTaskCalls == 1);
        // But the vehicle match is still required.
        at<void*>(ped, 0x708) = otherVehicle;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findTaskCalls == 1);
        at<void*>(ped, 0x708) = nullptr;
    }

    // ---- Clone resets cache and accumulated time (quirk) ----
    {
        CEventVehicleDied ev(reinterpret_cast<CVehicle*>(vehicle));
        ev.m_bLeavingVehicle = true;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventVehicleDied* c =
            static_cast<CEventVehicleDied*>(clone);
        CHECK(c->m_pDeadVehicle == ev.m_pDeadVehicle);
        CHECK(!c->m_bLeavingVehicle && c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // virtual dtor + pool delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(vehicle);
    std::free(otherVehicle);
    std::free(ped);
    std::free(intelligence);
    std::free(someTask);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
