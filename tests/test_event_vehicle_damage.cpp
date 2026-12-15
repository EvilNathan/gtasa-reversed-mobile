// Host test for CEventVehicleDamage (reversed, not verified).
#include "../source/game/Events/EventVehicleDamage.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// Stubs for symbols already reversed elsewhere are weak
// (attribute in front of the out-of-line definition) so the
// real definitions win when linked together. FindPlayerPed /
// FindPlayerWanted are not reversed yet and only have weak
// inert stubs in tests/collision_stubs.cpp, so their stubs
// here are strong. No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs for CEventVehicleDamage
// itself: base vtables come from defining the base member
// functions below.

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
    const void* registerRefAddrs[4] = {};
    bool nullInflictorOnVehicleRegister = false;
    int isAlive = 1, isAliveCalls = 0;
    int isPlayer = 0, isPlayerCalls = 0;
    int isPassenger = 0, isPassengerCalls = 0;
    const void* passengerVehicle = nullptr;
    const void* passengerPed = nullptr;
    void* playerPed = nullptr;
    int findPlayerPedCalls = 0, findPlayerPedArg = 0;
    void* playerWanted = nullptr;
    int findPlayerWantedCalls = 0, findPlayerWantedArg = 0;
    int dontCare = 0, dontCareCalls = 0, dontCareArg = 0;
    char* pedToMutate = nullptr;
    int mutatePedTypeTo = -1;
    int registerCrimeCalls = 0;
    void* crimeWanted = nullptr;
    int crimeType = -1;
    const float* crimePos = nullptr;
    void* crimePed = nullptr;
    int crimeDontCare = -1;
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
static void setEntityType(char* e, int type) {
    at<uint8>(e, 0x5A) = static_cast<uint8>(type);
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* ref) {
    if (S.registerRef < 4)
        S.registerRefAddrs[S.registerRef] = ref;
    ++S.registerRef;
    if (S.nullInflictorOnVehicleRegister) {
        S.nullInflictorOnVehicleRegister = false;
        // Simulate a registration side effect clearing the
        // inflictor member (the next slot after m_pVehicle).
        static_cast<void**>(ref)[1] = nullptr;
    }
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
extern "C" __attribute__((weak)) void* stub_is_player(void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void*) {
    ++S.isPlayerCalls;
    return asBool(S.isPlayer);
}
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_passenger(void* vehicle,
                                                          void* ped) {
    ++S.isPassengerCalls;
    S.passengerVehicle = vehicle;
    S.passengerPed = ped;
    return asBool(S.isPassenger);
}
extern "C" __attribute__((weak)) void* stub_dont_care(int)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
extern "C" __attribute__((weak)) void* stub_dont_care(int pedType) {
    ++S.dontCareCalls;
    S.dontCareArg = pedType;
    if (S.pedToMutate && S.mutatePedTypeTo >= 0)
        at<int32>(S.pedToMutate, 0x720) = S.mutatePedTypeTo;
    return asBool(S.dontCare);
}
extern "C" __attribute__((weak)) void* stub_register_crime(
    void*, int, const float*, void*, bool)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
extern "C" __attribute__((weak)) void* stub_register_crime(
    void* wanted, int crime, const float* pos, void* ped,
    bool dontCare) {
    ++S.registerCrimeCalls;
    S.crimeWanted = wanted;
    S.crimeType = crime;
    S.crimePos = pos;
    S.crimePed = ped;
    S.crimeDontCare = dontCare ? 1 : 0;
    return nullptr;
}

// ---- strong stubs: not reversed yet, weak inert in
// tests/collision_stubs.cpp -----------------------------------------
extern "C" void* stub_find_player_ped(int)
    asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int player) {
    ++S.findPlayerPedCalls;
    S.findPlayerPedArg = player;
    return S.playerPed;
}
extern "C" void* stub_find_player_wanted(int)
    asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_player_wanted(int player) {
    ++S.findPlayerWantedCalls;
    S.findPlayerWantedArg = player;
    return S.playerWanted;
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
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

// Concrete stand-in for the derived Weapon/Collision classes.
struct TestEvent : CEventVehicleDamage {
    using CEventVehicleDamage::CEventVehicleDamage;
    int32 GetEventType() const override { return 999; }
    CEvent* CloneEditable() const override { return nullptr; }
};
// Overrides IsCriminalEvent to prove ReportCriminalEvent
// dispatches through the vtable.
struct CriminalEvent : TestEvent {
    using TestEvent::TestEvent;
    bool IsCriminalEvent() const override { return true; }
};

int main() {
    char* vehicle = fakeObj();
    char* otherVehicle = fakeObj();
    char* inflictorPed = fakeObj();
    setEntityType(inflictorPed, 3);
    char* inflictorVehicle = fakeObj();
    setEntityType(inflictorVehicle, 2);
    char* driver = fakeObj();
    char* ped = fakeObj();
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    auto* vehPtr = reinterpret_cast<CVehicle*>(vehicle);
    auto* infPtr = reinterpret_cast<CEntity*>(inflictorPed);
    const eWeaponType weapon = static_cast<eWeaponType>(30);

    // ---- ctor / dtor / accessors ----
    {
        TestEvent ev(vehPtr, infPtr, weapon);
        CHECK(S.registerRef == 2);
        CHECK(S.registerRefAddrs[0] == &ev.m_pVehicle);
        CHECK(S.registerRefAddrs[1] == &ev.m_pInflictor);
        CHECK(ev.m_pVehicle == vehPtr && ev.m_pInflictor == infPtr);
        CHECK(ev.m_eWeaponUsed == weapon);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventPriority() == 49);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(std::fabs(ev.GetLocalSoundLevel() - 55.0f) < 1e-5f);
        CHECK(ev.HasEditableResponse()); // inherited
    }
    CHECK(S.cleanUpRef == 2);
    {
        TestEvent ev(nullptr, nullptr, weapon);
        CHECK(S.registerRef == 2); // no register for nulls
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.IsCriminalEvent());
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // no inflictor
        CHECK(S.isAliveCalls == 1);    // IsAlive checked first
    }
    CHECK(S.cleanUpRef == 2); // no cleanup for nulls
    // Quirk: inflictor re-read after vehicle registration.
    {
        S.nullInflictorOnVehicleRegister = true;
        const int refsBefore = S.registerRef;
        TestEvent ev(vehPtr, infPtr, weapon);
        CHECK(ev.m_pInflictor == nullptr);
        CHECK(S.registerRef == refsBefore + 1); // vehicle only
    }

    // ---- AffectsPed ----
    {
        TestEvent ev(vehPtr, infPtr, weapon);
        at<void*>(ped, 0x708) = vehicle; // ped in damaged vehicle
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = otherVehicle;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = nullptr;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = vehicle;
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // dead ped
        S.isAlive = 1;
        // Passenger of a driven vehicle: unaffected even in
        // the damaged vehicle (quirk).
        at<uint8>(ped, 0x585) = 1; // bInVehicle
        at<void*>(vehicle, 0x5A0) = driver;
        S.isPassenger = 1;
        S.isPassengerCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isPassengerCalls == 1);
        CHECK(S.passengerVehicle == vehicle);
        CHECK(S.passengerPed == ped);
        // Driverless vehicle: falls through to comparison.
        at<void*>(vehicle, 0x5A0) = nullptr;
        CHECK(ev.AffectsPed(pedPtr));
        // Not a passenger (the driver): affected.
        at<void*>(vehicle, 0x5A0) = driver;
        S.isPassenger = 0;
        CHECK(ev.AffectsPed(pedPtr));
        // Flag clear: IsPassenger not consulted.
        at<uint8>(ped, 0x585) = 0;
        S.isPassenger = 1;
        S.isPassengerCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isPassengerCalls == 0);
        at<void*>(vehicle, 0x5A0) = nullptr;
    }
    {
        // Null damaged vehicle: never affects, but the
        // passenger gate still runs first.
        TestEvent ev(nullptr, infPtr, weapon);
        at<void*>(ped, 0x708) = vehicle;
        CHECK(!ev.AffectsPed(pedPtr));
    }

    // ---- GetSourceEntity ----
    {
        TestEvent ev(vehPtr, infPtr, weapon);
        CHECK(ev.GetSourceEntity() == infPtr); // ped inflictor
    }
    {
        auto* infVehPtr =
            reinterpret_cast<CEntity*>(inflictorVehicle);
        TestEvent ev(vehPtr, infVehPtr, weapon);
        CHECK(ev.GetSourceEntity() == infVehPtr); // no driver
        at<void*>(inflictorVehicle, 0x5A0) = driver;
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(driver));
        at<void*>(inflictorVehicle, 0x5A0) = nullptr;
        // Type bits above the low 3 are ignored.
        at<uint8>(inflictorVehicle, 0x5A) = 0xFA; // & 7 == 2
        at<void*>(inflictorVehicle, 0x5A0) = driver;
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(driver));
        at<void*>(inflictorVehicle, 0x5A0) = nullptr;
        setEntityType(inflictorVehicle, 2);
    }

    // ---- IsCriminalEvent ----
    {
        TestEvent ev(vehPtr, infPtr, weapon);
        S.isPlayer = 0;
        S.isPlayerCalls = 0;
        CHECK(!ev.IsCriminalEvent());
        CHECK(S.isPlayerCalls == 1);
        S.isPlayer = 1;
        CHECK(ev.IsCriminalEvent()); // player ped inflictor
        S.isPlayer = 0;
    }
    {
        auto* infVehPtr =
            reinterpret_cast<CEntity*>(inflictorVehicle);
        TestEvent ev(vehPtr, infVehPtr, weapon);
        S.isPlayerCalls = 0;
        S.playerPed = driver;
        at<void*>(inflictorVehicle, 0x5A0) = driver;
        CHECK(ev.IsCriminalEvent()); // player driving
        CHECK(S.isPlayerCalls == 0); // vehicle: no IsPlayer
        CHECK(S.findPlayerPedArg == -1);
        at<void*>(inflictorVehicle, 0x5A0) = ped;
        CHECK(!ev.IsCriminalEvent()); // someone else driving
        at<void*>(inflictorVehicle, 0x5A0) = nullptr;
        S.playerPed = nullptr;
        CHECK(ev.IsCriminalEvent()); // both null: equal (quirk)
    }

    // ---- ReportCriminalEvent ----
    {
        // Player-ped inflictor makes it criminal.
        TestEvent ev(vehPtr, infPtr, weapon);
        S.isPlayer = 1;
        at<float>(inflictorPed, 0x08) = 1.0f;
        at<float>(inflictorPed, 0x0C) = 2.0f;
        at<float>(inflictorPed, 0x10) = 3.0f;
        char* wanted = fakeObj(0x100);
        S.playerWanted = wanted;
        S.dontCare = 1;
        at<int32>(ped, 0x720) = 6; // cop
        S.registerCrimeCalls = 0;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == 1);
        CHECK(S.crimeWanted == wanted);
        CHECK(S.findPlayerWantedArg == -1);
        CHECK(S.crimeType == 8);
        CHECK(S.crimePos ==
              reinterpret_cast<const float*>(inflictorPed + 0x08));
        CHECK(S.crimePed == ped);
        CHECK(S.crimeDontCare == 1);
        CHECK(S.dontCareArg == 6);
        // Non-cop victim: queried but not registered.
        at<int32>(ped, 0x720) = 4;
        S.dontCareCalls = 0;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == 1);
        CHECK(S.dontCareCalls == 1); // query runs before gate
        CHECK(S.dontCareArg == 4);
        // Quirk: ped type re-read after the query.
        S.pedToMutate = ped;
        S.mutatePedTypeTo = 6;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == 2); // became 6: registers
        at<int32>(ped, 0x720) = 6;
        S.mutatePedTypeTo = 4;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == 2); // became 4: gated out
        S.pedToMutate = nullptr;
        S.mutatePedTypeTo = -1;
        // Matrix position wins over simple transform.
        char* mat = fakeObj(0x100);
        at<void*>(inflictorPed, 0x18) = mat;
        at<int32>(ped, 0x720) = 6;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.crimePos ==
              reinterpret_cast<const float*>(mat + 0x30));
        at<void*>(inflictorPed, 0x18) = nullptr;
        std::free(mat);
        // Not criminal: nothing queried or registered.
        S.isPlayer = 0;
        S.dontCareCalls = 0;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == 3);
        CHECK(S.dontCareCalls == 0);
        std::free(wanted);
        S.playerWanted = nullptr;
    }
    {
        // Virtual dispatch: derived IsCriminalEvent override
        // runs even though the inflictor is not the player.
        CriminalEvent ev(vehPtr, infPtr, weapon);
        S.isPlayer = 0;
        at<int32>(ped, 0x720) = 6;
        const int crimesBefore = S.registerCrimeCalls;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == crimesBefore + 1);
        // Null inflictor: criminal override still gated.
        CriminalEvent evNull(vehPtr, nullptr, weapon);
        S.dontCareCalls = 0;
        evNull.ReportCriminalEvent(pedPtr);
        CHECK(S.registerCrimeCalls == crimesBefore + 1);
        CHECK(S.dontCareCalls == 0);
    }

    std::free(vehicle);
    std::free(otherVehicle);
    std::free(inflictorPed);
    std::free(inflictorVehicle);
    std::free(driver);
    std::free(ped);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
