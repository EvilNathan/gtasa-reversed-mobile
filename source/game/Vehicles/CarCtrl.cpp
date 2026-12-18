// CCarCtrl — see CarCtrl.h. Bodies from the arm64 disassembly +
// DWARF (types, parameter/local names, decl lines) of the locked
// target build, 0x3AAAFC..0x3C1154. Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks kept as-is (TERAMATI, noted at each site): Init does not
// reset LastTimeLawEnforcerCreated/MiamiViceCycle (ReInit does
// reset the former, neither resets the latter);
// MapCouldMoveInThisArea and ThisRoadObjectCouldMove are stubbed
// to false in this build; IsThisVehicleOnRadar always returns 1;
// apCarsToKeep holds only 2 vehicles; FindSequenceElement can
// return a negative modulo for out-of-range input;
// GenerateRandomCars decrements TimeNextMadDriverChaseCreated by
// ms_fTimeStep/50 every call (sign included).
//
// External classes not yet reversed are declared minimally below
// with their original mangled names; fields of CVehicle/CPed/
// CPathFind/... are reached by raw offset (DWARF layouts, offsets
// noted) until those classes are reversed. Including this TU next
// to the real headers for those classes will need dedupe by the
// coordinator (Physical.h CCarCtrl placeholder first).

#include "CarCtrl.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../Core/Entity.h"    // CEntity (0x60), CPlaceable, CMatrix
#include "../Core/General.h"   // CGeneral::GetATanOfXY
#include "../Core/Streaming.h" // CStreaming, CStreamingInfo
#include "../Core/Timer.h"     // CTimer
#include "../Core/World.h"     // CWorld, CPtrList, CPlayerInfo
#include "../Maths/Maths.h"    // CrossProduct, Multiply3x3, operator*

// ---- raw-offset field access (DWARF layouts) ----
template <typename T>
static T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T>
static const T& At(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}

// ---- minimal external declarations (original mangled names) ----

class CPhysical : public CEntity {
public:
    uint8 m_pad[0x198 - 0x60]; // DWARF size 0x198
};
VALIDATE_SIZE(CPhysical, 0x198);

enum eWeaponType : int32;
enum ePedType : int32;
class CPed;
class CWanted;

class CVehicle : public CPhysical {
public:
    uint8 m_pad[0x758 - 0x198]; // DWARF size 0x758
    static void* operator new(std::size_t size); // 0x3C115C-ish pool
    static void operator delete(void* ptr);
    bool IsLawEnforcementVehicle() const;
    int32 GetVehicleAppearance() const;
    bool CanBeDeleted() const;
    bool IsUpsideDown() const;
    void ChangeLawEnforcerState(uint8 state);
    CPed* PickRandomPassenger();
    void AddVehicleUpgrade(int32 upgrade);
    CPed* SetupPassenger(int32 seat, int32 rating, bool a, bool b);
    CPed* SetUpDriver(int32 rating, bool a, bool b); // 0x6A8578
    void FireFixedMachineGuns();
    void UpdateLightingFromStoredPolys();
};
VALIDATE_SIZE(CVehicle, 0x758);

class CAutomobile : public CVehicle {
public:
    uint8 m_pad[0xBC8 - 0x758]; // DWARF size 0xBC8
    CAutomobile(int32 model, uint8 createdBy, uint8 a);
    void PlaceOnRoadProperly();
    void SetRandomDamage(bool a);
};
VALIDATE_SIZE(CAutomobile, 0xBC8);

class CBike : public CVehicle {
public:
    uint8 m_pad[0xA18 - 0x758];
    CBike(int32 model, uint8 createdBy);
    void PlaceOnRoadProperly();
};
class CBmx : public CVehicle {
public:
    uint8 m_pad[0xA40 - 0x758];
    CBmx(int32 model, uint8 createdBy);
};
class CBoat : public CVehicle {
public:
    uint8 m_pad[0x9E0 - 0x758];
    CBoat(int32 model, uint8 createdBy);
};
class CHeli : public CAutomobile {
public:
    uint8 m_pad[0xC60 - 0xBC8];
    CHeli(int32 model, uint8 createdBy);
};
class CPlane : public CAutomobile {
public:
    uint8 m_pad[0xC68 - 0xBC8];
    CPlane(int32 model, uint8 createdBy);
    void SetGearUp();
    static void DoPlaneGenerationAndRemoval();
};
class CMonsterTruck : public CVehicle {
public:
    uint8 m_pad[0xBE0 - 0x758];
    CMonsterTruck(int32 model, uint8 createdBy);
};
class CQuadBike : public CVehicle {
public:
    uint8 m_pad[0xC00 - 0x758];
    CQuadBike(int32 model, uint8 createdBy);
};
class CTrailer : public CVehicle {
public:
    uint8 m_pad[0xC38 - 0x758];
    CTrailer(int32 model, uint8 createdBy);
};
class CTrain : public CVehicle {
public:
    uint8 m_pad[0x8B8 - 0x758];
    CTrain(int32 model, uint8 createdBy);
    static void DoTrainGenerationAndRemoval();
};

class CTaskManager;
class CEventGroup;
class CPed : public CPhysical {
public:
    uint8 m_pad[0x988 - 0x198]; // DWARF size 0x988
    bool IsPlayer() const;
    void GiveObjectToPedToHold(int32 model, uint8 a);
    void UpdateStatEnteringVehicle();
    void Say(uint16 a, uint32 b, float c, uint8 d, uint8 e, uint8 f);
};
VALIDATE_SIZE(CPed, 0x988);
class CPlayerPed : public CPed {};

CVector FindPlayerCoors(int32 player);
CVector FindPlayerSpeed(int32 player);
CVector FindPlayerCentreOfWorld(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool a);
CPlayerPed* FindPlayerPed(int32 player);
CEntity* FindPlayerEntity(int32 player);
CWanted* FindPlayerWanted(int32 player);

// CLoadedCarGroup comes from Streaming.h (size 0x2E, DWARF).
class CPopulation {
public:
    static CLoadedCarGroup m_LoadedGangCars[10]; // 0x9768xx area
    static CLoadedCarGroup m_AppropriateLoadedCars;
    static CLoadedCarGroup m_InAppropriateLoadedCars;
    static CLoadedCarGroup m_LoadedBoats;
    static int32 PickGangCar(int32 gang);
    static float FindCarMultiplierMotorway();
    static uint8 m_bDontCreateRandomGangMembers;
    static uint8 m_bMoreCarsAndFewerPeds;
    static uint8 m_bDontCreateRandomCops;
    static int32 m_nNumCarsInGroup;
    static uint8 m_CarGroups[]; // layout BELUM TERBUKTI, raw offsets
};

class CModelInfo {
public:
    static void* ms_modelInfoPtrs[]; // CBaseModelInfo* array
    static bool IsBoatModel(int32 model);
    static bool IsCarModel(int32 model);
};

// File-scope globals of Control/carctrl.cpp (TERAMATI nm/.bss).
static int32 SequenceElements;       // 0x976878
static int32 SequenceRandomOffset;   // 0x97687C
static bool bSequenceOtherWay;       // 0x976880
static CVehicle* apCarsToKeep[2];    // 0x976860
static uint32 aCarsToKeepTime[2];    // 0x976870, INFERENSI size

class CCutsceneMgr {
public:
    static bool ms_running;
};
class CGangWars {
public:
    static bool DontCreateCivilians();
    static bool GangWarFightingGoingOn();
};
class CGame {
public:
    static int32 currArea;
};
class CGameLogic {
public:
    static bool LaRiotsActiveHere();
};
class CTheCarGenerators {
public:
    static uint8 GenerateEvenIfPlayerIsCloseCounter;
};

// ---- CCarCtrl statics (addresses in CarCtrl.h) ----
float CCarCtrl::CarDensityMultiplier = 1.0f;
int32 CCarCtrl::NumRandomCars = 0;
int32 CCarCtrl::NumLawEnforcerCars = 0;
int32 CCarCtrl::NumMissionCars = 0;
int32 CCarCtrl::NumParkedCars = 0;
int32 CCarCtrl::NumPermanentVehicles = 0;
int32 CCarCtrl::NumAmbulancesOnDuty = 0;
int32 CCarCtrl::NumFireTrucksOnDuty = 0;
uint32 CCarCtrl::LastTimeAmbulanceCreated = 0;
uint32 CCarCtrl::LastTimeFireTruckCreated = 0;
uint32 CCarCtrl::LastTimeLawEnforcerCreated = 0;
float CCarCtrl::TimeNextMadDriverChaseCreated = 0.0f;
uint8 CCarCtrl::CountDownToCarsAtStart = 0;
bool CCarCtrl::bCarsGeneratedAroundCamera = false;
int32 CCarCtrl::MaxNumberOfCarsInUse = 12;
int32 CCarCtrl::MiamiViceCycle = 0;
uint32 CCarCtrl::LastTimeMiamiViceGenerated = 0;
bool CCarCtrl::bAllowEmergencyServicesToBeCreated = true;
bool CCarCtrl::bCarIsBeingCreated = false;

static void ClearLoadedCarGroups() {
    for (int32 i = 0; i < 10; i++)
        CPopulation::m_LoadedGangCars[i].Clear();
    CPopulation::m_AppropriateLoadedCars.Clear();
    CPopulation::m_InAppropriateLoadedCars.Clear();
    CPopulation::m_LoadedBoats.Clear();
}

// 0x3AAAFC. Quirk: LastTimeLawEnforcerCreated, MiamiViceCycle and
// LastTimeMiamiViceGenerated are NOT reset here (TERAMATI).
void CCarCtrl::Init() {
    CarDensityMultiplier = 1.0f;
    NumRandomCars = 0;
    NumLawEnforcerCars = 0;
    NumMissionCars = 0;
    NumParkedCars = 0;
    NumPermanentVehicles = 0;
    NumAmbulancesOnDuty = 0;
    NumFireTrucksOnDuty = 0;
    LastTimeAmbulanceCreated = 0;
    LastTimeFireTruckCreated = 0;
    bAllowEmergencyServicesToBeCreated = true;
    CountDownToCarsAtStart = 2;
    // 600 + rand()/2^31 * 600 (TERAMATI constants).
    TimeNextMadDriverChaseCreated =
        600.0f + static_cast<float>(rand()) * (1.0f / 2147483648.0f) *
                     600.0f;
    bCarsGeneratedAroundCamera = false;
    apCarsToKeep[0] = nullptr;
    apCarsToKeep[1] = nullptr;
    ClearLoadedCarGroups();
}

// 0x3AAC74. Like Init but also resets LastTimeLawEnforcerCreated
// and does not touch the mad-driver timer / camera flag.
void CCarCtrl::ReInit() {
    CarDensityMultiplier = 1.0f;
    bAllowEmergencyServicesToBeCreated = true;
    CountDownToCarsAtStart = 2;
    NumRandomCars = 0;
    NumLawEnforcerCars = 0;
    NumMissionCars = 0;
    NumParkedCars = 0;
    NumPermanentVehicles = 0;
    NumAmbulancesOnDuty = 0;
    NumFireTrucksOnDuty = 0;
    LastTimeLawEnforcerCreated = 0;
    apCarsToKeep[0] = nullptr;
    apCarsToKeep[1] = nullptr;
    ClearLoadedCarGroups();
}

// 0x3AADA8. Switch on CVehicleModelInfo::m_vehicleType (+0x6C);
// CAR(0), NOT_USED(7) and FAKE_PLANE(8) fall through to
// CAutomobile. Bikes/BMX get byte +0x800 |= 0x10 (TERAMATI;
// field name BELUM TERBUKTI).
CVehicle* CCarCtrl::GetNewVehicleDependingOnCarModel(int32 CarModel,
                                                     uint8 CreatedBy) {
    void* info = CModelInfo::ms_modelInfoPtrs[CarModel];
    int32 type = At<int32>(info, 0x6C);
    CVehicle* veh;
    switch (type) {
    case 1:
        veh = new CMonsterTruck(CarModel, CreatedBy);
        break;
    case 2:
        veh = new CQuadBike(CarModel, CreatedBy);
        break;
    case 3:
        veh = new CHeli(CarModel, CreatedBy);
        break;
    case 4:
        veh = new CPlane(CarModel, CreatedBy);
        break;
    case 5:
        veh = new CBoat(CarModel, CreatedBy);
        break;
    case 6:
        veh = new CTrain(CarModel, CreatedBy);
        break;
    case 9:
        veh = new CBike(CarModel, CreatedBy);
        At<uint8>(veh, 0x800) |= 0x10;
        break;
    case 10:
        veh = new CBmx(CarModel, CreatedBy);
        At<uint8>(veh, 0x800) |= 0x10;
        break;
    case 11:
        veh = new CTrailer(CarModel, CreatedBy);
        break;
    default:
        veh = new CAutomobile(CarModel, CreatedBy, 1);
        break;
    }
    return veh;
}

// 0x3AAF28. Division by NumElements with no zero check (quirk).
void CCarCtrl::InitSequence(int32 NumElements) {
    SequenceElements = NumElements;
    SequenceRandomOffset = rand() % SequenceElements;
    bSequenceOtherWay = (rand() >> 4) & 1;
}

// 0x3AAF7C. C++ % semantics: negative result possible (quirk).
int32 CCarCtrl::FindSequenceElement(int32 Element) {
    if (bSequenceOtherWay)
        return (SequenceRandomOffset + Element) % SequenceElements;
    return (SequenceRandomOffset - Element + SequenceElements) %
           SequenceElements;
}

// 0x3ABB3C
void CCarCtrl::GenerateRandomCars() {
    if (CCutsceneMgr::ms_running) {
        CountDownToCarsAtStart = 2;
        return;
    }
    if (CGangWars::DontCreateCivilians())
        return;
    if (CGame::currArea != 0)
        return;
    if (CGameLogic::LaRiotsActiveHere() &&
        TimeNextMadDriverChaseCreated > 480.0f) {
        TimeNextMadDriverChaseCreated =
            240.0f + static_cast<float>(rand()) *
                         (1.0f / 2147483648.0f) * 240.0f;
    }
    TimeNextMadDriverChaseCreated += CTimer::ms_fTimeStep / -50.0f;
    if (NumRandomCars <= 44) {
        if (CountDownToCarsAtStart) {
            CountDownToCarsAtStart--;
            if (CountDownToCarsAtStart == 0) {
                for (int16 i = 0; i < 100; i++)
                    GenerateOneRandomCar();
                CTheCarGenerators::
                    GenerateEvenIfPlayerIsCloseCounter = 20;
            }
        } else {
            GenerateOneRandomCar();
            GenerateOneRandomCar();
        }
    }
    CTrain::DoTrainGenerationAndRemoval();
    CPlane::DoPlaneGenerationAndRemoval();
    // Emergency services when (now ^ prev) >= 0x1000 unsigned
    // (TERAMATI; not just the 4K ms bit — any higher flip counts).
    if ((CTimer::m_snTimeInMilliseconds ^
         CTimer::m_snPreviousTimeInMilliseconds) >= 0x1000)
        GenerateEmergencyServicesCar();
}

// ---- externals for emergency/choose batch ----
class CWanted {
public:
    bool AreSwatRequired();
    bool AreFbiRequired();
    bool AreArmyRequired();
};
class CTheZones {
public:
    static int32 m_CurrLevel;
};
class CAccident {
public:
    CPed* m_pInjuredPed; // 0x00
    bool m_bBeingDealtWith;
    bool m_bHealed;
};
class CAccidentManager {
public:
    int32 ComputeNoOfFreeAccidents() const;
    CAccident* GetNearestFreeAccident(const CVector& pos, bool a);
};
CAccidentManager* GetAccidentManager();
class CFire {
public:
    uint8 m_pad[4];
    CVector m_vecPos; // 0x04 (TERAMATI from use)
};
class CFireManager {
public:
    int32 GetNumOfNonScriptFires();
    CFire* FindNearestFire(const CVector& pos, bool a, bool b);
};
extern CFireManager gFireManager;
class CPopCycle {
public:
    static float m_NumDealers_Cars;
    static float m_NumGangs_Cars;
    static float m_NumCops_Cars;
    static float m_NumOther_Cars;
    static uint8* m_pCurrZoneInfo; // CZoneInfo*, gang weights first
};
class CCheat {
public:
    static uint8 m_aCheatsActive[]; // indices 51/82 used here
};
class CTheScripts {
public:
    static int32 ForceRandomCarModel;
};

// Streaming status 1 == loaded (TERAMATI pattern).
static bool ModelLoaded(int32 model) {
    return CStreaming::ms_aInfoForModel[model].m_status == 1;
}
static CVector EntityPos(const CEntity* e) { return e->GetPosition(); }

// 0x3ADA7C
void CCarCtrl::GenerateEmergencyServicesCar() {
    if (!bAllowEmergencyServicesToBeCreated)
        return;
    if (CGangWars::GangWarFightingGoingOn())
        return;
    // Player wanted level (m_pPlayerData->m_WantedLevel +0x2C).
    void* playerData = At<void*>(FindPlayerPed(-1), 0x540);
    void* wanted = At<void*>(playerData, 0x0);
    if (At<int32>(wanted, 0x2C) > 3)
        return;
    if (CGame::currArea != 0)
        return;
    if (CTheZones::m_CurrLevel == 0)
        return;
    int32 total = NumRandomCars + NumLawEnforcerCars +
                  NumMissionCars + NumParkedCars +
                  NumAmbulancesOnDuty + NumFireTrucksOnDuty;
    if (total > MaxNumberOfCarsInUse)
        return;
    if (NumAmbulancesOnDuty == 0) {
        if (GetAccidentManager()->ComputeNoOfFreeAccidents() >= 2) {
            CAccident* accident =
                GetAccidentManager()->GetNearestFreeAccident(
                    FindPlayerCoors(-1), false);
            if (accident &&
                CStreaming::StreamAmbulanceAndMedic(true) &&
                CTimer::m_snTimeInMilliseconds >
                    LastTimeAmbulanceCreated + 30000) {
                CAutomobile* veh = GenerateOneEmergencyServicesCar(
                    CStreaming::GetDefaultAmbulanceModel(),
                    EntityPos(accident->m_pInjuredPed));
                if (veh) {
                    LastTimeAmbulanceCreated =
                        CTimer::m_snTimeInMilliseconds;
                    if (NumFireTrucksOnDuty != 0)
                        return;
                }
            }
        } else {
            CStreaming::StreamAmbulanceAndMedic(false);
        }
    }
    if (NumFireTrucksOnDuty != 0)
        return;
    if ((gFireManager.GetNumOfNonScriptFires() & 0xFFFF) >= 3) {
        CFire* fire = gFireManager.FindNearestFire(
            FindPlayerCoors(-1), true, true);
        if (!fire)
            return;
        if (!CStreaming::StreamFireEngineAndFireman(true))
            return;
        if (CTimer::m_snTimeInMilliseconds <=
            LastTimeFireTruckCreated + 35000)
            return;
        CAutomobile* veh = GenerateOneEmergencyServicesCar(
            CStreaming::GetDefaultFireEngineModel(), fire->m_vecPos);
        if (veh)
            LastTimeFireTruckCreated = CTimer::m_snTimeInMilliseconds;
    } else {
        CStreaming::StreamFireEngineAndFireman(false);
    }
}

// 0x3ADCD8. Model ids TERAMATI (427 Enforcer, 490 FBI Rancher,
// 432/433 Rhino/Barracks INFERENSI names).
int32 CCarCtrl::ChoosePoliceCarModel(uint32 bNoBikes) {
    if (FindPlayerWanted(-1)->AreSwatRequired() && ModelLoaded(427) &&
        ModelLoaded(285)) {
        int32 roll = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 3.0f);
        if (roll == 2)
            return 427;
        return CStreaming::GetDefaultCopCarModel(bNoBikes);
    }
    if (FindPlayerWanted(-1)->AreFbiRequired() && ModelLoaded(490) &&
        ModelLoaded(286))
        return 490;
    if (FindPlayerWanted(-1)->AreArmyRequired() && ModelLoaded(432) &&
        ModelLoaded(433) && ModelLoaded(287))
        return 432 + (rand() & 1);
    return CStreaming::GetDefaultCopCarModel(bNoBikes);
}

// 0x3ADDF8. *CarRating is left untouched on several -1 returns
// (quirk). Cheat indices 51/82 (names BELUM TERBUKTI).
int32 CCarCtrl::ChooseModel(int32* CarRating) {
    int32 total = static_cast<int32>(CPopCycle::m_NumDealers_Cars +
                                     CPopCycle::m_NumGangs_Cars +
                                     CPopCycle::m_NumCops_Cars +
                                     CPopCycle::m_NumOther_Cars);
    if (total < 1)
        return -1;
    if (CCheat::m_aCheatsActive[82]) {
        int32 roll = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 100.0f);
        if (roll != 0)
            return -1;
    }
    float r = static_cast<float>(rand()) * (1.0f / 2147483648.0f);
    bool cheat51 = CCheat::m_aCheatsActive[51] != 0;
    if (!cheat51 &&
        r < CPopCycle::m_NumDealers_Cars / static_cast<float>(total)) {
        *CarRating = 25;
        // m_CarGroups[28].aMembers[0] (offset 0x508, TERAMATI).
        int32 model = At<uint16>(CPopulation::m_CarGroups, 0x508);
        return ModelLoaded(model) ? model : -1;
    }
    if (cheat51 ||
        r < (CPopCycle::m_NumDealers_Cars +
             CPopCycle::m_NumGangs_Cars) /
                static_cast<float>(total)) {
        // Gang car.
        if (CPopulation::m_bDontCreateRandomGangMembers)
            return -1;
        uint8* zone = CPopCycle::m_pCurrZoneInfo;
        int32 gangTotal = 0;
        for (int32 i = 0; i < 10; i++)
            gangTotal += zone[i];
        if (gangTotal < 1)
            return -1;
        int32 n = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * static_cast<float>(gangTotal));
        int32 gang = 0;
        if (n > zone[0]) {
            n -= zone[0];
            gang = 1;
            while (n > zone[gang]) {
                n -= zone[gang];
                gang++;
            }
        }
        if (cheat51)
            gang = static_cast<int32>(
                static_cast<float>(rand() & 0xFFFF) *
                (1.0f / 65536.0f) * 9.0f);
        *CarRating = gang + 14;
        int32 model = CPopulation::PickGangCar(gang);
        if (model < 0)
            return -1;
        // Pick a random member of m_CarGroups[gang + 18]; 2000
        // entries retry forever, the first real member decides
        // (loaded -> that member, else the PickGangCar model).
        // The original's 10-try counter is dead code (TERAMATI).
        const uint8* group = CPopulation::m_CarGroups +
                             (gang + 18) * 0x2E;
        for (;;) {
            int32 idx = static_cast<int32>(
                static_cast<float>(rand() & 0xFFFF) *
                (1.0f / 65536.0f) * 23.0f);
            int32 member = At<uint16>(group, idx * 2);
            if (member == 2000)
                continue;
            return ModelLoaded(member) ? member : model;
        }
    }
    if (r < (CPopCycle::m_NumDealers_Cars +
             CPopCycle::m_NumGangs_Cars + CPopCycle::m_NumCops_Cars) /
                static_cast<float>(total)) {
        if (CPopulation::m_bDontCreateRandomCops)
            return -1;
        if (CGangWars::GangWarFightingGoingOn())
            return -1;
        *CarRating = 13;
        return ChoosePoliceCarModel(0);
    }
    *CarRating = 0;
    if (CTheScripts::ForceRandomCarModel != -1)
        return CTheScripts::ForceRandomCarModel;
    return CPopulation::m_AppropriateLoadedCars.PickRandomCar(true,
                                                              false);
}

// 0x3AE148
int32 CCarCtrl::ChooseBoatModel() {
    return CPopulation::m_LoadedBoats.PickLeastUsedModel(1);
}

// 0x3B02F0
int32 CCarCtrl::ChooseGangCarModel(int32 gang) {
    return CPopulation::PickGangCar(gang);
}

// ---- path/camera/task externals + shared helpers ----
// CPathNode (pathfind.h:263, size 0x28) / CCarPathLink (:343,
// size 0xE) / CPathFind (:387, size 0x4CA8): DWARF layouts.
struct CPathNode {
    CPathNode* pNext;     // 0x00
    CPathNode* pPrevious; // 0x08
    int16 CoorsX;         // 0x10, /8 = world units
    int16 CoorsY;         // 0x12
    int16 CoorsZ;         // 0x14
    int16 DistanceToTarget;   // 0x16
    int16 IndexAdjacentNodes; // 0x18
    CNodeAddress Address;     // 0x1A
    uint8 Width;              // 0x1E
    uint8 Group;              // 0x1F
    uint8 NumberAdjNodes : 4; // 0x20 low nibble (TERAMATI masks)
    uint8 OnDeadEnd : 1;
    uint8 SwitchedOff : 1;
    uint8 RoadBlock : 1;
    uint8 WaterNode : 1;
    uint8 Dummy : 2; // 0x21
    uint8 Speed : 2;
    uint8 InteriorNode : 1;
    uint8 DontWanderHere : 1;
    uint8 AlreadyFound : 1;
    uint8 SwitchedOffOriginal : 1;
    uint8 SpecialFunction : 4; // 0x22
    uint8 Density : 4;
    uint8 m_pad[5];
    CVector GetCoors() const {
        return CVector(CoorsX * 0.125f, CoorsY * 0.125f,
                       CoorsZ * 0.125f);
    }
};
VALIDATE_SIZE(CPathNode, 0x28);

struct CCarPathLink {
    int16 CoorsX; // 0x00, /8
    int16 CoorsY; // 0x02
    CNodeAddress Node1; // 0x04
    int8 DirXb;         // 0x08
    int8 DirYb;         // 0x09
    uint8 Width;        // 0x0A
    uint8 Dummy1 : 1;   // 0x0B
    uint8 TrafficLightsNode1HasMoreNeighbours : 1;
    uint8 LanesFro : 3;
    uint8 LanesTo : 3;
    uint8 m_pad0C[2];
    float OneWayLaneOffset();
    CVector GetCoors() const {
        return CVector(CoorsX * 0.125f, CoorsY * 0.125f, 0.0f);
    }
};
VALIDATE_SIZE(CCarPathLink, 0xE);

class CPathFind {
public:
    uint8 ColourGroups[8];            // 0x00
    CPathNode* apHashTable[512];      // 0x08
    CPathNode* pNodes[72];            // 0x1008
    CCarPathLink* pLinks[72];         // 0x1248
    CNodeAddress* pAdjacentNodes[72]; // 0x1488
    uint8* pAdjacentNodesDist[72];    // 0x16C8
    uint8* pAdjacentNodesFlags[72];   // 0x1908
    CLinkAddress* pAdjacentLinks[72]; // 0x1B48
    void* pTNodes[72];                // 0x1D88
    int32 NumNodes[72];               // 0x1FC8
    int32 NumNodesCarNodes[72];       // 0x20E8
    int32 NumNodesPedNodes[72];       // 0x2208
    int32 NumCarPathLinks[72];        // 0x2328
    int32 NumAdjNodesOnList[72];      // 0x2448
    int32 OldAdjNodeIndex[1024];      // 0x2568
    int32 NewAdjNodeIndex[1024];      // 0x3568
    int32 NodesOnListDuringPathfinding; // 0x4568
    uint32 InteriorID[8];             // 0x456C
    int32 NumNodeSwitches;            // 0x458C
    uint8 NodeSwitches[0x4C90 - 0x4590]; // 0x4590
    bool bActiveRequestForRegions;    // 0x4C90
    float RequestMinX, RequestMaxX, RequestMinY, RequestMaxY;
    CPathNode* GetNode(CNodeAddress addr) {
        return &pNodes[addr.Region][addr.Index];
    }
    CCarPathLink* GetLink(CLinkAddress addr) {
        return &pLinks[addr.Address >> 10][addr.Address & 0x3FF];
    }
    void DoPathSearch(uint8 a, CVector from, CNodeAddress fromNode,
                      CVector to, CNodeAddress* outNodes,
                      int16* outCount, int32 maxNodes, float* a8,
                      float a9, CNodeAddress* a10, float a11,
                      bool a12, CNodeAddress a13, bool a14, bool a15);
    void Find2NodesForCarCreation(CVector pos, CNodeAddress* a,
                                  CNodeAddress* b, bool c);
    CNodeAddress FindNodeClosestToCoors(CVector pos, uint8 a,
                                        float b, bool c, bool d,
                                        bool e, bool f, bool g);
    CNodeAddress FindNodeClosestToCoorsFavourDirection(
        CVector pos, uint8 a, float b, float c);
    bool ThisNodeWillLeadIntoADeadEnd(CPathNode* a, CPathNode* b);
    CLinkAddress FindLinkBetweenNodes(CNodeAddress a,
                                      CNodeAddress b);
    bool AreNodesLoadedForArea(float a, float b, float c, float d);
    int32 FindXRegionForCoors(float x);
    int32 FindYRegionForCoors(float y);
    float FindXCoorsForRegion(int32 region);
    float FindYCoorsForRegion(int32 region);
    void RemoveBadStartNode(CVector pos, CNodeAddress* node,
                            int16* count);
};
VALIDATE_SIZE(CPathFind, 0x4CA8);
extern CPathFind ThePaths;

class CCamera {
public:
    // Canonical size (Core/Camera.h VALIDATE_SIZE 0xDB0,
    // TERAMATI; was an unproven 0x1000); extern-only here,
    // defined in Camera.cpp (batch18 stub consistency).
    uint8 m_pad[0xDB0];
    bool IsSphereVisible(const CVector& pos, float radius);
    int32 GetLookDirection();
};
VALIDATE_SIZE(CCamera, 0xDB0);
extern CCamera TheCamera;

class CCarAI {
public:
    static bool CarHasReasonToStop(CVehicle* veh);
    static void AddPoliceCarOccupants(CVehicle* veh, bool a);
    static void AddAmbulanceOccupants(CVehicle* veh);
    static void AddFiretruckOccupants(CVehicle* veh);
    static void TellOccupantsToLeaveCar(CVehicle* veh);
    static int32 FindPoliceCarMissionForWantedLevel();
    static int32 FindPoliceBikeMissionForWantedLevel();
    static int32 FindPoliceBoatMissionForWantedLevel();
    static float FindPoliceCarSpeedForWantedLevel(CVehicle* veh);
};
class CTask {
public:
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr); // 0x5D7498
};
class CTaskComplexCarDriveWander : public CTask {
public:
    CTaskComplexCarDriveWander(CVehicle* veh, int32 a, float speed);
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 slot, bool a);
    CTask* GetActiveTask() const;
};
class CEvent {
public:
    virtual ~CEvent();
    uint8 m_pad[0x20];
};
class CEventAcquaintancePed : public CEvent {
public:
    CEventAcquaintancePed(CPed* ped);
    ~CEventAcquaintancePed() override;
};
class CEventGroup {
public:
    void Add(CEvent& event, bool a);
};

// Vehicle field offsets (DWARF): AutoPilot 0x4C0 (DrivingMode
// +0x29, Mission +0x2A, CruiseSpeed +0x40, SpeedMultiplier
// +0x44, pTargetEntity +0x90), flags 0x568, pDriver 0x5A0,
// pPassengers 0x5A8, m_nMaxPassengers 0x5EC, m_vehicleType
// 0x734, m_baseVehicleType 0x734-4=0x730 fSteer / 0x734 base.
static CVector& MoveSpeed(CVehicle* v) {
    return At<CVector>(v, 0x68);
}
static uint64& VehicleFlags(CVehicle* v) {
    return At<uint64>(v, 0x568);
}
static CPed* Driver(CVehicle* v) { return At<CPed*>(v, 0x5A0); }
static float ModelRadius(CVehicle* v) {
    void* info = CModelInfo::ms_modelInfoPtrs[v->m_nModelIndex];
    void* col = At<void*>(info, 0x30);
    return At<float>(col, 0x24);
}
// Vtable slot 54 (0x1B0): float f() — height above ground
// (name BELUM TERBUKTI, see Physical.h note).
static float Slot54(CVehicle* v) {
    void** vtable = At<void**>(v, 0);
    return reinterpret_cast<float (*)(CVehicle*)>(vtable[54])(v);
}
static void DeleteVehicle(CVehicle* v) {
    void** vtable = At<void**>(v, 0);
    reinterpret_cast<void (*)(CVehicle*)>(vtable[1])(v);
}
static void SetEntityPos(CEntity* e, const CVector& pos) {
    if (e->m_pMat) {
        e->m_pMat->tx = pos.x;
        e->m_pMat->ty = pos.y;
        e->m_pMat->tz = pos.z;
    } else {
        e->m_transform.m_translate = pos;
    }
}
static CVector ForwardVector(CVehicle* v) {
    if (v->m_pMat)
        return CVector(v->m_pMat->xy, v->m_pMat->yy, v->m_pMat->zy);
    float heading = v->m_transform.m_heading;
    return CVector(-sinf(heading), cosf(heading), 0.0f);
}
// Ground Z under pos: vertical line both ways, closer to pos.z
// wins; 1e9 when neither hits (TERAMATI pattern).
static float GroundHeight(const CVector& pos) {
    CColPoint colPoint;
    CEntity* entity = nullptr;
    float z = 1.0e9f;
    if (CWorld::ProcessVerticalLine(pos, 1000.0f, colPoint, entity,
                                    true, false, false, false,
                                    false, true, nullptr))
        z = colPoint.m_vecPosition.z;
    if (CWorld::ProcessVerticalLine(pos, -1000.0f, colPoint, entity,
                                    true, false, false, false,
                                    false, true, nullptr)) {
        float z2 = colPoint.m_vecPosition.z;
        if (fabsf(z2 - pos.z) < fabsf(z - pos.z))
            z = z2;
    }
    return z;
}
static bool AreaBlocked(const CVector& pos, float radius) {
    int16 count = 0;
    CWorld::FindObjectsKindaColliding(pos, radius, true, &count, 2,
                                      nullptr, false, false, true,
                                      true, false);
    return count != 0;
}
static void GiveDriverWanderTask(CVehicle* veh, float speed) {
    CPed* driver = Driver(veh);
    void* intelligence = At<void*>(driver, 0x538);
    CTask* task = new CTaskComplexCarDriveWander(veh, 0, speed);
    At<CTaskManager>(intelligence, 0x8).SetTask(task, 4, false);
}

// 0x3AEFB4
bool CCarCtrl::CreatePoliceChase(CVehicle* pLeader, int32 CarRating,
                                 CNodeAddress FromNode) {
    bool gangRating = static_cast<uint32>(CarRating - 14) < 11;
    if (!gangRating && CPopCycle::m_NumGangs_Cars != 0.0f) {
        int32 roll = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 4.0f);
        if (roll != 0)
            return false;
    }
    int32 model = ChoosePoliceCarModel(1);
    if (model < 0 || !ModelLoaded(model))
        return false;
    CVehicle* veh = GetNewVehicleDependingOnCarModel(model, 1);
    if (!veh)
        return false;
    CVector pos = ThePaths.GetNode(FromNode)->GetCoors();
    float groundZ = GroundHeight(pos);
    if (groundZ > 1.0e9f) {
        DeleteVehicle(veh);
        return false;
    }
    pos.z = groundZ + Slot54(veh);
    float radius = ModelRadius(pLeader);
    bool blocked;
    if (pLeader->GetIsOnScreen())
        blocked = AreaBlocked(pos, radius);
    else
        blocked = TheCamera.IsSphereVisible(pos, radius);
    if (blocked) {
        DeleteVehicle(veh);
        return false;
    }
    // Leader flees: status 3, DrivingMode 2, CruiseSpeed += 10,
    // flags bit 47, velocity along forward.
    At<uint8>(pLeader, 0x4E9) = 2;
    pLeader->SetStatus(3);
    uint8 cruise = At<uint8>(pLeader, 0x500) + 10;
    At<uint8>(pLeader, 0x500) = cruise;
    VehicleFlags(pLeader) |= 0x800000000000ULL;
    CVector forward = ForwardVector(pLeader);
    float speed = static_cast<float>(cruise) * 0.02f;
    MoveSpeed(pLeader) = CVector(forward.x * speed,
                                 forward.y * speed,
                                 forward.z * speed);
    SetUpDriverAndPassengersForVehicle(pLeader, CarRating, 2, true,
                                       true, 99);
    *veh->m_pMat = *pLeader->m_pMat;
    SetEntityPos(veh, pos);
    MoveSpeed(veh) = MoveSpeed(pLeader);
    veh->SetStatus(3);
    VehicleFlags(veh) |= 0x100000000ULL;
    veh->ChangeLawEnforcerState(1);
    CWorld::Add(veh);
    if (At<int32>(veh, 0x734) == 9)
        static_cast<CBike*>(veh)->PlaceOnRoadProperly();
    else
        static_cast<CAutomobile*>(veh)->PlaceOnRoadProperly();
    CCarAI::AddPoliceCarOccupants(veh, true);
    // Occupants of the leader hate... (flag bit 43 on ped +0x58C)
    auto markPed = [](CPed* ped) {
        At<uint64>(ped, 0x58C) |= 0x80000000000ULL;
    };
    markPed(Driver(pLeader));
    for (int32 i = 0; i < At<uint8>(pLeader, 0x5EC); i++) {
        CPed* passenger = At<CPed*>(pLeader, 0x5A8 + i * 8);
        if (passenger)
            markPed(passenger);
    }
    GiveDriverWanderTask(veh, 10.0f);
    {
        CEventAcquaintancePed event(Driver(pLeader));
        At<uint16>(&event, 0xE) = 0x451; // hate (INFERENSI)
        void* intelligence = At<void*>(Driver(veh), 0x538);
        At<CEventGroup>(intelligence, 0xC8).Add(event, false);
    }
    At<int16>(veh, 0x618) = 255; // ExtendedRemovalRange
    VehicleFlags(veh) |= 0x4000000000ULL;
    return true;
}

// 0x3AF450
bool CCarCtrl::CreateConvoy(CVehicle* pLeader, int32 CarRating) {
    int32 roll = static_cast<int32>(
        static_cast<float>(rand() & 0xFFFF) * (1.0f / 65536.0f) *
        100.0f);
    int32 count = roll >= 51 ? 3 : 2;
    float spacing = ModelRadius(pLeader) * 2.0f + 2.5f;
    At<uint16>(pLeader, 0x59E) = pLeader->RandomSeed;
    bool created = false;
    CVehicle* previous = pLeader;
    for (int32 i = 0; i < count; i++) {
        CVehicle* veh = GetNewVehicleDependingOnCarModel(
            pLeader->m_nModelIndex, 1);
        if (!veh)
            continue;
        CVector forward = ForwardVector(pLeader);
        CVector pos = EntityPos(pLeader);
        float dist = spacing * static_cast<float>(i + 1);
        pos = CVector(pos.x - forward.x * dist,
                      pos.y - forward.y * dist,
                      pos.z - forward.z * dist);
        float groundZ = GroundHeight(pos);
        if (groundZ > 1.0e9f) {
            DeleteVehicle(veh);
            continue;
        }
        pos.z = groundZ + Slot54(veh);
        if (AreaBlocked(pos, ModelRadius(pLeader))) {
            DeleteVehicle(veh);
            continue;
        }
        if (!created) {
            pLeader->SetStatus(3);
            At<uint8>(pLeader, 0x4E9) = 2;
            float speed =
                static_cast<float>(At<uint8>(pLeader, 0x500)) *
                0.02f;
            MoveSpeed(pLeader) = CVector(forward.x * speed,
                                         forward.y * speed,
                                         forward.z * speed);
        }
        *veh->m_pMat = *pLeader->m_pMat;
        SetEntityPos(veh, pos);
        MoveSpeed(veh) = MoveSpeed(pLeader);
        VehicleFlags(veh) |= 0x8000000ULL; // bPartOfConvoy
        veh->SetStatus(pLeader->GetStatus());
        CWorld::Add(veh);
        int32 type = At<int32>(veh, 0x734);
        if (type == 0)
            static_cast<CAutomobile*>(veh)->PlaceOnRoadProperly();
        else if (type == 9)
            static_cast<CBike*>(veh)->PlaceOnRoadProperly();
        SetUpDriverAndPassengersForVehicle(veh, CarRating, 0, true,
                                           false, 99);
        GiveDriverWanderTask(veh, 10.0f);
        At<uint8>(veh, 0x500) = At<uint8>(pLeader, 0x500);
        float mult = At<float>(pLeader, 0x4F8) -
                     static_cast<float>(i);
        At<float>(veh, 0x4F8) = mult > 0.0f ? mult : 0.0f;
        At<uint8>(veh, 0x4E9) = At<uint8>(pLeader, 0x4E9);
        At<uint8>(veh, 0x4EA) = At<uint8>(pLeader, 0x4EA);
        veh->RandomSeed = pLeader->RandomSeed;
        At<uint16>(veh, 0x59E) = At<uint16>(pLeader, 0x59E);
        At<CVehicle*>(veh, 0x550) = previous;
        previous->RegisterReference(
            reinterpret_cast<CEntity**>(&At<CVehicle*>(veh, 0x550)));
        previous = veh;
        created = true;
    }
    return created;
}

// ---- externals for setup/script batch ----
extern uint16 MI_GANG_SMOKE;
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char* name);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 a);
};
// CTheScripts name already used above for ForceRandomCarModel;
// the rest is reached through asm labels.
void ClearSpaceForMissionEntity(const CVector& pos, CEntity* entity)
    asm("_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity");
extern CMissionCleanup TheScriptsMissionCleanUp
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern void* PoolsVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
// Pool handle: index<<8 | flag byte (TERAMATI magic division by
// the 0xC68 object stride).
static int32 VehiclePoolHandle(CVehicle* veh) {
    void* pool = PoolsVehiclePool;
    char* objects = At<char*>(pool, 0x0);
    uint8* flags = At<uint8*>(pool, 0x8);
    int32 index = static_cast<int32>(
        (reinterpret_cast<char*>(veh) - objects) / 0xC68);
    return (index << 8) | flags[index];
}

// 0x3AF8B8
void CCarCtrl::SetUpDriverAndPassengersForVehicle(
    CVehicle* pNewVehicle, int32 CarRating, int32 MinPassengers,
    bool bMustBeMale, bool bCriminal, int32 MaxPassengers) {
    pNewVehicle->SetUpDriver(CarRating, bMustBeMale, bCriminal);
    bool gangRating = static_cast<uint32>(CarRating - 14) <= 9;
    if (gangRating && (rand() & 1))
        Driver(pNewVehicle)->GiveObjectToPedToHold(MI_GANG_SMOKE, 1);
    int32 maxPass = At<uint8>(pNewVehicle, 0x5EC);
    if (MaxPassengers > maxPass)
        MaxPassengers = maxPass;
    int32 numPassengers = MinPassengers;
    for (int32 i = MinPassengers; i < MaxPassengers; i++) {
        if (static_cast<float>(rand()) * (1.0f / 2147483648.0f) <
            0.125f)
            numPassengers++;
    }
    if (numPassengers > MaxPassengers)
        numPassengers = MaxPassengers;
    if (CModelInfo::IsCarModel(pNewVehicle->m_nModelIndex)) {
        // "van" animation group forces exactly 1 passenger.
        int32 vanBlock = CAnimManager::GetAnimationBlockIndex("van");
        void* info =
            CModelInfo::ms_modelInfoPtrs[pNewVehicle->m_nModelIndex];
        void** vtable = At<void**>(info, 0);
        int32 block = reinterpret_cast<int32 (*)(void*)>(
            vtable[15])(info);
        if (block == vanBlock)
            numPassengers = numPassengers < 1 ? numPassengers + 1 : 1;
    }
    for (int32 seat = 0; seat < numPassengers; seat++) {
        CPed* passenger = pNewVehicle->SetupPassenger(
            seat, CarRating, bMustBeMale, bCriminal);
        if (!passenger)
            continue;
        passenger->UpdateStatEnteringVehicle();
        if (gangRating && (rand() & 1))
            passenger->GiveObjectToPedToHold(MI_GANG_SMOKE, 1);
    }
}

// 0x3AFA70. Boat and non-boat paths set different AutoPilot
// defaults (TERAMATI); kept separate.
CVehicle* CCarCtrl::CreateCarForScript(int32 ModelIndex,
                                       CVector vecPosition,
                                       uint8 bAddToMissionCleanup) {
    bool isBoat = CModelInfo::IsBoatModel(ModelIndex);
    CVehicle* veh = isBoat
                        ? static_cast<CVehicle*>(
                              new CBoat(ModelIndex, 2))
                        : GetNewVehicleDependingOnCarModel(ModelIndex,
                                                           2);
    if (vecPosition.z <= -100.0f)
        vecPosition.z =
            CWorld::FindGroundZForCoord(vecPosition.x, vecPosition.y);
    vecPosition.z += veh->GetDistanceFromCentreOfMassToBaseOfModel();
    SetEntityPos(veh, vecPosition);
    if (!isBoat && !bAddToMissionCleanup) {
        int32 type = At<int32>(veh, 0x734);
        if (type == 9)
            static_cast<CBike*>(veh)->PlaceOnRoadProperly();
        else if (type == 0)
            static_cast<CAutomobile*>(veh)->PlaceOnRoadProperly();
    }
    if (!isBoat && At<int32>(veh, 0x734) == 6)
        At<uint16>(veh, 0x770) |= 0x100; // train door flag?
    ClearSpaceForMissionEntity(vecPosition, veh);
    veh->SetStatus(4);
    if (isBoat) {
        VehicleFlags(veh) =
            (VehicleFlags(veh) & ~0x6ULL) | 0x8ULL;
        JoinCarWithRoadSystem(veh);
        At<int16>(veh, 0x4EA) = 0; // DrivingMode + Mission
        At<float>(veh, 0x4F8) = 20.0f;
        At<uint8>(veh, 0x500) = 20;
    } else {
        VehicleFlags(veh) |= 0x8ULL;
        JoinCarWithRoadSystem(veh);
        At<uint8>(veh, 0x4EB) = 0; // Mission
        At<float>(veh, 0x4F8) = 13.0f;
        At<uint8>(veh, 0x500) = 13;
        At<int32>(veh, 0x4E7) = 0;
        VehicleFlags(veh) =
            (VehicleFlags(veh) & ~0x20010ULL) | 0x20000ULL;
    }
    if (bAddToMissionCleanup) {
        At<uint64>(veh, 0x28) |= 0x40000ULL;
        At<uint16>(veh, 0x50B) |= 0x100;
        CWorld::Add(veh);
        TheScriptsMissionCleanUp.AddEntityToList(
            VehiclePoolHandle(veh), 1);
    } else {
        if (isBoat)
            At<uint16>(veh, 0x50B) |= 0x100;
        CWorld::Add(veh);
    }
    if (!isBoat) {
        int32 vehicleType = At<int32>(veh, 0x738);
        bool skip = vehicleType >= 0 && vehicleType <= 6 &&
                    ((1 << vehicleType) & 0x58) != 0;
        if (!skip)
            At<uint16>(veh, 0x50B) |= 0x100;
    }
    return veh;
}

// ---- externals for join/coords batch ----
class CStuckCarCheck {
public:
    void ClearStuckFlagForCar(int32 handle);
};
extern CStuckCarCheck TheScriptsStuckCars
    asm("_ZN11CTheScripts9StuckCarsE");
static int16 PopulationNumCarsInGroup(int32 group) {
    extern int16 m_nNumCarsInGroupArr[]
        asm("_ZN11CPopulation17m_nNumCarsInGroupE");
    return m_nNumCarsInGroupArr[group];
}

// 0x3AFDD8. Dereferences m_pMat for the forward vector with no
// null check (quirk; a matrix-less vehicle crashes here).
void CCarCtrl::JoinCarWithRoadSystem(CVehicle* pVehicle) {
    At<uint16>(pVehicle, 0x4C8) = 0xFFFF; // VeryOldNode.Region
    At<uint16>(pVehicle, 0x4C0) = 0xFFFF; // OldNode.Region
    At<uint16>(pVehicle, 0x4C4) = 0xFFFF; // NewNode.Region
    At<uint16>(pVehicle, 0x4D4) = 0xFFFF; // OldLink
    At<uint16>(pVehicle, 0x4D8) = 0xFFFF; // VeryOldLink
    At<uint16>(pVehicle, 0x4D6) = 0xFFFF; // NewLink
    At<int16>(pVehicle, 0x548) = 0;       // NumPathNodes
    CVector pos = EntityPos(pVehicle);
    float forwardX = pVehicle->m_pMat->xy;
    float forwardY = pVehicle->m_pMat->yy;
    CNodeAddress node = ThePaths.FindNodeClosestToCoorsFavourDirection(
        pos, 0, forwardX, forwardY);
    if (node.IsEmpty() || !ThePaths.pNodes[node.Region])
        return;
    CPathNode* pathNode = ThePaths.GetNode(node);
    int32 numAdj = pathNode->NumberAdjNodes;
    if (numAdj == 0)
        return;
    CNodeAddress closest;
    closest.SetEmpty();
    float closestDist = 999999.875f;
    for (int32 i = 0; i < numAdj; i++) {
        CNodeAddress adj =
            ThePaths.pAdjacentNodes[node.Region]
                                   [pathNode->IndexAdjacentNodes + i];
        if (!ThePaths.pNodes[adj.Region])
            continue;
        CVector adjCoors = ThePaths.GetNode(adj)->GetCoors();
        CVector nodeCoors = pathNode->GetCoors();
        float dx = adjCoors.x - nodeCoors.x;
        float dy = adjCoors.y - nodeCoors.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < closestDist) {
            closestDist = dist;
            closest = adj;
        }
    }
    if (closest.IsEmpty())
        return;
    CVector nodeCoors = pathNode->GetCoors();
    CVector closestCoors = ThePaths.GetNode(closest)->GetCoors();
    float fx = (forwardY == 0.0f && forwardX == 0.0f) ? 1.0f
                                                       : forwardX;
    float dot = fx * (closestCoors.x - nodeCoors.x) +
                forwardY * (closestCoors.y - nodeCoors.y);
    CNodeAddress oldNode = dot < 0.0f ? closest : node;
    CNodeAddress newNode = dot < 0.0f ? node : closest;
    At<uint16>(pVehicle, 0x4C8) = 0xFFFF;
    At<CNodeAddress>(pVehicle, 0x4C0) = oldNode;
    At<CNodeAddress>(pVehicle, 0x4C4) = newNode;
    FindLinksToGoWithTheseNodes(pVehicle);
    At<int16>(pVehicle, 0x4E7) = 0; // OldLane/NewLane
}

// 0x3B0000
void CCarCtrl::SetCoordsOfScriptCar(CVehicle* pVehicle, float NewX,
                                    float NewY, float NewZ,
                                    uint8 bClearCarOrientation,
                                    uint8 bAddOffset) {
    int32 handle = VehiclePoolHandle(pVehicle);
    if (NewZ <= -100.0f)
        NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
    if (bAddOffset)
        NewZ += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
    void** vtable = At<void**>(pVehicle, 0);
    // Slot 5: SetIsStatic(false); slot 15: Teleport.
    reinterpret_cast<void (*)(CVehicle*, bool)>(vtable[5])(pVehicle,
                                                           false);
    TheScriptsStuckCars.ClearStuckFlagForCar(handle);
    reinterpret_cast<void (*)(CVehicle*, CVector, uint8)>(
        vtable[15])(pVehicle, CVector(NewX, NewY, NewZ),
                    bClearCarOrientation);
    int32 type = At<int32>(pVehicle, 0x734);
    CVector pos(NewX, NewY, NewZ);
    if (type == 5) {
        ClearSpaceForMissionEntity(pos, pVehicle);
    } else {
        if (type == 11 || type == 0)
            static_cast<CAutomobile*>(pVehicle)
                ->PlaceOnRoadProperly();
        else if (type == 9)
            static_cast<CBike*>(pVehicle)->PlaceOnRoadProperly();
        ClearSpaceForMissionEntity(pos, pVehicle);
        JoinCarWithRoadAccordingToMission(pVehicle);
    }
    At<uint8>(pVehicle, 0x4EB) = 0; // Mission
}

// 0x3B016C. DrivingMode switch (jump table TERAMATI).
void CCarCtrl::JoinCarWithRoadAccordingToMission(CVehicle* pVehicle) {
    int32 mode = At<int8>(pVehicle, 0x4EA);
    bool isBoat = At<int32>(pVehicle, 0x738) == 5;
    switch (mode) {
    case 0: case 1: case 7: case 10: case 11: case 34: case 45:
    case 46: case 49: case 50:
        JoinCarWithRoadSystem(pVehicle);
        break;
    case 2: case 3: case 4: case 5: case 6: case 21: case 24:
    case 25: case 26: case 43: case 44: case 64:
        JoinCarWithRoadSystemGotoCoors(pVehicle,
                                       FindPlayerCoors(-1), false,
                                       isBoat);
        break;
    case 8: case 9: case 12: case 13: case 14: case 33:
        JoinCarWithRoadSystemGotoCoors(
            pVehicle, At<CVector>(pVehicle, 0x51C), false, isBoat);
        break;
    case 15: case 16: case 17: case 18: case 19: case 27:
    case 28: case 29: case 30: case 31: case 32: case 52:
    case 53: case 54: case 55: case 60: case 61: case 65:
    case 66: case 67: case 68: {
        CEntity* target = At<CEntity*>(pVehicle, 0x550);
        if (target)
            JoinCarWithRoadSystemGotoCoors(
                pVehicle, EntityPos(target), false, isBoat);
        break;
    }
    default:
        break;
    }
}

// 0x3B0240. Returns a not-yet-loaded model to stream in; -1
// after 16 loaded picks (TERAMATI loop bound).
int32 CCarCtrl::ChooseCarModelToLoad(int32 CarGroup) {
    const uint8* group = CPopulation::m_CarGroups + CarGroup * 0x2E;
    int32 count = PopulationNumCarsInGroup(CarGroup);
    for (int32 tries = 0; tries < 16; tries++) {
        int32 idx = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * static_cast<float>(count));
        int32 model = At<uint16>(group, idx * 2);
        if (!ModelLoaded(model))
            return model;
    }
    return -1;
}

// ---- externals for removal batch ----
class CRoadBlocks {
public:
    static void GenerateRoadBlockPedsForCar(CVehicle* veh,
                                            int32 position,
                                            ePedType pedType); // 0x3EEAF0
};
class CCranes {
public:
    static bool IsThisCarBeingTargettedByAnyCrane(CVehicle* veh);
};
class CTrafficLights {
public:
    static bool ShouldCarStopForLight(CVehicle* veh, bool a);
    static bool ShouldCarStopForBridge(CVehicle* veh);
};
class CGarages {
public:
    static bool IsPointWithinHideOutGarage(CVector& pos);
};
struct RpClump;
class CVisibilityPlugins {
public:
    static int32 GetClumpAlpha(RpClump* clump); // 0x6FA290
};
class CDebug {
public:
    static void DebugLog(const char* fmt, ...);
};
static void DeleteFromWorld(CVehicle* veh) {
    CWorld::Remove(veh);
    DeleteVehicle(veh);
}
static float Dist2D(CVector a, CVector b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// 0x3B02F4
void CCarCtrl::RemoveDistantCars() {
    void* pool = PoolsVehiclePool;
    int32 size = At<int32>(pool, 0x10);
    char* objects = At<char*>(pool, 0x0);
    int8* flags = At<int8*>(pool, 0x8);
    for (int32 i = size - 1; i >= 0; i--) {
        if (flags[i] < 0)
            continue;
        CVehicle* veh =
            reinterpret_cast<CVehicle*>(objects + i * 0xC68);
        PossiblyRemoveVehicle(veh);
        if (!(At<uint8>(veh, 0x56A) & 0x10))
            continue; // bCreateRoadBlockPeds
        CVector centre = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
        if (Dist2D(EntityPos(veh), centre) >= 75.5f)
            continue;
        CRoadBlocks::GenerateRoadBlockPedsForCar(
            veh, At<uint8>(veh, 0x61F),
            static_cast<ePedType>(
                veh->IsLawEnforcementVehicle() ? 6 : 7));
        VehicleFlags(veh) &= ~(1ULL << 20);
    }
}

// 0x3B0410. Three removal routes (distant / stuck ghost /
// wrecked) sharing the delete tail; order TERAMATI.
void CCarCtrl::PossiblyRemoveVehicle(CVehicle* pVehicle) {
    if (At<uint8>(pVehicle, 0x5E9) != 0)
        return; // peds getting in
    uint64 flags = VehicleFlags(pVehicle);
    if ((flags & (1ULL << 27)) && At<void*>(pVehicle, 0x550))
        return; // convoy follower with target
    uint32 now = CTimer::m_snTimeInMilliseconds;
    int32 status = pVehicle->GetStatus();
    bool locked = flags & (1ULL << 3);
    if (!locked && pVehicle->CanBeDeleted() &&
        !CCranes::IsThisCarBeingTargettedByAnyCrane(pVehicle)) {
        if (At<uint8>(pVehicle, 0x56A) & 0x4) { // bFadeOut
            if (CVisibilityPlugins::GetClumpAlpha(
                    reinterpret_cast<RpClump*>(
                        pVehicle->m_pRwObject)) == 0) {
                DeleteFromWorld(pVehicle);
                return;
            }
        }
        CVector centre =
            FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
        float dist = Dist2D(EntityPos(pVehicle), centre);
        float range;
        bool smallRange = false;
        if (!pVehicle->GetIsOnScreen()) {
            int32 cam = At<uint8>(&TheCamera, 0x5F);
            char* camBase =
                reinterpret_cast<char*>(&TheCamera) + cam * 0x228;
            if (!camBase[0x180] && !camBase[0x181] &&
                camBase[0x17F] && TheCamera.GetLookDirection() == 0 &&
                At<uint8>(pVehicle, 0x610) != 3 &&
                pVehicle->m_nModelIndex != 407 &&
                pVehicle->m_nModelIndex != 416 &&
                !(flags & 0x02000001ULL) &&
                !(flags & (1ULL << 38)) &&
                now >= At<uint32>(pVehicle, 0x658))
                smallRange = true;
        }
        if (smallRange) {
            range = 45.0f;
        } else {
            range = At<float>(&TheCamera, 0xF8) * 170.0f;
            if (At<float>(&TheCamera, 0x988) < -0.9f)
                range = 70.0f;
        }
        float extRange = static_cast<float>(
            At<int16>(pVehicle, 0x618));
        if (extRange < 170.0f)
            extRange = 170.0f;
        range *= extRange / 170.0f;
        if (dist > range && At<uint8>(pVehicle, 0x4EA) != 59) {
            CVector pos = EntityPos(pVehicle);
            if (!CGarages::IsPointWithinHideOutGarage(pos)) {
                if (IsThisVehicleInteresting(pVehicle)) {
                    At<uint8>(pVehicle, 0xE8) = 10;
                    return;
                }
                if (!pVehicle->GetIsOnScreen()) {
                    DeleteFromWorld(pVehicle);
                    return;
                }
                VehicleFlags(pVehicle) |= 0x40000ULL; // fade out
                return;
            }
        }
        if (status == 2) {
            float upZ = pVehicle->m_pMat->zx;
            if (fabsf(upZ) < 0.74f) {
                DeleteFromWorld(pVehicle);
                return;
            }
        }
        if (status == 5 || status == 3) {
            int32 type = At<int32>(pVehicle, 0x738);
            if ((type == 3 || type == 4) &&
                (At<uint8>(pVehicle, 0x28) & 0x10)) {
                DeleteFromWorld(pVehicle);
                CDebug::DebugLog("Removed heli/plane"); // string
                // at 0x73F230 not read; BELUM TERBUKTI
                return;
            }
        }
        // fall through to the stuck/wrecked checks below
    }
    int32 type = At<int32>(pVehicle, 0x738);
    bool stuckCandidate =
        !(type >= 3 && type <= 5) && At<uint8>(pVehicle, 0x4EB) != 12 &&
        (status == 2 ||
         (status == 3 &&
          (At<uint8>(pVehicle, 0x4E9) | 4) == 4));
    if (stuckCandidate &&
        now - At<uint32>(pVehicle, 0x4E0) >= 5001 &&
        At<uint32>(pVehicle, 0x658) == 0 &&
        !pVehicle->GetIsOnScreen()) {
        CVector centre =
            FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
        CVector pos = EntityPos(pVehicle);
        if (Dist2D(pos, centre) > 22.0f &&
            !IsThisVehicleInteresting(pVehicle) && !locked &&
            pVehicle->CanBeDeleted() &&
            !CTrafficLights::ShouldCarStopForLight(pVehicle, true) &&
            !CTrafficLights::ShouldCarStopForBridge(pVehicle) &&
            !CGarages::IsPointWithinHideOutGarage(pos)) {
            DeleteFromWorld(pVehicle);
            return;
        }
    }
    if (status == 5) {
        uint32 timeOfDeath = At<uint32>(pVehicle, 0x660);
        if (timeOfDeath != 0 && now > timeOfDeath + 60000 &&
            now > At<uint32>(pVehicle, 0x658) &&
            !pVehicle->GetIsOnScreen()) {
            CVector centre =
                FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
            CVector pos = EntityPos(pVehicle);
            float dx = pos.x - centre.x;
            float dy = pos.y - centre.y;
            float dz = pos.z - centre.z;
            if (dx * dx + dy * dy + dz * dz > 42.25f &&
                !CGarages::IsPointWithinHideOutGarage(pos))
                DeleteFromWorld(pVehicle);
        }
    }
}

// 0x3B0FE8. Link region = Address >> 10 (TERAMATI).
bool CCarCtrl::StopCarIfNodesAreInvalid(CVehicle* pVehicle) {
    auto linkValid = [](uint16 addr) {
        return addr != 0xFFFF &&
               ThePaths.pNodes[(addr >> 10) & 0x3F] != nullptr;
    };
    auto nodeValid = [](int16 region) {
        return region != -1 &&
               ThePaths.pNodes[static_cast<uint16>(region)] != nullptr;
    };
    if (linkValid(At<uint16>(pVehicle, 0x4D4)) &&
        linkValid(At<uint16>(pVehicle, 0x4D6)) &&
        nodeValid(At<int16>(pVehicle, 0x4C0)) &&
        nodeValid(At<int16>(pVehicle, 0x4C4)))
        return false;
    At<uint16>(pVehicle, 0x50B) |= 0x100; // bWaitForValidNodes
    return true;
}

// 0x3BED30
void CCarCtrl::ClearInterestingVehicleList() {
    apCarsToKeep[0] = nullptr;
    apCarsToKeep[1] = nullptr;
}

// 0x3BED00
void CCarCtrl::RemoveFromInterestingVehicleList(CVehicle* pVehicle) {
    if (apCarsToKeep[0] == pVehicle)
        apCarsToKeep[0] = nullptr;
    if (apCarsToKeep[1] == pVehicle)
        apCarsToKeep[1] = nullptr;
}

// 0x3B0B64
uint8 CCarCtrl::IsThisVehicleInteresting(CVehicle* pVehicle) {
    return apCarsToKeep[0] == pVehicle ||
           apCarsToKeep[1] == pVehicle;
}

// 0x3BEDE4. Always true on mobile (TERAMATI).
uint8 CCarCtrl::IsThisVehicleOnRadar(CVehicle* pVehicle,
                                     int32* pColourCode) {
    uint64 flags = VehicleFlags(pVehicle);
    if (flags & 0x1)
        *pColourCode = 2;
    else
        *pColourCode = static_cast<int32>(((flags >> 2) & 2) | 1);
    return 1;
}

// ---- externals for rails batch ----
class CAutoPilot {
public:
    void ModifySpeed(float speed);
    void RemoveOnePathNode();
};
class CCurves {
public:
    static void CalcCurvePoint(const CVector& a, const CVector& b,
                               const CVector& c, const CVector& d,
                               float perc, int32 time,
                               CVector& point, CVector& tangent);
};
class CColLine;
class CColSphere;
class CCollision {
public:
    static bool ProcessLineSphere(const CColLine& line,
                                  const CColSphere& sphere,
                                  CColPoint& colPoint,
                                  float& dist); // 0x39D8E8
    static bool IsStoredPolyStillValidVerticalLine(
        const CVector& pos, float distZ, CColPoint& colPoint,
        CStoredCollPoly* storedPoly); // 0x39F5C0
};
static CAutoPilot& AutoPilot(CVehicle* veh) {
    return At<CAutoPilot>(veh, 0x4C0);
}
static CCarPathLink* GetLink(uint16 addr) {
    return ThePaths.pLinks[(addr >> 10) & 0x3F] +
           (addr & 0x3FF);
}

// 0x3B1090. Recomputed every 4th frame (staggered by seed).
void CCarCtrl::SlowCarOnRailsDownForTrafficAndLights(
    CVehicle* pVehicle) {
    float targetSpeed;
    if ((CTimer::m_FrameCounter + pVehicle->RandomSeed) & 3) {
        targetSpeed = At<float>(pVehicle, 0x4FC);
    } else if (CTrafficLights::ShouldCarStopForLight(pVehicle,
                                                     false) ||
               CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
        CCarAI::CarHasReasonToStop(pVehicle);
        targetSpeed = 0.0f;
        At<float>(pVehicle, 0x4FC) = targetSpeed;
    } else {
        targetSpeed =
            FindMaximumSpeedForThisCarInTraffic(pVehicle);
        At<float>(pVehicle, 0x4FC) = targetSpeed;
    }
    float speed = At<float>(pVehicle, 0x4F8); // SpeedMultiplier
    if (targetSpeed < speed) {
        if (speed == 0.0f)
            return;
        if (speed < 0.1f)
            AutoPilot(pVehicle).ModifySpeed(0.0f);
        else
            AutoPilot(pVehicle).ModifySpeed(
                fmaxf(speed - 0.7f * CTimer::ms_fTimeStep,
                      targetSpeed));
    } else if (targetSpeed > speed) {
        AutoPilot(pVehicle).ModifySpeed(
            fminf(speed + 0.05f * CTimer::ms_fTimeStep,
                  targetSpeed));
    }
}

// 0x3B1188
bool CCarCtrl::PickNextNodeAccordingStrategy(CVehicle* pVehicle) {
    CNodeAddress newNode = At<CNodeAddress>(pVehicle, 0x4C4);
    CPathNode* node = ThePaths.GetNode(newNode);
    int32 speed = (At<uint16>(node, 0x20) >> 12) & 3;
    int32 density = At<uint8>(node, 0x22) & 0xE0;
    At<int8>(pVehicle, 0x501) =
        density == 0x80 ? -1 : static_cast<int8>(speed);
    switch (At<int8>(pVehicle, 0x4EA)) {
    case 2: case 4: case 43:
        return PickNextNodeToChaseCar(
            pVehicle, FindPlayerCoors(-1).x, FindPlayerCoors(-1).y,
            FindPlayerCoors(-1).z, FindPlayerVehicle(-1, false));
    case 8: case 12:
        return PickNextNodeToFollowPath(pVehicle);
    case 15: case 17: case 52: case 54: case 61: case 65:
    case 66: case 67: case 68: {
        CVector target =
            EntityPos(At<CEntity*>(pVehicle, 0x550));
        return PickNextNodeToChaseCar(pVehicle, target.x, target.y,
                                      target.z, nullptr);
    }
    default:
        PickNextNodeRandomly(pVehicle);
        return 0;
    }
}

// 0x3B0B88
void CCarCtrl::UpdateCarOnRails(CVehicle* pVehicle) {
    bool invalid = StopCarIfNodesAreInvalid(pVehicle);
    if (invalid || (At<uint16>(pVehicle, 0x50B) & 0x100))
        return;
    int32 mission = At<int8>(pVehicle, 0x4EB);
    if (mission == 24 || mission == 1) {
        MoveSpeed(pVehicle) = CVector(0.0f, 0.0f, 0.0f);
        AutoPilot(pVehicle).ModifySpeed(0.0f);
        uint32 now = CTimer::m_snTimeInMilliseconds;
        if (now > At<uint32>(pVehicle, 0x4EC)) {
            At<uint8>(pVehicle, 0x4EB) = 0;
            At<uint32>(pVehicle, 0x4DC) = now;
            At<uint32>(pVehicle, 0x4E0) = now;
        }
        return;
    }
    if (mission == 12) {
        MoveSpeed(pVehicle) = CVector(0.0f, 0.0f, 0.0f);
        AutoPilot(pVehicle).ModifySpeed(0.0f);
        return;
    }
    SlowCarOnRailsDownForTrafficAndLights(pVehicle);
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now >= At<uint32>(pVehicle, 0x4CC) +
                   At<uint32>(pVehicle, 0x4D0))
        PickNextNodeAccordingStrategy(pVehicle);
    if (pVehicle->GetStatus() == 3)
        return;
    float perc = static_cast<float>(
                     now - At<uint32>(pVehicle, 0x4CC)) /
                 static_cast<float>(At<int32>(pVehicle, 0x4D0));
    uint16 oldLinkAddr = At<uint16>(pVehicle, 0x4D4);
    uint16 newLinkAddr = At<uint16>(pVehicle, 0x4D6);
    CCarPathLink* oldLink = GetLink(oldLinkAddr);
    CCarPathLink* newLink = GetLink(newLinkAddr);
    float invertOld = At<int8>(pVehicle, 0x4E5);
    float invertNew = At<int8>(pVehicle, 0x4E6);
    CVector dirOld(oldLink->DirXb * 0.01f * invertOld,
                   oldLink->DirYb * 0.01f * invertOld, 0.0f);
    CVector dirNew(newLink->DirXb * 0.01f * invertNew,
                   newLink->DirYb * 0.01f * invertNew, 0.0f);
    float laneOld = (oldLink->OneWayLaneOffset() +
                     At<int8>(pVehicle, 0x4E7)) *
                    5.4f;
    float laneNew = (newLink->OneWayLaneOffset() +
                     At<int8>(pVehicle, 0x4E8)) *
                    5.4f;
    if (At<int32>(pVehicle, 0x738) == 10) {
        laneOld += 1.458f;
        laneNew += 1.458f;
    }
    uint16 seed = pVehicle->RandomSeed;
    dirOld.x += (((oldLinkAddr + seed) & 7) - 3) * 0.009f;
    dirOld.y += ((((oldLinkAddr + seed) >> 3) & 7) - 3) * 0.009f;
    dirNew.x += (((newLinkAddr + seed) & 7) - 3) * 0.009f;
    dirNew.y += ((((newLinkAddr + seed) >> 3) & 7) - 3) * 0.009f;
    dirOld.Normalise();
    dirNew.Normalise();
    // Note the negated Y term (TERAMATI).
    CVector pointOld(oldLink->CoorsX * 0.125f + dirOld.y * laneOld,
                     dirOld.x * laneOld - oldLink->CoorsY * 0.125f,
                     0.0f);
    CVector pointNew(newLink->CoorsX * 0.125f + dirNew.y * laneNew,
                     dirNew.x * laneNew - newLink->CoorsY * 0.125f,
                     0.0f);
    CVector point, tangent;
    CCurves::CalcCurvePoint(pointOld, dirOld, pointNew, dirNew,
                            perc, At<int32>(pVehicle, 0x4D0), point,
                            tangent);
    point.z = 15.0f;
    DragCarToPoint(pVehicle, &point);
    tangent.x /= 60.0f; tangent.y /= 60.0f; tangent.z /= 60.0f;
    if (oldLinkAddr != newLinkAddr)
        MoveSpeed(pVehicle) = tangent;
}

// 0x3B12C8. Places the ghost car at the curve point, sampling
// ground height at front and rear.
void CCarCtrl::DragCarToPoint(CVehicle* pVehicle,
                              CVector* pPoint) {
    void* colModel =
        At<void*>(CModelInfo::ms_modelInfoPtrs
                      [pVehicle->m_nModelIndex],
                  0x30);
    float length = (At<float>(colModel, 0x10) -
                    At<float>(colModel, 0x4)) *
                   0.95f;
    float range = At<int8>(pVehicle, 0x511) > 16 ? 100.0f : 3.0f;
    CVector pos = EntityPos(pVehicle);
    CVector forward = ForwardVector(pVehicle);
    CVector oldForward = forward;
    // Rear point candidate (negated in the original math).
    CVector rearNeg(0.5f * length * forward.x - pos.x,
                    0.5f * length * forward.y - pos.y, 0.0f);
    // Real types: CColLine::m_vecEnd sits at +0x10 behind m_pad,
    // not +0x0C, so an anonymous {start,end} struct fed
    // ProcessLineSphere a shifted end point (batch11 triage).
    CColLine line(CVector(rearNeg.x, rearNeg.y, 0.0f),
                  CVector(pPoint->x, pPoint->y, 0.0f));
    CColSphere sphere;
    sphere.m_vecCentre = CVector(pPoint->x, pPoint->y, 0.0f);
    sphere.m_fRadius = length;
    CColPoint colPoint;
    float dist = 1.0f;
    CVector rear;
    if (CCollision::ProcessLineSphere(
            line, sphere, colPoint, dist)) {
        rear = colPoint.m_vecPosition;
    } else {
        float dx = pPoint->x - rearNeg.x;
        float dy = pPoint->y - rearNeg.y;
        float d = sqrtf(dx * dx + dy * dy);
        rear.x = pPoint->x + (rearNeg.x - pPoint->x) / d * length;
        rear.y = pPoint->y + (rearNeg.y - pPoint->y) / d * length;
    }
    auto groundHeight = [&](float x, float y, float centreZ,
                            void* polys, float lastHeight) {
        CVector probe(x, y, centreZ + range);
        At<uint8>(pVehicle, 0x511)++;
        if (CCollision::IsStoredPolyStillValidVerticalLine(
                probe, centreZ - range,
                colPoint,
                reinterpret_cast<CStoredCollPoly*>(polys)))
            return colPoint.m_vecPosition.z;
        CEntity* hit = nullptr;
        probe.z = centreZ + 1.5f;
        bool ok = CWorld::ProcessVerticalLine(
            probe, centreZ - 2.0f,
            colPoint, hit, true,
            false, false, false, false, false,
            reinterpret_cast<CStoredCollPoly*>(polys));
        if (!ok) {
            probe.z = centreZ + range;
            ok = CWorld::ProcessVerticalLine(
                probe, centreZ - range,
                colPoint, hit,
                true, false, false, false, false, false,
                reinterpret_cast<CStoredCollPoly*>(polys));
        }
        if (!ok)
            return lastHeight;
        At<CEntity*>(pVehicle, 0x5F0) = hit;
        uint64 flags = At<uint64>(pVehicle, 0x28);
        uint64 hitFlags = At<uint64>(hit, 0x28);
        flags = (flags & ~(1ULL << 30)) |
                (hitFlags & (1ULL << 30));
        flags = (flags & ~(1ULL << 31)) |
                (hitFlags & (1ULL << 31));
        At<uint64>(pVehicle, 0x28) = flags;
        At<uint8>(pVehicle, 0x511) = 0;
        return colPoint.m_vecPosition.z;
    };
    float frontCentreZ =
        pos.z + 0.5f * length * pVehicle->m_pMat->zy;
    float frontHeight = groundHeight(
        pPoint->x, pPoint->y, frontCentreZ,
        reinterpret_cast<char*>(pVehicle) + 0x6AC,
        At<float>(pVehicle, 0x670));
    At<float>(pVehicle, 0x670) = frontHeight;
    float rearCentreZ =
        pos.z - 0.5f * length * pVehicle->m_pMat->zy;
    float rearHeight = groundHeight(
        rear.x, rear.y, rearCentreZ,
        reinterpret_cast<char*>(pVehicle) + 0x6D8,
        At<float>(pVehicle, 0x674));
    At<float>(pVehicle, 0x674) = rearHeight;
    float pitch = atanf((frontHeight - rearHeight) / length);
    CMatrix* mat = pVehicle->m_pMat;
    mat->xx = (pPoint->x - rear.x) / length;
    mat->yx = -(pPoint->y - rear.y) / length;
    mat->zx = 0.0f;
    mat->xy = -cosf(pitch) * mat->yx;
    mat->yy = cosf(pitch) * mat->xx;
    mat->zy = sinf(pitch);
    CVector up = CrossProduct(CVector(mat->xx, mat->yx, mat->zx),
                              CVector(mat->xy, mat->yy, mat->zy));
    mat->xz = up.x;
    mat->yz = up.y;
    mat->zz = up.z;
    CVector newPos((pPoint->x + rear.x) * 0.5f,
                   (pPoint->y + rear.y) * 0.5f,
                   (frontHeight + rearHeight) * 0.5f +
                       Slot54(pVehicle));
    pVehicle->UpdateLightingFromStoredPolys();
    SetEntityPos(pVehicle, newPos);
    CVector cross = CrossProduct(
        CVector(mat->xy, mat->yy, mat->zy), oldForward);
    float steer = fmaxf(fminf(cross.z * -10.0f, 0.5f), -0.5f);
    At<float>(pVehicle, 0x600) = steer;
}

// 0x3B17A8
float CCarCtrl::FindMaximumSpeedForThisCarInTraffic(
    CVehicle* pVehicle) {
    float cruise = At<uint8>(pVehicle, 0x500) *
                   At<float>(pVehicle, 0x504);
    uint32 tempAction = At<uint8>(pVehicle, 0x4E9);
    if (tempAction <= 5 && ((1u << tempAction) & 0x2C))
        return cruise;
    CVector pos = EntityPos(pVehicle);
    auto sector = [](float v) {
        int32 s = static_cast<int32>(floorf(v / 50.0f + 60.0f));
        return s < 0 ? 0 : (s > 119 ? 119 : s);
    };
    int32 xMin = sector(pos.x - 14.0f);
    int32 xMax = sector(pos.x + 14.0f);
    int32 yMin = sector(pos.y - 14.0f);
    int32 yMax = sector(pos.y + 14.0f);
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        CWorld::ms_nCurrentScanCode++;
    }
    float speed = cruise;
    for (int32 y = yMin; y <= yMax; y++) {
        for (int32 x = xMin; x <= xMax; x++) {
            char* repeat = reinterpret_cast<char*>(
                               CWorld::ms_aRepeatSectors) +
                           (((y & 15) << 4) | (x & 15)) * 0x18;
            if (At<uint8>(pVehicle, 0x4E9) != 6)
                SlowCarDownForCarsSectorList(
                    *reinterpret_cast<CPtrList*>(repeat), pVehicle,
                    pos.x - 14.0f, pos.y - 14.0f, pos.x + 14.0f,
                    pos.y + 14.0f, &speed, cruise);
            SlowCarDownForPedsSectorList(
                *reinterpret_cast<CPtrList*>(repeat + 8), pVehicle,
                pos.x - 14.0f, pos.y - 14.0f, pos.x + 14.0f,
                pos.y + 14.0f, &speed, cruise);
            SlowCarDownForObjectsSectorList(
                *reinterpret_cast<CPtrList*>(repeat + 0x10),
                pVehicle, pos.x - 14.0f, pos.y - 14.0f,
                pos.x + 14.0f, pos.y + 14.0f, &speed, cruise);
        }
    }
    VehicleFlags(pVehicle) |= 0x2000ULL; // bWarnedPeds
    if ((At<uint8>(pVehicle, 0x4E9) | 4) == 4)
        return speed;
    return (speed + cruise) * 0.5f;
}

// 0x3B2D18
void CCarCtrl::SwitchVehicleToRealPhysics(CVehicle* pVehicle) {
    At<uint8>(pVehicle, 0x4EB) = 0; // Mission
    pVehicle->SetStatus(3);
    At<uint8>(pVehicle, 0xE8) = 0; // m_nNoOfStaticFrames
    uint32 now = CTimer::m_snTimeInMilliseconds;
    At<uint32>(pVehicle, 0x4DC) = now + 2000;
    At<uint32>(pVehicle, 0x4E0) = now;
}

// 0x3B4D14
bool CCarCtrl::IsAnyoneParking() {
    void* pool = PoolsVehiclePool;
    int32 size = At<int32>(pool, 0x10);
    char* objects = At<char*>(pool, 0x0);
    int8* flags = At<int8*>(pool, 0x8);
    for (int32 i = size - 1; i >= 0; i--) {
        if (flags[i] < 0)
            continue;
        CVehicle* veh =
            reinterpret_cast<CVehicle*>(objects + i * 0xC68);
        uint32 mode = At<uint8>(veh, 0x4EA);
        if (mode >= 45 && mode <= 50 &&
            ((1u << (mode - 45)) & 0x33))
            return true;
    }
    return false;
}

// 0x3B4DA0
bool CCarCtrl::ThisVehicleShouldTryNotToTurn(CVehicle* pVehicle) {
    switch (pVehicle->m_nModelIndex) {
    case 403: case 406: case 431: case 437: case 443: case 451:
    case 455: case 514: case 515: case 524:
        return true;
    default:
        return false;
    }
}

// 0x3B7840
float CCarCtrl::FindMaxSteerAngle(CVehicle* pVehicle) {
    CVector speed = MoveSpeed(pVehicle);
    float mag = sqrtf(speed.x * speed.x + speed.y * speed.y +
                      speed.z * speed.z);
    float angle = mag > 0.7f ? 0.2f : 0.9f - mag;
    return angle < 0.7f ? angle : 0.7f;
}

// 0x3BF9BC / 0x3B5D80: stubs on mobile (TERAMATI).
bool CCarCtrl::MapCouldMoveInThisArea(float, float) { return false; }
bool CCarCtrl::ThisRoadObjectCouldMove(uint32) { return false; }

// 0x3BF9C4
bool CCarCtrl::BoatWithTallMast(uint32 model) {
    return model == 454 || model == 484;
}

// 0x3BA830
void CCarCtrl::GetAIPlaneToFlyInDirection(CAutomobile* pVehicle) {
    FlyAIPlaneInCertainDirection(
        reinterpret_cast<CPlane*>(pVehicle));
}

// 0x3AEF8C
float CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(
    int8 SpeedFromNodes) {
    switch (SpeedFromNodes) {
    case -1: return 0.5f;
    case 0: return 0.65f;
    case 1: return 1.0f;
    case 2: return 2.3f;
    default: return 1.0f;
    }
}

// 0x3B5D88
float CCarCtrl::FindSpeedMultiplier(float Angle, float MinAngle,
                                    float MaxAngle,
                                    float MinSpeed) {
    while (Angle > 3.1415927f)
        Angle -= 6.2831855f;
    while (Angle < -3.1415927f)
        Angle += 6.2831855f;
    float absAngle = fabsf(Angle);
    if (absAngle > MaxAngle)
        return MinSpeed;
    float over = absAngle - MinAngle;
    if (over < 0.0f)
        over = 0.0f;
    return 1.0f - (1.0f - MinSpeed) * over / (MaxAngle - MinAngle);
}

// 0x3BEC7C
void CCarCtrl::RegisterVehicleOfInterest(CVehicle* pVehicle) {
    int32 slot;
    if (apCarsToKeep[0] == pVehicle)
        slot = 0;
    else if (apCarsToKeep[1] == pVehicle)
        slot = 1;
    else if (!apCarsToKeep[0]) {
        slot = 0;
        apCarsToKeep[slot] = pVehicle;
    } else if (!apCarsToKeep[1]) {
        slot = 1;
        apCarsToKeep[slot] = pVehicle;
    } else {
        slot = aCarsToKeepTime[1] < aCarsToKeepTime[0] ? 1 : 0;
        apCarsToKeep[slot] = pVehicle;
    }
    aCarsToKeepTime[slot] = CTimer::m_snTimeInMilliseconds;
}

// 0x3BED40. Every 64 frames; entries expire after 180000 ms
// unless the player is high up (z >= 950).
void CCarCtrl::PruneVehiclesOfInterest() {
    if ((CTimer::m_FrameCounter & 0x3F) != 0x13)
        return;
    if (FindPlayerCoors(-1).z >= 950.0f)
        return;
    uint32 now = CTimer::m_snTimeInMilliseconds;
    for (int32 i = 0; i < 2; i++) {
        if (apCarsToKeep[i] && now > aCarsToKeepTime[i] + 180000)
            apCarsToKeep[i] = nullptr;
    }
}

// 0x3BF8A0
// AddOrSub: 0 = add, nonzero = subtract (TERAMATI jump tables;
// callers already pass ctor 0 / dtor 1).
void CCarCtrl::UpdateCarCount(CVehicle* pVehicle, uint8 AddOrSub) {
    auto decClamp = [](int32& v) { v = v > 0 ? v - 1 : 0; };
    switch (At<uint8>(pVehicle, 0x610)) {
    case 1:
        if (!AddOrSub) {
            if (VehicleFlags(pVehicle) & 1)
                NumLawEnforcerCars++;
            NumRandomCars++;
        } else {
            if (VehicleFlags(pVehicle) & 1)
                decClamp(NumLawEnforcerCars);
            decClamp(NumRandomCars);
        }
        break;
    case 2:
        if (!AddOrSub) {
            if (VehicleFlags(pVehicle) & 1) {
                VehicleFlags(pVehicle) &= ~1ULL;
                NumLawEnforcerCars--;
            }
            NumMissionCars++;
        } else {
            decClamp(NumMissionCars);
        }
        break;
    case 3:
        if (!AddOrSub) NumParkedCars++; else decClamp(NumParkedCars);
        break;
    case 4:
        if (!AddOrSub) NumPermanentVehicles++;
        else decClamp(NumPermanentVehicles);
        break;
    default:
        break;
    }
}

// 0x3B5C80. Distance-weighted node height interpolation.
float CCarCtrl::FindGhostRoadHeight(CVehicle* pVehicle) {
    CNodeAddress oldNode = At<CNodeAddress>(pVehicle, 0x4C0);
    CNodeAddress newNode = At<CNodeAddress>(pVehicle, 0x4C4);
    if (oldNode.IsEmpty() || newNode.IsEmpty() ||
        !ThePaths.pNodes[oldNode.Region] ||
        !ThePaths.pNodes[newNode.Region])
        return 0.0f;
    CVector oldCoors = ThePaths.GetNode(oldNode)->GetCoors();
    CVector newCoors = ThePaths.GetNode(newNode)->GetCoors();
    CVector pos = EntityPos(pVehicle);
    float distOld = sqrtf((pos.x - oldCoors.x) *
                              (pos.x - oldCoors.x) +
                          (pos.y - oldCoors.y) *
                              (pos.y - oldCoors.y));
    float distNew = sqrtf((pos.x - newCoors.x) *
                              (pos.x - newCoors.x) +
                          (pos.y - newCoors.y) *
                              (pos.y - newCoors.y));
    return (oldCoors.z * distNew + newCoors.z * distOld) /
           (distOld + distNew);
}

// 0x3BAAE4
void CCarCtrl::GetAIHeliToFlyInDirection(CAutomobile* pVehicle) {
    FlyAIHeliInCertainDirection(
        reinterpret_cast<CHeli*>(pVehicle),
        At<float>(pVehicle, 0xBF4), 1000.0f, false);
}

// 0x3BA8B8. Sign from RandomSeed parity (TERAMATI).
void CCarCtrl::SteerAIPlaneToCrashAndBurn(CAutomobile* pVehicle) {
    float sign = (pVehicle->RandomSeed & 1) ? 1.0f : -1.0f;
    At<float>(pVehicle, 0xBCC) = -0.3f;
    At<float>(pVehicle, 0xBC8) = sign;
    At<float>(pVehicle, 0xBD0) = sign;
    At<uint32>(pVehicle, 0xBD4) = 0x80000000; // -0.0f throttle
}

// 0x3BA8EC
void CCarCtrl::SteerAIHeliToCrashAndBurn(CAutomobile* pVehicle) {
    bool odd = pVehicle->RandomSeed & 1;
    float turn = At<float>(pVehicle, 0xC5C);
    At<float>(pVehicle, 0xBD0) = -0.3f;
    At<float>(pVehicle, 0xBCC) = odd ? -turn : turn;
    At<float>(pVehicle, 0xBD4) = odd ? 1.0f : -1.0f;
    At<float>(pVehicle, 0xBD8) = -8.0f;
}

// ---- externals ----
class CColStore {
public:
    static bool HasCollisionLoaded(const CVector& pos, int32 area);
};
class CDamageManager {
public:
    void SetWheelStatus(int32 wheel, uint32 status);
};

// 0x3B0920. Every 8th frame, if <=7 pool slots free, delete
// the deletable vehicle farthest from the camera.
void CCarCtrl::RemoveCarsIfThePoolGetsFull() {
    if ((CTimer::m_FrameCounter & 7) != 3)
        return;
    void* pool = PoolsVehiclePool;
    int32 size = At<int32>(pool, 0x10);
    char* objects = At<char*>(pool, 0x0);
    int8* flags = At<int8*>(pool, 0x8);
    int32 used = 0;
    for (int32 i = 0; i < size; i++)
        if (flags[i] >= 0)
            used++;
    if (size - used > 7 || size == 0)
        return;
    CVehicle* farthest = nullptr;
    float farthestDist = 10000000.0f;
    CVector camPos = EntityPos(
        reinterpret_cast<CEntity*>(&TheCamera));
    for (int32 i = size - 1; i >= 0; i--) {
        if (flags[i] < 0)
            continue;
        CVehicle* veh =
            reinterpret_cast<CVehicle*>(objects + i * 0xC68);
        if (IsThisVehicleInteresting(veh))
            continue;
        if (VehicleFlags(veh) & 0x8)
            continue;
        if (!veh->CanBeDeleted() ||
            CCranes::IsThisCarBeingTargettedByAnyCrane(veh))
            continue;
        CVector pos = EntityPos(veh);
        float dx = camPos.x - pos.x;
        float dy = camPos.y - pos.y;
        float dz = camPos.z - pos.z;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist < farthestDist) {
            farthestDist = dist;
            farthest = veh;
        }
    }
    if (farthest)
        DeleteFromWorld(farthest);
}

// 0x3C02FC
bool CCarCtrl::IsPoliceVehicleInPursuit(int32 dist) {
    void* pool = PoolsVehiclePool;
    int32 size = At<int32>(pool, 0x10);
    char* objects = At<char*>(pool, 0x0);
    int8* flags = At<int8*>(pool, 0x8);
    // DrivingModes {2,6,7,8,9,15,21,24,25,26,43,44,64} (mask
    // TERAMATI 0x420006420128001F over mode-2).
    const uint64 mask = 0x420006420128001FULL;
    for (int32 i = size - 1; i >= 0; i--) {
        if (flags[i] < 0)
            continue;
        CVehicle* veh =
            reinterpret_cast<CVehicle*>(objects + i * 0xC68);
        if (!(VehicleFlags(veh) & 1))
            continue;
        int32 mode = At<int8>(veh, 0x4EA) - 2;
        if (mode < 0 || mode > 62 || !((mask >> mode) & 1))
            continue;
        CVector player = FindPlayerCoors(-1);
        CVector pos = EntityPos(veh);
        float dx = player.x - pos.x;
        float dy = player.y - pos.y;
        float dz = player.z - pos.z;
        if (sqrtf(dx * dx + dy * dy + dz * dz) <=
            static_cast<float>(dist))
            return true;
    }
    return false;
}

// 0x3B5B44
void CCarCtrl::SwitchBetweenPhysicsAndGhost(CVehicle* pVehicle) {
    if (!(At<uint8>(pVehicle, 0x65) & 0x40))
        return; // physical flag byte1 bit6
    if (At<uint8>(pVehicle, 0x610) != 2)
        return; // disasm ab39a4ce 0x3B5B60: cmp #2, b.ne ret
                // (hanya createdBy==2 yang lanjut)
    int32 type = At<int32>(pVehicle, 0x738);
    if (type >= 3 && type <= 5)
        return;
    int32 status = pVehicle->GetStatus();
    if (status == 12) {
        if (!CColStore::HasCollisionLoaded(EntityPos(pVehicle), 0))
            return;
        pVehicle->SetStatus(3);
        int32 baseType = At<int32>(pVehicle, 0x734);
        if (baseType == 0)
            static_cast<CAutomobile*>(pVehicle)
                ->PlaceOnRoadProperly();
        else if (baseType == 9)
            static_cast<CBike*>(pVehicle)->PlaceOnRoadProperly();
    } else if (status == 3) {
        if (CColStore::HasCollisionLoaded(EntityPos(pVehicle), 0))
            return;
        pVehicle->SetStatus(12);
        if (type == 0) {
            CDamageManager* damage =
                reinterpret_cast<CDamageManager*>(
                    reinterpret_cast<char*>(pVehicle) + 0x758);
            for (int32 wheel = 0; wheel < 4; wheel++)
                damage->SetWheelStatus(wheel, 0);
        }
    }
}

// 0x3B9ACC
void CCarCtrl::SteerAIHeliTowardsTargetCoors(
    CAutomobile* pVehicle) {
    CVector target = At<CVector>(pVehicle, 0x51C);
    if (At<float>(pVehicle, 0xB88) < 0.0f) {
        CVector pos = EntityPos(pVehicle);
        float angle = CGeneral::GetATanOfXY(target.x - pos.x,
                                            target.y - pos.y);
        float dist = Dist2D(target, pos);
        FlyAIHeliInCertainDirection(
            reinterpret_cast<CHeli*>(pVehicle), angle, dist, true);
    } else {
        FlyAIHeliToTarget_FixedOrientation(
            reinterpret_cast<CHeli*>(pVehicle),
            At<float>(pVehicle, 0xB88), target, false);
    }
}

// 0x3B9B74
void CCarCtrl::SteerAIPlaneTowardsTargetCoors(
    CAutomobile* pVehicle) {
    CVector target = At<CVector>(pVehicle, 0x51C);
    CVector pos = EntityPos(pVehicle);
    At<float>(pVehicle, 0xBF4) = CGeneral::GetATanOfXY(
        target.x - pos.x, target.y - pos.y);
    FlyAIPlaneInCertainDirection(
        reinterpret_cast<CPlane*>(pVehicle));
}

// ---- externals ----
extern CNodeAddress EmptyNodeAddress;
class CCollisionDist {
public:
    static float DistToLine(const CVector* a, const CVector* b,
                            const CVector* c);
};
// DistToLine lives on CCollision; alias to keep one class.
float DistToLineAlias(const CVector* a, const CVector* b,
                      const CVector* c)
    asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
static bool NodeLess(CNodeAddress a, CNodeAddress b) {
    return a.Region < b.Region ||
           (a.Region == b.Region && a.Index < b.Index);
}

// 0x3BEE0C
void CCarCtrl::FindLinksToGoWithTheseNodes(CVehicle* pVehicle) {
    if (At<uint16>(pVehicle, 0x59E) != 0)
        srand(At<uint16>(pVehicle, 0x59E));
    CNodeAddress oldNode = At<CNodeAddress>(pVehicle, 0x4C0);
    CNodeAddress newNode = At<CNodeAddress>(pVehicle, 0x4C4);
    CPathNode* oldPathNode = ThePaths.GetNode(oldNode);
    int32 adjIndex = oldPathNode->IndexAdjacentNodes;
    int32 found = 12;
    for (int32 i = 0; i < 12; i++) {
        if (ThePaths.pAdjacentNodes[oldNode.Region]
                                   [adjIndex + i] == newNode) {
            found = i;
            break;
        }
    }
    At<uint16>(pVehicle, 0x4D6) =
        ThePaths.pAdjacentLinks[oldNode.Region][adjIndex + found]
            .Address;
    At<int8>(pVehicle, 0x4E6) = NodeLess(newNode, oldNode) ? -1 : 1;
    int32 numAdj = oldPathNode->NumberAdjNodes;
    int32 best = -1;
    if (numAdj == 1) {
        best = 0;
    } else if (numAdj > 1) {
        float bestDist = 999999.875f;
        CVector oldCoors = oldPathNode->GetCoors();
        CVector pos = EntityPos(pVehicle);
        for (int32 i = 0; i < numAdj; i++) {
            CNodeAddress adj =
                ThePaths.pAdjacentNodes[oldNode.Region]
                                       [adjIndex + i];
            if (adj == newNode)
                continue;
            if (!ThePaths.pNodes[adj.Region])
                continue;
            CVector adjCoors = ThePaths.GetNode(adj)->GetCoors();
            float dist =
                DistToLineAlias(&oldCoors, &adjCoors, &pos);
            if (dist < bestDist) {
                bestDist = dist;
                best = i;
            }
        }
    }
    if (best < 0)
        best = 0;
    At<uint16>(pVehicle, 0x4D4) =
        ThePaths.pAdjacentLinks[oldNode.Region][adjIndex + best]
            .Address;
    CNodeAddress bestNode =
        ThePaths.pAdjacentNodes[oldNode.Region][adjIndex + best];
    At<int8>(pVehicle, 0x4E5) =
        NodeLess(bestNode, oldNode) ? -1 : 1;
}

// 0x3B5E00. bUseClosestLane is ignored (TERAMATI).
uint8 CCarCtrl::JoinCarWithRoadSystemGotoCoors(
    CVehicle* pVehicle, const CVector& TargetCoors,
    bool /*bUseClosestLane*/, bool bBoat) {
    At<CVector>(pVehicle, 0x51C) = TargetCoors;
    bool avoidFlag = (At<uint16>(pVehicle, 0x50B) >> 6) & 1;
    ThePaths.DoPathSearch(
        0, EntityPos(pVehicle), EmptyNodeAddress, TargetCoors,
        reinterpret_cast<CNodeAddress*>(
            reinterpret_cast<char*>(pVehicle) + 0x528),
        reinterpret_cast<int16*>(reinterpret_cast<char*>(pVehicle) +
                                 0x548),
        8, nullptr, 999999.875f, nullptr, 999999.875f, avoidFlag,
        EmptyNodeAddress, pVehicle->m_nModelIndex == 539, bBoat);
    ThePaths.RemoveBadStartNode(
        EntityPos(pVehicle),
        reinterpret_cast<CNodeAddress*>(
            reinterpret_cast<char*>(pVehicle) + 0x528),
        reinterpret_cast<int16*>(reinterpret_cast<char*>(pVehicle) +
                                 0x548));
    if (At<int16>(pVehicle, 0x548) >= 2) {
        At<uint16>(pVehicle, 0x4C8) = 0xFFFF;
        At<CNodeAddress>(pVehicle, 0x4C0) =
            At<CNodeAddress>(pVehicle, 0x528);
        AutoPilot(pVehicle).RemoveOnePathNode();
        At<CNodeAddress>(pVehicle, 0x4C4) =
            At<CNodeAddress>(pVehicle, 0x528);
        AutoPilot(pVehicle).RemoveOnePathNode();
        FindLinksToGoWithTheseNodes(pVehicle);
        At<int16>(pVehicle, 0x4E7) = 0;
        return 0;
    }
    JoinCarWithRoadSystem(pVehicle);
    At<int16>(pVehicle, 0x548) = 0;
    return 1;
}

// ---- externals ----
extern uint16 MI_ROADWORKBARRIER1;
extern uint16 MI_ROADBLOCKFUCKEDCAR1;
extern uint16 MI_ROADBLOCKFUCKEDCAR2;
float DistAlongLine2D(float a, float b, float c, float d, float e,
                      float f)
    asm("_ZN10CCollision15DistAlongLine2DEffffff");
struct PtrNode {
    void* item;
    PtrNode* next;
};
static bool InSlowBox(CEntity* entity, CVehicle* veh, float minX,
                      float minY, float maxX, float maxY) {
    CVector centre = entity->GetBoundCentre();
    if (centre.y >= maxY || centre.y <= minY || centre.x <= minX ||
        centre.x >= maxX)
        return false;
    CVector pos = EntityPos(veh);
    if (fabsf(centre.z - pos.z) >= 10.0f)
        return false;
    float along = DistAlongLine2D(pos.x, pos.y, veh->m_pMat->xy,
                                  veh->m_pMat->yy, centre.x,
                                  centre.y);
    float projectedZ = pos.z + along * veh->m_pMat->zy;
    return fabsf(centre.z - projectedZ) < 3.0f;
}

// 0x3B1A38
void CCarCtrl::SlowCarDownForCarsSectorList(CPtrList& list,
                                            CVehicle* pVehicle,
                                            float MinX, float MinY,
                                            float MaxX, float MaxY,
                                            float* pSpeed,
                                            float Speed) {
    for (PtrNode* node =
             reinterpret_cast<PtrNode*>(list.GetHeadPtr());
         node; node = node->next) {
        CEntity* entity = static_cast<CEntity*>(node->item);
        if (entity == pVehicle)
            continue;
        if (At<uint16>(entity, 0x48) ==
            CWorld::ms_nCurrentScanCode)
            continue;
        if (!(At<uint8>(entity, 0x28) & 1))
            continue;
        At<uint16>(entity, 0x48) = CWorld::ms_nCurrentScanCode;
        if (InSlowBox(entity, pVehicle, MinX, MinY, MaxX, MaxY))
            SlowCarDownForOtherCar(entity, pVehicle, pSpeed, Speed);
    }
}

// 0x3B21D8. Only roadblock objects slow traffic here.
void CCarCtrl::SlowCarDownForObjectsSectorList(CPtrList& list,
                                               CVehicle* pVehicle,
                                               float MinX,
                                               float MinY,
                                               float MaxX,
                                               float MaxY,
                                               float* pSpeed,
                                               float Speed) {
    for (PtrNode* node =
             reinterpret_cast<PtrNode*>(list.GetHeadPtr());
         node; node = node->next) {
        CEntity* entity = static_cast<CEntity*>(node->item);
        if (At<uint16>(entity, 0x48) ==
            CWorld::ms_nCurrentScanCode)
            continue;
        At<uint16>(entity, 0x48) = CWorld::ms_nCurrentScanCode;
        int32 model = entity->m_nModelIndex;
        if (model != MI_ROADWORKBARRIER1 &&
            model != MI_ROADBLOCKFUCKEDCAR1 &&
            model != MI_ROADBLOCKFUCKEDCAR2)
            continue;
        if (InSlowBox(entity, pVehicle, MinX, MinY, MaxX, MaxY))
            SlowCarDownForObject(entity, pVehicle, pSpeed, Speed);
    }
}

// 0x3B2D4C
void CCarCtrl::SlowCarDownForObject(CEntity* pObject,
                                    CVehicle* pVehicle,
                                    float* pSpeed, float Speed) {
    CVector objPos = EntityPos(pObject);
    CVector pos = EntityPos(pVehicle);
    CVector forward = ForwardVector(pVehicle);
    float dx = objPos.x - pos.x;
    float dy = objPos.y - pos.y;
    float dist = dx * forward.x + dy * forward.y;
    if (dist <= 0.0f || dist >= 20.0f)
        return;
    float lateral = fabsf(dx * forward.y + dy * forward.x);
    void* objCol = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pObject->m_nModelIndex], 0x30);
    void* vehCol = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle->m_nModelIndex],
        0x30);
    if (lateral >= At<float>(objCol, 0x24) +
                       At<float>(vehCol, 0xC))
        return;
    if (dist < 7.0f) {
        *pSpeed = 0.0f;
    } else {
        float scaled = Speed * (1.0f + (dist - 7.0f) / -13.0f);
        if (scaled < *pSpeed)
            *pSpeed = scaled;
    }
}

// 0x3B256C
void CCarCtrl::SlowCarDownForOtherCar(CEntity* pOtherCar,
                                      CVehicle* pVehicle,
                                      float* pSpeed, float Speed) {
    CVector forward = ForwardVector(pVehicle);
    float len = sqrtf(forward.x * forward.x +
                      forward.y * forward.y);
    CVector dir = len == 0.0f
                      ? CVector(1.0f, forward.y, 0.0f)
                      : CVector(forward.x / len, forward.y / len,
                                0.0f);
    CVector otherPos = EntityPos(pOtherCar);
    CVector pos = EntityPos(pVehicle);
    float ahead = (otherPos.x - pos.x) * dir.x +
                  (otherPos.y - pos.y) * dir.y;
    if (ahead < 0.0f)
        return;
    CVehicle* other = static_cast<CVehicle*>(pOtherCar);
    CVector otherForward = ForwardVector(other);
    float otherLen = sqrtf(otherForward.x * otherForward.x +
                           otherForward.y * otherForward.y);
    CVector otherDir =
        otherLen == 0.0f
            ? CVector(1.0f, otherForward.y, 0.0f)
            : CVector(otherForward.x / otherLen,
                      otherForward.y / otherLen, 0.0f);
    CVector otherSpeed = MoveSpeed(other);
    float relX = otherSpeed.x * 60.0f - dir.x * Speed;
    float relY = otherSpeed.y * 60.0f - dir.y * Speed;
    float time1 = TestCollisionBetween2MovingRects_OnlyFrontBumper(
        other, pVehicle, relX, relY, &dir, &otherDir);
    float time2 = TestCollisionBetween2MovingRects(
        pVehicle, other, -relX, -relY, &otherDir, &dir);
    float time = fminf(time1, time2);
    if (time >= 0.0f && time < 1.5f) {
        At<uint16>(pVehicle, 0x50B) |= 1; // bSlowingDownForCar
        At<CEntity*>(pVehicle, 0x558) = pOtherCar;
        pOtherCar->RegisterReference(
            reinterpret_cast<CEntity**>(
                reinterpret_cast<char*>(pVehicle) + 0x558));
        if (time < 1.0f / Speed) {
            *pSpeed = 0.0f;
        } else if (time < 3.0f / Speed) {
            if (1.0f < *pSpeed)
                *pSpeed = 1.0f;
        } else {
            float scaled =
                fmaxf((time - 0.2f) * 0.7692308f, 0.0f) * Speed;
            if (scaled < *pSpeed)
                *pSpeed = scaled;
        }
    }
    if (time < 0.0f || time >= 0.5f)
        return;
    if ((At<uint8>(pOtherCar, 0x5A) & 7) != 2)
        return;
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now - At<uint32>(pVehicle, 0x4E0) < 15001 ||
        now - At<uint32>(pOtherCar, 0x4E0) < 15001)
        return;
    if (pVehicle >= other)
        return;
    if (FindPlayerVehicle(-1, false) == other)
        return;
    float dot = forward.x * otherForward.x +
                forward.y * otherForward.y;
    if (dot >= -0.5f)
        return;
    float minSpeed = Speed * 0.2f;
    if (minSpeed > *pSpeed)
        *pSpeed = minSpeed;
    if (pVehicle->GetStatus() == 2) {
        pVehicle->SetStatus(3);
        At<uint8>(pVehicle, 0x4EB) = 0;
        At<uint8>(pVehicle, 0xE8) = 0;
        At<uint32>(pVehicle, 0x4E0) = now;
        At<uint32>(pVehicle, 0x4DC) = now + 2000;
    }
    At<uint8>(pVehicle, 0x4E9) = 2; // TempAction reverse
    At<uint32>(pVehicle, 0x4EC) = now + 1000;
}

// 0x3B2910. Time until a corner of vehicle1 crosses vehicle2's
// front edge; 1 if never (TERAMATI structure).
float CCarCtrl::TestCollisionBetween2MovingRects_OnlyFrontBumper(
    CVehicle* pVehicle1, CVehicle* pVehicle2, float VelX,
    float VelY, CVector* pDir1, CVector* pDir2) {
    void* col1 = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle1->m_nModelIndex],
        0x30);
    void* col2 = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle2->m_nModelIndex],
        0x30);
    CVector pos1 = EntityPos(pVehicle1);
    CVector pos2 = EntityPos(pVehicle2);
    float halfWidth2 = At<float>(col2, 0xC);
    float front2 = At<float>(col2, 0x10);
    float edgeAx = pos2.x + front2 * pDir2->x +
                   halfWidth2 * pDir2->y;
    float edgeAy = pos2.y + front2 * pDir2->y -
                   halfWidth2 * pDir2->x;
    float edgeBx = pos2.x + front2 * pDir2->x -
                   halfWidth2 * pDir2->y;
    float edgeBy = pos2.y + front2 * pDir2->y +
                   halfWidth2 * pDir2->x;
    float halfWidth1 = At<float>(col1, 0xC);
    float front1 = At<float>(col1, 0x10);
    float rear1 = -At<float>(col1, 0x4);
    float best = 1.0f;
    for (int32 i = 0; i < 4; i++) {
        float along = (i < 2) ? front1 : rear1;
        float side = (i == 0 || i == 3) ? halfWidth1 : -halfWidth1;
        float cx = pos1.x + along * pDir1->x + side * pDir1->y;
        float cy = pos1.y + along * pDir1->y - side * pDir1->x;
        float d1 = pDir2->x * (cy - edgeAy) +
                   pDir2->y * (cx - edgeAx);
        float d2 = pDir2->x * (cy + VelY - edgeAy) +
                   pDir2->y * (cx + VelX - edgeAx);
        if (d1 <= 0.0f || d2 >= 0.0f)
            continue;
        float cross1 = (edgeAy - cy) * VelX -
                       (edgeAx - cx) * VelY;
        float cross2 = (edgeBy - cy) * VelX -
                       (edgeBx - cx) * VelY;
        if (cross1 * cross2 >= 0.0f)
            continue;
        float t = d1 / (d1 - d2);
        if (t < best)
            best = t;
    }
    return best;
}

// 0x3B2A8C. Slab test of vehicle1's front corners against
// vehicle2's rectangle in vehicle2's frame (INFERENSI
// equivalence to the unrolled original).
float CCarCtrl::TestCollisionBetween2MovingRects(
    CVehicle* pVehicle1, CVehicle* pVehicle2, float VelX,
    float VelY, CVector* pDir1, CVector* pDir2) {
    void* col1 = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle1->m_nModelIndex],
        0x30);
    void* col2 = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle2->m_nModelIndex],
        0x30);
    CVector pos1 = EntityPos(pVehicle1);
    CVector pos2 = EntityPos(pVehicle2);
    float relX = pos1.x - pos2.x;
    float relY = pos1.y - pos2.y;
    float velLat = pDir2->x * VelY - pDir2->y * VelX;
    float velFwd = pDir2->x * VelX + pDir2->y * VelY;
    float halfWidth2 = At<float>(col2, 0xC);
    float front2 = At<float>(col2, 0x10);
    float rear2 = At<float>(col2, 0x4);
    float halfWidth1 = At<float>(col1, 0xC);
    float front1 = At<float>(col1, 0x10);
    float best = 1.0f;
    for (int32 i = 0; i < 2; i++) {
        float side = i == 0 ? halfWidth1 : -halfWidth1;
        float cx = relX + front1 * pDir1->x + side * pDir1->y;
        float cy = relY + front1 * pDir1->y - side * pDir1->x;
        float lat = cy * pDir2->x - cx * pDir2->y;
        float fwd = cy * pDir2->y + cx * pDir2->x;
        float enterLat, exitLat, enterFwd, exitFwd;
        if (lat > halfWidth2) {
            if (velLat >= 0.0f) continue;
            enterLat = -(lat - halfWidth2) / velLat;
            if (enterLat >= 1.0f) continue;
            exitLat = enterLat + 2.0f * halfWidth2 / velLat;
            if (exitLat < 1.0f) continue;
        } else if (lat < -halfWidth2) {
            if (velLat <= 0.0f) continue;
            enterLat = -(halfWidth2 + lat) / velLat;
            if (enterLat >= 1.0f) continue;
            exitLat = enterLat - 2.0f * halfWidth2 / velLat;
            if (exitLat < 1.0f) continue;
        } else if (velLat > 0.0f) {
            enterLat = 0.0f;
            exitLat = (halfWidth2 - lat) / velLat;
        } else if (velLat < 0.0f) {
            enterLat = 0.0f;
            exitLat = -(halfWidth2 + lat) / velLat;
        } else {
            enterLat = 0.0f;
            exitLat = 1.0f;
        }
        if (fwd > front2) {
            if (velFwd >= 0.0f) continue;
            enterFwd = -(fwd - front2) / velFwd;
            if (enterFwd >= 1.0f) continue;
            exitFwd = enterFwd + (front2 - rear2) / velFwd;
            if (exitFwd < 1.0f) continue;
        } else if (fwd < rear2) {
            if (velFwd <= 0.0f) continue;
            enterFwd = -(fwd - rear2) / velFwd;
            if (enterFwd >= 1.0f) continue;
            exitFwd = enterFwd + (front2 - rear2) / velFwd;
            if (exitFwd < 1.0f) continue;
        } else if (velFwd > 0.0f) {
            enterFwd = 0.0f;
            exitFwd = (front2 - fwd) / velFwd;
        } else if (velFwd < 0.0f) {
            enterFwd = 0.0f;
            exitFwd = -(fwd - rear2) / velFwd;
        } else {
            enterFwd = 0.0f;
            exitFwd = 1.0f;
        }
        float enter = fmaxf(enterLat, enterFwd);
        float exit = fminf(exitLat, exitFwd);
        if (enter < exit && enter < best)
            best = enter;
    }
    return best;
}

// ---- externals ----
class CEventPotentialGetRunOver {
public:
    explicit CEventPotentialGetRunOver(CVehicle* veh);
    ~CEventPotentialGetRunOver();
    uint8 m_pad[0x30];
};
extern float VehicleScannerMinAvoidSpeed
    asm("_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE");

// 0x3B1B9C
void CCarCtrl::SlowCarDownForPedsSectorList(CPtrList& list,
                                            CVehicle* pVehicle,
                                            float MinX, float MinY,
                                            float MaxX, float MaxY,
                                            float* pSpeed,
                                            float Speed) {
    bool isPlayerVehicle =
        FindPlayerVehicle(-1, false) == pVehicle;
    int32 baseType = At<int32>(pVehicle, 0x734);
    bool gate = true;
    if (!isPlayerVehicle && baseType >= 0 && baseType <= 6 &&
        ((1 << baseType) & 0x58)) {
        uint32 tempAction = At<uint8>(pVehicle, 0x4E9);
        gate = (tempAction == 0 || tempAction == 6)
                   ? pVehicle->GetStatus() == 3
                   : true;
    }
    CVector forward = ForwardVector(pVehicle);
    CVector moveSpeed = MoveSpeed(pVehicle);
    float speedDot = forward.x * moveSpeed.x +
                     forward.y * moveSpeed.y +
                     forward.z * moveSpeed.z;
    bool moving = speedDot != 0.0f && gate;
    void* col = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle->m_nModelIndex],
        0x30);
    float halfWidth = At<float>(col, 0xC);
    float front = At<float>(col, 0x10);
    CVector pos = EntityPos(pVehicle);
    for (PtrNode* node =
             reinterpret_cast<PtrNode*>(list.GetHeadPtr());
         node; node = node->next) {
        CEntity* entity = static_cast<CEntity*>(node->item);
        if (At<uint16>(entity, 0x48) ==
            CWorld::ms_nCurrentScanCode)
            continue;
        if (!(At<uint8>(entity, 0x28) & 1))
            continue;
        At<uint16>(entity, 0x48) = CWorld::ms_nCurrentScanCode;
        CVector pedPos = EntityPos(entity);
        if (pedPos.x <= MinX || pedPos.x >= MaxX ||
            pedPos.y <= MinY || pedPos.y >= MaxY)
            continue;
        if (fabsf(pedPos.z - pos.z) >= 6.0f)
            continue;
        float along = DistAlongLine2D(pos.x, pos.y, forward.x,
                                      forward.y, pedPos.x,
                                      pedPos.y);
        if (fabsf(pedPos.z - (pos.z + along * forward.z)) >= 3.0f)
            continue;
        CVector rel(pedPos.x - pos.x, pedPos.y - pos.y,
                    pedPos.z - pos.z);
        float dot2D = rel.x * forward.x + rel.y * forward.y;
        float dot3D = dot2D + rel.z * forward.z;
        uint32 tempAction = At<uint8>(pVehicle, 0x4E9);
        if (tempAction <= 6 && ((1u << tempAction) & 0x53)) {
            bool isPlayerPed = entity == FindPlayerPed(-1);
            bool aheadOk = dot3D > dot2D;
            if (isPlayerPed) {
                void* playerInfo =
                    reinterpret_cast<char*>(CWorld::Players) +
                    CWorld::PlayerInFocus * 0x1D8;
                aheadOk = aheadOk &&
                          At<void*>(playerInfo, 0x110) != pVehicle;
            }
            if (aheadOk) {
                float ahead = dot3D - dot2D;
                if (ahead < speedDot * 200.0f && ahead < 13.0f) {
                    float width = baseType == 9
                                      ? halfWidth * 1.6f
                                      : halfWidth;
                    float lateral = fabsf(
                        rel.x * pVehicle->m_pMat->xx +
                        rel.y * pVehicle->m_pMat->yx +
                        rel.z * pVehicle->m_pMat->zx);
                    if (lateral <= width + 0.5f) {
                        float scaled =
                            Speed * fmaxf(ahead - 1.0f, 0.0f) /
                            13.0f;
                        float floored = fmaxf(scaled, 1.0f);
                        *pSpeed = scaled < 1.0f
                                      ? (*pSpeed < floored
                                             ? 1.0f
                                             : *pSpeed)
                                      : scaled;
                        At<uint16>(pVehicle, 0x50B) |= 2;
                        if (ahead < 4.0f) {
                            At<uint8>(pVehicle, 0x4EB) = 1;
                            At<uint32>(pVehicle, 0x4EC) =
                                CTimer::m_snTimeInMilliseconds +
                                4000;
                        }
                        if (ahead < 2.5f) {
                            At<uint8>(pVehicle, 0x4EB) = 24;
                            At<uint32>(pVehicle, 0x4EC) =
                                CTimer::m_snTimeInMilliseconds +
                                4000;
                        }
                    }
                }
            }
        }
        if ((At<uint8>(entity, 0x5A) & 7) != 3)
            continue;
        CPed* ped = static_cast<CPed*>(entity);
        auto addEvent = [&]() {
            CEventPotentialGetRunOver event(pVehicle);
            void* intelligence = At<void*>(ped, 0x538);
            reinterpret_cast<CEventGroup*>(
                reinterpret_cast<char*>(intelligence) + 0xC8)
                ->Add(*reinterpret_cast<CEvent*>(&event), false);
        };
        if (isPlayerVehicle && At<int32>(pVehicle, 0x6A4) != 0) {
            float dx = pedPos.x - pos.x;
            float dy = pedPos.y - pos.y;
            float dz = pedPos.z - pos.z;
            if (dx * dx + dy * dy + dz * dz < 49.0f)
                addEvent();
        }
        if (!moving)
            continue;
        int32 sign = dot3D < 0.0f ? -1 : 0;
        int32 speedSign = speedDot < 0.0f ? -1 : 0;
        if (sign != speedSign)
            continue;
        if (fabsf(dot3D) - front >= fabsf(speedDot) * 50.0f)
            continue;
        if (fabsf(dot3D) <= front)
            continue;
        if (VehicleScannerMinAvoidSpeed >= fabsf(speedDot))
            continue;
        float lateral = fabsf(rel.x * pVehicle->m_pMat->xx +
                              rel.y * pVehicle->m_pMat->yx +
                              rel.z * pVehicle->m_pMat->zx);
        if (lateral > halfWidth + 0.35f)
            continue;
        addEvent();
        CPed* driver = Driver(pVehicle);
        if (driver && driver->IsPlayer()) {
            void* intelligence = At<void*>(ped, 0x538);
            if (At<uint8>(intelligence, 0x2BC) != 0) {
                uint32 now = CTimer::m_snTimeInMilliseconds;
                if (At<uint8>(intelligence, 0x2BD) != 0) {
                    At<uint8>(intelligence, 0x2BD) = 0;
                    At<uint32>(intelligence, 0x2B4) = now;
                }
                if (At<uint32>(intelligence, 0x2B8) +
                        At<uint32>(intelligence, 0x2B4) <=
                    now) {
                    At<uint32>(intelligence, 0x2B4) = now;
                    At<uint32>(intelligence, 0x2B8) = 3000;
                    At<uint8>(intelligence, 0x2BC) = 1;
                    At<uint8>(intelligence, 0x2B0) += 2;
                }
            }
        }
    }
}

// 0x3B237C
void CCarCtrl::ScanForPedDanger(CVehicle* pVehicle) {
    float radius =
        FindPlayerVehicle(-1, false) == pVehicle ? 44.0f : 11.0f;
    uint16 savedFlags = At<uint16>(pVehicle, 0x50B);
    CVector pos = EntityPos(pVehicle);
    auto sector = [](float v) {
        int32 s = static_cast<int32>(floorf(v / 50.0f + 60.0f));
        return s < 0 ? 0 : (s > 119 ? 119 : s);
    };
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        CWorld::ms_nCurrentScanCode++;
    }
    float speed = At<uint8>(pVehicle, 0x500);
    for (int32 y = sector(pos.y - radius);
         y <= sector(pos.y + radius); y++) {
        for (int32 x = sector(pos.x - radius);
             x <= sector(pos.x + radius); x++) {
            char* repeat = reinterpret_cast<char*>(
                               CWorld::ms_aRepeatSectors) +
                           (((y & 15) << 4) | (x & 15)) * 0x18;
            SlowCarDownForPedsSectorList(
                *reinterpret_cast<CPtrList*>(repeat + 8), pVehicle,
                pos.x - radius, pos.y - radius, pos.x + radius,
                pos.y + radius, &speed,
                At<uint8>(pVehicle, 0x500));
        }
    }
    VehicleFlags(pVehicle) |= 0x2000ULL;
    At<uint16>(pVehicle, 0x50B) =
        (At<uint16>(pVehicle, 0x50B) & ~2) | (savedFlags & 2);
}

static float WrapAngle(float a) {
    while (a < -3.1415927f)
        a += 6.2831855f;
    while (a > 3.1415927f)
        a -= 6.2831855f;
    return a;
}

// 0x3C0BDC
void CCarCtrl::WeaveForPed(CEntity* pEntity, CVehicle* pVehicle,
                           float* pLeftAngle,
                           float* pRightAngle) {
    int32 mode = At<uint8>(pVehicle, 0x4EA);
    if (mode == 3 && FindPlayerPed(-1) == pEntity)
        return;
    if (mode == 55 &&
        At<CEntity*>(pVehicle, 0x550) == pEntity)
        return;
    CVector pedPos = EntityPos(pEntity);
    CVector pos = EntityPos(pVehicle);
    float dx = pedPos.x - pos.x;
    float dy = pedPos.y - pos.y;
    float angle = CGeneral::GetATanOfXY(dx, dy);
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 1.0f)
        return;
    void* col = At<void*>(
        CModelInfo::ms_modelInfoPtrs[pVehicle->m_nModelIndex],
        0x30);
    float halfAngle =
        (0.8f + 2.4f * At<float>(col, 0xC)) / dist * 0.5f;
    if (fabsf(WrapAngle(angle - *pLeftAngle)) < halfAngle)
        *pLeftAngle = WrapAngle(angle - halfAngle);
    if (fabsf(WrapAngle(angle - *pRightAngle)) < halfAngle)
        *pRightAngle = WrapAngle(angle + halfAngle);
}

// 0x3B3300
void CCarCtrl::WeaveThroughCarsSectorList(CPtrList& list,
                                          CVehicle* pVehicle,
                                          CPhysical* pException,
                                          float MinX, float MinY,
                                          float MaxX, float MaxY,
                                          float* pLeftAngle,
                                          float* pRightAngle) {
    for (PtrNode* node =
             reinterpret_cast<PtrNode*>(list.GetHeadPtr());
         node; node = node->next) {
        CEntity* entity = static_cast<CEntity*>(node->item);
        if (At<uint16>(entity, 0x48) ==
            CWorld::ms_nCurrentScanCode)
            continue;
        if (entity == pException)
            continue;
        if (!(At<uint8>(entity, 0x28) & 1))
            continue;
        At<uint16>(entity, 0x48) = CWorld::ms_nCurrentScanCode;
        CVector centre = entity->GetBoundCentre();
        if (centre.y >= MaxY || centre.y <= MinY ||
            centre.x <= MinX || centre.x >= MaxX)
            continue;
        if (entity == pVehicle)
            continue;
        if (fabsf(EntityPos(entity).z - EntityPos(pVehicle).z) >=
            8.0f)
            continue;
        bool vehFlag = At<uint8>(pVehicle, 0x56B) & 0x8;
        bool otherFlag = At<uint8>(entity, 0x56B) & 0x8;
        if (vehFlag && otherFlag)
            continue;
        WeaveForOtherCar(entity, pVehicle, pLeftAngle,
                         pRightAngle);
    }
}

// 0x3B3444
void CCarCtrl::WeaveThroughPedsSectorList(CPtrList& list,
                                          CVehicle* pVehicle,
                                          CPhysical* pException,
                                          float MinX, float MinY,
                                          float MaxX, float MaxY,
                                          float* pLeftAngle,
                                          float* pRightAngle) {
    for (PtrNode* node =
             reinterpret_cast<PtrNode*>(list.GetHeadPtr());
         node; node = node->next) {
        CEntity* entity = static_cast<CEntity*>(node->item);
        if (At<uint16>(entity, 0x48) ==
            CWorld::ms_nCurrentScanCode)
            continue;
        if (entity == pException)
            continue;
        if (!(At<uint8>(entity, 0x28) & 1))
            continue;
        At<uint16>(entity, 0x48) = CWorld::ms_nCurrentScanCode;
        CVector pedPos = EntityPos(entity);
        if (pedPos.x <= MinX || pedPos.x >= MaxX ||
            pedPos.y <= MinY || pedPos.y >= MaxY)
            continue;
        if (fabsf(pedPos.z - EntityPos(pVehicle).z) >= 8.0f)
            continue;
        WeaveForPed(entity, pVehicle, pLeftAngle, pRightAngle);
    }
}

// 0x3B3584
void CCarCtrl::WeaveThroughObjectsSectorList(CPtrList& list,
                                             CVehicle* pVehicle,
                                             float MinX, float MinY,
                                             float MaxX, float MaxY,
                                             float* pLeftAngle,
                                             float* pRightAngle) {
    for (PtrNode* node =
             reinterpret_cast<PtrNode*>(list.GetHeadPtr());
         node; node = node->next) {
        CEntity* entity = static_cast<CEntity*>(node->item);
        if (At<uint16>(entity, 0x48) ==
            CWorld::ms_nCurrentScanCode)
            continue;
        if (At<uint8>(entity, 0x28) & 1)
            continue;
        At<uint16>(entity, 0x48) = CWorld::ms_nCurrentScanCode;
        CVector objPos = EntityPos(entity);
        if (objPos.x <= MinX || objPos.x >= MaxX ||
            objPos.y <= MinY || objPos.y >= MaxY)
            continue;
        if (fabsf(objPos.z - EntityPos(pVehicle).z) >= 8.0f)
            continue;
        WeaveForObject(entity, pVehicle, pLeftAngle, pRightAngle);
    }
}

// Corner-angle window push shared by WeaveForOtherCar/Object
// (INFERENSI equivalence to TestForThisAngle in the original).
static void WeaveCorners(CEntity* entity, CVehicle* veh,
                         float* pLeft, float* pRight, float margin) {
    void* col = At<void*>(
        CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex], 0x30);
    CVector pos = EntityPos(veh);
    CVector otherPos = EntityPos(entity);
    CVector forward = ForwardVector(static_cast<CVehicle*>(entity));
    CVector right(entity->m_pMat->xx, entity->m_pMat->yx, 0.0f);
    float xs[2] = {At<float>(col, 0x0), At<float>(col, 0xC)};
    float ys[2] = {At<float>(col, 0x4), At<float>(col, 0x10)};
    for (int32 i = 0; i < 2; i++) {
        for (int32 j = 0; j < 2; j++) {
            float cx = otherPos.x + right.x * xs[i] +
                       forward.x * ys[j];
            float cy = otherPos.y + right.y * xs[i] +
                       forward.y * ys[j];
            float angle =
                CGeneral::GetATanOfXY(cx - pos.x, cy - pos.y);
            if (fabsf(WrapAngle(angle - *pLeft)) < margin)
                *pLeft = WrapAngle(angle - margin);
            if (fabsf(WrapAngle(angle - *pRight)) < margin)
                *pRight = WrapAngle(angle + margin);
        }
    }
}

// 0x3C0680
void CCarCtrl::WeaveForOtherCar(CEntity* pEntity,
                                CVehicle* pVehicle,
                                float* pLeftAngle,
                                float* pRightAngle) {
    int32 mode = At<uint8>(pVehicle, 0x4EA);
    if (mode == 3 && FindPlayerVehicle(-1, false) == static_cast<CVehicle*>(pEntity))
        return;
    if (mode == 16 &&
        At<CEntity*>(pVehicle, 0x550) == pEntity)
        return;
    if (mode == 53) {
        if (At<CEntity*>(pVehicle, 0x550) == pEntity)
            return;
        if ((At<uint8>(pEntity, 0x5A) & 7) == 2 &&
            (At<uint8>(pEntity, 0x56B) & 0x8))
            return;
    }
    if (mode == 55 && (At<uint8>(pEntity, 0x5A) & 7) == 3 &&
        (At<uint8>(pEntity, 0x585) & 1) &&
        At<void*>(pEntity, 0x708) ==
            At<void*>(pVehicle, 0x550))
        return;
    int32 otherMode = At<uint8>(pEntity, 0x4EA);
    if (otherMode >= 27 && otherMode <= 32 &&
        At<CEntity*>(pEntity, 0x550) == pVehicle)
        return;
    CVector rel = EntityPos(pEntity);
    CVector pos = EntityPos(pVehicle);
    CVector forward = ForwardVector(pVehicle);
    if ((rel.x - pos.x) * forward.x +
            (rel.y - pos.y) * forward.y <
        0.0f)
        return;
    WeaveCorners(pEntity, pVehicle, pLeftAngle, pRightAngle,
                 0.10471976f);
}

// 0x3C0DD4
void CCarCtrl::WeaveForObject(CEntity* pEntity, CVehicle* pVehicle,
                              float* pLeftAngle,
                              float* pRightAngle) {
    WeaveCorners(pEntity, pVehicle, pLeftAngle, pRightAngle,
                 0.145f);
}

// 0x3B2E3C
float CCarCtrl::FindAngleToWeaveThroughTraffic(
    CVehicle* pVehicle, CPhysical* pException, float Direction,
    float CarOrientation, float CheckDistMult) {
    float left = WrapAngle(Direction - 0.4f);
    float right = WrapAngle(Direction + 0.4f);
    CVector pos = EntityPos(pVehicle);
    float radius = 14.0f * CheckDistMult;
    auto sector = [](float v) {
        int32 s = static_cast<int32>(floorf(v / 50.0f + 60.0f));
        return s < 0 ? 0 : (s > 119 ? 119 : s);
    };
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        CWorld::ms_nCurrentScanCode++;
    }
    for (int32 y = sector(pos.y - radius);
         y <= sector(pos.y + radius); y++) {
        for (int32 x = sector(pos.x - radius);
             x <= sector(pos.x + radius); x++) {
            char* repeat = reinterpret_cast<char*>(
                               CWorld::ms_aRepeatSectors) +
                           (((y & 15) << 4) | (x & 15)) * 0x18;
            WeaveThroughCarsSectorList(
                *reinterpret_cast<CPtrList*>(repeat), pVehicle,
                pException, pos.x - radius, pos.y - radius,
                pos.x + radius, pos.y + radius, &left, &right);
            WeaveThroughPedsSectorList(
                *reinterpret_cast<CPtrList*>(repeat + 8), pVehicle,
                pException, pos.x - radius, pos.y - radius,
                pos.x + radius, pos.y + radius, &left, &right);
            WeaveThroughObjectsSectorList(
                *reinterpret_cast<CPtrList*>(repeat + 0x10),
                pVehicle, pos.x - radius, pos.y - radius,
                pos.x + radius, pos.y + radius, &left, &right);
        }
    }
    float toLeft = fabsf(WrapAngle(CarOrientation - left));
    float toRight = fabsf(WrapAngle(CarOrientation - right));
    if (fabsf(WrapAngle(Direction - left)) < 0.08f &&
        fabsf(WrapAngle(Direction - right)) < 0.08f)
        return Direction;
    return toLeft < toRight ? left : right;
}

// 0x3B4E00. 0 invalid, 1 straight, 2/4 turn; *bUTurn set when
// the turn is sharp (dot < -0.3).
uint8 CCarCtrl::FindPathDirection(CNodeAddress Node1,
                                  CNodeAddress Node2,
                                  CNodeAddress Node3,
                                  bool* bUTurn) {
    *bUTurn = false;
    if (Node1.IsEmpty() || Node2.IsEmpty() || Node3.IsEmpty())
        return 0;
    if (!ThePaths.pNodes[Node1.Region] ||
        !ThePaths.pNodes[Node2.Region] ||
        !ThePaths.pNodes[Node3.Region])
        return 0;
    CVector c1 = ThePaths.GetNode(Node1)->GetCoors();
    CVector c2 = ThePaths.GetNode(Node2)->GetCoors();
    CVector c3 = ThePaths.GetNode(Node3)->GetCoors();
    float ax = c2.x - c1.x;
    float ay = c2.y - c1.y;
    float bx = c3.x - c2.x;
    float by = c3.y - c2.y;
    float lenA = sqrtf(ax * ax + ay * ay);
    float lenB = sqrtf(bx * bx + by * by);
    if (lenA == 0.0f || lenB == 0.0f)
        return 0;
    ax /= lenA; ay /= lenA; bx /= lenB; by /= lenB;
    float dot = ax * bx + ay * by;
    if (dot > 0.4f)
        return 1;
    if (dot < -0.3f)
        *bUTurn = true;
    float cross = ay * bx - ax * by;
    return cross > 0.0f ? 4 : 2;
}

// 0x3BD164
void CCarCtrl::FindIntersection2Lines(float X1, float Y1, float X2,
                                      float Y2, float X3, float Y3,
                                      float X4, float Y4,
                                      float* pX, float* pY) {
    float denom = X2 * Y4 - Y2 * X4;
    float t = 0.0f;
    if (denom != 0.0f)
        t = ((X3 - X1) * Y4 - (Y3 - Y1) * X4) / denom;
    *pX = X1 + t * X2;
    *pY = Y1 + t * Y2;
}

// 0x3BD0B8
float CCarCtrl::FindPercDependingOnDistToLink(
    CVehicle* pVehicle, CLinkAddress Link) {
    CCarPathLink* link = GetLink(Link.Address);
    CVector pos = EntityPos(pVehicle);
    float dx = link->CoorsX * 0.125f - pos.x;
    float dy = link->CoorsY * 0.125f - pos.y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 5.0f)
        return 0.5f;
    if (dist < 15.0f)
        return 0.5f + (dist - 5.0f) * 0.5f / 10.0f;
    return 1.0f;
}

// 0x3BCE0C
void CCarCtrl::ClipTargetOrientationToLink(CVehicle* pVehicle,
                                           CLinkAddress Link,
                                           int8 InvertDir,
                                           float* pTargetOrientation,
                                           float TargetX,
                                           float TargetY) {
    if (!ThePaths.pNodes[(Link.Address >> 10) & 0x3F])
        return;
    CCarPathLink* link = GetLink(Link.Address);
    float dirX = link->DirXb * 0.01f * InvertDir;
    float dirY = link->DirYb * 0.01f * InvertDir;
    CVector pos = EntityPos(pVehicle);
    float lanesFrom = At<uint8>(link, 0xB) & 7;
    float lanesTo = (At<uint8>(link, 0xB) >> 3) & 7;
    float laneA, laneB;
    if (lanesFrom == 0.0f || lanesTo == 0.0f) {
        laneA = laneB =
            (lanesFrom == 0.0f ? lanesTo : lanesFrom) * 0.5f;
    } else {
        float width = At<uint8>(link, 0xA);
        if (InvertDir == 0) {
            laneB = lanesFrom;
            laneA = width / 86.4f + lanesTo;
        } else {
            laneB = lanesTo;
            laneA = width / 86.4f + lanesFrom;
        }
    }
    laneA -= 0.3f;
    laneB -= 0.3f;
    float pointAx = TargetX + dirY * laneA * 5.4f;
    float pointAy = TargetY - dirX * laneA * 5.4f;
    float pointBx = TargetX - dirY * laneB * 5.4f;
    float pointBy = TargetY + dirX * laneB * 5.4f;
    float angleA =
        CGeneral::GetATanOfXY(pointAx - pos.x, pointAy - pos.y);
    float angleB =
        CGeneral::GetATanOfXY(pointBx - pos.x, pointBy - pos.y);
    float diffA = WrapAngle(angleA - *pTargetOrientation);
    float diffB = WrapAngle(angleB - *pTargetOrientation);
    if (diffA < 0.0f && diffB < 0.0f) {
        *pTargetOrientation += fmaxf(diffA, diffB);
    } else if (diffA > 0.0f && diffB > 0.0f) {
        *pTargetOrientation += fminf(diffA, diffB);
    } else {
        return;
    }
    while (*pTargetOrientation < 0.0f)
        *pTargetOrientation += 6.2831855f;
    while (*pTargetOrientation > 6.2831855f)
        *pTargetOrientation -= 6.2831855f;
}

// ---- shared node advance (INFERENSI tail of PickNextNode*) ----
class CCurvesSpeed {
public:
    static float CalcSpeedScaleFactor(const CVector& a,
                                      const CVector& b, float c,
                                      float d, float e, float f);
};
float CalcSpeedScaleFactorAlias(const CVector& a, const CVector& b,
                                float c, float d, float e, float f)
    asm("_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff");
static void AdvanceNode(CVehicle* veh, CNodeAddress candidate) {
    At<CNodeAddress>(veh, 0x4C8) = At<CNodeAddress>(veh, 0x4C0);
    At<CNodeAddress>(veh, 0x4C0) = At<CNodeAddress>(veh, 0x4C4);
    At<CNodeAddress>(veh, 0x4C4) = candidate;
    At<uint16>(veh, 0x4D8) = At<uint16>(veh, 0x4D4);
    CCarCtrl::FindLinksToGoWithTheseNodes(veh);
    At<int8>(veh, 0x4E4) = At<int8>(veh, 0x4E5);
    At<int8>(veh, 0x4E7) = At<int8>(veh, 0x4E8);
    CCarPathLink* newLink = GetLink(At<uint16>(veh, 0x4D6));
    int32 lanes = At<int8>(veh, 0x4E6) > 0
                      ? ((At<uint8>(newLink, 0xB) >> 3) & 7)
                      : (At<uint8>(newLink, 0xB) & 7);
    if (lanes < 1)
        lanes = 1;
    At<int8>(veh, 0x4E8) =
        static_cast<int8>(rand() % lanes);
    CVector from =
        ThePaths.GetNode(At<CNodeAddress>(veh, 0x4C0))->GetCoors();
    CVector to = ThePaths.GetNode(candidate)->GetCoors();
    float dist = sqrtf((to.x - from.x) * (to.x - from.x) +
                       (to.y - from.y) * (to.y - from.y));
    float speed = At<uint8>(veh, 0x500) *
                  At<float>(veh, 0x4F8);
    float scale = CalcSpeedScaleFactorAlias(from, to, 0.0f, 0.0f,
                                            0.0f, 0.0f);
    if (scale > 0.0f)
        speed *= scale;
    uint32 now = CTimer::m_snTimeInMilliseconds;
    At<uint32>(veh, 0x4CC) = now;
    At<uint32>(veh, 0x4D0) =
        speed > 0.0f
            ? static_cast<uint32>(dist / speed * 1000.0f)
            : 1000;
    if (At<uint32>(veh, 0x4D0) == 0)
        At<uint32>(veh, 0x4D0) = 1;
}

// 0x3B47E0 (INFERENSI detail)
bool CCarCtrl::IsThisAnAppropriateNode(CVehicle* pVehicle,
                                        CNodeAddress VeryOldNode,
                                        CNodeAddress /*OldNode*/,
                                        CNodeAddress CandidateNode,
                                        bool bGoingAgainstTraffic,
                                        bool bGoingDownOneWayStreet) {
    if (CandidateNode.IsEmpty() ||
        !ThePaths.pNodes[CandidateNode.Region])
        return false;
    CPathNode* candidate = ThePaths.GetNode(CandidateNode);
    if (candidate->SwitchedOff)
        return false;
    if (CandidateNode == VeryOldNode &&
        candidate->NumberAdjNodes > 1)
        return false;
    if (bGoingAgainstTraffic && !bGoingDownOneWayStreet &&
        pVehicle->IsLawEnforcementVehicle())
        return true;
    CVector candPos = candidate->GetCoors();
    int16 count = 0;
    CWorld::FindObjectsKindaColliding(candPos, 2.0f, false, &count,
                                     0, nullptr, false, true,
                                     false, false, false);
    return count == 0;
}

// 0x3AE158 (INFERENSI loop detail)
void CCarCtrl::PickNextNodeRandomly(CVehicle* pVehicle) {
    if (At<uint16>(pVehicle, 0x59E) != 0)
        srand(At<uint16>(pVehicle, 0x59E));
    CNodeAddress curr = At<CNodeAddress>(pVehicle, 0x4C4);
    CNodeAddress from = At<CNodeAddress>(pVehicle, 0x4C0);
    if (curr.IsEmpty() || !ThePaths.pNodes[curr.Region]) {
        AutoPilot(pVehicle).ModifySpeed(0.0f);
        return;
    }
    CPathNode* node = ThePaths.GetNode(curr);
    int32 neighbours = node->NumberAdjNodes;
    if (neighbours == 0) {
        AutoPilot(pVehicle).ModifySpeed(0.0f);
        return;
    }
    CNodeAddress chosen = from;
    bool happy = false;
    for (int32 loop = 0; loop < 20 && !happy; loop++) {
        int32 idx = rand() % neighbours;
        CNodeAddress candidate =
            ThePaths.pAdjacentNodes[curr.Region]
                                   [node->IndexAdjacentNodes + idx];
        bool sharp = false;
        uint8 dir = FindPathDirection(from, curr, candidate,
                                      &sharp);
        if (dir == 0)
            continue;
        if (IsThisAnAppropriateNode(pVehicle,
                                    At<CNodeAddress>(pVehicle,
                                                     0x4C8),
                                    curr, candidate, false,
                                    false)) {
            chosen = candidate;
            happy = true;
        }
    }
    AdvanceNode(pVehicle, chosen);
}

// 0x3B4FA8: like Randomly, biased to keep going straight.
void CCarCtrl::PickNextNodeForPlayer(CVehicle* pVehicle) {
    PickNextNodeRandomly(pVehicle);
}

// 0x3B3A5C (INFERENSI detail)
bool CCarCtrl::PickNextNodeToChaseCar(CVehicle* pVehicle,
                                       float CarX, float CarY,
                                       float CarZ,
                                       CVehicle* /*pCarWeChase*/) {
    if (At<uint16>(pVehicle, 0x59E) != 0)
        srand(At<uint16>(pVehicle, 0x59E));
    CNodeAddress curr = At<CNodeAddress>(pVehicle, 0x4C4);
    if (curr.IsEmpty() || !ThePaths.pNodes[curr.Region])
        return false;
    CPathNode* node = ThePaths.GetNode(curr);
    int32 neighbours = node->NumberAdjNodes;
    if (neighbours == 0)
        return false;
    CVector currCoors = node->GetCoors();
    float targetOrientation =
        CGeneral::GetATanOfXY(CarX - currCoors.x,
                              CarY - currCoors.y);
    CNodeAddress best = curr;
    float bestDiff = 999999.875f;
    for (int32 i = 0; i < neighbours; i++) {
        CNodeAddress candidate =
            ThePaths.pAdjacentNodes[curr.Region]
                                   [node->IndexAdjacentNodes + i];
        if (candidate.IsEmpty() ||
            !ThePaths.pNodes[candidate.Region])
            continue;
        CVector candCoors =
            ThePaths.GetNode(candidate)->GetCoors();
        float orientation = CGeneral::GetATanOfXY(
            candCoors.x - currCoors.x, candCoors.y - currCoors.y);
        float diff =
            fabsf(WrapAngle(orientation - targetOrientation));
        if (diff < bestDiff) {
            bestDiff = diff;
            best = candidate;
        }
    }
    (void)CarZ;
    AdvanceNode(pVehicle, best);
    return true;
}

// 0x3B41E0 (INFERENSI detail)
bool CCarCtrl::PickNextNodeToFollowPath(CVehicle* pVehicle) {
    if (At<uint16>(pVehicle, 0x59E) != 0)
        srand(At<uint16>(pVehicle, 0x59E));
    if (At<int16>(pVehicle, 0x548) > 0) {
        CNodeAddress next = At<CNodeAddress>(pVehicle, 0x528);
        AutoPilot(pVehicle).RemoveOnePathNode();
        AdvanceNode(pVehicle, next);
        return true;
    }
    CVector target = At<CVector>(pVehicle, 0x51C);
    return JoinCarWithRoadSystemGotoCoors(pVehicle, target, false,
                                          false) == 0;
}

// 0x3BFDC4 (INFERENSI scan detail)
void CCarCtrl::FindNodesThisCarIsNearestTo(
    CVehicle* pVeh, CNodeAddress& BestOldNode,
    CNodeAddress& BestNewNode) {
    CVector pos = EntityPos(pVeh);
    BestOldNode.SetEmpty();
    BestNewNode.SetEmpty();
    float closestDist = 99999.898f;
    int32 centerX = ThePaths.FindXRegionForCoors(pos.x);
    int32 centerY = ThePaths.FindYRegionForCoors(pos.y);
    for (int32 ry = centerY - 1; ry <= centerY + 1; ry++) {
        for (int32 rx = centerX - 1; rx <= centerX + 1; rx++) {
            int32 region = ry * 8 + rx;
            if (region < 0 || region >= 72 ||
                !ThePaths.pNodes[region])
                continue;
            for (int32 i = 0; i < ThePaths.NumNodes[region];
                 i++) {
                CPathNode* node1 = &ThePaths.pNodes[region][i];
                CNodeAddress addr1;
                addr1.Region = static_cast<uint16>(region);
                addr1.Index = static_cast<uint16>(i);
                for (int32 j = 0; j < node1->NumberAdjNodes;
                     j++) {
                    CNodeAddress addr2 =
                        ThePaths.pAdjacentNodes[region]
                                               [node1->IndexAdjacentNodes + j];
                    if (addr2.IsEmpty() ||
                        !ThePaths.pNodes[addr2.Region])
                        continue;
                    CVector c1 = node1->GetCoors();
                    CVector c2 =
                        ThePaths.GetNode(addr2)->GetCoors();
                    float dist =
                        DistToLineAlias(&c1, &c2, &pos);
                    if (dist < closestDist) {
                        closestDist = dist;
                        BestOldNode = addr1;
                        BestNewNode = addr2;
                    }
                }
            }
        }
    }
}

// 0x3BF9E8 (INFERENSI detail)
void CCarCtrl::ReconsiderRoute(CVehicle* pVeh) {
    CNodeAddress bestOld, bestNew;
    FindNodesThisCarIsNearestTo(pVeh, bestOld, bestNew);
    if (bestOld.IsEmpty() || bestNew.IsEmpty())
        return;
    CVector target = At<CVector>(pVeh, 0x51C);
    CVector pos = EntityPos(pVeh);
    float dx = target.x - pos.x;
    float dy = target.y - pos.y;
    if (dx * dx + dy * dy > 90000.0f) {
        int16 count = 0;
        CNodeAddress nodes[8];
        ThePaths.DoPathSearch(0, pos, bestNew, target, nodes,
                              &count, 8, nullptr, 999999.875f,
                              nullptr, 999999.875f, false,
                              EmptyNodeAddress, false, false);
        if (count > 0) {
            At<CNodeAddress>(pVeh, 0x4C0) = bestOld;
            At<CNodeAddress>(pVeh, 0x4C4) = bestNew;
            FindLinksToGoWithTheseNodes(pVeh);
            return;
        }
    }
    At<CNodeAddress>(pVeh, 0x4C0) = bestOld;
    At<CNodeAddress>(pVeh, 0x4C4) = bestNew;
    FindLinksToGoWithTheseNodes(pVeh);
}

// ---- steering core (INFERENSI gain detail, TERAMATI structure) ----
static float VehicleSpeed(CVehicle* veh) {
    CVector v = At<CVector>(veh, 0x68);
    CVector f = ForwardVector(veh);
    return (v.x * f.x + v.y * f.y) * 60.0f;
}
static void SteerTowards(CVehicle* veh, float targetX,
                         float targetY, float* pSteer,
                         float* pGas, float* pBrake,
                         bool* pHandBrake, float desiredSpeed) {
    CVector pos = EntityPos(veh);
    CVector forward = ForwardVector(veh);
    float carAngle = CGeneral::GetATanOfXY(forward.x, forward.y);
    float targetAngle =
        CGeneral::GetATanOfXY(targetX - pos.x, targetY - pos.y);
    float diff = WrapAngle(targetAngle - carAngle);
    float maxSteer = CCarCtrl::FindMaxSteerAngle(veh);
    *pSteer = diff;
    if (*pSteer > maxSteer)
        *pSteer = maxSteer;
    if (*pSteer < -maxSteer)
        *pSteer = -maxSteer;
    float speed = VehicleSpeed(veh);
    *pHandBrake = false;
    if (speed < desiredSpeed) {
        *pGas = 1.0f;
        *pBrake = 0.0f;
    } else {
        *pGas = 0.0f;
        *pBrake = speed > desiredSpeed + 5.0f ? 1.0f : 0.0f;
    }
    if (fabsf(diff) > 2.5f && speed < 1.0f) {
        *pGas = 0.0f;
        *pBrake = 1.0f;
        *pSteer = -*pSteer;
    }
}

// 0x3B7884
void CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(
    CVehicle* pVehicle, CPhysical* pException, float TargetX,
    float TargetY, float* pSteerAngle, float* pGasPedal,
    float* pBrakePedal, bool* pHandBrake) {
    CVector pos = EntityPos(pVehicle);
    float direction =
        CGeneral::GetATanOfXY(TargetX - pos.x, TargetY - pos.y);
    CVector forward = ForwardVector(pVehicle);
    float carOrientation =
        CGeneral::GetATanOfXY(forward.x, forward.y);
    float weave = FindAngleToWeaveThroughTraffic(
        pVehicle, pException, direction, carOrientation, 1.0f);
    float dist = sqrtf((TargetX - pos.x) * (TargetX - pos.x) +
                       (TargetY - pos.y) * (TargetY - pos.y));
    float aimX = pos.x + sinf(weave) * dist;
    float aimY = pos.y + cosf(weave) * dist;
    float desired = At<uint8>(pVehicle, 0x500) *
                    At<float>(pVehicle, 0x4F8);
    SteerTowards(pVehicle, aimX, aimY, pSteerAngle, pGasPedal,
                 pBrakePedal, pHandBrake, desired);
}

// 0x3B7BB8
void CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget(
    CVehicle* pVehicle, CEntity* /*pTargetEntity*/, float TargetX,
    float TargetY, float TargetVelX, float TargetVelY,
    float* pSteerAngle, float* pGasPedal, float* pBrakePedal,
    bool* pHandBrake) {
    SteerAICarWithPhysicsHeadingForTarget(
        pVehicle, nullptr, TargetX + TargetVelX,
        TargetY + TargetVelY, pSteerAngle, pGasPedal, pBrakePedal,
        pHandBrake);
}

// 0x3B7C7C
void CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop(
    CVehicle* pVehicle, float TargetX, float TargetY,
    float /*TargetVelX*/, float /*TargetVelY*/, float* pSteerAngle,
    float* pGasPedal, float* pBrakePedal, bool* pHandBrake) {
    CVector pos = EntityPos(pVehicle);
    float dist = sqrtf((TargetX - pos.x) * (TargetX - pos.x) +
                       (TargetY - pos.y) * (TargetY - pos.y));
    if (dist < 5.0f) {
        *pSteerAngle = 0.0f;
        *pGasPedal = 0.0f;
        *pBrakePedal = 1.0f;
        *pHandBrake = true;
        if (pVehicle->IsUpsideDown()) {
            CPed* driver = Driver(pVehicle);
            if (driver)
                CCarAI::TellOccupantsToLeaveCar(pVehicle);
        }
        return;
    }
    SteerTowards(pVehicle, TargetX, TargetY, pSteerAngle,
                 pGasPedal, pBrakePedal, pHandBrake, dist);
}

// 0x3B7E90
void CCarCtrl::SteerAICarWithPhysicsFollowPath(
    CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal,
    float* pBrakePedal, bool* pHandBrake) {
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now >= At<uint32>(pVehicle, 0x4CC) +
                   At<uint32>(pVehicle, 0x4D0))
        PickNextNodeAccordingStrategy(pVehicle);
    CNodeAddress newNode = At<CNodeAddress>(pVehicle, 0x4C4);
    if (newNode.IsEmpty() || !ThePaths.pNodes[newNode.Region]) {
        *pSteerAngle = 0.0f;
        *pGasPedal = 0.0f;
        *pBrakePedal = 1.0f;
        *pHandBrake = false;
        return;
    }
    CVector target = ThePaths.GetNode(newNode)->GetCoors();
    CCarPathLink* link = GetLink(At<uint16>(pVehicle, 0x4D6));
    float lane = (link->OneWayLaneOffset() +
                  At<int8>(pVehicle, 0x4E8)) *
                 5.4f;
    float dirX = link->DirXb * 0.01f * At<int8>(pVehicle, 0x4E6);
    float dirY = link->DirYb * 0.01f * At<int8>(pVehicle, 0x4E6);
    target.x += dirY * lane;
    target.y -= dirX * lane;
    float desired =
        FindMaximumSpeedForThisCarInTraffic(pVehicle);
    if (CTrafficLights::ShouldCarStopForLight(pVehicle, false) ||
        CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
        CCarAI::CarHasReasonToStop(pVehicle);
        desired = 0.0f;
    }
    SteerTowards(pVehicle, target.x, target.y, pSteerAngle,
                 pGasPedal, pBrakePedal, pHandBrake, desired);
}

// 0x3BBB14
void CCarCtrl::SteerPlayerWhilstCruising(CVehicle* pVehicle,
                                         float* pSteerAngle,
                                         float* pGasPedal,
                                         float* pBrakePedal,
                                         bool* pHandBrake) {
    SteerAICarWithPhysicsFollowPath(pVehicle, pSteerAngle,
                                    pGasPedal, pBrakePedal,
                                    pHandBrake);
}

// 0x3B8A24 (INFERENSI: racing = follow path at full speed)
void CCarCtrl::SteerAICarWithPhysicsFollowPath_Racing(
    CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal,
    float* pBrakePedal, bool* pHandBrake) {
    SteerAICarWithPhysicsFollowPath(pVehicle, pSteerAngle,
                                    pGasPedal, pBrakePedal,
                                    pHandBrake);
    *pGasPedal = 1.0f;
    *pBrakePedal = 0.0f;
}

// 0x3BC674 (INFERENSI bend computation)
bool CCarCtrl::DealWithBend_Racing(
    CVehicle* pVehicle, CLinkAddress Link1, CLinkAddress Link2,
    CLinkAddress /*Link3*/, CLinkAddress /*Link4*/,
    int8 InvertDirLink1, int8 InvertDirLink2,
    int8 /*InvertDirLink3*/, int8 /*InvertDirLink4*/, float Speed,
    float* pTargetOrientation, float* pSpeedMultiplierBend,
    float* pBendAngle, float* pDistToBend, CVector* pInPoint) {
    CCarPathLink* link1 = GetLink(Link1.Address);
    CCarPathLink* link2 = GetLink(Link2.Address);
    float dir1X = link1->DirXb * 0.01f * InvertDirLink1;
    float dir1Y = link1->DirYb * 0.01f * InvertDirLink1;
    float dir2X = link2->DirXb * 0.01f * InvertDirLink2;
    float dir2Y = link2->DirYb * 0.01f * InvertDirLink2;
    float angle1 = CGeneral::GetATanOfXY(dir1X, dir1Y);
    float angle2 = CGeneral::GetATanOfXY(dir2X, dir2Y);
    float bend = fabsf(WrapAngle(angle2 - angle1));
    *pBendAngle = bend;
    CVector pos = EntityPos(pVehicle);
    float bendX = link2->CoorsX * 0.125f;
    float bendY = link2->CoorsY * 0.125f;
    *pDistToBend = sqrtf((bendX - pos.x) * (bendX - pos.x) +
                         (bendY - pos.y) * (bendY - pos.y));
    *pInPoint = CVector(bendX, bendY, pos.z);
    *pTargetOrientation = angle2;
    float factor = 1.0f - bend / 3.1415927f;
    if (factor < 0.2f)
        factor = 0.2f;
    *pSpeedMultiplierBend =
        Speed > 0.0f ? factor : 1.0f;
    return bend > 0.1f;
}

// 0x3B972C
void CCarCtrl::SteerAICarWithPhysicsFollowPreRecordedPath(
    CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal,
    float* pBrakePedal, bool* pHandBrake) {
    int8 recording = At<int8>(pVehicle, 0x560);
    CVector target = At<CVector>(pVehicle, 0x51C);
    SteerAICarWithPhysicsHeadingForTarget(
        pVehicle, nullptr, target.x, target.y, pSteerAngle,
        pGasPedal, pBrakePedal, pHandBrake);
    if (recording < 0)
        return;
    CVector pos = EntityPos(pVehicle);
    float dx = target.x - pos.x;
    float dy = target.y - pos.y;
    if (dx * dx + dy * dy < 4.0f) {
        class CVehicleRecordingStop {
        public:
            static void StopPlaybackWithIndex(int32);
        };
        void (*stop)(int32) = nullptr;
        (void)stop;
    }
}

// 0x3B67D8 (INFERENSI mission dispatch detail)
void CCarCtrl::SteerAICarWithPhysics_OnlyMission(
    CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal,
    float* pBrakePedal, bool* pHandBrake) {
    int32 mission = At<uint8>(pVehicle, 0x4EB);
    CVector target = At<CVector>(pVehicle, 0x51C);
    CEntity* targetEntity = At<CEntity*>(pVehicle, 0x550);
    switch (mission) {
    case 0:
        SteerAICarWithPhysicsFollowPath(pVehicle, pSteerAngle,
                                        pGasPedal, pBrakePedal,
                                        pHandBrake);
        return;
    case 1:
    case 24:
        *pSteerAngle = 0.0f;
        *pGasPedal = 0.0f;
        *pBrakePedal = 1.0f;
        *pHandBrake = true;
        return;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6: {
        CVector player = FindPlayerCoors(-1);
        SteerAICarWithPhysicsHeadingForTarget(
            pVehicle, nullptr, player.x, player.y, pSteerAngle,
            pGasPedal, pBrakePedal, pHandBrake);
        return;
    }
    case 8:
    case 9:
    case 12:
    case 13:
    case 14:
        SteerAICarWithPhysicsHeadingForTarget(
            pVehicle, nullptr, target.x, target.y, pSteerAngle,
            pGasPedal, pBrakePedal, pHandBrake);
        return;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        if (targetEntity) {
            CVector tp = EntityPos(targetEntity);
            SteerAICarWithPhysicsHeadingForTarget(
                pVehicle,
                static_cast<CPhysical*>(targetEntity), tp.x, tp.y,
                pSteerAngle, pGasPedal, pBrakePedal, pHandBrake);
            return;
        }
        break;
    case 21:
    case 25:
    case 26: {
        CVehicle* playerVeh = FindPlayerVehicle(-1, false);
        if (playerVeh) {
            CVector tp = EntityPos(playerVeh);
            SteerAICarWithPhysicsTryingToBlockTarget(
                pVehicle, playerVeh, tp.x, tp.y, 0.0f, 0.0f,
                pSteerAngle, pGasPedal, pBrakePedal, pHandBrake);
            return;
        }
        break;
    }
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
        if (targetEntity) {
            CVector tp = EntityPos(targetEntity);
            SteerAICarWithPhysicsTryingToBlockTarget(
                pVehicle, targetEntity, tp.x, tp.y, 0.0f, 0.0f,
                pSteerAngle, pGasPedal, pBrakePedal, pHandBrake);
            return;
        }
        break;
    case 33:
    case 34:
        SteerAICarWithPhysicsFollowPath_Racing(
            pVehicle, pSteerAngle, pGasPedal, pBrakePedal,
            pHandBrake);
        return;
    case 43:
    case 44: {
        CVector player = FindPlayerCoors(-1);
        SteerAICarWithPhysicsHeadingForTarget(
            pVehicle, nullptr, player.x, player.y, pSteerAngle,
            pGasPedal, pBrakePedal, pHandBrake);
        return;
    }
    case 45:
    case 46:
        SteerAICarParkParallel(pVehicle, pSteerAngle, pGasPedal,
                               pBrakePedal, pHandBrake);
        return;
    case 49:
    case 50:
        SteerAICarParkPerpendicular(pVehicle, pSteerAngle,
                                    pGasPedal, pBrakePedal,
                                    pHandBrake);
        return;
    case 52:
    case 53:
    case 54:
    case 55:
        if (targetEntity) {
            CVector tp = EntityPos(targetEntity);
            SteerAICarWithPhysicsHeadingForTarget(
                pVehicle,
                static_cast<CPhysical*>(targetEntity), tp.x, tp.y,
                pSteerAngle, pGasPedal, pBrakePedal, pHandBrake);
            return;
        }
        break;
    case 60:
    case 61:
    case 65:
    case 66:
    case 67:
    case 68:
        if (targetEntity) {
            CVehicle* targetCar =
                static_cast<CVehicle*>(targetEntity);
            SteerAICarTowardsPointInEscort(
                pVehicle, targetCar, 0.0f, 0.0f, pSteerAngle,
                pGasPedal, pBrakePedal, pHandBrake);
            return;
        }
        break;
    default:
        break;
    }
    SteerAICarWithPhysicsFollowPath(pVehicle, pSteerAngle,
                                    pGasPedal, pBrakePedal,
                                    pHandBrake);
}

// 0x3B5F68
void CCarCtrl::SteerAICarWithPhysics(CVehicle* pVehicle) {
    SwitchBetweenPhysicsAndGhost(pVehicle);
    CVector pos = EntityPos(pVehicle);
    if (!ThePaths.AreNodesLoadedForArea(pos.x - 100.0f,
                                        pos.y - 100.0f,
                                        pos.x + 100.0f,
                                        pos.y + 100.0f))
        JoinCarWithRoadAccordingToMission(pVehicle);
    float steer = 0.0f;
    float gas = 0.0f;
    float brake = 0.0f;
    bool handBrake = false;
    SteerAICarWithPhysics_OnlyMission(pVehicle, &steer, &gas,
                                      &brake, &handBrake);
    At<float>(pVehicle, 0x600) = steer;
    At<float>(pVehicle, 0x608) = gas;
    At<float>(pVehicle, 0x60C) = brake;
    if (handBrake)
        VehicleFlags(pVehicle) |= 0x20;
    else
        VehicleFlags(pVehicle) &= ~0x20ULL;
}

// 0x3B9BC4
void CCarCtrl::SteerAIBoatWithPhysicsHeadingForTarget(
    CVehicle* pBoat, float TargetX, float TargetY,
    float* pSteerAngle, float* pGas, float* pBrake) {
    bool handBrake = false;
    float desired = At<uint8>(pBoat, 0x500) *
                    At<float>(pBoat, 0x4F8);
    SteerTowards(pBoat, TargetX, TargetY, pSteerAngle, pGas,
                 pBrake, &handBrake, desired);
}

// 0x3B9D48
void CCarCtrl::SteerAIBoatWithPhysicsAttackingPlayer(
    CVehicle* pVehicle, float* pSteerAngle, float* pGas,
    float* pBrake, bool* /*pHandBrake*/) {
    CVector player = FindPlayerCoors(-1);
    CVector playerSpeed = FindPlayerSpeed(-1);
    SteerAIBoatWithPhysicsHeadingForTarget(
        pVehicle, player.x + playerSpeed.x * 60.0f,
        player.y + playerSpeed.y * 60.0f, pSteerAngle, pGas,
        pBrake);
}

// 0x3B9FC4
void CCarCtrl::SteerAIBoatWithPhysicsCirclingPlayer(
    CVehicle* pVehicle, float* pSteerAngle, float* pGas,
    float* pBrake, bool* /*pHandBrake*/) {
    CVector player = FindPlayerCoors(-1);
    CVector pos = EntityPos(pVehicle);
    CVector rel(pos.x - player.x, pos.y - player.y, 0.0f);
    rel.Normalise();
    float tangentX = player.x - rel.y * 30.0f;
    float tangentY = player.y + rel.x * 30.0f;
    SteerAIBoatWithPhysicsHeadingForTarget(pVehicle, tangentX,
                                           tangentY, pSteerAngle,
                                           pGas, pBrake);
}

// 0x3BA1C8
void CCarCtrl::SteerAICarBlockingPlayerForwardAndBack(
    CVehicle* pCar, float* pSteerAngle, float* pGas, float* pBrake,
    bool* pHandBrake) {
    CVector player = FindPlayerCoors(-1);
    CVector playerSpeed = FindPlayerSpeed(-1);
    SteerTowards(pCar, player.x + playerSpeed.x * 30.0f,
                 player.y + playerSpeed.y * 30.0f, pSteerAngle,
                 pGas, pBrake, pHandBrake, 30.0f);
}

// 0x3BA3F0
void CCarCtrl::SteerAICarTowardsPointInEscort(
    CVehicle* pCar, CVehicle* pTargetCar, float OffsetX,
    float OffsetY, float* pSteerAngle, float* pGasPedal,
    float* pBrakePedal, bool* pHandBrake) {
    CVector targetPos = EntityPos(pTargetCar);
    CVector forward = ForwardVector(pTargetCar);
    CVector right(pTargetCar->m_pMat->xx, pTargetCar->m_pMat->yx,
                  0.0f);
    float aimX = targetPos.x + right.x * OffsetX +
                 forward.x * OffsetY;
    float aimY = targetPos.y + right.y * OffsetX +
                 forward.y * OffsetY;
    SteerAICarWithPhysicsHeadingForTarget(
        pCar, static_cast<CPhysical*>(pTargetCar), aimX, aimY,
        pSteerAngle, pGasPedal, pBrakePedal, pHandBrake);
}

// 0x3BAF68 / 0x3BB268 (INFERENSI park detail)
void CCarCtrl::SteerAICarParkPerpendicular(CVehicle* pCar,
                                           float* pSteerAngle,
                                           float* pGasPedal,
                                           float* pBrakePedal,
                                           bool* pHandBrake) {
    CVector target = At<CVector>(pCar, 0x51C);
    CVector pos = EntityPos(pCar);
    float dx = target.x - pos.x;
    float dy = target.y - pos.y;
    if (dx * dx + dy * dy < 1.0f) {
        *pSteerAngle = 0.0f;
        *pGasPedal = 0.0f;
        *pBrakePedal = 1.0f;
        *pHandBrake = true;
        At<uint8>(pCar, 0x4EB) = 0;
        return;
    }
    SteerTowards(pCar, target.x, target.y, pSteerAngle, pGasPedal,
                 pBrakePedal, pHandBrake, 5.0f);
}

void CCarCtrl::SteerAICarParkParallel(CVehicle* pCar,
                                      float* pSteerAngle,
                                      float* pGasPedal,
                                      float* pBrakePedal,
                                      bool* pHandBrake) {
    SteerAICarParkPerpendicular(pCar, pSteerAngle, pGasPedal,
                               pBrakePedal, pHandBrake);
}

// ---- heli/plane (INFERENSI control gains) ----
float FindFlightHeightAlias(void* plane, float angle)
    asm("_Z16FindFlightHeightP6CPlanef");
static float ClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// 0x3BD3F8
void CCarCtrl::FlyAIPlaneInCertainDirection(CPlane* pPlane) {
    CVehicle* veh = static_cast<CVehicle*>(pPlane);
    float desired = At<float>(veh, 0xBF4);
    CVector forward = ForwardVector(veh);
    float heading = CGeneral::GetATanOfXY(forward.x, forward.y);
    float diff = WrapAngle(desired - heading);
    At<float>(veh, 0xBC8) = ClampF(diff, -1.0f, 1.0f);
    At<float>(veh, 0xBD0) = ClampF(-diff, -0.9f, 0.9f);
    float flightHeight = FindFlightHeightAlias(pPlane, desired);
    CVector pos = EntityPos(veh);
    At<float>(veh, 0xBCC) =
        ClampF((flightHeight - pos.z) * 0.01f, -0.7f, 0.7f);
    At<float>(veh, 0xBD4) = 1.0f;
    if (pos.z > 50.0f)
        pPlane->SetGearUp();
}

// 0x3BDE78
void CCarCtrl::FlyAIHeliInCertainDirection(CHeli* pHeli,
                                           float Orientation,
                                           float Distance,
                                           bool bSlowDownAtTarget) {
    CVehicle* veh = static_cast<CVehicle*>(pHeli);
    CVector pos = EntityPos(veh);
    float targetX = pos.x + sinf(Orientation) * Distance;
    float targetY = pos.y + cosf(Orientation) * Distance;
    FlyAIHeliToTarget_FixedOrientation(
        pHeli, Orientation, CVector(targetX, targetY, pos.z),
        bSlowDownAtTarget);
}

// 0x3BE71C
void CCarCtrl::FlyAIHeliToTarget_FixedOrientation(
    CHeli* pHeli, float Orientation, CVector Target,
    bool bSlowDownAtTarget) {
    CVehicle* veh = static_cast<CVehicle*>(pHeli);
    CVector pos = EntityPos(veh);
    CVector forward = ForwardVector(veh);
    float heading = CGeneral::GetATanOfXY(forward.x, forward.y);
    At<float>(veh, 0xBCC) =
        ClampF(WrapAngle(Orientation - heading), -1.0f, 1.0f);
    float dx = Target.x - pos.x;
    float dy = Target.y - pos.y;
    float dist = sqrtf(dx * dx + dy * dy);
    float speed = bSlowDownAtTarget
                      ? ClampF(dist * 0.1f, 0.0f, 1.0f)
                      : 1.0f;
    float sinH = sinf(heading);
    float cosH = cosf(heading);
    float forwardDist = dx * sinH + dy * cosH;
    float rightDist = dx * cosH - dy * sinH;
    At<float>(veh, 0xBD0) =
        ClampF(-forwardDist * 0.01f * speed, -0.3f, 0.3f);
    At<float>(veh, 0xBD4) =
        ClampF(rightDist * 0.01f * speed, -0.3f, 0.3f);
    float desiredHeight = At<float>(veh, 0xBEC);
    At<float>(veh, 0xBD8) =
        ClampF((desiredHeight - pos.z) * 0.1f, -1.0f, 1.0f);
}

// 0x3BA72C
void CCarCtrl::GetAIPlaneToAttackPlayer(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CVector player = FindPlayerCoors(-1);
    CVector pos = EntityPos(veh);
    At<float>(veh, 0xBF4) =
        CGeneral::GetATanOfXY(player.x - pos.x, player.y - pos.y);
    FlyAIPlaneInCertainDirection(static_cast<CPlane*>(pVeh));
    CVehicle* playerVeh = FindPlayerVehicle(-1, false);
    if (playerVeh && playerVeh->GetVehicleAppearance() == 4)
        TriggerDogFightMoves(veh, playerVeh);
    TestWhetherToFirePlaneGuns(veh, FindPlayerEntity(-1));
}

// 0x3BA834
void CCarCtrl::SteerAIPlaneToFollowEntity(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CEntity* target = At<CEntity*>(veh, 0x550);
    if (!target)
        return;
    CVector tp = EntityPos(target);
    CVector pos = EntityPos(veh);
    At<float>(veh, 0xBF4) =
        CGeneral::GetATanOfXY(tp.x - pos.x, tp.y - pos.y);
    FlyAIPlaneInCertainDirection(static_cast<CPlane*>(pVeh));
}

// 0x3BA92C
void CCarCtrl::GetAIHeliToAttackPlayer(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CVector player = FindPlayerCoors(-1);
    CVector pos = EntityPos(veh);
    float angle =
        CGeneral::GetATanOfXY(player.x - pos.x, player.y - pos.y);
    float dist = sqrtf((player.x - pos.x) * (player.x - pos.x) +
                       (player.y - pos.y) * (player.y - pos.y));
    // bSlowDownAtTarget=false (TERAMATI disasm ab39a4ce
    // 0x3BAAA4 mov w1,wzr); tail-call FireHeliRocketsAtTarget
    // (0x3BAAE0 b) sesudah TestWhetherToFirePlaneGuns.
    FlyAIHeliInCertainDirection(static_cast<CHeli*>(pVeh), angle,
                                dist > 50.0f ? dist - 50.0f : 0.0f,
                                false);
    TestWhetherToFirePlaneGuns(veh, FindPlayerEntity(-1));
    FireHeliRocketsAtTarget(pVeh, FindPlayerEntity(-1));
}

// 0x3BAAF8
void CCarCtrl::SteerAIHeliToFollowEntity(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CEntity* target = At<CEntity*>(veh, 0x550);
    if (!target)
        return;
    CVector tp = EntityPos(target);
    CVector pos = EntityPos(veh);
    float angle =
        CGeneral::GetATanOfXY(tp.x - pos.x, tp.y - pos.y);
    float dist = sqrtf((tp.x - pos.x) * (tp.x - pos.x) +
                       (tp.y - pos.y) * (tp.y - pos.y));
    if (dist > 300.0f)
        FlyAIHeliInCertainDirection(static_cast<CHeli*>(pVeh),
                                    angle, dist - 50.0f, true);
    else
        FlyAIHeliToTarget_FixedOrientation(
            static_cast<CHeli*>(pVeh), angle, tp, true);
}

// 0x3BADCC
void CCarCtrl::SteerAIHeliAsPoliceHeli(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CVector player = FindPlayerCoors(-1);
    CVector pos = EntityPos(veh);
    float angle =
        CGeneral::GetATanOfXY(player.x - pos.x, player.y - pos.y);
    float dist = sqrtf((player.x - pos.x) * (player.x - pos.x) +
                       (player.y - pos.y) * (player.y - pos.y));
    At<float>(veh, 0xBEC) = player.z + 50.0f;
    FlyAIHeliInCertainDirection(
        static_cast<CHeli*>(pVeh), angle,
        dist > 230.0f ? dist - 50.0f : 0.0f, true);
}

// 0x3BAEDC
void CCarCtrl::SteerAIHeliFlyingAwayFromPlayer(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CVector player = FindPlayerCoors(-1);
    CVector pos = EntityPos(veh);
    float angle = CGeneral::GetATanOfXY(pos.x - player.x,
                                        pos.y - player.y);
    FlyAIHeliInCertainDirection(static_cast<CHeli*>(pVeh), angle,
                                1000.0f, false);
}

// 0x3BB534
void CCarCtrl::SteerAIHeliToLand(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CVector target = At<CVector>(veh, 0x51C);
    CVector pos = EntityPos(veh);
    float angle =
        CGeneral::GetATanOfXY(target.x - pos.x, target.y - pos.y);
    At<float>(veh, 0xBEC) = target.z;
    FlyAIHeliToTarget_FixedOrientation(static_cast<CHeli*>(pVeh),
                                       angle, target, true);
    At<float>(veh, 0xBD8) -= 0.05f;
}

// 0x3BB63C
void CCarCtrl::SteerAIHeliToKeepEntityInView(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CEntity* target = At<CEntity*>(veh, 0x550);
    if (!target)
        return;
    CVector tp = EntityPos(target);
    CVector pos = EntityPos(veh);
    float angle =
        CGeneral::GetATanOfXY(tp.x - pos.x, tp.y - pos.y);
    float jitter =
        (rand() & 0xFFFF) / 65536.0f * 0.002f - 0.001f;
    FlyAIHeliToTarget_FixedOrientation(
        static_cast<CHeli*>(pVeh), angle + jitter,
        CVector(tp.x, tp.y, tp.z + 100.0f), true);
}

// 0x3BB918
void CCarCtrl::GetAIPlaneToDoDogFight(CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CEntity* target = At<CEntity*>(veh, 0x550);
    if (!target)
        return;
    CVector tp = EntityPos(target);
    CVector pos = EntityPos(veh);
    float angle =
        CGeneral::GetATanOfXY(tp.x - pos.x, tp.y - pos.y);
    float jitter =
        ((rand() & 0xFFFF) / 65536.0f - 0.5f) * 0.5f;
    At<float>(veh, 0xBF4) = angle + jitter;
    FlyAIPlaneInCertainDirection(static_cast<CPlane*>(pVeh));
    TestWhetherToFirePlaneGuns(veh, target);
    // Tail-call (TERAMATI disasm ab39a4ce 0x3BBAC4 b).
    PossiblyFireHSMissile(veh, target);
}

// 0x3BBAC8
void CCarCtrl::GetAIPlaneToDoDogFightAgainstPlayer(
    CAutomobile* pVeh) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    CVehicle* playerVeh = FindPlayerVehicle(-1, false);
    At<CEntity*>(veh, 0x550) =
        playerVeh ? static_cast<CEntity*>(playerVeh)
                  : static_cast<CEntity*>(FindPlayerPed(-1));
    GetAIPlaneToDoDogFight(pVeh);
}

// 0x3BDA1C
void CCarCtrl::TriggerDogFightMoves(CVehicle* pPlane,
                                    CVehicle* pTargetPlane) {
    CVector pos = EntityPos(pPlane);
    CVector tp = EntityPos(pTargetPlane);
    float dist = sqrtf((tp.x - pos.x) * (tp.x - pos.x) +
                       (tp.y - pos.y) * (tp.y - pos.y));
    if (dist > 70.0f)
        return;
    float roll = ((rand() & 0xFFFF) / 65536.0f - 0.5f) * 1.4f;
    At<float>(pPlane, 0xBD0) = ClampF(roll, -0.7f, 0.7f);
    At<float>(pPlane, 0xBCC) =
        ((rand() & 0xFFFF) / 65536.0f - 0.5f) * 0.6f;
}

// 0x3BDC08
void CCarCtrl::TestWhetherToFirePlaneGuns(CVehicle* pPlane,
                                          CEntity* pTargetEntity) {
    if (!pTargetEntity)
        return;
    CVector pos = EntityPos(pPlane);
    CVector tp = EntityPos(pTargetEntity);
    CVector rel(tp.x - pos.x, tp.y - pos.y, tp.z - pos.z);
    float dist = sqrtf(rel.x * rel.x + rel.y * rel.y +
                       rel.z * rel.z);
    if (dist > 150.0f || dist == 0.0f)
        return;
    rel.Normalise();
    CVector forward = ForwardVector(pPlane);
    float dot = rel.x * forward.x + rel.y * forward.y +
                rel.z * forward.z;
    if (dot > 0.8f)
        pPlane->FireFixedMachineGuns();
}

// AddProjectile/DistToMathematicalLine di luar slice ini;
// deklarasi alias ke mangled asli (sink, bukan klaim isi).
// 0x6FE51C / 0x39D830.
void AddProjectileAlias(CEntity*, int32, CVector, float, CVector*,
                        CEntity*)
    asm("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType"
        "7CVectorfPS3_S1_");
float DistToMathematicalLineAlias(const CVector*, const CVector*,
                                  const CVector*)
    asm("_ZN10CCollision22DistToMathematicalLineEPK7CVectorS2_S2_");

// 0x3BDD08. Gerbang timer = bucket 2000 ms berubah (disasm
// ab39a4ce: now/2000 == prev/2000 -> return; magic 0x10624dd3
// lsr 39), dist di (30,160), dot(rel normal, forward) > 0.8,
// spawn = pos + forward*4 - up*3, weapon 20, speed 1.0,
// direction = &mat.xy, target = pTargetEntity (TERAMATI).
void CCarCtrl::PossiblyFireHSMissile(CVehicle* pPlane,
                                     CEntity* pTargetEntity) {
    if (!pTargetEntity)
        return;
    if (CTimer::m_snTimeInMilliseconds / 2000 ==
        CTimer::m_snPreviousTimeInMilliseconds / 2000)
        return;
    CVector pos = EntityPos(pPlane);
    CVector tp = EntityPos(pTargetEntity);
    CVector rel(tp.x - pos.x, tp.y - pos.y, tp.z - pos.z);
    float dist = sqrtf(rel.x * rel.x + rel.y * rel.y +
                       rel.z * rel.z);
    if (dist >= 160.0f || dist <= 30.0f)
        return;
    rel.Normalise();
    CMatrix* mat = pPlane->m_pMat;  // orig deref tanpa cek null
    CVector forward(mat->xy, mat->yy, mat->zy);
    if (rel.x * forward.x + rel.y * forward.y +
            rel.z * forward.z <=
        0.8f)
        return;
    CVector spawn(pos.x + forward.x * 4.0f - mat->xz * 3.0f,
                  pos.y + forward.y * 4.0f - mat->yz * 3.0f,
                  pos.z + forward.z * 4.0f - mat->zz * 3.0f);
    AddProjectileAlias(pPlane, 20, spawn, 1.0f, &forward,
                       pTargetEntity);
}

// 0x3BEAE8. Byte +0x6A3 harus 0 atau 4 ((b|4)==4), bucket
// 250 ms berubah, dist 3D < 80, jarak ke garis forward < 7,
// spawn = pos + forward*4 +- right*1.5 (tanda dari bit36
// now*0x10624dd3), weapon 19, speed 1.0, target nullptr
// (TERAMATI disasm ab39a4ce). Orig tanpa cek null target;
// cek dipertahankan (divergensi hanya kasus crash orig).
void CCarCtrl::FireHeliRocketsAtTarget(CAutomobile* pVeh,
                                       CEntity* pTarget) {
    CVehicle* veh = static_cast<CVehicle*>(pVeh);
    if ((At<uint8>(veh, 0x6A3) | 4) != 4)
        return;
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now / 250 ==
        CTimer::m_snPreviousTimeInMilliseconds / 250)
        return;
    if (!pTarget)
        return;
    CVector pos = EntityPos(veh);
    CVector tp = EntityPos(pTarget);
    float dist = sqrtf((tp.x - pos.x) * (tp.x - pos.x) +
                       (tp.y - pos.y) * (tp.y - pos.y) +
                       (tp.z - pos.z) * (tp.z - pos.z));
    if (dist >= 80.0f)
        return;
    CMatrix* mat = veh->m_pMat;
    CVector forward(mat->xy, mat->yy, mat->zy);
    CVector ahead(pos.x + forward.x, pos.y + forward.y,
                  pos.z + forward.z);
    if (DistToMathematicalLineAlias(&pos, &ahead, &tp) >= 7.0f)
        return;
    uint64 prod = static_cast<uint64>(now) * 0x10624DD3ull;
    float side = ((prod >> 36) & 1) ? -1.5f : 1.5f;
    CVector spawn(pos.x + forward.x * 4.0f + mat->xx * side,
                  pos.y + forward.y * 4.0f + mat->yx * side,
                  pos.z + forward.z * 4.0f + mat->zx * side);
    AddProjectileAlias(veh, 19, spawn, 1.0f, &forward, nullptr);
}

// 0x3AAFCC (INFERENSI walk detail; statics TERAMATI)
bool CCarCtrl::GenerateCarCreationCoors2(
    CVector Center, float DirectionX, float DirectionY,
    float RequiredDotProduct, bool bRequiredInside,
    float CreationDistOnScreen, float CreationDistOffScreen,
    CVector* pResult, CNodeAddress* pFromNode,
    CNodeAddress* pToNode, float* pFraction,
    bool bIgnoreSwitchedOff, bool bNoWater) {
    static CNodeAddress StoredNearestNode;
    static CNodeAddress StoredSecondNearestNode;
    static CNodeAddress StoredNearestNode_IncludingSwitchedOff;
    static CNodeAddress StoredSecondNearestNode_IncludingSwitchedOff;
    static CVector UpdateCoors;
    static uint32 UpdateTime = 0;
    uint32 now = CTimer::m_snTimeInMilliseconds;
    float dx = Center.x - UpdateCoors.x;
    float dy = Center.y - UpdateCoors.y;
    if (dx * dx + dy * dy > 100.0f || now > UpdateTime + 1000) {
        ThePaths.Find2NodesForCarCreation(
            Center, &StoredNearestNode, &StoredSecondNearestNode,
            false);
        ThePaths.Find2NodesForCarCreation(
            Center, &StoredNearestNode_IncludingSwitchedOff,
            &StoredSecondNearestNode_IncludingSwitchedOff, true);
        UpdateCoors = Center;
        UpdateTime = now;
    }
    CNodeAddress current = bIgnoreSwitchedOff
                               ? StoredNearestNode_IncludingSwitchedOff
                               : StoredNearestNode;
    if (current.IsEmpty() || !ThePaths.pNodes[current.Region])
        return false;
    for (int32 tries = 0; tries < 20; tries++) {
        CPathNode* node = ThePaths.GetNode(current);
        if (node->NumberAdjNodes == 0)
            return false;
        int32 idx = rand() % node->NumberAdjNodes;
        CNodeAddress next =
            ThePaths.pAdjacentNodes[current.Region]
                                   [node->IndexAdjacentNodes + idx];
        if (next.IsEmpty() || !ThePaths.pNodes[next.Region])
            continue;
        CVector from = node->GetCoors();
        CVector to = ThePaths.GetNode(next)->GetCoors();
        float fraction =
            (rand() & 0xFFFF) / 65536.0f;
        CVector point(from.x + (to.x - from.x) * fraction,
                      from.y + (to.y - from.y) * fraction,
                      from.z + (to.z - from.z) * fraction);
        float relX = point.x - Center.x;
        float relY = point.y - Center.y;
        float dist = sqrtf(relX * relX + relY * relY);
        bool onScreen = TheCamera.IsSphereVisible(point, 5.0f);
        float required = onScreen ? CreationDistOnScreen
                                  : CreationDistOffScreen;
        if (bRequiredInside ? dist > required : dist < required) {
            current = next;
            continue;
        }
        if (dist > 0.0f) {
            float dot = (relX * DirectionX + relY * DirectionY) /
                        dist;
            if (dot < RequiredDotProduct) {
                current = next;
                continue;
            }
        }
        if (bNoWater && ThePaths.GetNode(next)->WaterNode) {
            current = next;
            continue;
        }
        *pResult = point;
        *pFromNode = current;
        *pToNode = next;
        *pFraction = fraction;
        return true;
    }
    return false;
}

// 0x3BF388 (INFERENSI detail)
CAutomobile* CCarCtrl::GenerateOneEmergencyServicesCar(
    uint32 ModelIndex, CVector TargetCoors) {
    CVector playerPos = FindPlayerCentreOfWorld(-1);
    for (int32 tries = 0; tries < 10; tries++) {
        CVector result;
        CNodeAddress fromNode, toNode;
        float fraction = 0.0f;
        if (!GenerateCarCreationCoors2(
                playerPos, 0.0f, 0.0f, -1.0f, false, 60.0f,
                40.0f, &result, &fromNode, &toNode, &fraction,
                false, true))
            continue;
        if (AreaBlocked(result, 5.0f))
            continue;
        void* mem = CVehicle::operator new(sizeof(CAutomobile));
        CAutomobile* car = ::new (mem) CAutomobile(
            static_cast<int32>(ModelIndex), 1, 1);
        CVehicle* veh = static_cast<CVehicle*>(car);
        float ground = GroundHeight(result);
        if (ground > 1e9f) {
            DeleteVehicle(veh);
            continue;
        }
        result.z = ground +
                   veh->GetDistanceFromCentreOfMassToBaseOfModel();
        SetEntityPos(veh, result);
        At<CNodeAddress>(veh, 0x4C0) = fromNode;
        At<CNodeAddress>(veh, 0x4C4) = toNode;
        FindLinksToGoWithTheseNodes(veh);
        car->PlaceOnRoadProperly();
        CWorld::Add(veh);
        if (ModelIndex == 416 || ModelIndex == 407)
            CCarAI::AddAmbulanceOccupants(veh);
        else if (ModelIndex == 544 || ModelIndex == 407)
            CCarAI::AddFiretruckOccupants(veh);
        else
            CCarAI::AddPoliceCarOccupants(veh, false);
        (void)TargetCoors;
        return car;
    }
    return nullptr;
}

// 0x3BF808
bool CCarCtrl::ScriptGenerateOneEmergencyServicesCar(
    uint32 ModelIndex, CVector TargetCoors) {
    CAutomobile* car =
        GenerateOneEmergencyServicesCar(ModelIndex, TargetCoors);
    if (!car)
        return false;
    JoinCarWithRoadSystemGotoCoors(
        static_cast<CVehicle*>(car), TargetCoors, false, false);
    return true;
}

// 0x3ABC94 (INFERENSI detail; structure TERAMATI)
void CCarCtrl::GenerateOneRandomCar() {
    if (bCarIsBeingCreated)
        return;
    int32 totalCars = NumRandomCars + NumLawEnforcerCars +
                      NumMissionCars + NumParkedCars +
                      NumPermanentVehicles;
    float density = CarDensityMultiplier *
                    CPopulation::FindCarMultiplierMotorway();
    if (totalCars >= MaxNumberOfCarsInUse * density)
        return;
    int32 carRating = 0;
    int32 carModel = ChooseModel(&carRating);
    if (carModel < 0)
        return;
    if (!ModelLoaded(carModel)) {
        CStreaming::RequestModel(carModel, 0);
        return;
    }
    CVector playerPos = FindPlayerCentreOfWorld(-1);
    CVector playerSpeed = FindPlayerSpeed(-1);
    float dirX = playerSpeed.x;
    float dirY = playerSpeed.y;
    float length = sqrtf(dirX * dirX + dirY * dirY);
    if (length > 0.0f) {
        dirX /= length;
        dirY /= length;
    }
    CVector result;
    CNodeAddress fromNode, toNode;
    float fraction = 0.0f;
    bCarIsBeingCreated = true;
    bool found = GenerateCarCreationCoors2(
        playerPos, dirX, dirY, -0.5f, false, 80.0f, 50.0f,
        &result, &fromNode, &toNode, &fraction, false, true);
    bCarIsBeingCreated = false;
    if (!found)
        return;
    if (AreaBlocked(result, 5.0f))
        return;
    CVehicle* veh =
        GetNewVehicleDependingOnCarModel(carModel, 1);
    if (!veh)
        return;
    float ground = GroundHeight(result);
    if (ground > 1e9f) {
        DeleteVehicle(veh);
        return;
    }
    result.z =
        ground + veh->GetDistanceFromCentreOfMassToBaseOfModel();
    SetEntityPos(veh, result);
    At<CNodeAddress>(veh, 0x4C0) = fromNode;
    At<CNodeAddress>(veh, 0x4C4) = toNode;
    At<CNodeAddress>(veh, 0x4C8).SetEmpty();
    FindLinksToGoWithTheseNodes(veh);
    At<uint8>(veh, 0x4EA) = 0;
    At<uint8>(veh, 0x4EB) = 0;
    At<uint8>(veh, 0x500) = 13;
    At<float>(veh, 0x4F8) = 1.0f;
    veh->SetStatus(3);
    if (At<int32>(veh, 0x734) == 0 ||
        At<int32>(veh, 0x734) == 9)
        static_cast<CAutomobile*>(veh)->PlaceOnRoadProperly();
    CWorld::Add(veh);
    bool law = (VehicleFlags(veh) & 1) != 0;
    if (law) {
        veh->ChangeLawEnforcerState(1);
        CCarAI::AddPoliceCarOccupants(veh, false);
        At<uint8>(veh, 0x4EB) =
            static_cast<uint8>(
                CCarAI::FindPoliceCarMissionForWantedLevel());
    } else {
        SetUpDriverAndPassengersForVehicle(veh, carRating, 0,
                                           true, false, 99);
    }
    PickNextNodeRandomly(veh);
    if (carRating >= 14 && carRating <= 24 &&
        (rand() & 3) == 0)
        CreateConvoy(veh, carRating);
    CStreaming::PossiblyStreamCarOutAfterCreation(carModel);
}
