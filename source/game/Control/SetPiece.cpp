#include "SetPiece.h"

#include "../Collision/ColPrimitives.h" // CColPoint
#include "../Core/Timer.h"              // CTimer
#include "../Vehicles/CarAI.h"          // CCarAI

#include <cmath>
#include <cstddef>
#include <cstring>

// CSetPiece — see SetPiece.h. All 3 ledger symbols from the
// arm64 disassembly (locked SHA-256 12527bfd...c6af11):
//   Update              0x42CDDC (3308 bytes)
//   TryToGenerateCopCar 0x42DAC8 (488 bytes)
//   TryToGenerateCopPed 0x42DCB0 (252 bytes)
// Status: reversed, NOT verified on device.
//
// Externals are reached through asm labels with the original
// mangled names (TERAMATI via PLT/GOT relocations) instead of
// including Automobile.h / Ped.h / World.h / the Task headers:
// those carry mutually exclusive stand-in definitions of
// CPhysical/CPed/CTaskComplex (see their header notes), while
// the fields touched here are few and reached by DWARF offset
// (each noted at the use site). Field names are the canonical
// ones from Vehicle.h (CAutoPilot at +0x4C0, DontUseSmaller-
// RemovalRange +0x658), Entity.h (m_info +0x5A, m_nModelIndex
// +0x32, m_pMat +0x18 via CPlaceable), Ped.h (m_pPedIntelligence
// +0x538, m_pPlayerData +0x540, m_nPedFlags +0x584,
// DontUseSmallerRemovalRange +0x6B8), PlayerInfo.h (m_Wanted
// +0x00), Wanted.h (m_WantedLevel +0x2C), PedIntelligence.h
// (m_taskManager +0x08) and BaseModelInfo.h (m_pColModel +0x30).
// CTaskComplexBeCop has no reversed header yet (DWARF
// Task/taskpolice.h:130, size 0x70, base CTaskComplexWanderCop);
// its ctor is inlined at both call sites here (Wander base ctor
// + field zeroing + vptr store, TERAMATI), reproduced as such
// with a weak vtable reference so host tests link without
// stubbing the vtable.
//
// Externals (address, ledger status at time of writing):
//   FindPlayerCoors/Ped/Vehicle/Speed 0x4EFEA8/0x4EFAE0/
//     0x4EFDEC/0x4F0378 (unmapped)
//   CTimer::m_snTimeInMilliseconds 0xBDC558 (reversed)
//   CCarAI::AddPoliceCarOccupants 0x3A9F24 (reversed, CarAI.h)
//   CStreaming::GetDefaultCopCarModel 0x399718 (reversed)
//   CVehicle::operator new 0x6A5858, CAutomobile ctor 0x66E500,
//     CVehicle::ChangeLawEnforcerState 0x6A9410 (reversed)
//   CPed::operator new 0x59576C, CCopPed ctor 0x594024 (reversed)
//   CWorld::Add/Remove 0x507518/0x5073A0,
//     ProcessVerticalLine 0x50A700,
//     FindObjectsKindaColliding 0x50DD40,
//     FindGroundZForCoord 0x50F3A0 (reversed)
//   CVector::Normalise 0x5390C8 (reversed)
//   CModelInfo::ms_modelInfoPtrs 0xB666E0 (reversed)
//   CTask::operator new 0x5D7414,
//     CTaskComplexGoToPointAndStandStill ctor 0x632400 + its
//     ms_fTargetRadius 0x760A1C / ms_fSlowDownDistance 0x760A20,
//     CTaskComplexWander ctor 0x636BE8 + ms_fTargetRadius
//     0x760A48, CTaskManager::SetTask 0x64E084 (reversed)
//   vtable for CTaskComplexBeCop 0x82C2C8 (class unmapped)

// FindPlayer* (unmapped): no null checks anywhere below, the
// original dereferences the ped/player-data/wanted chain raw.
extern CVector FindPlayerCoors(int32 player)
    asm("_Z15FindPlayerCoorsi");
extern CVector FindPlayerSpeed(int32 player)
    asm("_Z15FindPlayerSpeedi");

namespace {

extern "C" {
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32 player, bool a)
    asm("_Z17FindPlayerVehicleib");

int32 GetDefaultCopCarModel(uint32 flags)
    asm("_ZN10CStreaming21GetDefaultCopCarModelEj");
void* VehicleNew(std::size_t size) asm("_ZN8CVehiclenwEm");
void AutomobileCtor(void* self, int32 model, uint8 a, uint8 b)
    asm("_ZN11CAutomobileC1Eihh");
void ChangeLawEnforcerState(void* self, uint8 state)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
void* PedNew(std::size_t size) asm("_ZN4CPednwEm");
void CopPedCtor(void* self, int32 copType)
    asm("_ZN7CCopPedC1E8eCopType");

void WorldAdd(void* entity) asm("_ZN6CWorld3AddEP7CEntity");
void WorldRemove(void* entity) asm("_ZN6CWorld6RemoveEP7CEntity");
bool ProcessVerticalLine(const CVector& pos, float distZ,
                         CColPoint& colPoint, void*& entity,
                         bool buildings, bool vehicles, bool peds,
                         bool objects, bool dummies,
                         bool seeThrough, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
void FindObjectsKindaColliding(const CVector& pos, float radius,
                               bool dist2D, int16* count,
                               int16 maxCount, void** entities,
                               bool buildings, bool vehicles,
                               bool peds, bool objects, bool dummies)
    asm("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPs"
        "sPP7CEntitybbbbb");
float FindGroundZForCoord(float x, float y)
    asm("_ZN6CWorld19FindGroundZForCoordEff");
void VectorNormalise(CVector* self) asm("_ZN7CVector9NormaliseEv");
extern void* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

void* TaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void GoToCtor(void* self, int32 moveState, const CVector& target,
              float targetRadius, float slowDownDistance,
              bool mustOverShootTarget, bool stopExactly)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
extern const float goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTarget"
        "RadiusE");
extern const float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDown"
        "DistanceE");
void WanderCtor(void* self, int32 moveState, uint8 dir,
                bool sensibly, float targetRadius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
void TaskManagerSetTask(void* self, void* task, int32 slot,
                        bool keep)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
// Weak so host tests link with this null (vptr = 0x10 there,
// never dereferenced); the real vtable wins in the full build.
extern char vtBeCop[] asm("_ZTV17CTaskComplexBeCop")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

// Fixed-point int16 (value * 4) back to float (TERAMATI).
float Fixed(int16 v) { return static_cast<float>(v) * 0.25f; }

CVector2D Generation1(const CSetPiece& p) {
    return CVector2D(Fixed(p.iGenerationCoors1X),
                     Fixed(p.iGenerationCoors1Y));
}
CVector2D Generation2(const CSetPiece& p) {
    return CVector2D(Fixed(p.iGenerationCoors2X),
                     Fixed(p.iGenerationCoors2Y));
}
CVector2D Helper1(const CSetPiece& p) {
    return CVector2D(Fixed(p.iHelperPoint1X),
                     Fixed(p.iHelperPoint1Y));
}
CVector2D Helper2(const CSetPiece& p) {
    return CVector2D(Fixed(p.iHelperPoint2X),
                     Fixed(p.iHelperPoint2Y));
}

// FindPlayerPed(-1)->m_pPlayerData->m_Wanted->m_WantedLevel,
// no null checks (TERAMATI).
int32 WantedLevel() {
    void* ped = FindPlayerPed(-1);
    void* playerData = At<void*>(ped, 0x540);
    void* wanted = At<void*>(playerData, 0x00);
    return At<int32>(wanted, 0x2C);
}

// Deleting destructor through vtable slot 1 (TERAMATI).
void DeleteEntity(void* entity) {
    void** vtable = At<void**>(entity, 0);
    reinterpret_cast<void (*)(void*)>(vtable[1])(entity);
}

// CEntityInfo at +0x5A: nStatus (high 5 bits) = 3, nType kept.
void SetStatus3(void* car) {
    uint8& info = At<uint8>(car, 0x5A);
    info = static_cast<uint8>((info & 0x07) | 0x18);
}

// Types 1/8 car setup. CruiseSpeed is written twice in the
// original (4, then the type-dependent value); only the final
// value is observable. TempAction (+0x4EB) is left untouched.
void SetupAlleyCar(void* car, uint8 type, CVector2D helper) {
    SetStatus3(car);
    uint8 cruise = type == CSetPiece::SP_TWOFASTCOPCARSINALLEY
                       ? 0x18
                       : 4;
    At<uint8>(car, 0x500) = cruise; // AutoPilot.CruiseSpeed
    At<float>(car, 0x4F8) = static_cast<float>(cruise);
    // AutoPilot.ActualSpeed
    At<int8>(car, 0x4E9) = 1;    // AutoPilot.DrivingMode
    At<int8>(car, 0x4EA) = 0x18; // AutoPilot.Mission
    At<uint32>(car, 0x524) = 0;  // AutoPilot.TargetCoors.z
    At<float>(car, 0x51C) = helper.x; // TargetCoors.x
    At<float>(car, 0x520) = helper.y; // TargetCoors.y
    At<uint32>(car, 0x658) =
        CTimer::m_snTimeInMilliseconds + 25000;
    // DontUseSmallerRemovalRange
    CCarAI::AddPoliceCarOccupants(
        static_cast<CVehicle*>(car), false);
}

// Types 2/3/6/7 car setup (blocking: DrivingMode 3, Mission
// 0x1A; ramming: DrivingMode 2, Mission 3). Velocity is the
// matrix forward row (+0x10..0x18) scaled by 2/3 into
// m_vecMoveSpeed (+0x68); m_pMat (+0x18) is not null-checked.
void SetupBlockRamCar(void* car, int8 drivingMode, int8 mission) {
    SetStatus3(car);
    At<uint8>(car, 0x500) = 0x10; // AutoPilot.CruiseSpeed
    At<int8>(car, 0x4E9) = drivingMode;
    At<int8>(car, 0x4EA) = mission;
    At<int8>(car, 0x4EB) = 9; // AutoPilot.TempAction
    uint32 now = CTimer::m_snTimeInMilliseconds;
    At<uint32>(car, 0x4EC) = now + 100;   // TempActionFinish
    At<uint32>(car, 0x658) = now + 10000; // DontUseSmaller...
    void* mat = At<void*>(car, 0x18);
    const float scale = 2.0f / 3.0f; // .rodata 0x7440D4
    At<float>(car, 0x68) = At<float>(mat, 0x10) * scale;
    At<float>(car, 0x6C) = At<float>(mat, 0x14) * scale;
    At<float>(car, 0x70) = At<float>(mat, 0x18) * scale;
    CCarAI::AddPoliceCarOccupants(
        static_cast<CVehicle*>(car), false);
}

// Dot of player speed with (player coors - generation point).
// FindPlayerCoors and FindPlayerSpeed are each called twice,
// once per component (TERAMATI quirk, preserved); the final
// combine is a fused multiply-add (fmadd).
float SpeedDotTowards(CVector2D generation) {
    CVector coors = FindPlayerCoors(-1);
    float dx = coors.x - generation.x;
    float speedX = FindPlayerSpeed(-1).x;
    coors = FindPlayerCoors(-1);
    float dy = coors.y - generation.y;
    float speedY = FindPlayerSpeed(-1).y;
    return std::fma(speedX, dx, speedY * dy);
}

// Types 4/5 ped setup: go to targetHelper (xy) at the ground
// height under groundHelper. For the second ped of type 5 the
// original passes HelperPoint1 as the target but HelperPoint2
// for the ground probe (TERAMATI quirk, preserved by caller).
void SetupCopPed(void* ped, CVector2D targetHelper,
                 CVector2D groundHelper) {
    float groundZ = FindGroundZForCoord(groundHelper.x,
                                        groundHelper.y);
    At<uint32>(ped, 0x6B8) =
        CTimer::m_snTimeInMilliseconds + 10000;
    // DontUseSmallerRemovalRange
    At<uint64>(ped, 0x584) |= uint64(1) << 38; // m_nPedFlags

    void* goTo = TaskNew(0x38);
    CVector target(targetHelper.x, targetHelper.y, groundZ);
    GoToCtor(goTo, 6, target, goToTargetRadius,
             goToSlowDownDistance, false, false);

    // Inlined CTaskComplexBeCop ctor: Wander base
    // (moveState 4, dir 0, sensibly, wander target radius),
    // then the WanderCop fields zeroed except the 0x54..0x57
    // and 0x6A..0x6F padding, m_pTaskToPerform = goTo, vptr
    // stored last (TERAMATI write pattern).
    void* beCop = TaskNew(0x70);
    WanderCtor(beCop, 4, 0, true, wanderTargetRadius);
    Put<void*>(beCop, 0x38, goTo);   // m_pTaskToPerform
    Put<uint64>(beCop, 0x40, 0);     // m_timer start/duration
    Put<uint16>(beCop, 0x48, 0);     // m_timer flags
    Put<uint64>(beCop, 0x4C, 0);     // scan times (unaligned)
    Put<uint64>(beCop, 0x58, 0);     // m_pLastPed
    Put<uint64>(beCop, 0x60, 0);     // pursuit timer start/dur
    Put<uint16>(beCop, 0x68, 0);     // pursuit timer flags
    Put<void*>(beCop, 0, vtBeCop + 0x10);

    void* intelligence = At<void*>(ped, 0x538);
    TaskManagerSetTask(static_cast<char*>(intelligence) + 0x08,
                       beCop, 3, false);
}

} // namespace

// 0x42CDDC. Cooldown: LastActivationTime == 0, or the timer is
// unsigned-greater than LastActivationTime + 40000 (wraparound
// included, TERAMATI). The player must be inside the activation
// area (edges inclusive). LastActivationTime is only stamped
// on the success paths noted per case; a failed generation
// leaves it untouched so the piece retries next slice.
void CSetPiece::Update() {
    if (LastActivationTime != 0 &&
        CTimer::m_snTimeInMilliseconds <=
            LastActivationTime + 40000)
        return;

    CVector player = FindPlayerCoors(-1);
    if (player.x < Fixed(iActivationAreaMinX) ||
        player.x > Fixed(iActivationAreaMaxX) ||
        player.y < Fixed(iActivationAreaMinY) ||
        player.y > Fixed(iActivationAreaMaxY))
        return;

    switch (Type) {
    case SP_TWOCOPCARSINALLEY:
    case SP_TWOFASTCOPCARSINALLEY: {
        if (WantedLevel() < 1)
            return;
        if (FindPlayerVehicle(-1, false))
            return;
        void* car1 = TryToGenerateCopCar(Generation1(*this),
                                         Helper1(*this));
        if (!car1)
            return;
        void* car2 = TryToGenerateCopCar(Generation2(*this),
                                         Helper2(*this));
        if (!car2) {
            // First car is removed and deleted, no stamp.
            WorldRemove(car1);
            DeleteEntity(car1);
            return;
        }
        SetupAlleyCar(car1, Type, Helper1(*this));
        SetupAlleyCar(car2, Type, Helper2(*this));
        LastActivationTime = CTimer::m_snTimeInMilliseconds;
        return;
    }
    case SP_CARBLOCKINGPLAYERFROMSIDE:
    case SP_CARRAMMINGPLAYERFROMSIDE: {
        if (WantedLevel() < 2)
            return;
        if (!FindPlayerVehicle(-1, false))
            return;
        // Only spawn while the player moves towards the
        // generation point (dot < 0; NaN also spawns, b.ge).
        if (SpeedDotTowards(Generation1(*this)) >= 0.0f)
            return;
        void* car = TryToGenerateCopCar(Generation1(*this),
                                        Helper1(*this));
        if (!car)
            return;
        if (Type == SP_CARBLOCKINGPLAYERFROMSIDE)
            SetupBlockRamCar(car, 3, 0x1A);
        else
            SetupBlockRamCar(car, 2, 3);
        LastActivationTime = CTimer::m_snTimeInMilliseconds;
        return;
    }
    case SP_CREATECOPPERONFOOT: {
        if (WantedLevel() < 1)
            return;
        if (FindPlayerVehicle(-1, false))
            return;
        void* ped = TryToGenerateCopPed(Generation1(*this));
        if (!ped)
            return;
        SetupCopPed(ped, Helper1(*this), Helper1(*this));
        LastActivationTime = CTimer::m_snTimeInMilliseconds;
        return;
    }
    case SP_CREATETWOCOPPERSONFOOT: {
        if (WantedLevel() < 1)
            return;
        if (FindPlayerVehicle(-1, false))
            return;
        void* ped1 = TryToGenerateCopPed(Generation1(*this));
        if (!ped1)
            return;
        SetupCopPed(ped1, Helper1(*this), Helper1(*this));
        void* ped2 = TryToGenerateCopPed(Generation2(*this));
        if (!ped2) {
            // First ped removed/deleted (already tasked), no stamp.
            WorldRemove(ped1);
            DeleteEntity(ped1);
            return;
        }
        // Quirk: second ped also goes to HelperPoint1, only
        // its ground probe uses HelperPoint2.
        SetupCopPed(ped2, Helper1(*this), Helper2(*this));
        LastActivationTime = CTimer::m_snTimeInMilliseconds;
        return;
    }
    case SP_TWOCARSBLOCKINGPLAYERFROMSIDE:
    case SP_TWOCARSRAMMINGPLAYERFROMSIDE: {
        if (WantedLevel() < 2)
            return;
        if (!FindPlayerVehicle(-1, false))
            return;
        int8 drivingMode =
            Type == SP_TWOCARSBLOCKINGPLAYERFROMSIDE ? 3 : 2;
        int8 mission =
            Type == SP_TWOCARSBLOCKINGPLAYERFROMSIDE ? 0x1A : 3;
        // Each car is attempted independently; the stamp is
        // written after the first success even if the second
        // then fails, and a first failure still tries the
        // second (TERAMATI control flow).
        if (SpeedDotTowards(Generation1(*this)) < 0.0f) {
            void* car = TryToGenerateCopCar(Generation1(*this),
                                            Helper1(*this));
            if (car) {
                SetupBlockRamCar(car, drivingMode, mission);
                LastActivationTime =
                    CTimer::m_snTimeInMilliseconds;
            }
        }
        if (SpeedDotTowards(Generation2(*this)) >= 0.0f)
            return;
        void* car = TryToGenerateCopCar(Generation2(*this),
                                        Helper2(*this));
        if (!car)
            return;
        SetupBlockRamCar(car, drivingMode, mission);
        LastActivationTime = CTimer::m_snTimeInMilliseconds;
        return;
    }
    default:
        return;
    }
}

// 0x42DAC8. The car is created before the collision probe and
// deleted (vtable slot 1, no CWorld::Remove — it was never
// added) when something already collides at the spawn point.
// DirectionPoint only orients the matrix; m_pMat is written
// without a null check (TERAMATI).
CAutomobile* CSetPiece::TryToGenerateCopCar(
    CVector2D Coors, CVector2D DirectionPoint) {
    int32 mi = GetDefaultCopCarModel(1);
    if (mi < 0)
        return nullptr;

    void* car = VehicleNew(0xBC8); // sizeof(CAutomobile)
    AutomobileCtor(car, mi, 1, 1);

    CVector placeCoors(Coors.x, Coors.y, 1000.0f);
    CColPoint testColPoint;
    void* testEntity = nullptr;
    if (ProcessVerticalLine(placeCoors, -1000.0f, testColPoint,
                            testEntity, true, false, false,
                            false, true, false, nullptr)) {
        // GetHeightAboveRoad, vtable slot 54 (+0x1B0).
        void** vtable = At<void**>(car, 0);
        float height = reinterpret_cast<float (*)(void*)>(
            vtable[54])(car);
        placeCoors.z = testColPoint.m_vecPosition.z + height;
    }

    CVector direction(DirectionPoint.x - Coors.x,
                      DirectionPoint.y - Coors.y, 0.0f);
    VectorNormalise(&direction);

    void* mat = At<void*>(car, 0x18); // m_pMat
    At<float>(mat, 0x10) = direction.x;  // forward
    At<float>(mat, 0x14) = direction.y;
    At<float>(mat, 0x18) = 0.0f;
    At<float>(mat, 0x00) = direction.y;  // right
    At<float>(mat, 0x04) = -direction.x;
    At<float>(mat, 0x08) = 0.0f;
    At<float>(mat, 0x20) = 0.0f;         // up
    At<float>(mat, 0x24) = 0.0f;
    At<float>(mat, 0x28) = 1.0f;
    At<float>(mat, 0x30) = placeCoors.x; // position
    At<float>(mat, 0x34) = placeCoors.y;
    At<float>(mat, 0x38) = placeCoors.z;

    // Collision radius: model info -> col model -> +0x24
    // (bounding sphere radius, name INFERENSI), no checks.
    void* modelInfo =
        ms_modelInfoPtrs[At<int16>(car, 0x32)]; // m_nModelIndex
    void* colModel = At<void*>(modelInfo, 0x30); // m_pColModel
    float radius = At<float>(colModel, 0x24);

    int16 num = 0;
    FindObjectsKindaColliding(placeCoors, radius, false, &num,
                              16, nullptr, false, true, true,
                              false, false);
    if (num != 0) {
        DeleteEntity(car);
        return nullptr;
    }
    ChangeLawEnforcerState(car, 1);
    WorldAdd(car);
    return static_cast<CAutomobile*>(car);
}

// 0x42DCB0. Unlike the car, the ped is only allocated after
// the collision probe passes. Spawn z is the ground hit + 0.9,
// or stays 1000 when the vertical line misses (TERAMATI).
CCopPed* CSetPiece::TryToGenerateCopPed(CVector2D Coors) {
    CVector placeCoors(Coors.x, Coors.y, 1000.0f);
    CColPoint testColPoint;
    void* testEntity = nullptr;
    if (ProcessVerticalLine(placeCoors, -1000.0f, testColPoint,
                            testEntity, true, false, false,
                            false, true, false, nullptr))
        placeCoors.z = testColPoint.m_vecPosition.z + 0.9f;

    int16 num = 0;
    FindObjectsKindaColliding(placeCoors, 0.6f, false, &num, 16,
                              nullptr, false, true, true, false,
                              false);
    if (num != 0)
        return nullptr;

    void* ped = PedNew(0x9C8); // sizeof(CCopPed)
    CopPedCtor(ped, 0);        // COPTYPE_NORMAL
    void* mat = At<void*>(ped, 0x18); // m_pMat, unchecked
    At<float>(mat, 0x30) = placeCoors.x;
    At<float>(mat, 0x34) = placeCoors.y;
    At<float>(mat, 0x38) = placeCoors.z;
    WorldAdd(ped);
    return static_cast<CCopPed*>(ped);
}
