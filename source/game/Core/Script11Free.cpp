// Script11Free — see Script11Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script11.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector),
// Skeleton.h (RsGlobal). TheScripts.h cannot be included next
// to RunningScript.h (its placeholder CRunningScript), so
// CTheScripts statics/functions used here are declared
// minimally below with their original mangled names — same
// practice as Script10Free.cpp; coordinator dedupe. Other
// external classes are likewise minimal declarations with
// exact signatures (mangling TERAMATI from PLT relocations);
// entity fields are reached by raw offset, noted where the
// meaning is known and left as offsets where it is not
// (BELUM TERBUKTI). Data globals use asm-labelled aliases
// with the original mangled names (GOT relocations TERAMATI).
#include "Script11Free.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <new>

#include "Skeleton.h" // RsGlobal / RsGlobalType

class CEntity;
class CObject;
class CVehicle;
class CPed;
class CDecisionMakerTypes;
class RpClump;
class CMatrix;
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
struct CVector2D {
    float x, y;
};
VALIDATE_SIZE(CVector2D, 0x8);
struct CBoundBox {
    CVector min; // +0x00
    CVector max; // +0x0C
};
VALIDATE_SIZE(CBoundBox, 0x18);
VALIDATE_OFFSET(CBoundBox, max, 0x0C);
enum eWeaponType : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum eZoneType : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;

class CPointRoute {
public:
    char _raw[1];
};
class CPatrolRoute {
public:
    char _raw[1];
};
class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskComplexDie : public CTask {
public:
    CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float,
                    float, bool, bool, int32, bool);
};
class CTaskComplexDrivePointRoute : public CTask {
public:
    CTaskComplexDrivePointRoute(CVehicle*,
                                const CPointRoute&, float,
                                int32, int32, float, int32);
};
class CTaskComplexFollowPatrolRoute : public CTask {
public:
    CTaskComplexFollowPatrolRoute(int32,
                                  const CPatrolRoute&,
                                  int32, float, float);
};
class CTaskComplexFollowPedFootsteps : public CTask {
public:
    CTaskComplexFollowPedFootsteps(CPed*);
};
class CTaskComplexGoToPointAndStandStill : public CTask {
public:
    CTaskComplexGoToPointAndStandStill(int32, const CVector&,
                                       float, float, bool, bool);
};
class CTaskComplexPartnerGreet : public CTask {
public:
    CTaskComplexPartnerGreet(char*, CPed*, uint8, float, int32,
                             CVector);
};
class CTaskComplexSequence : public CTask {
public:
    CTaskComplexSequence();
    void AddTask(CTask*);
};
class CTaskComplexWalkAlongsidePed : public CTask {
public:
    CTaskComplexWalkAlongsidePed(CPed*, float);
};
class CTaskSimpleDie : public CTask {
public:
    CTaskSimpleDie(const char*, const char*, int32, float, float);
};
class CTaskSimpleSetKindaStayInSamePlace : public CTask {
public:
    CTaskSimpleSetKindaStayInSamePlace(bool);
    ~CTaskSimpleSetKindaStayInSamePlace();
    void ProcessPed(CPed*);
};
class CTaskSimpleSlideToCoord : public CTask {
public:
    CTaskSimpleSlideToCoord(const CVector&, float, float,
                            const char*, const char*, int32, float,
                            bool, int32);
};
class CTaskSimpleSwim : public CTask {
public:
    CTaskSimpleSwim(const CVector*, CPed*);
};
class CTaskManager {
public:
    CTask* FindActiveTaskByType(int32) const;
    CTask* GetSimplestActiveTask() const;
};
class CEvent;
class CEventScriptCommand {
public:
    CEventScriptCommand(int32, CTask*, bool);
    ~CEventScriptCommand();
};
class CEventGroup {
public:
    void Add(CEvent&, bool);
};
class CEventGlobalGroup {
public:
    float GetSoundLevel(CEntity*, CVector&);
};
CEventGlobalGroup* GetEventGlobalGroup();

class CTheScripts {
public:
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type);
    static int32 GetNewUniqueScriptThingIndex(int32, uint8);
    static void ClearSpaceForMissionEntity(const CVector&,
                                           CEntity*);
    static void AddToListOfConnectedLodObjects(CObject*, CObject*);
};
class CScriptsForBrains {
public:
    void AddNewStreamedScriptBrainForCodeUse(int16, char*, int8);
};
// Only the C2 constructor symbol exists in the target
// (TERAMATI), so construction goes through an asm-labelled
// alias rather than a C++ constructor reference (which
// would name C1).
void ConstructDecisionMakerTypes(void*)
    asm("_ZN19CDecisionMakerTypesC2Ev");
class CDecisionMakerTypes {
public:
    void CopyDecisionMaker(int32, int32, uint8);
    static CDecisionMakerTypes* m_pPedDecisionTypes;
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
};
class CAnimBlendAssociation {
public:
    void SetCurrentTime(float);
};
void* RpAnimBlendClumpGetAssociation(RpClump*, const char*);
bool RpAnimBlendClumpIsInitialized(RpClump*);
class CBirds {
public:
    static void CreateNumberOfBirds(CVector, CVector, int32,
                                    int32, bool);
};
class CCam {
public:
    void DoCamBump(float, float);
};
class CCarAI {
public:
    static void TellCarToFollowOtherCar(CVehicle*, CVehicle*,
                                        float);
};
class CCarCtrl {
public:
    static bool ScriptGenerateOneEmergencyServicesCar(uint32,
                                                      CVector);
    static void SetCoordsOfScriptCar(CVehicle*, float, float,
                                     float, uint8, uint8);
};
class CCheckpoints {
public:
    static void UpdatePos(uint32, CVector&);
};
class CClock {
public:
    static void OffsetClockByADay(uint32);
};
class CDarkel {
public:
    static int32 FindTotalPedsKilledByPlayer(int32);
};
class CEntity {
public:
    CVector FindTriggerPointCoors(int32);
    void SetupBigBuilding();
};
class CEntryExitManager {
public:
    static void SetEnabledByName(const char*, bool);
    static int32 FindNearestEntryExit(const CVector2D&, float,
                                      int32);
};
class FxSystem_c {
public:
    void AttachToBone(CEntity*, int32);
};
class CGameLogic {
public:
    static bool IsCoopGameGoingOn();
};
class CGangWars {
public:
    static bool GangWarGoingOn();
    static void SetGangWarsActive(bool);
};
class InteriorManager_c {
public:
    void ActivatePeds(uint8);
    bool IsGroupActive(int32);
};
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char*);
};
class CMatrix {
public:
    void SetRotate(float, float, float);
};
CVector Multiply3x3(const CMatrix&, const CVector&);
CVector CrossProduct(const CVector&, const CVector&);
void CorrectAspect(float&, float&, float&, float&);
class CModelInfo {
public:
    static bool IsBoatModel(int32);
    static bool IsPlaneModel(int32);
    static bool IsHeliModel(int32);
};
class COnscreenTimer {
public:
    void SetClockBeepCountdownSecs(uint32, uint32);
};
class CPad {
public:
    static CPad* GetPad(int32);
};
class CPathFind {
public:
    CVector FindParkingNodeInArea(float, float, float, float,
                                  float, float);
};
class CPed {
public:
    bool IsPlayer() const;
    void GetBonePosition(RwV3d&, uint32, bool);
};
class CPedClothesDesc {
public:
    void SetTextureAndModel(const char*, const char*, int32);
};
class CPedGroupMembership {
public:
    CPed* GetLeader() const;
    int32 CountMembersExcludingLeader() const;
};
class CPedIntelligence {
public:
    class CTaskSimpleSwim* GetTaskSwim() const;
};
class CPedType {
public:
    static uint32 GetPedFlag(int32);
    static uint32 GetPedTypeAcquaintances(int32, int32);
};
class CPhysical {
public:
    void ApplyForce(CVector, CVector, bool);
    void AddToMovingList();
    bool GetHasCollidedWith(CEntity*);
};
class CRGBA {
public:
    CRGBA(uint8, uint8, uint8, uint8);
};
class CRadar {
public:
    static void SetBlipFriendly(int32, uint8);
    static int32 GetActualBlipArrayIndex(int32);
    static int32 SetEntityBlip(eBlipType, int32, uint32,
                               eBlipDisplay, char*);
    static void ChangeBlipScale(int32, int32);
};
class CShadows {
public:
    static void RemoveOilInArea(float, float, float, float);
};
class CShopping {
public:
    static void RemoveLoadedShop();
    static void SetPlayerHasBought(uint32);
};
class CStreaming {
public:
    static bool IsObjectInCdImage(int32);
};
class CStuntJumpManager {
public:
    static void AddOne(const CBoundBox&, const CBoundBox&,
                       const CVector&, int32);
};
class CText {
public:
    char* Get(const char*);
};
class CTheZones {
public:
    static int32 GetLevelFromPosition(const CVector*);
    static void* FindSmallestZoneForPosition(const CVector*,
                                             uint8);
    static int32 FindZoneByLabelAndReturnIndex(char*, eZoneType);
};
class CTimeCycle {
public:
    static void StopExtraColour(bool);
};
class CVehicle {
public:
    int32 GetVehicleAppearance() const;
    void GetSpecialColModel();
    void AddVehicleUpgrade(int32);
    void RemoveVehicleUpgrade(int32);
};
class CVehicleRecording {
public:
    static void RemoveRecordingFile(int32);
    static void StartPlaybackRecordedCar(CVehicle*, uint32, bool,
                                         bool);
};
class CWorld {
public:
    static float FindGroundZForCoord(float, float);
    static float FindGroundZFor3DCoord(float, float, float, bool*,
                                       CEntity**);
    static void Add(CEntity*);
    static void Remove(CEntity*);
    static void FindObjectsInRange(const CVector&, float, bool,
                                   int16*, int16, CEntity**, bool,
                                   bool, bool, bool, bool);
    static void FindObjectsOfTypeInRange(uint32, const CVector&,
                                         float, bool, int16*,
                                         int16, CEntity**, bool,
                                         bool, bool, bool, bool);
};
void MarkSurroundingEntitiesForCollisionWithTrain(CVector, float,
                                                  CEntity*, bool);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern uint8 ext_currentDay asm("_ZN6CClock10CurrentDayE");
extern uint8 ext_clockDays asm("_ZN6CClock17ms_nGameClockDaysE");
extern uint8 ext_clockMonths
    asm("_ZN6CClock19ms_nGameClockMonthsE");
extern char ext_streamedScripts[]
    asm("_ZN11CTheScripts15StreamedScriptsE"); // stride 0x28
extern char ext_scriptsForBrains[]
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
extern char ext_usedObjectArray[]
    asm("_ZN11CTheScripts15UsedObjectArrayE"); // stride 0x1C
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern char ext_scriptCheckpointArray[]
    asm("_ZN11CTheScripts21ScriptCheckpointArrayE"); // stride 0x10
extern char ext_scriptEffectSystemArray[]
    asm("_ZN11CTheScripts23ScriptEffectSystemArrayE");
extern uint16 ext_numIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char ext_introTextLines[]
    asm("_ZN11CTheScripts14IntroTextLinesE"); // stride 0x44
extern uint8 ext_bDisplayHud asm("_ZN11CTheScripts11bDisplayHudE");
extern float ext_camHeading
    asm("_ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE");
extern float ext_camHeadingStep
    asm("_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE");
extern int32 ext_switchValue
    asm("_ZN11CTheScripts29ValueToCheckInSwitchStatementE");
extern int32 ext_switchDefaultAddress
    asm("_ZN11CTheScripts20SwitchDefaultAddressE");
extern uint8 ext_switchDefaultExists
    asm("_ZN11CTheScripts19SwitchDefaultExistsE");
extern uint16 ext_switchEntries
    asm("_ZN11CTheScripts28NumberOfEntriesInSwitchTableE");
extern uint16 ext_switchStillToRead
    asm("_ZN11CTheScripts35NumberOfEntriesStillToReadForSwitchE");
extern int32 ext_switchJumpTable[]
    asm("_ZN11CTheScripts15SwitchJumpTableE"); // pairs
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ext_pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // 0x1D8
extern CVector ext_snookerMax asm("_ZN6CWorld15SnookerTableMaxE");
extern CVector ext_snookerMin asm("_ZN6CWorld15SnookerTableMinE");
extern int32 ext_playerControlsCrane
    asm("_ZN6CRopes19PlayerControlsCraneE");
extern uint8 ext_waterFogScript
    asm("_ZN11CWaterLevel17m_bWaterFogScriptE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char ext_theCamera[] asm("TheCamera");
extern char ext_theText[] asm("TheText");
extern char ext_thePaths[] asm("ThePaths");
extern char ext_fireManager[] asm("gFireManager");
extern char ext_interiorMan[] asm("g_interiorMan");
extern char ext_onscnTimer[] asm("_ZN12CUserDisplay10OnscnTimerE");
extern uint16 ext_miHydraulics asm("MI_HYDRAULICS");
extern char ext_specialHydraulicData[]
    asm("_ZN8CVehicle23m_aSpecialHydraulicDataE"); // stride 0x28
extern float ext_goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE");
extern float ext_goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE");
extern float ext_patrolTargetRadius
    asm("_ZN29CTaskComplexFollowPatrolRoute16ms_fTargetRadiusE");
extern float ext_patrolSlowDownDistance
    asm("_ZN29CTaskComplexFollowPatrolRoute20ms_fSlowDownDistanceE");
extern char ext_patrolRoute[]
    asm("_ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE");
extern char ext_pointRoute[]
    asm("_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE");
extern int32 ext_activeSequence
    asm("_ZN14CTaskSequences18ms_iActiveSequenceE");
extern char ext_taskSequence[]
    asm("_ZN14CTaskSequences15ms_taskSequenceE"); // stride 0x70
extern char ext_navigationZoneArray[]
    asm("_ZN9CTheZones19NavigationZoneArrayE"); // stride 0x20
extern char ext_zoneInfoArray[]
    asm("_ZN9CTheZones13ZoneInfoArrayE"); // stride 17
extern int32 ext_currLevel asm("_ZN9CTheZones11m_CurrLevelE");
extern void* ext_entryExitPool
    asm("_ZN17CEntryExitManager17mp_poolEntryExitsE");
extern int32 ext_entryExitStackPosn
    asm("_ZN17CEntryExitManager21ms_entryExitStackPosnE");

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
extern PoolView* ext_vehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}
CVector VecP(int32 i) { return CVector(F(i), F(i + 1), F(i + 2)); }

template <typename T>
T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& Field(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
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
// negative handle or generation mismatch -> nullptr (no
// bounds check on the index — quirk kept).
template <typename T>
T* PoolGet(PoolView* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(pool->objects + index * stride);
}
// Unchecked pool lookup as inlined in the original.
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

// Handle recomputed from a pool element pointer, as inlined:
// index by division by the stride, generation byte from flags.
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

// Streamed-script index for a script id (2003/2179, inlined
// CStreamedScripts lookup, script11.cpp:640-642): scan of
// the 82 entries (stride 0x28, id uint16 +0x0A), -1 if absent.
int16 StreamedScriptIndex(int32 id) {
    for (int32 i = 0; i <= 0x51; i++) {
        if (Field<uint16>(ext_streamedScripts,
                          static_cast<std::size_t>(i) * 0x28 +
                              0x0A) ==
            static_cast<uint16>(id))
            return static_cast<int16>(i);
    }
    return -1;
}

// Lazily-created CDecisionMakerTypes singleton (2021/2022).
CDecisionMakerTypes* DecisionMakerTypes() {
    if (!CDecisionMakerTypes::m_pPedDecisionTypes) {
        void* memory = operator new(0xF1C0);
        ConstructDecisionMakerTypes(memory);
        CDecisionMakerTypes::m_pPedDecisionTypes =
            static_cast<CDecisionMakerTypes*>(memory);
    }
    return CDecisionMakerTypes::m_pPedDecisionTypes;
}

// Task allocation with the original's explicit size
// (CTask::operator new(size) + placement ctor, TERAMATI at
// every task case); the minimal task classes here have no
// members, so plain new would under-allocate.
template <typename T, typename... Args>
T* MakeTask(std::size_t size, Args... args) {
    return new (CTask::operator new(size)) T(args...);
}

// Degrees to radians as inlined: x * pi / 180 with the
// .rodata constants 3.1415927f (0x70C190) and 180.0f
// (0x70C0DC), in that order.
float DegToRad(float deg) { return deg * 3.1415927f / 180.0f; }

} // namespace

// 0x3FFDFC, script11.cpp:872, switch at :950. Opcodes
// 2000..2099; out of range and 2008/2009/2050/2091..2095
// return 0xFF, unimplemented in-range opcodes return 0
// (TERAMATI jump table at 0x7418C0).
int8 CRunningScript::ProcessCommands2000To2099(int32 commandId) {
    switch (commandId) {
    case 2000: { // :957 current day
        P(0) = ext_currentDay;
        StoreParameters(1);
        break;
    }
    case 2003: { // :992 streamed script brain, type 3
        CollectParameters(1);
        P(0) = StreamedScriptIndex(P(0));
        char label[8];
        ReadTextLabelFromScript(label, 8);
        reinterpret_cast<CScriptsForBrains*>(ext_scriptsForBrains)
            ->AddNewStreamedScriptBrainForCodeUse(
                static_cast<int16>(P(0)), label, 3);
        break;
    }
    case 2005: { // :1031 apply force to vehicle (unchecked)
        CollectParameters(7);
        CVehicle* vehicle = VehicleAt(P(0));
        // Local vector from P(1..3) int bit patterns, kept in
        // registers s8/s9/s10 in the original.
        CVector local(F(1), F(2), F(3));
        CVector rotated = Multiply3x3(
            *Field<CMatrix*>(vehicle, 0x18),
            Field<CVector>(vehicle, 0xC8));
        CVector sum(rotated.x + F(4), rotated.y + F(5),
                    rotated.z + F(6));
        local.Normalise();
        CVector scaled = Multiply3x3(
            *Field<CMatrix*>(vehicle, 0x18),
            Field<CVector>(vehicle, 0xC8));
        float invMass = 1.0f / Field<float>(vehicle, 0xB0);
        CVector diff(sum.x - scaled.x, sum.y - scaled.y,
                     sum.z - scaled.z);
        CVector cross = CrossProduct(diff, local);
        float denom = invMass +
                      (cross.x * cross.x + cross.y * cross.y +
                       cross.z * cross.z) /
                          Field<float>(vehicle, 0xB4);
        float scale = 1.0f / denom;
        // Force uses the pre-normalise parameter bits.
        CVector force(F(1) * scale, F(2) * scale, F(3) * scale);
        reinterpret_cast<CPhysical*>(vehicle)->ApplyForce(
            force, local, true);
        break;
    }
    case 2006: { // :1065 int variable equality
        int32* a = GetPointerToScriptVariable(1);
        int32* b = GetPointerToScriptVariable(2);
        UpdateCompareFlag(*b == *a ? 1 : 0);
        break;
    }
    case 2007: { // :1076 float variable equality
        int32* a = GetPointerToScriptVariable(1);
        int32* b = GetPointerToScriptVariable(2);
        float fa, fb;
        std::memcpy(&fa, a, 4);
        std::memcpy(&fb, b, 4);
        UpdateCompareFlag(fb == fa ? 1 : 0);
        break;
    }
    case 2010: { // :1101 add to vehicle velocity (unchecked)
        CollectParameters(4);
        CVehicle* vehicle = VehicleAt(P(0));
        CVector& velocity = Field<CVector>(vehicle, 0x74);
        CVector old = velocity;
        // 50.0f at 0x73ABB0.
        CVector local(F(1) / 50.0f, F(2) / 50.0f, F(3) / 50.0f);
        CVector rotated = Multiply3x3(
            *Field<CMatrix*>(vehicle, 0x18), local);
        CVector sum(old.x + rotated.x, old.y + rotated.y,
                    old.z + rotated.z);
        if (Field<uint8>(vehicle, 0x28) & 4) {
            VCall<void (*)(void*, int32)>(vehicle, 0x28, 0);
            reinterpret_cast<CPhysical*>(vehicle)
                ->AddToMovingList();
        }
        velocity = sum;
        break;
    }
    case 2011: { // :1147 set vehicle velocity (checked; a
                 // failed lookup is dereferenced — quirk)
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        CVector local(F(1) * ext_timeStep, F(2) * ext_timeStep,
                      F(3) * ext_timeStep);
        CVector rotated = Multiply3x3(
            *Field<CMatrix*>(vehicle, 0x18), local);
        if (Field<uint8>(vehicle, 0x28) & 4) {
            VCall<void (*)(void*, int32)>(vehicle, 0x28, 0);
            reinterpret_cast<CPhysical*>(vehicle)
                ->AddToMovingList();
        }
        Field<CVector>(vehicle, 0x74) =
            CVector(rotated.x / 50.0f, rotated.y / 50.0f,
                    rotated.z / 50.0f);
        break;
    }
    case 2013: // :1212 ped byte +0x8DD (unchecked)
        CollectParameters(2);
        Field<uint8>(PedAt(P(0)), 0x8DD) =
            static_cast<uint8>(P(1));
        break;
    case 2014: // :1230 object in CD image
        CollectParameters(1);
        UpdateCompareFlag(
            CStreaming::IsObjectInCdImage(UsedObjectModel(P(0))) &
            1);
        break;
    case 2015: // :1256 remove oil in area (min/max ordered)
        CollectParameters(4);
        CShadows::RemoveOilInArea(
            std::fmin(F(0), F(2)), std::fmax(F(0), F(2)),
            std::fmin(F(1), F(3)), std::fmax(F(1), F(3)));
        break;
    case 2016: // :1298 set blip friendly
        CollectParameters(2);
        CRadar::SetBlipFriendly(P(0), static_cast<uint8>(P(1)));
        break;
    case 2017: { // :1311 swim to point
        CollectParameters(4);
        CVector target = VecP(1);
        CPed* ped = P(0) == -1 ? nullptr : GetPed(P(0));
        if (ped && reinterpret_cast<CPedIntelligence*>(
                       Field<void*>(ped, 0x538))
                       ->GetTaskSwim()) {
            void* swim = reinterpret_cast<CPedIntelligence*>(
                             Field<void*>(ped, 0x538))
                             ->GetTaskSwim();
            Field<CVector>(swim, 0x1C) = target;
            break;
        }
        CTask* task = MakeTask<CTaskSimpleSwim>(0x80, &target,
                                                nullptr);
        GivePedScriptedTask(P(0), task, 0x7E1);
        break;
    }
    case 2020: { // :1369 model bounding box to parameters
        CollectParameters(1);
        int32 model = UsedObjectModel(P(0));
        void* colModel =
            Field<void*>(ext_modelInfoPtrs[model], 0x30);
        std::memcpy(ScriptParams, colModel, 24);
        StoreParameters(6);
        break;
    }
    case 2021: // :1402 copy decision maker (slot 0)
    case 2022: { // :1437 copy decision maker (slot 1)
        CollectParameters(1);
        int32 index = P(0) == -1
                          ? -1
                          : CTheScripts::GetActualScriptThingIndex(
                                P(0), 7);
        int32 next = CollectNextParameterWithoutIncreasingPC();
        int32 index2 =
            CTheScripts::GetActualScriptThingIndex(next, 7);
        DecisionMakerTypes()->CopyDecisionMaker(
            index, commandId == 2022 ? 1 : 0, IsThisAMissionScript);
        P(0) = CTheScripts::GetNewUniqueScriptThingIndex(index2,
                                                          7);
        StoreParameters(1);
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->AddEntityToList(P(0), 9);
        break;
    }
    case 2023: { // :1473 drive point route
        CollectParameters(6);
        CVehicle* vehicle = GetVehicle(P(1));
        if (!vehicle)
            break;
        int32 mode = P(4);
        if (mode == 0)
            mode = -1;
        else if (mode == 1)
            mode = 0x19F;
        CTask* task = MakeTask<CTaskComplexDrivePointRoute>(
            0x40, vehicle,
            *reinterpret_cast<const CPointRoute*>(ext_pointRoute),
            F(2), P(3), mode, -1.0f, P(5));
        GivePedScriptedTask(P(0), task, 0x7E7);
        break;
    }
    case 2024: // :1516 ped type acquaintance check
        CollectParameters(3);
        UpdateCompareFlag(
            (CPedType::GetPedFlag(P(2)) &
             CPedType::GetPedTypeAcquaintances(P(0), P(1))) != 0
                ? 1
                : 0);
        break;
    case 2030: { // :1624 vehicle flag bit 40 (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(VehicleAt(P(0)), 0x568);
        if (P(1) != 0)
            flags |= 0x10000000000ull;
        else
            flags &= ~0x10000000000ull;
        break;
    }
    case 2031: // :1646 level from position
        CollectParameters(3);
        {
            CVector pos = VecP(0);
            P(0) = CTheZones::GetLevelFromPosition(&pos);
        }
        StoreParameters(1);
        break;
    case 2032: { // :1669 object of model near point
        CollectParameters(5);
        float x = F(0), y = F(1), z = F(2);
        // -100.0f at 0x73AB6C: at/below it, snap to ground.
        if (z <= -100.0f)
            z = CWorld::FindGroundZForCoord(x, y);
        float radius = F(3);
        int32 model = UsedObjectModel(P(4));
        bool found = false;
        PoolView* pool = ext_objectPool;
        for (int32 i = pool->size - 1; i >= 0; i--) {
            if (static_cast<int8>(pool->flags[i]) < 0)
                continue;
            void* object = pool->objects +
                           static_cast<std::size_t>(i) * 0x220;
            if (!object)
                continue;
            if (!(Field<uint8>(object, 0x1A5) & 4))
                continue;
            if (Field<int16>(object, 0x32) != model)
                continue;
            const CVector& pos = PosRef(object);
            float dx = x - pos.x, dy = y - pos.y, dz = z - pos.z;
            float dist = std::sqrt(std::fmaf(dx, dx, dy * dy) +
                                   dz * dz);
            if (dist <= radius) {
                found = true;
                break;
            }
        }
        UpdateCompareFlag(found ? 1 : 0);
        break;
    }
    case 2033: // :1728 player boat flag +0x140
    case 2034: { // :1758 player boat flag +0x148
        CollectParameters(1);
        char* player = ext_players +
                       static_cast<std::size_t>(P(0)) * 0x1D8;
        void* ped = Field<void*>(player, 0);
        bool result = false;
        if (Field<uint8>(ped, 0x585) & 1) {
            CVehicle* vehicle = Field<CVehicle*>(ped, 0x708);
            if (vehicle->GetVehicleAppearance() == 2)
                result = Field<int32>(
                             player,
                             commandId == 2033 ? 0x140 : 0x148) !=
                         0;
        }
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 2035: { // :1789 update checkpoint position
        CollectParameters(4);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 3);
        if (index < 0)
            break;
        void* checkpoint = Field<void*>(
            ext_scriptCheckpointArray,
            static_cast<std::size_t>(index) * 0x10 + 0x08);
        if (!checkpoint)
            break;
        CVector pos = VecP(1);
        CCheckpoints::UpdatePos(Field<uint32>(checkpoint, 0x04),
                                pos);
        break;
    }
    case 2037: { // :1831 hydraulic data (checked; a failed
                 // lookup is dereferenced — quirk)
        CollectParameters(5);
        CVehicle* vehicle = GetVehicle(P(0));
        int8 index = Field<int8>(vehicle, 0x5EF);
        if (index < 0) {
            vehicle->GetSpecialColModel();
            index = Field<int8>(vehicle, 0x5EF);
            if (index < 0)
                break;
        }
        char* data = ext_specialHydraulicData +
                     static_cast<std::size_t>(index) * 0x28;
        Field<int32>(data, 0x18) = P(1);
        Field<int32>(data, 0x1C) = P(2);
        Field<int32>(data, 0x20) = P(3);
        Field<int32>(data, 0x24) = P(4);
        break;
    }
    case 2038: { // :1865 group leader/member count
        CollectParameters(1);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        if (static_cast<uint32>(index) > 7) {
            P(0) = 0;
            P(1) = 0;
        } else {
            void* membership = ext_pedGroups +
                               static_cast<std::size_t>(index) *
                                   0x4A0 +
                               0x10;
            P(0) = reinterpret_cast<CPedGroupMembership*>(
                       membership)
                           ->GetLeader() != nullptr
                       ? 1
                       : 0;
            P(1) = reinterpret_cast<CPedGroupMembership*>(
                       membership)
                       ->CountMembersExcludingLeader();
        }
        StoreParameters(2);
        break;
    }
    case 2039: { // :1891 object bytes +0x1A8/+0x1A9 swap
                 // (checked; null dereferenced — quirk)
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        if (P(1) != 0) {
            uint8 value = Field<uint8>(object, 0x1A9);
            if (value) {
                Field<uint8>(object, 0x1A8) = value;
                Field<uint8>(object, 0x1A9) = 0;
            }
        } else {
            uint8 value = Field<uint8>(object, 0x1A8);
            if (value) {
                Field<uint8>(object, 0x1A9) = value;
                Field<uint8>(object, 0x1A8) = 0;
            }
        }
        break;
    }
    case 2040: { // :1922 tell car to follow other car
        CollectParameters(3);
        CCarAI::TellCarToFollowOtherCar(GetVehicle(P(0)),
                                        GetVehicle(P(1)), F(2));
        break;
    }
    case 2041: // crane control mode 4 (no parameters)
        ext_playerControlsCrane = 4;
        break;
    case 2042: // crane control mode 3, water fog off
        ext_playerControlsCrane = 3;
        ext_waterFogScript = 0;
        break;
    case 2043: { // :1963 entry/exit enabled by name
        char label[8];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        CEntryExitManager::SetEnabledByName(label, P(0) != 0);
        break;
    }
    case 2044: { // :1985 intro text line
        if (ext_numIntroTextLines > 0x5F)
            break;
        CollectParameters(2);
        char label[8];
        ReadTextLabelFromScript(label, 8);
        // Result discarded in the original (quirk kept).
        (void)reinterpret_cast<CText*>(ext_theText)->Get(label);
        float x = F(0), y = F(1), sizeX = 1.0f, sizeY = 1.0f;
        CorrectAspect(x, y, sizeX, sizeY);
        char* entry = ext_introTextLines +
                      static_cast<std::size_t>(
                          ext_numIntroTextLines) *
                          0x44;
        // 640.0f / 448.0f at 0x739140 / 0x739148.
        Field<float>(entry, 0x2C) =
            x / (static_cast<float>(RsGlobal.maximumWidth) /
                 640.0f);
        Field<float>(entry, 0x30) =
            y / (static_cast<float>(RsGlobal.maximumHeight) /
                 448.0f);
        CollectParameters(2);
        int32 intPart = static_cast<int32>(F(0));
        float frac = F(0) - static_cast<float>(intPart);
        int32 scaled = static_cast<int32>(
            std::pow(10.0f, static_cast<float>(P(1))) * frac);
        entry = ext_introTextLines +
                static_cast<std::size_t>(ext_numIntroTextLines) *
                    0x44;
        std::strncpy(entry + 0x34, label, 8);
        Field<int32>(entry, 0x3C) = intPart;
        Field<int32>(entry, 0x40) = scaled;
        ext_numIntroTextLines =
            static_cast<uint16>(ext_numIntroTextLines + 1);
        break;
    }
    case 2045: // :2034 group index valid
        CollectParameters(1);
        UpdateCompareFlag(
            static_cast<uint32>(
                CTheScripts::GetActualScriptThingIndex(P(0), 8)) <
                    8
                ? 1
                : 0);
        break;
    case 2046: { // :2057 ped bytes +0x8FD/+0x8FE (checked;
                 // null dereferenced — quirk)
        CollectParameters(3);
        CPed* ped = GetPed(P(0));
        if (P(1) != Field<uint8>(ped, 0x8FD)) {
            Field<uint8>(ped, 0x8FD) = static_cast<uint8>(P(1));
            Field<uint8>(ped, 0x8FE) = 0;
        }
        uint8& flags = Field<uint8>(ped, 0x8FE);
        switch (P(2)) {
        case 1: flags = 0; break;
        case 2: flags |= 1; break;
        case 3: flags |= 2; break;
        case 4: flags |= 4; break;
        case 5: flags |= 8; break;
        case 6: flags |= 0xF; break;
        default: break;
        }
        break;
    }
    case 2047: { // :2102 hydraulics upgrade (checked; null
                 // dereferenced — quirk)
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        if (P(1) == 0)
            vehicle->RemoveVehicleUpgrade(ext_miHydraulics);
        else
            vehicle->AddVehicleUpgrade(ext_miHydraulics);
        break;
    }
    case 2048: // :2131 co-op game going on
        UpdateCompareFlag(CGameLogic::IsCoopGameGoingOn() & 1);
        break;
    case 2049: { // :2143 active camera int +0x204
        uint8 index = Field<uint8>(ext_theCamera, 0x5F);
        P(0) = Field<int32>(ext_theCamera,
                            static_cast<std::size_t>(index) *
                                    0x228 +
                                0x204);
        StoreParameters(1);
        break;
    }
    case 2051: { // :2173 vehicle type/flag check (checked;
                 // null dereferenced — quirk)
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        bool result = false;
        if (Field<int32>(vehicle, 0x738) == 0)
            result = (Field<uint32>(vehicle, 0x4B8) >> 17) & 1;
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 2052: { // :2201 go-to + slide-to-coord sequence
        CollectParameters(6);
        int32 handle = P(0);
        CVector target = VecP(1);
        // Angle F(4) degrees; speed F(5), floored at 0.1f
        // (0x713514) when negative.
        float angle = DegToRad(F(4));
        float speed = F(5) < 0.0f ? 0.1f : F(5);
        char label1[24], label2[16];
        ReadTextLabelFromScript(label1, 0x18);
        ReadTextLabelFromScript(label2, 0x10);
        CollectParameters(6);
        float startZ = F(0);
        int32 flags = 0x10;
        if (P(1) != 0 && P(5) != 0)
            flags = 0x12;
        if (P(2) == 0)
            flags |= 0x40;
        if (P(3) == 0)
            flags |= 0x80;
        if (P(4) == 0)
            flags |= 8;
        bool activeNonNegative = ext_activeSequence >= 0;
        CTaskComplexSequence* sequence =
            MakeTask<CTaskComplexSequence>(0x70);
        sequence->AddTask(
            MakeTask<CTaskComplexGoToPointAndStandStill>(
                0x38, 4, target, ext_goToTargetRadius,
                ext_goToSlowDownDistance, false, false));
        int32 last = P(5) < 1 ? -1 : P(5);
        sequence->AddTask(MakeTask<CTaskSimpleSlideToCoord>(
            0x90, target, angle, speed, label1, label2, flags,
            startZ, activeNonNegative, last));
        GivePedScriptedTask(handle, sequence, 0x804);
        break;
    }
    case 2054: // :2295 total peds killed by player
        CollectParameters(1);
        P(0) = CDarkel::FindTotalPedsKilledByPlayer(P(0));
        StoreParameters(1);
        break;
    case 2058: { // :2346 object trigger point (checked; null
                 // dereferenced — quirk)
        CollectParameters(2);
        CVector pos = reinterpret_cast<CEntity*>(GetObject(P(0)))
                          ->FindTriggerPointCoors(P(1));
        P(0) = 0;
        std::memcpy(ScriptParams, &pos, 12);
        StoreParameters(3);
        break;
    }
    case 2059: { // :2368 read and discard a text label
        char label[16];
        ReadTextLabelFromScript(label, 0x10);
        break;
    }
    case 2062: // :2428 ped intelligence byte +0x17D
               // (unchecked)
        CollectParameters(1);
        P(0) = Field<uint8>(Field<void*>(PedAt(P(0)), 0x538),
                            0x17D);
        StoreParameters(1);
        break;
    case 2064: { // :2474 find parking node in area
        CollectParameters(6);
        CVector pos =
            reinterpret_cast<CPathFind*>(ext_thePaths)
                ->FindParkingNodeInArea(
                    std::fmin(F(0), F(3)), std::fmax(F(0), F(3)),
                    std::fmin(F(1), F(4)), std::fmax(F(1), F(4)),
                    std::fmin(F(2), F(5)), std::fmax(F(2), F(5)));
        std::memcpy(ScriptParams, &pos, 12);
        StoreParameters(3);
        break;
    }
    case 2065: { // :2521 ped's vehicle handle or -1
                 // (unchecked ped)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        void* vehicle = nullptr;
        if (Field<uint8>(ped, 0x585) & 1) {
            vehicle = Field<void*>(ped, 0x708);
        } else {
            void* intel = Field<void*>(ped, 0x538);
            CTask* task = reinterpret_cast<CTaskManager*>(
                              static_cast<uint8*>(intel) + 8)
                              ->FindActiveTaskByType(0x2BD);
            if (!task)
                task = reinterpret_cast<CTaskManager*>(
                           static_cast<uint8*>(intel) + 8)
                           ->FindActiveTaskByType(0x2BC);
            if (task)
                vehicle = Field<void*>(task, 0x18);
        }
        P(0) = vehicle ? PoolHandle(ext_vehiclePool, vehicle,
                                    0xC68)
                       : -1;
        StoreParameters(1);
        break;
    }
    case 2066: // :2574 play anim script command
        PlayAnimScriptCommand(0x812);
        break;
    case 2068: { // :2591 add stunt jump
        CollectParameters(16);
        CBoundBox box1, box2;
        box1.min = CVector(F(0) - F(3), F(1) - F(4),
                           F(2) - F(5));
        box1.max = CVector(F(0) + F(3), F(1) + F(4),
                           F(2) + F(5));
        box2.min = CVector(F(6) - F(9), F(7) - F(10),
                           F(8) - F(11));
        box2.max = CVector(F(6) + F(9), F(7) + F(10),
                           F(8) + F(11));
        CVector pos = VecP(12);
        CStuntJumpManager::AddOne(box1, box2, pos, P(15));
        break;
    }
    case 2069: { // :2659 object velocity towards point
                 // (checked; null dereferenced — quirk)
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        CVector target(F(1), F(2), F(3));
        if (target.z <= -100.0f)
            target.z = CWorld::FindGroundZForCoord(target.x,
                                                   target.y);
        const CVector& pos = PosRef(object);
        float invStep = 1.0f / ext_timeStep;
        CVector velocity((target.x - pos.x) * invStep,
                         (target.y - pos.y) * invStep,
                         (target.z - pos.z) * invStep);
        Field<CVector>(object, 0x68) = velocity;
        // Each component clamped to [-1, 1] in place.
        float* comps = &Field<float>(object, 0x68);
        for (int32 i = 0; i < 3; i++) {
            if (comps[i] < -1.0f)
                comps[i] = -1.0f;
            else if (comps[i] > 1.0f)
                comps[i] = 1.0f;
        }
        MarkSurroundingEntitiesForCollisionWithTrain(
            target, 25.0f, reinterpret_cast<CEntity*>(object),
            false);
        VCall<void (*)(void*, float, float, float, int32)>(
            object, 0x78, target.x, target.y, target.z, 0);
        CTheScripts::ClearSpaceForMissionEntity(
            target, reinterpret_cast<CEntity*>(object));
        break;
    }
    case 2070: { // :2725 ped flag bit 22 (checked; null
                 // dereferenced — quirk)
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        uint64& flags = Field<uint64>(ped, 0x584);
        uint64 second = Field<uint64>(ped, 0x58C);
        if (P(1) == 0)
            flags &= ~0x400000ull;
        else
            flags |= 0x400000ull;
        Field<uint64>(ped, 0x58C) = second;
        break;
    }
    case 2071: { // :2748 follow patrol route task
        CollectParameters(3);
        CTask* task = MakeTask<CTaskComplexFollowPatrolRoute>(
            0x40, P(1),
            *reinterpret_cast<const CPatrolRoute*>(
                ext_patrolRoute),
            P(2), ext_patrolTargetRadius,
            ext_patrolSlowDownDistance);
        GivePedScriptedTask(P(0), task, 0x817);
        break;
    }
    case 2072: { // :2766 ped simplest task type check
                 // (unchecked)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        uint64 flags = Field<uint64>(ped, 0x584);
        bool result;
        if (flags & 0x200) {
            result = true;
        } else if ((flags & 1) ||
                   !(flags & (0x1000000000ull |
                              0x8000000000000000ull))) {
            result = false;
        } else {
            void* intel = Field<void*>(ped, 0x538);
            CTask* task = reinterpret_cast<CTaskManager*>(
                              static_cast<uint8*>(intel) + 8)
                              ->GetSimplestActiveTask();
            if (!task) {
                result = false;
            } else {
                // Second GetSimplestActiveTask call, as in
                // the original.
                task = reinterpret_cast<CTaskManager*>(
                           static_cast<uint8*>(intel) + 8)
                           ->GetSimplestActiveTask();
                result =
                    VCall<int32 (*)(void*)>(task, 0x28) == 0xCF;
            }
        }
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 2073: { // :2793 ped height above ground (checked;
                 // null dereferenced — quirk)
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        CVector pos = PosRef(ped);
        float ground = CWorld::FindGroundZFor3DCoord(
            pos.x, pos.y, pos.z, nullptr, nullptr);
        float height = pos.z - ground;
        std::memcpy(&P(0), &height, 4);
        StoreParameters(1);
        break;
    }
    case 2074: // :2815 ped byte +0x8FC (unchecked)
        CollectParameters(2);
        Field<uint8>(PedAt(P(0)), 0x8FC) =
            static_cast<uint8>(P(1));
        break;
    case 2076: { // :2872 intro text colour (no bounds check)
        CollectParameters(5);
        alignas(4) char rgba[4];
        new (rgba) CRGBA(static_cast<uint8>(P(1)),
                         static_cast<uint8>(P(2)),
                         static_cast<uint8>(P(3)),
                         static_cast<uint8>(P(4)));
        char* entry = ext_introTextLines +
                      static_cast<std::size_t>(
                          ext_numIntroTextLines) *
                          0x44;
        std::memcpy(entry + 0x1D, rgba, 4);
        Field<uint8>(entry, 0x22) = static_cast<uint8>(P(0));
        break;
    }
    case 2077: { // :2890 vehicle flags bits 9/16/41
                 // (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(VehicleAt(P(0)), 0x568);
        if (P(1) == 0)
            flags &= ~0x20000000000ull;
        else
            flags = (flags & ~0x10200ull) | 0x20000000000ull;
        break;
    }
    case 2078: // :2914 boat model check
        CollectParameters(1);
        UpdateCompareFlag(CModelInfo::IsBoatModel(P(0)) & 1);
        break;
    case 2079: // :2934 plane model check
        CollectParameters(1);
        UpdateCompareFlag(CModelInfo::IsPlaneModel(P(0)) & 1);
        break;
    case 2080: // :2954 heli model check
        CollectParameters(1);
        UpdateCompareFlag(CModelInfo::IsHeliModel(P(0)) & 1);
        break;
    case 2082: // :3005 camera byte +0x4B / int +0xB8
        CollectParameters(1);
        if (P(0) == 0) {
            Field<uint8>(ext_theCamera, 0x4B) = 1;
            Field<int32>(ext_theCamera, 0xB8) = 2;
        } else {
            Field<uint8>(ext_theCamera, 0x4B) = 0;
        }
        break;
    case 2083: { // :3025 partner greet tasks (checked)
        CollectParameters(4);
        CPed* ped1 = GetPed(P(0));
        CPed* ped2 = GetPed(P(1));
        static char name[] = "COMMAND_TASK_GREET_PARTNER";
        CTask* task1 = MakeTask<CTaskComplexPartnerGreet>(
            0x90, name, ped2, 1, F(2), P(3),
            CVector(0.0f, 0.0f, 0.0f));
        GivePedScriptedTask(P(0), task1, 0x823);
        CTask* task2 = MakeTask<CTaskComplexPartnerGreet>(
            0x90, name, ped1, 0, F(2), P(3),
            CVector(0.0f, 0.0f, 0.0f));
        GivePedScriptedTask(P(1), task2, 0x823);
        break;
    }
    case 2085: { // :3080 vehicle type float (checked; null
                 // dereferenced — quirk)
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 type = Field<int32>(vehicle, 0x738);
        if (type == 4)
            Field<float>(vehicle, 0xC04) = 0.18f;
        else if (type == 3)
            Field<float>(vehicle, 0xA68) = 0.22f;
        break;
    }
    case 2086: // :3105 display HUD
        CollectParameters(1);
        ext_bDisplayHud = P(0) != 0 ? 1 : 0;
        break;
    case 2087: { // :3121 connect LOD objects (checked)
        CollectParameters(2);
        CObject* object1 = GetObject(P(0));
        CObject* object2 = GetObject(P(1));
        if (object1 && object2) {
            Field<CObject*>(object1, 0x50) = object2;
            Field<uint8>(object2, 0x58) =
                static_cast<uint8>(Field<uint8>(object2, 0x58) +
                                   1);
            CWorld::Remove(
                reinterpret_cast<CEntity*>(object2));
            reinterpret_cast<CEntity*>(object2)
                ->SetupBigBuilding();
            CWorld::Add(reinterpret_cast<CEntity*>(object2));
        }
        CTheScripts::AddToListOfConnectedLodObjects(object1,
                                                    object2);
        break;
    }
    case 2088: // :3143 fire manager int +0xD20
        CollectParameters(1);
        Field<int32>(ext_fireManager, 0xD20) = P(0);
        break;
    case 2089: { // :3155 simple die task
        CollectParameters(1);
        int32 handle = P(0);
        char label1[24], label2[16];
        ReadTextLabelFromScript(label1, 0x18);
        ReadTextLabelFromScript(label2, 0x10);
        CollectParameters(2);
        int32 anim = P(1) == 0 ? 0x10 : 0xD0;
        CTask* task = MakeTask<CTaskSimpleDie>(0x38, label1,
                                               label2, anim, F(0),
                                               1.0f);
        GivePedScriptedTask(handle, task, 0x829);
        break;
    }
    case 2090: // :3184 pad byte +0x12E
        CollectParameters(2);
        Field<uint8>(CPad::GetPad(P(0)), 0x12E) =
            P(1) == 0 ? 1 : 0;
        break;
    case 2096: // :3299 snooker table bounds
        CollectParameters(6);
        ext_snookerMax = VecP(3);
        ext_snookerMin = VecP(0);
        break;
    case 2097: // :3334 compare flag false
        UpdateCompareFlag(0);
        break;
    case 2099: { // :3352 object flag bit 12 (checked)
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        bool result = false;
        if (object && (Field<uint32>(object, 0x1A4) & 0x1000)) {
            Field<uint32>(object, 0x1A4) &= ~0x1000u;
            result = true;
        }
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 2008:
    case 2009:
    case 2050:
    case 2091:
    case 2092:
    case 2093:
    case 2094:
    case 2095:
        return static_cast<int8>(0xFF);
    default:
        if (static_cast<uint32>(commandId - 2000) > 99)
            return static_cast<int8>(0xFF);
        return 0;
    }
    return 0;
}

// 0x401DC4, script11.cpp:3384, switch at :3498. Opcodes
// 2100..2199; out of range and 2132/2149 return 0xFF,
// unimplemented in-range opcodes return 0 (TERAMATI jump
// table at 0x741A68).
int8 CRunningScript::ProcessCommands2100To2199(int32 commandId) {
    switch (commandId) {
    case 2100: { // :3503 camera bump
        CollectParameters(2);
        uint8 index = Field<uint8>(ext_theCamera, 0x5F);
        void* cam = ext_theCamera +
                    static_cast<std::size_t>(index) * 0x228 +
                    0x178;
        reinterpret_cast<CCam*>(cam)->DoCamBump(F(0), F(1));
        break;
    }
    case 2101: // :3518 game clock days/months (no collect)
        P(0) = ext_clockDays;
        P(1) = ext_clockMonths;
        StoreParameters(2);
        break;
    case 2102: { // :3528 set object anim association field
                 // (checked; null dereferenced — quirk)
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        char label[24];
        ReadTextLabelFromScript(label, 0x18);
        void* assoc = RpAnimBlendClumpGetAssociation(
            Field<RpClump*>(object, 0x20), label);
        CollectParameters(1);
        if (assoc)
            Field<int32>(assoc, 0x3C) = P(0);
        break;
    }
    case 2103: { // :3556 object anim association exists
                 // (checked; null dereferenced — quirk)
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        char label[24];
        ReadTextLabelFromScript(label, 0x18);
        RpClump* clump = Field<RpClump*>(object, 0x20);
        bool result = false;
        if (clump && Field<uint8>(clump, 0) == 2 &&
            RpAnimBlendClumpIsInitialized(clump))
            result =
                RpAnimBlendClumpGetAssociation(clump, label) !=
                nullptr;
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 2105: { // :3626 object anim time fraction (checked;
                 // null dereferenced — quirk)
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        char label[24];
        ReadTextLabelFromScript(label, 0x18);
        void* assoc = RpAnimBlendClumpGetAssociation(
            Field<RpClump*>(object, 0x20), label);
        float value = 0.0f;
        if (assoc)
            value = Field<float>(assoc, 0x38) /
                    Field<float>(Field<void*>(assoc, 0x28), 0x18);
        std::memcpy(&P(0), &value, 4);
        StoreParameters(1);
        break;
    }
    case 2106: { // :3659 set object anim time (checked; null
                 // dereferenced — quirk)
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        char label[24];
        ReadTextLabelFromScript(label, 0x18);
        void* assoc = RpAnimBlendClumpGetAssociation(
            Field<RpClump*>(object, 0x20), label);
        CollectParameters(1);
        if (assoc)
            reinterpret_cast<CAnimBlendAssociation*>(assoc)
                ->SetCurrentTime(
                    F(0) * Field<float>(
                               Field<void*>(assoc, 0x28), 0x18));
        break;
    }
    case 2108: // :3728 set ped velocity /50 (checked; null
               // dereferenced — quirk; pool deref via the
               // 0x403848 veneer)
        CollectParameters(4);
        Field<CVector>(GetPed(P(0)), 0x68) =
            CVector(F(1) / 50.0f, F(2) / 50.0f, F(3) / 50.0f);
        break;
    case 2109: { // :3754 ped velocity *50 (unchecked)
        CollectParameters(1);
        CVector velocity = Field<CVector>(PedAt(P(0)), 0x68);
        velocity.x *= 50.0f;
        velocity.y *= 50.0f;
        velocity.z *= 50.0f;
        std::memcpy(ScriptParams, &velocity, 12);
        StoreParameters(3);
        break;
    }
    case 2110: { // :3780 rotate ped (checked; null
                 // dereferenced — quirk)
        CollectParameters(4);
        CPed* ped = GetPed(P(0));
        CWorld::Remove(reinterpret_cast<CEntity*>(ped));
        float rx = DegToRad(F(1));
        float ry = DegToRad(F(2));
        float rz = DegToRad(F(3));
        CMatrix* matrix = Field<CMatrix*>(ped, 0x18);
        if (matrix) {
            CVector pos = Field<CVector>(matrix, 0x30);
            matrix->SetRotate(rx, ry, rz);
            CVector& newPos = Field<CVector>(matrix, 0x30);
            newPos.x += pos.x;
            newPos.y += pos.y;
            newPos.z += pos.z;
        } else {
            Field<float>(ped, 0x14) = rz;
        }
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        break;
    }
    case 2111: // :3807 vehicle matrix int +0x28 (unchecked;
               // matrix dereferenced — quirk)
        CollectParameters(1);
        P(0) = Field<int32>(Field<void*>(VehicleAt(P(0)), 0x18),
                            0x28);
        StoreParameters(1);
        break;
    case 2112: // :3825 vehicle byte +0x4B (unchecked)
        CollectParameters(2);
        Field<uint8>(VehicleAt(P(0)), 0x4B) =
            static_cast<uint8>(P(1));
        break;
    case 2113: // :3843 vehicle byte +0x6A3 (unchecked)
        CollectParameters(2);
        Field<uint8>(VehicleAt(P(0)), 0x6A3) =
            static_cast<uint8>(P(1));
        break;
    case 2114: // :3861 current level
        CollectParameters(1);
        P(0) = ext_currLevel;
        StoreParameters(1);
        break;
    case 2115: { // :3879 smallest zone name to variable
        CollectParameters(3);
        CVector pos = VecP(0);
        void* zone =
            CTheZones::FindSmallestZoneForPosition(&pos, 1);
        int32* var = GetPointerToScriptVariable(2);
        std::strncpy(reinterpret_cast<char*>(var),
                     static_cast<char*>(zone) + 8, 8);
        break;
    }
    case 2116: // variable byte (second) is zero
    case 2118:
        UpdateCompareFlag(
            Field<uint8>(GetPointerToScriptVariable(2), 0) == 0
                ? 1
                : 0);
        break;
    case 2117: // variable byte (first) is zero
    case 2119:
        UpdateCompareFlag(
            Field<uint8>(GetPointerToScriptVariable(1), 0) == 0
                ? 1
                : 0);
        break;
    case 2125: // :3994 activate interior peds
        CollectParameters(1);
        reinterpret_cast<InteriorManager_c*>(ext_interiorMan)
            ->ActivatePeds(P(0) != 0 ? 1 : 0);
        break;
    case 2126: { // :4012 vehicle flag bit 42 (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(VehicleAt(P(0)), 0x568);
        if (P(1) != 0)
            flags |= 0x40000000000ull;
        else
            flags &= ~0x40000000000ull;
        break;
    }
    case 2128: { // :4078 follow ped footsteps task
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexFollowPedFootsteps>(
            0x38, GetPed(P(1)));
        GivePedScriptedTask(P(0), task, 0x850);
        break;
    }
    case 2129: { // :4100 ped float fields / die event
                 // (checked; null dereferenced — quirk)
        CollectParameters(3);
        CPed* ped = GetPed(P(0));
        float amount = static_cast<float>(P(1));
        if (P(2) != 0) {
            float current = Field<float>(ped, 0x6B4);
            if (current < amount) {
                Field<float>(ped, 0x6B4) = 0.0f;
                amount = amount - current;
            } else {
                Field<float>(ped, 0x6B4) = current - amount;
                amount = 0.0f;
            }
        }
        float remaining = Field<float>(ped, 0x6AC) - amount;
        Field<float>(ped, 0x6AC) = remaining;
        if (remaining > 0.0f)
            break;
        Field<float>(ped, 0x6AC) = 0.0f;
        CTask* task = MakeTask<CTaskComplexDie>(
            0x38, static_cast<eWeaponType>(0),
            static_cast<AssocGroupId>(0),
            static_cast<AnimationId>(15), 4.0f, 0.0f, false,
            false, 0, false);
        alignas(16) char event[64];
        CEventScriptCommand* command =
            new (event) CEventScriptCommand(3, task, false);
        void* intel = Field<void*>(ped, 0x538);
        reinterpret_cast<CEventGroup*>(
            static_cast<uint8*>(intel) + 0xC8)
            ->Add(*reinterpret_cast<CEvent*>(command), false);
        command->~CEventScriptCommand();
        break;
    }
    case 2130: { // :4142 vehicle byte +0xA84 bit 4
                 // (unchecked)
        CollectParameters(2);
        uint8& byte = Field<uint8>(VehicleAt(P(0)), 0xA84);
        if (P(1) != 0)
            byte |= 0x10;
        else
            byte &= ~0x10;
        break;
    }
    case 2131: // :4167 vehicle byte +0x50F (unchecked)
        CollectParameters(2);
        Field<uint8>(VehicleAt(P(0)), 0x50F) =
            static_cast<uint8>(P(1));
        break;
    case 2133: { // :4241 sound level at point
        CollectParameters(4);
        CPed* ped = P(0) == -1 ? nullptr : GetPed(P(0));
        CVector pos = VecP(1);
        float level = GetEventGlobalGroup()->GetSoundLevel(
            reinterpret_cast<CEntity*>(ped), pos);
        std::memcpy(&P(0), &level, 4);
        StoreParameters(1);
        break;
    }
    case 2134: { // :4287 ped flag bit 24 (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x584);
        if (P(1) != 0)
            flags |= 0x1000000ull;
        else
            flags &= ~0x1000000ull;
        break;
    }
    case 2136: // :4322 camera heading/step globals
        CollectParameters(3);
        ext_camHeading = DegToRad(F(1));
        ext_camHeadingStep = DegToRad(F(2));
        break;
    case 2137: { // :4345 walk alongside ped task
        CollectParameters(2);
        CTask* task = MakeTask<CTaskComplexWalkAlongsidePed>(
            0x30, GetPed(P(1)), 10.0f);
        GivePedScriptedTask(P(0), task, 0x859);
        break;
    }
    case 2138: { // :4372 generate emergency services car
        CollectParameters(4);
        CVector pos = VecP(1);
        UpdateCompareFlag(
            CCarCtrl::ScriptGenerateOneEmergencyServicesCar(
                static_cast<uint32>(P(0)), pos) &
            1);
        break;
    }
    case 2139: { // :4398 stay in same place
        CollectParameters(2);
        if (P(0) == -1) {
            CTask* task =
                MakeTask<CTaskSimpleSetKindaStayInSamePlace>(
                    0x18, P(1) != 0);
            void* sequence =
                ext_taskSequence +
                static_cast<std::size_t>(ext_activeSequence) *
                    0x70;
            reinterpret_cast<CTaskComplexSequence*>(sequence)
                ->AddTask(task);
        } else {
            CPed* ped = GetPed(P(0));
            alignas(16) char buffer[64];
            CTaskSimpleSetKindaStayInSamePlace* task =
                new (buffer)
                    CTaskSimpleSetKindaStayInSamePlace(P(1) != 0);
            task->ProcessPed(ped);
            task->~CTaskSimpleSetKindaStayInSamePlace();
        }
        break;
    }
    case 2142: // :4515 start playback recorded car (checked;
               // null passed through)
        CollectParameters(2);
        CVehicleRecording::StartPlaybackRecordedCar(
            GetVehicle(P(0)), static_cast<uint32>(P(1)), false,
            true);
        break;
    case 2144: { // :4549 ped byte +0x4B (unchecked)
        CollectParameters(2);
        CPed* ped = PedAt(P(0));
        Field<uint8>(ped, 0x4B) = static_cast<uint8>(P(1));
        if (P(1) == 0) {
            Field<void*>(ped, 0x970) = nullptr;
            if (ped->IsPlayer()) {
                ext_entryExitStackPosn = 0;
                CTimeCycle::StopExtraColour(false);
            }
        }
        break;
    }
    case 2145: // :4576 camera heading step is zero
        CollectParameters(1);
        UpdateCompareFlag(ext_camHeadingStep == 0.0f ? 1 : 0);
        break;
    case 2148: { // :4656 nearest entry/exit flag bit 8
        CollectParameters(4);
        CVector2D pos{F(0), F(1)};
        int32 index = CEntryExitManager::FindNearestEntryExit(
            pos, F(2), -1);
        PoolView* pool =
            reinterpret_cast<PoolView*>(ext_entryExitPool);
        void* entry = nullptr;
        if (static_cast<int8>(pool->flags[index]) >= 0)
            entry = pool->objects +
                    static_cast<std::size_t>(index) * 0x40;
        uint16& flags = Field<uint16>(entry, 0x30);
        void* linked = Field<void*>(entry, 0x38);
        if (P(3) != 0) {
            flags |= 0x100;
            if (linked)
                Field<uint16>(linked, 0x30) |= 0x100;
        } else {
            flags &= ~0x100;
            if (linked)
                Field<uint16>(linked, 0x30) &= ~0x100;
        }
        break;
    }
    case 2150: { // :4721 nearest object of type-flag near
                 // point
        CollectParameters(4);
        CVector centre(F(0), F(1), F(2));
        float radius = F(3);
        int16 count = 0;
        CEntity* entities[16];
        CWorld::FindObjectsInRange(centre, radius, true, &count,
                                   16, entities, false, false,
                                   false, true, false);
        void* found = nullptr;
        float best = radius + radius;
        for (uint32 i = 0;
             i < static_cast<uint32>(static_cast<int32>(count));
             i++) {
            void* entity = entities[i];
            if ((Field<uint8>(entity, 0x5A) & 7) != 4)
                continue;
            if (!(Field<uint8>(entity, 0x1A5) & 0x20))
                continue;
            const CVector& pos = PosRef(entity);
            float dx = pos.x - centre.x, dy = pos.y - centre.y,
                  dz = pos.z - centre.z;
            float dist = std::sqrt(std::fmaf(dx, dx, dy * dy) +
                                   dz * dz);
            if (dist < best) {
                best = dist;
                found = entity;
            }
        }
        P(0) = found ? PoolHandle(ext_objectPool, found, 0x220)
                     : -1;
        StoreParameters(1);
        break;
    }
    case 2151: // :4871 interior group active
        CollectParameters(1);
        UpdateCompareFlag(
            reinterpret_cast<InteriorManager_c*>(ext_interiorMan)
                    ->IsGroupActive(P(0)) &
                0xFF
                ? 1
                : 0);
        break;
    case 2152: // read and discard a global variable index
    case 2153:
    case 2155:
    case 2156:
        (void)GetIndexOfGlobalVariable();
        break;
    case 2161: { // :5032 switch statement table + jump
        CollectParameters(4);
        ext_switchValue = P(0);
        ext_switchDefaultAddress = P(3);
        ext_switchStillToRead =
            static_cast<uint16>(P(1) << 1);
        ext_switchDefaultExists = P(2) != 0 ? 1 : 0;
        // Entries arrive 14 parameters (7 pairs) at a time;
        // the last chunk may be shorter. Entry count update
        // is the original's uint16 arithmetic: adding
        // ((chunk + 0x1FFFF) >> 1) + 1 truncated to 16 bits
        // equals ceil(chunk / 2) for the chunk sizes here.
        for (;;) {
            CollectParameters(14);
            uint16 still = ext_switchStillToRead;
            if (still > 14) {
                int32 entries = ext_switchEntries;
                for (int32 i = 0; i < 14; i += 2) {
                    ext_switchJumpTable[entries * 2] = P(i);
                    ext_switchJumpTable[entries * 2 + 1] =
                        P(i + 1);
                    entries =
                        static_cast<uint16>(entries + 1);
                }
                ext_switchEntries = static_cast<uint16>(
                    ext_switchEntries +
                    ((14 + 0x1FFFF) >> 1) + 1);
                ext_switchStillToRead =
                    static_cast<uint16>(still - 14);
                if (ext_switchStillToRead != 0)
                    break;
            } else {
                if (still != 0) {
                    int32 chunk = still > 2 ? still : 2;
                    int32 entries = ext_switchEntries;
                    for (int32 i = 0; i < still; i += 2) {
                        ext_switchJumpTable[entries * 2] = P(i);
                        ext_switchJumpTable[entries * 2 + 1] =
                            P(i + 1);
                        entries =
                            static_cast<uint16>(entries + 1);
                    }
                    ext_switchEntries = static_cast<uint16>(
                        ext_switchEntries +
                        ((chunk + 0x1FFFF) >> 1) + 1);
                }
                ext_switchStillToRead = 0;
            }
            // Binary search (inlined UseSwitchJumpTable,
            // script11.cpp:213-241) with the original's
            // uint8 truncation of the bounds — quirk kept.
            int32 value = ext_switchValue;
            uint32 entries = ext_switchEntries;
            uint32 lo = 0;
            uint32 hi = entries + 0xFF;
            uint32 mid = (entries + 0xFF) & 0xFF;
            const int32* target = nullptr;
            if (mid >= 2) {
                for (;;) {
                    mid >>= 1;
                    if (ext_switchJumpTable[mid * 2] == value) {
                        target = &ext_switchJumpTable[mid * 2 + 1];
                        break;
                    }
                    if (value > ext_switchJumpTable[mid * 2])
                        lo = mid;
                    else
                        hi = mid;
                    uint32 hiByte = hi & 0xFF;
                    uint32 loByte = lo & 0xFF;
                    if (hiByte - loByte <= 1)
                        break;
                    mid = hiByte + loByte;
                }
            }
            if (!target) {
                hi &= 0xFF;
                if (ext_switchJumpTable[hi * 2] == value) {
                    target = &ext_switchJumpTable[hi * 2 + 1];
                } else {
                    lo &= 0xFF;
                    target =
                        ext_switchJumpTable[lo * 2] == value
                            ? &ext_switchJumpTable[lo * 2 + 1]
                            : &ext_switchDefaultAddress;
                }
            }
            int32 address = *target;
            ext_switchStillToRead = 0;
            ext_switchValue = 0;
            ext_switchDefaultExists = 0;
            ext_switchDefaultAddress = 0;
            ext_switchEntries = 0;
            UpdatePC(address);
            break;
        }
        break;
    }
    case 2162: // :5107 remove vehicle recording file
        CollectParameters(1);
        CVehicleRecording::RemoveRecordingFile(P(0));
        break;
    case 2163: { // :5120 zone info bits 8..11
        char label[8];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        int32 index = static_cast<int16>(
            CTheZones::FindZoneByLabelAndReturnIndex(
                label, static_cast<eZoneType>(2)));
        if (index < 0)
            break;
        uint16 infoIndex = Field<uint16>(
            ext_navigationZoneArray +
                static_cast<std::size_t>(index) * 0x20,
            0x1C);
        char* info = ext_zoneInfoArray +
                     static_cast<std::size_t>(infoIndex) * 17;
        uint16 field;
        std::memcpy(&field, info + 0x0F, 2);
        field = static_cast<uint16>(
            (field & ~0xF00) | ((P(0) & 0xF) << 8));
        std::memcpy(info + 0x0F, &field, 2);
        break;
    }
    case 2164: { // :5156 object int +0x64 bit 22 (unchecked)
        CollectParameters(2);
        uint32& flags = Field<uint32>(ObjectAt(P(0)), 0x64);
        if (P(1) != 0)
            flags |= 0x400000;
        else
            flags &= ~0x400000u;
        break;
    }
    case 2165: { // :5179 create birds (int parameters
                 // converted with scvtf)
        CollectParameters(8);
        CVector from(static_cast<float>(P(0)),
                     static_cast<float>(P(1)),
                     static_cast<float>(P(2)));
        CVector to(static_cast<float>(P(3)),
                   static_cast<float>(P(4)),
                   static_cast<float>(P(5)));
        CBirds::CreateNumberOfBirds(from, to, P(6), P(7),
                                    false);
        break;
    }
    case 2166: // :5227 vehicle int +0x624 (unchecked)
        CollectParameters(2);
        Field<int32>(VehicleAt(P(0)), 0x624) = P(1);
        break;
    case 2168: // :5249 gang wars active
        CollectParameters(1);
        CGangWars::SetGangWarsActive(P(0) != 0);
        break;
    case 2169: // :5269 gang war going on
        UpdateCompareFlag(CGangWars::GangWarGoingOn() & 1);
        break;
    case 2170: { // :5281 player clothes texture/model
        CollectParameters(1);
        int32 playerIndex = P(0);
        char label1[16], label2[16];
        ReadTextLabelFromScript(label1, 0x10);
        ReadTextLabelFromScript(label2, 0x10);
        CollectParameters(1);
        char* player = ext_players +
                       static_cast<std::size_t>(playerIndex) *
                           0x1D8;
        reinterpret_cast<CPedClothesDesc*>(
            Field<void*>(player, 0x10))
            ->SetTextureAndModel(label1, label2, P(0));
        CShopping::SetPlayerHasBought(
            CKeyGen::GetUppercaseKey(label1));
        break;
    }
    case 2171: // :5308 remove loaded shop
        CShopping::RemoveLoadedShop();
        break;
    case 2172: { // :5315 group int +0x494
        CollectParameters(2);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        if (static_cast<uint32>(index) > 7)
            break;
        int32 value = P(1) == -1
                          ? -1
                          : CTheScripts::GetActualScriptThingIndex(
                                P(1), 4);
        Field<int32>(ext_pedGroups,
                     static_cast<std::size_t>(index) * 0x4A0 +
                         0x494) = value;
        break;
    }
    case 2173: { // :5344 ped flag bit 9 at +0x58C
                 // (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x58C);
        if (P(1) != 0)
            flags |= 0x200ull;
        else
            flags &= ~0x200ull;
        break;
    }
    case 2174: { // :5363 ped flag bit 14 at +0x58C
                 // (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x58C);
        if (P(1) != 0)
            flags |= 0x4000ull;
        else
            flags &= ~0x4000ull;
        break;
    }
    case 2175: // :5432 pad byte +0x12F
        CollectParameters(2);
        Field<uint8>(CPad::GetPad(P(0)), 0x12F) =
            P(1) == 0 ? 1 : 0;
        break;
    case 2177: { // :5477 attach effect system to ped bone
        CollectParameters(3);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 1);
        CPed* ped = GetPed(P(1));
        if (index < 0)
            break;
        void* fx = Field<void*>(
            ext_scriptEffectSystemArray,
            static_cast<std::size_t>(index) * 0x10 + 0x08);
        if (!fx)
            break;
        reinterpret_cast<FxSystem_c*>(fx)->AttachToBone(
            reinterpret_cast<CEntity*>(ped), P(2));
        break;
    }
    case 2179: { // :5504 streamed script brain, type 5
        CollectParameters(1);
        P(0) = StreamedScriptIndex(P(0));
        char label[8];
        ReadTextLabelFromScript(label, 8);
        reinterpret_cast<CScriptsForBrains*>(ext_scriptsForBrains)
            ->AddNewStreamedScriptBrainForCodeUse(
                static_cast<int16>(P(0)), label, 5);
        break;
    }
    case 2180: // :5535 ped uint16 +0x958 / float +0x95C
               // (unchecked)
        CollectParameters(3);
        Field<uint16>(PedAt(P(0)), 0x958) =
            static_cast<uint16>(P(1));
        Field<float>(PedAt(P(0)), 0x95C) = DegToRad(F(2));
        break;
    case 2183: { // :5555 set entity blip for script
        CollectParameters(1);
        int32 next = CollectNextParameterWithoutIncreasingPC();
        // Result discarded in the original (quirk kept).
        (void)CRadar::GetActualBlipArrayIndex(next);
        int32 blip = CRadar::SetEntityBlip(
            static_cast<eBlipType>(2), P(0), 1,
            static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::ChangeBlipScale(blip, 3);
        P(0) = blip;
        StoreParameters(1);
        break;
    }
    case 2184: { // :5588 ped/vehicle position (unchecked)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        RwV3d pos;
        void* vehicle = nullptr;
        if (Field<uint8>(ped, 0x585) & 1)
            vehicle = Field<void*>(ped, 0x708);
        if (vehicle) {
            CVector vehiclePos = PosRef(vehicle);
            pos = RwV3d{vehiclePos.x, vehiclePos.y,
                        vehiclePos.z};
        } else {
            ped->GetBonePosition(pos, 1, false);
        }
        std::memcpy(ScriptParams, &pos, 12);
        StoreParameters(3);
        break;
    }
    case 2185: // :5622 play anim script command
        PlayAnimScriptCommand(0x88A);
        break;
    case 2186: { // :5629 vehicle float +0xBC (unchecked)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        void* data = Field<void*>(vehicle, 0x4A8);
        if (!data)
            break;
        float value = Field<float>(data, 0x10);
        // 0.01f at 0x7109B4, 1000.0f at 0x7338EC.
        if (value > 0.01f)
            value = value * 0.5f / 1000.0f;
        Field<float>(vehicle, 0xBC) = F(1) * value;
        break;
    }
    case 2187: // :5657 set coords of script car (checked;
               // null passed through)
        CollectParameters(4);
        CCarCtrl::SetCoordsOfScriptCar(GetVehicle(P(0)), F(1),
                                       F(2), F(3), 0, 0);
        break;
    case 2188: { // :5682 nearest object of model flag bit 0
        CollectParameters(6);
        CVector centre(F(0), F(1), F(2));
        if (centre.z <= -100.0f)
            centre.z =
                CWorld::FindGroundZForCoord(centre.x, centre.y);
        float radius = F(3);
        int32 model = UsedObjectModel(P(4));
        int16 count = 0;
        CEntity* entities[16];
        CWorld::FindObjectsOfTypeInRange(
            static_cast<uint32>(model), centre, radius, true,
            &count, 16, entities, true, false, false, true,
            true);
        void* found = nullptr;
        float best = radius + radius;
        for (int32 i = 0; i < count; i++) {
            void* entity = entities[i];
            const CVector& pos = PosRef(entity);
            float dx = pos.x - centre.x, dy = pos.y - centre.y,
                  dz = pos.z - centre.z;
            float dist = std::sqrt(std::fmaf(dx, dx, dy * dy) +
                                   dz * dz);
            if (dist < best) {
                best = dist;
                found = entity;
            }
        }
        if (found) {
            uint64& flags = Field<uint64>(found, 0x28);
            if (P(5) != 0)
                flags |= 1;
            else
                flags &= ~1ull;
        }
        break;
    }
    case 2190: // :5748 offset clock by a day
        CClock::OffsetClockByADay(1);
        break;
    case 2192: { // :5758 onscreen timer clock beep
        uint16 index =
            static_cast<uint16>(GetIndexOfGlobalVariable());
        CollectParameters(1);
        reinterpret_cast<COnscreenTimer*>(ext_onscnTimer)
            ->SetClockBeepCountdownSecs(
                index, static_cast<uint32>(P(0)));
        break;
    }
    case 2195: { // :5862 vehicle virtual call +0x1F0
                 // (checked)
        CollectParameters(2);
        CVehicle* vehicle1 = GetVehicle(P(0));
        CVehicle* vehicle2 = GetVehicle(P(1));
        if (vehicle1 && vehicle2)
            VCall<void (*)(void*, void*, int32)>(vehicle1, 0x1F0,
                                                 vehicle2, 1);
        break;
    }
    case 2199: { // :5988 vehicle collided with object
                 // (checked)
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CObject* object = GetObject(P(1));
        bool result = false;
        if (vehicle && object)
            result = reinterpret_cast<CPhysical*>(vehicle)
                             ->GetHasCollidedWith(
                                 reinterpret_cast<CEntity*>(
                                     object)) &
                     1;
        UpdateCompareFlag(result ? 1 : 0);
        break;
    }
    case 2132:
    case 2149:
        return static_cast<int8>(0xFF);
    default:
        if (static_cast<uint32>(commandId - 2100) > 99)
            return static_cast<int8>(0xFF);
        return 0;
    }
    return 0;
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script11free_anchor = 1; }
