// Host test for CEventKnockOffBike (reversed, not verified).
#include "../source/game/Events/EventKnockOffBike.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Weak stubs (attribute in front) for externals already reversed
// elsewhere; strong stubs only for not-yet-reversed externals. No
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
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

struct Vec3 {
    float x, y, z;
};

struct State {
    int registerRef = 0, cleanUpRef = 0, isAlive = 1;
    void* playerPed = nullptr;
    int isPlayerCalls = 0;
    int taskCtorDoor = -1, taskCtorFlag = -1, taskProcess = 0;
    int taskByte1C = -1, taskByte1F = -1, taskDtor = 0;
    int removeSitAnim = 0;
    float moveForce[3] = {0, 0, 0};
    int moveForceCalls = 0;
    int setPosInCar = 0, limitAngleCalls = 0;
    float rotateZ = 999.0f;
    bool losSeq[8] = {};
    int losCalls = 0;
    bool posOkSeq[8] = {};
    int posOkCalls = 0;
    int positionOutResult = 1, positionOutDoor = -1;
    int positionOutFlag = -1;
    void* playerWanted = reinterpret_cast<void*>(0x1234);
    int crime = -1, crimeDontCare = -1;
    const void* crimePos = nullptr;
    void* crimePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) { ++S.registerRef; return nullptr; }
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) { ++S.cleanUpRef; return nullptr; }
extern "C" __attribute__((weak)) void* stub_is_player(void*) asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void* p) {
    ++S.isPlayerCalls;
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(p == S.playerPed));
}
extern "C" __attribute__((weak)) void* stub_remove_sit(void*) asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
extern "C" __attribute__((weak)) void* stub_remove_sit(void*) { ++S.removeSitAnim; return nullptr; }
extern "C" __attribute__((weak)) void* stub_move_force(void*, Vec3) asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
extern "C" __attribute__((weak)) void* stub_move_force(void*, Vec3 v) {
    S.moveForce[0] = v.x; S.moveForce[1] = v.y; S.moveForce[2] = v.z;
    ++S.moveForceCalls; return nullptr;
}
extern "C" __attribute__((weak)) void* stub_set_pos_in_car(void*) asm("_ZN4CPed19SetPedPositionInCarEv");
extern "C" __attribute__((weak)) void* stub_set_pos_in_car(void*) { ++S.setPosInCar; return nullptr; }
extern "C" __attribute__((weak)) float stub_limit_angle(float) asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float stub_limit_angle(float a) {
    ++S.limitAngleCalls;
    while (a > 3.14159265f) a -= 6.2831853f;
    return a;
}
extern "C" __attribute__((weak)) void* stub_rotate_z(void*, float) asm("_ZN7CMatrix14SetRotateZOnlyEf");
extern "C" __attribute__((weak)) void* stub_rotate_z(void*, float a) { S.rotateZ = a; return nullptr; }
extern "C" __attribute__((weak)) void* stub_los(const Vec3*, const Vec3*, bool, bool, bool, bool, bool, bool, bool) asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" __attribute__((weak)) void* stub_los(const Vec3*, const Vec3*, bool, bool, bool, bool, bool, bool, bool) {
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(S.losSeq[S.losCalls++ & 7]));
}
extern "C" __attribute__((weak)) void* stub_position_out(void*, int, void*, bool) asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
extern "C" __attribute__((weak)) void* stub_position_out(void*, int door, void*, bool flag) {
    S.positionOutDoor = door; S.positionOutFlag = flag;
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(S.positionOutResult));
}
extern "C" __attribute__((weak)) void* stub_register_crime(void*, int, const Vec3*, void*, bool) asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
extern "C" __attribute__((weak)) void* stub_register_crime(void*, int crime, const Vec3* pos, void* ped, bool dontCare) {
    S.crime = crime; S.crimePos = pos; S.crimePed = ped;
    S.crimeDontCare = dontCare; return nullptr;
}

// ---- strong stubs: not yet reversed ------------------------------
extern "C" void* stub_is_alive(void*) asm("_ZNK4CPed7IsAliveEv");
extern "C" void* stub_is_alive(void*) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(S.isAlive));
}
extern "C" void* stub_task_ctor(void*, void*, int, bool) asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
extern "C" void* stub_task_ctor(void* task, void*, int door, bool flag) {
    S.taskCtorDoor = door; S.taskCtorFlag = flag;
    std::memset(task, 0xAA, 0x40);
    return nullptr;
}
extern "C" void* stub_task_process(void*, void*) asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
extern "C" void* stub_task_process(void* task, void*) {
    ++S.taskProcess;
    S.taskByte1C = static_cast<unsigned char*>(task)[0x1C];
    S.taskByte1F = static_cast<unsigned char*>(task)[0x1F];
    return nullptr;
}
extern "C" void stub_task_dtor(void*) asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
extern "C" void stub_task_dtor(void*) { ++S.taskDtor; }
extern "C" void* stub_find_wanted(int) asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_wanted(int) { return S.playerWanted; }
void* stub_ignore_entity asm("_ZN6CWorld13pIgnoreEntityE");

// Base class: body not reversed in this batch. Defining it here
// (strong, test-only) provides its vtable/typeinfo; ctor field
// values mimic the original base ctor (TERAMATI).
CEvent::CEvent() : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
CEvent::~CEvent() = default;
void* CEvent::operator new(std::size_t size) {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
int32 CEvent::GetEventType() const { return -1; }
int32 CEvent::GetEventPriority() const { return 0; }
int32 CEvent::GetLifeTime() const { return 0; }
CEvent* CEvent::Clone() const { return nullptr; }
bool CEvent::AffectsPed(CPed*) const { return false; }
bool CEvent::AffectsPedGroup(CPedGroup*) const { return false; }
bool CEvent::IsCriminalEvent() const { return false; }
void CEvent::ReportCriminalEvent(CPed*) const {}
bool CEvent::HasEditableResponse() const { return false; }
CEntity* CEvent::GetSourceEntity() const { return nullptr; }
bool CEvent::TakesPriorityOver(const CEvent&) const { return false; }
float CEvent::GetLocalSoundLevel() const { return 0.0f; }
bool CEvent::DoInformVehicleOccupants(CPed*) const { return false; }
bool CEvent::IsValid(CPed*) const { return true; }
bool CEvent::CanBeInterruptedBySameEvent() const { return false; }

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static bool fakePositionOk(void*, bool) {
    return S.posOkSeq[S.posOkCalls++ & 7];
}
static char* fakePed() {
    static void* vtbl[16] = {};
    vtbl[14] = reinterpret_cast<void*>(&fakePositionOk);
    char* ped = fakeObj();
    at<void*>(ped, 0) = vtbl;
    char* matrix = fakeObj(0x100);
    // right (1,0,0), forward (0,1,0), up (0,0,1), pos (0,0,0)
    at<float>(matrix, 0x00) = 1.0f;
    at<float>(matrix, 0x14) = 1.0f;
    at<float>(matrix, 0x28) = 1.0f;
    at<void*>(ped, 0x18) = matrix;
    at<float>(ped, 0xB0) = 100.0f;  // mass
    at<float>(ped, 0x6AC) = 100.0f; // health
    return ped;
}
static char* fakeVehicle(int32 type = 0) {
    char* vehicle = fakeObj();
    char* matrix = fakeObj(0x100);
    at<float>(matrix, 0x00) = 1.0f;
    at<float>(matrix, 0x14) = 1.0f;
    at<float>(matrix, 0x28) = 1.0f;
    at<void*>(vehicle, 0x18) = matrix;
    at<float>(vehicle, 0xB0) = 200.0f; // mass
    at<int32>(vehicle, 0x734) = type;
    return vehicle;
}
static CEventKnockOffBike makeEvent(void* vehicle, int weapon,
                                    int dirn = 0, void* dragging = nullptr,
                                    bool wasDriver = false,
                                    bool force = false) {
    return CEventKnockOffBike(
        static_cast<CVehicle*>(vehicle), CVector(1, 2, 3),
        CVector(0, 1, 0), 10.0f, 5.0f,
        static_cast<eWeaponType>(weapon), static_cast<int8>(dirn),
        1234, static_cast<CPed*>(dragging), wasDriver, force);
}

int main() {
    char* vehicle = fakeVehicle();
    char* ped = fakePed();
    char* dragging = fakePed();

    // Default ctor / getters.
    {
        S = State{};
        CEventKnockOffBike e;
        CHECK(e.m_fCollisionImpulse == 0 && e.m_fPedDamage == 0);
        CHECK(e.m_nDownTime == 0 && !e.m_pDraggingPed);
        CHECK(e.m_nDirn == 0 && !e.m_bWasDriver);
        CHECK(e.m_eWeaponUsed == 0 && e.m_nExitDoor == 0);
        CHECK(!e.m_pVehicle && e.m_iAccumulatedTime == 0);
        CHECK(e.GetEventType() == 8 && e.GetEventPriority() == 70);
        CHECK(e.GetLifeTime() == 0 && Near(e.GetLocalSoundLevel(), 60));
        CHECK(e.IsCriminalEvent());
    }

    // Parameter ctor / dtor.
    {
        S = State{};
        CEventKnockOffBike e = makeEvent(vehicle, 49, 2, dragging,
                                         true, true);
        CHECK(e.m_pVehicle == reinterpret_cast<CVehicle*>(vehicle));
        CHECK(e.m_vecColSpeed.x == 1 && e.m_vecColNormal.y == 1);
        CHECK(Near(e.m_fCollisionImpulse, 10) && Near(e.m_fPedDamage, 5));
        CHECK(e.m_nDownTime == 1234 && e.m_nDirn == 2);
        CHECK(e.m_bWasDriver && e.m_bForce && e.m_eWeaponUsed == 49);
        CHECK(e.m_nExitDoor == 0 && S.registerRef == 2);
    }
    CHECK(S.cleanUpRef == 2);

    // Copy / From / operator= / Clone quirks.
    {
        S = State{};
        CEventKnockOffBike e = makeEvent(vehicle, 54, 3, dragging,
                                         true, true);
        e.m_nExitDoor = 9;
        e.m_iAccumulatedTime = 99;
        CEventKnockOffBike copy(e);
        // m_bForce is not copied (fresh copy keeps uninitialised
        // bit, as in the original); From/operator= below prove it.
        CHECK(copy.m_bWasDriver);
        CHECK(copy.m_nExitDoor == 9 && copy.m_iAccumulatedTime == 0);
        CEventKnockOffBike dest;
        dest.m_bForce = true;
        int cleanBefore = S.cleanUpRef;
        dest = e; // no cleanup, force kept (quirks)
        CHECK(S.cleanUpRef == cleanBefore && dest.m_bForce);
        CHECK(dest.m_iAccumulatedTime == 0);
        CEvent* clone = e.Clone();
        CHECK(clone && S.eventNewCalls == 1);
        auto* cloned = static_cast<CEventKnockOffBike*>(clone);
        CHECK(cloned->m_bForce && cloned->m_nExitDoor == 0);
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
    }

    // AffectsPed.
    {
        S = State{};
        at<void*>(vehicle, 0x5A0) = ped; // driver
        CEventKnockOffBike e = makeEvent(vehicle, 49);
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CHECK(e.m_bWasDriver); // const method mutates (quirk)
        S.isAlive = 0;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S.isAlive = 1;
        at<uint8>(vehicle, 0x5A) = 0x60;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<uint8>(vehicle, 0x5A) = 0;
        at<uint64>(ped, 0x58C) = 0x08000000ULL; // pattern, no force
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CEventKnockOffBike forced = makeEvent(vehicle, 49, 0, nullptr,
                                              false, true);
        CHECK(forced.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<uint64>(ped, 0x58C) = 0;
        at<void*>(vehicle, 0x5A0) = nullptr;
        at<void*>(vehicle, 0x5B0) = ped; // passenger
        CEventKnockOffBike e2 = makeEvent(vehicle, 49);
        CHECK(e2.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CHECK(!e2.m_bWasDriver);
        at<void*>(vehicle, 0x5B0) = nullptr;
        CHECK(!e2.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CEventKnockOffBike none = makeEvent(nullptr, 49);
        CHECK(!none.AffectsPed(reinterpret_cast<CPed*>(ped)));
    }

    // ReportCriminalEvent.
    {
        S = State{};
        S.playerPed = dragging;
        CEventKnockOffBike e = makeEvent(vehicle, 49, 0, dragging);
        at<int32>(ped, 0x720) = 6;
        e.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == 5 && S.crimeDontCare == 0);
        CHECK(S.crimePed == ped);
        S.crime = -1;
        at<int32>(ped, 0x720) = 4;
        e.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == -1);
        at<int32>(ped, 0x720) = 6;
        S.playerPed = nullptr;
        e.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == -1);
    }

    // SetPedOutCar door selection + stack task fields.
    {
        S = State{};
        at<void*>(vehicle, 0x5A0) = ped;
        CEventKnockOffBike e = makeEvent(vehicle, 49);
        e.SetPedOutCar(reinterpret_cast<CPed*>(ped));
        CHECK(e.m_nExitDoor == 10 && S.taskCtorDoor == 10);
        CHECK(S.taskCtorFlag == 1 && S.taskByte1C == 0);
        CHECK(S.taskByte1F == 1 && S.taskProcess == 1);
        CHECK(S.removeSitAnim == 1 && S.taskDtor == 1);
        at<void*>(vehicle, 0x5A0) = nullptr;
        at<void*>(vehicle, 0x5A8) = ped;
        e.SetPedOutCar(reinterpret_cast<CPed*>(ped));
        CHECK(e.m_nExitDoor == 8);
        at<void*>(vehicle, 0x5A8) = nullptr;
        at<void*>(vehicle, 0x5B0) = ped;
        e.SetPedOutCar(reinterpret_cast<CPed*>(ped));
        CHECK(e.m_nExitDoor == 11);
        at<void*>(vehicle, 0x5B0) = nullptr;
        at<void*>(vehicle, 0x5B8) = ped;
        e.SetPedOutCar(reinterpret_cast<CPed*>(ped));
        CHECK(e.m_nExitDoor == 9);
        at<void*>(vehicle, 0x5B8) = nullptr;
        at<int32>(vehicle, 0x734) = 9;
        e.SetPedOutCar(reinterpret_cast<CPed*>(ped));
        CHECK(e.m_nExitDoor == 11);
        at<int32>(vehicle, 0x734) = 0;
        e.SetPedOutCar(reinterpret_cast<CPed*>(ped));
        CHECK(e.m_nExitDoor == 10);
    }

    // CalcForcesAndAnims: weapons 0/55/53.
    {
        S = State{};
        CEventKnockOffBike e = makeEvent(vehicle, 0);
        CHECK(e.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 191);
        CHECK(Near(at<float>(ped, 0x68), 1) &&
              Near(at<float>(ped, 0x70), 3));
        CHECK(at<void*>(ped, 0x180) == vehicle);
        CEventKnockOffBike e55 = makeEvent(vehicle, 55);
        CHECK(e55.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 191);
        at<float>(vehicle, 0x68) = 10.0f;
        at<float>(vehicle, 0x6C) = 20.0f;
        at<float>(vehicle, 0x70) = 30.0f;
        CEventKnockOffBike e53 = makeEvent(vehicle, 53);
        CHECK(e53.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 120);
        CHECK(Near(at<float>(ped, 0x68), 2) &&
              Near(at<float>(ped, 0x6C), 4) &&
              Near(at<float>(ped, 0x70), 0));
    }

    // CalcForcesAndAnims: weapon 49.
    {
        S = State{};
        std::srand(42);
        CEventKnockOffBike e = makeEvent(vehicle, 49, 2);
        // massRatio 0.5, factor -0.3, impulse 10, normal (0,1,0)
        CHECK(e.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 24);
        CHECK(Near(S.moveForce[0], 0) && Near(S.moveForce[1], -1.5f));
        CHECK(Near(S.moveForce[2], 0));
        float vz = at<float>(ped, 0x70);
        CHECK(vz > 3.0f && vz < 3.0f + 5.0f / 70.0f);
        CHECK(at<uint64>(ped, 0x584) & 0x8000000000000000ULL);
        CHECK(S.isPlayerCalls == 1); // discarded result (quirk)
        at<uint64>(ped, 0x584) = 0;
        CEventKnockOffBike bad = makeEvent(vehicle, 49, 7);
        CHECK(bad.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 15);
    }

    // CalcForcesAndAnims: weapon 54 + bike flag.
    {
        S = State{};
        at<uint64>(ped, 0x584) = 0;
        std::srand(42);
        at<uint8>(vehicle, 0xB94) = 1; // type 0 bike flag
        CEventKnockOffBike e = makeEvent(vehicle, 54, 2);
        CHECK(e.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 106);
        CHECK(Near(S.moveForce[1], -1.5f));
        CHECK(S.moveForce[2] >= 3.0f && S.moveForce[2] < 5.0f);
        CHECK(!(at<uint64>(ped, 0x584) & 0x8000000000000000ULL));
        at<uint8>(vehicle, 0xB94) = 0;
        CHECK(e.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 106);
        CHECK(at<uint64>(ped, 0x584) & 0x8000000000000000ULL);
        at<uint64>(ped, 0x584) = 0;
    }

    // CalcForcesAndAnims: direction path (weapon 50).
    {
        S = State{};
        // vehicle vel (10,20,30): fast
        at<void*>(ped, 0x180) = nullptr;
        CEventKnockOffBike d1 = makeEvent(vehicle, 50, 1);
        CHECK(d1.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 25);
        CHECK(Near(at<float>(ped, 0x68), 3) &&
              Near(at<float>(ped, 0x70), 9));
        // right (1,0,0)*6 + up (0,0,1)*5
        CHECK(Near(S.moveForce[0], 6) && Near(S.moveForce[2], 5));
        CHECK(at<void*>(ped, 0x180) == nullptr); // not written (quirk)
        CEventKnockOffBike d3 = makeEvent(vehicle, 50, 3);
        CHECK(d3.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 27);
        CHECK(Near(S.moveForce[0], -6) && Near(S.moveForce[2], 5));
        CEventKnockOffBike d0 = makeEvent(vehicle, 50, 0);
        CHECK(d0.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 106);
        CHECK(S.moveForceCalls == 2); // fast: no force for dirn 0
        CHECK(at<void*>(ped, 0x180) == vehicle);
        CEventKnockOffBike d5 = makeEvent(vehicle, 50, 5);
        CHECK(d5.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 15);
        // slow vehicle
        at<float>(vehicle, 0x68) = 0.1f;
        at<float>(vehicle, 0x6C) = 0.0f;
        at<float>(vehicle, 0x70) = 0.0f;
        CEventKnockOffBike s1 = makeEvent(vehicle, 50, 2);
        CHECK(s1.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 22);
        CHECK(Near(S.moveForce[0], 8) && Near(S.moveForce[2], 4));
        CHECK(Near(at<float>(ped, 0x68), 0.1f));
        CEventKnockOffBike s3 = makeEvent(vehicle, 50, 3);
        CHECK(s3.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 23);
        CHECK(Near(S.moveForce[0], -8) && Near(S.moveForce[2], 4));
        CEventKnockOffBike s0 = makeEvent(vehicle, 50, 0);
        CHECK(s0.CalcForcesAndAnims(reinterpret_cast<CPed*>(ped)) == 106);
        // forward (0,1,0)*-6 + up (0,0,1)*5
        CHECK(Near(S.moveForce[1], -6) && Near(S.moveForce[2], 5));
    }

    // SetPedSafePosition: LOS-clear success, type 9 setup, heading.
    {
        S = State{};
        char* bike = fakeVehicle(9);
        at<int32>(bike, 0x838) = 77;
        at<uint8>(bike, 0x7A8) = 1;
        CEventKnockOffBike e = makeEvent(bike, 50, 0, nullptr, true);
        S.posOkSeq[0] = false;
        S.losSeq[0] = true;
        at<void*>(ped, 0x6D8) = dragging;
        at<uint64>(ped, 0x584) = 3;
        CHECK(e.SetPedSafePosition(reinterpret_cast<CPed*>(ped)));
        CHECK(at<int32>(bike, 0x838) == 0 && at<uint8>(bike, 0x7A8) == 0);
        CHECK(S.setPosInCar == 1);
        CHECK(Near(S.rotateZ, 0.0f)); // fwd (0,1,0) -> atan2(0,1)
        CHECK(Near(at<float>(ped, 0x6C4), 0) &&
              Near(at<float>(ped, 0x6C8), 0));
        CHECK(stub_ignore_entity == nullptr);
        CHECK(at<void*>(ped, 0x6D8) == nullptr);
        CHECK((at<uint64>(ped, 0x584) & 3) == 0);
        CHECK(at<uint64>(ped, 0x584) & 0x8000000000000000ULL);
        at<uint64>(ped, 0x584) = 0;
    }

    // SetPedSafePosition: upside-down heading + passenger shift.
    {
        S = State{};
        char* bike = fakeVehicle(9);
        char* bikeMatrix = at<char*>(bike, 0x18);
        at<float>(bikeMatrix, 0x28) = -1.0f; // up.z < 0
        char* pedMatrix = at<char*>(ped, 0x18);
        at<float>(pedMatrix, 0x10) = 1.0f; // ped fwd (1,0,0)
        at<float>(pedMatrix, 0x14) = 0.0f;
        at<float>(pedMatrix, 0x30) = 10.0f;
        CEventKnockOffBike e = makeEvent(bike, 50, 0, nullptr, false);
        S.posOkSeq[0] = false;
        S.losSeq[0] = true;
        CHECK(e.SetPedSafePosition(reinterpret_cast<CPed*>(ped)));
        CHECK(S.limitAngleCalls == 1);
        CHECK(Near(S.rotateZ, 3.14159265f));
        // dot(bikeFwd, pedFwd) = 0 -> shift 0.8 along ped fwd
        CHECK(Near(at<float>(pedMatrix, 0x30), 9.2f));
        at<float>(pedMatrix, 0x10) = 0.0f;
        at<float>(pedMatrix, 0x14) = 1.0f;
        at<float>(pedMatrix, 0x30) = 0.0f;
        at<uint64>(ped, 0x584) = 0;
    }

    // SetPedSafePosition: weapon 49 raise then restore.
    {
        S = State{};
        char* pedMatrix = at<char*>(ped, 0x18);
        at<float>(pedMatrix, 0x38) = 2.0f;
        CEventKnockOffBike e = makeEvent(vehicle, 49);
        S.posOkSeq[0] = false; S.losSeq[0] = true;
        S.posOkSeq[1] = true; // ok after +0.5 -> restore
        CHECK(e.SetPedSafePosition(reinterpret_cast<CPed*>(ped)));
        CHECK(Near(at<float>(pedMatrix, 0x38), 2.0f));
        at<uint64>(ped, 0x584) = 0;
    }

    // SetPedSafePosition: raise path success.
    {
        S = State{};
        char* pedMatrix = at<char*>(ped, 0x18);
        at<float>(pedMatrix, 0x38) = 2.0f;
        CEventKnockOffBike e = makeEvent(vehicle, 50);
        S.posOkSeq[0] = true;  // initial ok -> raise path
        S.posOkSeq[1] = false; // after +0.6
        S.losSeq[0] = true;
        CHECK(e.SetPedSafePosition(reinterpret_cast<CPed*>(ped)));
        CHECK(Near(at<float>(pedMatrix, 0x38), 2.6f));
        at<uint64>(ped, 0x584) = 0;
    }

    // SetPedSafePosition: forced out, failure skips tail.
    {
        S = State{};
        char* pedMatrix = at<char*>(ped, 0x18);
        at<float>(pedMatrix, 0x38) = 2.0f;
        CEventKnockOffBike e = makeEvent(vehicle, 50, 0, dragging);
        e.m_nExitDoor = 8;
        S.posOkSeq[0] = true;
        S.posOkSeq[1] = true;
        S.posOkSeq[2] = true;
        S.positionOutResult = 0;
        at<void*>(ped, 0x6D8) = dragging;
        CHECK(!e.SetPedSafePosition(reinterpret_cast<CPed*>(ped)));
        CHECK(S.positionOutDoor == 8 && S.positionOutFlag == 1);
        CHECK(stub_ignore_entity == nullptr);
        CHECK(at<void*>(ped, 0x6D8) == dragging); // tail skipped
        CHECK(!(at<uint64>(ped, 0x584) & 0x8000000000000000ULL));
        // Same path, forced out succeeds; dragging null + alive
        // flips the out flag to false.
        S = State{};
        CEventKnockOffBike e2 = makeEvent(vehicle, 50);
        S.posOkSeq[0] = true;
        S.posOkSeq[1] = true;
        S.posOkSeq[2] = true;
        S.positionOutResult = 1;
        CHECK(e2.SetPedSafePosition(reinterpret_cast<CPed*>(ped)));
        CHECK(S.positionOutFlag == 0);
        CHECK(at<void*>(ped, 0x6D8) == nullptr);
        at<uint64>(ped, 0x584) = 0;
    }

    if (failures == 0)
        std::printf("test_event_knock_off_bike: all checks passed\n");
    return failures ? 1 : 0;
}
