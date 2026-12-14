// Host test for CEventVehicleHitAndRun (reversed, not verified).
#include "../source/game/Events/EventVehicleHitAndRun.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

// Weak stubs (attribute in front) for externals already reversed
// elsewhere; strong stub only for FindPlayerWanted (unmapped,
// and it has a weak inert stub in collision_stubs.cpp). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: the CEvent
// base vtable/typeinfo come from defining its members below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct Vec3 {
    float x, y, z;
};

struct State {
    std::string log; // call order: R=register C=cleanup
    void* lastRegisterThis = nullptr;
    void* lastRegisterRef = nullptr;
    int alive = 1;
    void* playerPed = nullptr;
    int isPlayerCalls = 0;
    int findWantedArg = 0;
    void* wanted = reinterpret_cast<void*>(0x1234);
    int crime = -1, crimeDontCare = -1;
    const void* crimePos = nullptr;
    void* crimeId = nullptr;
    void* crimeThis = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self, void* ref) {
    S.log += 'R';
    S.lastRegisterThis = self;
    S.lastRegisterRef = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self, void*) {
    S.log += (self == S.playerPed) ? 'p' : 'C';
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*) asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(S.alive));
}
extern "C" __attribute__((weak)) void* stub_is_player(void*) asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void* p) {
    ++S.isPlayerCalls;
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(p == S.playerPed));
}
extern "C" __attribute__((weak)) void* stub_register_crime(void*, int, const Vec3*, void*, bool) asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
extern "C" __attribute__((weak)) void* stub_register_crime(void* self, int crime, const Vec3* pos, void* id, bool dontCare) {
    S.crimeThis = self;
    S.crime = crime;
    S.crimePos = pos;
    S.crimeId = id;
    S.crimeDontCare = dontCare;
    return nullptr;
}

// ---- strong stub: not yet reversed -------------------------------
extern "C" void* stub_find_wanted(int) asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_wanted(int player) {
    S.findWantedArg = player;
    return S.wanted;
}

// ---- CEvent base (reversed elsewhere): weak definitions ----------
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

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

int main() {
    char* ped = fakeObj();
    char* driver = fakeObj();
    char* vehicle = fakeObj();
    char* matrix = fakeObj(0x100);
    at<void*>(vehicle, 0x18) = matrix;       // m_pMat
    at<float>(matrix, 0x30) = 1.0f;          // matrix pos
    at<float>(matrix, 0x34) = 2.0f;
    at<float>(matrix, 0x38) = 3.0f;
    at<void*>(vehicle, 0x5A0) = driver;      // pDriver
    at<int32>(ped, 0x720) = 6;               // m_nPedType: cop

    // Ctor: vehicle reference registered before ped, no guards.
    S = State{};
    S.playerPed = ped; // cleanup log marks the ped with 'p'
    {
        CEventVehicleHitAndRun e(reinterpret_cast<CPed*>(ped),
                                 reinterpret_cast<CVehicle*>(vehicle));
        CHECK(S.log == "RR");
        CHECK(S.lastRegisterThis == ped);
        CHECK(S.lastRegisterRef == &e.m_pPed);
        CHECK(e.m_pPed == reinterpret_cast<CPed*>(ped));
        CHECK(e.m_pVehicle == reinterpret_cast<CVehicle*>(vehicle));
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.GetEventType() == 14 && e.GetEventPriority() == 14);
        CHECK(e.GetLifeTime() == 0);
        CHECK(std::fabs(e.GetLocalSoundLevel() - 100.0f) < 1e-5f);

        // AffectsPed is exactly ped->IsAlive(), this ignored.
        S.alive = 1;
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(driver)));
        S.alive = 0;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(driver)));

        // IsCriminalEvent: driver must exist and be the player.
        S.playerPed = driver;
        CHECK(e.IsCriminalEvent());
        S.playerPed = ped;
        CHECK(!e.IsCriminalEvent());
        at<void*>(vehicle, 0x5A0) = nullptr;
        S.isPlayerCalls = 0;
        CHECK(!e.IsCriminalEvent() && S.isPlayerCalls == 0);
        at<void*>(vehicle, 0x5A0) = driver;

        // Report: argument ignored, cop ped type -> crime 11,
        // matrix position, driver pointer as crime id.
        S.playerPed = driver;
        e.ReportCriminalEvent(reinterpret_cast<CPed*>(driver));
        CHECK(S.findWantedArg == -1 && S.crimeThis == S.wanted);
        CHECK(S.crime == 11 && S.crimeDontCare == 0);
        CHECK(S.crimePos == matrix + 0x30 && S.crimeId == driver);

        // Non-cop ped type -> crime 10; no matrix -> inline pos.
        at<int32>(ped, 0x720) = 4;
        at<void*>(vehicle, 0x18) = nullptr;
        e.ReportCriminalEvent(nullptr);
        CHECK(S.crime == 10 && S.crimePos == vehicle + 0x8);
        at<void*>(vehicle, 0x18) = matrix;

        // Not criminal -> nothing registered.
        S.playerPed = ped;
        S.crime = -1;
        e.ReportCriminalEvent(nullptr);
        CHECK(S.crime == -1);

        // Clone: pool new + ctor again on same ped/vehicle.
        S.playerPed = driver;
        S.log.clear();
        CEvent* clone = e.Clone();
        CHECK(clone && S.eventNewCalls == 1 && S.log == "RR");
        auto* c = static_cast<CEventVehicleHitAndRun*>(clone);
        CHECK(c->m_pPed == e.m_pPed && c->m_pVehicle == e.m_pVehicle);
        CHECK(c->GetEventType() == 14);
        S.log.clear();
        S.playerPed = ped;
        delete clone; // virtual dtor + pool delete
        CHECK(S.log == "Cp" && S.eventDeleteCalls == 1);
    }
    // Dtor of e: vehicle cleanup before ped cleanup.
    CHECK(S.log == "CpCp");

    // Dtor guards null members (ctor does not, so set them
    // after construction).
    {
        CEventVehicleHitAndRun e(reinterpret_cast<CPed*>(ped),
                                 reinterpret_cast<CVehicle*>(vehicle));
        e.m_pPed = nullptr;
        e.m_pVehicle = nullptr;
        S.log.clear();
    }
    CHECK(S.log.empty());

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
