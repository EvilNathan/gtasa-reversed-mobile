// Script10Free — see Script10Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script10.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector),
// Skeleton.h (RsGlobal). TheScripts.h cannot be included next
// to RunningScript.h (its placeholder CRunningScript), so
// CTheScripts statics/functions used here are declared
// minimally below with their original mangled names — same
// practice as Scripts/RunningScript.cpp; coordinator dedupe.
// Other external classes are likewise minimal declarations
// with exact signatures (mangling TERAMATI from PLT
// relocations); entity fields are reached by raw offset, the
// canonical Ped/Vehicle/Object offsets, noted where the
// meaning is known and left as offsets where it is not
// (BELUM TERBUKTI). Data globals use asm-labelled aliases
// with the original mangled names (GOT relocations TERAMATI).
#include "Script10Free.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <new>

#include "Skeleton.h" // RsGlobal / RsGlobalType

class CEntity;
class CObject;
class CVehicle;
class CPed;
class CPlayerPed;
class C2dEffect;
class CAnimBlock;
class CAnimBlendHierarchy;
class CDecisionMakerTypes;
class CPedGroup;
class RpClump;
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
enum eWeaponType : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum tComponent : int32;
enum eZoneType : int32;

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
class CTaskComplexFleeAnyMeans : public CTask {
public:
    CTaskComplexFleeAnyMeans(CEntity*, bool, float, int32, int32,
                             int32, float, int32, float);
};
class CTaskComplexUseEffect : public CTask {
public:
    CTaskComplexUseEffect(C2dEffect*, CEntity*);
};
class CTaskComplexUseMobilePhone : public CTask {
public:
    CTaskComplexUseMobilePhone(int32);
    void Stop(CPed*);
};
class CTaskSimpleCarSetPedInAsDriver : public CTask {
public:
    CTaskSimpleCarSetPedInAsDriver(
        CVehicle*, class CTaskUtilityLineUpPedWithCar*);
};
class CTaskSimpleCarSetPedInAsPassenger : public CTask {
public:
    CTaskSimpleCarSetPedInAsPassenger(
        CVehicle*, int32, class CTaskUtilityLineUpPedWithCar*);
};
class CTaskSimpleGangDriveBy : public CTask {
public:
    CTaskSimpleGangDriveBy(CEntity*, const CVector*, float, int8,
                           int8, bool);
};
class CTaskSimpleGunControl : public CTask {
public:
    CTaskSimpleGunControl(CEntity*, const CVector*, const CVector*,
                          int8, int16, int32);
};
class CTaskSimpleHoldEntity : public CTask {
public:
    void DropEntity(CPed*, bool);
};
class CTaskManager {
public:
    CTask* FindTaskByType(int32, int32) const;
};

class CTheScripts {
public:
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type);
    static int32 GetUniqueScriptThingIndex(int32, uint8);
    static bool IsPlayerOnAMission();
    static bool IsEntityWithinAnySearchLight(CEntity*, int32*);
};
class CAnimManager {
public:
    static CAnimBlock* GetAnimationBlock(const char* name);
    static CAnimBlendHierarchy* GetAnimation(const char* name,
                                             const CAnimBlock* block);
    static void BlendAnimation(RpClump*, CAnimBlendHierarchy*, int32,
                               float);
};
bool RpAnimBlendClumpIsInitialized(RpClump*);
void RpAnimBlendClumpInit(RpClump*);
class CAutomobile {
public:
    void TellHeliToGoToCoors(float, float, float, float, float);
    float GetCarPitch();
};
class CCarEnterExit {
public:
    static int32 ComputeTargetDoorToEnterAsPassenger(
        const CVehicle&, int32);
};
class CClothes {
public:
    static void RebuildPlayer(CPlayerPed*, bool);
};
class CConversations {
public:
    static void StartSettingUpConversation(CPed*);
    static void DoneSettingUpConversation(bool);
    static bool IsConversationAtNode(char*, CPed*);
};
class CDamageManager {
public:
    void ApplyDamage(CAutomobile*, tComponent, float, float);
};
class CDecisionMakerTypes {
public:
    CDecisionMakerTypes() asm("_ZN19CDecisionMakerTypesC2Ev");
    void AddEventResponse(int32, int32, int32, float*, int32*);
    void FlushDecisionMakerEventResponse(int32, int32);
    static CDecisionMakerTypes* m_pPedDecisionTypes;
};
class CEntity {
public:
    void RegisterReference(CEntity**);
    void CleanUpOldReference(CEntity**);
};
class CGlass {
public:
    static bool WindowRespondsToCollision(CEntity*, float, CVector,
                                          CVector, bool);
};
class BreakManager_c {
public:
    void Add(CObject*, RwV3d*, float, int32);
};
class CMatrix {
public:
    CMatrix(struct RwMatrixTag*, bool);
    ~CMatrix();
    void SetRotateZ(float);
    void RotateY(float);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
};
class CPCKeyboard {
public:
    bool GetKeyDown(uint16, uint8, char*);
    bool GetKeyJustDown(uint16, uint8, char*);
};
class CPed {
public:
    void SetCharCreatedBy(uint8);
};
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed*);
};
class CPedIntelligence {
public:
    CTaskSimpleHoldEntity* GetTaskHold(bool) const;
    bool IsRespondingToEvent(int32) const;
    void FlushImmediately(bool);
    void SetPedDecisionMakerType(int32);
};
class CPedType {
public:
    static uint32 GetPedFlag(int32);
    static void SetPedTypeAsAcquaintance(int32, int32, uint32);
    static void ClearPedTypeAsAcquaintance(int32, int32, uint32);
};
class CPhysical {
public:
    void RemoveFromMovingList();
};
class CPlane {
public:
    void IsAlreadyFlying();
};
class CRadar {
public:
    static int32 GetActualBlipArrayIndex(int32);
    static void SetBlipAlwaysDisplayInZoom(int32, uint8);
};
class CRemote {
public:
    static void TakeRemoteControlOfCar(CVehicle*);
};
class CRGBA {
public:
    CRGBA(uint8, uint8, uint8, uint8);
};
class CShopping {
public:
    static void LoadPrices(const char*);
    static void LoadShop(const char*);
    static int32 GetPrice(uint32);
    static int32 GetExtraInfo(uint32, int32);
    static const char* GetNameTag(uint32);
    static void Buy(uint32, int32);
    static void StoreClothesState();
    static void RestoreClothesState();
};
class CStreaming {
public:
    static void DisableCopBikes(bool);
};
class CStuckCarCheck {
public:
    void AddCarToCheck(int32, float, uint32, uint8, uint8, uint8,
                       uint8, int8);
};
class CVehicle {
public:
    int32 GetVehicleAppearance() const;
    bool CanBeDeleted() const;
    void SetVehicleCreatedBy(int32, bool);
    void InitWinch(int32);
    void ReleasePickedUpEntityWithWinch();
    CEntity* QueryPickedUpEntityWithWinch();
};
class CWorld {
public:
    static float FindGroundZForCoord(float, float);
    static CEntity* FindNearestObjectOfType(int32, const CVector&,
                                            float, bool, bool, bool,
                                            bool, bool, bool);
};
class CTheZones {
public:
    static int32 FindZoneByLabelAndReturnIndex(char*, eZoneType);
};

class CAcquaintance {
public:
    void SetAsAcquaintance(int32, uint32);
    void ClearAsAcquaintance(int32, uint32);
    void ClearAcquaintances(int32);
};
class CAudioEngine {
public:
    void* GetBeatInfo();
};
class CFireManager {
public:
    int32 GetNumFiresInArea(float, float, float, float, float, float);
};
class CIplStore {
public:
    static int32 FindIplSlot(const char*);
    static void RequestIplAndIgnore(int32);
    static void RemoveIplAndIgnore(int32);
    static void RemoveIplWhenFarAway(int32);
};
class CObject {
public:
    float GetRopeHeight();
    void SetRopeHeight(float);
    CEntity* GetObjectCarriedWithRope();
    void ReleaseObjectCarriedWithRope();
};
class CPad {
public:
    static CPad* GetPad(int32);
};
class CPedClothesDesc {
public:
    void SetTextureAndModel(uint32, uint32, int32);
};
class CPedGroupIntelligence {
public:
    void SetDefaultTaskAllocatorType(int32);
};
class CPedScriptedTaskRecord {
public:
    static int32 GetStatus(const CPed*, int32);
};
class CPlaceable {
public:
    void SetMatrix(const CMatrix&);
};
class CPlayerPed {
public:
    void SetWantedLevel(int32);
};
CPlayerPed* FindPlayerPed(int32);
class CQuaternion {
public:
    void Set(const struct RwMatrixTag&);
    void Get(struct RwMatrixTag*) const;
};
class CTagManager {
public:
    static CEntity* GetNearestTag(const CVector&);
};
class CTaskComplex {
public:
    CTaskComplex() asm("_ZN12CTaskComplexC2Ev");
};
class CTaskComplexClimb;
class CTaskComplexGoPickUpEntity : public CTask {
public:
    CTaskComplexGoPickUpEntity(CEntity*, AssocGroupId);
};
class CTaskComplexGoToPointAndStandStill : public CTask {
public:
    CTaskComplexGoToPointAndStandStill(int32, const CVector&, float,
                                       float, bool, bool);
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
class CTaskComplexSeekEntityAiming : public CTask {
public:
    CTaskComplexSeekEntityAiming(CEntity*, float, float);
};
class CTaskComplexSequence : public CTask {
public:
    CTaskComplexSequence();
    void AddTask(CTask*);
};
class CTaskComplexUseSequence : public CTask {
public:
    CTaskComplexUseSequence(int32);
};
class CTaskSimple {
public:
    CTaskSimple() asm("_ZN11CTaskSimpleC2Ev");
};
class CTaskSimpleJetPack : public CTask {
public:
    CTaskSimpleJetPack(const CVector*, float, int32, CEntity*);
};
class CTaskSimpleSlideToCoord : public CTask {
public:
    CTaskSimpleSlideToCoord(const CVector&, float, float);
};
class CTrain {
public:
    static CTrain* FindCarriage(CTrain*, uint8);
    static void RemoveOneMissionTrain(CTrain*);
    static void ReleaseOneMissionTrain(CTrain*);
    static void SetNewTrainPosition(CTrain*, CVector);
};
class CVehicleRecording {
public:
    static void RequestRecordingFile(int32);
    static bool HasRecordingFileBeenLoaded(int32);
};
class CWeaponInfo {
public:
    static CWeaponInfo* GetWeaponInfo(eWeaponType, int8);
};
void MakeUpperCase(char*);

// Platform layer, ledger unmapped (0x31E0B8 / 0x31E0C8); the
// original converts the result with ucvtf (TERAMATI).
int32 OS_ScreenGetWidth();
int32 OS_ScreenGetHeight();

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams"); // 0xA001AC
extern float ext_damageTheshold asm("DAMAGE_THESHOLD");
extern CPCKeyboard ext_ps2Keyboard asm("PS2Keyboard");
extern BreakManager_c ext_breakMan asm("g_breakMan");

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
extern char ext_usedObjectArray[]
    asm("_ZN11CTheScripts15UsedObjectArrayE"); // stride 0x1C
extern int32 ext_suppressedVehicleModels[]
    asm("_ZN11CTheScripts23SuppressedVehicleModelsE"); // 40 entries
extern char ext_stuckCars[] asm("_ZN11CTheScripts9StuckCarsE");
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern uint16 ext_numIntroRectangles
    asm("_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE");
extern char ext_introRectangles[]
    asm("_ZN11CTheScripts15IntroRectanglesE"); // stride 0x3C
extern uint8 ext_radarZoomValue
    asm("_ZN11CTheScripts14RadarZoomValueE");
extern int32 ext_lastScriptBypassTime
    asm("_ZN6CCheat23m_nLastScriptBypasstimeE");
extern uint32 ext_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 ext_totalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern char ext_navigationZoneArray[]
    asm("_ZN9CTheZones19NavigationZoneArrayE"); // stride 0x20
extern char ext_zoneInfoArray[] asm("_ZN9CTheZones13ZoneInfoArrayE");
extern char ext_msEffects[]
    asm("_ZN18CScripted2dEffects10ms_effectsE"); // stride 0x40
extern int32 ext_patrolRoute[]
    asm("_ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE");
extern int32 ext_numItemsInShop asm("_ZN9CShopping17ms_numItemsInShopE");
extern int32 ext_shopContents[] asm("_ZN9CShopping15ms_shopContentsE");
extern int32 ext_fleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
extern char ext_briefMessages[] asm("_ZN9CMessages13BriefMessagesE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern char ext_fireManager[] asm("gFireManager");
extern char ext_audioEngine[] asm("AudioEngine");
extern int32 ext_playerControlsCrane
    asm("_ZN6CRopes19PlayerControlsCraneE");
extern uint8 ext_waterFogScript
    asm("_ZN11CWaterLevel17m_bWaterFogScriptE");
extern int32 ext_desiredMoveState
    asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE");
extern uint8 ext_area51SamSiteDisabled
    asm("_ZN7CObject22bArea51SamSiteDisabledE");
extern char ext_shopLoaded[] asm("_ZN9CShopping13ms_shopLoadedE");
extern char ext_pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern float ext_goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE");
extern float ext_goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE");
extern char ext_seekEntityVtable[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
extern char ext_seekCalcVtable[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard");
extern char ext_climbVtable[] asm("_ZTV17CTaskComplexClimb");
extern char ext_setCharDecisionMakerVtable[]
    asm("_ZTV31CTaskSimpleSetCharDecisionMaker");
extern float ext_fleeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}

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
// (pool.h:386-388): index by magic-multiply division by the
// stride, generation byte from flags.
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
// (AutoPilot.h:251-254): modes 57..59 are left alone, anything
// else is replaced.
void SetAutoPilotMode(void* vehicle, uint8 mode) {
    uint8& cur = Field<uint8>(vehicle, 0x4EA);
    if (static_cast<uint32>(cur - 0x39) >= 3)
        cur = mode;
}

// Target entity shared by 1808/1830/1831 (TERAMATI): ped
// parameter, replaced by the vehicle parameter when that is
// >= 0 (even when the vehicle lookup then yields nullptr).
CEntity* TargetEntity(int32 pedHandle, int32 vehicleHandle) {
    CEntity* entity = nullptr;
    if (pedHandle >= 0)
        entity = reinterpret_cast<CEntity*>(GetPed(pedHandle));
    if (vehicleHandle >= 0)
        entity = reinterpret_cast<CEntity*>(GetVehicle(vehicleHandle));
    return entity;
}

// Reference field (+0x550) replacement shared by
// 1808/1830/1831: clean up the old reference, store, register.
void SetTargetRef(void* vehicle, CEntity* entity) {
    CEntity** ref = &Field<CEntity*>(vehicle, 0x550);
    if (*ref)
        reinterpret_cast<CEntity*>(*ref)->CleanUpOldReference(ref);
    *ref = entity;
    reinterpret_cast<CEntity*>(entity)->RegisterReference(ref);
}

// Lazily-created CDecisionMakerTypes singleton
// (PedIntelligence.h:1143-1145, TERAMATI in 1800/1801).
CDecisionMakerTypes* DecisionMakerTypes() {
    if (!CDecisionMakerTypes::m_pPedDecisionTypes)
        CDecisionMakerTypes::m_pPedDecisionTypes =
            new (operator new(0xF1C0)) CDecisionMakerTypes();
    return CDecisionMakerTypes::m_pPedDecisionTypes;
}

// Distance from a pool element's position to a centre, with
// the original's fmadd ordering (1854/1855).
float DistTo(void* entity, float x, float y, float z) {
    const CVector& pos = PosRef(entity);
    const float dx = pos.x - x;
    const float dy = pos.y - y;
    const float dz = pos.z - z;
    return std::sqrt(std::fmaf(dx, dx, dy * dy) + dz * dz);
}

// Zone info record for a label (1895/1898/1899/1900/1901):
// navigation zone stride 0x20, info index uint16 +0x1C, zone
// info stride 17. With checkNegative, a negative (int16)
// index yields nullptr; without it the original indexes
// anyway (quirk kept).
char* ZoneInfo(char* label, bool checkNegative) {
    int32 index = static_cast<int16>(
        CTheZones::FindZoneByLabelAndReturnIndex(
            label, static_cast<eZoneType>(2)));
    if (checkNegative && index < 0)
        return nullptr;
    uint16 infoIndex = Field<uint16>(
        ext_navigationZoneArray +
            static_cast<std::size_t>(index) * 0x20,
        0x1C);
    return ext_zoneInfoArray +
           static_cast<std::size_t>(infoIndex) * 17;
}

// Carried-entity handle triple shared by 1931/1944: params
// start at -1,-1,-1; the entity type byte (+0x5A & 7) picks
// which slot gets the pool handle (2 ped, 3 vehicle,
// 4 object); StoreParameters(3) always runs.
void StoreCarriedHandles(CEntity* entity) {
    P(0) = -1;
    P(1) = -1;
    P(2) = -1;
    if (entity) {
        switch (Field<uint8>(entity, 0x5A) & 7) {
        case 2:
            P(0) = PoolHandle(ext_pedPool, entity, 0x9C8);
            break;
        case 3:
            P(1) = PoolHandle(ext_vehiclePool, entity, 0xC68);
            break;
        case 4:
            P(2) = PoolHandle(ext_objectPool, entity, 0x220);
            break;
        default:
            break;
        }
    }
}

// Quaternion of an entity's RwObject frame (1987/1989):
// clump +0x20, frame +0x8, matrix at frame +0x20; a null
// clump passes a null matrix to CQuaternion::Set (quirk
// kept). Result lands in ScriptParams[0..3].
void StoreEntityQuaternion(void* entity) {
    void* clump = Field<void*>(entity, 0x20);
    const RwMatrixTag* matrix = nullptr;
    if (clump)
        matrix = reinterpret_cast<const RwMatrixTag*>(
            static_cast<uint8*>(Field<void*>(clump, 0x8)) + 0x20);
    alignas(16) char quat[16];
    reinterpret_cast<CQuaternion*>(quat)->Set(*matrix);
    std::memcpy(ScriptParams, quat, 16);
}

// Set an entity's rotation from ScriptParams[1..4] quaternion
// (1988/1990), preserving its position. A null entity is
// dereferenced for the position (quirk kept).
void SetEntityQuaternion(void* entity) {
    alignas(16) char quat[16];
    std::memcpy(quat, &ScriptParams[1], 16);
    alignas(16) char rwMatrix[64];
    reinterpret_cast<CQuaternion*>(quat)->Get(
        reinterpret_cast<RwMatrixTag*>(rwMatrix));
    CVector pos = PosRef(entity);
    alignas(16) char matrix[128];
    CMatrix* m = new (matrix) CMatrix(
        reinterpret_cast<RwMatrixTag*>(rwMatrix), false);
    reinterpret_cast<CPlaceable*>(entity)->SetMatrix(*m);
    m->~CMatrix();
    PosRef(entity) = pos;
}

// Task allocation with the original's explicit size
// (CTask::operator new(size) + placement ctor, TERAMATI at
// every task case); the minimal task classes here have no
// members, so plain new would under-allocate.
template <typename T, typename... Args>
T* MakeTask(std::size_t size, Args... args) {
    return new (CTask::operator new(size)) T(args...);
}

} // namespace

// 0x3F891C. Constants TERAMATI from .rodata: 1.3333334f
// (0x74155C, 4/3), 640.0f (0x739140), 448.0f (0x739148).
// Call order and the discarded first width/height pair are
// TERAMATI; see header for the unsigned-offset quirk. The
// 4*height/3 term is the original's magic-number division
// (umull by 0xAAAAAAAB, lsr 33) on the 32-bit wrapped 4*height.
void CorrectAspect(float& x, float& y, float& sizeX, float& sizeY) {
    (void)OS_ScreenGetWidth();
    (void)OS_ScreenGetHeight();
    const float screenWidth =
        static_cast<float>(static_cast<uint32>(OS_ScreenGetWidth()));
    const float screenHeight =
        static_cast<float>(static_cast<uint32>(OS_ScreenGetHeight()));
    const float aspect = 1.3333334f / (screenWidth / screenHeight);

    // RsGlobal is re-read for each use in the original
    // (TERAMATI), including after the third OS size pair.
    sizeX = sizeX * ((static_cast<float>(RsGlobal.maximumWidth) /
                      640.0f) *
                     aspect);
    sizeY = sizeY * (static_cast<float>(RsGlobal.maximumHeight) /
                     448.0f);

    const float xScaled = aspect * x;
    const float scaleX =
        static_cast<float>(RsGlobal.maximumWidth) / 640.0f;
    const uint32 width = static_cast<uint32>(OS_ScreenGetWidth());
    const uint32 height = static_cast<uint32>(OS_ScreenGetHeight());
    const uint32 fourThirdsHeight = static_cast<uint32>(
        (static_cast<uint64>(height << 2) * 0xAAAAAAABu) >> 33);
    const float offset =
        static_cast<float>(width - fourThirdsHeight) * 0.5f;
    x = std::fmaf(xScaled, scaleX, offset);
    y = y * (static_cast<float>(RsGlobal.maximumHeight) / 448.0f);
}

// 0x3F9F0C, script10.cpp:989, switch at :1240. Opcodes
// 1800..1899; out of range and 1875/1878/1879/1896/1897
// return 0xFF, unimplemented in-range opcodes return 0
// (TERAMATI jump table at 0x741590).
int8 CRunningScript::ProcessCommands1800To1899(int32 commandId) {
    switch (commandId) {
    case 1800: // flush decision-maker event response
    case 1865: {
        CollectParameters(2);
        int32 index = CTheScripts::GetActualScriptThingIndex(P(0), 7);
        if (static_cast<uint32>(index) > 0x13)
            break;
        DecisionMakerTypes()->FlushDecisionMakerEventResponse(index,
                                                              P(1));
        break;
    }
    case 1801: // add decision-maker event response
    case 1866: {
        CollectParameters(9);
        int32 index = CTheScripts::GetActualScriptThingIndex(P(0), 7);
        // Arrays are filled before the range check (TERAMATI).
        float floats[4] = {F(6), F(5), F(3), F(4)};
        int32 ints[2] = {P(8), P(7)};
        if (static_cast<uint32>(index) > 0x13)
            break;
        DecisionMakerTypes()->AddEventResponse(index, P(1), P(2),
                                               floats, ints);
        break;
    }
    case 1802: // :1338
        ScriptTaskPickUpObject(1802);
        break;
    case 1803: { // :1345 drop held entity
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        // Intelligence pointer +0x538 is dereferenced even when
        // the ped lookup failed (quirk kept).
        void* intel = Field<void*>(ped, 0x538);
        if (!reinterpret_cast<CPedIntelligence*>(intel)
                 ->GetTaskHold(false))
            break;
        reinterpret_cast<CPedIntelligence*>(intel)
            ->GetTaskHold(false)
            ->DropEntity(ped, P(1) != 0);
        break;
    }
    case 1804: { // :1372 vehicle flags bit 21 + vcall +0x150
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        Field<uint64>(vehicle, 0x568) |= 0x200000;
        VCall<void (*)(void*, void*, int32)>(vehicle, 0x150, nullptr,
                                              1);
        break;
    }
    case 1805: // :1389 rebuild player clothes
        CollectParameters(1);
        CClothes::RebuildPlayer(
            Field<CPlayerPed*>(ext_players,
                               static_cast<std::size_t>(P(0)) * 0x1D8),
            false);
        break;
    case 1806: { // :1407 autopilot mode 0x23 (P(1) unused)
        CollectParameters(3);
        CVehicle* vehicle = VehicleAt(P(0));
        SetAutoPilotMode(vehicle, 0x23);
        Field<int32>(vehicle, 0xBF0) = P(2);
        break;
    }
    case 1807: { // :1437 autopilot mode 0x24 + heading degrees
        CollectParameters(4);
        CVehicle* vehicle = VehicleAt(P(0));
        float heading = F(1) * 3.1415927f / 180.0f;
        SetAutoPilotMode(vehicle, 0x24);
        Field<float>(vehicle, 0xBF4) = heading;
        Field<float>(vehicle, 0xBF8) = heading;
        Field<int32>(vehicle, 0xBF0) = P(2);
        Field<int32>(vehicle, 0xBE8) = P(3);
        break;
    }
    case 1808: { // :1470 autopilot mode 0x25, chase target
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        CEntity* target = TargetEntity(P(1), P(2));
        SetAutoPilotMode(vehicle, 0x25);
        SetTargetRef(vehicle, target);
        Field<int32>(vehicle, 0xBF0) = P(3);
        // Flag bit 4 = NOT bit 41 (TERAMATI csel).
        uint64& flags = Field<uint64>(vehicle, 0x568);
        flags = (flags & 0x20000000000ULL)
                    ? (flags & ~0x10ULL)
                    : (flags | 0x10ULL);
        break;
    }
    case 1811: { // :1551 gang drive-by task
        CollectParameters(10);
        CPed* targetPed = GetPed(P(1));
        CEntity* target = reinterpret_cast<CEntity*>(targetPed);
        if (P(2) >= 0)
            target = reinterpret_cast<CEntity*>(GetVehicle(P(2)));
        if (P(0) != -1) {
            CPed* ped = PedAt(P(0));
            void* intel = Field<void*>(ped, 0x538);
            void* task = Field<void*>(intel, 0x20);
            if (task &&
                VCall<int32 (*)(void*)>(task, 0x28) == 0x3FE &&
                Field<void*>(task, 0x48) == targetPed)
                break;
        }
        CVector pos(F(3), F(4), F(5));
        CTaskSimpleGangDriveBy* task = MakeTask<CTaskSimpleGangDriveBy>(0x60, 
            target, &pos, F(6), static_cast<int8>(P(9)),
            static_cast<int8>(P(7)), P(8) != 0);
        Field<uint8>(task, 0x16) = 1;
        GivePedScriptedTask(P(0), task, 1811);
        break;
    }
    case 1812: { // :1643 vehicle uint16 +0x50B bit 4 = P(1) != 0
        CollectParameters(2);
        uint16& field = Field<uint16>(VehicleAt(P(0)), 0x50B);
        field = P(1) ? (field | 0x10) : (field & ~0x10);
        break;
    }
    case 1813: // :1665 remote control (P(0) unused)
        CollectParameters(2);
        CRemote::TakeRemoteControlOfCar(GetVehicle(P(1)));
        break;
    case 1814: { // :1689 object-of-type state check
        CollectParameters(7);
        float z = F(2);
        if (!(z > -100.0f))
            z = CWorld::FindGroundZForCoord(F(0), F(1));
        CVector pos(F(0), F(1), z);
        CEntity* object = CWorld::FindNearestObjectOfType(
            UsedObjectModel(P(4)), pos, F(3), false, false, false,
            false, true, true);
        uint8 result = 0;
        if (object && (Field<uint8>(object, 0x5A) & 7) == 4) {
            result = ((P(5) != 0) &
                      ((Field<uint8>(object, 0x1A5) >> 2) & 1)) |
                     (((Field<uint64>(object, 0x28) & 0x280) !=
                       0x80) &
                      (P(6) != 0));
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1815: // :1746 start conversation
        CollectParameters(1);
        CConversations::StartSettingUpConversation(GetPed(P(0)));
        break;
    case 1817: // :1777 done setting up conversation
        CConversations::DoneSettingUpConversation(false);
        break;
    case 1818: { // :1784 conversation at node check
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[16];
        ReadTextLabelFromScript(label, 8);
        UpdateCompareFlag(
            CConversations::IsConversationAtNode(label, ped) & 1);
        break;
    }
    case 1822: // :1890 object float +0x1B8 truncated to int
        CollectParameters(1);
        P(0) = static_cast<int32>(Field<float>(ObjectAt(P(0)), 0x1B8));
        StoreParameters(1);
        break;
    case 1823: // :1909 object float +0x1B8 = (float)P(1) int
        CollectParameters(2);
        Field<float>(ObjectAt(P(0)), 0x1B8) =
            static_cast<float>(P(1));
        break;
    case 1827: { // :1992 break object / smash glass
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        bool glass = false;
        if ((Field<uint8>(object, 0x5A) & 7) == 4) {
            void* info =
                ext_modelInfoPtrs[Field<int16>(object, 0x32)];
            void* atomic =
                VCall<void* (*)(void*)>(info, 0x10);
            if (atomic &&
                ((Field<uint16>(atomic, 0x2C) & 0x7000) | 0x800) ==
                    0x2800)
                glass = true;
        }
        if (glass) {
            CVector zero(0.0f, 0.0f, 0.0f);
            CGlass::WindowRespondsToCollision(
                reinterpret_cast<CEntity*>(object), 99999.8984375f,
                zero, PosRef(object), false);
            Field<int32>(object, 0x1A4) |= 0x400;
            break;
        }
        void* breakInfo = Field<void*>(object, 0x1C4);
        RwV3d vec = Field<RwV3d>(breakInfo, 0x3C);
        ext_breakMan.Add(object, &vec,
                         Field<float>(breakInfo, 0x48),
                         P(1) ? 1 : 0);
        uint64 oldFlags = Field<uint64>(object, 0x28);
        Field<uint64>(object, 0x28) = oldFlags & ~0x81ULL;
        if (!(oldFlags & 0x40004))
            reinterpret_cast<CPhysical*>(object)
                ->RemoveFromMovingList();
        Field<uint64>(object, 0x28) |= 0x4;
        Field<int32>(object, 0x64) |= 0x800000;
        Field<uint64>(object, 0x68) = 0;
        Field<uint64>(object, 0x70) = 0;
        Field<uint64>(object, 0x78) = 0;
        Field<int32>(object, 0x1A4) |= 0x400;
        VCall<void (*)(void*)>(object, 0x48);
        break;
    }
    case 1828: { // :2050 autopilot mode 0x17 (P(1) unused)
        CollectParameters(3);
        CVehicle* vehicle = VehicleAt(P(0));
        SetAutoPilotMode(vehicle, 0x17);
        Field<int32>(vehicle, 0xBF0) = P(2);
        Field<uint8>(vehicle, 0x500) = 100;
        break;
    }
    case 1830: // :2115 autopilot mode 0x27, chase target
    case 1831: { // :2166 autopilot mode 0x28, chase target
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        CEntity* target = TargetEntity(P(1), P(2));
        SetAutoPilotMode(vehicle, commandId == 1830 ? 0x27 : 0x28);
        SetTargetRef(vehicle, target);
        Field<int32>(vehicle, 0xBF0) = P(3);
        Field<uint8>(vehicle, 0x500) = 100;
        break;
    }
    case 1833: { // :2231 mobile phone task on/off
        CollectParameters(2);
        if (P(1) >= 1) {
            CTaskComplexUseMobilePhone* task =
                MakeTask<CTaskComplexUseMobilePhone>(0x30, -1);
            GivePedScriptedTask(P(0), task, 1833);
            break;
        }
        CPed* ped = GetPed(P(0));
        void* intel = Field<void*>(ped, 0x538);
        CTask* task = reinterpret_cast<CTaskManager*>(
                          static_cast<uint8*>(intel) + 0x8)
                          ->FindTaskByType(3, 0x640);
        if (!task)
            break;
        if (VCall<int32 (*)(void*)>(task, 0x28) != 0x640)
            break;
        reinterpret_cast<CTaskComplexUseMobilePhone*>(task)->Stop(ped);
        break;
    }
    case 1834: { // :2267 set ped in car as driver
        CollectParameters(2);
        CTaskSimpleCarSetPedInAsDriver* task =
            MakeTask<CTaskSimpleCarSetPedInAsDriver>(0x38, GetVehicle(P(1)),
                                               nullptr);
        Field<uint8>(task, 0x30) = 1;
        GivePedScriptedTask(P(0), task, 1834);
        break;
    }
    case 1835: { // :2287 set ped in car as passenger
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(1));
        int32 door = 0;
        if (P(2) >= 0)
            door = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(
                *vehicle, P(2));
        CTaskSimpleCarSetPedInAsPassenger* task =
            MakeTask<CTaskSimpleCarSetPedInAsPassenger>(0x40, vehicle, door,
                                                  nullptr);
        Field<uint8>(task, 0x38) = 1;
        GivePedScriptedTask(P(0), task, 1835);
        break;
    }
    case 1836: // :2324 disable cop bikes when P(0) == 0
        CollectParameters(1);
        CStreaming::DisableCopBikes(P(0) == 0);
        break;
    case 1837: // :2343 flame in angled area
    case 1838:
        FlameInAngledAreaCheckCommand(commandId);
        break;
    case 1839: // :2361 stuck-car check
        CollectParameters(7);
        reinterpret_cast<CStuckCarCheck*>(ext_stuckCars)
            ->AddCarToCheck(P(0), F(1), static_cast<uint32>(P(2)), 1,
                            P(3) != 0, P(4) != 0, P(5) != 0,
                            static_cast<int8>(P(6)));
        break;
    case 1840: // :2394 damage component P(1)+11
    case 1852: { // :2692 damage component P(1)+5 (shared tail)
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        reinterpret_cast<CDamageManager*>(
            static_cast<uint8*>(static_cast<void*>(vehicle)) + 0x758)
            ->ApplyDamage(reinterpret_cast<CAutomobile*>(vehicle),
                          static_cast<tComponent>(
                              P(1) + (commandId == 1840 ? 11 : 5)),
                          ext_damageTheshold, 1.0f);
        break;
    }
    case 1841: { // :2419 rotate vehicle matrix around Y
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CVector pos = PosRef(vehicle);
        void* mat = Field<void*>(vehicle, 0x18);
        float heading;
        if (mat)
            heading = std::atan2(-Field<float>(mat, 0x10),
                                 Field<float>(mat, 0x14));
        else
            heading = Field<float>(vehicle, 0x14);
        // Called on the matrix pointer even when it is null
        // (quirk kept).
        reinterpret_cast<CMatrix*>(mat)->SetRotateZ(heading);
        mat = Field<void*>(vehicle, 0x18);
        reinterpret_cast<CMatrix*>(mat)->RotateY(
            F(1) * 3.1415927f / 180.0f);
        CVector& matPos = Field<CVector>(mat, 0x30);
        matPos.x += pos.x;
        matPos.y += pos.y;
        matPos.z += pos.z;
        break;
    }
    case 1842: { // :2451 suppress vehicle model
        CollectParameters(1);
        int32* models = ext_suppressedVehicleModels;
        for (int32 i = 0; i < 40; ++i)
            if (models[i] == P(0))
                return 0;
        // Original loop (TERAMATI): the search index is
        // truncated to uint8 in the address arithmetic and the
        // bound check compares the truncated index, so a full
        // array writes one past the end (quirk kept).
        int32 index = 0;
        while (true) {
            if (models[static_cast<uint8>(index)] == -1)
                break;
            ++index;
            if (static_cast<uint8>(index) >= 40)
                break;
        }
        models[static_cast<uint8>(index)] = P(0);
        break;
    }
    case 1843: // :2482 unsuppress vehicle model (all matches)
        CollectParameters(1);
        for (int32 i = 0; i < 40; ++i)
            if (ext_suppressedVehicleModels[i] == P(0))
                ext_suppressedVehicleModels[i] = -1;
        break;
    case 1844: // :2514 clear suppressed vehicle models
        std::memset(ext_suppressedVehicleModels, 0xFF, 0xA0);
        break;
    case 1845: // :2527 key down check
    case 1846: { // :2566 key just-down check
        CollectParameters(1);
        bool bypass = false;
        if (P(0) == 0x53 && ext_lastScriptBypassTime != 0 &&
            ((ext_timeInMilliseconds -
              static_cast<uint32>(ext_lastScriptBypassTime)) >>
             3) < 0x271)
            bypass = true;
        // csinc semantics (TERAMATI): key byte 0 -> bypass+1,
        // nonzero -> 0.
        char used[] = "Used in script";
        bool down = commandId == 1845
                        ? ext_ps2Keyboard.GetKeyDown(
                              static_cast<uint16>(P(0)), 1, used)
                        : ext_ps2Keyboard.GetKeyJustDown(
                              static_cast<uint16>(P(0)), 1, used);
        UpdateCompareFlag(static_cast<uint8>(
            (down & 0xFF) == 0 ? (bypass ? 1 : 0) + 1 : 0));
        break;
    }
    case 1847: { // :2605 ped holding object check
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CObject* object = P(1) >= 0 ? GetObject(P(1)) : nullptr;
        auto heldBy = [](CPed* candidate) -> void* {
            void* intel = Field<void*>(candidate, 0x538);
            CTaskSimpleHoldEntity* task =
                reinterpret_cast<CPedIntelligence*>(intel)
                    ->GetTaskHold(false);
            if (!task)
                return nullptr;
            if (!(VCall<uint8 (*)(void*, void*)>(task, 0x50,
                                                 candidate) &
                  1))
                return nullptr;
            return Field<void*>(task, 0x10);
        };
        auto matches = [&](CPed* candidate) {
            void* held = heldBy(candidate);
            return object ? held == object : held != nullptr;
        };
        uint8 result = 0;
        if (ped) {
            result = matches(ped) ? 1 : 0;
        } else {
            // Whole ped pool, back to front, stop at first
            // match (TERAMATI loop).
            PoolView* pool = ext_pedPool;
            for (int32 i = pool->size - 1; i >= 0; --i) {
                if (static_cast<int8>(pool->flags[i]) < 0)
                    continue;
                CPed* candidate = reinterpret_cast<CPed*>(
                    pool->objects +
                    static_cast<std::size_t>(i) * 0x9C8);
                if (!candidate)
                    continue;
                if (matches(candidate)) {
                    result = 1;
                    break;
                }
            }
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1851: { // :2661 vehicle uint16 +0x50B bit 6 = P(1)==0
        CollectParameters(2);
        uint16& field = Field<uint16>(VehicleAt(P(0)), 0x50B);
        field = P(1) ? (field & ~0x40) : (field | 0x40);
        break;
    }
    case 1854: { // :2790 nearest vehicle of model within radius
        CollectParameters(5);
        float best = 9999.900390625f;
        int32 handle = -1;
        PoolView* pool = ext_vehiclePool;
        for (int32 i = pool->size - 1; i >= 0; --i) {
            if (static_cast<int8>(pool->flags[i]) < 0)
                continue;
            CVehicle* vehicle = reinterpret_cast<CVehicle*>(
                pool->objects + static_cast<std::size_t>(i) * 0xC68);
            if (!vehicle)
                continue;
            int32 appearance = vehicle->GetVehicleAppearance();
            if (appearance != 1 && vehicle->GetVehicleAppearance() != 2)
                continue;
            if (Field<uint8>(vehicle, 0x568) & 1)
                continue;
            if (P(4) != Field<int16>(vehicle, 0x32) && P(4) >= 0)
                continue;
            if (!(vehicle->CanBeDeleted() & 0xFF))
                continue;
            float dist = DistTo(vehicle, F(0), F(1), F(2));
            if (dist >= F(3) || dist >= best)
                continue;
            best = dist;
            handle = PoolHandle(pool, vehicle, 0xC68);
        }
        P(0) = handle;
        StoreParameters(1);
        break;
    }
    case 1855: { // :2868 nearest valid random ped within radius
        CollectParameters(7);
        float best = 9999.900390625f;
        int32 handle = -1;
        PoolView* pool = ext_pedPool;
        for (int32 i = pool->size - 1; i >= 0; --i) {
            if (static_cast<int8>(pool->flags[i]) < 0)
                continue;
            CPed* ped = reinterpret_cast<CPed*>(
                pool->objects + static_cast<std::size_t>(i) * 0x9C8);
            if (!ped)
                continue;
            if (Field<uint8>(ped, 0x548) != 1)
                continue;
            if (Field<uint8>(ped, 0x29) & 8)
                continue;
            if (Field<uint8>(ped, 0x588) & 8)
                continue;
            if (IsPedDead(ped) & 0xFF)
                continue;
            if (!ThisIsAValidRandomPed(
                    Field<uint32>(ped, 0x720), P(4), P(5), P(6)))
                continue;
            if (CPedGroups::GetPedsGroup(ped))
                continue;
            float dist = DistTo(ped, F(0), F(1), F(2));
            if (dist >= F(3) || dist >= best)
                continue;
            best = dist;
            handle = PoolHandle(pool, ped, 0x9C8);
        }
        if (handle >= 0) {
            GetPed(handle)->SetCharCreatedBy(2);
            ++ext_totalMissionPeds;
            if (IsThisAMissionScript)
                reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                    ->AddEntityToList(handle, 2);
        }
        P(0) = handle;
        StoreParameters(1);
        break;
    }
    case 1857: // :3002 ped int +0x54C == 0x3F check
        CollectParameters(1);
        UpdateCompareFlag(
            Field<int32>(PedAt(P(0)), 0x54C) == 0x3F ? 1 : 0);
        break;
    case 1858: // :3023 vehicle int +0xBD8 = P(1)
        CollectParameters(2);
        Field<int32>(VehicleAt(P(0)), 0xBD8) = P(1);
        break;
    case 1859: { // :3045 heli go to coors
        CollectParameters(6);
        CVehicle* vehicle = GetVehicle(P(0));
        reinterpret_cast<CAutomobile*>(vehicle)->TellHeliToGoToCoors(
            F(1), F(2), F(3), F(4), F(5));
        SetAutoPilotMode(vehicle, 0x2F);
        break;
    }
    case 1861: { // :3092 plane already flying / model 0x208
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        reinterpret_cast<CPlane*>(vehicle)->IsAlreadyFlying();
        if (Field<uint16>(vehicle, 0x32) == 0x208)
            Field<uint16>(vehicle, 0xA88) = 0;
        break;
    }
    case 1862: // :3116 set ped type acquaintance
        CollectParameters(3);
        CPedType::SetPedTypeAsAcquaintance(
            P(0), P(1), CPedType::GetPedFlag(P(2)));
        break;
    case 1863: // :3128 clear ped type acquaintance
        CollectParameters(3);
        CPedType::ClearPedTypeAsAcquaintance(
            P(0), P(1), CPedType::GetPedFlag(P(2)));
        break;
    case 1867: { // :3249 intro rectangle (CorrectAspect inlined)
        CollectParameters(10);
        float x = F(1), y = F(2);
        float sizeX = F(3) * 0.5f, sizeY = F(4) * 0.5f;
        CorrectAspect(x, y, sizeX, sizeY);
        char* rect = ext_introRectangles +
                     static_cast<std::size_t>(ext_numIntroRectangles) *
                         0x3C;
        Field<int32>(rect, 0x00) = 5;
        Field<uint16>(rect, 0x06) =
            static_cast<uint16>(P(0) + 0xFFFF);
        Field<float>(rect, 0x08) = x - sizeX;
        Field<float>(rect, 0x0C) = y - sizeY;
        Field<float>(rect, 0x10) = x + sizeX;
        Field<float>(rect, 0x14) = y + sizeY;
        Field<float>(rect, 0x18) = F(5) * 3.1415927f / 180.0f;
        alignas(4) char rgba[4];
        new (rgba) CRGBA(static_cast<uint8>(P(6)),
                         static_cast<uint8>(P(7)),
                         static_cast<uint8>(P(8)),
                         static_cast<uint8>(P(9)));
        rect[0x1C] = rgba[0];
        rect[0x1D] = rgba[1];
        rect[0x1E] = rgba[2];
        rect[0x1F] = rgba[3];
        Field<uint8>(rect, 0x20) = 0;
        ++ext_numIntroRectangles;
        break;
    }
    case 1868: { // :3302 use 2d effect task
        CollectParameters(2);
        int32 index = CTheScripts::GetActualScriptThingIndex(P(1), 6);
        if (static_cast<uint32>(index) > 0x3F)
            break;
        CTaskComplexUseEffect* task = MakeTask<CTaskComplexUseEffect>(0x40, 
            reinterpret_cast<C2dEffect*>(
                ext_msEffects +
                static_cast<std::size_t>(index) * 0x40),
            nullptr);
        GivePedScriptedTask(P(0), task, 1868);
        break;
    }
    case 1869: { // :3326 gun control task
        CollectParameters(3);
        CTaskSimpleGunControl* task = MakeTask<CTaskSimpleGunControl>(0x50, 
            reinterpret_cast<CEntity*>(GetPed(P(1))), nullptr,
            nullptr, 3, 1, P(2));
        GivePedScriptedTask(P(0), task, 1869);
        break;
    }
    case 1870: { // :3350 ped intelligence ints +0x174/+0x170
        CollectParameters(3);
        void* intel = Field<void*>(PedAt(P(0)), 0x538);
        Field<int32>(intel, 0x174) = P(1);
        Field<int32>(intel, 0x170) = P(2);
        break;
    }
    case 1871: { // :3373 responding to event check
        CollectParameters(2);
        void* intel = Field<void*>(PedAt(P(0)), 0x538);
        UpdateCompareFlag(reinterpret_cast<CPedIntelligence*>(intel)
                              ->IsRespondingToEvent(P(1)) &
                          1);
        break;
    }
    case 1872: { // :3392 object flags bit 7 = P(1) != 0
        CollectParameters(2);
        uint64& flags = Field<uint64>(ObjectAt(P(0)), 0x28);
        flags = P(1) ? (flags | 0x80ULL) : (flags & ~0x80ULL);
        break;
    }
    case 1873: { // :3415 flee any means task
        CollectParameters(8);
        CTaskComplexFleeAnyMeans* task =
            MakeTask<CTaskComplexFleeAnyMeans>(0x68, 
                reinterpret_cast<CEntity*>(GetPed(P(1))), P(4) != 0,
                F(2), P(3), P(5), P(6), F(7), ext_fleeCheckPeriod,
                ext_fleeThreshold);
        GivePedScriptedTask(P(0), task, 1873);
        break;
    }
    case 1874: // :3448 collect only
        CollectParameters(1);
        break;
    case 1876: // :3463 clear patrol route count
        ext_patrolRoute[0] = 0;
        break;
    case 1877: { // :3520 add patrol route point
        CollectParameters(3);
        char label1[32], label2[32];
        ReadTextLabelFromScript(label1, 0x18);
        ReadTextLabelFromScript(label2, 0x10);
        // "NONE" anim name clears both strings (TERAMATI).
        char anim1[32], anim2[32];
        if (std::strcmp(label1, "NONE") == 0) {
            anim1[0] = '\0';
            anim2[0] = '\0';
        } else {
            std::strcpy(anim1, label1);
            std::strcpy(anim2, label2);
        }
        int32 count = ext_patrolRoute[0];
        if (count > 7)
            break;
        char* route = reinterpret_cast<char*>(ext_patrolRoute);
        Field<int32>(route, 0x144 + count * 0xC) = P(0);
        Field<int32>(route, 0x148 + count * 0xC) = P(1);
        Field<int32>(route, 0x14C + count * 0xC) = P(2);
        std::strcpy(route + 0x4 + count * 0x28, anim1);
        std::strcpy(route + 0x1C + count * 0x28, anim2);
        ++ext_patrolRoute[0];
        break;
    }
    case 1882: { // :3665 blend object animation
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        char label1[32], label2[32];
        ReadTextLabelFromScript(label1, 0x18);
        ReadTextLabelFromScript(label2, 0x10);
        CollectParameters(3);
        CAnimBlendHierarchy* anim = CAnimManager::GetAnimation(
            label1, CAnimManager::GetAnimationBlock(label2));
        int32 flags = P(1) ? 2 : 0;
        if (!P(2))
            flags |= 8;
        void* clump = Field<void*>(object, 0x20);
        if (!clump) {
            UpdateCompareFlag(0);
            break;
        }
        if (!RpAnimBlendClumpIsInitialized(
                reinterpret_cast<RpClump*>(clump)))
            RpAnimBlendClumpInit(reinterpret_cast<RpClump*>(clump));
        CAnimManager::BlendAnimation(reinterpret_cast<RpClump*>(clump),
                                     anim, flags, F(0));
        UpdateCompareFlag(1);
        break;
    }
    case 1883: // :3720 radar zoom value byte
        CollectParameters(1);
        ext_radarZoomValue = static_cast<uint8>(P(0));
        break;
    case 1884: // :3733 blip exists check
        CollectParameters(1);
        UpdateCompareFlag(
            CRadar::GetActualBlipArrayIndex(P(0)) != -1 ? 1 : 0);
        break;
    case 1885: { // :3760 load shopping prices
        char label[32];
        ReadTextLabelFromScript(label, 0x10);
        CShopping::LoadPrices(label);
        break;
    }
    case 1886: { // :3773 load shop
        char label[32];
        ReadTextLabelFromScript(label, 0x10);
        CShopping::LoadShop(label);
        break;
    }
    case 1887: // :3786 items in shop count (no collect)
        P(0) = ext_numItemsInShop;
        StoreParameters(1);
        break;
    case 1888: // :3791 shop contents entry
        CollectParameters(1);
        P(0) = ext_shopContents[P(0)];
        StoreParameters(1);
        break;
    case 1889: // :3806 shopping price
        CollectParameters(1);
        P(0) = CShopping::GetPrice(static_cast<uint32>(P(0)));
        StoreParameters(1);
        break;
    case 1890: { // :3824 die task
        CollectParameters(1);
        CTaskComplexDie* task = MakeTask<CTaskComplexDie>(0x38, 
            static_cast<eWeaponType>(0), static_cast<AssocGroupId>(0),
            static_cast<AnimationId>(0xF), 4.0f, 0.0f, false, false,
            0, false);
        GivePedScriptedTask(P(0), task, 1890);
        break;
    }
    case 1891: { // :3837 mission vehicle claim
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        if (!IsThisAMissionScript)
            break;
        if ((Field<uint8>(vehicle, 0x610) | 2) != 3)
            break;
        vehicle->SetVehicleCreatedBy(2, false);
        reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
            ->AddEntityToList(
                PoolHandle(ext_vehiclePool, vehicle, 0xC68), 1);
        break;
    }
    case 1895: { // :3918 zone info gang density bits
        char label[16];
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
        uint16& field = Field<uint16>(info, 0xF);
        field = static_cast<uint16>((field & ~0x1F) |
                                    (P(0) & 0x1F));
        break;
    }
    case 1898: { // :4031 zone info byte +0xA = P(0)
        char label[16];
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
        Field<uint8>(ext_zoneInfoArray +
                         static_cast<std::size_t>(infoIndex) * 17,
                     0xA) = static_cast<uint8>(P(0));
        break;
    }
    case 1899: { // :4067 zone info byte +0xA (no index check)
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int32 index = static_cast<int16>(
            CTheZones::FindZoneByLabelAndReturnIndex(
                label, static_cast<eZoneType>(2)));
        uint16 infoIndex = Field<uint16>(
            ext_navigationZoneArray +
                static_cast<std::size_t>(index) * 0x20,
            0x1C);
        P(0) = Field<uint8>(ext_zoneInfoArray +
                                static_cast<std::size_t>(infoIndex) *
                                    17,
                            0xA);
        StoreParameters(1);
        break;
    }
    case 1875:
    case 1878:
    case 1879:
    case 1896:
    case 1897:
        return -1;
    default:
        if (commandId < 1800 || commandId > 1899)
            return -1;
        break;
    }
    return 0;
}

// 0x3FC33C, script10.cpp:4106, switch at :4170. Opcodes
// 1900..1999; out of range and 1977 return 0xFF,
// unimplemented in-range opcodes return 0 (TERAMATI jump
// table at 0x741720).
int8 CRunningScript::ProcessCommands1900To1999(int32 commandId) {
    switch (commandId) {
    case 1900: { // :4175 zone info byte at P(0) = P(1)
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(2);
        if (char* info = ZoneInfo(label, true))
            info[P(0)] = static_cast<char>(P(1));
        break;
    }
    case 1901: { // :4214 zone info byte at P(0) (no index check)
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        P(0) = static_cast<uint8>(ZoneInfo(label, false)[P(0)]);
        StoreParameters(1);
        break;
    }
    case 1903: // :4274 brief message active check
        UpdateCompareFlag(Field<void*>(ext_briefMessages, 0x8) !=
                                  nullptr
                              ? 1
                              : 0);
        break;
    case 1904: { // :4286 ped qword +0x584 bit 61 = P(1) != 0
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x584);
        flags = P(1) ? (flags | (1ULL << 61))
                     : (flags & ~(1ULL << 61));
        break;
    }
    case 1905: { // :4309 vehicle model info byte +0x61 = P(1)
        CollectParameters(2);
        void* info = ext_modelInfoPtrs[P(0)];
        if (!info)
            break;
        if ((VCall<uint8 (*)(void*)>(info, 0x28) & 0xFF) != 6)
            break;
        if (!Field<void*>(info, 0x50))
            break;
        Field<uint8>(info, 0x61) = static_cast<uint8>(P(1));
        break;
    }
    case 1906: { // :4339 seek entity task (ctor inlined)
        CollectParameters(4);
        CVehicle* target = GetVehicle(P(1));
        char* task = static_cast<char*>(
            CTask::operator new(0x60));
        new (task) CTaskComplex();
        Field<void*>(task, 0) = ext_seekEntityVtable + 0x10;
        Field<void*>(task, 0x18) = target;
        Field<int32>(task, 0x20) = P(2) < 0 ? 0xC350 : P(2);
        Field<int32>(task, 0x24) = 1000;
        Field<int32>(task, 0x28) = P(3);
        Field<int32>(task, 0x2C) = 0x40000000;
        Field<int32>(task, 0x34) = 0x40000000;
        Field<void*>(task, 0x50) = ext_seekCalcVtable + 0x10;
        Field<uint64>(task, 0x38) = 0;
        Field<uint16>(task, 0x40) = 0;
        Field<uint64>(task, 0x44) = 0;
        Field<uint16>(task, 0x4C) = 0;
        Field<uint8>(task, 0x5C) =
            (Field<uint8>(task, 0x5C) & 0xF0) | 3;
        Field<int32>(task, 0x58) = 6;
        if (target)
            reinterpret_cast<CEntity*>(target)->RegisterReference(
                reinterpret_cast<CEntity**>(task + 0x18));
        GivePedScriptedTask(P(0),
                            reinterpret_cast<CTask*>(task), 1906);
        break;
    }
    case 1910: // request IPL
    case 1911: // remove IPL
    case 1912: { // remove IPL when far away
        char label[32];
        ReadTextLabelFromScript(label, 0x12);
        int32 slot = CIplStore::FindIplSlot(label);
        if (commandId == 1910)
            CIplStore::RequestIplAndIgnore(slot);
        else if (commandId == 1911)
            CIplStore::RemoveIplAndIgnore(slot);
        else
            CIplStore::RemoveIplWhenFarAway(slot);
        break;
    }
    case 1914: // :4487 set ped acquaintance
    case 1915: { // clear ped acquaintance
        CollectParameters(3);
        CPed* ped = GetPed(P(0));
        void* acquaintance =
            static_cast<uint8*>(static_cast<void*>(ped)) + 0x63C;
        if (commandId == 1914)
            reinterpret_cast<CAcquaintance*>(acquaintance)
                ->SetAsAcquaintance(P(1),
                                    CPedType::GetPedFlag(P(2)));
        else
            reinterpret_cast<CAcquaintance*>(acquaintance)
                ->ClearAsAcquaintance(P(1),
                                      CPedType::GetPedFlag(P(2)));
        break;
    }
    case 1916: { // clear ped acquaintances
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        reinterpret_cast<CAcquaintance*>(
            static_cast<uint8*>(static_cast<void*>(ped)) + 0x63C)
            ->ClearAcquaintances(P(1));
        break;
    }
    case 1917: { // car pitch in degrees, wrapped to [0,360]
        CollectParameters(1);
        float pitch = reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
                          ->GetCarPitch() *
                      180.0f / 3.1415927f;
        if (pitch < 0.0f)
            pitch += 360.0f;
        if (pitch > 360.0f)
            pitch -= 360.0f;
        std::memcpy(&P(0), &pitch, 4);
        StoreParameters(1);
        break;
    }
    case 1918: // current area
        P(0) = ext_currArea;
        StoreParameters(1);
        break;
    case 1920: { // :4593 autopilot mode 0x33, chase target
        CollectParameters(5);
        CVehicle* vehicle = GetVehicle(P(0));
        CEntity* target = TargetEntity(P(1), P(2));
        SetAutoPilotMode(vehicle, 0x33);
        SetTargetRef(vehicle, target);
        Field<int32>(vehicle, 0xBF0) = P(4);
        Field<uint8>(vehicle, 0x500) = 100;
        Field<uint8>(vehicle, 0x508) =
            static_cast<uint8>(static_cast<int32>(F(3)));
        break;
    }
    case 1921: // weapon info int +0xC
    case 1922: // weapon info int +0x14
        CollectParameters(1);
        P(0) = Field<int32>(
            CWeaponInfo::GetWeaponInfo(
                static_cast<eWeaponType>(P(0)), 1),
            commandId == 1921 ? 0xC : 0x14);
        StoreParameters(1);
        break;
    case 1923: // shopping extra info
        CollectParameters(2);
        P(0) = CShopping::GetExtraInfo(static_cast<uint32>(P(0)),
                                       P(1));
        StoreParameters(1);
        break;
    case 1924: { // :4696 player clothes texture/model
        CollectParameters(4);
        void* desc = Field<void*>(
            ext_players + static_cast<std::size_t>(P(0)) * 0x1D8,
            0x10);
        reinterpret_cast<CPedClothesDesc*>(desc)->SetTextureAndModel(
            static_cast<uint32>(P(1)), static_cast<uint32>(P(2)),
            P(3));
        break;
    }
    case 1926: // fires in area count
        CollectParameters(6);
        P(0) = reinterpret_cast<CFireManager*>(ext_fireManager)
                   ->GetNumFiresInArea(F(0), F(1), F(2), F(3), F(4),
                                       F(5));
        StoreParameters(1);
        break;
    case 1928: // init winch
        CollectParameters(2);
        GetVehicle(P(0))->InitWinch(P(1));
        break;
    case 1929: // release winch entity
        CollectParameters(1);
        GetVehicle(P(0))->ReleasePickedUpEntityWithWinch();
        break;
    case 1930: { // :4818 train carriage handle or -1
        CollectParameters(2);
        CTrain* carriage = CTrain::FindCarriage(
            reinterpret_cast<CTrain*>(GetVehicle(P(0))),
            static_cast<uint8>(P(1)));
        P(0) = carriage
                   ? PoolHandle(ext_vehiclePool, carriage, 0xC68)
                   : -1;
        StoreParameters(1);
        break;
    }
    case 1931: // :4870 winch carried entity handles
        CollectParameters(1);
        StoreCarriedHandles(
            GetVehicle(P(0))->QueryPickedUpEntityWithWinch());
        StoreParameters(3);
        break;
    case 1932: { // shopping name tag into script variable
        CollectParameters(1);
        const char* tag =
            CShopping::GetNameTag(static_cast<uint32>(P(0)));
        std::strncpy(
            reinterpret_cast<char*>(GetPointerToScriptVariable(2)),
            tag, 8);
        break;
    }
    case 1935: { // :4957 climb task (jump ctor + climb vtable)
        CollectParameters(2);
        char* task = static_cast<char*>(CTask::operator new(0x20));
        new (task) CTaskComplexJump(1);
        Field<uint8>(task, 0x1C) = P(1) != 0 ? 1 : 0;
        Field<void*>(task, 0) = ext_climbVtable + 0x10;
        GivePedScriptedTask(P(0),
                            reinterpret_cast<CTask*>(task), 1935);
        break;
    }
    case 1936: // shopping buy
        CollectParameters(1);
        CShopping::Buy(static_cast<uint32>(P(0)), 0);
        break;
    case 1938: { // flush ped intelligence immediately
        CollectParameters(1);
        void* intel = Field<void*>(PedAt(P(0)), 0x538);
        reinterpret_cast<CPedIntelligence*>(intel)
            ->FlushImmediately(true);
        break;
    }
    case 1939:
        CShopping::StoreClothesState();
        break;
    case 1940:
        CShopping::RestoreClothesState();
        break;
    case 1942: { // object rope height
        CollectParameters(1);
        float height = GetObject(P(0))->GetRopeHeight();
        std::memcpy(&P(0), &height, 4);
        StoreParameters(1);
        break;
    }
    case 1943: // set object rope height
        CollectParameters(2);
        GetObject(P(0))->SetRopeHeight(F(1));
        break;
    case 1944: // rope carried entity handles
        CollectParameters(1);
        StoreCarriedHandles(
            GetObject(P(0))->GetObjectCarriedWithRope());
        StoreParameters(3);
        break;
    case 1945: // release rope entity
        CollectParameters(1);
        GetObject(P(0))->ReleaseObjectCarriedWithRope();
        break;
    case 1949: // :5220 player controls crane (mission: clear wanted)
        if (CTheScripts::IsPlayerOnAMission() & 0xFF)
            FindPlayerPed(-1)->SetWantedLevel(0);
        ext_playerControlsCrane = 1;
        ext_waterFogScript = 0;
        break;
    case 1950:
        ext_playerControlsCrane = 2;
        ext_waterFogScript = 0;
        break;
    case 1951:
        ext_playerControlsCrane = 0;
        ext_waterFogScript = 1;
        break;
    case 1952: { // :5247 use sequence task
        CollectParameters(4);
        int32 index = CTheScripts::GetActualScriptThingIndex(P(1), 4);
        if (static_cast<uint32>(index) > 0x3F)
            break;
        CTaskComplexUseSequence* task =
            MakeTask<CTaskComplexUseSequence>(0x28, index);
        Field<int32>(task, 0x1C) = P(2);
        Field<int32>(task, 0x20) = P(3);
        GivePedScriptedTask(P(0), task, 1952);
        break;
    }
    case 1953: // desired move state
        CollectParameters(1);
        ext_desiredMoveState = P(0);
        break;
    case 1955: { // :5311 seek entity aiming task
        CollectParameters(4);
        CTaskComplexSeekEntityAiming* task =
            MakeTask<CTaskComplexSeekEntityAiming>(0x28, 
                reinterpret_cast<CEntity*>(GetPed(P(1))), F(2), F(3));
        GivePedScriptedTask(P(0), task, 1955);
        break;
    }
    case 1956: { // :5329 scripted task sequence indices
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        int32 first = -1, second = -1;
        if (CPedScriptedTaskRecord::GetStatus(ped, 0x618)) {
            void* intel = Field<void*>(ped, 0x538);
            void* task = Field<void*>(intel, 0x20);
            first = Field<int32>(task, 0x1C);
            void* sub = VCall<void* (*)(void*)>(task, 0x18);
            if (sub &&
                VCall<int32 (*)(void*)>(sub, 0x28) == 0x113)
                second = Field<int32>(sub, 0x1C);
        }
        P(0) = first;
        P(1) = second;
        StoreParameters(2);
        break;
    }
    case 1957: { // :5383 kill ped on foot task
        CollectParameters(3);
        CTaskComplexKillPedOnFoot* task =
            MakeTask<CTaskComplexKillPedOnFoot>(0x50, GetPed(P(1)), P(2), 0, 0,
                                          0, 1);
        GivePedScriptedTask(P(0), task, 1957);
        break;
    }
    case 1958: { // :5402 nearest tag position or -1000s
        CollectParameters(3);
        CVector pos(F(0), F(1), F(2));
        CEntity* tag = CTagManager::GetNearestTag(pos);
        CVector result(-1000.0f, -1000.0f, -1000.0f);
        if (tag)
            result = PosRef(tag);
        std::memcpy(ScriptParams, &result, 12);
        StoreParameters(3);
        break;
    }
    case 1959: { // jetpack task
        CollectParameters(1);
        CTaskSimpleJetPack* task =
            MakeTask<CTaskSimpleJetPack>(0x90, nullptr, 10.0f, 0, nullptr);
        GivePedScriptedTask(P(0), task, 1959);
        break;
    }
    case 1960: // area51 sam site disabled = P(0) == 0
        CollectParameters(1);
        ext_area51SamSiteDisabled = P(0) == 0 ? 1 : 0;
        break;
    case 1961: { // :5465 entity in searchlight check + index
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        int32 index = -1;
        P(0) = -1;
        bool within = CTheScripts::IsEntityWithinAnySearchLight(
                          reinterpret_cast<CEntity*>(ped), &index) &
                      0xFF;
        if (within)
            P(0) = index;
        StoreParameters(1);
        UpdateCompareFlag(within ? 1 : 0);
        break;
    }
    case 1963: { // :5521 vehicle linked-vehicle check
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CVehicle* other = GetVehicle(P(1));
        void* linked = vehicle
                           ? Field<void*>(vehicle, 0x638)
                           : Field<void*>(other, 0x640);
        UpdateCompareFlag(
            other ? (linked == other ? 1 : 0)
                  : (linked != nullptr ? 1 : 0));
        break;
    }
    case 1964: { // :5584 vcall +0x1F8 on vehicle or linked
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CVehicle* other = GetVehicle(P(1));
        void* target = vehicle
                           ? static_cast<void*>(vehicle)
                           : Field<void*>(other, 0x640);
        if (!target)
            break;
        VCall<void (*)(void*)>(target, 0x1F8);
        break;
    }
    case 1967: { // :5703 player weapon unique index
        CollectParameters(1);
        void* playerPed = Field<void*>(
            ext_players + static_cast<std::size_t>(P(0)) * 0x1D8, 0);
        void* weapon = Field<void*>(playerPed, 0x540);
        P(0) = CTheScripts::GetUniqueScriptThingIndex(
            Field<int32>(weapon, 0x4C), 8);
        StoreParameters(1);
        break;
    }
    case 1968: { // loaded shop name into script variable
        char name[16];
        std::strncpy(name, ext_shopLoaded, 8);
        MakeUpperCase(name);
        std::strncpy(
            reinterpret_cast<char*>(GetPointerToScriptVariable(2)),
            name, 8);
        break;
    }
    case 1969: { // :5737 beat info triple
        CollectParameters(1);
        void* info = reinterpret_cast<CAudioEngine*>(ext_audioEngine)
                         ->GetBeatInfo();
        if (!Field<int32>(info, 0xA0)) {
            P(0) = -1;
            P(1) = -1;
            P(2) = -1;
        } else if (P(0) != 0) {
            // Pair at (P(0) + 9 or 10) * 8 (TERAMATI).
            char* pair = static_cast<char*>(info) +
                         (P(0) + (P(0) < 0 ? 10 : 9)) * 8;
            P(0) = Field<int32>(pair, 0);
            P(1) = Field<int32>(pair, 4);
            P(2) = Field<int32>(info, 0xA8);
        } else {
            int32 a = Field<int32>(info, 0x50);
            int32 b = Field<int32>(info, 0xA8);
            int32 c = Field<int32>(info, 0x48);
            if (!a || !b || (a < 0 ? -a : a) <= (c < 0 ? -c : c)) {
                P(0) = a;
                P(1) = Field<int32>(info, 0x54);
                P(2) = b;
            } else {
                P(0) = c;
                P(1) = Field<int32>(info, 0x4C);
                P(2) = b - 1;
            }
        }
        StoreParameters(3);
        break;
    }
    case 1971: { // :5848 ped group default task allocator
        CollectParameters(2);
        int32 index = CTheScripts::GetActualScriptThingIndex(P(0), 8);
        if (static_cast<uint32>(index) > 7)
            break;
        void* intelligence =
            ext_pedGroups + static_cast<std::size_t>(index) * 0x4A0 +
            0x60;
        reinterpret_cast<CPedGroupIntelligence*>(intelligence)
            ->SetDefaultTaskAllocatorType(P(1));
        break;
    }
    case 1972: { // player ped weapon uint16 +0x48 bit 8 = P(1)==0
        CollectParameters(2);
        void* playerPed = Field<void*>(
            ext_players + static_cast<std::size_t>(P(0)) * 0x1D8, 0);
        void* weapon = Field<void*>(playerPed, 0x540);
        uint16& field = Field<uint16>(weapon, 0x48);
        field = P(1) ? (field & ~0x100) : (field | 0x100);
        break;
    }
    case 1979: // vehicle byte +0x509 = P(1)
        CollectParameters(2);
        Field<uint8>(VehicleAt(P(0)), 0x509) =
            static_cast<uint8>(P(1));
        break;
    case 1980: { // :5919 set char decision maker
        CollectParameters(2);
        int32 type = P(1) == -1
                         ? -1
                         : CTheScripts::GetActualScriptThingIndex(
                               P(1), 7);
        if (P(0) != -1) {
            void* intel = Field<void*>(PedAt(P(0)), 0x538);
            reinterpret_cast<CPedIntelligence*>(intel)
                ->SetPedDecisionMakerType(type);
            break;
        }
        char* task = static_cast<char*>(CTask::operator new(0x18));
        new (task) CTaskSimple();
        Field<int32>(task, 0x10) = type;
        Field<void*>(task, 0) = ext_setCharDecisionMakerVtable + 0x10;
        GivePedScriptedTask(-1, reinterpret_cast<CTask*>(task),
                            1980);
        break;
    }
    case 1981: // remove mission train
    case 1982: { // release mission train
        CollectParameters(1);
        if (P(0) < 0)
            break;
        CVehicle* vehicle = GetVehicle(P(0));
        if (!vehicle)
            break;
        if (commandId == 1981)
            CTrain::RemoveOneMissionTrain(
                reinterpret_cast<CTrain*>(vehicle));
        else
            CTrain::ReleaseOneMissionTrain(
                reinterpret_cast<CTrain*>(vehicle));
        break;
    }
    case 1983: // blip always display in zoom
        CollectParameters(2);
        CRadar::SetBlipAlwaysDisplayInZoom(
            P(0), static_cast<uint8>(P(1)));
        break;
    case 1984: // request vehicle recording file
        CollectParameters(1);
        CVehicleRecording::RequestRecordingFile(P(0));
        break;
    case 1985: // recording file loaded check
        CollectParameters(1);
        UpdateCompareFlag(
            CVehicleRecording::HasRecordingFileBeenLoaded(P(0)) & 1);
        break;
    case 1987: // object quaternion
        CollectParameters(1);
        StoreEntityQuaternion(ObjectAt(P(0)));
        StoreParameters(4);
        break;
    case 1988: // set object quaternion
        CollectParameters(5);
        SetEntityQuaternion(GetObject(P(0)));
        break;
    case 1989: // vehicle quaternion
        CollectParameters(1);
        StoreEntityQuaternion(VehicleAt(P(0)));
        StoreParameters(4);
        break;
    case 1990: // set vehicle quaternion
        CollectParameters(5);
        SetEntityQuaternion(GetVehicle(P(0)));
        break;
    case 1991: { // set train position
        CollectParameters(4);
        CVector pos(F(1), F(2), F(3));
        CTrain::SetNewTrainPosition(
            reinterpret_cast<CTrain*>(GetVehicle(P(0))), pos);
        break;
    }
    case 1993: { // :6049 go pick up entity task
        CollectParameters(2);
        CTaskComplexGoPickUpEntity* task =
            MakeTask<CTaskComplexGoPickUpEntity>(0x48, 
                reinterpret_cast<CEntity*>(GetObject(P(1))),
                static_cast<AssocGroupId>(0x51));
        GivePedScriptedTask(P(0), task, 1993);
        break;
    }
    case 1995: { // ped qword +0x58C bit 5 = P(1) == 0
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x58C);
        flags = P(1) ? (flags & ~0x20ULL) : (flags | 0x20ULL);
        break;
    }
    case 1996: // pad byte +0x12D = P(1) == 0
        CollectParameters(2);
        Field<uint8>(CPad::GetPad(P(0)), 0x12D) = P(1) == 0 ? 1 : 0;
        break;
    case 1997: { // :6119 go to point + slide sequence task
        CollectParameters(6);
        CVector pos(F(1), F(2), F(3));
        float heading = F(4) * 3.1415927f / 180.0f;
        float radius = F(5) < 0.0f ? 0.1f : F(5);
        CTaskComplexSequence* sequence = MakeTask<CTaskComplexSequence>(0x70);
        sequence->AddTask(MakeTask<CTaskComplexGoToPointAndStandStill>(0x38, 
            4, pos, ext_goToTargetRadius, ext_goToSlowDownDistance,
            false, false));
        sequence->AddTask(
            MakeTask<CTaskSimpleSlideToCoord>(0x90, pos, heading, radius));
        GivePedScriptedTask(P(0), sequence, 1997);
        break;
    }
    case 1977:
        return -1;
    default:
        if (commandId < 1900 || commandId > 1999)
            return -1;
        break;
    }
    return 0;
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script10free_anchor = 1; }
