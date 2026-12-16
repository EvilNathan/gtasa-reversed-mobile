// Host test for CEventVehicleToSteal (reversed, not verified).
#include "../source/game/Events/EventVehicleToSteal.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Externals already reversed elsewhere (CEntity reference
// bookkeeping, CPed::IsAlive, CTaskManager::FindTaskByType,
// CTheScripts::IsPlayerOnAMission, CPad::GetPad, CEvent) get
// weak stubs (attribute in front of the out-of-line
// definition) so the real definitions win when linked
// together. FindPlayerPed is still unmapped in the ledger
// and has a weak inert stub in tests/collision_stubs.cpp, so
// its stub here is STRONG. No libc/libm/std::/global
// new/delete stubs, and no vtable/typeinfo stubs for
// CEventVehicleToSteal itself: the base vtable comes from
// defining the base member functions below.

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
    void* player = nullptr;
    int findPlayerCalls = 0;
    int findPlayerArg = 0;
    void* task = nullptr;
    int findTaskCalls = 0;
    const void* findTaskThis = nullptr;
    int findTaskSlot = -1, findTaskType = -1;
    uintptr_t missionRaw = 0;
    int missionCalls = 0;
    void* pad = nullptr;
    int getPadCalls = 0;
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
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int,
                                                       int)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
extern "C" __attribute__((weak)) void* stub_find_task(const void* self,
                                                       int slot,
                                                       int type) {
    ++S.findTaskCalls;
    S.findTaskThis = self;
    S.findTaskSlot = slot;
    S.findTaskType = type;
    return S.task;
}
extern "C" __attribute__((weak)) void* stub_on_mission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
extern "C" __attribute__((weak)) void* stub_on_mission() {
    ++S.missionCalls;
    return reinterpret_cast<void*>(S.missionRaw);
}
extern "C" __attribute__((weak)) void* stub_get_pad(int)
    asm("_ZN4CPad6GetPadEi");
extern "C" __attribute__((weak)) void* stub_get_pad(int) {
    ++S.getPadCalls;
    return S.pad;
}

// ---- strong stub: FindPlayerPed is unmapped, weak inert stub
// in tests/collision_stubs.cpp ------------------------------------
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int arg) {
    ++S.findPlayerCalls;
    S.findPlayerArg = arg;
    return S.player;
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
    char* otherVehicle = static_cast<char*>(std::calloc(1, 0x100));
    char* ped = static_cast<char*>(std::calloc(1, 0x1000));
    char* player = static_cast<char*>(std::calloc(1, 0x1000));
    char* intelligence = static_cast<char*>(std::calloc(1, 0x100));
    char* task = static_cast<char*>(std::calloc(1, 0x100));
    char* pad = static_cast<char*>(std::calloc(1, 0x200));
    CVehicle* vehiclePtr = reinterpret_cast<CVehicle*>(vehicle);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    at<int>(ped, 0x600) = 1; // alive
    at<void*>(player, 0x538) = intelligence;
    S.player = player;
    S.pad = pad;

    // ---- ctor / dtor / accessors ----
    {
        CEventVehicleToSteal ev(vehiclePtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterThis == vehicle);
        CHECK(S.lastRegisterSlot == &ev.m_pVehicle);
        CHECK(ev.m_pVehicle == vehiclePtr);
        CHECK(ev.GetVehicle() == vehiclePtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 28);
        CHECK(ev.GetEventPriority() == 7);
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
        CEventVehicleToSteal ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetVehicle() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- Clone resets base fields, re-registers (quirk) ----
    {
        CEventVehicleToSteal ev(vehiclePtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventVehicleToSteal* c =
            static_cast<CEventVehicleToSteal*>(clone);
        CHECK(c->GetEventType() == 28);
        CHECK(c->GetEventPriority() == 7);
        CHECK(c->m_pVehicle == vehiclePtr);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- AffectsPed: dead / null vehicle gates ----
    {
        CEventVehicleToSteal ev(vehiclePtr);
        at<int>(ped, 0x720) = 6;
        at<void*>(ped, 0x708) = vehicle;
        at<void*>(player, 0x708) = otherVehicle; // not player's
        S.task = nullptr;
        at<int>(ped, 0x600) = 0; // dead
        int before = S.findPlayerCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findPlayerCalls == before); // no lookup when dead
        at<int>(ped, 0x600) = 2; // bit 0 clear: dead (quirk)
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 3; // bit 0 set: alive (quirk)
        CHECK(ev.AffectsPed(pedPtr));
        // FindPlayerPed(-1) twice per call (quirk), task search
        // on the player's task manager, slot 3, type 701.
        CHECK(S.findPlayerCalls == before + 2);
        CHECK(S.findPlayerArg == -1);
        CHECK(S.findTaskThis == intelligence + 0x08);
        CHECK(S.findTaskSlot == 3 && S.findTaskType == 701);
        at<int>(ped, 0x600) = 1;
    }
    {
        CEventVehicleToSteal ev(nullptr);
        const int before = S.findPlayerCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // null vehicle, live ped
        CHECK(S.findPlayerCalls == before);
    }

    // ---- AffectsPed: player's enter-car task gate ----
    {
        CEventVehicleToSteal ev(vehiclePtr);
        S.task = task;
        at<void*>(task, 0x18) = otherVehicle; // non-null: blocked
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(task, 0x18) = nullptr; // null: proceeds
        CHECK(ev.AffectsPed(pedPtr));
        S.task = nullptr;
    }

    // ---- AffectsPed: stealing the player's own vehicle ----
    {
        CEventVehicleToSteal ev(vehiclePtr);
        at<void*>(player, 0x708) = vehicle; // player's vehicle
        at<int>(ped, 0x720) = 6;
        at<void*>(ped, 0x708) = vehicle;
        S.missionRaw = 1; // on a mission: blocked
        CHECK(!ev.AffectsPed(pedPtr));
        S.missionRaw = 0x100; // low byte 0: proceeds (quirk)
        at<uint8_t>(pad, 0x110) = 0x20; // pad bit 5: blocked
        CHECK(!ev.AffectsPed(pedPtr));
        at<uint8_t>(pad, 0x110) = 0xDF; // bit 5 clear: falls
        CHECK(ev.AffectsPed(pedPtr));   // through to type check
        at<uint8_t>(pad, 0x110) = 0;
        S.missionRaw = 0;
        // Not the player's vehicle: mission/pad never consulted.
        at<void*>(player, 0x708) = otherVehicle;
        S.missionRaw = 1;
        const int missionBefore = S.missionCalls;
        const int padBefore = S.getPadCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.missionCalls == missionBefore);
        CHECK(S.getPadCalls == padBefore);
        S.missionRaw = 0;
    }

    // ---- AffectsPed: ped-type tail ----
    {
        CEventVehicleToSteal ev(vehiclePtr);
        at<void*>(player, 0x708) = otherVehicle;
        at<int>(ped, 0x720) = 6; // same vehicle only
        at<void*>(ped, 0x708) = vehicle;
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = otherVehicle;
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x720) = 20; // inverse: different vehicle
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = vehicle;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = nullptr;
        CHECK(ev.AffectsPed(pedPtr));
        at<int>(ped, 0x720) = 7; // any other type: never
        at<void*>(ped, 0x708) = vehicle;
        CHECK(!ev.AffectsPed(pedPtr));
    }

    if (failures == 0)
        std::printf("test_event_vehicle_to_steal: OK\n");
    return failures ? 1 : 0;
}
