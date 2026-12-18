// Script8Free — see Script8Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script8.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector). Other
// external classes are minimal declarations with exact
// signatures (mangling TERAMATI from PLT relocations); entity
// fields are reached by raw offset, noted where the meaning
// is known and left as offsets where it is not (BELUM
// TERBUKTI). Data globals use asm-labelled aliases with the
// original mangled names (GOT relocations TERAMATI).
#include "Script8Free.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

class CEntity;
class CObject;
class CVehicle;
class CPed;
class C2dEffect;
class CAnimBlendAssociation;
class CMatrix;
class CPointRoute {};
class CPedGroup;
class RpClump;
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
enum eWeaponType : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum eZoneType : int32;
enum eCopType : int32;
enum ePedType : int32;

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskSimple : public CTask {
public:
    CTaskSimple() asm("_ZN11CTaskSimpleC2Ev");
};
class CTaskComplex : public CTask {
public:
    CTaskComplex() asm("_ZN12CTaskComplexC2Ev");
};
class CTaskComplexBeInGroup : public CTask {
public:
    CTaskComplexBeInGroup(int32, bool);
};
class CTaskComplexCarDriveWander : public CTask {
public:
    CTaskComplexCarDriveWander(CVehicle*, int32, float);
};
class CTaskComplexDie : public CTask {
public:
    CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float,
                    float, bool, bool, int32, bool);
};
class CTaskComplexDriveToPoint : public CTask {
public:
    CTaskComplexDriveToPoint(CVehicle*, const CVector&, float,
                             int32, int32, float, int32);
};
class CTaskComplexEnterCarAsDriverTimed : public CTask {
public:
    CTaskComplexEnterCarAsDriverTimed(CVehicle*, int32);
};
class CTaskComplexEnterCarAsPassenger : public CTask {
public:
    CTaskComplexEnterCarAsPassenger(CVehicle*, int32, bool);
    ~CTaskComplexEnterCarAsPassenger();
};
class CTaskComplexEnterCarAsPassengerTimed : public CTask {
public:
    CTaskComplexEnterCarAsPassengerTimed(CVehicle*, int32, int32,
                                         bool);
};
class CTaskComplexFallAndGetUp : public CTask {
public:
    CTaskComplexFallAndGetUp(int32, int32);
};
class CTaskComplexFleeEntity : public CTask {
public:
    CTaskComplexFleeEntity(CEntity*, bool, float, int32, int32,
                           float);
};
class CTaskComplexFleePoint : public CTask {
public:
    CTaskComplexFleePoint(const CVector&, bool, float, int32);
};
class CTaskComplexFollowNodeRoute : public CTask {
public:
    CTaskComplexFollowNodeRoute(int32, const CVector&, float,
                                float, float, bool, int32, bool);
};
class CTaskComplexFollowPointRoute : public CTask {
public:
    CTaskComplexFollowPointRoute(int32, const CPointRoute&, int32,
                                 float, float, bool, bool, bool);
};
class CTaskComplexGoToPointAndStandStill : public CTask {
public:
    CTaskComplexGoToPointAndStandStill(int32, const CVector&,
                                       float, float, bool, bool);
};
class CTaskComplexGoToPointAndStandStillTimed : public CTask {
public:
    CTaskComplexGoToPointAndStandStillTimed(int32, const CVector&,
                                            float, float, int32);
};
class CTaskComplexGoToPointAnyMeans : public CTask {
public:
    CTaskComplexGoToPointAnyMeans(int32, const CVector&, CVehicle*,
                                  float, int32);
};
class CTaskComplexGoToPointShooting : public CTask {
public:
    CTaskComplexGoToPointShooting(int32, const CVector&, CEntity*,
                                  CVector, float, float);
};
class CTaskComplexJump : public CTask {
public:
    CTaskComplexJump(int32);
};
class CTaskComplexKillPedOnFoot : public CTask {
public:
    CTaskComplexKillPedOnFoot(CPed*, int32, uint32, uint32, uint32,
                              int32);
};
class CTaskComplexLeaveCar : public CTask {
public:
    CTaskComplexLeaveCar(CVehicle*, int32, int32, bool, bool);
};
class CTaskComplexLeaveCarAndFlee : public CTask {
public:
    CTaskComplexLeaveCarAndFlee(CVehicle*, const CVector&, int32,
                                int32, bool);
};
class CTaskComplexSequence : public CTask {
public:
    CTaskComplexSequence();
    ~CTaskComplexSequence();
    void AddTask(CTask*);
    void Flush();
};
class CTaskComplexSmartFleeEntity : public CTask {
public:
    CTaskComplexSmartFleeEntity(CEntity*, bool, float, int32, int32,
                                float);
};
class CTaskComplexSmartFleePoint : public CTask {
public:
    CTaskComplexSmartFleePoint(const CVector&, bool, float, int32);
};
class CTaskComplexTurnToFaceEntityOrCoord : public CTask {
public:
    CTaskComplexTurnToFaceEntityOrCoord(CEntity*, float, float);
};
class CTaskComplexUseEffect : public CTask {
public:
    CTaskComplexUseEffect(C2dEffect*, CEntity*);
};
class CTaskComplexUseSequence : public CTask {
public:
    CTaskComplexUseSequence(int32);
};
class CTaskComplexWander : public CTask {
public:
    CTaskComplexWander(int32, uint8, bool, float)
        asm("_ZN18CTaskComplexWanderC2Eihbf");
};
class CTaskSimpleAchieveHeading : public CTask {
public:
    CTaskSimpleAchieveHeading(float, float, float);
};
class CTaskSimpleAffectSecondaryBehaviour : public CTask {
public:
    CTaskSimpleAffectSecondaryBehaviour(bool, int32, CTask*);
};
class CTaskSimpleCarDrive : public CTask {
public:
    CTaskSimpleCarDrive(CVehicle*,
                        class CTaskUtilityLineUpPedWithCar*, bool);
};
class CTaskSimpleDuck : public CTask {
public:
    CTaskSimpleDuck(uint8, uint16, int16);
};
class CTaskSimpleGunControl : public CTask {
public:
    CTaskSimpleGunControl(CEntity*, const CVector*, const CVector*,
                          int8, int16, int32);
};
class CTaskSimpleRunAnim : public CTask {
public:
    CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, int32,
                       const char*, bool)
        asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
};
class CTaskSimpleRunTimedAnim : public CTask {
public:
    CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float,
                            int32, int32, const char*, bool)
        asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
};
class CTaskSimpleSetStayInSamePlace : public CTask {
public:
    CTaskSimpleSetStayInSamePlace(bool);
    ~CTaskSimpleSetStayInSamePlace();
    void ProcessPed(CPed*);
};
class CTaskSimpleShakeFist : public CTask {
public:
    CTaskSimpleShakeFist();
};
class CTaskSimpleStandStill : public CTask {
public:
    CTaskSimpleStandStill(int32, bool, bool, float);
};
class CTaskSimpleTired : public CTask {
public:
    CTaskSimpleTired(int32);
};
class CTaskSimpleTriggerLookAt : public CTask {
public:
    CTaskSimpleTriggerLookAt(CEntity*, int32, int32, RwV3d, uint8,
                             float, int32, int32);
};
class CTaskManager {
public:
    void SetTask(CTask*, int32, bool);
    void SetTaskSecondary(CTask*, int32);
};

class CAnimBlendAssociation {
public:
    void SetCurrentTime(float);
};
class CCarEnterExit {
public:
    static int32 ComputeTargetDoorToEnterAsPassenger(
        const CVehicle&, int32);
};
class CDecisionMakerTypesFileLoader {
public:
    static void GetPedDMName(int32, char*);
    static int32 LoadDecisionMaker(const char*, uint8, uint8, int32);
};
class CEntity {
public:
    void RegisterReference(CEntity**);
    void CleanUpOldReference(CEntity**);
};
class CEvent {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CEventEditableResponse : public CEvent {
public:
    CEventEditableResponse()
        asm("_ZN22CEventEditableResponseC2Ev");
    ~CEventEditableResponse()
        asm("_ZN22CEventEditableResponseD2Ev");
    void ComputeResponseTaskType(CPedGroup*);
};
class CEventGroup {
public:
    CEvent* Add(CEvent&, bool);
};
class CEventGroupEvent : public CEvent {
public:
    CEventGroupEvent(CPed*, CEvent*);
    ~CEventGroupEvent();
};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32, CTask*, bool);
    ~CEventScriptCommand();
};
class CGeneral {
public:
    static float GetATanOfXY(float, float);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32, uint8);
    void RemoveEntityFromList(int32, uint8);
};
class COnscreenTimer {
public:
    void SetCounterFlashWhenFirstDisplayed(uint32, uint8);
};
class CPathFind {
public:
    void MakeRequestForNodesToBeLoaded(float, float, float, float);
    void ReleaseRequestedNodes();
};
class CPed {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
    bool IsPlayer() const;
    void SetCharCreatedBy(uint8);
};
class CCivilianPed : public CPed {
public:
    CCivilianPed(ePedType, uint32);
};
class CCopPed : public CPed {
public:
    CCopPed(eCopType);
};
class CEmergencyPed : public CPed {
public:
    CEmergencyPed(uint32, uint32);
};
class CPedAttractorPedPlacer {
public:
    static void PlacePedAtEffect(const C2dEffect&, CEntity*, CPed*,
                                 float);
};
class CPedGroup {
public:
    void Process();
};
class CPedGroupIntelligence {
public:
    void AddEvent(CEvent&);
    CTask* GetTaskDefault(CPed*) const;
    void SetDefaultTask(CPed*, const CTask&);
    void SetDefaultTaskAllocatorType(int32);
    void SetScriptCommandTask(CPed*, const CTask&);
};
class CPedGroupMembership {
public:
    void AddFollower(CPed*);
    int32 CountMembersExcludingLeader() const;
    CPed* GetLeader() const;
    void RemoveNFollowers(int32);
    void SetLeader(CPed*);
};
class CPedGroups {
public:
    static int32 AddGroup();
    static void RemoveAllFollowersFromGroup(int32);
    static void RemoveGroup(int32);
};
class CPedIntelligence {
public:
    CTask* FindTaskByType(int32) const;
    void SetHearingRange(float);
    void SetPedDecisionMakerType(int32);
    void SetSeeingRange(float);
};
class CPedScriptedTaskRecord {
public:
    static int32 GetStatus(const CPed*, int32);
    static int32 GetVacantSlot();
};
class CPedScriptedTaskRecordData {
public:
    void Set(CPed*, int32, const CEventScriptCommand*);
};
class CPhysical {
public:
    void AddToMovingList();
};
class CPlayerInfo {
public:
    CVector GetPos();
};
class CPointLights {
public:
    static void AddLight(uint8, CVector, CVector, float, float,
                         float, float, uint8, bool, CEntity*);
};
class CRGBA {
public:
    CRGBA(uint8, uint8, uint8, uint8);
};
class CScripted2dEffects {
public:
    static int32 AddScripted2DEffect(float);
};
class CStats {
public:
    static void DecrementStat(uint16, float);
    static void DisplayScriptStatUpdateMessage(uint8, uint32, float);
    static float GetPercentageProgress();
    static float GetStatValue(uint16);
    static void IncrementStat(uint16, float);
    static void RegisterBestPosition(int32, int32);
    static void SetNewRecordStat(uint16, float);
    static void SetStatValue(uint16, float);
};
class CTaskSequences {
public:
    static int32 GetAvailableSlot(uint8);
};
class CTheScripts {
public:
    static void ClearSpaceForMissionEntity(const CVector&, CEntity*);
    static int32 GetActualScriptThingIndex(int32, uint8);
    static int32 GetNewUniqueScriptThingIndex(int32, uint8);
};
class CTheZones {
public:
    static bool DoesPointLieWithinZoneWithGivenName(const CVector*,
                                                    unsigned long long,
                                                    eZoneType);
};
class CVehicleRecording {
public:
    static bool IsPlaybackGoingOnForCar(CVehicle*);
    static void PausePlaybackRecordedCar(CVehicle*);
    static void StartPlaybackRecordedCar(CVehicle*, uint32, bool,
                                         bool);
    static void StopPlaybackRecordedCar(CVehicle*);
    static void UnpausePlaybackRecordedCar(CVehicle*);
};
class CVisibilityPlugins {
public:
    static void SetClumpAlpha(RpClump*, int32);
};
class CWorld {
public:
    static void Add(CEntity*);
    static float FindGroundZForCoord(float, float);
    static void Remove(CEntity*);
};
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void TriggerGunshot(CEntity*, CVector&, CVector&, bool);
};
VALIDATE_SIZE(Fx_c, 0xA8);
class IKChainManager_c {
public:
    void LookAt(char*, CPed*, CEntity*, int32, int32, RwV3d*, uint8,
                float, int32, int32, uint8);
};
CVector CrossProduct(const CVector&, const CVector&);
CVector Multiply3x3(const CMatrix&, const CVector&);
CVector Multiply3x3(const CVector&, const CMatrix&);
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(RpClump*,
                                                      const char*);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern char ext_theCamera[] asm("TheCamera");
extern CPathFind ext_thePaths asm("ThePaths");
extern Fx_c ext_fx asm("g_fx");
extern IKChainManager_c ext_ikChainMan asm("g_ikChainMan");
extern uint8 ext_bScriptDontDisplayRadar
    asm("_ZN4CHud23bScriptDontDisplayRadarE");
extern uint8 ext_activeGroups[]
    asm("_ZN10CPedGroups15ms_activeGroupsE");
extern char ext_pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern int32 ext_desiredMoveState
    asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE");
extern char ext_scriptedTasks[]
    asm("_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE");

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10 (not read here)
    int32 _pad14;
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern int32 ext_totalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern uint8 ext_effectsActivated[]
    asm("_ZN18CScripted2dEffects12ms_activatedE");
extern int32 ext_effectSequenceTaskIDs[]
    asm("_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE");
extern char ext_msEffects[]
    asm("_ZN18CScripted2dEffects10ms_effectsE"); // stride 0x40
extern int32 ext_enterCarDriverTimedMsTime
    asm("_ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE");
extern int32 ext_enterCarPassengerTimedMsTime
    asm("_ZN36CTaskComplexEnterCarAsPassengerTimed8ms_iTimeE");
extern float ext_fleeThreshold
    asm("_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE");
extern int32 ext_fleeCheckPeriod
    asm("_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE");
extern float ext_followNodeThreshold
    asm("_ZN27CTaskComplexFollowNodeRoute35ms_fFollowNodeThresholdHeightChangeE");
extern float ext_followNodeSlowDown
    asm("_ZN27CTaskComplexFollowNodeRoute20ms_fSlowDownDistanceE");
extern float ext_followNodeTargetRadius
    asm("_ZN27CTaskComplexFollowNodeRoute16ms_fTargetRadiusE");
extern int32 ext_followNodeDefaultTime
    asm("_ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE");
extern float ext_followPointSlowDown
    asm("_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE");
extern float ext_followPointTargetRadius
    asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE");
extern char ext_pointRoute[]
    asm("_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE");
extern float ext_goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE");
extern float ext_goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE");
extern int32 ext_goToTimedMsTime
    asm("_ZN39CTaskComplexGoToPointAndStandStillTimed8ms_iTimeE");
extern float ext_goToAnyMeansTargetRadius
    asm("_ZN29CTaskComplexGoToPointAnyMeans16ms_fTargetRadiusE");
extern float ext_smartFleeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
extern int32 ext_smartFleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
extern float ext_wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
extern uint8 ext_sequenceIsOpened[]
    asm("_ZN14CTaskSequences12ms_bIsOpenedE");
extern int32 ext_activeSequence
    asm("_ZN14CTaskSequences18ms_iActiveSequenceE");
extern char ext_taskSequence[]
    asm("_ZN14CTaskSequences15ms_taskSequenceE"); // stride 0x70
extern float ext_headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float ext_headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern uint16 ext_lengthOfDuck
    asm("_ZN15CTaskSimpleDuck16ms_nLengthOfDuckE");
extern int32 ext_standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
extern int16 ext_cardStack[] asm("_ZN11CTheScripts9CardStackE");
extern int16 ext_cardStackPosition
    asm("_ZN11CTheScripts17CardStackPositionE");
extern char ext_introTextLines[]
    asm("_ZN11CTheScripts14IntroTextLinesE"); // stride 0x44
extern int32 ext_lastMissionPassedTime
    asm("_ZN11CTheScripts21LastMissionPassedTimeE");
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern uint16 ext_numIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char ext_scriptSequenceTaskArray[]
    asm("_ZN11CTheScripts23ScriptSequenceTaskArrayE");
extern uint8 ext_bPlayerIsOffTheMap
    asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
extern uint32 ext_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern COnscreenTimer ext_onscnTimer
    asm("_ZN12CUserDisplay10OnscnTimerE");
extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern void* ext_movingEntityPtrs
    asm("_ZN6CWorld23ms_listMovingEntityPtrsE");
extern char ext_seekEntityVtable[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
extern char ext_seekCalcVtable[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard");
extern char ext_leaderEnteredCarVtable[]
    asm("_ZTV30CEventLeaderEnteredCarAsDriver");
extern char ext_leaveAnyCarVtable[]
    asm("_ZTV23CTaskComplexLeaveAnyCar");
extern char ext_wanderCriminalVtable[]
    asm("_ZTV26CTaskComplexWanderCriminal");
extern char ext_wanderStandardVtable[]
    asm("_ZTV26CTaskComplexWanderStandard");
extern char ext_cowerVtable[] asm("_ZTV16CTaskSimpleCower");
extern char ext_handsUpVtable[] asm("_ZTV18CTaskSimpleHandsUp");
extern char ext_lookAboutVtable[] asm("_ZTV20CTaskSimpleLookAbout");
extern char ext_pauseVtable[] asm("_ZTV16CTaskSimplePause");
extern char ext_sayVtable[] asm("_ZTV14CTaskSimpleSay");
extern char ext_scratchHeadVtable[]
    asm("_ZTV22CTaskSimpleScratchHead");
extern char ext_useAtmVtable[] asm("_ZTV17CTaskSimpleUseAtm");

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
CPed* GetPed(int32 handle) {
    return PoolGet<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* GetVehicle(int32 handle) {
    return PoolGet<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
CObject* GetObject(int32 handle) {
    return PoolGet<CObject>(ext_objectPool, handle, 0x220);
}
CPed* PedAt(int32 handle) {
    return PoolAt<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* VehicleAt(int32 handle) {
    return PoolAt<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
CObject* ObjectAt(int32 handle) {
    return PoolAt<CObject>(ext_objectPool, handle, 0x220);
}

// Handle recomputed from a pool element pointer, as inlined
// (magic-multiply division by the stride in the original).
int32 PoolHandle(PoolView* pool, const void* elem, int32 stride) {
    std::size_t index =
        (static_cast<const uint8*>(elem) - pool->objects) / stride;
    return pool->flags[index] | static_cast<int32>(index << 8);
}

// Task allocation with the original's explicit size
// (CTask::operator new(size) + placement ctor, TERAMATI at
// every task case); the minimal task classes here have no
// members, so plain new would under-allocate.
template <typename T, typename... Args>
T* MakeTask(std::size_t size, Args... args) {
    return new (CTask::operator new(size)) T(args...);
}

// Inline-constructed task: base ctor, then the derived vtable
// (vtable + 0x10) stored over it, as in the original.
void SetVtable(void* obj, char* vtable) {
    Field<void*>(obj, 0) = vtable + 0x10;
}

// Active task sequence (ms_taskSequence[ms_iActiveSequence],
// stride 0x70); the index is sign-extended, unchecked.
CTaskComplexSequence* ActiveSequence() {
    return reinterpret_cast<CTaskComplexSequence*>(
        ext_taskSequence +
        static_cast<std::size_t>(ext_activeSequence) * 0x70);
}

// Mission cleanup list (CMissionCleanup object).
CMissionCleanup* MissionCleanUp() {
    return reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp);
}

// Ped group / membership / intelligence views (stride 0x4A0,
// membership +0x10, intelligence +0x60; TERAMATI).
char* PedGroup(int32 index) {
    return ext_pedGroups + static_cast<std::size_t>(index) * 0x4A0;
}
CPedGroupMembership* GroupMembership(int32 index) {
    return reinterpret_cast<CPedGroupMembership*>(PedGroup(index) +
                                                  0x10);
}
CPedGroupIntelligence* GroupIntelligence(int32 index) {
    return reinterpret_cast<CPedGroupIntelligence*>(PedGroup(index) +
                                                   0x60);
}

// Virtual call through the vtable byte offset the original
// loads (TERAMATI per call site).
template <typename Fn, typename... Args>
auto VCall(void* obj, std::size_t vtableOff, Args... args) {
    void* vtable = Field<void*>(obj, 0);
    Fn fn = reinterpret_cast<Fn>(Field<void*>(vtable, vtableOff));
    return fn(obj, args...);
}

// Wander task as constructed in 1502 and 1569: random heading
// byte from rand() scaled by 1/65536 (0x71354C) times 8
// (fcvtzs with scale 3), WanderStandard/Criminal vtable and
// the three zeroed fields at +0x34/+0x3C/+0x40.
CTask* MakeWanderTask(char* vtable) {
    void* mem = CTask::operator new(0x48);
    int32 heading = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 8.0f);
    auto* task = new (mem) CTaskComplexWander(
        4, static_cast<uint8>(heading), true,
        ext_wanderTargetRadius);
    Field<uint16>(task, 0x3C) = 0;
    Field<uint64>(task, 0x34) = 0;
    Field<int32>(task, 0x40) = 0;
    SetVtable(task, vtable);
    return reinterpret_cast<CTask*>(task);
}

// Timed-anim task shared by 1476 (HandsUp) and 1481
// (LookAbout): duration -1 -> 20000, -2 -> 999999 (the preset
// register), anything else as-is.
CTask* MakeTimedAnimTask(int32 duration, int32 animId,
                         int32 flags, const char* name,
                         char* vtable) {
    if (duration == -1)
        duration = 20000;
    else if (duration == -2)
        duration = 999999;
    void* mem = CTask::operator new(0x40);
    auto* task = new (mem) CTaskSimpleRunTimedAnim(
        static_cast<AssocGroupId>(0),
        static_cast<AnimationId>(animId), 4.0f, -4.0f, duration,
        flags, name, false);
    SetVtable(task, vtable);
    return reinterpret_cast<CTask*>(task);
}

// Run-anim task shared by 1475/1479/1480 (Cower/UseAtm/
// ScratchHead), differing only in anim/flags/name/vtable.
CTask* MakeRunAnimTask(int32 animId, int32 flags, const char* name,
                       char* vtable) {
    void* mem = CTask::operator new(0x30);
    auto* task = new (mem) CTaskSimpleRunAnim(
        static_cast<AssocGroupId>(0),
        static_cast<AnimationId>(animId), 4.0f, flags, name, false);
    SetVtable(task, vtable);
    return reinterpret_cast<CTask*>(task);
}

// Look-at shared by 1471/1472: a -1 actor queues a
// TriggerLookAt task on the active sequence, otherwise the
// IK chain manager is told directly. `time` is the adjusted
// duration, `bone` 5 (char) or -1 (vehicle).
void LookAt(CRunningScript* script, int32 actorHandle,
            CEntity* target, int32 time, int32 bone, char* name) {
    if (actorHandle == -1) {
        CTask* task = MakeTask<CTaskSimpleTriggerLookAt>(
            0x40, target, time, bone, RwV3d{0.0f, 0.0f, 0.0f},
            static_cast<uint8>(1), 0.25f, 1000, 3);
        ActiveSequence()->AddTask(task);
    } else {
        ext_ikChainMan.LookAt(name, GetPed(actorHandle), target,
                              time, bone, nullptr, 0, 0.25f, 500, 6,
                              1);
    }
    (void)script;
}

// Secondary-behaviour task shared by 1473/1474 when the ped
// handle is -1: wrapped and queued on the active sequence.
void QueueSecondary(CTask* task, int32 type) {
    CTask* affect = MakeTask<CTaskSimpleAffectSecondaryBehaviour>(
        0x20, true, type, task);
    ActiveSequence()->AddTask(affect);
}
void SetSecondary(CPed* ped, CTask* task, int32 type) {
    void* intelligence = Field<void*>(ped, 0x538);
    reinterpret_cast<CTaskManager*>(
        static_cast<uint8*>(intelligence) + 8)
        ->SetTaskSecondary(task, type);
}

} // namespace

// 0x41F598, script8.cpp:73, switch at line 291. Dispatch
// subtracts 1403 (jump table 0x7438A0, 97 entries): 1400-1402
// return -1. Constants TERAMATI from .rodata: 50.0f
// (0x73ABB0), 180.0f (0x70C0DC), pi (0x70C190), 1/65536
// (0x71354C), 1e-6f (0x73E878), 0.02f (0x733880), -100.0f
// (0x73AB6C), -0.01/+0.01 (doubles 0x743638/0x73B438).
int8 CRunningScript::ProcessCommands1400To1499(int32 commandId) {
    switch (commandId) {
    case 1406: { // L419
        CollectParameters(1);
        ext_bPlayerIsOffTheMap = P(0) != 0;
        return 0;
    }
    case 1409: { // L511
        CollectParameters(1);
        ext_bScriptDontDisplayRadar = P(0) == 0;
        return 0;
    }
    case 1410: { // L529
        CollectParameters(2);
        CStats::RegisterBestPosition(P(0), P(1));
        return 0;
    }
    case 1411: { // L541
        CollectParameters(1);
        CPlayerInfo* player = reinterpret_cast<CPlayerInfo*>(
            ext_players + static_cast<std::size_t>(P(0)) * 0x1D8);
        char label[8];
        ReadTextLabelFromScript(label, 8);
        char name[8] = {};
        std::strcpy(name, label);
        CVector pos = player->GetPos();
        uint64 zoneName;
        std::memcpy(&zoneName, name, 8);
        UpdateCompareFlag(
            CTheZones::DoesPointLieWithinZoneWithGivenName(
                &pos, zoneName, static_cast<eZoneType>(2)));
        return 0;
    }
    case 1415: // L633, vehicle
    case 1416: { // L677, ped; shared tail at 0x41F798
        CollectParameters(2);
        void* entity = commandId == 1415
                           ? static_cast<void*>(GetVehicle(P(0)))
                           : static_cast<void*>(GetPed(P(0)));
        // The +0x64 field is loaded before the parameter test,
        // so a null entity is dereferenced either way (quirk).
        int32 field64 = Field<int32>(entity, 0x64);
        if (P(1) == 0) { // tail 0x420AC8
            Field<int32>(entity, 0x64) = field64 | 0x4000;
            uint64 flags = Field<uint64>(entity, 0x28);
            if (!(flags & 0x40000))
                return 0;
            Field<uint64>(entity, 0x28) = flags & ~uint64(0x40000);
            if (flags & 4)
                return 0;
            reinterpret_cast<CPhysical*>(entity)->AddToMovingList();
            return 0;
        }
        Field<int32>(entity, 0x64) = field64 & ~0x4000;
        if (!IsThisAMissionScript)
            return 0;
        CWorld::Remove(reinterpret_cast<CEntity*>(entity));
        Field<uint64>(entity, 0x28) |= 0x40000;
        CWorld::Add(reinterpret_cast<CEntity*>(entity));
        return 0;
    }
    case 1418: { // L765
        CollectParameters(6);
        CVector from{F(0), F(1), F(2)};
        CVector dir{F(3) - F(0), F(4) - F(1), F(5) - F(2)};
        dir.Normalise();
        CPointLights::AddLight(0, from, CVector{0.0f, 0.0f, 0.0f},
                               5.0f, 1.0f, 0.8f, 0.0f, 0, false,
                               nullptr);
        ext_fx.TriggerGunshot(nullptr, from, dir, true);
        return 0;
    }
    case 1420: { // L818
        SetF(0, CStats::GetPercentageProgress());
        StoreParameters(1);
        return 0;
    }
    case 1428: { // L1116
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        CVisibilityPlugins::SetClumpAlpha(
            Field<RpClump*>(vehicle, 0x20), P(1));
        return 0;
    }
    case 1429: { // L1135
        CStats::IncrementStat(0x93, 1.0f);
        CStats::IncrementStat(0xB1, CStats::GetStatValue(0xB0));
        CStats::SetStatValue(0xB0, 0.0f);
        ext_lastMissionPassedTime =
            static_cast<int32>(ext_timeInMilliseconds);
        return 0;
    }
    case 1430: // L1147
        CollectParameters(1);
        UpdateCompareFlag(0);
        return 0;
    case 1434: // enters at 0x41F934, past the collect (quirk)
        UpdateCompareFlag(0);
        return 0;
    case 1431: { // L1176
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        UpdateCompareFlag(
            (Field<uint32>(ped, 0x584) >> 26) & 1);
        return 0;
    }
    case 1436: { // L1291
        int32 index = GetIndexOfGlobalVariable();
        CollectParameters(1);
        ext_onscnTimer.SetCounterFlashWhenFirstDisplayed(
            static_cast<uint32>(index & 0xFFFF), P(0) != 0);
        return 0;
    }
    case 1437: { // L1311, shuffle the card stack
        CollectParameters(1);
        std::memset(ext_cardStack, 0, 0x270);
        int16 deck[312];
        for (int32 i = 0; i < 312; i++)
            deck[i] = static_cast<int16>(i);
        // remaining persists across values (TERAMATI: computed
        // once at 0x41FBE4, decremented per drawn card).
        int32 remaining = static_cast<int16>(P(0) * 52);
        for (int32 value = 1; value != 53; value++) {
            if (P(0) < 1)
                continue;
            for (int32 drawn = 0; drawn < P(0); drawn++) {
                int32 pick = static_cast<int32>(
                    static_cast<float>(std::rand() & 0xFFFF) *
                    1.52587890625e-05f *
                    static_cast<float>(remaining));
                int16 card = deck[pick];
                ext_cardStack[card] = static_cast<int16>(value);
                if (pick < remaining) {
                    for (int32 i = pick;; i++) {
                        deck[i] = i <= 0x136 ? deck[i + 1] : 0;
                        if (i + 1 == remaining)
                            break;
                    }
                }
                remaining--;
            }
        }
        ext_cardStackPosition = 0;
        return 0;
    }
    case 1438: { // L1372, draw a card
        int32 position = ext_cardStackPosition;
        uint16 card = static_cast<uint16>(ext_cardStack[position]);
        if (card == 0) {
            card = static_cast<uint16>(ext_cardStack[0]);
            position = 0;
            ext_cardStackPosition = 0;
        }
        P(0) = static_cast<int16>(card);
        // csinc: wrapping past 312 lands on 1, not 0 (quirk).
        ext_cardStackPosition = static_cast<int16>(
            position + 1 == 0x138 ? 1 : position + 1);
        StoreParameters(1);
        return 0;
    }
    case 1439: { // L1393
        CollectParameters(1);
        CObject* object = ObjectAt(P(0));
        SetF(0, Field<float>(object, 0x68) * 50.0f);
        SetF(1, Field<float>(object, 0x6C) * 50.0f);
        SetF(2, Field<float>(object, 0x70) * 50.0f);
        StoreParameters(3);
        return 0;
    }
    case 1440: // L1421
        UpdateCompareFlag(Field<uint8>(ext_theCamera, 0x5C));
        return 0;
    case 1441: { // L1432
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        CVector pos = Field<CVector>(object, 0x74);
        CVector offset{F(1) / 50.0f, F(2) / 50.0f, F(3) / 50.0f};
        CVector rotated = Multiply3x3(
            *Field<CMatrix*>(object, 0x18), offset);
        pos.x += rotated.x;
        pos.y += rotated.y;
        pos.z += rotated.z;
        if (Field<uint8>(object, 0x28) & 4) {
            VCall<void (*)(void*, int32)>(object, 0x28, 0);
            reinterpret_cast<CPhysical*>(object)
                ->AddToMovingList();
        }
        Field<CVector>(object, 0x74) = pos;
        return 0;
    }
    case 1442: { // L1475
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        CVector velocity{F(1) * ext_timeStep,
                         F(2) * ext_timeStep,
                         F(3) * ext_timeStep};
        CVector rotated = Multiply3x3(
            *Field<CMatrix*>(object, 0x18), velocity);
        if (Field<uint8>(object, 0x28) & 4) {
            VCall<void (*)(void*, int32)>(object, 0x28, 0);
            reinterpret_cast<CPhysical*>(object)
                ->AddToMovingList();
        }
        Field<CVector>(object, 0x74) =
            CVector{rotated.x / 50.0f, rotated.y / 50.0f,
                    rotated.z / 50.0f};
        return 0;
    }
    case 1443: { // L1512
        CollectParameters(1);
        CObject* object = ObjectAt(P(0));
        UpdateCompareFlag(
            (Field<uint64>(object, 0x28) & 0x40004) != 0);
        return 0;
    }
    case 1444: { // L1531, angle between two 2D vectors, degrees
        CollectParameters(4);
        float dot = std::fmaf(F(0), F(2), F(1) * F(3));
        float mag1 = std::sqrt(std::fmaf(F(0), F(0), F(1) * F(1)));
        float mag2 = std::sqrt(std::fmaf(F(2), F(2), F(3) * F(3)));
        SetF(0, std::acos(dot / (mag1 * mag2)) * 180.0f /
                    3.1415927410125732f);
        StoreParameters(1);
        return 0;
    }
    case 1445: { // L1551, rectangle overlap; double intermediates
        CollectParameters(8);
        auto lo = [](float centre, float size) {
            return static_cast<float>(static_cast<double>(centre) -
                                      0.5 * size);
        };
        auto hi = [](float centre, float size) {
            return static_cast<float>(0.5 * size +
                                      static_cast<double>(centre));
        };
        UpdateCompareFlag(hi(F(1), F(3)) >= lo(F(5), F(7)) &&
                          lo(F(1), F(3)) <= hi(F(5), F(7)) &&
                          hi(F(0), F(2)) >= lo(F(4), F(6)) &&
                          lo(F(0), F(2)) <= hi(F(4), F(6)));
        return 0;
    }
    case 1446: { // L1588
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        CVector local = Field<CVector>(object, 0x74);
        CVector rotated = Multiply3x3(
            local, *Field<CMatrix*>(object, 0x18));
        SetF(0, rotated.x * 50.0f);
        SetF(1, rotated.y * 50.0f);
        SetF(2, rotated.z * 50.0f);
        StoreParameters(3);
        return 0;
    }
    case 1447: { // L1613
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        CVector delta{F(1) * ext_timeStep * 0.02f,
                      F(2) * ext_timeStep * 0.02f,
                      F(3) * ext_timeStep * 0.02f};
        if (Field<uint8>(object, 0x28) & 4)
            return 0;
        CVector axisA = Field<CVector>(object, 0x68);
        axisA.Normalise();
        if (axisA.z == 1.0f)
            return 0;
        CVector axisB =
            CrossProduct(axisA, CVector{0.0f, 0.0f, 1.0f});
        axisB.Normalise();
        CVector axisC = CrossProduct(axisB, axisA);
        axisC.Normalise();
        CVector old = Field<CVector>(object, 0x68);
        CVector result{
            std::fmaf(delta.z, axisC.x,
                      std::fmaf(delta.y, axisA.x,
                                std::fmaf(delta.x, axisB.x, old.x))),
            std::fmaf(delta.z, axisC.y,
                      std::fmaf(delta.y, axisA.y,
                                std::fmaf(delta.x, axisB.y, old.y))),
            std::fmaf(delta.z, axisC.z,
                      std::fmaf(delta.y, axisA.z,
                                std::fmaf(delta.x, axisB.z, old.z)))};
        if (Field<uint8>(object, 0x28) & 4) {
            VCall<void (*)(void*, int32)>(object, 0x28, 0);
            reinterpret_cast<CPhysical*>(object)
                ->AddToMovingList();
        }
        Field<CVector>(object, 0x68) = result;
        return 0;
    }
    case 1448: { // L1671
        CollectParameters(1);
        CObject* object = ObjectAt(P(0));
        CVector v = Field<CVector>(object, 0x68);
        SetF(0, std::sqrt(std::fmaf(v.z, v.z,
                                    std::fmaf(v.x, v.x, v.y * v.y))) *
                    50.0f);
        StoreParameters(1);
        return 0;
    }
    case 1449: // L1694
    case 1450: { // L1709
        int32* variable =
            GetPointerToScriptVariable(commandId == 1449 ? 2 : 1);
        char label[8];
        ReadTextLabelFromScript(label, 8);
        std::strncpy(reinterpret_cast<char*>(variable), label, 8);
        return 0;
    }
    case 1453: // L1727
    case 1454: { // L1748
        int32* variable =
            GetPointerToScriptVariable(commandId == 1453 ? 2 : 1);
        char label[8];
        ReadTextLabelFromScript(label, 8);
        UpdateCompareFlag(std::strncmp(
                              reinterpret_cast<char*>(variable),
                              label, 8) == 0);
        return 0;
    }
    case 1456: { // L2023, segment intersection point
        CollectParameters(8);
        float dx1 = F(0) - F(2);
        float dy1 = F(1) - F(3);
        float dx2 = F(4) - F(6);
        float dy2 = F(5) - F(7);
        float slope1 = dy1 / (dx1 == 0.0f ? 9.999999974752427e-07f
                                           : dx1);
        float slope2 = dy2 / (dx2 == 0.0f ? 9.999999974752427e-07f
                                           : dx2);
        int32 fail = static_cast<int32>(0xC9742400);
        auto reject = [&]() {
            UpdateCompareFlag(0);
            P(0) = fail;
            P(1) = fail;
            StoreParameters(2);
            return int8(0);
        };
        if (slope2 - slope1 == 0.0f)
            return reject();
        float intercept1 = std::fma(-F(0), slope1, F(1));
        float intercept2 = std::fma(-F(4), slope2, F(5));
        float x = dx1 == 0.0f
                      ? F(0)
                      : (intercept1 - intercept2) / (slope2 - slope1);
        float y = dy1 == 0.0f
                      ? F(1)
                      : std::fma(intercept1, slope2,
                                 -slope1 * intercept2) /
                            (slope2 - slope1);
        // Bound order and the one-sided x checks follow the
        // original exactly (tail at 0x42147C).
        if (!(x >= static_cast<float>(
                       static_cast<double>(
                           std::min(F(0), F(2))) -
                       0.01)) ||
            y > static_cast<float>(
                    static_cast<double>(std::max(F(5), F(7))) +
                    0.01) ||
            y < static_cast<float>(
                    static_cast<double>(std::min(F(5), F(7))) -
                    0.01) ||
            y > static_cast<float>(
                    static_cast<double>(std::max(F(1), F(3))) +
                    0.01) ||
            y < static_cast<float>(
                    static_cast<double>(std::min(F(1), F(3))) -
                    0.01) ||
            x > static_cast<float>(
                    static_cast<double>(std::max(F(4), F(6))) +
                    0.01) ||
            x > static_cast<float>(
                    static_cast<double>(std::max(F(0), F(2))) +
                    0.01) ||
            x < static_cast<float>(
                    static_cast<double>(std::min(F(4), F(6))) -
                    0.01))
            return reject();
        UpdateCompareFlag(1);
        SetF(0, x);
        SetF(1, y);
        StoreParameters(2);
        return 0;
    }
    case 1462: // L2595
        PCPointer += 0x80;
        return 0;
    case 1465: { // L2680, inline CTaskSimplePause
        CollectParameters(2);
        void* mem = CTask::operator new(0x20);
        auto* task = new (mem) CTaskSimple();
        Field<uint16>(task, 0x18) = 0;
        Field<uint64>(task, 0x10) = 0;
        Field<int32>(task, 0x1C) = P(1);
        SetVtable(task, ext_pauseVtable);
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            0x5B9);
        return 0;
    }
    case 1466: { // L2711
        CollectParameters(2);
        int32 time = P(1);
        bool flag = false;
        if (time == -1)
            time = ext_standStillTime;
        else if (time == -2) {
            time = 999999;
            flag = true;
        }
        CTask* task = MakeTask<CTaskSimpleStandStill>(
            0x28, time, flag, false, 8.0f);
        GivePedScriptedTask(P(0), task, 0x5BA);
        return 0;
    }
    case 1467: { // L2755
        CollectParameters(3);
        CTask* task = MakeTask<CTaskComplexFallAndGetUp>(0x28, P(1),
                                                         P(2));
        GivePedScriptedTask(P(0), task, 0x5BB);
        return 0;
    }
    case 1468: { // L2789
        CollectParameters(2);
        auto* task = MakeTask<CTaskComplexJump>(0x20, 0);
        Field<uint8>(task, 0x1C) = P(1) != 0;
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            0x5BC);
        return 0;
    }
    case 1469: { // L2824
        CollectParameters(2);
        CTask* task = MakeTask<CTaskSimpleTired>(0x28, P(1));
        GivePedScriptedTask(P(0), task, 0x5BD);
        return 0;
    }
    case 1470: { // L2858
        CollectParameters(1);
        CTask* task = MakeTask<CTaskComplexDie>(
            0x38, static_cast<eWeaponType>(0),
            static_cast<AssocGroupId>(0),
            static_cast<AnimationId>(15), 4.0f, 0.0f, false, false,
            0, false);
        GivePedScriptedTask(P(0), task, 0x5BE);
        return 0;
    }
    case 1471: { // L2915, look at char
        CollectParameters(3);
        int32 time = P(2);
        if (time == -1)
            time = 20000;
        else if (time == -2)
            time = -1;
        LookAt(this, P(0),
               reinterpret_cast<CEntity*>(GetPed(P(1))), time, 5,
               const_cast<char*>("COMMAND_TASK_LOOK_AT_CHAR"));
        return 0;
    }
    case 1472: { // L2984, look at vehicle
        CollectParameters(3);
        int32 time = P(2);
        if (time == -1)
            time = 20000;
        else if (time == -2)
            time = 999999;
        LookAt(this, P(0),
               reinterpret_cast<CEntity*>(GetVehicle(P(1))), time,
               -1,
               const_cast<char*>("COMMAND_TASK_LOOK_AT_VEHICLE"));
        return 0;
    }
    case 1473: { // L3053, inline CTaskSimpleSay
        CollectParameters(2);
        void* mem = CTask::operator new(0x28);
        auto* task = new (mem) CTaskSimple();
        Field<uint16>(task, 0x20) = 0;
        Field<int32>(task, 0x10) = P(1);
        Field<int32>(task, 0x14) = -1;
        Field<uint64>(task, 0x18) = 0;
        SetVtable(task, ext_sayVtable);
        if (P(0) == -1)
            QueueSecondary(reinterpret_cast<CTask*>(task), 2);
        else
            SetSecondary(PedAt(P(0)),
                         reinterpret_cast<CTask*>(task), 2);
        return 0;
    }
    case 1474: { // L3096
        CollectParameters(1);
        CTask* task = MakeTask<CTaskSimpleShakeFist>(0x20);
        if (P(0) == -1)
            QueueSecondary(task, 4);
        else
            SetSecondary(PedAt(P(0)), task, 4);
        return 0;
    }
    case 1475: // L3139
        CollectParameters(1);
        GivePedScriptedTask(
            P(0), MakeRunAnimTask(0x8F, 0x19C, "Cower",
                                  ext_cowerVtable),
            0x5C3);
        return 0;
    case 1476: // L3171
        CollectParameters(2);
        GivePedScriptedTask(
            P(0), MakeTimedAnimTask(P(1), 0x8E, 0x19D, "HandsUp",
                                    ext_handsUpVtable),
            0x5C4);
        return 0;
    case 1477: { // L3214
        CollectParameters(2);
        int32 time;
        if (P(1) == -2)
            time = 0;
        else if (P(1) == -1)
            time = ext_lengthOfDuck;
        else
            time = P(1);
        CTask* task = MakeTask<CTaskSimpleDuck>(
            0x38, static_cast<uint8>(0),
            static_cast<uint16>(time), static_cast<int16>(-1));
        GivePedScriptedTask(P(0), task, 0x5C5);
        return 0;
    }
    case 1479: // L3256
        CollectParameters(1);
        GivePedScriptedTask(
            P(0), MakeRunAnimTask(0x97, 0x1A4, "UseAtm",
                                  ext_useAtmVtable),
            0x5C7);
        return 0;
    case 1480: // L3288
        CollectParameters(1);
        GivePedScriptedTask(
            P(0), MakeRunAnimTask(0x87, 0x1A5, "ScratchHead",
                                  ext_scratchHeadVtable),
            0x5C8);
        return 0;
    case 1481: // L3320
        CollectParameters(2);
        GivePedScriptedTask(
            P(0), MakeTimedAnimTask(P(1), 9, 0x1A6, "LookAbout",
                                    ext_lookAboutVtable),
            0x5C9);
        return 0;
    case 1482: { // L3365
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(1));
        int32 door = P(3) == -1
                         ? 0
                         : CCarEnterExit::
                               ComputeTargetDoorToEnterAsPassenger(
                                   *vehicle, P(3));
        int32 time;
        if (P(2) == -2)
            time = -1;
        else if (P(2) == -1)
            time = ext_enterCarPassengerTimedMsTime;
        else
            time = P(2);
        auto* task =
            MakeTask<CTaskComplexEnterCarAsPassengerTimed>(
                0x40, vehicle, door, time, true);
        Field<int32>(task, 0x2C) = ext_desiredMoveState;
        ext_desiredMoveState = 6;
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            0x5CA);
        return 0;
    }
    case 1483: { // L3435
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(1));
        int32 time;
        if (P(2) == -2)
            time = -1;
        else if (P(2) == -1)
            time = ext_enterCarDriverTimedMsTime;
        else
            time = P(2);
        auto* task = MakeTask<CTaskComplexEnterCarAsDriverTimed>(
            0x38, vehicle, time);
        Field<int32>(task, 0x24) = ext_desiredMoveState;
        ext_desiredMoveState = 6;
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            0x5CB);
        return 0;
    }
    case 1485: { // L3488
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexLeaveCar>(
            0x50, GetVehicle(P(1)), 0, 0, true, false);
        GivePedScriptedTask(P(0), task, 0x5CD);
        return 0;
    }
    case 1487: { // L3544
        CollectParameters(5);
        CVector target{F(2), F(3), F(4)};
        CTask* task = MakeTask<CTaskComplexLeaveCarAndFlee>(
            0x38, GetVehicle(P(1)), target, 0, 0, false);
        GivePedScriptedTask(P(0), task, 0x5CF);
        return 0;
    }
    case 1489: { // L3605
        CollectParameters(9);
        CVehicle* vehicle = GetVehicle(P(1));
        float z = F(4);
        if (z <= -100.0f)
            z = CWorld::FindGroundZForCoord(F(2), F(3));
        CVector target{F(2), F(3), z};
        int32 mode = P(7);
        if (mode == 0)
            mode = -1;
        else if (mode == 1)
            mode = 0x19F;
        CTask* task = MakeTask<CTaskComplexDriveToPoint>(
            0x50, vehicle, target, F(5), P(6), mode, -1.0f, P(8));
        GivePedScriptedTask(P(0), task, 0x5D1);
        return 0;
    }
    case 1490: { // L3678
        CollectParameters(4);
        CTask* task = MakeTask<CTaskComplexCarDriveWander>(
            0x38, GetVehicle(P(1)), P(3), F(2));
        GivePedScriptedTask(P(0), task, 0x5D2);
        return 0;
    }
    case 1491: { // L3725
        CollectParameters(6);
        CVector target{F(1), F(2), F(3)};
        CTask* task;
        if (P(5) == -2)
            task = MakeTask<CTaskComplexGoToPointAndStandStill>(
                0x38, P(4), target, ext_goToTargetRadius,
                ext_goToSlowDownDistance, false, true);
        else
            task = MakeTask<
                CTaskComplexGoToPointAndStandStillTimed>(
                0x48, P(4), target, ext_goToTargetRadius,
                ext_goToSlowDownDistance,
                P(5) == -1 ? ext_goToTimedMsTime : P(5));
        GivePedScriptedTask(P(0), task, 0x5D3);
        return 0;
    }
    case 1492: { // L3764
        CollectParameters(2);
        float heading = F(1) * 3.1415927410125732f / 180.0f;
        CTask* task = MakeTask<CTaskSimpleAchieveHeading>(
            0x20, heading, ext_headingChangeRateFrac,
            ext_headingTolerance);
        GivePedScriptedTask(P(0), task, 0x5D4);
        return 0;
    }
    case 1494: // L3806 (no collect)
        Field<int32>(ext_pointRoute, 0) = 0;
        return 0;
    case 1495: { // L3827
        CollectParameters(3);
        int32 count = Field<int32>(ext_pointRoute, 0);
        if (count > 7)
            return 0;
        CVector point{F(0), F(1), F(2)};
        Field<CVector>(ext_pointRoute,
                       4 + static_cast<std::size_t>(count) * 12) =
            point;
        Field<int32>(ext_pointRoute, 0) = count + 1;
        return 0;
    }
    case 1496: { // L3846
        CollectParameters(3);
        CTask* task = MakeTask<CTaskComplexFollowPointRoute>(
            0x50, P(1),
            *reinterpret_cast<const CPointRoute*>(ext_pointRoute),
            P(2), ext_followPointTargetRadius,
            ext_followPointSlowDown, false, true, true);
        GivePedScriptedTask(P(0), task, 0x5D8);
        return 0;
    }
    case 1497: { // L3886, inline SeekEntity<Standard>
        CollectParameters(4);
        CPed* ped = GetPed(P(1));
        int32 time = P(2);
        if (time == -2)
            time = -1;
        else if (time == -1)
            time = 0xC350;
        void* mem = CTask::operator new(0x60);
        auto* task = new (mem) CTaskComplex();
        SetVtable(task, ext_seekEntityVtable);
        Field<CPed*>(task, 0x18) = ped;
        Field<int32>(task, 0x20) = time;
        Field<int32>(task, 0x24) = 1000;
        Field<int32>(task, 0x28) = P(3);
        Field<uint64>(task, 0x2C) = 0x40000000;
        Field<int32>(task, 0x34) = 0x40000000;
        Field<void*>(task, 0x50) = ext_seekCalcVtable + 0x10;
        Field<uint16>(task, 0x40) = 0;
        Field<uint64>(task, 0x38) = 0;
        Field<uint8>(task, 0x5C) =
            (Field<uint8>(task, 0x5C) & 0xF0) | 3;
        Field<uint16>(task, 0x4C) = 0;
        Field<uint64>(task, 0x44) = 0;
        Field<int32>(task, 0x58) = 6;
        if (ped)
            reinterpret_cast<CEntity*>(ped)->RegisterReference(
                reinterpret_cast<CEntity**>(
                    static_cast<uint8*>(mem) + 0x18));
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            0x5D9);
        return 0;
    }
    case 1498: { // L3934
        CollectParameters(6);
        CVector point{F(1), F(2), F(3)};
        CTask* task = MakeTask<CTaskComplexFleePoint>(
            0x48, point, true, F(4), P(5));
        GivePedScriptedTask(P(0), task, 0x5DA);
        return 0;
    }
    case 1499: { // L3974; P(2) converted int -> float (scvtf)
        CollectParameters(4);
        CTask* task = MakeTask<CTaskComplexFleeEntity>(
            0x50,
            reinterpret_cast<CEntity*>(GetPed(P(1))), true,
            static_cast<float>(P(2)), P(3), ext_fleeCheckPeriod,
            ext_fleeThreshold);
        GivePedScriptedTask(P(0), task, 0x5DB);
        return 0;
    }
    case 1404:
    case 1408:
    case 1412:
    case 1414:
    case 1417:
    case 1419:
    case 1423:
    case 1424:
    case 1427:
    case 1432:
    case 1433:
    case 1451:
    case 1452:
    case 1455:
    case 1460:
        return -1;
    default:
        if (commandId >= 1403 && commandId <= 1499)
            return 0;
        return -1;
    }
}

// 0x421678, script8.cpp:4015, switch at line 4233. Dispatch
// subtracts 1500 (jump table 0x743A24, 94 entries): 1594+
// return -1, no-case opcodes return 0. Constants TERAMATI:
// 180.0f (0x70C0DC), pi (0x70C190), -90.0f (0x73AB84),
// 360.0f (0x7338C8), 1000.0f (0x7338EC), 0.01f (0x7109B4),
// 1/65536 (0x71354C).
int8 CRunningScript::ProcessCommands1500To1599(int32 commandId) {
    switch (commandId) {
    case 1500: { // L4239
        CollectParameters(6);
        CVector point{F(1), F(2), F(3)};
        CTask* task = MakeTask<CTaskComplexSmartFleePoint>(
            0x50, point, true, F(4), P(5));
        GivePedScriptedTask(P(0), task, 0x5DC);
        return 0;
    }
    case 1501: { // L4278; P(2) converted int -> float (scvtf)
        CollectParameters(4);
        CTask* task = MakeTask<CTaskComplexSmartFleeEntity>(
            0x50, reinterpret_cast<CEntity*>(GetPed(P(1))), true,
            static_cast<float>(P(2)), P(3),
            ext_smartFleeCheckPeriod, ext_smartFleeThreshold);
        GivePedScriptedTask(P(0), task, 0x5DD);
        return 0;
    }
    case 1502: // L4318
        CollectParameters(1);
        GivePedScriptedTask(P(0),
                            MakeWanderTask(ext_wanderStandardVtable),
                            0x5DE);
        return 0;
    case 1506: { // L4404
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexKillPedOnFoot>(
            0x50, GetPed(P(1)), -1, 0, 0, 0, 1);
        GivePedScriptedTask(P(0), task, 0x5E2);
        return 0;
    }
    case 1513: // L4517: collect only
        CollectParameters(2);
        return 0;
    case 1515: { // L4541
        CollectParameters(2);
        CVehicleRecording::StartPlaybackRecordedCar(
            GetVehicle(P(0)), static_cast<uint32>(P(1)), false,
            false);
        return 0;
    }
    case 1516: { // L4557
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        if (vehicle)
            CVehicleRecording::StopPlaybackRecordedCar(vehicle);
        return 0;
    }
    case 1517: { // L4575
        CollectParameters(1);
        CVehicleRecording::PausePlaybackRecordedCar(
            GetVehicle(P(0)));
        return 0;
    }
    case 1518: { // L4590
        CollectParameters(1);
        CVehicleRecording::UnpausePlaybackRecordedCar(
            GetVehicle(P(0)));
        return 0;
    }
    case 1521: // L4657
    case 1522: // L4682
    case 1523: // L4707
    case 1524: { // L4732; shared tail, mode byte differs
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CVehicle* target = GetVehicle(P(1));
        Field<CVehicle*>(vehicle, 0x550) = target;
        reinterpret_cast<CEntity*>(target)->RegisterReference(
            reinterpret_cast<CEntity**>(
                static_cast<uint8*>(static_cast<void*>(vehicle)) +
                0x550));
        uint8 mode = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint32>(mode - 0x39) < 2)
            return 0;
        Field<uint8>(vehicle, 0x4EA) =
            static_cast<uint8>(0x1D + (commandId - 1521));
        return 0;
    }
    case 1525: { // L4761
        CollectParameters(6);
        CVector point{F(1), F(2), F(3)};
        int32 time = P(5);
        if (time == -2)
            time = -1;
        else if (time == -1)
            time = ext_followNodeDefaultTime;
        CTask* task = MakeTask<CTaskComplexFollowNodeRoute>(
            0x78, P(4), point, ext_followNodeTargetRadius,
            ext_followNodeSlowDown, ext_followNodeThreshold, true,
            time, true);
        GivePedScriptedTask(P(0), task, 0x5F5);
        return 0;
    }
    case 1526:
    case 1527:
    case 1528:
    case 1529:
    case 1530:
    case 1531:
    case 1532:
    case 1533:
    case 1534:
    case 1535:
    case 1536:
    case 1537: // L4828
        CharInAngledAreaCheckCommand(commandId);
        return 0;
    case 1538: { // L4834
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        int32 result = 0;
        if (Field<uint8>(ped, 0x585) & 1) {
            void* other = Field<void*>(ped, 0x708);
            if (other) {
                int16 value = Field<int16>(other, 0x32);
                if (value == 0x1B6 || value == 0x1A4)
                    result = 1;
            }
        }
        UpdateCompareFlag(static_cast<uint8>(result));
        return 0;
    }
    case 1539: { // L4868
        CollectParameters(6);
        CVector point{F(1), F(2), F(3)};
        CTask* task = MakeTask<CTaskComplexGoToPointAnyMeans>(
            0x48, P(4), point, GetVehicle(P(5)),
            ext_goToAnyMeansTargetRadius, -1);
        GivePedScriptedTask(P(0), task, 0x603);
        return 0;
    }
    case 1540: { // L4914
        CollectParameters(2);
        float angle = CGeneral::GetATanOfXY(F(0), F(1)) * 180.0f /
                          3.1415927410125732f -
                      90.0f;
        while (angle < 0.0f)
            angle += 360.0f;
        SetF(0, angle);
        StoreParameters(1);
        return 0;
    }
    case 1541: // L4936; literal 1541 in the original
        PlayAnimScriptCommand(1541);
        return 0;
    case 1542: { // L4943
        CollectParameters(4);
        ext_thePaths.MakeRequestForNodesToBeLoaded(
            std::min(F(0), F(2)), std::max(F(0), F(2)),
            std::min(F(1), F(3)), std::max(F(1), F(3)));
        return 0;
    }
    case 1543: // L4974
        ext_thePaths.ReleaseRequestedNodes();
        return 0;
    case 1546: { // L5007
        CollectParameters(1);
        char name[64];
        CDecisionMakerTypesFileLoader::GetPedDMName(P(0), name);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 7);
        int32 loaded = CDecisionMakerTypesFileLoader::
            LoadDecisionMaker(name, 0, IsThisAMissionScript, -1);
        P(0) = CTheScripts::GetNewUniqueScriptThingIndex(loaded, 7);
        StoreParameters(1);
        if (IsThisAMissionScript)
            MissionCleanUp()->AddEntityToList(P(0), 9);
        return 0;
    }
    case 1547: { // L5038
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        int32 type;
        if (P(1) == -1) {
            type = -1;
        } else {
            type = CTheScripts::GetActualScriptThingIndex(P(1), 7);
            if (type == -1)
                return 0;
        }
        reinterpret_cast<CPedIntelligence*>(
            Field<void*>(ped, 0x538))
            ->SetPedDecisionMakerType(type);
        return 0;
    }
    case 1549: { // L5071
        CollectParameters(5);
        alignas(4) char colour[4];
        new (colour) CRGBA(static_cast<uint8>(P(1)),
                           static_cast<uint8>(P(2)),
                           static_cast<uint8>(P(3)),
                           static_cast<uint8>(P(4)));
        char* line = ext_introTextLines +
                     static_cast<std::size_t>(ext_numIntroTextLines) *
                         0x44;
        std::memcpy(line + 0x1D, colour, 4);
        line[0x21] = static_cast<char>(P(0));
        return 0;
    }
    case 1550: { // L5089
        CollectParameters(1);
        UpdateCompareFlag(
            CVehicleRecording::IsPlaybackGoingOnForCar(
                GetVehicle(P(0))) &
            1);
        return 0;
    }
    case 1551: { // L5111
        CollectParameters(2);
        auto setRanges = [&](CPed* ped) {
            auto* intelligence = reinterpret_cast<CPedIntelligence*>(
                Field<void*>(ped, 0x538));
            intelligence->SetSeeingRange(F(1));
            intelligence->SetHearingRange(F(1));
        };
        if (P(0) != -1) {
            setRanges(GetPed(P(0)));
            return 0;
        }
        // Walk ms_listMovingEntityPtrs: node {entity, next}.
        void* node = ext_movingEntityPtrs;
        while (node) {
            void* entity = Field<void*>(node, 0);
            node = Field<void*>(node, 8);
            if ((Field<uint8>(entity, 0x5A) & 7) == 3 &&
                Field<uint8>(entity, 0x548) == 2)
                setRanges(reinterpret_cast<CPed*>(entity));
        }
        return 0;
    }
    case 1553: { // L5192
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[32];
        ReadTextLabelFromScript(label, 0x18);
        UpdateCompareFlag(RpAnimBlendClumpGetAssociation(
                              Field<RpClump*>(ped, 0x20), label) !=
                          nullptr);
        return 0;
    }
    case 1554: { // L5219
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[32];
        ReadTextLabelFromScript(label, 0x18);
        CAnimBlendAssociation* association =
            RpAnimBlendClumpGetAssociation(
                Field<RpClump*>(ped, 0x20), label);
        CollectParameters(1);
        if (association) {
            uint16& flags = Field<uint16>(association, 0x46);
            if (P(0) == 0)
                flags &= static_cast<uint16>(~1);
            else
                flags |= 1;
        }
        return 0;
    }
    case 1555: { // L5254
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[32];
        ReadTextLabelFromScript(label, 0x18);
        CAnimBlendAssociation* association =
            RpAnimBlendClumpGetAssociation(
                Field<RpClump*>(ped, 0x20), label);
        if (association) {
            void* hierarchy = Field<void*>(association, 0x28);
            SetF(0, Field<float>(association, 0x38) /
                        Field<float>(hierarchy, 0x18));
        } else {
            P(0) = 0;
        }
        StoreParameters(1);
        return 0;
    }
    case 1556: { // L5287
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[32];
        ReadTextLabelFromScript(label, 0x18);
        CAnimBlendAssociation* association =
            RpAnimBlendClumpGetAssociation(
                Field<RpClump*>(ped, 0x20), label);
        CollectParameters(1);
        if (association) {
            void* hierarchy = Field<void*>(association, 0x28);
            association->SetCurrentTime(
                F(0) * Field<float>(hierarchy, 0x18));
        }
        return 0;
    }
    case 1557: { // L5323
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 4);
        int32 slot =
            CTaskSequences::GetAvailableSlot(IsThisAMissionScript);
        if (static_cast<uint32>(slot) > 0x3F) {
            P(0) = -1;
            StoreParameters(1);
            return 0;
        }
        ext_sequenceIsOpened[slot] = 1;
        reinterpret_cast<CTaskComplexSequence*>(
            ext_taskSequence +
            static_cast<std::size_t>(slot) * 0x70)
            ->Flush();
        ext_activeSequence = slot;
        P(0) = CTheScripts::GetNewUniqueScriptThingIndex(slot, 4);
        if (IsThisAMissionScript)
            MissionCleanUp()->AddEntityToList(P(0), 8);
        StoreParameters(1);
        return 0;
    }
    case 1558: { // L5365
        CollectParameters(1);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 4);
        if (static_cast<uint32>(index) > 0x3F)
            return 0;
        ext_sequenceIsOpened[index] = 0;
        ext_activeSequence = -1;
        return 0;
    }
    case 1560: { // L5409
        CollectParameters(2);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(1), 4);
        if (static_cast<uint32>(index) > 0x3F)
            return 0;
        CTask* task =
            MakeTask<CTaskComplexUseSequence>(0x28, index);
        GivePedScriptedTask(P(0), task, 0x618);
        return 0;
    }
    case 1562: { // L5427
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        uint64 flags = Field<uint64>(ped, 0x28);
        if (P(1) == 0)
            Field<uint64>(ped, 0x28) = flags & ~uint64(1);
        else
            Field<uint64>(ped, 0x28) = flags | 1;
        return 0;
    }
    case 1563: { // L5451
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[32];
        ReadTextLabelFromScript(label, 0x18);
        CAnimBlendAssociation* association =
            RpAnimBlendClumpGetAssociation(
                Field<RpClump*>(ped, 0x20), label);
        if (association) {
            void* hierarchy = Field<void*>(association, 0x28);
            SetF(0, Field<float>(hierarchy, 0x18) * 1000.0f);
        } else {
            P(0) = 0;
        }
        StoreParameters(1);
        return 0;
    }
    case 1565: { // L5484
        CollectParameters(1);
        int32 handle = P(0);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(handle, 4);
        if (static_cast<uint32>(index) <= 0x3F) {
            char* sequence =
                ext_taskSequence +
                static_cast<std::size_t>(index) * 0x70;
            int32 count = Field<int32>(sequence, 0x6C);
            ext_sequenceIsOpened[index] = 0;
            if (count == 0) {
                sequence[0x68] = 0;
                reinterpret_cast<CTaskComplexSequence*>(sequence)
                    ->Flush();
            } else {
                sequence[0x68] = 1;
            }
            ext_scriptSequenceTaskArray[index * 4] = 0;
        }
        if (IsThisAMissionScript)
            MissionCleanUp()->RemoveEntityFromList(handle, 8);
        return 0;
    }
    case 1566: { // L5532
        CollectParameters(6);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 6);
        int32 effect = CScripted2dEffects::AddScripted2DEffect(-1.0f);
        int32 sequence =
            CTheScripts::GetActualScriptThingIndex(P(5), 4);
        if (static_cast<uint32>(sequence | effect) > 0x3F) {
            P(0) = -1;
            StoreParameters(1);
            return 0;
        }
        auto direction = [](float degrees) {
            float radians = degrees * 3.1415927410125732f / 180.0f;
            CVector v{-std::sin(radians), std::cos(radians), 0.0f};
            v.Normalise();
            return v;
        };
        CVector first = direction(F(3));
        CVector second = direction(F(4));
        ext_effectSequenceTaskIDs[effect] = sequence;
        char* record = ext_msEffects +
                       static_cast<std::size_t>(effect) * 0x40;
        record[0xC] = 3;
        Field<CVector>(record, 0x10) = first;
        Field<CVector>(record, 0x1C) = first;
        Field<CVector>(record, 0x28) = second;
        Field<CVector>(record, 0) = CVector{F(0), F(1), F(2)};
        record[0x34] = 7;
        P(0) = CTheScripts::GetNewUniqueScriptThingIndex(effect, 6);
        if (IsThisAMissionScript)
            MissionCleanUp()->AddEntityToList(P(0), 7);
        StoreParameters(1);
        return 0;
    }
    case 1567: { // L5612
        CollectParameters(1);
        int32 handle = P(0);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(handle, 6);
        if (static_cast<uint32>(index) <= 0x3F)
            ext_effectsActivated[index] = 0;
        if (IsThisAMissionScript)
            MissionCleanUp()->RemoveEntityFromList(handle, 7);
        return 0;
    }
    case 1569: { // L5724, create emergency/civilian ped at effect
        CollectParameters(4);
        int32 effect =
            CTheScripts::GetActualScriptThingIndex(P(2), 6);
        if (static_cast<uint32>(effect) > 0x3F) {
            P(0) = -1;
            StoreParameters(1);
            return 0;
        }
        GetCorrectPedModelIndexForEmergencyServiceType(P(0), &P(1));
        CPed* ped;
        if (P(0) == 6) {
            ped = new (CPed::operator new(0x9C8))
                CCopPed(static_cast<eCopType>(P(1)));
        } else if ((P(0) | 1) == 0x13) {
            ped = new (CPed::operator new(0x988))
                CEmergencyPed(static_cast<uint32>(P(0)),
                              static_cast<uint32>(P(1)));
        } else {
            ped = new (CPed::operator new(0x988))
                CCivilianPed(static_cast<ePedType>(P(0)),
                             static_cast<uint32>(P(1)));
        }
        ped->SetCharCreatedBy(2);
        Field<uint64>(ped, 0x584) &= ~uint64(0x80000000);
        char* effectRecord = ext_msEffects +
                             static_cast<std::size_t>(effect) * 0x40;
        CPedAttractorPedPlacer::PlacePedAtEffect(
            *reinterpret_cast<const C2dEffect*>(effectRecord),
            nullptr, ped, 0.01f);
        CVector pos;
        void* matrix = Field<void*>(ped, 0x18);
        pos = matrix ? Field<CVector>(matrix, 0x30)
                     : Field<CVector>(ped, 0x08);
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(ped));
        if (IsThisAMissionScript)
            Field<uint64>(ped, 0x28) |= 0x40000;
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        // Default task switch on P(3) (table at 0x743B9C):
        // 1466 stand still, 1503 none, 1504 wander criminal,
        // everything else wander standard.
        if (P(3) != 1503) {
            CTask* task;
            if (P(3) == 1466)
                task = MakeTask<CTaskSimpleStandStill>(
                    0x28, 0, true, false, 8.0f);
            else if (P(3) == 1504)
                task = MakeWanderTask(ext_wanderCriminalVtable);
            else
                task = MakeWanderTask(ext_wanderStandardVtable);
            void* intelligence = Field<void*>(ped, 0x538);
            reinterpret_cast<CTaskManager*>(
                static_cast<uint8*>(intelligence) + 8)
                ->SetTask(task, 4, false);
        }
        CTask* useEffect = MakeTask<CTaskComplexUseEffect>(
            0x40, reinterpret_cast<C2dEffect*>(effectRecord),
            nullptr);
        alignas(16) char eventBuffer[64];
        auto* event = new (eventBuffer)
            CEventScriptCommand(3, useEffect, false);
        void* intelligence = Field<void*>(ped, 0x538);
        CEvent* added = reinterpret_cast<CEventGroup*>(
                            static_cast<uint8*>(intelligence) + 0xC8)
                            ->Add(*event, false);
        int32 slot = CPedScriptedTaskRecord::GetVacantSlot();
        reinterpret_cast<CPedScriptedTaskRecordData*>(
            ext_scriptedTasks +
            static_cast<std::size_t>(slot) * 0x28)
            ->Set(ped, 0x621,
                  reinterpret_cast<const CEventScriptCommand*>(
                      added));
        ext_totalMissionPeds++;
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        if (IsThisAMissionScript)
            MissionCleanUp()->AddEntityToList(P(0), 2);
        event->~CEventScriptCommand();
        StoreParameters(1);
        return 0;
    }
    case 1570: { // L5866
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexLeaveCar>(
            0x50, GetVehicle(P(1)), 0, 0, false, false);
        GivePedScriptedTask(P(0), task, 0x622);
        return 0;
    }
    case 1571: // L5901; P(1) int -> float
    case 1572: // L5915; P(1) float bits
    case 1573: // L5928
    case 1574: // L5942
    case 1575: // L5956
    case 1576: // L5970
    case 1577: // L5984
    case 1578: { // L5998
        CollectParameters(2);
        bool intValue = (commandId & 1) != 0;
        float value = intValue ? static_cast<float>(P(1)) : F(1);
        uint16 stat = static_cast<uint16>(P(0));
        uint8 display = 1;
        switch (commandId) {
        case 1571:
        case 1572:
            CStats::IncrementStat(stat, value);
            break;
        case 1573:
        case 1574:
            CStats::DecrementStat(stat, value);
            display = 0;
            break;
        case 1575:
        case 1576:
            CStats::SetNewRecordStat(stat, value);
            break;
        default:
            CStats::SetStatValue(stat, value);
            break;
        }
        CStats::DisplayScriptStatUpdateMessage(
            display, static_cast<uint32>(P(0)), value);
        return 0;
    }
    case 1582: { // L6054
        CollectParameters(2);
        int32 status =
            CPedScriptedTaskRecord::GetStatus(GetPed(P(0)), P(1));
        P(0) = status == -1 ? 7 : status;
        StoreParameters(1);
        return 0;
    }
    case 1583: { // L6079
        CollectParameters(1);
        int32 allocator = P(0);
        (void)CTheScripts::GetActualScriptThingIndex(
            CollectNextParameterWithoutIncreasingPC(), 8);
        int32 group = CPedGroups::AddGroup();
        GroupIntelligence(group)->SetDefaultTaskAllocatorType(
            allocator);
        PedGroup(group)[0x498] = 1;
        P(0) = CTheScripts::GetNewUniqueScriptThingIndex(group, 8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            MissionCleanUp()->AddEntityToList(P(0), 5);
        return 0;
    }
    case 1584: { // L6113, set group leader
        CollectParameters(2);
        int32 group =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        CPed* ped = GetPed(P(1));
        if (static_cast<uint32>(group) > 7)
            return 0;
        if (!ped->IsPlayer()) {
            CTask* task =
                MakeTask<CTaskComplexBeInGroup>(0x48, group, true);
            alignas(16) char eventBuffer[64];
            auto* event = new (eventBuffer)
                CEventScriptCommand(3, task, false);
            void* intelligence = Field<void*>(ped, 0x538);
            reinterpret_cast<CEventGroup*>(
                static_cast<uint8*>(intelligence) + 0xC8)
                ->Add(*event, false);
            event->~CEventScriptCommand();
        }
        GroupMembership(group)->SetLeader(ped);
        reinterpret_cast<CPedGroup*>(PedGroup(group))->Process();
        return 0;
    }
    case 1585: { // L6148, add group follower
        CollectParameters(2);
        int32 group =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        CPed* ped = GetPed(P(1));
        if (static_cast<uint32>(group) > 7)
            return 0;
        CTask* task =
            MakeTask<CTaskComplexBeInGroup>(0x48, group, false);
        alignas(16) char eventBuffer[64];
        auto* event =
            new (eventBuffer) CEventScriptCommand(3, task, false);
        void* intelligence = Field<void*>(ped, 0x538);
        reinterpret_cast<CEventGroup*>(
            static_cast<uint8*>(intelligence) + 0xC8)
            ->Add(*event, false);
        CPedGroupMembership* membership = GroupMembership(group);
        if (membership->CountMembersExcludingLeader() >= 7) {
            CPed* leader = membership->GetLeader();
            if (leader && leader->IsPlayer())
                membership->RemoveNFollowers(1);
        }
        membership->AddFollower(ped);
        reinterpret_cast<CPedGroup*>(PedGroup(group))->Process();
        CPed* leader = membership->GetLeader();
        if (leader) {
            // The leader's vehicle (BELUM TERBUKTI field names):
            // +0x708 when +0x585 bit0 set, else the +0x18 field
            // of its FindTaskByType(0x2BD) task.
            void* vehicle = nullptr;
            if ((Field<uint8>(leader, 0x585) & 1) &&
                Field<void*>(leader, 0x708)) {
                vehicle = Field<void*>(leader, 0x708);
            } else {
                CTask* leaderTask =
                    reinterpret_cast<CPedIntelligence*>(
                        Field<void*>(leader, 0x538))
                        ->FindTaskByType(0x2BD);
                if (leaderTask)
                    vehicle = Field<void*>(leaderTask, 0x18);
            }
            uint8 count = vehicle ? Field<uint8>(vehicle, 0x5EC) : 0;
            void* found = nullptr;
            if (count != 0) {
                for (int32 i = 0xB5;; i++) {
                    void* entry = Field<void*>(
                        vehicle,
                        static_cast<std::size_t>(i) * 8);
                    if (!entry) {
                        found = vehicle;
                        break;
                    }
                    if (i - 0xB4 >= count)
                        break;
                }
            }
            if (found) {
                alignas(16) char responseBuffer[64];
                auto* response =
                    new (responseBuffer) CEventEditableResponse();
                SetVtable(response, ext_leaderEnteredCarVtable);
                Field<void*>(response, 0x18) = found;
                reinterpret_cast<CEntity*>(found)->RegisterReference(
                    reinterpret_cast<CEntity**>(
                        responseBuffer + 0x18));
                response->ComputeResponseTaskType(
                    reinterpret_cast<CPedGroup*>(PedGroup(group)));
                int16 responseType =
                    Field<int16>(responseBuffer, 0xE);
                if (responseType == 0x5E9) {
                    void* heapEvent = CEvent::operator new(0x20);
                    auto* heapResponse =
                        new (heapEvent) CEventEditableResponse();
                    SetVtable(heapResponse,
                              ext_leaderEnteredCarVtable);
                    Field<void*>(heapResponse, 0x18) = found;
                    reinterpret_cast<CEntity*>(found)
                        ->RegisterReference(
                            reinterpret_cast<CEntity**>(
                                static_cast<uint8*>(heapEvent) +
                                0x18));
                    alignas(16) char groupEventBuffer[64];
                    auto* groupEvent = new (groupEventBuffer)
                        CEventGroupEvent(
                            leader,
                            reinterpret_cast<CEvent*>(heapResponse));
                    GroupIntelligence(group)->AddEvent(*groupEvent);
                    groupEvent->~CEventGroupEvent();
                } else if (responseType == 0x5E8) {
                    alignas(16) char passengerBuffer[64];
                    auto* passengerTask =
                        new (passengerBuffer)
                            CTaskComplexEnterCarAsPassenger(
                                reinterpret_cast<CVehicle*>(found), 0,
                                true);
                    GroupIntelligence(group)->SetScriptCommandTask(
                        ped, *passengerTask);
                    if (!(Field<uint64>(ped, 0x58C) &
                          (uint64(1) << 25))) {
                        Field<uint64>(ped, 0x58C) |=
                            uint64(1) << 25;
                        alignas(16) char sequenceBuffer[128];
                        auto* sequence =
                            new (sequenceBuffer)
                                CTaskComplexSequence();
                        CTask* drive =
                            MakeTask<CTaskSimpleCarDrive>(
                                0x78,
                                reinterpret_cast<CVehicle*>(found),
                                nullptr, true);
                        sequence->AddTask(drive);
                        CTask* fallback =
                            GroupIntelligence(group)->GetTaskDefault(
                                ped);
                        if (fallback)
                            sequence->AddTask(
                                VCall<CTask* (*)(void*)>(fallback,
                                                         0x10));
                        GroupIntelligence(group)->SetDefaultTask(
                            ped, *sequence);
                        sequence->~CTaskComplexSequence();
                    }
                    passengerTask
                        ->~CTaskComplexEnterCarAsPassenger();
                }
                void* referenced = Field<void*>(responseBuffer, 0x18);
                if (referenced)
                    reinterpret_cast<CEntity*>(referenced)
                        ->CleanUpOldReference(
                            reinterpret_cast<CEntity**>(
                                responseBuffer + 0x18));
                response->~CEventEditableResponse();
            }
        }
        event->~CEventScriptCommand();
        return 0;
    }
    case 1586: { // L6284
        CollectParameters(1);
        int32 handle = P(0);
        int32 group =
            CTheScripts::GetActualScriptThingIndex(handle, 8);
        if (static_cast<uint32>(group) <= 7) {
            bool remove = false;
            if (!ext_activeGroups[group]) {
                remove = true;
            } else {
                CPed* leader = GroupMembership(group)->GetLeader();
                if (!leader || !GroupMembership(group)
                                    ->GetLeader()
                                    ->IsPlayer())
                    remove = true;
            }
            if (remove)
                CPedGroups::RemoveGroup(group);
            else
                CPedGroups::RemoveAllFollowersFromGroup(group);
        }
        if (IsThisAMissionScript)
            MissionCleanUp()->RemoveEntityFromList(handle, 5);
        return 0;
    }
    case 1587: { // L6328, inline CTaskComplexLeaveAnyCar
        CollectParameters(1);
        void* mem = CTask::operator new(0x20);
        auto* task = new (mem) CTaskComplex();
        Field<int32>(task, 0x18) = 0;
        Field<uint16>(task, 0x1C) = 1;
        SetVtable(task, ext_leaveAnyCarVtable);
        GivePedScriptedTask(P(0), reinterpret_cast<CTask*>(task),
                            0x633);
        return 0;
    }
    case 1588: { // L6360
        CollectParameters(5);
        CTask* task = MakeTask<CTaskComplexKillPedOnFoot>(
            0x50, GetPed(P(1)), -1,
            static_cast<uint32>(P(2)), static_cast<uint32>(P(3)),
            static_cast<uint32>(P(4)), 1);
        GivePedScriptedTask(P(0), task, 0x634);
        return 0;
    }
    case 1589: { // L6405
        CollectParameters(3);
        CTask* task = MakeTask<CTaskSimpleGunControl>(
            0x50,
            reinterpret_cast<CEntity*>(GetPed(P(1))), nullptr,
            nullptr, static_cast<int8>(0), static_cast<int16>(1),
            P(2));
        GivePedScriptedTask(P(0), task, 0x635);
        return 0;
    }
    case 1590: // L6446: collect only
        CollectParameters(9);
        return 0;
    case 1591: { // L6493
        CollectParameters(8);
        CVector point{F(1), F(2), F(3)};
        CTask* task = MakeTask<CTaskComplexGoToPointShooting>(
            0x50, P(4), point,
            reinterpret_cast<CEntity*>(GetPed(P(7))),
            CVector{0.0f, 0.0f, 0.0f}, F(5), F(6));
        GivePedScriptedTask(P(0), task, 0x637);
        return 0;
    }
    case 1592: { // L6541
        CollectParameters(2);
        if (P(0) == -1) {
            CTask* task = MakeTask<CTaskSimpleSetStayInSamePlace>(
                0x18, P(1) != 0);
            ActiveSequence()->AddTask(task);
            return 0;
        }
        CPed* ped = GetPed(P(0));
        alignas(16) char taskBuffer[64];
        auto* task = new (taskBuffer)
            CTaskSimpleSetStayInSamePlace(P(1) != 0);
        task->ProcessPed(ped);
        task->~CTaskSimpleSetStayInSamePlace();
        return 0;
    }
    case 1593: { // L6572
        CollectParameters(2);
        CTask* task =
            MakeTask<CTaskComplexTurnToFaceEntityOrCoord>(
                0x38,
                reinterpret_cast<CEntity*>(GetPed(P(1))),
                ext_headingChangeRateFrac, ext_headingTolerance);
        GivePedScriptedTask(P(0), task, 0x639);
        return 0;
    }
    default:
        if (commandId >= 1500 && commandId <= 1593)
            return 0;
        return -1;
    }
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script8free_anchor = 1; }
