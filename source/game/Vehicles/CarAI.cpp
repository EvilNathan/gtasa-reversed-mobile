// CCarAI — see CarAI.h. Bodies from the arm64 disassembly +
// DWARF line info (carai.cpp line numbers cited as L<n>) of the
// locked target build, 0x3A6BC4..0x3AA9F0. Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks kept as-is (TERAMATI): FindSwitchDistanceFar returns a
// flat 50 for law enforcers; EntitiesGoHeadOn thresholds are
// asymmetric (-0.8 then +0.8); BackToCruisingIfNoWantedLevel
// writes DrivingMode=0/Mission=1 as one halfword and only
// clears Mission (not DrivingMode) under NoPolice;
// TellOccupantsToLeaveCar calls rand() and discards it after
// giving a passenger (not the driver) a leave-car task;
// AddPoliceCarOccupants sets bOccupantsHaveBeenGenerated even
// for models it then ignores, and the boat model (430) gets
// SetUpDriver called twice when wanted >= 2; GetCarToGoToCoors
// does nothing at all for missions 45/46/49/50 and does not
// refresh TargetCoors when already heading near the target;
// GetCarToParkAtCoors discards the first distance and
// recomputes it; MakeWayForCarWithSiren's swerve TempAction
// transform maps 20->21 but 21->1; UpdateCarAI mission 65..68
// adds 220 to Mission (byte wrap to 29..32), mission 15 with a
// null target entity sets Mission=13 (leftover switch value),
// and several police paths re-call FindPlayerVehicle/
// FindPlayerCoors repeatedly instead of caching (call counts
// preserved where the disassembly shows them).
//
// External classes are declared minimally below with their
// original mangled names; fields are reached by raw offset
// (DWARF layouts from Vehicle.h/Entity.h, offsets noted) until
// dedupe with the real headers. Field names marked INFERENSI
// are from gta-reversed PC naming; offsets are TERAMATI.

#include "CarAI.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

template <typename T>
static T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T>
static const T& At(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(p) + off);
}

class CVector {
public:
    float x, y, z;
    CVector() = default;
    CVector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    void Normalise(); // external, _ZN7CVector9NormaliseEv
};
VALIDATE_SIZE(CVector, 0xC);
VALIDATE_OFFSET(CVector, z, 0x8);

class CEntity {
public:
    uint8 m_pad[0x60];
    void RegisterReference(CEntity** ppRef);
};
VALIDATE_SIZE(CEntity, 0x60);
class CPhysical : public CEntity {
public:
    uint8 m_pad2[0x198 - 0x60];
    bool GetHasCollidedWith(CEntity* pEntity);
};
VALIDATE_SIZE(CPhysical, 0x198);

class CPed;
class CVehicle : public CPhysical {
public:
    uint8 m_pad3[0x758 - 0x198];
    CPed* SetUpDriver(int32 rating, bool a, bool b);
    CPed* SetupPassenger(int32 seat, int32 rating, bool a, bool b);
    bool UsesSiren() const;
    bool IsUpsideDown() const;
    int32 GetVehicleAppearance() const;
};
VALIDATE_SIZE(CVehicle, 0x758);

class CTask {
public:
    static void* operator new(std::size_t size); // _ZN5CTasknwEm
    static void operator delete(void* p);        // _ZN5CTaskdlEPv
    // Sized form aliased to the same symbol (only the
    // unsized delete exists in the binary, TERAMATI).
    static void operator delete(void* p, std::size_t size)
        asm("_ZN5CTaskdlEPv");
};
class CTaskManager {
public:
    void SetTask(CTask* pTask, int32 taskType, bool a);
};
class CPedIntelligence {
public:
    CTask* FindTaskByType(int32 taskType) const;
    void ClearTasks(bool a, bool b);
    void* GetTaskSwim() const;
};
enum eWeaponType : int32;
class CPed : public CPhysical {
public:
    uint8 m_pad4[0x988 - 0x198];
    void GiveDelayedWeapon(eWeaponType weaponType, uint32 ammo);
    void AttachPedToEntity(CEntity* pEntity, CVector offset, uint16 a,
                           float heading, eWeaponType weaponType);
    void SetCurrentWeapon(int32 weaponType);
};
VALIDATE_SIZE(CPed, 0x988);
class CPlayerPed : public CPed {};
class CWanted {
public:
    uint8 m_pad[0x30];
};
VALIDATE_SIZE(CWanted, 0x30);

CVector FindPlayerCoors(int32 player);
CVector& FindPlayerSpeed(int32 player); // return-by-ref INFERENSI
CPlayerPed* FindPlayerPed(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool a);
CEntity* FindPlayerEntity(int32 player);
CWanted* FindPlayerWanted(int32 player);

class CCullZones {
public:
    static bool NoPolice();
    static bool PoliceAbandonCars();
};
class CCarCtrl {
public:
    static void JoinCarWithRoadSystem(CVehicle* pVehicle);
    static uint8 JoinCarWithRoadSystemGotoCoors(CVehicle* pVehicle,
                                                const CVector& coors,
                                                bool a, bool b);
    static void SwitchVehicleToRealPhysics(CVehicle* pVehicle);
    static float FindMaxSteerAngle(CVehicle* pVehicle);
    static float FindSpeedMultiplierWithSpeedFromNodes(int8 speed);
};
class CGeneral {
public:
    static float GetATanOfXY(float x, float y);
};
class CTrafficLights {
public:
    static bool ShouldCarStopForBridge(CVehicle* pVehicle);
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
    static uint32 m_snPreviousTimeInMilliseconds;
    static float ms_fTimeStep;
    static uint32 m_FrameCounter;
};
class CVehicleRecording {
public:
    static uint8 bUseCarAI[]; // bool8 in DWARF, byte array here
};
class CPools {
public:
    static void* ms_pVehiclePool;
    static void* ms_pPedPool;
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];
};
class CPopCycle {
public:
    static uint8 m_bCurrentZoneIsGangArea;
};

// Task/event classes constructed by this TU (sizes TERAMATI
// from the CTask::operator new arguments / stack layout).
class CTaskComplexLeaveCar : public CTask {
public:
    CTaskComplexLeaveCar(CVehicle* pVehicle, int32 a, int32 b, bool c, bool d);
};
class CTaskComplexCopInCar : public CTask {
public:
    CTaskComplexCopInCar(CVehicle* pVehicle, CPed* pPed, CPed* pTarget, bool a);
};
class CTaskComplexMedicTreatInjuredPed : public CTask {
public:
    CTaskComplexMedicTreatInjuredPed(CVehicle* pVehicle, CPed* pPed, bool a);
};
class CTaskComplexDriveFireTruck : public CTask {
public:
    CTaskComplexDriveFireTruck(CVehicle* pVehicle, CPed* pPed, bool a);
};
class CTaskUtilityLineUpPedWithCar;
class CTaskSimpleCarDrive : public CTask {
public:
    CTaskSimpleCarDrive(CVehicle* pVehicle,
                        CTaskUtilityLineUpPedWithCar* pLineUp, bool a);
};
class CTaskComplexKillPedFromBoat : public CTask {
public:
    explicit CTaskComplexKillPedFromBoat(CPed* pPed);
};
class CTaskSimpleCarSetPedOut : public CTask {
public:
    uint8 m_pad[0x28]; // stack object, size INFERENSI
    CTaskSimpleCarSetPedOut(CVehicle* pVehicle, int32 a, bool b);
    ~CTaskSimpleCarSetPedOut();
    bool ProcessPed(CPed* pPed); // return INFERENSI, ignored
};
class CTaskComplexSequence : public CTask {
public:
    CTaskComplexSequence();
    void AddTask(CTask* pTask);
    bool Contains(int32 taskType);
};
class CTaskComplexEnterCarAsDriver : public CTask {
public:
    explicit CTaskComplexEnterCarAsDriver(CVehicle* pVehicle);
};
class CTaskSimpleGangDriveBy : public CTask {
public:
    CTaskSimpleGangDriveBy(CEntity* pTarget, const CVector* pCoors,
                           float a, int8 b, int8 c, bool d);
};
class CEvent {
public:
    uint8 m_pad[0x18]; // stack object, size INFERENSI
};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 a, CTask* pTask, bool b);
    ~CEventScriptCommand();
};
class CEventGroup {
public:
    void Add(CEvent& event, bool a);
};

// ---- raw-offset field access (DWARF layouts) ----
// CPlaceable/CEntity: pos 0x08, heading 0x14, matrix 0x18,
// RandomSeed 0x30, model 0x32, info/status byte 0x5A.
// CPhysical: last collision time 0x60, move speed 0x68.
// CVehicle: pHandling 0x4A8, AutoPilot 0x4C0 (LastTimeMoving
// +0x20, LastTimeNotStuck +0x1C, DrivingMode +0x29, Mission
// +0x2A, TempAction +0x2B, TempActionFinish +0x2C,
// LastTimeWeStartedTempActReverse +0x30, WhatToTryForReverse
// +0x34, CruiseSpeed +0x40, SpeedFromNodes +0x41,
// SpeedMultiplier +0x44, AISwitchToStraightLineDistance +0x4D,
// FollowCarDistance +0x4E, TargetCoors +0x5C, pTargetEntity
// +0x90, RecordingNumber +0xA0), vehicle flags 0x568,
// pDriver 0x5A0, pPassengers 0x5A8, m_nMaxPassengers 0x5EC,
// m_fSteerAngle 0x600, VehicleCreatedBy 0x610,
// GetOutOfCarTimer 0x664, m_cHorn 0x6A4, m_vehicleType 0x738.
static const CVector& Pos(const CEntity* e) {
    const void* m = At<void*>(e, 0x18);
    return m ? At<CVector>(m, 0x30) : At<CVector>(e, 0x8);
}
static CVector Up(const CEntity* e) { // matrix up / heading
    const void* m = At<void*>(e, 0x18);
    if (m) return At<CVector>(m, 0x10);
    const float h = At<float>(e, 0x14);
    return CVector(-std::sin(h), std::cos(h), 0.0f);
}
static CVector Right(const CEntity* e) {
    const void* m = At<void*>(e, 0x18);
    if (m) return At<CVector>(m, 0x0);
    const float h = At<float>(e, 0x14);
    return CVector(std::cos(h), std::sin(h), 0.0f);
}
static float Dist2D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
static float Mag(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}
// The original recomputes FindPlayerCoors four times per
// distance (x twice, y twice); preserved.
static float DistToPlayer2D(const CVehicle* v) {
    const float dx1 = FindPlayerCoors(-1).x - Pos(v).x;
    const float dx2 = FindPlayerCoors(-1).x - Pos(v).x;
    const float dy1 = FindPlayerCoors(-1).y - Pos(v).y;
    const float dy2 = FindPlayerCoors(-1).y - Pos(v).y;
    return std::sqrt(dx1 * dx2 + dy1 * dy2);
}
static int8& Mission(CVehicle* v) { return At<int8>(v, 0x4EA); }
static uint8 MissionU(const CVehicle* v) { return At<uint8>(v, 0x4EA); }
static int8& DrivingMode(CVehicle* v) { return At<int8>(v, 0x4E9); }
static int8& TempAction(CVehicle* v) { return At<int8>(v, 0x4EB); }
static uint8& CruiseSpeed(CVehicle* v) { return At<uint8>(v, 0x500); }
static uint64& VehicleFlags(CVehicle* v) { return At<uint64>(v, 0x568); }
static bool IsLawEnforcer(const CVehicle* v) {
    return At<uint8>(v, 0x568) & 1;
}
static void SetStatus(CVehicle* v, uint8 status) {
    uint8& b = At<uint8>(v, 0x5A);
    if ((b & 0xF8) != static_cast<uint8>(status << 3))
        b = static_cast<uint8>((b & 7) | (status << 3));
}
static int32 WantedLevelViaPed() {
    CPed* ped = FindPlayerPed(-1);
    CWanted* wanted = At<CWanted*>(At<void*>(ped, 0x540), 0);
    return At<int32>(wanted, 0x2C);
}
static float RandomFloatInRange(float lo, float hi) { // general.h:136
    return lo + static_cast<float>(std::rand()) * 4.656612873077393e-10f *
                    (hi - lo);
}
static void SetTask(CPed* ped, CTask* task, int32 type, bool a) {
    CPedIntelligence* intel = At<CPedIntelligence*>(ped, 0x538);
    reinterpret_cast<CTaskManager*>(reinterpret_cast<char*>(intel) + 8)
        ->SetTask(task, type, a);
}

// L52
float CCarAI::FindSwitchDistanceClose(CVehicle* pVehicle) {
    return static_cast<float>(At<uint8>(pVehicle, 0x50D));
}

// L62
float CCarAI::FindSwitchDistanceFar(CVehicle* pVehicle) {
    if (IsLawEnforcer(pVehicle))
        return 50.0f;
    return FindSwitchDistanceClose(pVehicle) + 5.0f;
}

// L76
bool CCarAI::EntitiesGoHeadOn(CEntity* pEntity1, CEntity* pEntity2) {
    CVector delta = Pos(pEntity1);
    const CVector& p2 = Pos(pEntity2);
    delta.x -= p2.x;
    delta.y -= p2.y;
    delta.z -= p2.z;
    delta.Normalise();
    const CVector up1 = Up(pEntity1);
    if (up1.x * delta.x + up1.y * delta.y + up1.z * delta.z > -0.8f)
        return false;
    const CVector up2 = Up(pEntity2);
    return up2.x * delta.x + up2.y * delta.y + up2.z * delta.z >= 0.8f;
}

// L92. The wanted checks are re-evaluated per clause in the
// original (short-circuit order preserved).
void CCarAI::BackToCruisingIfNoWantedLevel(CVehicle* pVehicle) {
    if (!IsLawEnforcer(pVehicle))
        return;
    const bool back = (At<uint8>(FindPlayerWanted(-1), 0x1E) & 4) ||
        (IsLawEnforcer(pVehicle) &&
         (WantedLevelViaPed() == 0 ||
          (At<uint8>(FindPlayerWanted(-1), 0x1E) & 7) != 0 ||
          CCullZones::NoPolice()));
    if (!back)
        return;
    CCarCtrl::JoinCarWithRoadSystem(pVehicle);
    At<uint16>(pVehicle, 0x4E9) = 0x100; // DrivingMode=0, Mission=1
    VehicleFlags(pVehicle) &= ~0x800000000000ULL; // siren bit47
    if (CCullZones::NoPolice())
        Mission(pVehicle) = 0;
}

// L1994. pHandling+0x88 is the transmission max velocity
// (INFERENSI name, offset TERAMATI).
int32 CCarAI::FindPoliceCarSpeedForWantedLevel(CVehicle* pVehicle) {
    const int32 wanted = At<int32>(FindPlayerWanted(-1), 0x2C);
    const float maxVel = (wanted >= 3 && wanted <= 6)
        ? At<float>(At<void*>(pVehicle, 0x4A8), 0x88) : 0.0f;
    switch (wanted) {
    case 0: return static_cast<int32>(RandomFloatInRange(12.0f, 16.0f));
    case 1: return 25;
    case 2: return 34;
    case 3: return static_cast<int32>(maxVel * 60.0f * 0.9f);
    case 4: return static_cast<int32>(maxVel * 60.0f * 1.2f);
    case 5: return static_cast<int32>(maxVel * 60.0f * 1.25f);
    case 6: return static_cast<int32>(maxVel * 60.0f * 1.3f);
    default: return 0;
    }
}

// L1733. Task type 1106; setting byte+0x48 bit1 on it is
// CTaskComplexCopInCar's leave flag (TaskPolice.h:225,
// INFERENSI name).
static void TellPedToLeaveCar(CVehicle* pVehicle, CPed* pPed,
                              bool discardRand) {
    CPedIntelligence* intel = At<CPedIntelligence*>(pPed, 0x538);
    if (CTask* task = intel->FindTaskByType(1106)) {
        At<uint8>(task, 0x48) |= 2;
        return;
    }
    CTask* task = new CTaskComplexLeaveCar(pVehicle, 0, 0, true, false);
    SetTask(pPed, task, 3, false);
    if (discardRand)
        (void)std::rand(); // general.h:49, result discarded
}
void CCarAI::TellOccupantsToLeaveCar(CVehicle* pVehicle) {
    if (CPed* driver = At<CPed*>(pVehicle, 0x5A0))
        TellPedToLeaveCar(pVehicle, driver, false);
    for (int32 i = 0; i < At<uint8>(pVehicle, 0x5EC); ++i) {
        if (CPed* passenger = At<CPed*>(pVehicle, 0x5A8 + i * 8))
            TellPedToLeaveCar(pVehicle, passenger, true);
    }
}

// L2031
void CCarAI::MellowOutChaseSpeed(CVehicle* pVehicle) {
    const int32 wanted = At<int32>(FindPlayerWanted(-1), 0x2C);
    if (wanted == 1 || wanted == 2) {
        const float dist = Dist2D(Pos(pVehicle), FindPlayerCoors(-1));
        const bool playerInVehicle = FindPlayerVehicle(-1, false) != nullptr;
        uint8 speed;
        if (wanted == 1) {
            if (playerInVehicle)
                speed = dist < 10.0f ? 15 : (dist < 20.0f ? 22 : 25);
            else
                speed = dist < 20.0f ? 5 : (dist < 40.0f ? 13 : 25);
        } else {
            if (playerInVehicle)
                speed = dist < 10.0f ? 27 : (dist < 20.0f ? 30 : 34);
            else
                speed = dist < 20.0f ? 5 : (dist < 40.0f ? 18 : 34);
        }
        CruiseSpeed(pVehicle) = speed;
    }
    if (!FindPlayerVehicle(-1, false) &&
        Mag(At<CVector>(FindPlayerPed(-1), 0x68)) < 0.07f &&
        Dist2D(FindPlayerCoors(-1), Pos(pVehicle)) < 30.0f &&
        CruiseSpeed(pVehicle) > 10)
        CruiseSpeed(pVehicle) = 10;
}

// L2123. Wanted > 6 (or negative) leaves CruiseSpeed alone.
void CCarAI::MellowOutChaseSpeedBoat(CVehicle* pVehicle) {
    static const uint8 speeds[7] = {8, 10, 15, 20, 25, 30, 40};
    const uint32 wanted =
        static_cast<uint32>(At<int32>(FindPlayerWanted(-1), 0x2C));
    if (wanted <= 6)
        CruiseSpeed(pVehicle) = speeds[wanted];
}

// L1952
int8 CCarAI::FindPoliceBoatMissionForWantedLevel() {
    const int32 wanted = At<int32>(FindPlayerWanted(-1), 0x2C);
    const bool playerInVehicle = FindPlayerVehicle(-1, false) != nullptr;
    if (static_cast<uint32>(wanted - 2) < 5)
        return static_cast<int8>(playerInVehicle ? 21 : 64);
    return static_cast<int8>(playerInVehicle ? 4 : 64);
}

// L1942
int8 CCarAI::FindPoliceBikeMissionForWantedLevel() {
    return 43;
}

// L1888
int8 CCarAI::FindPoliceCarMissionForWantedLevel() {
    const int32 wanted = At<int32>(FindPlayerWanted(-1), 0x2C);
    if (static_cast<uint32>(wanted - 4) < 3)
        return static_cast<int8>((std::rand() & 3) == 0 ? 4 : 2);
    if (wanted == 3)
        return static_cast<int8>((std::rand() & 2) < 2 ? 4 : 2);
    if (wanted == 2)
        return static_cast<int8>((3 & ~std::rand()) == 0 ? 2 : 4);
    return 4;
}

// L1429 (Timer.h inline in the original TU)
void CCarAI::CarHasReasonToStop(CVehicle* pVehicle) {
    At<uint32>(pVehicle, 0x4DC) = CTimer::m_snTimeInMilliseconds;
}

static float DistToCoors2D(CVehicle* v, const CVector* coors) {
    return Dist2D(Pos(v), *coors);
}
static void SetUpGoToCoors(CVehicle* v, int32 drivingMode, bool setSpeed) {
    DrivingMode(v) = static_cast<int8>(drivingMode);
    TempAction(v) = 0;
    if (setSpeed)
        CruiseSpeed(v) = 20;
    At<uint32>(v, 0x4DC) = CTimer::m_snTimeInMilliseconds;
    SetStatus(v, 3);
}
static bool NearTargetCoors(CVehicle* v, const CVector* coors, float tol) {
    const CVector& target = At<CVector>(v, 0x51C);
    return std::fabs(coors->x - target.x) <= tol &&
           std::fabs(coors->y - target.y) <= tol;
}

// L1444
float CCarAI::GetCarToGoToCoors(CVehicle* pVehicle, CVector* pCoors,
                                int32 drivingMode, bool setSpeed) {
    const int8 mission = Mission(pVehicle);
    if (mission == 45 || mission == 46 || mission == 49 || mission == 50)
        return DistToCoors2D(pVehicle, pCoors);
    if ((MissionU(pVehicle) & ~1u) == 8 &&
        NearTargetCoors(pVehicle, pCoors, 5.0f))
        return DistToCoors2D(pVehicle, pCoors);
    SetUpGoToCoors(pVehicle, drivingMode, setSpeed);
    const uint8 joined = CCarCtrl::JoinCarWithRoadSystemGotoCoors(
        pVehicle, *pCoors, false, false);
    Mission(pVehicle) = static_cast<int8>(joined ? 9 : 8);
    return DistToCoors2D(pVehicle, pCoors);
}

// L1501
float CCarAI::GetCarToGoToCoorsStraightLine(CVehicle* pVehicle,
                                            CVector* pCoors,
                                            int32 drivingMode,
                                            bool setSpeed) {
    if (MissionU(pVehicle) == 9) {
        if (!NearTargetCoors(pVehicle, pCoors, 2.0f))
            At<CVector>(pVehicle, 0x51C) = *pCoors;
    } else {
        SetUpGoToCoors(pVehicle, drivingMode, setSpeed);
        At<CVector>(pVehicle, 0x51C) = *pCoors;
        Mission(pVehicle) = 9;
    }
    return DistToCoors2D(pVehicle, pCoors);
}

// L1533
float CCarAI::GetCarToGoToCoorsAccurate(CVehicle* pVehicle, CVector* pCoors,
                                        int32 drivingMode, bool setSpeed) {
    if ((MissionU(pVehicle) & ~1u) == 12) {
        if (!NearTargetCoors(pVehicle, pCoors, 2.0f))
            At<CVector>(pVehicle, 0x51C) = *pCoors;
    } else {
        SetUpGoToCoors(pVehicle, drivingMode, setSpeed);
        const uint8 joined = CCarCtrl::JoinCarWithRoadSystemGotoCoors(
            pVehicle, *pCoors, false, false);
        Mission(pVehicle) = static_cast<int8>(joined ? 13 : 12);
    }
    return DistToCoors2D(pVehicle, pCoors);
}

// L1572. Join result ignored; Mission set before the call.
float CCarAI::GetCarToGoToCoorsRacing(CVehicle* pVehicle, CVector* pCoors,
                                      int32 drivingMode, bool setSpeed) {
    const uint8 mission = MissionU(pVehicle);
    if (mission == 33 || mission == 9) {
        if (!NearTargetCoors(pVehicle, pCoors, 2.0f))
            At<CVector>(pVehicle, 0x51C) = *pCoors;
    } else {
        SetUpGoToCoors(pVehicle, drivingMode, setSpeed);
        At<CVector>(pVehicle, 0x51C) = *pCoors;
        Mission(pVehicle) = 33;
        (void)CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, *pCoors,
                                                       false, false);
    }
    return DistToCoors2D(pVehicle, pCoors);
}

// L1605
float CCarAI::GetCarToParkAtCoors(CVehicle* pVehicle, CVector* pCoors) {
    (void)GetCarToGoToCoors(pVehicle, pCoors, 0, true);
    VehicleFlags(pVehicle) |= 0x400000000ULL; // bParking, byte4 bit2
    CruiseSpeed(pVehicle) = 10;
    return DistToCoors2D(pVehicle, pCoors);
}

// L1615. Model ids TERAMATI (427/430/432/433/490/523/
// 596..599); which vehicle each is is INFERENSI.
void CCarAI::AddPoliceCarOccupants(CVehicle* pVehicle,
                                   bool alwaysCreatePassengers) {
    if (VehicleFlags(pVehicle) & 0x400000ULL) // occupants generated
        return;
    VehicleFlags(pVehicle) |= 0x400000ULL;
    const int16 model = At<int16>(pVehicle, 0x32);
    if (model == 427 || model == 490) {
        pVehicle->SetUpDriver(-1, false, false);
        pVehicle->SetupPassenger(0, -1, false, false);
        pVehicle->SetupPassenger(1, -1, false, false);
        pVehicle->SetupPassenger(2, -1, false, false);
    } else if (model == 430) { // police boat (INFERENSI)
        if (WantedLevelViaPed() >= 2) {
            CPed* driver = pVehicle->SetUpDriver(-1, false, false);
            CTaskSimpleCarSetPedOut setPedOut(pVehicle, 10, true);
            setPedOut.ProcessPed(driver);
            driver->AttachPedToEntity(
                pVehicle, CVector(0.0f, 3.0f, 2.0f), 0,
                6.2831854820251465f, static_cast<eWeaponType>(22));
            At<uint64>(driver, 0x584) |= 0x200000ULL;
            CTask* task = new CTaskComplexKillPedFromBoat(FindPlayerPed(-1));
            SetTask(driver, task, 3, false);
        }
        pVehicle->SetUpDriver(-1, false, false); // again, quirk
    } else if (model == 432 || model == 523) {
        pVehicle->SetUpDriver(-1, false, false);
    } else if (model == 433 || (model >= 596 && model <= 599)) {
        CPed* driver = pVehicle->SetUpDriver(-1, false, false);
        if (WantedLevelViaPed() >= 2) {
            CPed* passenger = pVehicle->SetupPassenger(0, -1, false, false);
            if (WantedLevelViaPed() >= 3) {
                if (RandomFloatInRange(0.0f, 1.0f) < 0.25f)
                    driver->GiveDelayedWeapon(static_cast<eWeaponType>(25), 1000);
                if (RandomFloatInRange(0.0f, 1.0f) < 0.25f)
                    passenger->GiveDelayedWeapon(static_cast<eWeaponType>(25), 1000);
            }
            At<CPedIntelligence*>(driver, 0x538)->ClearTasks(true, true);
            SetTask(driver,
                    new CTaskComplexCopInCar(pVehicle, passenger,
                                             FindPlayerPed(-1), true),
                    3, true);
            At<CPedIntelligence*>(passenger, 0x538)->ClearTasks(true, true);
            SetTask(passenger,
                    new CTaskComplexCopInCar(pVehicle, driver,
                                             FindPlayerPed(-1), false),
                    3, true);
        } else if (alwaysCreatePassengers ||
                   static_cast<int32>((std::rand() & 0xFFFF) *
                                      1.52587890625e-05f * 100.0f) <= 49) {
            pVehicle->SetupPassenger(0, -1, false, false);
        }
    }
    // Other models: flag set above, nobody created.
}

static void AddEmergencyOccupants(CVehicle* pVehicle, int32 passengerSeat,
                                  bool medic) {
    CPed* driver = pVehicle->SetUpDriver(-1, false, false);
    CPed* passenger = pVehicle->SetupPassenger(passengerSeat, -1, false, false);
    SetTask(driver, new CTaskSimpleCarDrive(pVehicle, nullptr, false), 4, false);
    if (medic)
        SetTask(driver,
                new CTaskComplexMedicTreatInjuredPed(pVehicle, passenger, true),
                3, false);
    else
        SetTask(driver,
                new CTaskComplexDriveFireTruck(pVehicle, passenger, true),
                3, false);
    SetTask(passenger, new CTaskSimpleCarDrive(pVehicle, nullptr, false),
            4, false);
    if (medic)
        SetTask(passenger,
                new CTaskComplexMedicTreatInjuredPed(pVehicle, driver, false),
                3, false);
    else
        SetTask(passenger,
                new CTaskComplexDriveFireTruck(pVehicle, driver, false),
                3, false);
}

// L1712 (passenger seat 1) / L1722 (passenger seat 0)
void CCarAI::AddAmbulanceOccupants(CVehicle* pVehicle) {
    AddEmergencyOccupants(pVehicle, 1, true);
}
void CCarAI::AddFiretruckOccupants(CVehicle* pVehicle) {
    AddEmergencyOccupants(pVehicle, 0, false);
}

static void TellCarToTargetOtherCar(CVehicle* pVehicle, CVehicle* pOther,
                                    int8 mission) {
    CEntity*& target = At<CEntity*>(pVehicle, 0x550);
    target = pOther;
    pOther->RegisterReference(&target);
    CCarCtrl::JoinCarWithRoadSystem(pVehicle);
    Mission(pVehicle) = mission;
    // Vehicle.h:668 inline: engine-on (bit4) = !bit37
    // (bDriverLastFrame, INFERENSI names).
    uint64& flags = VehicleFlags(pVehicle);
    if (flags & 0x20000000000ULL)
        flags &= ~0x10ULL;
    else
        flags |= 0x10ULL;
    if (CruiseSpeed(pVehicle) <= 6)
        CruiseSpeed(pVehicle) = 6;
}

// L1838 / L1853 / L1869
void CCarAI::TellCarToRamOtherCar(CVehicle* pVehicle, CVehicle* pOther) {
    TellCarToTargetOtherCar(pVehicle, pOther, 15);
}
void CCarAI::TellCarToBlockOtherCar(CVehicle* pVehicle, CVehicle* pOther) {
    TellCarToTargetOtherCar(pVehicle, pOther, 17);
}
void CCarAI::TellCarToFollowOtherCar(CVehicle* pVehicle, CVehicle* pOther,
                                     float followDistance) {
    TellCarToTargetOtherCar(pVehicle, pOther, 52);
    At<uint8>(pVehicle, 0x50E) =
        static_cast<uint8>(static_cast<int32>(followDistance));
}

// L2158. Vehicle pool stride 0xC68, iterated back to front;
// pool layout objects+0x00 / flags+0x08 / size+0x10
// (Pool.h:55/349, INFERENSI field names).
void CCarAI::MakeWayForCarWithSiren(CVehicle* pVehicle) {
    const CVector& speed = At<CVector>(pVehicle, 0x68);
    const float speed2D = std::sqrt(speed.x * speed.x + speed.y * speed.y);
    if (speed2D < 0.1f)
        return;
    void* pool = CPools::ms_pVehiclePool;
    const int32 poolSize = At<int32>(pool, 0x10);
    if (poolSize == 0)
        return;
    const float dirX = speed.x / speed2D;
    const float dirY = speed.y / speed2D;
    const float range = 40.0f + 45.0f * speed2D;
    for (int32 i = poolSize - 1; i >= 0; --i) {
        if (At<int8>(At<void*>(pool, 0x8), i) < 0)
            continue;
        CVehicle* other = reinterpret_cast<CVehicle*>(
            static_cast<char*>(At<void*>(pool, 0x0)) + i * 0xC68);
        if (!other || other == pVehicle)
            continue;
        const int32 vehicleType = At<int32>(other, 0x738);
        if (vehicleType != 9 && vehicleType != 0)
            continue;
        if ((At<uint8>(other, 0x5A) & 0xF0) != 0x10)
            continue;
        if (At<uint8>(other, 0x610) != 1) // VehicleCreatedBy
            continue;
        const uint64 flags = VehicleFlags(other);
        if (flags & 1) // law enforcer
            continue;
        if (CPed* driver = At<CPed*>(other, 0x5A0)) {
            if (At<uint8>(driver, 0x548) != 1)
                continue;
        }
        if (flags & 0x0008000000000006ULL) // ambulance/fire/mad driver
            continue;
        const int16 model = At<int16>(other, 0x32);
        if (At<uint8>(CModelInfo::ms_modelInfoPtrs[model], 0x7D) == 5)
            continue;
        if (std::fabs(Pos(pVehicle).z - Pos(other).z) >= 5.0f)
            continue;
        const float dx = Pos(other).x - Pos(pVehicle).x;
        const float dy = Pos(other).y - Pos(pVehicle).y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist >= range)
            continue;
        const CVector& otherSpeed = At<CVector>(other, 0x68);
        if (std::sqrt(otherSpeed.x * otherSpeed.x +
                      otherSpeed.y * otherSpeed.y) <= 0.05f)
            continue;
        const float cosAngle = (dirX * dx + dirY * dy) / dist;
        const float approaching = dx * otherSpeed.x + dy * otherSpeed.y;
        if (cosAngle > 0.8f) {
            const CVector up = Up(other);
            const float facing = dirX * up.x + dirY * up.y;
            if (facing > 0.7f || facing < -0.9f) {
                // Swerve (L2214). TempAction transform quirk:
                // 20 -> 21, 21 -> 1 (TERAMATI).
                if ((TempAction(other) & ~1) != 20) {
                    const float cross = dirX * dy - dirY * dx;
                    int32 action = cross > 0.0f ? 20 : 21;
                    if (facing < 0.0f)
                        action = cross > 0.0f ? 21 : 20;
                    TempAction(other) =
                        static_cast<int8>(action != 21 ? action + 1 : 1);
                    At<uint32>(other, 0x4EC) =
                        CTimer::m_snTimeInMilliseconds + 2500;
                }
                SetStatus(other, 3);
                continue;
            }
            if (approaching >= 0.0f)
                continue;
            if (TempAction(other) == 1 || TempAction(other) == 24)
                continue;
            TempAction(other) = 1;
            At<uint32>(other, 0x4EC) = CTimer::m_snTimeInMilliseconds + 4000;
        } else {
            if (approaching >= 0.0f)
                continue;
            if (TempAction(other) == 1 || TempAction(other) == 24)
                continue;
            TempAction(other) = 1;
            At<uint32>(other, 0x4EC) = CTimer::m_snTimeInMilliseconds + 2000;
        }
    }
}

// ---- UpdateCarAI helpers ----
static uint8 JoinGotoPlayerCoors(CVehicle* v) {
    const CVector coors = FindPlayerCoors(-1);
    return CCarCtrl::JoinCarWithRoadSystemGotoCoors(v, coors, true, false);
}
static void SetMissionSiren(CVehicle* v, int8 mission) {
    Mission(v) = mission;
    if (v->UsesSiren())
        VehicleFlags(v) |= 0x800000000000ULL;
}
static void TellOccupantsAndStop(CVehicle* v) {
    CCarAI::TellOccupantsToLeaveCar(v);
    CruiseSpeed(v) = 0;
    Mission(v) = 0;
    if (WantedLevelViaPed() <= 1)
        VehicleFlags(v) &= ~0x800000000000ULL;
}
// GetOutOfCarTimer (0x664) accumulation while the player
// vehicle is (nearly) stopped; reset otherwise.
static void UpdateGetOutTimer(CVehicle* v, float speedThreshold,
                              bool boatFormula) {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    bool accumulate = false;
    if (playerVehicle) {
        playerVehicle = FindPlayerVehicle(-1, false);
        accumulate = Mag(At<CVector>(playerVehicle, 0x68)) < speedThreshold;
    }
    uint16& timer = At<uint16>(v, 0x664);
    if (!accumulate) {
        timer = 0;
    } else if (boatFormula) {
        timer = static_cast<uint16>(
            timer + static_cast<uint32>(CTimer::ms_fTimeStep / 50.0f * 1000.0f));
    } else {
        timer = static_cast<uint16>(static_cast<int32>(
            static_cast<float>(timer) + CTimer::ms_fTimeStep * 16.66666603088379f));
    }
}
static bool PlayerVehicleStopped(float speedThreshold) {
    if (!FindPlayerVehicle(-1, false))
        return false;
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    if (playerVehicle->IsUpsideDown())
        return false;
    playerVehicle = FindPlayerVehicle(-1, false);
    return Mag(At<CVector>(playerVehicle, 0x68)) < speedThreshold;
}


// L1177-1267, split out of UpdateCarAI for readability only.
static void UpdateCarAIPlayerAvoidance(CVehicle* pVehicle) {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    CVector playerUp = Up(playerVehicle);
    playerUp.z = 0.0f;
    playerUp.Normalise();
    CVector ownUp = Up(pVehicle);
    ownUp.z = 0.0f;
    ownUp.Normalise();
    const float playerSpeed = Mag(FindPlayerSpeed(-1));
    const float ownSpeed = Mag(At<CVector>(pVehicle, 0x68));
    if (playerSpeed > ownSpeed && playerSpeed > 0.1f) {
        const CVector& playerMatrixUp =
            At<CVector>(At<void*>(playerVehicle, 0x18), 0x10);
        const CVector& ownMatrixUp =
            At<CVector>(At<void*>(pVehicle, 0x18), 0x10);
        if (playerMatrixUp.x * ownMatrixUp.x +
                playerMatrixUp.y * ownMatrixUp.y > 0.0f) {
            const float dx = Pos(pVehicle).x - FindPlayerCoors(-1).x;
            const float dy = Pos(pVehicle).y - FindPlayerCoors(-1).y;
            const float dist2D = std::sqrt(dx * dx + dy * dy);
            const float speedX = FindPlayerSpeed(-1).x;
            const float speedY = FindPlayerSpeed(-1).y;
            const float speed2D = std::sqrt(speedX * speedX + speedY * speedY);
            if (dx * speedX + dy * speedY > 0.5f * dist2D * speed2D) {
                const CVector playerCoors = FindPlayerCoors(-1);
                const CVector delta{playerCoors.x - Pos(pVehicle).x,
                                    playerCoors.y - Pos(pVehicle).y,
                                    playerCoors.z - Pos(pVehicle).z};
                if (Mag(delta) > 12.0f) {
                    TempAction(pVehicle) = 1;
                    At<uint32>(pVehicle, 0x4EC) =
                        CTimer::m_snTimeInMilliseconds + 250;
                }
                const CVector playerCoors2 = FindPlayerCoors(-1);
                const CVector delta2{playerCoors2.x - Pos(pVehicle).x,
                                     playerCoors2.y - Pos(pVehicle).y,
                                     playerCoors2.z - Pos(pVehicle).z};
                const float upDot = playerUp.x * ownUp.x +
                                    playerUp.y * ownUp.y +
                                    playerUp.z * ownUp.z;
                if (Mag(delta2) < 20.0f && upDot > 0.8f &&
                    Mag(FindPlayerSpeed(-1)) > 0.6f &&
                    Mag(At<CVector>(pVehicle, 0x68)) <
                        Mag(FindPlayerSpeed(-1)) - 0.2f) {
                    TempAction(pVehicle) = 23;
                    At<uint32>(pVehicle, 0x4EC) =
                        CTimer::m_snTimeInMilliseconds + 250;
                    const CVector coors = FindPlayerCoors(-1);
                    const CVector& speed = FindPlayerSpeed(-1);
                    const float targetAngle = CGeneral::GetATanOfXY(
                        coors.x + speed.x * 120.0f - Pos(pVehicle).x,
                        coors.y + speed.y * 120.0f - Pos(pVehicle).y);
                    const CVector& up =
                        At<CVector>(At<void*>(pVehicle, 0x18), 0x10);
                    float angle = targetAngle - CGeneral::GetATanOfXY(up.x, up.y);
                    while (angle < -3.1415927410125732f)
                        angle += 6.2831854820251465f;
                    while (angle > 3.1415927410125732f)
                        angle -= 6.2831854820251465f;
                    const float maxSteer = CCarCtrl::FindMaxSteerAngle(pVehicle);
                    float steer = angle < -maxSteer ? -maxSteer : angle;
                    if (steer > maxSteer)
                        steer = maxSteer;
                    At<float>(pVehicle, 0x600) = steer;
                }
            }
        }
    }
    // L1244
    const float upDot = playerUp.x * ownUp.x + playerUp.y * ownUp.y +
                        playerUp.z * ownUp.z;
    if (upDot >= -0.8f)
        return;
    if (Mag(FindPlayerSpeed(-1)) <= 0.3f)
        return;
    const CVector playerCoors = FindPlayerCoors(-1);
    const CVector delta{playerCoors.x - Pos(pVehicle).x,
                        playerCoors.y - Pos(pVehicle).y,
                        playerCoors.z - Pos(pVehicle).z};
    if (Mag(delta) >= 45.0f)
        return;
    if (Mag(At<CVector>(pVehicle, 0x68)) <= 0.5f)
        return;
    const CVector right = Right(pVehicle);
    const float side = delta.x * right.x + delta.y * right.y +
                       delta.z * right.z;
    if (std::fabs(side) < 15.0f)
        TempAction(pVehicle) = static_cast<int8>(side < 0.0f ? 4 : 5);
    At<uint32>(pVehicle, 0x4EC) = CTimer::m_snTimeInMilliseconds + 2000;
}

// L119. Mission switch (status 2/3/12 only), then the common
// tail from L997. Original line numbers in comments.
void CCarAI::UpdateCarAI(CVehicle* pVehicle) {
    const int8 recording = At<int8>(pVehicle, 0x560);
    if (recording >= 0 && !CVehicleRecording::bUseCarAI[recording])
        return; // L125
    if (At<int32>(pVehicle, 0x738) == 3)
        return; // L127, m_vehicleType
    if (MissionU(pVehicle) == 59) { // L129
        if (WantedLevelViaPed() < 3 || !FindPlayerVehicle(-1, false)) {
            Mission(pVehicle) = 22; // L133
            At<CVector>(pVehicle, 0x51C) = CVector(-6000.0f, 10000.0f, 500.0f);
        }
    }
    if (IsLawEnforcer(pVehicle)) { // L139
        const uint8 mission = MissionU(pVehicle);
        if (mission == 2 || mission == 3 || mission == 4 || mission == 5 ||
            mission == 43 || mission == 44 || mission == 62 || mission == 63)
            CruiseSpeed(pVehicle) = static_cast<uint8>(
                FindPoliceCarSpeedForWantedLevel(pVehicle)); // L149
    }
    const uint8 status = static_cast<uint8>(At<uint8>(pVehicle, 0x5A) >> 3);
    if (status <= 12 && (status == 2 || status == 3 || status == 12)) {
        float dist = 0.0f;
        switch (Mission(pVehicle)) {
        case 2: // L164
        case 4: {
            dist = DistToPlayer2D(pVehicle);
            const int8 next = Mission(pVehicle) == 2 ? 3 : 5;
            if (dist < FindSwitchDistanceClose(pVehicle) ||
                (dist < 40.0f &&
                 EntitiesGoHeadOn(FindPlayerEntity(-1), pVehicle)))
                SetMissionSiren(pVehicle, next);
            goto tailBack;
        }
        case 3: // L183
        case 5: {
            dist = DistToPlayer2D(pVehicle);
            if (dist > FindSwitchDistanceFar(pVehicle)) {
                if (JoinGotoPlayerCoors(pVehicle))
                    goto tailMellowIfLaw;
                Mission(pVehicle) = Mission(pVehicle) == 3 ? 2 : 4;
                VehicleFlags(pVehicle) &= ~0x800000000000ULL;
                At<uint32>(pVehicle, 0x6A4) = 0; // horn
                goto tailMellowIfLaw;
            }
            if (Mission(pVehicle) == 3) {
                // L201: collision with player vehicle
                if (FindPlayerVehicle(-1, false) &&
                    pVehicle->GetHasCollidedWith(FindPlayerVehicle(-1, false)) &&
                    (TempAction(pVehicle) < 7 || TempAction(pVehicle) > 8)) {
                    TempAction(pVehicle) = 3;
                    const float playerSpeed =
                        Mag(At<CVector>(FindPlayerVehicle(-1, false), 0x68));
                    At<uint32>(pVehicle, 0x4EC) =
                        CTimer::m_snTimeInMilliseconds +
                        (playerSpeed < 0.05f ? 800 : 50);
                }
            }
            UpdateGetOutTimer(pVehicle, Mission(pVehicle) == 3 ? 0.05f : 0.04f,
                              false);
            if (PlayerVehicleStopped(Mission(pVehicle) == 3 ? 0.05f : 0.04f) &&
                At<uint16>(pVehicle, 0x664) >= 2501) {
                if (!IsLawEnforcer(pVehicle))
                    goto tailMellowIfLaw;
                if (At<int16>(pVehicle, 0x32) != 432 && dist >= 10.0f)
                    goto tailMellowIfLaw;
                if (At<int16>(pVehicle, 0x32) == 432 && dist >= 10.0f)
                    goto tailMellowIfLaw;
                if (At<uint16>(pVehicle, 0x30) <= 10000)
                    goto tailMellowIfLaw;
                TellOccupantsAndStop(pVehicle);
                goto tailMellowIfLaw;
            }
            goto tailMellowIfLaw;
        }
        case 8: // L342
            if (Dist2D(At<CVector>(pVehicle, 0x51C), Pos(pVehicle)) <
                FindSwitchDistanceClose(pVehicle))
                Mission(pVehicle) = 9;
            goto tail997;
        case 9: { // L362
            dist = Dist2D(At<CVector>(pVehicle, 0x51C), Pos(pVehicle));
            if (dist < 3.0f) {
                At<uint16>(pVehicle, 0x4EA) = 0; // Mission+TempAction
                goto tail997;
            }
            if (dist > FindSwitchDistanceClose(pVehicle) + 5.0f &&
                (CTimer::m_FrameCounter & 7) == 0) {
                TempAction(pVehicle) = 0;
                const uint8 joined =
                    CCarCtrl::JoinCarWithRoadSystemGotoCoors(
                        pVehicle, At<CVector>(pVehicle, 0x51C), true, false);
                Mission(pVehicle) = static_cast<int8>(joined ? 9 : 8);
            }
            goto tail997;
        }
        case 12: // L351
            if (Dist2D(At<CVector>(pVehicle, 0x51C), Pos(pVehicle)) <
                FindSwitchDistanceClose(pVehicle))
                Mission(pVehicle) = 13;
            goto tail997;
        case 13: { // L411
            dist = Dist2D(At<CVector>(pVehicle, 0x51C), Pos(pVehicle));
            if (dist < 1.0f) {
                const bool parking = At<uint8>(pVehicle, 0x56C) & 4;
                At<uint16>(pVehicle, 0x4EA) = 0;
                if (parking) {
                    TellOccupantsToLeaveCar(pVehicle);
                    VehicleFlags(pVehicle) &= ~0x400000000ULL;
                }
                goto tail997;
            }
            if (dist > FindSwitchDistanceClose(pVehicle) + 5.0f &&
                (CTimer::m_FrameCounter & 7) == 0) {
                TempAction(pVehicle) = 0;
                const uint8 joined =
                    CCarCtrl::JoinCarWithRoadSystemGotoCoors(
                        pVehicle, At<CVector>(pVehicle, 0x51C), true, false);
                Mission(pVehicle) = static_cast<int8>(joined ? 13 : 12);
            }
            goto tail997;
        }
        case 15: // L498
        case 52: // L587
        case 54: // L703
        case 61: { // L875
            CEntity* target = At<CEntity*>(pVehicle, 0x550);
            if (!target) {
                // Leftover switch value (mission-2) quirk.
                Mission(pVehicle) = static_cast<int8>(Mission(pVehicle) - 2);
                goto tail997;
            }
            if (Dist2D(Pos(target), Pos(pVehicle)) <
                FindSwitchDistanceClose(pVehicle))
                Mission(pVehicle) = static_cast<int8>(Mission(pVehicle) + 1);
            goto tail997;
        }
        case 16: { // L514
            CEntity* target = At<CEntity*>(pVehicle, 0x550);
            if (!target) {
                Mission(pVehicle) = 1;
                goto tail997;
            }
            if (target == FindPlayerVehicle(-1, false))
                BackToCruisingIfNoWantedLevel(pVehicle);
            dist = Dist2D(Pos(target), Pos(pVehicle));
            if (dist > FindSwitchDistanceFar(pVehicle)) {
                Mission(pVehicle) = 15;
                CCarCtrl::JoinCarWithRoadSystem(pVehicle);
                goto tail997;
            }
            if (pVehicle->GetHasCollidedWith(target) &&
                Mag(At<CVector>(pVehicle, 0x68)) < 0.04f) {
                TempAction(pVehicle) = 3;
                At<uint32>(pVehicle, 0x4EC) =
                    CTimer::m_snTimeInMilliseconds + 800;
            }
            goto tail997;
        }
        case 17: { // L546
            CEntity* target = At<CEntity*>(pVehicle, 0x550);
            if (!target) {
                Mission(pVehicle) = 0;
                goto tail997;
            }
            if (Dist2D(Pos(target), Pos(pVehicle)) <
                FindSwitchDistanceClose(pVehicle)) {
                Mission(pVehicle) = 18;
                if (pVehicle->UsesSiren())
                    VehicleFlags(pVehicle) |= 0x800000000000ULL;
            }
            goto tail997;
        }
        case 18: // L565
        case 53: // L603
        case 55: // L719
        case 60: { // L891
            CEntity* target = At<CEntity*>(pVehicle, 0x550);
            if (!target) {
                Mission(pVehicle) = 0;
                goto tail997;
            }
            if (Dist2D(Pos(target), Pos(pVehicle)) >
                FindSwitchDistanceFar(pVehicle)) {
                Mission(pVehicle) = static_cast<int8>(Mission(pVehicle) - 1);
                if (Mission(pVehicle) == 17) {
                    VehicleFlags(pVehicle) &= ~0x800000000000ULL;
                    At<uint32>(pVehicle, 0x6A4) = 0;
                }
                CCarCtrl::JoinCarWithRoadSystem(pVehicle);
            }
            goto tail997;
        }
        case 21: // L680
            if (!IsLawEnforcer(pVehicle))
                goto tail997;
            if (!FindPlayerVehicle(-1, false))
                Mission(pVehicle) = 64;
            MellowOutChaseSpeedBoat(pVehicle);
            goto tailBack;
        case 24: // L625
            if (Dist2D(At<CVector>(pVehicle, 0x51C), Pos(pVehicle)) < 1.5f)
                Mission(pVehicle) = 25;
            goto tailBack;
        case 25: { // L638
            dist = DistToPlayer2D(pVehicle);
            if (dist < 13.0f) {
                TellOccupantsToLeaveCar(pVehicle);
                CruiseSpeed(pVehicle) = 0;
                Mission(pVehicle) = 11;
            }
            bool again;
            if (dist > 70.0f)
                again = true;
            else if (At<uint8>(FindPlayerWanted(-1), 0x1E) & 4)
                again = true;
            else if (!IsLawEnforcer(pVehicle))
                again = false;
            else if (WantedLevelViaPed() == 0)
                again = true;
            else if (At<uint8>(FindPlayerWanted(-1), 0x1E) & 7)
                again = true;
            else
                again = CCullZones::NoPolice();
            if (again) {
                TellOccupantsToLeaveCar(pVehicle);
                CruiseSpeed(pVehicle) = 0;
                Mission(pVehicle) = 11;
            }
            goto tail997;
        }
        case 26: { // L664
            const CVector playerCoors = FindPlayerCoors(-1);
            const CVector playerCoors2 = FindPlayerCoors(-1);
            if (FindPlayerVehicle(-1, false)) {
                const float dx = playerCoors.x - Pos(pVehicle).x;
                const float dy = playerCoors2.y - Pos(pVehicle).y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len < 0.001f)
                    len = 0.001f;
                const float speedX = FindPlayerSpeed(-1).x;
                const float speedY = FindPlayerSpeed(-1).y;
                if ((dy / len) * speedY + (dx / len) * speedX > 0.05f)
                    goto tailBack;
            }
            Mission(pVehicle) = 5;
            goto tailBack;
        }
        case 29: // L926
        case 30:
        case 31:
        case 32:
            if (At<uint8>(pVehicle, 0x50D) > 239)
                goto tail997;
            dist = DistToPlayer2D(pVehicle);
            if (dist > FindSwitchDistanceFar(pVehicle) &&
                !JoinGotoPlayerCoors(pVehicle))
                Mission(pVehicle) = static_cast<int8>(Mission(pVehicle) + 36);
            goto tail997;
        case 43: // L742
            if (DistToPlayer2D(pVehicle) < FindSwitchDistanceClose(pVehicle))
                SetMissionSiren(pVehicle, 44);
            goto tailBack;
        case 44: { // L758
            dist = DistToPlayer2D(pVehicle);
            if (dist > FindSwitchDistanceFar(pVehicle)) {
                if (JoinGotoPlayerCoors(pVehicle))
                    goto tailMellowBack;
                Mission(pVehicle) = 43;
                At<uint32>(pVehicle, 0x6A4) = 0;
                goto tailMellowBack;
            }
            UpdateGetOutTimer(pVehicle, 0.05f, true);
            const float threshold =
                At<int16>(pVehicle, 0x32) == 523 ? 20000.0f : 2500.0f;
            const bool timerExceeded =
                FindPlayerVehicle(-1, false) &&
                !FindPlayerVehicle(-1, false)->IsUpsideDown() &&
                static_cast<float>(At<uint16>(pVehicle, 0x664)) > threshold;
            if (timerExceeded && dist < 10.0f && IsLawEnforcer(pVehicle)) {
                TellOccupantsAndStop(pVehicle);
                goto tailMellowBack;
            }
            // L801: gang drive-by sequence for model 523.
            if (At<int16>(pVehicle, 0x32) == 523) {
                if (CPed* driver = At<CPed*>(pVehicle, 0x5A0)) {
                    CPedIntelligence* intel =
                        At<CPedIntelligence*>(driver, 0x538);
                    CTask* primary = At<CTask*>(intel, 0x20);
                    bool already = false;
                    if (primary) {
                        // vtable slot 5 (offset 0x28) GetTaskType,
                        // INFERENSI name.
                        using GetTaskType = int32 (*)(CTask*);
                        GetTaskType getType = reinterpret_cast<GetTaskType>(
                            At<void*>(At<void*>(primary, 0), 0x28));
                        if (getType(primary) == 244) {
                            auto* sequence =
                                static_cast<CTaskComplexSequence*>(primary);
                            already = sequence->Contains(701) ||
                                      sequence->Contains(1022);
                        }
                    }
                    if (!already) {
                        auto* sequence = new CTaskComplexSequence();
                        sequence->AddTask(
                            new CTaskComplexEnterCarAsDriver(pVehicle));
                        sequence->AddTask(new CTaskSimpleGangDriveBy(
                            FindPlayerPed(-1), nullptr, 50.0f, 50, 8, false));
                        CEventScriptCommand event(3, sequence, false);
                        CEventGroup* group = reinterpret_cast<CEventGroup*>(
                            reinterpret_cast<char*>(intel) + 0xC8);
                        group->Add(event, false);
                        driver->SetCurrentWeapon(22);
                    }
                }
            }
            goto tailMellowBack;
        }
        case 64: // L691
            if (!IsLawEnforcer(pVehicle))
                goto tail997;
            if (FindPlayerVehicle(-1, false))
                Mission(pVehicle) = 21;
            CruiseSpeed(pVehicle) = 10;
            goto tailBack;
        case 65: // L913
        case 66:
        case 67:
        case 68:
            if (DistToPlayer2D(pVehicle) < FindSwitchDistanceClose(pVehicle))
                Mission(pVehicle) =
                    static_cast<int8>(Mission(pVehicle) + 220); // byte wrap
            goto tail997;
        case 10:
        case 27:
        case 28:
            goto tail997;
        default: { // L945
            if (!IsLawEnforcer(pVehicle) || WantedLevelViaPed() < 1 ||
                CCullZones::NoPolice())
                goto tail997;
            const float dx = std::fabs(FindPlayerCoors(-1).x - Pos(pVehicle).x);
            const float dy = std::fabs(FindPlayerCoors(-1).y - Pos(pVehicle).y);
            if (dx <= 10.0f && dy <= 10.0f) {
                if (Mission(pVehicle) == 1) {
                    SetStatus(pVehicle, 3);
                    TellOccupantsAndStop(pVehicle);
                }
                goto tail997;
            }
            CruiseSpeed(pVehicle) = static_cast<uint8>(
                FindPoliceCarSpeedForWantedLevel(pVehicle));
            SetStatus(pVehicle, 3);
            const int32 appearance = pVehicle->GetVehicleAppearance();
            if (appearance == 4)
                Mission(pVehicle) = FindPoliceBoatMissionForWantedLevel();
            else if (appearance == 2)
                Mission(pVehicle) = FindPoliceBikeMissionForWantedLevel();
            else
                Mission(pVehicle) = FindPoliceCarMissionForWantedLevel();
            TempAction(pVehicle) = 0;
            DrivingMode(pVehicle) = 2;
            goto tail997;
        }
        }
    } else if (status <= 12 && (status & 0x30)) {
        Mission(pVehicle) = 0; // L986
        CruiseSpeed(pVehicle) = 0;
        goto tail997;
    }
    goto tail997;

tailMellowBack: // 0x3A86B0
    if (IsLawEnforcer(pVehicle))
        MellowOutChaseSpeed(pVehicle);
tailBack: // 0x3A86C0
    BackToCruisingIfNoWantedLevel(pVehicle);
    goto tail997;
tailMellowIfLaw: // 0x3A83D4
    if (IsLawEnforcer(pVehicle)) {
        MellowOutChaseSpeed(pVehicle);
        BackToCruisingIfNoWantedLevel(pVehicle);
    }
    goto tail997;

tail997: // L997
    if (IsLawEnforcer(pVehicle) && WantedLevelViaPed() >= 1 &&
        CCullZones::PoliceAbandonCars()) {
        TellOccupantsToLeaveCar(pVehicle);
        CruiseSpeed(pVehicle) = 0;
        Mission(pVehicle) = 0;
    }
    // L1007
    {
        const CVector& speed = At<CVector>(pVehicle, 0x68);
        const float speedSq2D = speed.x * speed.x + speed.y * speed.y;
        if (speedSq2D > 0.0025f) {
            At<uint32>(pVehicle, 0x4E0) = CTimer::m_snTimeInMilliseconds;
            At<uint32>(pVehicle, 0x4DC) = CTimer::m_snTimeInMilliseconds;
        }
        // L1022 stuck detection
        const uint8 mission = MissionU(pVehicle);
        const bool skipStuck = TempAction(pVehicle) != 0 ||
            mission == 0 || mission == 6 || mission == 11 ||
            CruiseSpeed(pVehicle) == 0 ||
            (mission >= 35 && mission <= 40) || mission == 53;
        if (!skipStuck) {
            const uint32 now = CTimer::m_snTimeInMilliseconds;
            if (now - At<uint32>(pVehicle, 0x60) >= 501)
                At<uint32>(pVehicle, 0x4DC) = now;
            if (speedSq2D < 0.000144f) {
                const int8 mode = DrivingMode(pVehicle);
                const uint32 timeout = (mode == 0 || mode == 4)
                    ? 20000 + (At<uint16>(pVehicle, 0x30) & 0xF) * 500
                    : 1000;
                if (static_cast<int32>(now - At<uint32>(pVehicle, 0x4DC)) >
                    static_cast<int32>(timeout)) {
                    uint8& whatToTry = At<uint8>(pVehicle, 0x4F4);
                    if (now - At<uint32>(pVehicle, 0x4F0) < 10000)
                        whatToTry = static_cast<uint8>((whatToTry + 1) & 3);
                    else
                        whatToTry = 0;
                    At<uint32>(pVehicle, 0x4F0) = now;
                    int8 tempAction;
                    uint32 duration;
                    if (mission <= 1 && At<uint8>(pVehicle, 0x610) != 2 &&
                        !(At<uint8>(pVehicle, 0x56E) & 8)) {
                        tempAction = 3;
                        duration = 700;
                    } else if (whatToTry == 1) {
                        tempAction = 3;
                        duration = 4000;
                    } else if (whatToTry == 2) {
                        tempAction = 13;
                        duration = 2500;
                    } else if (whatToTry == 3) {
                        tempAction = 14;
                        duration = 2500;
                    } else {
                        tempAction = 3;
                        duration = 1500;
                    }
                    TempAction(pVehicle) = tempAction;
                    At<uint32>(pVehicle, 0x4EC) = now + duration;
                    At<uint32>(pVehicle, 0x4DC) = now;
                    if (At<uint8>(pVehicle, 0x610) == 1 &&
                        (mode == 0 || mode == 1 || mode == 4 || mode == 6))
                        DrivingMode(pVehicle) = 2;
                    if ((At<uint8>(pVehicle, 0x5A) & 0xF8) == 0x10)
                        SetStatus(pVehicle, 3);
                    // vtable slot 55 (offset 0x1B8), PlayCarHorn
                    // INFERENSI.
                    using HornFn = void (*)(CVehicle*);
                    HornFn horn = reinterpret_cast<HornFn>(
                        At<void*>(At<void*>(pVehicle, 0), 0x1B8));
                    horn(pVehicle);
                }
            }
        }
    }
    // L1130
    if ((At<uint16>(pVehicle, 0x30) & 7) == 0 &&
        CTimer::m_snTimeInMilliseconds - At<uint32>(pVehicle, 0x4E0) >= 30001 &&
        CTimer::m_snPreviousTimeInMilliseconds - At<uint32>(pVehicle, 0x4E0) <=
            30000 &&
        Mission(pVehicle) == 1 &&
        !CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
        CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
        DrivingMode(pVehicle) = 2;
        TempAction(pVehicle) = 3;
        At<uint32>(pVehicle, 0x4EC) = CTimer::m_snTimeInMilliseconds + 400;
    }
    // L1149
    if (IsLawEnforcer(pVehicle) && (MissionU(pVehicle) & ~1u) == 2 &&
        FindPlayerVehicle(-1, false) &&
        FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 2)
        Mission(pVehicle) = 4;
    // L1158: matrix dereferenced without null check (quirk).
    if (At<float>(At<void*>(pVehicle, 0x18), 0x28) < -0.7f) {
        TempAction(pVehicle) = 1;
        At<uint32>(pVehicle, 0x4EC) = CTimer::m_snTimeInMilliseconds + 1000;
    } else if (TempAction(pVehicle) == 0 || TempAction(pVehicle) == 23) {
        const int8 mission = Mission(pVehicle);
        if ((mission == 11 || mission == 12 || mission == 43 ||
             mission == 44) &&
            FindPlayerVehicle(-1, false)) {
            UpdateCarAIPlayerAvoidance(pVehicle);
        }
    }
    // L1311 horn
    if ((At<uint8>(pVehicle, 0x56D) & 0x80) &&
        ((static_cast<uint32>(std::rand()) ^ At<uint16>(pVehicle, 0x30)) &
         0xFF) == 173)
        At<uint32>(pVehicle, 0x6A4) = 45;
    // L1321 speed multiplier approach
    {
        const float target = Mission(pVehicle) == 1
            ? CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(
                  At<int8>(pVehicle, 0x501))
            : 1.0f;
        float& multiplier = At<float>(pVehicle, 0x504);
        const float step = CTimer::ms_fTimeStep * 0.01f;
        if (std::fabs(multiplier - target) >= step)
            multiplier += multiplier > target ? -step : step;
        else
            multiplier = target;
    }
    // L1341 water avoidance (INFERENSI naming)
    if (IsLawEnforcer(pVehicle) && WantedLevelViaPed() >= 1) {
        bool tempReverse = false;
        if (CVehicle* playerVehicle = FindPlayerVehicle(-1, false)) {
            const int32 appearance = playerVehicle->GetVehicleAppearance();
            const bool inCar = appearance == 1 || appearance == 2;
            const bool inBoat = appearance == 4;
            if (inCar)
                tempReverse = pVehicle->GetVehicleAppearance() == 4;
            else if (inBoat) {
                const int32 own = pVehicle->GetVehicleAppearance();
                tempReverse = own == 1 || own == 2;
            }
        } else if (At<CPedIntelligence*>(FindPlayerPed(-1), 0x538)
                       ->GetTaskSwim()) {
            const int32 own = pVehicle->GetVehicleAppearance();
            tempReverse = own == 1 || own == 2;
        } else {
            tempReverse = pVehicle->GetVehicleAppearance() == 4;
        }
        if (tempReverse) {
            TempAction(pVehicle) = 1;
            At<uint32>(pVehicle, 0x4EC) =
                CTimer::m_snTimeInMilliseconds + 1000;
        }
    }
    // L1388 gang-area cruise speed
    if ((CTimer::m_FrameCounter & 0xF) == 14 && IsLawEnforcer(pVehicle) &&
        (At<uint8>(pVehicle, 0x5A) & 0xF0) == 0x10 &&
        Mission(pVehicle) == 1 && At<int32>(pVehicle, 0x738) == 0 &&
        CPopCycle::m_bCurrentZoneIsGangArea) {
        void* pool = CPools::ms_pPedPool;
        const int32 poolSize = At<int32>(pool, 0x10);
        int32 count = 0;
        for (int32 i = poolSize - 1; i >= 0; --i) {
            if (At<int8>(At<void*>(pool, 0x8), i) < 0)
                continue;
            CPed* ped = reinterpret_cast<CPed*>(
                static_cast<char*>(At<void*>(pool, 0x0)) + i * 0x9C8);
            if (!ped)
                continue;
            if (static_cast<uint32>(At<int32>(ped, 0x478) - 7) >= 12)
                continue;
            const CVector delta{Pos(pVehicle).x - Pos(ped).x,
                                Pos(pVehicle).y - Pos(ped).y,
                                Pos(pVehicle).z - Pos(ped).z};
            if (Mag(delta) < 10.0f)
                ++count;
        }
        const int32 speed = 10 - count;
        CruiseSpeed(pVehicle) =
            static_cast<uint8>(speed > 1 ? speed + 1 : 1);
    }
}
