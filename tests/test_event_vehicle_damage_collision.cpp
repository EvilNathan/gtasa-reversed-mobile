// Host test for CEventVehicleDamageCollision (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventVehicleDamageCollision.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Externals already reversed elsewhere (CEntity reference
// bookkeeping, CPed/CVehicle queries, CPedType/CWanted and
// the CEvent / CEventEditableResponse / CEventVehicleDamage
// bases) get weak stubs (attribute in front of the
// out-of-line definition) so the real definitions win when
// linked together. FindPlayerPed / FindPlayerWanted are not
// reversed yet and only have weak inert stubs in
// tests/collision_stubs.cpp, so their stubs here are strong.
// No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for the class under test itself:
// base vtables come from defining the base member functions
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
    int registerRef = 0, cleanUpRef = 0;
    const void* registerSlots[8] = {};
    const void* cleanUpSlots[8] = {};
    int isAlive = 1, isPlayer = 0, isPassenger = 0;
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
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* slot) {
    if (S.registerRef < 8)
        S.registerSlots[S.registerRef] = slot;
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*,
                                                         void* slot) {
    if (S.cleanUpRef < 8)
        S.cleanUpSlots[S.cleanUpRef] = slot;
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_is_player(void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void*) {
    return asBool(S.isPlayer);
}
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*) {
    return asBool(S.isPassenger);
}
extern "C" __attribute__((weak)) void* stub_dont_care(int)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
extern "C" __attribute__((weak)) void* stub_dont_care(int) {
    return asBool(0);
}
extern "C" __attribute__((weak)) void* stub_register_crime(
    void*, int, const float*, void*, bool)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
extern "C" __attribute__((weak)) void* stub_register_crime(
    void*, int, const float*, void*, bool) {
    return nullptr;
}

// ---- strong stubs: not reversed yet, weak inert in
// tests/collision_stubs.cpp -----------------------------------------
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int) { return nullptr; }
extern "C" void* stub_find_player_wanted(int)
    asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_player_wanted(int) { return nullptr; }

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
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

// CEventEditableResponse is reversed in
// Events/EventEditableResponse.cpp: weak definitions here.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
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

// CEventVehicleDamage is reversed in
// Events/EventVehicleDamage.cpp: weak definitions here,
// mirroring its behaviour only where this test needs it
// (ctor/dtor reference bookkeeping, priority/lifetime/sound,
// source entity, criminal gate, affects-ped core).
__attribute__((weak)) CEventVehicleDamage::CEventVehicleDamage(
    CVehicle* vehicle, CEntity* inflictor,
    const eWeaponType weaponUsed)
    : m_pVehicle(vehicle), m_pInflictor(inflictor),
      m_eWeaponUsed(weaponUsed) {
    if (m_pVehicle)
        stub_register_ref(m_pVehicle, &m_pVehicle);
    if (m_pInflictor)
        stub_register_ref(m_pInflictor, &m_pInflictor);
}
__attribute__((weak)) CEventVehicleDamage::~CEventVehicleDamage() {
    if (m_pVehicle)
        stub_cleanup_ref(m_pVehicle, &m_pVehicle);
    if (m_pInflictor)
        stub_cleanup_ref(m_pInflictor, &m_pInflictor);
}
__attribute__((weak)) int32
CEventVehicleDamage::GetEventPriority() const {
    return 49;
}
__attribute__((weak)) int32 CEventVehicleDamage::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) bool
CEventVehicleDamage::AffectsPed(CPed* ped) const {
    if (!S.isAlive || !m_pInflictor || !m_pVehicle)
        return false;
    return at<const void*>(ped, 0x708) == m_pVehicle;
}
__attribute__((weak)) float
CEventVehicleDamage::GetLocalSoundLevel() const {
    return 55.0f;
}
__attribute__((weak)) CEntity*
CEventVehicleDamage::GetSourceEntity() const {
    return m_pInflictor;
}
__attribute__((weak)) bool
CEventVehicleDamage::IsCriminalEvent() const {
    return m_pInflictor && S.isPlayer;
}
__attribute__((weak)) void
CEventVehicleDamage::ReportCriminalEvent(CPed*) const {}

using Event = CEventVehicleDamageCollision;

int main() {
    char* vehicle = fakeObj();
    char* inflictor = fakeObj();
    at<uint8>(inflictor, 0x5A) = 3; // ped entity type
    char* ped = fakeObj();
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    auto* vehPtr = reinterpret_cast<CVehicle*>(vehicle);
    auto* infPtr = reinterpret_cast<CEntity*>(inflictor);
    const eWeaponType weapon = static_cast<eWeaponType>(49);

    // ---- ctor / own virtuals / inherited slots ----
    {
        Event ev(vehPtr, infPtr, weapon);
        CHECK(S.registerRef == 2);
        CHECK(S.registerSlots[0] == &ev.m_pVehicle);
        CHECK(S.registerSlots[1] == &ev.m_pInflictor);
        CHECK(ev.m_pVehicle == vehPtr && ev.m_pInflictor == infPtr);
        CHECK(ev.m_eWeaponUsed == weapon);
        CHECK(ev.GetEventType() == 73);
        CHECK(ev.GetEventPriority() == 49); // inherited
        CHECK(ev.GetLifeTime() == 0);       // inherited
        CHECK(std::fabs(ev.GetLocalSoundLevel() - 55.0f) < 1e-5f);
        CHECK(ev.HasEditableResponse());
        CHECK(ev.GetSourceEntity() == infPtr);
        CHECK(!ev.IsCriminalEvent()); // inflictor not player
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        // Through the base interface too (vtable dispatch).
        const CEvent& base = ev;
        CHECK(base.GetEventType() == 73);
        CHECK(base.GetEventPriority() == 49);
        // AffectsPed inherited: alive ped in the vehicle.
        at<void*>(ped, 0x708) = vehicle;
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = nullptr;
        CHECK(!ev.AffectsPed(pedPtr));
    }
    CHECK(S.cleanUpRef == 2);
    CHECK(S.cleanUpSlots[0] != nullptr &&
          S.cleanUpSlots[1] != nullptr);
    {
        // Null vehicle/inflictor: no reference bookkeeping.
        const int regBefore = S.registerRef;
        const int cleanBefore = S.cleanUpRef;
        Event ev(nullptr, nullptr, weapon);
        CHECK(S.registerRef == regBefore);
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.IsCriminalEvent());
        CHECK(ev.GetEventType() == 73);
        CHECK(S.cleanUpRef == cleanBefore);
    }

    // ---- CloneEditable / Clone ----
    {
        Event ev(vehPtr, infPtr, weapon);
        ev.m_iTaskType = 300;
        ev.m_iFacialTaskType = 7;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 1234;
        const int regBefore = S.registerRef;
        Event* clone = static_cast<Event*>(ev.CloneEditable());
        CHECK(clone != nullptr && clone != &ev);
        CHECK(clone->m_pVehicle == vehPtr);
        CHECK(clone->m_pInflictor == infPtr);
        CHECK(clone->m_eWeaponUsed == weapon);
        CHECK(clone->GetEventType() == 73);
        CHECK(clone->GetEventPriority() == 49);
        CHECK(S.registerRef == regBefore + 2);
        CHECK(S.registerSlots[(regBefore) % 8] ==
              &clone->m_pVehicle);
        // Editable fields + accumulated time reset by the
        // plain ctor (quirk).
        CHECK(clone->m_iTaskType == 200 &&
              clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand);
        CHECK(clone->m_iAccumulatedTime == 0 &&
              !clone->m_bIsPersistent);
        const int cleanBefore = S.cleanUpRef;
        void* vehSlot = &clone->m_pVehicle;
        void* infSlot = &clone->m_pInflictor;
        delete clone; // ~D0: base cleanup + operator delete
        CHECK(S.cleanUpRef == cleanBefore + 2);
        CHECK(S.cleanUpSlots[cleanBefore % 8] == vehSlot);
        CHECK(S.cleanUpSlots[(cleanBefore + 1) % 8] == infSlot);

        // Inherited Clone() copies the editable fields over,
        // but not the accumulated time.
        Event* clone2 = static_cast<Event*>(ev.Clone());
        CHECK(clone2 != nullptr && clone2 != &ev);
        CHECK(clone2->m_pVehicle == vehPtr &&
              clone2->m_eWeaponUsed == weapon);
        CHECK(clone2->m_iTaskType == 300 &&
              clone2->m_iFacialTaskType == 7 &&
              !clone2->m_bWitnessedFirstHand);
        CHECK(clone2->m_iAccumulatedTime == 0);
        // Delete through the base pointer (virtual ~D0).
        CEvent* asBase = clone2;
        delete asBase;
    }
    {
        // Clone of a null event stays null.
        Event ev(nullptr, nullptr, weapon);
        Event* clone = static_cast<Event*>(ev.CloneEditable());
        CHECK(clone != nullptr && clone != &ev);
        CHECK(clone->m_pVehicle == nullptr);
        CHECK(clone->m_pInflictor == nullptr);
        CHECK(clone->m_eWeaponUsed == weapon);
        delete clone;
    }

    std::free(vehicle);
    std::free(inflictor);
    std::free(ped);
    assert(failures == 0);
    if (failures == 0)
        std::printf("test_event_vehicle_damage_collision: OK\n");
    return failures ? 1 : 0;
}
