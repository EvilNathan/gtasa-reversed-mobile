// Host tests for CCarAI. External symbols stubbed weak at their
// real mangled names (out-of-line, at the front); only CarAI.cpp
// is linked. Pure-logic paths exercised; device verification is
// still outstanding (reversed, not verified).
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Vehicles/CarAI.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
struct Vec3 { float x, y, z; };
static Vec3 g_playerCoors{0, 0, 0};
static Vec3 g_playerSpeed{0, 0, 0};
alignas(16) static char g_playerPed[0xA00];
alignas(16) static char g_wanted[0x40];
static void* g_wantedPtr = g_wanted;
static void* g_playerVehicle = nullptr;
static bool g_noPolice = false;
static bool g_abandon = false;
static uint8_t g_joinResult = 1;
static int g_joinRoadCalls = 0;
static int g_joinGotoCalls = 0;
static int g_setUpDriverCalls = 0;
static int g_setupPassengerCalls = 0;
static int g_lastPassengerSeat = -99;
static int g_setTaskCalls = 0;
static int g_lastSetTaskType = -99;
static int g_registerRefCalls = 0;
static int g_usesSiren = 0;
static int g_appearance = 1;
static int g_collided = 0;
static int g_weaponCalls = 0;
static int g_attachCalls = 0;
static void* g_findTaskResult = nullptr;
alignas(16) static char g_stubPed[0xA00];
alignas(16) static char g_stubIntel[0x200];
alignas(16) static char g_taskPool[0x10000];
static std::size_t g_taskPoolOff = 0;

#define WEAK __attribute__((weak))

extern "C" {
WEAK Vec3 stub_FindPlayerCoors(int) asm("_Z15FindPlayerCoorsi");
WEAK Vec3 stub_FindPlayerCoors(int) { return g_playerCoors; }
WEAK Vec3& stub_FindPlayerSpeed(int) asm("_Z15FindPlayerSpeedi");
WEAK Vec3& stub_FindPlayerSpeed(int) { return g_playerSpeed; }
WEAK void* stub_FindPlayerPed(int) asm("_Z13FindPlayerPedi");
WEAK void* stub_FindPlayerPed(int) { return g_playerPed; }
WEAK void* stub_FindPlayerVehicle(int, bool) asm("_Z17FindPlayerVehicleib");
WEAK void* stub_FindPlayerVehicle(int, bool) { return g_playerVehicle; }
WEAK void* stub_FindPlayerEntity(int) asm("_Z16FindPlayerEntityi");
WEAK void* stub_FindPlayerEntity(int) { return g_playerPed; }
WEAK void* stub_FindPlayerWanted(int) asm("_Z16FindPlayerWantedi");
WEAK void* stub_FindPlayerWanted(int) { return g_wanted; }
WEAK bool stub_NoPolice() asm("_ZN10CCullZones8NoPoliceEv");
WEAK bool stub_NoPolice() { return g_noPolice; }
WEAK bool stub_PoliceAbandonCars() asm("_ZN10CCullZones17PoliceAbandonCarsEv");
WEAK bool stub_PoliceAbandonCars() { return g_abandon; }
WEAK void stub_JoinRoad(void*) asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
WEAK void stub_JoinRoad(void*) { ++g_joinRoadCalls; }
WEAK uint8_t stub_JoinGoto(void*, const Vec3&, bool, bool)
    asm("_ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVehicleRK7CVectorbb");
WEAK uint8_t stub_JoinGoto(void*, const Vec3&, bool, bool) {
    ++g_joinGotoCalls;
    return g_joinResult;
}
WEAK void stub_SwitchPhysics(void*) asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle");
WEAK void stub_SwitchPhysics(void*) {}
WEAK float stub_FindMaxSteer(void*) asm("_ZN8CCarCtrl17FindMaxSteerAngleEP8CVehicle");
WEAK float stub_FindMaxSteer(void*) { return 0.5f; }
WEAK float stub_FindSpeedMult(int8_t) asm("_ZN8CCarCtrl37FindSpeedMultiplierWithSpeedFromNodesEa");
WEAK float stub_FindSpeedMult(int8_t) { return 1.0f; }
WEAK float stub_GetATan(float x, float y) asm("_ZN8CGeneral11GetATanOfXYEff");
WEAK float stub_GetATan(float x, float y) { return std::atan2(x, y); }
WEAK bool stub_ShouldStopBridge(void*) asm("_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle");
WEAK bool stub_ShouldStopBridge(void*) { return false; }
WEAK void* stub_SetUpDriver(void*, int, bool, bool) asm("_ZN8CVehicle11SetUpDriverEibb");
WEAK void* stub_SetUpDriver(void*, int, bool, bool) {
    ++g_setUpDriverCalls;
    return g_stubPed;
}
WEAK void* stub_SetupPassenger(void*, int seat, int, bool, bool)
    asm("_ZN8CVehicle14SetupPassengerEiibb");
WEAK void* stub_SetupPassenger(void*, int seat, int, bool, bool) {
    ++g_setupPassengerCalls;
    g_lastPassengerSeat = seat;
    return g_stubPed;
}
WEAK bool stub_UsesSiren(const void*) asm("_ZNK8CVehicle9UsesSirenEv");
WEAK bool stub_UsesSiren(const void*) { return g_usesSiren != 0; }
WEAK bool stub_IsUpsideDown(const void*) asm("_ZNK8CVehicle12IsUpsideDownEv");
WEAK bool stub_IsUpsideDown(const void*) { return false; }
WEAK int stub_GetAppearance(const void*) asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK int stub_GetAppearance(const void*) { return g_appearance; }
WEAK void stub_RegisterRef(void*, void**) asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stub_RegisterRef(void*, void**) { ++g_registerRefCalls; }
WEAK bool stub_GetCollided(void*, void*) asm("_ZN9CPhysical18GetHasCollidedWithEP7CEntity");
WEAK bool stub_GetCollided(void*, void*) { return g_collided != 0; }
WEAK void stub_GiveWeapon(void*, int, unsigned) asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
WEAK void stub_GiveWeapon(void*, int, unsigned) { ++g_weaponCalls; }
WEAK void stub_Attach(void*, void*, Vec3, unsigned short, float, int)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf11eWeaponType");
WEAK void stub_Attach(void*, void*, Vec3, unsigned short, float, int) {
    ++g_attachCalls;
}
WEAK void stub_SetWeapon(void*, int) asm("_ZN4CPed16SetCurrentWeaponEi");
WEAK void stub_SetWeapon(void*, int) {}
WEAK void* stub_FindTask(const void*, int) asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
WEAK void* stub_FindTask(const void*, int) { return g_findTaskResult; }
WEAK void stub_ClearTasks(void*, bool, bool) asm("_ZN16CPedIntelligence10ClearTasksEbb");
WEAK void stub_ClearTasks(void*, bool, bool) {}
WEAK void* stub_GetTaskSwim(const void*) asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
WEAK void* stub_GetTaskSwim(const void*) { return nullptr; }
WEAK void stub_SetTask(void*, void*, int type, bool) asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
WEAK void stub_SetTask(void*, void*, int type, bool) {
    ++g_setTaskCalls;
    g_lastSetTaskType = type;
}
WEAK void* stub_TaskNew(std::size_t size) asm("_ZN5CTasknwEm");
WEAK void* stub_TaskNew(std::size_t size) {
    void* p = g_taskPool + g_taskPoolOff;
    g_taskPoolOff += (size + 15) & ~std::size_t(15);
    std::memset(p, 0, size);
    return p;
}
WEAK void stub_TaskDelete(void*) asm("_ZN5CTaskdlEPv");
WEAK void stub_TaskDelete(void*) {}
WEAK void stub_Normalise(Vec3* v) asm("_ZN7CVector9NormaliseEv");
WEAK void stub_Normalise(Vec3* v) {
    float m = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (m > 0) { v->x /= m; v->y /= m; v->z /= m; }
}
WEAK void stub_TaskCtor(void*, ...) asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
WEAK void stub_TaskCtor(void*, ...) {}
WEAK void stub_CopInCar(void*, ...) asm("_ZN20CTaskComplexCopInCarC1EP8CVehicleP4CPedS3_b");
WEAK void stub_CopInCar(void*, ...) {}
WEAK void stub_Medic(void*, ...) asm("_ZN32CTaskComplexMedicTreatInjuredPedC1EP8CVehicleP4CPedb");
WEAK void stub_Medic(void*, ...) {}
WEAK void stub_FireTruck(void*, ...) asm("_ZN26CTaskComplexDriveFireTruckC1EP8CVehicleP4CPedb");
WEAK void stub_FireTruck(void*, ...) {}
WEAK void stub_CarDrive(void*, ...) asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
WEAK void stub_CarDrive(void*, ...) {}
WEAK void stub_KillBoat(void*, ...) asm("_ZN27CTaskComplexKillPedFromBoatC1EP4CPed");
WEAK void stub_KillBoat(void*, ...) {}
WEAK void stub_SetPedOut(void*, ...) asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
WEAK void stub_SetPedOut(void*, ...) {}
WEAK void stub_SetPedOutDtor(void*) asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
WEAK void stub_SetPedOutDtor(void*) {}
WEAK bool stub_ProcessPed(void*, void*) asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
WEAK bool stub_ProcessPed(void*, void*) { return false; }
WEAK void stub_Sequence(void*) asm("_ZN20CTaskComplexSequenceC1Ev");
WEAK void stub_Sequence(void*) {}
WEAK void stub_AddTask(void*, void*) asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
WEAK void stub_AddTask(void*, void*) {}
WEAK bool stub_Contains(void*, int) asm("_ZN20CTaskComplexSequence8ContainsEi");
WEAK bool stub_Contains(void*, int) { return false; }
WEAK void stub_EnterCar(void*, ...) asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
WEAK void stub_EnterCar(void*, ...) {}
WEAK void stub_DriveBy(void*, ...) asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
WEAK void stub_DriveBy(void*, ...) {}
WEAK void stub_EventCmd(void*, ...) asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
WEAK void stub_EventCmd(void*, ...) {}
WEAK void stub_EventCmdDtor(void*) asm("_ZN19CEventScriptCommandD1Ev");
WEAK void stub_EventCmdDtor(void*) {}
WEAK void stub_EventGroupAdd(void*, void*, bool) asm("_ZN11CEventGroup3AddER6CEventb");
WEAK void stub_EventGroupAdd(void*, void*, bool) {}
} // extern "C"

// Weak data stubs.
WEAK uint32_t stub_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
WEAK uint32_t stub_timerPrev asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE") = 99000;
WEAK float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
WEAK uint32_t stub_frame asm("_ZN6CTimer14m_FrameCounterE") = 0;
WEAK uint8_t stub_bUseCarAI[256] asm("_ZN17CVehicleRecording9bUseCarAIE");
WEAK void* stub_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE") = nullptr;
WEAK void* stub_pedPool asm("_ZN6CPools11ms_pPedPoolE") = nullptr;
WEAK void* stub_modelInfo[20000] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK uint8_t stub_gangArea asm("_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE") = 0;

// ---- vehicle buffer helpers ----
struct Vehicle {
    alignas(16) char buf[0x800];
    alignas(16) char matrix[0x40];
    alignas(16) char handling[0x100];
    Vehicle() { Reset(); }
    void Reset() {
        std::memset(buf, 0, sizeof(buf));
        std::memset(matrix, 0, sizeof(matrix));
        std::memset(handling, 0, sizeof(handling));
        *reinterpret_cast<void**>(buf + 0x18) = matrix;
        *reinterpret_cast<float*>(matrix + 0x28) = 1.0f; // up.z
        *reinterpret_cast<float*>(matrix + 0x14) = 1.0f; // up.y
        *reinterpret_cast<float*>(matrix + 0x00) = 1.0f; // right.x
        *reinterpret_cast<void**>(buf + 0x4A8) = handling;
        *reinterpret_cast<float*>(handling + 0x88) = 0.5f;
        buf[0x5A] = 0x18;              // status 3
        buf[0x560] = -1;               // RecordingNumber
        *reinterpret_cast<float*>(buf + 0x504) = 1.0f; // SpeedMultiplier
        *reinterpret_cast<uint32_t*>(buf + 0x4DC) = stub_timerMs;
        *reinterpret_cast<uint32_t*>(buf + 0x4E0) = stub_timerMs;
        *reinterpret_cast<uint32_t*>(buf + 0x60) = stub_timerMs;
    }
    CVehicle* Ptr() { return reinterpret_cast<CVehicle*>(buf); }
    void SetPos(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(matrix + 0x30);
        p[0] = x; p[1] = y; p[2] = z;
    }
    int8_t& Mission() { return *reinterpret_cast<int8_t*>(buf + 0x4EA); }
    int8_t& TempAction() { return *reinterpret_cast<int8_t*>(buf + 0x4EB); }
    uint8_t& Cruise() { return *reinterpret_cast<uint8_t*>(buf + 0x500); }
    uint64_t& Flags() { return *reinterpret_cast<uint64_t*>(buf + 0x568); }
};

static void SetWanted(int level, uint8_t byte1E = 0) {
    *reinterpret_cast<int*>(g_wanted + 0x2C) = level;
    g_wanted[0x1E] = static_cast<char>(byte1E);
}

int main() {
    std::memset(g_playerPed, 0, sizeof(g_playerPed));
    std::memset(g_stubPed, 0, sizeof(g_stubPed));
    *reinterpret_cast<void**>(g_playerPed + 0x540) = &g_wantedPtr;
    *reinterpret_cast<void**>(g_playerPed + 0x538) = g_stubIntel;
    *reinterpret_cast<void**>(g_stubPed + 0x538) = g_stubIntel;
    SetWanted(0);
    std::srand(12345);

    Vehicle v;
    // Switch distances
    v.buf[0x50D] = 30;
    CHECK(CCarAI::FindSwitchDistanceClose(v.Ptr()) == 30.0f);
    CHECK(CCarAI::FindSwitchDistanceFar(v.Ptr()) == 35.0f);
    v.Flags() |= 1; // law enforcer: flat 50 quirk
    CHECK(CCarAI::FindSwitchDistanceFar(v.Ptr()) == 50.0f);
    v.Flags() &= ~1ULL;

    // EntitiesGoHeadOn: e1 up +y at origin, e2 up -y at +y
    Vehicle a, b;
    a.SetPos(0, 0, 0);
    b.SetPos(0, 10, 0);
    *reinterpret_cast<float*>(b.matrix + 0x14) = -1.0f;
    CHECK(CCarAI::EntitiesGoHeadOn(
        reinterpret_cast<CEntity*>(a.buf), reinterpret_cast<CEntity*>(b.buf)));
    *reinterpret_cast<float*>(b.matrix + 0x14) = 1.0f;
    CHECK(!CCarAI::EntitiesGoHeadOn(
        reinterpret_cast<CEntity*>(a.buf), reinterpret_cast<CEntity*>(b.buf)));

    // Police speed table (maxVel 0.5)
    SetWanted(1); CHECK(CCarAI::FindPoliceCarSpeedForWantedLevel(v.Ptr()) == 25);
    SetWanted(2); CHECK(CCarAI::FindPoliceCarSpeedForWantedLevel(v.Ptr()) == 34);
    SetWanted(3); CHECK(CCarAI::FindPoliceCarSpeedForWantedLevel(v.Ptr()) == 27);
    SetWanted(6); CHECK(CCarAI::FindPoliceCarSpeedForWantedLevel(v.Ptr()) == 39);
    SetWanted(7); CHECK(CCarAI::FindPoliceCarSpeedForWantedLevel(v.Ptr()) == 0);
    SetWanted(0);
    int s0 = CCarAI::FindPoliceCarSpeedForWantedLevel(v.Ptr());
    CHECK(s0 >= 12 && s0 < 16);

    // Mission finders
    CHECK(CCarAI::FindPoliceBikeMissionForWantedLevel() == 43);
    SetWanted(3);
    g_playerVehicle = v.buf;
    CHECK(CCarAI::FindPoliceBoatMissionForWantedLevel() == 21);
    g_playerVehicle = nullptr;
    CHECK(CCarAI::FindPoliceBoatMissionForWantedLevel() == 64);
    SetWanted(1);
    CHECK(CCarAI::FindPoliceBoatMissionForWantedLevel() == 64);
    CHECK(CCarAI::FindPoliceCarMissionForWantedLevel() == 4);
    SetWanted(5);
    int m = CCarAI::FindPoliceCarMissionForWantedLevel();
    CHECK(m == 2 || m == 4);

    // MellowOutChaseSpeedBoat table + >6 untouched
    v.Cruise() = 99;
    SetWanted(4);
    CCarAI::MellowOutChaseSpeedBoat(v.Ptr());
    CHECK(v.Cruise() == 25);
    SetWanted(9);
    CCarAI::MellowOutChaseSpeedBoat(v.Ptr());
    CHECK(v.Cruise() == 25);

    // MellowOutChaseSpeed wanted 1, player on foot far
    SetWanted(1);
    g_playerCoors = {100, 0, 0};
    v.SetPos(0, 0, 0);
    CCarAI::MellowOutChaseSpeed(v.Ptr());
    CHECK(v.Cruise() == 25);
    g_playerCoors = {10, 0, 0}; // dist 10 <20, on foot -> 5
    CCarAI::MellowOutChaseSpeed(v.Ptr());
    CHECK(v.Cruise() == 5);

    // GetCarToGoToCoors family
    v.Reset();
    v.SetPos(0, 0, 0);
    Vec3 target{3, 4, 0};
    g_joinResult = 1;
    float d = CCarAI::GetCarToGoToCoors(
        v.Ptr(), reinterpret_cast<CVector*>(&target), 2, true);
    CHECK(d == 5.0f);
    CHECK(v.Mission() == 9);
    CHECK(v.Cruise() == 20);
    v.Mission() = 45; // no-op quirk
    d = CCarAI::GetCarToGoToCoors(v.Ptr(),
                                  reinterpret_cast<CVector*>(&target), 0, false);
    CHECK(d == 5.0f && v.Mission() == 45);
    v.Reset(); v.SetPos(0, 0, 0);
    d = CCarAI::GetCarToParkAtCoors(v.Ptr(),
                                    reinterpret_cast<CVector*>(&target));
    CHECK(d == 5.0f);
    CHECK(v.Cruise() == 10);
    CHECK((v.Flags() & 0x400000000ULL) != 0);

    // TellCarToFollowOtherCar
    v.Reset(); v.Cruise() = 3;
    Vehicle other;
    g_registerRefCalls = 0;
    CCarAI::TellCarToFollowOtherCar(v.Ptr(), other.Ptr(), 12.7f);
    CHECK(v.Mission() == 52);
    CHECK(v.Cruise() == 6);
    CHECK(g_registerRefCalls == 1);
    CHECK(v.buf[0x50E] == 12);

    // AddPoliceCarOccupants: unknown model sets flag only
    v.Reset();
    *reinterpret_cast<int16_t*>(v.buf + 0x32) = 999;
    g_setUpDriverCalls = 0;
    CCarAI::AddPoliceCarOccupants(v.Ptr(), false);
    CHECK(g_setUpDriverCalls == 0);
    CHECK((v.Flags() & 0x400000ULL) != 0);
    CCarAI::AddPoliceCarOccupants(v.Ptr(), false); // early return
    // Boat model wanted>=2: driver twice quirk
    v.Reset();
    *reinterpret_cast<int16_t*>(v.buf + 0x32) = 430;
    SetWanted(3);
    g_setUpDriverCalls = 0;
    g_attachCalls = 0;
    CCarAI::AddPoliceCarOccupants(v.Ptr(), false);
    CHECK(g_setUpDriverCalls == 2);
    CHECK(g_attachCalls == 1);

    // Ambulance/firetruck seats
    v.Reset();
    g_lastPassengerSeat = -99;
    CCarAI::AddAmbulanceOccupants(v.Ptr());
    CHECK(g_lastPassengerSeat == 1);
    CCarAI::AddFiretruckOccupants(v.Ptr());
    CHECK(g_lastPassengerSeat == 0);

    // TellOccupantsToLeaveCar with existing cop task
    v.Reset();
    *reinterpret_cast<void**>(v.buf + 0x5A0) = g_stubPed;
    alignas(16) static char fakeTask[0x80];
    std::memset(fakeTask, 0, sizeof(fakeTask));
    g_findTaskResult = fakeTask;
    CCarAI::TellOccupantsToLeaveCar(v.Ptr());
    CHECK((fakeTask[0x48] & 2) != 0);
    g_findTaskResult = nullptr;
    g_setTaskCalls = 0;
    CCarAI::TellOccupantsToLeaveCar(v.Ptr());
    CHECK(g_setTaskCalls == 1 && g_lastSetTaskType == 3);

    // BackToCruising
    v.Reset();
    v.Flags() |= 1 | 0x800000000000ULL;
    v.Mission() = 3;
    SetWanted(0);
    g_noPolice = false;
    CCarAI::BackToCruisingIfNoWantedLevel(v.Ptr());
    CHECK(v.Mission() == 1);
    CHECK((v.Flags() & 0x800000000000ULL) == 0);

    // UpdateCarAI: recording off returns immediately
    v.Reset();
    v.buf[0x560] = 0;
    stub_bUseCarAI[0] = 0;
    v.Mission() = 8;
    CCarAI::UpdateCarAI(v.Ptr());
    CHECK(v.Mission() == 8);
    // vehicleType 3 returns
    v.Reset();
    *reinterpret_cast<int*>(v.buf + 0x738) = 3;
    v.Mission() = 8;
    CCarAI::UpdateCarAI(v.Ptr());
    CHECK(v.Mission() == 8);
    // mission 8 near target -> 9
    v.Reset();
    v.Mission() = 8;
    v.buf[0x50D] = 30;
    v.SetPos(0, 0, 0);
    float* tc = reinterpret_cast<float*>(v.buf + 0x51C);
    tc[0] = 1; tc[1] = 0; tc[2] = 0;
    SetWanted(0);
    g_playerVehicle = nullptr;
    CCarAI::UpdateCarAI(v.Ptr());
    CHECK(v.Mission() == 9);
    // mission 65 near player -> wraps to 29
    v.Reset();
    v.Mission() = 65;
    v.buf[0x50D] = 30;
    v.SetPos(0, 0, 0);
    g_playerCoors = {1, 0, 0};
    CCarAI::UpdateCarAI(v.Ptr());
    CHECK(v.Mission() == 29);
    // default police path far from player
    v.Reset();
    v.Flags() |= 1;
    v.Mission() = 1;
    v.SetPos(0, 0, 0);
    g_playerCoors = {100, 0, 0};
    SetWanted(2);
    g_noPolice = false;
    g_appearance = 1;
    CCarAI::UpdateCarAI(v.Ptr());
    CHECK(v.Mission() == 2 || v.Mission() == 4);
    CHECK(v.Cruise() == 34);

    // MakeWayForCarWithSiren: one oncoming car ahead swerves
    {
        alignas(16) static char poolObj[0xC68 * 2];
        alignas(16) static char poolFlags[16];
        alignas(16) static char pool[0x20];
        std::memset(poolObj, 0, sizeof(poolObj));
        std::memset(poolFlags, 0, sizeof(poolFlags));
        std::memset(pool, 0, sizeof(pool));
        *reinterpret_cast<void**>(pool + 0x0) = poolObj;
        *reinterpret_cast<void**>(pool + 0x8) = poolFlags;
        *reinterpret_cast<int*>(pool + 0x10) = 1;
        stub_vehiclePool = pool;
        Vehicle siren, oncoming;
        siren.SetPos(0, 0, 0);
        float* sp = reinterpret_cast<float*>(siren.buf + 0x68);
        sp[0] = 0; sp[1] = 1; sp[2] = 0; // moving +y
        // oncoming occupies pool slot 0 (copy fields manually)
        char* o = poolObj;
        alignas(16) static char oMatrix[0x40];
        std::memset(oMatrix, 0, sizeof(oMatrix));
        *reinterpret_cast<void**>(o + 0x18) = oMatrix;
        float* op = reinterpret_cast<float*>(oMatrix + 0x30);
        op[0] = 1; op[1] = 20; op[2] = 0; // ahead, slightly right
        *reinterpret_cast<float*>(oMatrix + 0x14) = -1.0f; // up -y
        o[0x5A] = 0x10;
        o[0x610] = 1;
        *reinterpret_cast<int16_t*>(o + 0x32) = 400;
        alignas(16) static char modelInfo[0x100];
        std::memset(modelInfo, 0, sizeof(modelInfo));
        stub_modelInfo[400] = modelInfo;
        float* os = reinterpret_cast<float*>(o + 0x68);
        os[0] = 0; os[1] = -1; os[2] = 0;
        CCarAI::MakeWayForCarWithSiren(siren.Ptr());
        int8_t temp = *reinterpret_cast<int8_t*>(o + 0x4EB);
        CHECK(temp == 1 || temp == 21); // swerve transform quirk
        stub_vehiclePool = nullptr;
    }

    if (failures == 0)
        std::printf("test_car_ai: all checks passed\n");
    return failures ? 1 : 0;
}
