// Host test for CEventSexyVehicle (reversed, not verified).
#include "../source/game/Events/EventSexyVehicle.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventSexyVehicle.cpp is already
// reversed elsewhere (CEntity reference bookkeeping,
// CPed::IsAlive, CEvent), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventSexyVehicle itself: the
// base vtable comes from defining the base member functions
// below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* lastRegisterThis = nullptr;
    void* lastRegisterSlot = nullptr;
    void* lastCleanUpThis = nullptr;
    void* lastCleanUpSlot = nullptr;
    int isAliveCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterThis = self;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.lastCleanUpThis = self;
    S.lastCleanUpSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    // Raw IsAlive result stashed at +0x600 in the fake ped;
    // the caller tests bit 0 only.
    return reinterpret_cast<void*>(static_cast<uintptr_t>(
        at<int>(const_cast<void*>(ped), 0x600)));
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. Bodies mirror the reversed CEvent where
// this class inherits the slot.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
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
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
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
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

int main() {
    char* vehicle = static_cast<char*>(std::calloc(1, 0x100));
    char* ped = static_cast<char*>(std::calloc(1, 0x1000));
    CVehicle* vehiclePtr = reinterpret_cast<CVehicle*>(vehicle);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    at<int>(ped, 0x600) = 1; // alive

    // ---- ctor / dtor / accessors ----
    {
        CEventSexyVehicle ev(vehiclePtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterThis == vehicle);
        CHECK(S.lastRegisterSlot == &ev.m_pSexyVehicle);
        CHECK(ev.m_pSexyVehicle == vehiclePtr);
        CHECK(ev.GetSexyVehicle() == vehiclePtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 21);
        CHECK(ev.GetEventPriority() == 3);
        CHECK(ev.GetLifeTime() == 0);
        // Inherited CEvent slots (vtable TERAMATI): not an
        // editable response, vehicle is not the source entity.
        CHECK(!ev.HasEditableResponse());
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.IsCriminalEvent());
        CHECK(!ev.CanBeInterruptedBySameEvent());
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.lastCleanUpThis == vehicle);
    {
        CEventSexyVehicle ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetSexyVehicle() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- Clone resets base fields, re-registers (quirk) ----
    {
        CEventSexyVehicle ev(vehiclePtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventSexyVehicle* c = static_cast<CEventSexyVehicle*>(clone);
        CHECK(c->GetEventType() == 21);
        CHECK(c->GetEventPriority() == 3);
        CHECK(c->m_pSexyVehicle == vehiclePtr);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }
    {
        // Clone of a null-vehicle event: no reference traffic.
        CEventSexyVehicle ev(nullptr);
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.registerRef == refsBefore);
        CHECK(static_cast<CEventSexyVehicle*>(clone)
                  ->GetSexyVehicle() == nullptr);
        const int cleanBefore = S.cleanUpRef;
        delete clone;
        CHECK(S.cleanUpRef == cleanBefore);
    }

    // ---- AffectsPed ----
    {
        CEventSexyVehicle ev(vehiclePtr);
        at<int>(ped, 0x600) = 1;
        CHECK(ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 3; // bit 0 set: alive (quirk)
        CHECK(ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 0; // dead
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 2; // bit 0 clear: dead (quirk)
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 1;
    }
    {
        // Null vehicle never affects, even a live ped
        // (contrast CEventSexyPed's null sexy ped).
        CEventSexyVehicle ev(nullptr);
        at<int>(ped, 0x600) = 1;
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveBefore + 1); // ped asked first
    }

    if (failures == 0)
        std::printf("test_event_sexy_vehicle: OK\n");
    return failures ? 1 : 0;
}
