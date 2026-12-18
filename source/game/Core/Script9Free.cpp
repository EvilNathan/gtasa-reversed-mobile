// Script9Free — see Script9Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script9.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector).
// TheScripts.h cannot be included next to RunningScript.h
// (its placeholder CRunningScript), so external classes are
// declared minimally below with exact signatures (mangling
// TERAMATI from PLT relocations); coordinator dedupe. Entity
// fields are reached by raw offset, noted where the meaning
// is known and left as offsets where it is not (BELUM
// TERBUKTI). Data globals use asm-labelled aliases with the
// original mangled names (GOT relocations TERAMATI).
#include "Script9Free.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

class CEntity;
class CObject;
class CVehicle;
class CPed;
class CTrain;
class C2dEffect;
class CPointRoute;
struct RwMatrixTag;
struct RtQuat;
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
struct CRect {
    float left, top, right, bottom;
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);
struct CNodeAddress {
    uint32 value;
};
VALIDATE_SIZE(CNodeAddress, 0x4);
enum eDoors : int32;
enum ePanels : int32;
enum eWheels : int32;
enum eWeaponType : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskComplex : public CTask {};
class CTaskSimple : public CTask {};
// Base-object ctor/dtor variants the original calls directly.
extern "C" void TaskComplexC2(void*)
    asm("_ZN12CTaskComplexC2Ev");
extern "C" void TaskSimpleC2(void*) asm("_ZN11CTaskSimpleC2Ev");
extern "C" void TaskSimpleD2(void*) asm("_ZN11CTaskSimpleD2Ev");
class CTaskComplexSequence : public CTask {
public:
    void AddTask(CTask*);
};
class CTaskSimpleClearLookAt : public CTask {
public:
    CTaskSimpleClearLookAt();
};
class CTaskSimpleTriggerLookAt : public CTask {
public:
    CTaskSimpleTriggerLookAt(CEntity*, int32, int32, RwV3d, uint8,
                             float, int32, int32);
};
class CTaskSimpleGunControl : public CTask {
public:
    CTaskSimpleGunControl(CEntity*, const CVector*, const CVector*,
                          int8, int16, int32);
};
class CTaskSimpleThrowControl : public CTask {
public:
    CTaskSimpleThrowControl(CEntity*, const CVector*);
};
class CTaskComplexDestroyCar : public CTask {
public:
    CTaskComplexDestroyCar(CVehicle*, uint32, uint32, uint32);
};
class CTaskComplexEvasiveDiveAndGetUp : public CTask {
public:
    CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int32,
                                    const CVector&, bool);
};
// C2 base-object variant used by 1701 (vtable overwritten
// afterwards with DiveFromAttachedEntityAndGetUp).
extern "C" void EvasiveDiveC2(void*, CVehicle*, int32,
                              const CVector&, bool)
    asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb");
class CTaskComplexShuffleSeats : public CTask {
public:
    CTaskComplexShuffleSeats(CVehicle*);
};
class CTaskComplexPartnerChat : public CTask {
public:
    CTaskComplexPartnerChat(char*, CPed*, uint8, float, int32,
                            uint8, uint8, CVector);
};
class CTaskComplexTurnToFaceEntityOrCoord : public CTask {
public:
    CTaskComplexTurnToFaceEntityOrCoord(const CVector&, float,
                                        float);
};
class CTaskComplexSitDownThenIdleThenStandUp : public CTask {
public:
    CTaskComplexSitDownThenIdleThenStandUp(int32, uint8, uint8);
};
class CTaskComplexArrestPed : public CTask {
public:
    CTaskComplexArrestPed(CPed*);
};
class CTaskComplexCarDriveMission : public CTask {
public:
    CTaskComplexCarDriveMission(CVehicle*, CEntity*, int32, int32,
                                float);
};
class CTaskComplexDrivePointRoute : public CTask {
public:
    CTaskComplexDrivePointRoute(CVehicle*, const CPointRoute&,
                                float, int32, int32, float, int32);
};
class CTaskComplexGoToPointAiming : public CTask {
public:
    CTaskComplexGoToPointAiming(int32, const CVector&, CEntity*,
                                CVector, float, float);
};
class CTaskSimpleCarSetTempAction : public CTask {
public:
    CTaskSimpleCarSetTempAction(CVehicle*, int32, int32);
};
class CTaskSimpleRunAnim : public CTask {
public:
    CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, bool);
};
class CTaskSimpleTogglePedThreatScanner : public CTask {
public:
    void ProcessPed(CPed*);
};

class CTheScripts {
public:
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type);
    static int32 GetNewUniqueScriptThingIndex(int32, uint8);
    static int32 AddScriptSearchLight(float, float, float,
                                      CEntity*, float, float,
                                      float, float, float);
    static void RemoveScriptSearchLight(int32);
    static bool IsEntityWithinSearchLight(int32, CEntity*);
    static void AttachSearchlightToSearchlightObject(
        int32, CObject*, CObject*, CObject*, float, float, float);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
    void RemoveEntityFromList(int32 handle, uint8 type);
};
class CScriptResourceManager {
public:
    bool RemoveFromResourceManager(int32, uint32, CRunningScript*);
};
class CStuckCarCheck {
public:
    bool IsCarInStuckCarArray(int32);
};
class CEntity {
public:
    void RegisterReference(CEntity**);
    void CleanUpOldReference(CEntity**);
    float GetDistanceFromCentreOfMassToBaseOfModel();
};
class CPhysical {
public:
    void AttachEntityToEntity(CEntity*, CVector, CVector);
    void AttachEntityToEntity(CEntity*, CVector*, RtQuat*);
    void DettachEntityFromEntity(float, float, float, bool);
};
class CPed {
public:
    void AttachPedToBike(CEntity*, CVector, uint16, float, float,
                         eWeaponType);
    void RemoveWeaponForScriptedCutscene();
    void ReplaceWeaponForScriptedCutscene();
    void RemoveWeaponWhenEnteringVehicle(int32);
};
class CPedIntelligence {
public:
    void ClearTasks(bool, bool);
};
class CPedGroup {
public:
    void Process();
};
class CPedGroupMembership {
public:
    bool IsLeader(const CPed*) const;
    bool IsMember(const CPed*) const;
    void RemoveMember(CPed*);
};
class CPedGroupIntelligence {
public:
    void SetGroupDecisionMakerType(int32);
};
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed*);
};
class CPlayerPed {
public:
    static void RemovePlayerPed(int32);
};
class CVehicle {
public:
    int32 AddVehicleUpgrade(int32);
    void RemoveVehicleUpgrade(int32);
    void SetRemap(int32);
};
class CAutomobile {
public:
    void PopDoor(int32, eDoors, bool);
    void FixDoor(int32, eDoors);
    void PopPanel(int32, ePanels, bool);
    void FixPanel(int32, ePanels);
    void FixTyre(eWheels);
    float GetCarRoll();
};
class CDamageManager {
public:
    static int32 GetCarNodeIndexFromDoor(eDoors);
    static int32 GetCarNodeIndexFromPanel(ePanels);
};
class CVehicleModelInfo {
public:
    void SetCustomCarPlateText(char*);
    int32 GetNumRemaps();
    class CLinkedUpgradeList {
    public:
        int32 FindOtherUpgrade(int16) const;
    };
};
class CTrain {
public:
    static void CreateMissionTrain(CVector, bool, uint32, CTrain**,
                                   CTrain**, int32, int32, bool);
    static CTrain* FindCaboose(CTrain*);
    static void SetTrainSpeed(CTrain*, float);
    static void SetTrainCruiseSpeed(CTrain*, float);
    static void DisableRandomTrains(bool);
    static void RemoveAllTrains();
    static void RemoveMissionTrains();
    static void ReleaseMissionTrains();
};
class CVehicleRecording {
public:
    static void SetPlaybackSpeed(CVehicle*, float);
    static void SkipForwardInRecording(CVehicle*, float);
    static void StartPlaybackRecordedCar(CVehicle*, uint32, bool,
                                         bool);
    static void SkipToEndAndStopPlaybackRecordedCar(CVehicle*);
};
class CStreaming {
public:
    static void RequestVehicleUpgrade(int32, int32);
    static bool HasVehicleUpgradeLoaded(int32);
    static void SetMissionDoesntRequireModel(int32);
};
class CRadar {
public:
    static int32 SetEntityBlip(eBlipType, int32, uint32,
                               eBlipDisplay, char*);
    static void ChangeBlipScale(int32, int32);
    static int32 GetActualBlipArrayIndex(int32);
};
class CStats {
public:
    static float GetStatValue(uint16);
};
class CPickups {
public:
    static int32 GetActualPickupIndex(int32);
};
class CFireManager {
public:
    int32 GetNumFiresInRange(CVector*, float);
    CVector* GetScriptFireCoords(int16);
};
class CCheckpoints {
public:
    static void* PlaceMarker(uint32, uint16, CVector&, CVector&,
                             float, uint8, uint8, uint8, uint8,
                             uint16, float, int16);
    static void DeleteCP(uint32, uint16);
};
class CTagManager {
public:
    static void SetAlphaInArea(CRect&, uint8);
    static int32 GetPercentageTaggedInArea(CRect&);
};
class CPathFind {
public:
    CNodeAddress FindNthNodeClosestToCoors(CVector, uint8, float,
                                           bool, bool, int32, bool,
                                           bool, CNodeAddress*);
    CVector FindNodeCoorsForScript(CNodeAddress, bool*);
    float FindNodeOrientationForCarPlacement(CNodeAddress);
};
class CDecisionMakerTypesFileLoader {
public:
    static void GetGrpDMName(int32, char*);
    static int32 LoadDecisionMaker(const char*, uint8, uint8,
                                   int32);
    static void UnloadDecisionMaker(int32);
};
class CCarCtrl {
public:
    static bool JoinCarWithRoadSystemGotoCoors(CVehicle*,
                                               const CVector&,
                                               bool, bool);
};
class CWorld {
public:
    static float FindGroundZForCoord(float, float);
    static bool GetIsLineOfSightClear(const CVector&,
                                      const CVector&, bool, bool,
                                      bool, bool, bool, bool,
                                      bool);
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void TakeControlAttachToEntity(CEntity*, CEntity*, CVector&,
                                   CVector&, float, int16, int32);
    void StartCooperativeCamMode();
};
VALIDATE_SIZE(CCamera, 0xDB0);
class IKChainManager_c {
public:
    void LookAt(char*, CPed*, CEntity*, int32, int32, RwV3d*,
                uint8, float, int32, int32, uint8);
    bool IsLooking(CPed*);
    void AbortLookAt(CPed*, int32);
};
class FxSystem_c {
public:
    void Play();
    void Stop();
    void PlayAndKill();
    void Kill();
};
class FxManager_c {
public:
    FxSystem_c* CreateFxSystem(char*, RwV3d*, RwMatrixTag*, uint8);
    FxSystem_c* CreateFxSystem(char*, RwMatrixTag*, RwMatrixTag*,
                               uint8);
};
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void CreateMatFromVec(RwMatrixTag*, CVector*, CVector*);
};
VALIDATE_SIZE(Fx_c, 0xA8);
class CWeaponInfo {
public:
    static CWeaponInfo* GetWeaponInfo(eWeaponType, int8);
};
class CPedAttractorManager {
public:
    CPed* GetPedUsingEffect(const C2dEffect*, const CEntity*);
};
CPedAttractorManager* GetPedAttractorManager();
class CPedScriptedTaskRecord {
public:
    static int32 GetStatus(const CPed*, int32);
};
void FireOneInstantHitRound(CVector*, CVector*, int32);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams"); // 0xA001AC
extern char ext_theCamera[] asm("TheCamera");
extern char ext_thePaths[] asm("ThePaths");
extern char ext_fxMan[] asm("g_fxMan");
extern char ext_fx[] asm("g_fx");
extern char ext_ikChainMan[] asm("g_ikChainMan");
extern char ext_fireManager[] asm("gFireManager");
extern uint8 ext_gbLARiots asm("gbLARiots");

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10
    int32 _pad14;
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
VALIDATE_OFFSET(PoolView, size, 0x10);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern char ext_usedObjectArray[]
    asm("_ZN11CTheScripts15UsedObjectArrayE"); // stride 0x1C
extern char ext_scriptCheckpointArray[]
    asm("_ZN11CTheScripts21ScriptCheckpointArrayE"); // 20 x 0x10
extern char ext_scriptResourceManager[]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
extern char ext_scriptSearchLightArray[]
    asm("_ZN11CTheScripts22ScriptSearchLightArrayE"); // stride 0x98
extern char ext_scriptEffectSystemArray[]
    asm("_ZN11CTheScripts23ScriptEffectSystemArrayE"); // 32 x 0x10
extern uint16 ext_numberOfScriptCheckpoints
    asm("_ZN11CTheScripts25NumberOfScriptCheckpointsE");
extern char ext_stuckCars[] asm("_ZN11CTheScripts9StuckCarsE");
extern char ext_msEffects[]
    asm("_ZN18CScripted2dEffects10ms_effectsE"); // stride 0x40
extern char ext_msUserLists[]
    asm("_ZN18CScripted2dEffects12ms_userListsE"); // stride 0x24
extern char ext_msTaskSequence[]
    asm("_ZN14CTaskSequences15ms_taskSequenceE"); // stride 0x70
extern int32 ext_msIActiveSequence
    asm("_ZN14CTaskSequences18ms_iActiveSequenceE");
extern char ext_pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern uint8 ext_activeGroups[]
    asm("_ZN10CPedGroups15ms_activeGroupsE");
extern char ext_aPickUps[] asm("_ZN8CPickups8aPickUpsE");
extern int32 ext_maxPlayerDistance
    asm("_ZN10CGameLogic17MaxPlayerDistanceE");
extern uint8 ext_bLimitPlayerDistance
    asm("_ZN10CGameLogic20bLimitPlayerDistanceE");
extern uint8 ext_bPlayersCanBeInSeparateCars
    asm("_ZN10CGameLogic27bPlayersCanBeInSeparateCarsE");
extern uint8 ext_bPlayersCannotTargetEachother
    asm("_ZN10CGameLogic29bPlayersCannotTargetEachotherE");
extern int32 ext_cutsceneLoadStatus
    asm("_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE");
extern uint8 ext_bAllowEmergencyServices
    asm("_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE");
extern uint32 ext_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 ext_desiredMoveState
    asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE");
extern char ext_linkedUpgrades[]
    asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE");
extern char ext_pointRoute[]
    asm("_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE");
extern int32 ext_sitDownDuration
    asm("_ZN38CTaskComplexSitDownThenIdleThenStandUp12ms_iDurationE");
extern float ext_headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern float ext_headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern char ext_leaveAnyCarVtable[]
    asm("_ZTV23CTaskComplexLeaveAnyCar");
extern char ext_toggleThreatVtable[]
    asm("_ZTV33CTaskSimpleTogglePedThreatScanner");
extern char ext_diveAttachedVtable[]
    asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp");
extern char ext_seekStandardVtable[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
extern char ext_seekRadiusVtable[]
    asm("_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE");
extern char ext_seekCalcStandardVtable[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard");
extern char ext_seekCalcRadiusVtable[]
    asm("_ZTV41CEntitySeekPosCalculatorRadiusAngleOffset");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}
void SetF(int32 i, float f) { std::memcpy(&ScriptParams[i], &f, 4); }

template <typename T>
T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& Field(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}
// Zero an 8-byte slot at a 4-mod-8 offset (0x44/0x34): the
// original zeroing store spans two 32-bit fields, so a
// Field<uint64> reference there is misaligned (formal UB,
// UBSan alignment). memcpy writes the same 8 zero bytes.
void ZeroField64(void* base, std::size_t off) {
    const uint64 zero = 0;
    std::memcpy(static_cast<uint8*>(base) + off, &zero, 8);
}

// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08). No null
// check, as in the original.
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
}

// Checked pool lookup exactly as inlined in the original:
// negative handle or generation mismatch -> nullptr (no bounds
// check on the index — quirk kept).
template <typename T>
T* PoolGet(PoolView* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(pool->objects + index * stride);
}
// Unchecked pool lookup as inlined in the original: index only.
template <typename T>
T* PoolAt(PoolView* pool, int32 handle, int32 stride) {
    uint32 index = static_cast<uint32>(handle) >> 8;
    return reinterpret_cast<T*>(pool->objects +
                                static_cast<std::size_t>(index) *
                                    stride);
}
CPed* GetPed(int32 h) { return PoolGet<CPed>(ext_pedPool, h, 0x9C8); }
CVehicle* GetVehicle(int32 h) {
    return PoolGet<CVehicle>(ext_vehiclePool, h, 0xC68);
}
CObject* GetObject(int32 h) {
    return PoolGet<CObject>(ext_objectPool, h, 0x220);
}
CPed* PedAt(int32 h) { return PoolAt<CPed>(ext_pedPool, h, 0x9C8); }
CVehicle* VehicleAt(int32 h) {
    return PoolAt<CVehicle>(ext_vehiclePool, h, 0xC68);
}
CObject* ObjectAt(int32 h) {
    return PoolAt<CObject>(ext_objectPool, h, 0x220);
}

// Handle recomputed from a pool element pointer, as inlined
// (pool.h:386-388).
int32 PoolHandle(PoolView* pool, const void* elem, int32 stride) {
    std::size_t index =
        (static_cast<const uint8*>(elem) - pool->objects) / stride;
    return pool->flags[index] | static_cast<int32>(index << 8);
}

// Model index from a script model parameter: negative means
// UsedObjectArray[-model].modelIndex (stride 0x1C, +0x18).
int32 UsedObjectModel(int32 model) {
    if (model >= 0)
        return model;
    return Field<int32>(ext_usedObjectArray,
                        static_cast<std::size_t>(-model) * 0x1C +
                            0x18);
}

// Virtual call through the vtable byte offset the original
// loads (TERAMATI per call site).
template <typename Fn, typename... Args>
auto VCall(void* obj, std::size_t vtableOff, Args... args) {
    void* vtable = Field<void*>(obj, 0);
    Fn fn = reinterpret_cast<Fn>(Field<void*>(vtable, vtableOff));
    return fn(obj, args...);
}

// AutoPilot mode byte (+0x4EA) setter as inlined
// (AutoPilot.h:251-254): modes 57..59 are left alone.
void SetAutoPilotMode(void* vehicle, uint8 mode) {
    uint8& cur = Field<uint8>(vehicle, 0x4EA);
    if (static_cast<uint32>(cur - 0x39) >= 3)
        cur = mode;
}

// Task allocation with the original's explicit size
// (CTask::operator new(size) + placement ctor, TERAMATI).
template <typename T, typename... Args>
T* MakeTask(std::size_t size, Args... args) {
    return new (CTask::operator new(size)) T(args...);
}

// AddTask on the active sequence, no bounds check on
// ms_iActiveSequence (TERAMATI).
void AddTaskToActiveSequence(CTask* task) {
    reinterpret_cast<CTaskComplexSequence*>(
        ext_msTaskSequence +
        static_cast<std::size_t>(ext_msIActiveSequence) * 0x70)
        ->AddTask(task);
}

void MissionAdd(CRunningScript* script, int32 handle, uint8 type) {
    if (script->IsThisAMissionScript)
        reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
            ->AddEntityToList(handle, type);
}
void MissionRemove(CRunningScript* script, int32 handle,
                   uint8 type) {
    if (script->IsThisAMissionScript)
        reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
            ->RemoveEntityFromList(handle, type);
}

// AddScriptEffectSystem inlined (script9.cpp:142-152): first
// free of 32 entries (stride 0x10, bool +0, ptr +8); quirk:
// a full array writes entry 32, one past the end.
int32 AddScriptEffectSystemInline(FxSystem_c* fx) {
    int32 index = 0;
    while (index < 32 &&
           Field<uint8>(ext_scriptEffectSystemArray,
                        static_cast<std::size_t>(index) * 0x10))
        index++;
    char* entry = ext_scriptEffectSystemArray +
                  static_cast<std::size_t>(index) * 0x10;
    Field<FxSystem_c*>(entry, 0x8) = fx;
    Field<uint8>(entry, 0x0) = 1;
    return CTheScripts::GetNewUniqueScriptThingIndex(index, 1);
}

// Fx create tail shared by 1611/1641..1646: failure stores
// -1, success registers the handle (mission list type 4).
void StoreFxResult(CRunningScript* script, FxSystem_c* fx) {
    if (!fx) {
        P(0) = -1;
    } else {
        P(0) = AddScriptEffectSystemInline(fx);
        MissionAdd(script, P(0), 4);
    }
    script->StoreParameters(1);
}

// Look-at duration quirk (1621/1705): -1 -> 20000, -2 -> the
// bit pattern 0x0F00423F as an int (TERAMATI mov/movk).
int32 LookAtDuration(int32 dur) {
    if (dur == -1)
        return 20000;
    if (dur == -2)
        return 0x0F00423F;
    return dur;
}

constexpr float kDegToRad = 3.1415927f / 180.0f;

} // namespace

// 0x42627C, script9.cpp:1208, switch at :1436. Opcodes
// 1602..1699; out of range (incl. 1600/1601) and 1604, 1605,
// 1609, 1624, 1680..1686 return 0xFF, unimplemented in-range
// opcodes return 0 (TERAMATI jump table at 0x743CAC).
int8 CRunningScript::ProcessCommands1600To1699(int32 commandId) {
    switch (commandId) {
    case 1604:
    case 1605:
    case 1609:
    case 1624:
    case 1680:
    case 1681:
    case 1682:
    case 1683:
    case 1684:
    case 1685:
    case 1686:
        return static_cast<int8>(0xFF);

    case 1629:
    case 1630:
    case 1631:
    case 1632:
        // Result discarded, falls into the label read (quirk).
        (void)GetIndexOfGlobalVariable();
        [[fallthrough]];
    case 1633:
    case 1634: {
        char label[0x46];
        ReadTextLabelFromScript(label, 0x46);
        break;
    }
    case 1635:
    case 1636: {
        char label[0x46];
        ReadTextLabelFromScript(label, 0x46);
        CollectParameters(1);
        break;
    }

    case 1602: { // is ped using 2d effect
        CollectParameters(2);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(1), 6);
        if (static_cast<uint32>(idx) > 0x3F) {
            UpdateCompareFlag(0);
            break;
        }
        const C2dEffect* effect = reinterpret_cast<const C2dEffect*>(
            ext_msEffects + static_cast<std::size_t>(idx) * 0x40);
        CPed* pedUsing = GetPedAttractorManager()->GetPedUsingEffect(
            effect, nullptr);
        bool result;
        if (P(0) == -1)
            result = pedUsing != nullptr;
        else
            result = GetPed(P(0)) == pedUsing;
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 1603: { // set active sequence task type field +0x60
        CollectParameters(2);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 4);
        if (static_cast<uint32>(idx) > 0x3F)
            break;
        Field<int32>(ext_msTaskSequence +
                         static_cast<std::size_t>(
                             ext_msIActiveSequence) *
                             0x70,
                     0x60) = P(1);
        break;
    }
    case 1606: { // scripted task status / primary task type
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (CPedScriptedTaskRecord::GetStatus(ped, 0x618) == 0) {
            P(0) = -1;
        } else {
            // Null ped dereferenced here (quirk kept).
            void* taskMgr = Field<void*>(ped, 0x538);
            void* primary = Field<void*>(taskMgr, 0x20);
            P(0) = primary ? Field<int32>(primary, 0x1C) : -1;
        }
        StoreParameters(1);
        break;
    }
    case 1607: { // clear look-at
        CollectParameters(1);
        if (P(0) == -1) {
            AddTaskToActiveSequence(
                MakeTask<CTaskSimpleClearLookAt>(0x10));
        } else {
            CPed* ped = GetPed(P(0));
            IKChainManager_c* ik =
                reinterpret_cast<IKChainManager_c*>(ext_ikChainMan);
            if (ik->IsLooking(ped))
                ik->AbortLookAt(ped, 500);
        }
        break;
    }
    case 1608: {
        CollectParameters(2);
        CPed* ped = PedAt(P(0)); // unchecked
        Field<int32>(Field<void*>(ped, 0x538), 0x178) = P(1);
        break;
    }
    case 1611: { // create fx system at point
        char label[0x20];
        ReadTextLabelFromScript(label, 0x20);
        CollectParameters(4);
        // Next-parameter index result discarded (quirk).
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 1);
        RwV3d vec{F(0), F(1), F(2)};
        if (vec.z <= -100.0f)
            vec.z = CWorld::FindGroundZForCoord(vec.x, vec.y);
        FxSystem_c* fx =
            reinterpret_cast<FxManager_c*>(ext_fxMan)
                ->CreateFxSystem(label, &vec, nullptr,
                                 P(3) != 0 ? 1 : 0);
        StoreFxResult(this, fx);
        break;
    }
    case 1612:
    case 1614:
    case 1615:
    case 1616: { // fx play/stop/play-and-kill/kill
        CollectParameters(1);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 1);
        if (idx < 0)
            break;
        FxSystem_c* fx = Field<FxSystem_c*>(
            ext_scriptEffectSystemArray +
                static_cast<std::size_t>(idx) * 0x10,
            0x8);
        if (!fx)
            break;
        if (commandId == 1612)
            fx->Play();
        else if (commandId == 1614)
            fx->Stop();
        else if (commandId == 1615)
            fx->PlayAndKill();
        else
            fx->Kill();
        if (commandId == 1615 || commandId == 1616) {
            // RemoveScriptEffectSystem inlined.
            int32 idx2 =
                CTheScripts::GetActualScriptThingIndex(P(0), 1);
            if (idx2 != -1) {
                char* entry =
                    ext_scriptEffectSystemArray +
                    static_cast<std::size_t>(idx2) * 0x10;
                Field<uint8>(entry, 0x0) = 0;
                Field<FxSystem_c*>(entry, 0x8) = nullptr;
            }
            MissionRemove(this, P(0), 4);
        }
        break;
    }
    case 1618:
    case 1619: { // stat value as int / as float bits
        CollectParameters(1);
        float value =
            CStats::GetStatValue(static_cast<uint16>(P(0)));
        if (commandId == 1618)
            P(0) = static_cast<int32>(value); // fcvtzs
        else
            SetF(0, value);
        StoreParameters(1);
        break;
    }
    case 1620: { // object flag bit 0x20000000 at +0x64
        CollectParameters(2);
        CObject* object = ObjectAt(P(0)); // unchecked
        uint32& flags = Field<uint32>(object, 0x64);
        if (P(1) != 0)
            flags |= 0x20000000u;
        else
            flags &= ~0x20000000u;
        break;
    }
    case 1621: { // look at object
        CollectParameters(3);
        int32 dur = LookAtDuration(P(2));
        CObject* object = GetObject(P(1));
        if (P(0) == -1) {
            AddTaskToActiveSequence(
                MakeTask<CTaskSimpleTriggerLookAt>(
                    0x40, reinterpret_cast<CEntity*>(object), dur,
                    -1, RwV3d{0.0f, 0.0f, 0.0f}, uint8(1), 0.25f,
                    1000, 3));
        } else {
            CPed* ped = GetPed(P(0));
            reinterpret_cast<IKChainManager_c*>(ext_ikChainMan)
                ->LookAt(const_cast<char*>(
                             "COMMAND_TASK_LOOK_AT_OBJECT"),
                         ped, reinterpret_cast<CEntity*>(object),
                         dur, -1, nullptr, 0, 0.25f, 1000, 3, 1);
        }
        break;
    }
    case 1622: { // wrap angle to [0,360]
        CollectParameters(1);
        float angle = F(0);
        while (angle < 0.0f)
            angle += 360.0f;
        while (angle > 360.0f)
            angle -= 360.0f;
        SetF(0, angle);
        StoreParameters(1);
        break;
    }
    case 1623: { // pop car door component (vtable calls)
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 node = CDamageManager::GetCarNodeIndexFromDoor(
            static_cast<eDoors>(P(1)));
        // Null vehicle dereferenced for vtable (quirk kept).
        int32 check = VCall<int32 (*)(void*, int32)>(
            vehicle, 0x110, P(1));
        if (check & 1)
            break;
        void* component =
            Field<void*>(vehicle,
                         static_cast<std::size_t>(node) * 8 +
                             0x800);
        if (!component)
            break;
        VCall<void (*)(void*, void*, int32, int32, int32, float)>(
            vehicle, 0xE0, nullptr, node, P(1), 1, 1.0f);
        break;
    }
    case 1627: { // pickup coordinates
        CollectParameters(1);
        int32 idx = CPickups::GetActualPickupIndex(P(0));
        if (idx == -1) {
            P(0) = 0;
            P(1) = 0;
            P(2) = static_cast<int32>(0xC2C80000u); // -100.0f
        } else {
            char* pickup =
                ext_aPickUps + static_cast<std::size_t>(idx) * 0x24;
            SetF(0, Field<int16>(pickup, 0x14) * 0.125f);
            SetF(1, Field<int16>(pickup, 0x16) * 0.125f);
            SetF(2, Field<int16>(pickup, 0x18) * 0.125f);
        }
        StoreParameters(3);
        break;
    }
    case 1628: { // unload decision maker
        CollectParameters(1);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 7);
        if (idx <= 0x13 &&
            reinterpret_cast<CScriptResourceManager*>(
                ext_scriptResourceManager)
                ->RemoveFromResourceManager(
                    P(0), 3, this))
            CDecisionMakerTypesFileLoader::UnloadDecisionMaker(idx);
        MissionRemove(this, P(0), 9);
        break;
    }
    case 1637: { // ped model index (unchecked)
        CollectParameters(1);
        P(0) = Field<int16>(PedAt(P(0)), 0x32);
        StoreParameters(1);
        break;
    }
    case 1639: { // gun control task
        CollectParameters(5);
        CVector vec{F(1), F(2), F(3)};
        CTask* task = MakeTask<CTaskSimpleGunControl>(
            0x50, nullptr, &vec, nullptr, int8(0), int16(500),
            P(4));
        GivePedScriptedTask(P(0), task, 1639);
        break;
    }
    case 1640: { // throw/gun control task
        CollectParameters(5);
        CVector vec{F(1), F(2), F(3)};
        CTask* task = nullptr;
        if (P(0) != -1) {
            CPed* ped = PedAt(P(0)); // unchecked
            int32 slot = Field<int8>(ped, 0x8DC);
            int32 weaponType = Field<int32>(
                ped, 0x730 + static_cast<std::size_t>(slot) * 0x20);
            CWeaponInfo* info = CWeaponInfo::GetWeaponInfo(
                static_cast<eWeaponType>(weaponType), 1);
            if (Field<uint8>(info, 0x19) & 1)
                task = MakeTask<CTaskSimpleThrowControl>(0x30,
                                                         nullptr,
                                                         &vec);
        }
        if (!task)
            task = MakeTask<CTaskSimpleGunControl>(
                0x50, nullptr, &vec, nullptr, int8(3), int16(5),
                P(4));
        GivePedScriptedTask(P(0), task, 1640);
        break;
    }
    case 1641:
    case 1642:
    case 1643:
    case 1644:
    case 1645:
    case 1646: { // fx attached to ped/vehicle/object
        char label[0x20];
        ReadTextLabelFromScript(label, 0x20);
        bool withMat = (commandId & 1) == 0;
        CollectParameters(withMat ? 8 : 5);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 1);
        void* entity;
        if (commandId <= 1642)
            entity = GetPed(P(0));
        else if (commandId <= 1644)
            entity = GetVehicle(P(0));
        else
            entity = GetObject(P(0));
        RwV3d vec{F(1), F(2), F(3)};
        if (vec.z <= -100.0f)
            vec.z = CWorld::FindGroundZForCoord(vec.x, vec.y);
        // Null entity dereferenced at +0x20 (quirk kept).
        void* clump = Field<void*>(entity, 0x20);
        if (!clump) {
            VCall<void (*)(void*)>(entity, 0x40);
            clump = Field<void*>(entity, 0x20);
        }
        if (!clump) {
            P(0) = -1;
            StoreParameters(1);
            break;
        }
        RwMatrixTag* frameMat = reinterpret_cast<RwMatrixTag*>(
            static_cast<uint8*>(Field<void*>(clump, 0x8)) + 0x20);
        FxSystem_c* fx;
        if (withMat) {
            CVector vec2{F(4), F(5), F(6)};
            CVector vecCopy{vec.x, vec.y, vec.z};
            alignas(16) char mat[64];
            reinterpret_cast<Fx_c*>(ext_fx)->CreateMatFromVec(
                reinterpret_cast<RwMatrixTag*>(mat), &vecCopy,
                &vec2);
            fx = reinterpret_cast<FxManager_c*>(ext_fxMan)
                     ->CreateFxSystem(
                         label,
                         reinterpret_cast<RwMatrixTag*>(mat),
                         frameMat, P(7) != 0 ? 1 : 0);
        } else {
            fx = reinterpret_cast<FxManager_c*>(ext_fxMan)
                     ->CreateFxSystem(label, &vec, frameMat,
                                      P(4) != 0 ? 1 : 0);
        }
        StoreFxResult(this, fx);
        break;
    }
    case 1650: {
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexDestroyCar>(
            0x38, GetVehicle(P(1)), uint32(0), uint32(0),
            uint32(0));
        GivePedScriptedTask(P(0), task, 1650);
        break;
    }
    case 1651: {
        CollectParameters(4);
        CVector vec{F(1), F(2), 0.0f};
        vec.Normalise();
        CTask* task = MakeTask<CTaskComplexEvasiveDiveAndGetUp>(
            0x38, nullptr, P(3), vec, true);
        GivePedScriptedTask(P(0), task, 1651);
        break;
    }
    case 1652: { // custom car plate text
        CollectParameters(1);
        char label[9];
        ReadTextLabelFromScript(label, 9);
        for (int i = 0; i < 8; i++)
            if (label[i] == '_' || label[i] == '\0')
                label[i] = ' ';
        label[8] = '\0';
        void* info = ext_modelInfoPtrs[P(0)];
        if (!info)
            break;
        if ((VCall<int32 (*)(void*)>(info, 0x28) & 0xFF) != 6)
            break;
        if (!Field<void*>(info, 0x50))
            break;
        reinterpret_cast<CVehicleModelInfo*>(info)
            ->SetCustomCarPlateText(label);
        break;
    }
    case 1654: {
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexShuffleSeats>(
            0x48, GetVehicle(P(1)));
        // Handle re-read from ScriptParams (TERAMATI).
        GivePedScriptedTask(P(0), task, 1654);
        break;
    }
    case 1655: { // partner chat
        CollectParameters(4);
        CPed* partner = GetPed(P(1));
        // csinv quirk: 4, or -5 when P(3) == 0.
        int32 arg = P(3) == 0 ? -5 : 4;
        CTask* task = MakeTask<CTaskComplexPartnerChat>(
            0x90,
            const_cast<char*>("COMMAND_TASK_CHAT_WITH_CHAR"),
            partner, uint8(P(2) != 0 ? 1 : 0), 0.5f, arg,
            uint8(1), uint8(1), CVector{0.0f, 0.0f, 0.0f});
        GivePedScriptedTask(P(0), task, 1655);
        break;
    }
    case 1657:
    case 1660: { // camera attach, 9 params
        CollectParameters(9);
        CEntity* entity2 =
            commandId == 1657
                ? reinterpret_cast<CEntity*>(GetVehicle(P(0)))
                : reinterpret_cast<CEntity*>(GetPed(P(0)));
        CVector vec1{F(1), F(2), F(3)};
        CVector vec2{F(4), F(5), F(6)};
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->TakeControlAttachToEntity(nullptr, entity2, vec1,
                                        vec2, F(7), 1, P(8));
        break;
    }
    case 1658:
    case 1659:
    case 1661:
    case 1662: { // camera attach, 7 params
        CollectParameters(7);
        CVector vec1{F(1), F(2), F(3)};
        // vec2 stack slot is never written in these cases in
        // the original (TERAMATI): uninitialised local passed
        // by reference — quirk kept.
        CVector vec2;
        CEntity* entity1;
        CEntity* entity2;
        if (commandId == 1658) {
            entity1 = reinterpret_cast<CEntity*>(GetVehicle(P(0)));
            entity2 = reinterpret_cast<CEntity*>(GetVehicle(P(4)));
        } else if (commandId == 1659) {
            entity1 = reinterpret_cast<CEntity*>(GetVehicle(P(0)));
            entity2 = reinterpret_cast<CEntity*>(GetPed(P(4)));
        } else if (commandId == 1661) {
            entity1 = reinterpret_cast<CEntity*>(GetVehicle(P(4)));
            entity2 = reinterpret_cast<CEntity*>(GetPed(P(0)));
        } else {
            entity1 = reinterpret_cast<CEntity*>(GetPed(P(4)));
            entity2 = reinterpret_cast<CEntity*>(GetPed(P(0)));
        }
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->TakeControlAttachToEntity(entity1, entity2, vec1,
                                        vec2, F(5), 1, P(6));
        break;
    }
    case 1663: { // vehicle byte +0x61A bits 3..4 from P(1)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0)); // unchecked
        uint8& byte = Field<uint8>(vehicle, 0x61A);
        byte = static_cast<uint8>((byte & ~0x18u) |
                                  ((P(1) & 3) << 3));
        break;
    }
    case 1664: { // user list add
        CollectParameters(2);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 6);
        if (static_cast<uint32>(idx) > 0x3F)
            break;
        char* entry =
            ext_msUserLists + static_cast<std::size_t>(idx) * 0x24;
        Field<uint8>(entry, 0x20) = 1;
        for (int slot = 0; slot < 4; slot++) {
            if (Field<int32>(entry, slot * 4) == -1) {
                Field<int32>(entry, slot * 4) = -2;
                Field<int32>(entry, slot * 4 + 0x10) = P(1);
                break;
            }
        }
        break;
    }
    case 1665:
    case 1690:
    case 1691: { // attach object to vehicle/object/ped
        CollectParameters(8);
        CObject* object = GetObject(P(0));
        CEntity* target;
        if (commandId == 1665)
            target = reinterpret_cast<CEntity*>(GetVehicle(P(1)));
        else if (commandId == 1690)
            target = reinterpret_cast<CEntity*>(GetObject(P(1)));
        else
            target = reinterpret_cast<CEntity*>(GetPed(P(1)));
        CVector offset{F(2), F(3), F(4)};
        CVector angles{F(5) * kDegToRad, F(6) * kDegToRad,
                       F(7) * kDegToRad};
        reinterpret_cast<CPhysical*>(object)->AttachEntityToEntity(
            target, offset, angles);
        break;
    }
    case 1666:
    case 1668: { // detach object / vehicle
        CollectParameters(5);
        void* entity = commandId == 1666
                           ? static_cast<void*>(GetObject(P(0)))
                           : static_cast<void*>(GetVehicle(P(0)));
        if (!entity)
            break;
        if (!Field<void*>(entity, 0x150))
            break;
        reinterpret_cast<CPhysical*>(entity)
            ->DettachEntityFromEntity(F(1) * kDegToRad,
                                      F(2) * -kDegToRad, F(3),
                                      P(4) != 0);
        break;
    }
    case 1667: { // attach vehicle to vehicle
        CollectParameters(8);
        CVehicle* vehicle = GetVehicle(P(0));
        CVehicle* target = GetVehicle(P(1));
        if (F(2) <= -999.9f) {
            reinterpret_cast<CPhysical*>(vehicle)
                ->AttachEntityToEntity(
                    reinterpret_cast<CEntity*>(target), nullptr,
                    nullptr);
        } else {
            CVector offset{F(2), F(3), F(4)};
            CVector angles{F(5) * kDegToRad, F(6) * kDegToRad,
                           F(7) * kDegToRad};
            reinterpret_cast<CPhysical*>(vehicle)
                ->AttachEntityToEntity(
                    reinterpret_cast<CEntity*>(target), offset,
                    angles);
        }
        break;
    }
    case 1669:
    case 1670: { // is object/vehicle attached
        CollectParameters(1);
        void* entity = commandId == 1669
                           ? static_cast<void*>(GetObject(P(0)))
                           : static_cast<void*>(GetVehicle(P(0)));
        UpdateCompareFlag(
            entity && Field<void*>(entity, 0x150) ? 1 : 0);
        break;
    }
    case 1671: { // clear ped tasks (unchecked)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        reinterpret_cast<CPedIntelligence*>(
            Field<void*>(ped, 0x538))
            ->ClearTasks(true, true);
        break;
    }
    case 1672: { // toggle ped threat scanner
        CollectParameters(4);
        alignas(8) char buf[0x18];
        TaskSimpleC2(buf);
        CTaskSimple* task =
            reinterpret_cast<CTaskSimple*>(buf);
        Field<void*>(task, 0) = ext_toggleThreatVtable + 0x10;
        Field<uint8>(task, 0x10) = P(1) != 0 ? 1 : 0;
        Field<uint8>(task, 0x11) = P(2) != 0 ? 1 : 0;
        Field<uint8>(task, 0x12) = P(3) != 0 ? 1 : 0;
        if (P(0) == -1) {
            void* heap = CTask::operator new(0x18);
            std::memcpy(heap, buf, 0x18);
            AddTaskToActiveSequence(
                reinterpret_cast<CTask*>(heap));
        } else {
            CPed* ped = GetPed(P(0));
            reinterpret_cast<CTaskSimpleTogglePedThreatScanner*>(
                task)
                ->ProcessPed(ped);
            TaskSimpleD2(task);
        }
        break;
    }
    case 1673:
    case 1674: { // pop/fix door
        CollectParameters(commandId == 1673 ? 3 : 2);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 node = CDamageManager::GetCarNodeIndexFromDoor(
            static_cast<eDoors>(P(1)));
        if (commandId == 1673)
            reinterpret_cast<CAutomobile*>(vehicle)->PopDoor(
                node, static_cast<eDoors>(P(1)), P(2) != 0);
        else
            reinterpret_cast<CAutomobile*>(vehicle)->FixDoor(
                node, static_cast<eDoors>(P(1)));
        break;
    }
    case 1675: { // everyone leave car
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        // Null vehicle dereferenced at +0x5A0 (quirk kept).
        auto makeLeaveTask = [](int32 delay) {
            void* mem = CTask::operator new(0x20);
            TaskComplexC2(mem);
        CTaskComplex* task =
            reinterpret_cast<CTaskComplex*>(mem);
            Field<void*>(task, 0) = ext_leaveAnyCarVtable + 0x10;
            Field<int32>(task, 0x18) = delay;
            Field<int16>(task, 0x1C) = 1;
            return reinterpret_cast<CTask*>(task);
        };
        void* driver = Field<void*>(vehicle, 0x5A0);
        if (driver)
            GivePedScriptedTask(
                PoolHandle(ext_pedPool, driver, 0x9C8),
                makeLeaveTask(0), 1675);
        for (int32 i = 0;
             i < Field<uint8>(vehicle, 0x5EC); i++) {
            void* passenger = Field<void*>(
                vehicle, 0x5A8 + static_cast<std::size_t>(i) * 8);
            int32 delay =
                250 + i * 500 +
                static_cast<int32>(
                    (std::rand() & 0xFFFF) *
                    1.52587890625e-05f * 500.0f);
            if (passenger)
                GivePedScriptedTask(
                    PoolHandle(ext_pedPool, passenger, 0x9C8),
                    makeLeaveTask(delay), 1675);
        }
        break;
    }
    case 1676: { // player ped field +0x8E0 set?
        CollectParameters(1);
        void* playerPed = Field<void*>(
            ext_players + static_cast<std::size_t>(P(0)) * 0x1D8, 0);
        UpdateCompareFlag(Field<void*>(playerPed, 0x8E0) ? 1 : 0);
        break;
    }
    case 1677:
    case 1678: { // camera position (+ target offset for 1678)
        char* cam = ext_theCamera +
                    Field<uint8>(ext_theCamera, 0x5F) * 0x228;
        if (commandId == 1677) {
            SetF(0, Field<float>(cam, 0x2EC));
            SetF(1, Field<float>(cam, 0x2F0));
            SetF(2, Field<float>(cam, 0x2F4));
        } else {
            SetF(0, Field<float>(cam, 0x2EC) +
                        Field<float>(cam, 0x2E0));
            SetF(1, Field<float>(cam, 0x2F0) +
                        Field<float>(cam, 0x2E4));
            SetF(2, Field<float>(cam, 0x2F4) +
                        Field<float>(cam, 0x2E8));
        }
        StoreParameters(3);
        break;
    }
    case 1687:
    case 1688: { // pop/fix panel
        CollectParameters(commandId == 1687 ? 3 : 2);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 node = CDamageManager::GetCarNodeIndexFromPanel(
            static_cast<ePanels>(P(1)));
        if (commandId == 1687)
            reinterpret_cast<CAutomobile*>(vehicle)->PopPanel(
                node, static_cast<ePanels>(P(1)), P(2) != 0);
        else
            reinterpret_cast<CAutomobile*>(vehicle)->FixPanel(
                node, static_cast<ePanels>(P(1)));
        break;
    }
    case 1689: { // fix tyre (null vehicle passed through)
        CollectParameters(2);
        reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
            ->FixTyre(static_cast<eWheels>(P(1)));
        break;
    }
    case 1698: { // vehicle velocity x50 (unchecked)
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        SetF(0, Field<float>(vehicle, 0x68) * 50.0f);
        SetF(1, Field<float>(vehicle, 0x6C) * 50.0f);
        SetF(2, Field<float>(vehicle, 0x70) * 50.0f);
        StoreParameters(3);
        break;
    }
    case 1699: {
        CollectParameters(1);
        P(0) = Field<int32>(VehicleAt(P(0)), 0xB0);
        StoreParameters(1);
        break;
    }
    default:
        if (commandId >= 1602 && commandId <= 1699)
            return 0;
        return static_cast<int8>(0xFF);
    }
    return 0;
}

// 0x42878C, script9.cpp:4970, switch at :5222. Opcodes
// 1700..1799; out of range and 1720, 1740, 1741, 1747, 1748
// return 0xFF, unimplemented in-range opcodes return 0
// (TERAMATI jump table at 0x743E34). The prologue's CRect
// constant {1e6,-1e6,-1e6,1e6} (0x739080) is overwritten by
// the tag-area cases before use.
int8 CRunningScript::ProcessCommands1700To1799(int32 commandId) {
    switch (commandId) {
    case 1720:
    case 1740:
    case 1741:
    case 1747:
    case 1748:
        return static_cast<int8>(0xFF);

    case 1701: { // dive from attached entity and get up
        CollectParameters(2);
        void* mem = CTask::operator new(0x38);
        CVector zero{0.0f, 0.0f, 0.0f};
        EvasiveDiveC2(mem, nullptr, P(1), zero, true);
        Field<void*>(mem, 0) = ext_diveAttachedVtable + 0x10;
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(mem),
                            1701);
        break;
    }
    case 1703: { // attach ped to bike
        CollectParameters(9);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        ped->AttachPedToBike(
            reinterpret_cast<CEntity*>(vehicle),
            CVector{F(2), F(3), F(4)},
            static_cast<uint16>(P(5)), F(6) * kDegToRad,
            F(7) * kDegToRad, static_cast<eWeaponType>(P(8)));
        break;
    }
    case 1704: { // seek entity, radius/angle offset (inline)
        CollectParameters(5);
        CPed* target = GetPed(P(1));
        void* mem = CTask::operator new(0x68);
        TaskComplexC2(mem);
        CTaskComplex* task =
            reinterpret_cast<CTaskComplex*>(mem);
        Field<void*>(task, 0) = ext_seekRadiusVtable + 0x10;
        Field<CPed*>(task, 0x18) = target;
        if (P(2) < 0) {
            Field<int32>(task, 0x20) = 50000;
            Field<int32>(task, 0x24) = 1000;
        } else {
            Field<int32>(task, 0x20) = P(2);
            Field<int32>(task, 0x24) = 1000;
        }
        // Constant block 0x744070: {1.0f, 2.0f, 0.0f, 2.0f}.
        Field<float>(task, 0x28) = 1.0f;
        Field<float>(task, 0x2C) = 2.0f;
        Field<float>(task, 0x30) = 0.0f;
        Field<float>(task, 0x34) = 2.0f;
        Field<uint64>(task, 0x38) = 0;
        Field<uint16>(task, 0x40) = 0;
        ZeroField64(task, 0x44);
        Field<uint16>(task, 0x4C) = 0;
        Field<void*>(task, 0x50) = ext_seekCalcRadiusVtable + 0x10;
        Field<int32>(task, 0x58) = P(3);
        Field<float>(task, 0x5C) = F(4) * kDegToRad;
        Field<int32>(task, 0x60) = ext_desiredMoveState;
        ext_desiredMoveState = 6;
        uint8& flag = Field<uint8>(task, 0x64);
        flag = static_cast<uint8>((flag & 0xF0) | 3);
        if (target)
            reinterpret_cast<CEntity*>(target)->RegisterReference(
                &Field<CEntity*>(task, 0x18));
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            1704);
        break;
    }
    case 1705: { // look at coord
        CollectParameters(5);
        int32 dur = LookAtDuration(P(4));
        RwV3d vec{F(1), F(2), F(3)};
        if (P(0) == -1) {
            AddTaskToActiveSequence(
                MakeTask<CTaskSimpleTriggerLookAt>(
                    0x40, nullptr, dur, -1, vec, uint8(1), 0.25f,
                    1000, 3));
        } else {
            CPed* ped = GetPed(P(0));
            reinterpret_cast<IKChainManager_c*>(ext_ikChainMan)
                ->LookAt(const_cast<char*>(
                             "COMMAND_TASK_LOOK_AT_COORD"),
                         ped, nullptr, dur, -1, &vec, 0, 0.25f,
                         500, 6, 1);
        }
        break;
    }
    case 1706:
        CollectParameters(1);
        UpdateCompareFlag(0);
        break;
    case 1707: { // weapon for scripted cutscene
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (P(1) != 0) {
            ped->RemoveWeaponForScriptedCutscene();
        } else {
            ped->ReplaceWeaponForScriptedCutscene();
            if (Field<uint8>(ped, 0x585) & 1)
                ped->RemoveWeaponWhenEnteringVehicle(0);
        }
        break;
    }
    case 1708: { // ped speed x50 (unchecked)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        void* src = ped;
        if (Field<uint8>(ped, 0x585) & 1) {
            void* other = Field<void*>(ped, 0x708);
            if (other)
                src = other;
        } else {
            src = nullptr;
        }
        float vx = src ? Field<float>(src, 0x68) : 0.0f;
        float vy = src ? Field<float>(src, 0x6C) : 0.0f;
        float vz = src ? Field<float>(src, 0x70) : 0.0f;
        // Original reads velocity through the null-selected
        // pointer only in the bit-set path; bit-clear stores
        // 0 via the same magnitude code on a zeroed source
        // (TERAMATI tail 0x42A738). Magnitude fmadd order:
        SetF(0, std::sqrt(std::fmaf(vy, vy, vx * vx) + vz * vz) *
                    50.0f);
        StoreParameters(1);
        break;
    }
    case 1709: { // set group decision maker type
        CollectParameters(2);
        int32 group =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        if (static_cast<uint32>(group) > 7)
            break;
        int32 type;
        if (P(1) == -1)
            type = -1;
        else
            type = CTheScripts::GetActualScriptThingIndex(P(1), 7);
        reinterpret_cast<CPedGroupIntelligence*>(
            ext_pedGroups +
            static_cast<std::size_t>(group) * 0x4A0 + 0x60)
            ->SetGroupDecisionMakerType(type);
        break;
    }
    case 1710: { // load group decision maker
        CollectParameters(1);
        char label[0x40];
        CDecisionMakerTypesFileLoader::GetGrpDMName(P(0), label);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 7);
        int32 loaded =
            CDecisionMakerTypesFileLoader::LoadDecisionMaker(
                label, 1, IsThisAMissionScript, -1);
        P(0) = CTheScripts::GetNewUniqueScriptThingIndex(loaded,
                                                         7);
        StoreParameters(1);
        MissionAdd(this, P(0), 9);
        break;
    }
    case 1711: { // player ped intelligence byte +0xA0
        CollectParameters(2);
        void* playerPed = Field<void*>(
            ext_players + static_cast<std::size_t>(P(0)) * 0x1D8, 0);
        void* intelligence = Field<void*>(playerPed, 0x540);
        Field<uint8>(intelligence, 0xA0) = P(1) != 0 ? 1 : 0;
        break;
    }
    case 1712: { // sit down then idle then stand up
        CollectParameters(2);
        int32 duration = P(1) == -1 ? ext_sitDownDuration : P(1);
        CTask* task =
            MakeTask<CTaskComplexSitDownThenIdleThenStandUp>(
                0x20, duration, uint8(0), uint8(0));
        GivePedScriptedTask(P(0), task, 1712);
        break;
    }
    case 1713:
    case 1729: { // add script searchlight (1729: on vehicle)
        CollectParameters(commandId == 1713 ? 8 : 9);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 2);
        CEntity* entity = nullptr;
        int32 base = 0;
        if (commandId == 1729) {
            entity =
                reinterpret_cast<CEntity*>(GetVehicle(P(0)));
            base = 1;
        }
        P(0) = CTheScripts::AddScriptSearchLight(
            F(base), F(base + 1), F(base + 2), entity,
            F(base + 3), F(base + 4), F(base + 5), F(base + 6),
            F(base + 7));
        MissionAdd(this, P(0), 11);
        StoreParameters(1);
        break;
    }
    case 1714: { // remove script searchlight
        CollectParameters(1);
        if (CTheScripts::GetActualScriptThingIndex(P(0), 2) >= 0) {
            CTheScripts::RemoveScriptSearchLight(P(0));
            MissionRemove(this, P(0), 11);
        }
        break;
    }
    case 1715: // searchlight exists?
        CollectParameters(1);
        UpdateCompareFlag(
            CTheScripts::GetActualScriptThingIndex(P(0), 2) >= 0
                ? 1
                : 0);
        break;
    case 1716: { // move searchlight between two points (inline)
        CollectParameters(8);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 2);
        if (idx < 0)
            break;
        char* entry = ext_scriptSearchLightArray +
                      static_cast<std::size_t>(idx) * 0x98;
        float oldX = Field<float>(entry, 0x14);
        float oldY = Field<float>(entry, 0x18);
        Field<float>(entry, 0x28) = F(1);
        Field<float>(entry, 0x2C) = F(2);
        Field<float>(entry, 0x30) = F(3);
        Field<float>(entry, 0x34) = F(4);
        Field<float>(entry, 0x38) = F(5);
        Field<float>(entry, 0x3C) = F(6);
        float dx1 = oldX - F(1);
        float dy1 = oldY - F(2);
        float dx2 = oldX - F(4);
        float dy2 = oldY - F(5);
        float dist1 = std::fmaf(dx1, dx1, dy1 * dy1);
        float dist2 = std::fmaf(dx2, dx2, dy2 * dy2);
        Field<uint8>(entry, 0x03) = dist1 <= dist2 ? 0x81 : 0x82;
        Field<int32>(entry, 0x40) = P(7);
        CEntity** ref = &Field<CEntity*>(entry, 0x50);
        if (*ref)
            (*ref)->CleanUpOldReference(ref);
        *ref = nullptr;
        break;
    }
    case 1717: { // move searchlight to point (inline)
        CollectParameters(5);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 2);
        if (idx < 0)
            break;
        char* entry = ext_scriptSearchLightArray +
                      static_cast<std::size_t>(idx) * 0x98;
        Field<float>(entry, 0x28) = F(1);
        Field<float>(entry, 0x2C) = F(2);
        Field<float>(entry, 0x30) = F(3);
        ZeroField64(entry, 0x34);
        Field<uint32>(entry, 0x3C) = 0;
        Field<uint8>(entry, 0x03) = 0x84;
        Field<int32>(entry, 0x40) = P(4);
        CEntity** ref = &Field<CEntity*>(entry, 0x50);
        if (*ref)
            (*ref)->CleanUpOldReference(ref);
        *ref = nullptr;
        break;
    }
    case 1718:
    case 1719:
    case 1727: { // attach searchlight to ped (1718/1719, P(1)
                 // ped, P(2) float) / vehicle (1727)
        CollectParameters(3);
        CEntity* entity =
            commandId == 1727
                ? reinterpret_cast<CEntity*>(GetVehicle(P(1)))
                : reinterpret_cast<CEntity*>(GetPed(P(1)));
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 2);
        if (idx < 0)
            break;
        char* entry = ext_scriptSearchLightArray +
                      static_cast<std::size_t>(idx) * 0x98;
        Field<uint8>(entry, 0x03) = 0x83;
        Field<uint64>(entry, 0x28) = 0;
        Field<uint64>(entry, 0x30) = 0;
        Field<uint64>(entry, 0x38) = 0;
        Field<int32>(entry, 0x40) = P(2);
        CEntity** ref = &Field<CEntity*>(entry, 0x50);
        if (*ref)
            (*ref)->CleanUpOldReference(ref);
        *ref = entity;
        // Null entity dereferenced by RegisterReference call
        // on it (quirk kept).
        entity->RegisterReference(ref);
        break;
    }
    case 1721: // cutscene loaded?
        UpdateCompareFlag(ext_cutsceneLoadStatus == 2 ? 1 : 0);
        break;
    case 1722: { // turn to face coord
        CollectParameters(4);
        CVector vec{F(1), F(2), F(3)};
        CTask* task =
            MakeTask<CTaskComplexTurnToFaceEntityOrCoord>(
                0x38, vec, ext_headingChangeRateFrac,
                ext_headingTolerance);
        GivePedScriptedTask(P(0), task, 1722);
        break;
    }
    case 1723: { // drive point route
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(1));
        CTask* task = new (CTask::operator new(0x40))
            CTaskComplexDrivePointRoute(
                vehicle,
                *reinterpret_cast<const CPointRoute*>(
                    ext_pointRoute),
                F(2), 2, -1, -1.0f, 0);
        GivePedScriptedTask(P(0), task, 1723);
        break;
    }
    case 1724: { // fire one instant hit round
        CollectParameters(7);
        CVector from{F(0), F(1), F(2)};
        CVector to{F(3), F(4), F(5)};
        FireOneInstantHitRound(&from, &to, P(6));
        break;
    }
    case 1725: { // line of sight clear?
        CollectParameters(11);
        CVector from{F(0), F(1), F(2)};
        CVector to{F(3), F(4), F(5)};
        bool result = CWorld::GetIsLineOfSightClear(
            from, to, P(6) != 0, P(7) != 0, P(8) != 0, P(9) != 0,
            P(10) != 0, false, false);
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 1726: { // car roll
        CollectParameters(1);
        SetF(0, reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
                    ->GetCarRoll());
        StoreParameters(1);
        break;
    }
    case 1728: // vehicle within searchlight?
        CollectParameters(2);
        UpdateCompareFlag(CTheScripts::IsEntityWithinSearchLight(
                              P(0),
                              reinterpret_cast<CEntity*>(
                                  GetVehicle(P(1))))
                              ? 1
                              : 0);
        break;
    case 1730: { // go to point aiming
        CollectParameters(11);
        CPed* target = GetPed(P(7));
        CVector vec{F(1), F(2), F(3)};
        CTask* task = MakeTask<CTaskComplexGoToPointAiming>(
            0x50, P(4), vec, reinterpret_cast<CEntity*>(target),
            CVector{F(8), F(9), F(10)}, F(5), F(6));
        GivePedScriptedTask(P(0), task, 1730);
        break;
    }
    case 1731: { // fires in range
        CollectParameters(4);
        CVector vec{F(0), F(1), F(2)};
        P(0) = reinterpret_cast<CFireManager*>(ext_fireManager)
                   ->GetNumFiresInRange(&vec, F(3));
        StoreParameters(1);
        break;
    }
    case 1732: { // set entity blip (searchlight)
        CollectParameters(1);
        (void)CTheScripts::GetActualScriptThingIndex(P(0), 2);
        (void)CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        int32 blip = CRadar::SetEntityBlip(
            static_cast<eBlipType>(6), P(0), 0,
            static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::ChangeBlipScale(blip, 3);
        P(0) = blip;
        StoreParameters(1);
        break;
    }
    case 1733: { // skip to end of recorded car playback
        CollectParameters(1);
        CVehicleRecording::SkipToEndAndStopPlaybackRecordedCar(
            GetVehicle(P(0)));
        break;
    }
    case 1735: { // car set temp action
        CollectParameters(4);
        CVehicle* vehicle = P(1) == -1 ? nullptr : GetVehicle(P(1));
        CTask* task = MakeTask<CTaskSimpleCarSetTempAction>(
            0x80, vehicle, P(2), P(3));
        GivePedScriptedTask(P(0), task, 1735);
        break;
    }
    case 1736:
        CollectParameters(1);
        ext_gbLARiots = P(0) != 0 ? 1 : 0;
        break;
    case 1737: { // remove ped from group
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        CPedGroup* group = CPedGroups::GetPedsGroup(ped);
        if (!group)
            break;
        CPedGroupMembership* membership =
            reinterpret_cast<CPedGroupMembership*>(
                reinterpret_cast<uint8*>(group) + 0x10);
        if (membership->IsLeader(ped))
            break;
        membership->RemoveMember(ped);
        group->Process();
        break;
    }
    case 1738: { // attach searchlight to searchlight object
        CollectParameters(7);
        CObject* obj1 = GetObject(P(1));
        CObject* obj2 = GetObject(P(2));
        CObject* obj3 = GetObject(P(3));
        CTheScripts::AttachSearchlightToSearchlightObject(
            P(0), obj1, obj2, obj3, F(4), F(5), F(6));
        break;
    }
    case 1743:
        CollectParameters(1);
        break;
    case 1744:
        CollectParameters(1);
        ext_bAllowEmergencyServices = P(0) != 0 ? 1 : 0;
        break;
    case 1745:
    case 1746: { // read text label into script variable
        int32* var = GetPointerToScriptVariable(
            commandId == 1745 ? 2 : 1);
        char label[16];
        ReadTextLabelFromScript(label, 16);
        std::strncpy(reinterpret_cast<char*>(var), label, 16);
        break;
    }
    case 1749: { // create checkpoint (inline)
        CollectParameters(8);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 3);
        int32 type = P(0);
        CVector vec1{F(1), F(2), F(3)};
        CVector vec2{F(4), F(5), F(6)};
        float radius = F(7);
        // First free of 20 entries; quirk: full array writes
        // entry 20, one past the end.
        int32 index = 0;
        while (index < 20 &&
               Field<uint8>(ext_scriptCheckpointArray,
                            static_cast<std::size_t>(index) * 0x10))
            index++;
        char* entry = ext_scriptCheckpointArray +
                      static_cast<std::size_t>(index) * 0x10;
        Field<uint8>(entry, 0x0) = 1;
        int32 handle =
            CTheScripts::GetNewUniqueScriptThingIndex(index, 3);
        // Colours from _GLOBAL__sub_I_script9.cpp CRGBA
        // initializers; type > 9 leaves the colour registers
        // unset in the original (quirk kept, BELUM TERBUKTI
        // values on that path).
        uint8 r = 0, g = 0, b = 0, a = 0; // original leaves colour regs unset for type outside 0..9 (quirk, batch11)
        if (static_cast<uint32>(type - 3) <= 6) {
            r = 255; g = 0; b = 0; a = 0x60; // COLMISSIONTORUS
        } else if (static_cast<uint32>(type) <= 2) {
            r = 255; g = 0; b = 0; a = 100; // COLMISSIONTUBE
        }
        void* marker = CCheckpoints::PlaceMarker(
            static_cast<uint32>(handle),
            static_cast<uint16>(type), vec1, vec2, 0.075f, r, g,
            b, a, 0x400, radius, 0);
        Field<void*>(entry, 0x8) = marker;
        P(0) = handle;
        ext_numberOfScriptCheckpoints++;
        MissionAdd(this, P(0), 12);
        StoreParameters(1);
        break;
    }
    case 1750: { // delete checkpoint (inline)
        CollectParameters(1);
        if (CTheScripts::GetActualScriptThingIndex(P(0), 3) < 0)
            break;
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 3);
        if (idx != -1) {
            char* entry = ext_scriptCheckpointArray +
                          static_cast<std::size_t>(idx) * 0x10;
            Field<uint8>(entry, 0x0) = 0;
            void* marker = Field<void*>(entry, 0x8);
            if (marker)
                CCheckpoints::DeleteCP(
                    Field<uint32>(marker, 0x4),
                    Field<uint16>(marker, 0x0));
            Field<void*>(entry, 0x8) = nullptr;
            ext_numberOfScriptCheckpoints--;
        }
        MissionRemove(this, P(0), 12);
        break;
    }
    case 1751:
        CollectParameters(1);
        CTrain::DisableRandomTrains(P(0) == 0);
        break;
    case 1752: { // create mission train
        CollectParameters(5);
        CTrain* train = nullptr;
        CTrain::CreateMissionTrain(
            CVector{F(1), F(2), F(3)}, P(4) != 0,
            static_cast<uint32>(P(0)), &train, nullptr, -1, -1,
            true);
        P(0) = PoolHandle(ext_vehiclePool, train, 0xC68);
        StoreParameters(1);
        break;
    }
    case 1753:
        CTrain::RemoveMissionTrains();
        break;
    case 1754:
        CTrain::ReleaseMissionTrains();
        break;
    case 1755:
        CTrain::RemoveAllTrains();
        break;
    case 1756:
        CollectParameters(2);
        CTrain::SetTrainSpeed(
            reinterpret_cast<CTrain*>(GetVehicle(P(0))), F(1));
        break;
    case 1757:
        CollectParameters(2);
        CTrain::SetTrainCruiseSpeed(
            reinterpret_cast<CTrain*>(GetVehicle(P(0))), F(1));
        break;
    case 1758: { // find caboose
        CollectParameters(1);
        CTrain* caboose = CTrain::FindCaboose(
            reinterpret_cast<CTrain*>(GetVehicle(P(0))));
        P(0) = PoolHandle(ext_vehiclePool, caboose, 0xC68);
        StoreParameters(1);
        break;
    }
    case 1759:
        CollectParameters(1);
        CPlayerPed::RemovePlayerPed(P(0));
        break;
    case 1760:
        CollectParameters(1);
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->StartCooperativeCamMode();
        break;
    case 1761: { // car drive mission
        CollectParameters(6);
        CVehicle* vehicle = GetVehicle(P(1));
        CEntity* target = P(2) < 0
                              ? nullptr
                              : reinterpret_cast<CEntity*>(
                                    GetVehicle(P(2)));
        CTask* task = MakeTask<CTaskComplexCarDriveMission>(
            0x48, vehicle, target, P(3), P(4), F(5));
        GivePedScriptedTask(P(0), task, 1761);
        break;
    }
    case 1762: { // seek object, standard calculator (inline)
        CollectParameters(4);
        CObject* target = GetObject(P(1));
        void* mem = CTask::operator new(0x60);
        TaskComplexC2(mem);
        CTaskComplex* task =
            reinterpret_cast<CTaskComplex*>(mem);
        Field<void*>(task, 0) = ext_seekStandardVtable + 0x10;
        Field<CObject*>(task, 0x18) = target;
        Field<int32>(task, 0x20) = P(2);
        Field<int32>(task, 0x24) = 1000;
        Field<int32>(task, 0x28) = P(3);
        Field<float>(task, 0x2C) = 2.0f;
        Field<float>(task, 0x30) = 0.0f;
        Field<float>(task, 0x34) = 2.0f;
        Field<uint64>(task, 0x38) = 0;
        Field<uint16>(task, 0x40) = 0;
        ZeroField64(task, 0x44);
        Field<uint16>(task, 0x4C) = 0;
        Field<void*>(task, 0x50) =
            ext_seekCalcStandardVtable + 0x10;
        Field<int32>(task, 0x58) = 6;
        uint8& flag = Field<uint8>(task, 0x5C);
        flag = static_cast<uint8>((flag & 0xF0) | 3);
        if (target)
            reinterpret_cast<CEntity*>(target)->RegisterReference(
                &Field<CEntity*>(task, 0x18));
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            1762);
        break;
    }
    case 1763: { // run anim
        CollectParameters(2);
        int32 animId = P(1) == 0 ? 0x39 : 0x3B;
        CTask* task = MakeTask<CTaskSimpleRunAnim>(
            0x30, static_cast<AssocGroupId>(0),
            static_cast<AnimationId>(animId), 4.0f, false);
        GivePedScriptedTask(P(0), task, 1763);
        break;
    }
    case 1764: {
        CollectParameters(2);
        CTask* task =
            MakeTask<CTaskComplexArrestPed>(0x40, GetPed(P(1)));
        GivePedScriptedTask(P(0), task, 1764);
        break;
    }
    case 1765: { // vehicle model info int16 field (unchecked)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        void* info = ext_modelInfoPtrs[Field<int16>(vehicle, 0x32)];
        P(0) = Field<int16>(
            info, static_cast<std::size_t>(P(1)) * 2 + 0x65E);
        StoreParameters(1);
        break;
    }
    case 1766: { // model type classification
        CollectParameters(1);
        int32 model = UsedObjectModel(P(0));
        void* info = ext_modelInfoPtrs[model];
        uint16 flags = Field<uint16>(info, 0x2C);
        uint32 kind = (flags >> 10) & 0x1F;
        if (flags & 0x100) {
            // Jump table 0x743FC4 on kind-1 (TERAMATI).
            switch (kind) {
            case 1: P(0) = 11; break;
            case 2: P(0) = 12; break;
            case 12: P(0) = 14; break;
            case 13: P(0) = 15; break;
            case 19: P(0) = 13; break;
            case 20:
            case 21:
            case 22: P(0) = 16; break;
            default: break; // P(0) unchanged
            }
        } else if (kind <= 0x11) {
            // Jump table 0x74401C (TERAMATI).
            switch (kind) {
            case 0: P(0) = 0; break;
            case 1:
            case 2: P(0) = 1; break;
            case 6: P(0) = 2; break;
            case 8:
            case 9: P(0) = 3; break;
            case 10: P(0) = 4; break;
            case 11: P(0) = 5; break;
            case 12: P(0) = 6; break;
            case 14: P(0) = 7; break;
            case 15: P(0) = 8; break;
            case 16: P(0) = 9; break;
            case 17: P(0) = 10; break;
            default: break; // P(0) unchanged
            }
        }
        StoreParameters(1);
        break;
    }
    case 1767:
    case 1768: { // add/remove vehicle upgrade
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 upgrade = UsedObjectModel(P(1));
        if (commandId == 1767) {
            P(0) = vehicle->AddVehicleUpgrade(upgrade);
            StoreParameters(1);
        } else {
            vehicle->RemoveVehicleUpgrade(upgrade);
        }
        break;
    }
    case 1769:
        CollectParameters(1);
        CStreaming::RequestVehicleUpgrade(UsedObjectModel(P(0)),
                                          12);
        break;
    case 1770:
        CollectParameters(1);
        UpdateCompareFlag(CStreaming::HasVehicleUpgradeLoaded(
                              UsedObjectModel(P(0)))
                              ? 1
                              : 0);
        break;
    case 1771: { // mission doesn't require model (+ linked)
        CollectParameters(1);
        int32 model = UsedObjectModel(P(0));
        CStreaming::SetMissionDoesntRequireModel(model);
        int32 other =
            reinterpret_cast<CVehicleModelInfo::CLinkedUpgradeList*>(
                ext_linkedUpgrades)
                ->FindOtherUpgrade(static_cast<int16>(model));
        if (static_cast<uint16>(~other) != 0)
            CStreaming::SetMissionDoesntRequireModel(
                static_cast<int16>(other));
        break;
    }
    case 1772: { // num remaps (unchecked)
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        void* info = ext_modelInfoPtrs[Field<int16>(vehicle, 0x32)];
        P(0) = reinterpret_cast<CVehicleModelInfo*>(info)
                   ->GetNumRemaps();
        StoreParameters(1);
        break;
    }
    case 1773:
        CollectParameters(2);
        VehicleAt(P(0))->SetRemap(P(1)); // unchecked
        break;
    case 1774:
    case 1775: { // ped is group member / leader
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(1), 8);
        bool result = false;
        if (static_cast<uint32>(idx) <= 7 &&
            (commandId == 1775 || ext_activeGroups[idx])) {
            CPedGroupMembership* membership =
                reinterpret_cast<CPedGroupMembership*>(
                    ext_pedGroups +
                    static_cast<std::size_t>(idx) * 0x4A0 + 0x10);
            result = commandId == 1774
                         ? membership->IsMember(ped)
                         : membership->IsLeader(ped);
        }
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 1776: { // group field +0x58
        CollectParameters(2);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        if (static_cast<uint32>(idx) > 7)
            break;
        Field<int32>(ext_pedGroups +
                         static_cast<std::size_t>(idx) * 0x4A0,
                     0x58) = P(1);
        break;
    }
    case 1777:
        CollectParameters(1);
        ext_bLimitPlayerDistance = 1;
        ext_maxPlayerDistance = P(0);
        break;
    case 1778:
        ext_bLimitPlayerDistance = 0;
        break;
    case 1779:
        CollectParameters(1);
        ext_bPlayersCannotTargetEachother = P(0) == 0 ? 1 : 0;
        break;
    case 1781: { // script fire coords
        CollectParameters(1);
        int32 idx =
            CTheScripts::GetActualScriptThingIndex(P(0), 5);
        if (static_cast<uint32>(idx) > 0x3B) {
            P(0) = 0;
            P(1) = 0;
            P(2) = 0;
        } else {
            CVector* vec =
                reinterpret_cast<CFireManager*>(ext_fireManager)
                    ->GetScriptFireCoords(static_cast<int16>(idx));
            SetF(0, vec->x);
            SetF(1, vec->y);
            SetF(2, vec->z);
        }
        StoreParameters(3);
        break;
    }
    case 1784: { // closest node for car placement
        CollectParameters(4);
        CVector vec{F(0), F(1), F(2)};
        if (vec.z <= -100.0f)
            vec.z = CWorld::FindGroundZForCoord(vec.x, vec.y);
        CPathFind* paths =
            reinterpret_cast<CPathFind*>(ext_thePaths);
        CNodeAddress node = paths->FindNthNodeClosestToCoors(
            vec, 0, 999999.875f, true, false, P(3) - 1, false,
            false, nullptr);
        bool ok = false;
        CVector pos = paths->FindNodeCoorsForScript(node, &ok);
        if (!ok) {
            P(0) = 0;
            P(1) = 0;
            P(2) = 0;
            P(3) = 0;
            StoreParameters(4);
            UpdateCompareFlag(0);
        } else {
            SetF(0, pos.x);
            SetF(1, pos.y);
            SetF(2, pos.z);
            SetF(3, paths->FindNodeOrientationForCarPlacement(
                        node));
            StoreParameters(4);
            UpdateCompareFlag(1);
        }
        break;
    }
    case 1786:
        CollectParameters(1);
        ext_bPlayersCanBeInSeparateCars = P(0) != 0 ? 1 : 0;
        break;
    case 1788:
        CollectParameters(1);
        UpdateCompareFlag(
            reinterpret_cast<CStuckCarCheck*>(ext_stuckCars)
                    ->IsCarInStuckCarArray(P(0))
                ? 1
                : 0);
        break;
    case 1789:
        CollectParameters(2);
        CVehicleRecording::SetPlaybackSpeed(GetVehicle(P(0)),
                                            F(1));
        break;
    case 1791: { // any other ped within radius
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        // Null ped dereferenced by PosRef (quirk kept).
        CVector centre = PosRef(ped);
        float radius2 = F(1) * F(1);
        bool found = false;
        for (int32 i = ext_pedPool->size - 1; i >= 0; i--) {
            if (ext_pedPool->flags[i] & 0x80)
                continue;
            void* elem = ext_pedPool->objects +
                         static_cast<std::size_t>(i) * 0x9C8;
            if (elem == ped)
                continue;
            const CVector& pos = PosRef(elem);
            float dx = pos.x - centre.x;
            float dy = pos.y - centre.y;
            float dz = pos.z - centre.z;
            if (std::fmaf(dx, dx, dy * dy) + dz * dz < radius2) {
                found = true;
                break;
            }
        }
        UpdateCompareFlag(found ? 1 : 0);
        break;
    }
    case 1793:
        EndOfScriptedCutscenePC = 0;
        break;
    case 1799:
        CollectParameters(1);
        EndOfScriptedCutscenePC = P(0);
        break;
    case 1794:
    case 1795: { // tag area percentage / alpha
        CollectParameters(commandId == 1794 ? 4 : 5);
        // fminnm/fmaxnm semantics: NaN operand yields the
        // other operand, unlike std::fmin/fmax ordering here
        // is chosen to match (TERAMATI instruction choice).
        CRect rect{std::fmin(F(0), F(2)), std::fmax(F(1), F(3)),
                   std::fmax(F(0), F(2)), std::fmin(F(1), F(3))};
        if (commandId == 1794) {
            P(0) = CTagManager::GetPercentageTaggedInArea(rect);
            StoreParameters(1);
        } else {
            CTagManager::SetAlphaInArea(rect,
                                        P(4) != 0 ? 0xFF : 0);
        }
        break;
    }
    case 1796: { // join car with road system goto coords
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        CVector vec{F(1), F(2), F(3)};
        if (vec.z <= -100.0f)
            vec.z = CWorld::FindGroundZForCoord(vec.x, vec.y);
        vec.z += reinterpret_cast<CEntity*>(vehicle)
                     ->GetDistanceFromCentreOfMassToBaseOfModel();
        bool ok = CCarCtrl::JoinCarWithRoadSystemGotoCoors(
            vehicle, vec, false, false);
        SetAutoPilotMode(vehicle, ok ? 9 : 0x21);
        uint8& typeByte = Field<uint8>(vehicle, 0x5A);
        typeByte =
            static_cast<uint8>((typeByte & 7) | 0x18);
        uint64& bits = Field<uint64>(vehicle, 0x568);
        if (bits & 0x20000000000ull)
            bits |= 0x10;
        else
            bits &= ~0x10ull;
        uint8& counter = Field<uint8>(vehicle, 0x500);
        if (counter > 1)
            counter++;
        Field<int32>(vehicle, 0x4DC) =
            static_cast<int32>(ext_timeInMilliseconds);
        break;
    }
    case 1797:
        CollectParameters(2);
        CVehicleRecording::StartPlaybackRecordedCar(
            GetVehicle(P(0)), static_cast<uint32>(P(1)), true,
            false);
        break;
    case 1798:
        CollectParameters(2);
        CVehicleRecording::SkipForwardInRecording(
            GetVehicle(P(0)), F(1));
        break;
    default:
        if (commandId >= 1700 && commandId <= 1799)
            return 0;
        return static_cast<int8>(0xFF);
    }
    return 0;
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script9free_anchor = 1; }
