// Script4Free — see Script4Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script4.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector). External
// classes are minimal declarations with exact signatures
// (mangling TERAMATI from PLT relocations); entity fields are
// reached by raw offset. Data globals use asm-labelled aliases
// with the original mangled names (GOT relocations TERAMATI);
// coordinator dedupe against the canonical headers.
#include "Script4Free.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <strings.h>

class CBox;
class CEntity;
class CObject;
class CPed;
class CVehicle;
class CTaskUtilityLineUpPedWithCar;
struct RpClump;
struct RwMatrixTag;
enum eBlipDisplay : int32;
enum eBlipType : int32;
enum ePedPieceTypes : int32;
enum ePedType : int32;
enum eSaveTypes : int32;
enum eWeaponType : int32;

class CEntity {
public:
    void UpdateRwFrame();
    float GetDistanceFromCentreOfMassToBaseOfModel();
};
class CPed {
public:
    static void* operator new(std::size_t size);
    void SetCharCreatedBy(uint8 createdBy);
    bool IsPlayer() const;
    bool OurPedCanSeeThisEntity(CEntity* entity, bool arg);
    void SetWeaponLockOnTarget(CEntity* entity);
};
class CVehicle {
public:
    static void* operator new(std::size_t size);
    int32 GetVehicleAppearance() const;
    bool CanBeDeleted() const;
    void SetVehicleCreatedBy(int32 createdBy, bool arg);
};
class CObject {
public:
    void SetObjectTargettable(uint8 targettable);
};
class CBuilding {
public:
    void ReplaceWithNewModel(int32 model);
};
class CCivilianPed {
public:
    CCivilianPed(ePedType type, uint32 model);
};
class CMonsterTruck {
public:
    CMonsterTruck(int32 model, uint8 createdBy);
};
class CQuadBike {
public:
    CQuadBike(int32 model, uint8 createdBy);
};
class CHeli {
public:
    CHeli(int32 model, uint8 createdBy);
};
class CPlane {
public:
    CPlane(int32 model, uint8 createdBy);
};
class CAutomobile {
public:
    CAutomobile(int32 model, uint8 createdBy, uint8 arg);
};
class CBike {
public:
    CBike(int32 model, uint8 createdBy);
};
class CBmx {
public:
    CBmx(int32 model, uint8 createdBy);
};
class CTrailer {
public:
    CTrailer(int32 model, uint8 createdBy);
};

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
};
class CTaskSimpleStandStill : public CTask {
public:
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 priority, bool arg);
};
class CTaskSimpleCarSetPedInAsDriver {
    char _raw[0x38]; // size TERAMATI in Script10Free MakeTask
public:
    CTaskSimpleCarSetPedInAsDriver(
        CVehicle* vehicle, CTaskUtilityLineUpPedWithCar* utility);
    ~CTaskSimpleCarSetPedInAsDriver();
    bool ProcessPed(CPed* ped);
};

class CEvent {};
class CEventDamage : public CEvent {
    char _raw[0x50]; // response at +0x40, byte at +0x4A
public:
    CEventDamage(CEntity* entity, uint32 time, eWeaponType weapon,
                 ePedPieceTypes piece, uint8 a, bool b, bool c);
    ~CEventDamage();
    bool AffectsPed(CPed* ped) const;
};
class CEventGroup {
public:
    CEvent* Add(CEvent& event, bool arg);
};
class CPedDamageResponse {};
class CPedDamageResponseCalculator {
public:
    CPedDamageResponseCalculator(const CEntity* entity, float damage,
                                 eWeaponType weapon,
                                 ePedPieceTypes piece, bool arg);
    ~CPedDamageResponseCalculator();
    void ComputeDamageResponse(CPed* ped,
                               CPedDamageResponse& response,
                               bool arg);
};
class CPedIntelligence {
public:
    void FlushImmediately(bool arg);
};
class CPedGroup {};
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed* ped);
};
class CPedGroupMembership {
public:
    bool IsFollower(const CPed* ped) const;
    void RemoveMember(CPed* ped);
};

class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
    void RemoveEntityFromList(int32 handle, uint8 type);
};
class CTheScripts {
public:
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
    static void RemoveThisPed(CPed* ped);
    static void RemoveScriptTextureDictionary();
    static bool IsPlayerOnAMission();
};
class CWorld {
public:
    static float FindGroundZForCoord(float x, float y);
    static void Add(CEntity* entity);
    static void RemoveReferencesToDeletedObject(CEntity* entity);
    static int32 FindPlayerSlotWithPedPointer(void* ped);
    static void StopAllLawEnforcersInTheirTracks();
    static void ClearCarsFromArea(float minX, float minY, float minZ,
                                  float maxX, float maxY, float maxZ);
    static void ClearExcitingStuffFromArea(const CVector& pos,
                                           float radius, uint8 arg);
    static void FindObjectsIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16 maxCount, CEntity** entities, bool a, bool b, bool c,
        bool d, bool e);
    static void FindMissionEntitiesIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16 maxCount, CEntity** entities, bool a, bool b, bool c);
    static void FindObjectsOfTypeInRange(
        uint32 model, const CVector& pos, float radius, bool arg,
        int16* count, int16 maxCount, CEntity** entities, bool a,
        bool b, bool c, bool d, bool e);
    static void FindLodOfTypeInRange(uint32 model,
                                     const CVector& pos, float radius,
                                     bool arg, int16* count,
                                     int16 maxCount,
                                     CEntity** entities);
    static void FindObjectsIntersectingAngledCollisionBox(
        const CBox& box, const class CMatrix& matrix,
        const CVector& pos, float minX, float minY, float maxX,
        float maxY, int16* count, int16 maxCount,
        CEntity** entities, bool a, bool b, bool c, bool d, bool e);
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void SetZoomValueFollowPedScript(int16 zoom);
    void SetZoomValueCamStringScript(int16 zoom);
    void SetCameraDirectlyBehindForFollowPed_CamOnAString();
    void SetCameraDirectlyInFrontForFollowPed_CamOnAString();
};
VALIDATE_SIZE(CCamera, 0xDB0);
class CCarCtrl {
public:
    static void SwitchVehicleToRealPhysics(CVehicle* vehicle);
    static void JoinCarWithRoadSystem(CVehicle* vehicle);
};
class CGarage {
public:
    void OpenThisGarage();
    void CloseThisGarage();
};
class CGarages {
public:
    static int16 FindGarageIndex(char* name);
    static bool IsGarageOpen(int16 garage);
    static bool IsGarageClosed(int16 garage);
};
class CGeneral {
public:
    static float GetATanOfXY(float x, float y);
};
class CHud {
public:
    static void SetHelpMessage(const char* label, uint16* text,
                               bool a, bool b, bool c, uint32 d);
};
class CMessages {
public:
    static void AddMessageJumpQWithString(uint16* text, uint32 time,
                                          uint16 style,
                                          uint16* string, bool brief);
    static void AddBigMessageWithNumber(uint16* text, uint32 time,
                                        uint16 style, int32 a, int32 b,
                                        int32 c, int32 d, int32 e,
                                        int32 f);
    static void AddToPreviousBriefArray(const char* label,
                                        uint16* text, int32 a,
                                        int32 b, int32 c, int32 d,
                                        int32 e, int32 f,
                                        uint16* string);
    static void ClearThisPrint(uint16* text);
    static void ClearThisBigPrint(uint16* text);
};
class COnscreenTimer {
public:
    void AddClock(uint32 var, char* label, bool arg);
    void AddCounter(uint32 var, uint16 arg, char* label,
                    uint16 style);
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
};
class CPickups {
public:
    static int32 GetActualPickupIndex(int32 pickup);
    static int32 GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* d);
};
class CPopulation {
public:
    static int32 ChooseCivilianOccupation(bool a, bool b, int32 c,
                                          int32 d, int32 e, bool f,
                                          bool g, bool h, char* i);
};
class CPhysical {
public:
    void AddToMovingList();
    void RemoveFromMovingList();
    static void PlacePhysicalRelativeToOtherPhysical(
        CPhysical* a, CPhysical* b, CVector offset);
};
class CRadar {
public:
    static int32 GetActualBlipArrayIndex(int32 blip);
    static int32 SetEntityBlip(eBlipType type, int32 entity,
                               uint32 a, eBlipDisplay display,
                               char* label);
    static void ChangeBlipScale(int32 blip, int32 scale);
};
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);
class CRubbish {
public:
    static void SetVisibility(bool visible);
};
class CSprite2d {
public:
    void SetTexture(char* name);
};
class CStuckCarCheck {
public:
    void AddCarToCheck(int32 car, float radius, uint32 time,
                       uint8 a, uint8 b, uint8 c, uint8 d, int8 e);
    void RemoveCarFromCheck(int32 car);
    bool HasCarBeenStuckForAWhile(int32 car);
};
class CStreaming {
public:
    static void LoadScene(const CVector& pos);
    static void LoadAllRequestedModels(bool arg);
};
class CText {
public:
    uint16* Get(const char* key);
};
class CTimer {
public:
    static void Suspend();
    static void Resume();
    static void Stop();
    static void Update();
};
class CTxdStore {
public:
    static int32 FindTxdSlot(const char* name);
    static int32 AddTxdSlot(const char* name, const char* type,
                            bool arg);
    static void LoadTxd(int32 slot, const char* path);
    static void AddRef(int32 slot);
    static void PushCurrentTxd();
    static void PopCurrentTxd();
    static void SetCurrentTxd(int32 slot, const char* name);
};
class C3dMarkers {
public:
    static void PlaceMarkerSet(unsigned long long id, uint16 type,
                               CVector& pos, float size, uint8 r,
                               uint8 g, uint8 b, uint8 a,
                               uint16 c, float d, int16 e);
};
class CAudioEngine {
public:
    void PreloadBeatTrack(int16 track);
    void PlayPreloadedBeatTrack(uint8 arg);
    void PreloadMissionAudio(uint8 slot, int32 sample);
    uint8 GetMissionAudioLoadingStatus(uint8 slot);
    void PlayLoadedMissionAudio(uint8 slot);
    bool IsMissionAudioSampleFinished(uint8 slot);
    void SetMissionAudioPosition(uint8 slot, CVector& pos);
};
class CExplosion {
public:
    static bool TestForExplosionInArea(int32 type, float minX,
                                       float maxX, float minY,
                                       float maxY, float minZ,
                                       float maxZ);
};
class CFireManager {
public:
    int16 StartScriptFire(const CVector& pos, CEntity* entity,
                          float size, uint8 a, int8 b, int32 c);
};
class CLoadedCarGroup {
public:
    int32 PickRandomCar(bool a, bool b);
};
struct CNodeAddress {
    uint32 value;
};
VALIDATE_SIZE(CNodeAddress, 0x4);
class CPathFind {
public:
    CNodeAddress FindNodeClosestToCoors(CVector pos, uint8 type,
                                        float radius, bool a, bool b,
                                        bool c, bool d, bool e);
    CVector FindNodeCoorsForScript(CNodeAddress node, bool* ok);
    float FindNodeOrientationForCarPlacement(CNodeAddress node);
};
class CPlaceable {
public:
    bool IsWithinArea(float minX, float minY, float maxX,
                      float maxY) const;
};
CVector operator*(const CMatrix& matrix, const CVector& vec);
class CSimpleTransform {
public:
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class MobileMenu {
public:
    void InitForSave();
};
class CWidgetHelpText {
public:
    bool IsStringQueued(uint16* text);
};

CPed* FindPlayerPed(int32 player);
char* FindPlayerWanted(int32 player);
void CorrectAspect(float& x, float& y, float& sizeX, float& sizeY);
void SaveGameForPause(eSaveTypes type, char* name);
void* RpAnimBlendClumpGetAssociation(RpClump* clump,
                                     const char* name);

// File-local in the original (0xA00274, constructed by
// _GLOBAL__sub_I_script4.cpp; see Script4Free.h).
static CRGBA COLMISSIONMARKER(255, 0, 0, 255);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern char ext_theCamera[] asm("TheCamera");
extern char ext_theText[] asm("TheText");
extern char ext_audioEngine[] asm("AudioEngine");
extern char ext_thePaths[] asm("ThePaths");
extern char ext_rsGlobal[] asm("RsGlobal"); // width +8, height +0xC
extern char ext_fireManager[] asm("gFireManager");
extern char ext_mobileMenu[] asm("gMobileMenu");
extern uint8 ext_playerPedVisible asm("gPlayerPedVisible");
extern int32 ext_isOddJob asm("IsOddJob");
extern int32 ext_missionReplaySetting asm("missionReplaySetting");

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
VALIDATE_OFFSET(PoolView, size, 0x10);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern uint8 ext_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern uint8 ext_processCutsceneOnly
    asm("_ZN6CWorld20bProcessCutsceneOnlyE");
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ext_onscnTimer[] asm("_ZN12CUserDisplay10OnscnTimerE");
extern char ext_garages[] asm("_ZN8CGarages8aGaragesE"); // stride 0xF4
extern uint8 ext_respraysAreFree
    asm("_ZN8CGarages15RespraysAreFreeE");
extern uint8 ext_introTextIsActiveHack
    asm("_ZN12CCutsceneMgr21IntroTextIsActiveHackE");
extern int32 ext_totalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern float ext_pedDensityMultiplier
    asm("_ZN11CPopulation20PedDensityMultiplierE");
extern char ext_appropriateLoadedCars[]
    asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
extern int32 ext_numRandomCars asm("_ZN8CCarCtrl13NumRandomCarsE");
extern uint8 ext_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");
extern uint16 ext_itemToFlash asm("_ZN4CHud13m_ItemToFlashE");
extern void* ext_widgets[] asm("_ZN15CTouchInterface10m_pWidgetsE");
extern uint32 ext_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint16 ext_numIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char ext_introTextLines[]
    asm("_ZN11CTheScripts14IntroTextLinesE"); // stride 0x44
extern uint16 ext_numIntroRectangles
    asm("_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE");
extern char ext_introRectangles[]
    asm("_ZN11CTheScripts15IntroRectanglesE"); // stride 0x3C
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern char ext_usedObjectArray[]
    asm("_ZN11CTheScripts15UsedObjectArrayE"); // stride 0x1C
extern char ext_stuckCars[] asm("_ZN11CTheScripts9StuckCarsE");
extern uint8 ext_addNextMessageToPreviousBriefs
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
extern char ext_scriptSphereArray[]
    asm("_ZN11CTheScripts17ScriptSphereArrayE"); // stride 0x18
extern void* ext_invisibilitySettingArray[]
    asm("_ZN11CTheScripts24InvisibilitySettingArrayE");
extern char ext_buildingSwapArray[]
    asm("_ZN11CTheScripts17BuildingSwapArrayE"); // stride 0x10
extern char ext_scriptSprites[]
    asm("_ZN11CTheScripts13ScriptSpritesE"); // element 0x8
extern CRunningScript* ext_pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
extern uint8 ext_miniGameInProgress
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
extern uint8 ext_displayNonMiniGameHelpMessages
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");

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
// Handle for a pool element pointer (pool.h:386): index from
// the byte distance / stride (magic-number division in the
// original, plain division here — same result for in-pool
// pointers, BELUM TERBUKTI for wild ones), generation byte in
// the low 8 bits.
int32 PoolHandle(PoolView* pool, const void* element,
                 int32 stride) {
    std::ptrdiff_t index =
        (static_cast<const uint8*>(element) - pool->objects) /
        stride;
    return pool->flags[index] |
           (static_cast<int32>(index) << 8);
}
// CWorld::Players[index] (stride 0x1D8).
char* PlayerInfo(int32 index) {
    return ext_players + static_cast<std::size_t>(index) * 0x1D8;
}
// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08).
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
}
// Bit set/clear in a 64-bit flag word at base+off, as the
// original's and/orr/csel sequences.
void SetBit64(void* base, std::size_t off, uint64 bit, bool on) {
    uint64& word = Field<uint64>(base, off);
    word = on ? (word | bit) : (word & ~bit);
}
// Bit set/clear in a byte at base+off.
void SetBit8(void* base, std::size_t off, uint8 bit, bool on) {
    uint8& byte = Field<uint8>(base, off);
    byte = on ? static_cast<uint8>(byte | bit)
              : static_cast<uint8>(byte & ~bit);
}
// Ground-adjusted z: at or below -100 the original replaces z
// with the ground height (plus a per-case lift applied by the
// caller where TERAMATI).
float GroundZ(float x, float y, float z) {
    return z <= -100.0f ? CWorld::FindGroundZForCoord(x, y) : z;
}
// Model index parameter: a negative value indexes
// UsedObjectArray[-value] (stride 0x1C, model at +0x18).
int32 ResolveModel(int32 model) {
    if (model < 0)
        return Field<int32>(ext_usedObjectArray +
                                static_cast<std::size_t>(-model) *
                                    0x1C,
                            0x18);
    return model;
}
// Current intro text line / rectangle (no bounds check in the
// original — quirk kept).
char* IntroLine() {
    return ext_introTextLines +
           static_cast<std::size_t>(ext_numIntroTextLines) * 0x44;
}
char* IntroRect() {
    return ext_introRectangles +
           static_cast<std::size_t>(ext_numIntroRectangles) * 0x3C;
}
// Inlined CTheScripts::RemoveFromInvisibilitySettingArray /
// AddToInvisibilitySettingArray shape (script4.cpp:6741..):
// 20 slots; both bail out when the entity byte +0x4A is set.
// Remove clears the matching slot; add stores into the first
// empty slot unless already present. The original loops are
// do-while over a uint16 index bounded by 0x13 (TERAMATI).
void RemoveFromInvisibilityArray(void* entity) {
    if (Field<uint8>(entity, 0x4A) != 0)
        return;
    uint16 i = 0;
    void* slot;
    do {
        slot = ext_invisibilitySettingArray[i];
        if (slot != entity)
            i++;
    } while (i <= 0x13 && slot != entity);
    if (slot != entity)
        return;
    ext_invisibilitySettingArray[i] = nullptr;
}
void AddToInvisibilityArray(void* entity) {
    if (Field<uint8>(entity, 0x4A) != 0)
        return;
    uint16 i = 0;
    void* slot;
    do {
        slot = ext_invisibilitySettingArray[i];
        if (slot != entity)
            i++;
    } while (i <= 0x13 && slot != entity);
    if (slot == entity)
        return;
    i = 0;
    do {
        slot = ext_invisibilitySettingArray[i];
        if (slot != nullptr)
            i++;
    } while (i <= 0x13 && slot != nullptr);
    if (slot != nullptr)
        return;
    ext_invisibilitySettingArray[i] = entity;
}
// Angled-box obstruction test shared by 845/846 (inlined
// twice in the original): transforms the model collision
// box's four x/y corners (box floats at modelInfo+0x30 ->
// {minX,minY,minZ,maxX,maxY,maxZ}, corners mix min/max z as
// TERAMATI) by `matrix`, takes the x/y bounds, and asks
// CWorld for intersecting objects. Returns the hit count.
int16 AngledBoxHits(void* entity, CMatrix& matrix,
                    const CVector& pos) {
    void* modelInfo = ext_modelInfoPtrs[Field<int16>(entity, 0x32)];
    const float* box = Field<const float*>(modelInfo, 0x30);
    CVector corners[4] = {
        {box[0], box[1], box[2]},
        {box[3], box[1], box[5]},
        {box[3], box[4], box[2]},
        {box[0], box[4], box[5]},
    };
    for (auto& corner : corners)
        corner = matrix * corner;
    float minX = corners[0].x, maxX = corners[0].x;
    float minY = corners[0].y, maxY = corners[0].y;
    for (int i = 1; i < 4; i++) {
        if (corners[i].x < minX)
            minX = corners[i].x;
        if (corners[i].x > maxX)
            maxX = corners[i].x;
        if (corners[i].y < minY)
            minY = corners[i].y;
        if (corners[i].y > maxY)
            maxY = corners[i].y;
    }
    int16 count = 0;
    CWorld::FindObjectsIntersectingAngledCollisionBox(
        *reinterpret_cast<const CBox*>(box), matrix, pos, minX,
        minY, maxX, maxY, &count, 2, nullptr, false, true, true,
        false, false);
    return count;
}

} // namespace

// 0x411F20, script4.cpp:100. Opcodes 801..899; no-case
// opcodes returning 0 untouched: 809, 812, 894, 899. All other
// no-case opcodes (and out-of-range ids, including 800)
// return 0xFF untouched. The stack CMatrix is constructed /
// destroyed on every path in the original (prologue zeroes
// its +0x40 field, epilogue calls ~CMatrix at 0x413E1C).
int8 CRunningScript::ProcessCommands800To899(int32 commandId) {
    CMatrix tmpMatrix;
    switch (commandId) {
    case 809:
    case 812:
    case 894:
    case 899:
        return 0;
    case 801: { // :260 damage event on ped
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        CPedDamageResponseCalculator calculator(
            nullptr, 1000.0f, static_cast<eWeaponType>(0x22),
            static_cast<ePedPieceTypes>(9), false);
        CEventDamage event(
            nullptr, ext_timerMs, static_cast<eWeaponType>(0x22),
            static_cast<ePedPieceTypes>(9), 0, false,
            (Field<uint64>(ped, 0x584) >> 8) & 1);
        if (event.AffectsPed(ped)) {
            calculator.ComputeDamageResponse(
                ped,
                *reinterpret_cast<CPedDamageResponse*>(
                    reinterpret_cast<uint8*>(&event) + 0x40),
                true);
        } else {
            Field<uint8>(&event, 0x4A) = 1;
        }
        reinterpret_cast<CEventGroup*>(
            static_cast<uint8*>(Field<void*>(ped, 0x538)) + 0xC8)
            ->Add(event, false);
        return 0;
    }
    case 803: // :302 vehicle byte +0x764 bit2
        CollectParameters(2);
        SetBit8(VehicleAt(P(0)), 0x764, 0x04, P(1) != 0);
        return 0;
    case 805: // :367 script fire on vehicle
    case 806: { // :386 script fire on ped
        CollectParameters(1);
        void* entity = commandId == 805
                           ? static_cast<void*>(GetVehicle(P(0)))
                           : static_cast<void*>(GetPed(P(0)));
        P(0) = reinterpret_cast<CFireManager*>(ext_fireManager)
                   ->StartScriptFire(PosRef(entity),
                                     static_cast<CEntity*>(entity),
                                     0.8f, 1, 0, 1);
        StoreParameters(1);
        return 0;
    }
    case 807: { // :405 find random car in area
        CollectParameters(5);
        int32 handle = -1;
        for (int32 i = ext_vehiclePool->size - 1; i >= 0; i--) {
            if (static_cast<int8>(ext_vehiclePool->flags[i]) < 0)
                continue;
            CVehicle* vehicle = reinterpret_cast<CVehicle*>(
                ext_vehiclePool->objects +
                static_cast<std::size_t>(i) * 0xC68);
            if (!vehicle)
                continue;
            if (vehicle->GetVehicleAppearance() != 1 &&
                vehicle->GetVehicleAppearance() != 2)
                continue;
            if (Field<uint8>(vehicle, 0x568) & 1)
                continue;
            if (P(4) != Field<int16>(vehicle, 0x32) && P(4) >= 0)
                continue;
            if (!vehicle->CanBeDeleted())
                continue;
            if (!reinterpret_cast<CPlaceable*>(vehicle)
                     ->IsWithinArea(F(0), F(1), F(2), F(3)))
                continue;
            handle = PoolHandle(ext_vehiclePool, vehicle, 0xC68);
            vehicle->SetVehicleCreatedBy(2, false);
            if (IsThisAMissionScript)
                reinterpret_cast<CMissionCleanup*>(
                    ext_missionCleanUp)
                    ->AddEntityToList(handle, 1);
            break;
        }
        P(0) = handle;
        StoreParameters(1);
        return 0;
    }
    case 810: { // :573 camera zoom by mode
        CollectParameters(1);
        uint16 mode = Field<uint16>(
            ext_theCamera +
                static_cast<std::size_t>(
                    Field<uint8>(ext_theCamera, 0x5F)) *
                    0x228,
            0x186);
        if (mode == 0x12)
            reinterpret_cast<CCamera*>(ext_theCamera)
                ->SetZoomValueCamStringScript(
                    static_cast<int16>(P(0)));
        else if (mode == 4)
            reinterpret_cast<CCamera*>(ext_theCamera)
                ->SetZoomValueFollowPedScript(
                    static_cast<int16>(P(0)));
        return 0;
    }
    case 811: { // :594 create pickup
        CollectParameters(6);
        int32 model = ResolveModel(P(0));
        float z = GroundZ(F(3), F(4), F(5));
        if (F(5) <= -100.0f)
            z += 0.5f;
        int32 peek = CollectNextParameterWithoutIncreasingPC();
        CPickups::GetActualPickupIndex(peek);
        P(0) = CPickups::GenerateNewOne(
            CVector(F(3), F(4), z), static_cast<uint32>(model),
            static_cast<uint8>(P(1)), static_cast<uint32>(P(2)), 0,
            false, nullptr);
        StoreParameters(1);
        return 0;
    }
    case 816: // :730 player byte +0x188
        CollectParameters(2);
        Field<uint8>(PlayerInfo(P(0)), 0x188) = P(1) != 0;
        return 0;
    case 817: // :754 player byte +0x189
        CollectParameters(2);
        Field<uint8>(PlayerInfo(P(0)), 0x189) = P(1) != 0;
        return 0;
    case 818: // :778 ped flag word +0x584 bit18
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 0x40000, P(1) != 0);
        return 0;
    case 821: // :853
        CollectParameters(1);
        ext_respraysAreFree = P(0) != 0;
        return 0;
    case 823: { // :895 ped visibility flag +0x28 bit7
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (ped == FindPlayerPed(-1))
            ext_playerPedVisible = P(1) != 0;
        SetBit64(ped, 0x28, 0x80, P(1) != 0);
        return 0;
    }
    case 824: // :925 vehicle flag word +0x28 bit7
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x28, 0x80, P(1) != 0);
        return 0;
    case 825: { // :949 objects intersecting cube?
        CollectParameters(11);
        CVector min(std::fmin(F(0), F(3)), std::fmin(F(1), F(4)),
                    std::fmin(F(2), F(5)));
        CVector max(std::fmax(F(0), F(3)), std::fmax(F(1), F(4)),
                    std::fmax(F(2), F(5)));
        int16 count = 0;
        CWorld::FindObjectsIntersectingCube(
            min, max, &count, 2, nullptr, P(6) != 0, P(7) != 0,
            P(8) != 0, P(9) != 0, P(10) != 0);
        UpdateCompareFlag(count > 0);
        return 0;
    }
    case 830: { // :1064 intro text line
        if (ext_numIntroTextLines > 0x5F)
            return 0;
        CollectParameters(2);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        if (strcasecmp(label, "SH_BCK") == 0)
            return 0;
        if (strcasecmp(label, "LOAD_01") == 0 &&
            !ext_introTextIsActiveHack)
            ext_introTextIsActiveHack = 1;
        // Return value discarded in the original (quirk,
        // TERAMATI).
        reinterpret_cast<CText*>(ext_theText)->Get(label);
        float x = F(0);
        float y = F(1);
        float sizeX = 1.0f;
        float sizeY = 1.0f;
        CorrectAspect(x, y, sizeX, sizeY);
        char* line = IntroLine();
        Field<float>(line, 0x2C) =
            x / (static_cast<float>(Field<int32>(ext_rsGlobal, 8)) /
                 640.0f);
        Field<float>(line, 0x30) =
            y / (static_cast<float>(Field<int32>(ext_rsGlobal, 0xC)) /
                 448.0f);
        std::strncpy(line + 0x34, label, 8);
        Field<int64>(line, 0x3C) = -1;
        ext_numIntroTextLines++;
        return 0;
    }
    case 831: // :1110 line +0x00/+0x04
        CollectParameters(2);
        Field<int32>(IntroLine(), 0x00) = P(0);
        Field<int32>(IntroLine(), 0x04) = P(1);
        return 0;
    case 832: { // :1120 line colour +0x08
        CollectParameters(4);
        CRGBA colour(static_cast<uint8>(P(0)),
                     static_cast<uint8>(P(1)),
                     static_cast<uint8>(P(2)),
                     static_cast<uint8>(P(3)));
        std::memcpy(IntroLine() + 0x08, &colour, 4);
        return 0;
    }
    case 833: // :1137 line byte +0x0C
        CollectParameters(1);
        Field<uint8>(IntroLine(), 0x0C) = P(0) != 0;
        return 0;
    case 834: // :1157 line byte +0x0D
        CollectParameters(1);
        Field<uint8>(IntroLine(), 0x0D) = P(0) != 0;
        return 0;
    case 835: // :1177 line int +0x10
        CollectParameters(1);
        Field<int32>(IntroLine(), 0x10) = P(0);
        return 0;
    case 836: // :1189 line int +0x14
        CollectParameters(1);
        Field<int32>(IntroLine(), 0x14) = P(0);
        return 0;
    case 837: // :1201 line byte +0x0E
        CollectParameters(1);
        Field<uint8>(IntroLine(), 0x0E) = P(0) != 0;
        return 0;
    case 840: // :1260 line byte +0x1C
        CollectParameters(1);
        Field<uint8>(IntroLine(), 0x1C) = P(0) != 0;
        return 0;
    case 841: // :1280 line int +0x28
        CollectParameters(1);
        Field<int32>(IntroLine(), 0x28) = P(0);
        return 0;
    case 845: { // :1321 rotate object towards heading
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        void* mat = Field<void*>(object, 0x18);
        float heading;
        if (mat)
            heading = std::atan2(-Field<float>(mat, 0x10),
                                 Field<float>(mat, 0x14));
        else
            heading = Field<float>(object, 0x14);
        float degrees = heading * 180.0f / 3.1415927410125732f;
        if (degrees < 0.0f)
            degrees += 360.0f;
        float target = F(1);
        if (degrees == target) {
            UpdateCompareFlag(1);
            return 0;
        }
        float step = F(2);
        float diffA = target - degrees;
        if (diffA < 0.0f)
            diffA += 360.0f;
        float diffB = degrees - target;
        if (diffB < 0.0f)
            diffB += 360.0f;
        float newDegrees;
        if (diffA < diffB)
            newDegrees = diffA < step ? target : degrees + step;
        else
            newDegrees = diffB < step ? target : degrees - step;
        float radians = newDegrees * 3.1415927410125732f / 180.0f;
        if (P(3) != 0) {
            CVector pos = PosRef(object);
            tmpMatrix.SetRotateZ(radians);
            Field<CVector>(&tmpMatrix, 0x30).x += pos.x;
            Field<CVector>(&tmpMatrix, 0x30).y += pos.y;
            Field<CVector>(&tmpMatrix, 0x30).z += pos.z;
            if (AngledBoxHits(object, tmpMatrix, pos) > 0) {
                UpdateCompareFlag(1);
                return 0;
            }
            mat = Field<void*>(object, 0x18);
        }
        if (mat)
            reinterpret_cast<CMatrix*>(mat)->SetRotateZOnly(radians);
        else
            Field<float>(object, 0x14) = radians;
        void* rwObject = Field<void*>(object, 0x20);
        if (rwObject) {
            void* rwMatrix =
                static_cast<uint8*>(Field<void*>(rwObject, 0x08)) +
                0x20;
            if (mat)
                reinterpret_cast<CMatrix*>(mat)->UpdateRwMatrix(
                    static_cast<RwMatrixTag*>(rwMatrix));
            else
                reinterpret_cast<CSimpleTransform*>(
                    static_cast<uint8*>(static_cast<void*>(object)) +
                    0x08)
                    ->UpdateRwMatrix(
                        static_cast<RwMatrixTag*>(rwMatrix));
        }
        reinterpret_cast<CEntity*>(object)->UpdateRwFrame();
        UpdateCompareFlag(newDegrees == target);
        return 0;
    }
    case 846: { // :1464 move object towards point
        CollectParameters(8);
        CObject* object = GetObject(P(0));
        CVector pos = PosRef(object);
        CVector target(F(1), F(2), F(3));
        if (pos.x == target.x && pos.y == target.y &&
            pos.z == target.z) {
            UpdateCompareFlag(1);
            return 0;
        }
        auto approach = [](float current, float goal, float speed) {
            float diff = current - goal;
            if (diff < 0.0f)
                return speed >= -diff ? goal : current + speed;
            return diff <= speed ? goal : current - speed;
        };
        CVector newPos(approach(pos.x, target.x, F(4)),
                       approach(pos.y, target.y, F(5)),
                       approach(pos.z, target.z, F(6)));
        bool reached = newPos.x == target.x &&
                       newPos.y == target.y &&
                       newPos.z == target.z;
        if (P(7) != 0) {
            tmpMatrix = *Field<CMatrix*>(object, 0x18);
            Field<CVector>(&tmpMatrix, 0x30) = newPos;
            if (AngledBoxHits(object, tmpMatrix, newPos) > 0) {
                UpdateCompareFlag(1);
                return 0;
            }
        }
        // Virtual SetPosn(newPos, false): vtable +0x78
        // (TERAMATI; name INFERENSI).
        using SetPosnFn = void (*)(void*, float, float, float, bool);
        void* vtable = Field<void*>(object, 0);
        reinterpret_cast<SetPosnFn>(Field<void*>(vtable, 0x78))(
            object, newPos.x, newPos.y, newPos.z, false);
        UpdateCompareFlag(reached);
        return 0;
    }
    case 847: { // :1664 remove ped from mission
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (ped && Field<uint8>(ped, 0x548) == 2) {
            if ((Field<uint8>(ped, 0x585) & 1) &&
                Field<void*>(ped, 0x708) != nullptr) {
                CTheScripts::RemoveThisPed(ped);
            } else {
                ped->SetCharCreatedBy(1);
                CPedGroup* group = CPedGroups::GetPedsGroup(ped);
                if (group) {
                    auto* membership =
                        reinterpret_cast<CPedGroupMembership*>(
                            reinterpret_cast<uint8*>(group) + 0x10);
                    if (membership->IsFollower(ped))
                        membership->RemoveMember(ped);
                }
                ext_totalMissionPeds--;
                Field<uint64>(ped, 0x584) |= 0x800000000ULL;
                CWorld::RemoveReferencesToDeletedObject(
                    reinterpret_cast<CEntity*>(ped));
            }
        }
        // Runs even for an invalid ped (quirk, TERAMATI).
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->RemoveEntityFromList(P(0), 2);
        return 0;
    }
    case 848: { // :1752 ped flag words +0x584 bit21
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        SetBit64(ped, 0x584, 0x200000, P(1) != 0);
        // +0x58C rewritten unchanged in the original (stp).
        Field<uint64>(ped, 0x58C) = Field<uint64>(ped, 0x58C);
        return 0;
    }
    case 854: // :1859 explosion in area?
        CollectParameters(7);
        UpdateCompareFlag(CExplosion::TestForExplosionInArea(
                              P(0), std::fmin(F(1), F(4)),
                              std::fmax(F(1), F(4)),
                              std::fmin(F(2), F(5)),
                              std::fmax(F(2), F(5)),
                              std::fmin(F(3), F(6)),
                              std::fmax(F(3), F(6))) &
                          1);
        return 0;
    case 860: // :2016 place object relative to vehicle
        CollectParameters(5);
        CPhysical::PlacePhysicalRelativeToOtherPhysical(
            reinterpret_cast<CPhysical*>(GetVehicle(P(1))),
            reinterpret_cast<CPhysical*>(GetObject(P(0))),
            CVector(F(2), F(3), F(4)));
        return 0;
    case 861: { // :2041 object targettable
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        if (P(1) != 0) {
            object->SetObjectTargettable(1);
            return 0;
        }
        CPed* playerPed = Field<CPed*>(PlayerInfo(ext_playerInFocus),
                                       0);
        object->SetObjectTargettable(0);
        if (Field<void*>(playerPed, 0x8E0) ==
            static_cast<void*>(object))
            playerPed->SetWeaponLockOnTarget(nullptr);
        return 0;
    }
    case 863: { // :2091 add ped health
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        float& health = Field<float>(ped, 0x6B4);
        health += static_cast<float>(P(1));
        float maxHealth = 100.0f;
        if (ped->IsPlayer()) {
            int32 slot = CWorld::FindPlayerSlotWithPedPointer(ped);
            maxHealth = static_cast<float>(
                Field<uint8>(PlayerInfo(slot), 0x18C));
        }
        health = std::fmax(std::fmin(health, maxHealth), 0.0f);
        return 0;
    }
    case 864: // :2119 open garage
    case 865: { // :2134 close garage
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int16 garage = CGarages::FindGarageIndex(label);
        if (garage >= 0) {
            auto* entry = reinterpret_cast<CGarage*>(
                ext_garages + static_cast<std::size_t>(garage) * 0xF4);
            if (commandId == 864)
                entry->OpenThisGarage();
            else
                entry->CloseThisGarage();
        }
        return 0;
    }
    case 866: { // :2148 warp ped to point
        CollectParameters(4);
        CPed* ped = GetPed(P(0));
        CVector pos(F(1), F(2), GroundZ(F(1), F(2), F(3)));
        reinterpret_cast<CPedIntelligence*>(
            Field<void*>(ped, 0x538))
            ->FlushImmediately(true);
        pos.z += reinterpret_cast<CEntity*>(ped)
                     ->GetDistanceFromCentreOfMassToBaseOfModel();
        // Virtual SetPosn(pos, false): vtable +0x78.
        using SetPosnFn = void (*)(void*, float, float, float, bool);
        void* vtable = Field<void*>(ped, 0);
        reinterpret_cast<SetPosnFn>(Field<void*>(vtable, 0x78))(
            ped, pos.x, pos.y, pos.z, false);
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(ped));
        return 0;
    }
    case 867: { // :2206 set building visibility by model
        CollectParameters(6);
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)));
        int32 model = ResolveModel(P(4));
        CEntity* entities[16];
        int16 count = 0;
        CWorld::FindObjectsOfTypeInRange(
            static_cast<uint32>(model), pos, F(3), true, &count, 16,
            entities, true, false, false, true, true);
        if (count == 0)
            CWorld::FindLodOfTypeInRange(
                static_cast<uint32>(model), pos, F(3), true, &count,
                16, entities);
        if (count < 1)
            return 0;
        void* closest = nullptr;
        float best = F(3) + F(3);
        for (uint16 i = 0; i < static_cast<uint16>(count); i++) {
            const CVector& entityPos = PosRef(entities[i]);
            float dx = entityPos.x - pos.x;
            float dy = entityPos.y - pos.y;
            float dz = entityPos.z - pos.z;
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (dist < best)
                closest = entities[i];
            best = std::fmin(dist, best);
        }
        if (!closest)
            return 0;
        if (P(5) != 0) {
            Field<uint64>(closest, 0x28) |= 0x81;
            RemoveFromInvisibilityArray(closest);
        } else {
            Field<uint64>(closest, 0x28) &= ~0x81ULL;
            AddToInvisibilityArray(closest);
        }
        return 0;
    }
    case 868: // :2296 ped can see ped?
        CollectParameters(2);
        UpdateCompareFlag(
            GetPed(P(0))
                ->OurPedCanSeeThisEntity(
                    reinterpret_cast<CEntity*>(GetPed(P(1))), true) &
            1);
        return 0;
    case 870: // :2396 object flag word +0x28 bits 7/9
        CollectParameters(1);
        UpdateCompareFlag(
            (Field<uint64>(ObjectAt(P(0)), 0x28) & 0x280) != 0x80);
        return 0;
    case 874: { // :2548 put ped in vehicle as driver
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        reinterpret_cast<CPedIntelligence*>(
            Field<void*>(ped, 0x538))
            ->FlushImmediately(false);
        CTaskSimpleCarSetPedInAsDriver task(vehicle, nullptr);
        Field<uint8>(&task, 0x30) = 1;
        task.ProcessPed(ped);
        return 0;
    }
    case 877: { // :2610 big message with number
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = reinterpret_cast<CText*>(ext_theText)->Get(label);
        CollectParameters(4);
        CMessages::AddBigMessageWithNumber(
            text, static_cast<uint32>(P(2)),
            static_cast<uint16>(P(3) + 0xFFFF), P(0), P(1), -1, -1,
            -1, -1);
        return 0;
    }
    case 883: // :2746
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->SetCameraDirectlyBehindForFollowPed_CamOnAString();
        return 0;
    case 886: { // :2807 create random civilian ped
        CollectParameters(3);
        int32 pedType = 6;
        int32 model = 0;
        void* modelField = nullptr;
        uint16 attempts = 0;
        do {
            model = CPopulation::ChooseCivilianOccupation(
                false, false, -1, -1, -1, false, false, false,
                nullptr);
            void* modelInfo = ext_modelInfoPtrs[model];
            modelField = Field<void*>(modelInfo, 0x40);
            if (modelField)
                pedType = Field<int32>(modelInfo, 0x54);
            attempts++;
        } while (attempts <= 4 && (pedType & ~1) != 4);
        if (!modelField) {
            model = 7;
            pedType = Field<int32>(ext_modelInfoPtrs[7], 0x54);
        }
        auto* ped = new (CPed::operator new(0x988))
            CCivilianPed(static_cast<ePedType>(pedType),
                         static_cast<uint32>(model));
        auto* task = new (CTask::operator new(0x28))
            CTaskSimpleStandStill(999999, true, false, 8.0f);
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(Field<void*>(ped, 0x538)) + 8)
            ->SetTask(task, 4, false);
        reinterpret_cast<CPed*>(ped)->SetCharCreatedBy(2);
        Field<uint64>(ped, 0x584) &= ~0x80000000ULL;
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)) + 1.0f);
        void* mat = Field<void*>(ped, 0x18);
        if (mat) {
            Field<CVector>(mat, 0x30) = pos;
            CVector saved = Field<CVector>(mat, 0x30);
            reinterpret_cast<CMatrix*>(mat)->SetRotate(0.0f, 0.0f,
                                                       0.0f);
            Field<CVector>(mat, 0x30).x += saved.x;
            Field<CVector>(mat, 0x30).y += saved.y;
            Field<CVector>(mat, 0x30).z += saved.z;
        } else {
            Field<CVector>(ped, 0x08) = pos;
            Field<float>(ped, 0x14) = 0.0f;
        }
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(ped));
        if (IsThisAMissionScript)
            Field<uint64>(ped, 0x28) |= 0x40000;
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        ext_totalMissionPeds++;
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->AddEntityToList(P(0), 2);
        return 0;
    }
    case 897: { // :3233 object velocity +0x68, scaled by 1/50
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        Field<float>(object, 0x68) = F(1) / 50.0f;
        Field<float>(object, 0x6C) = F(2) / 50.0f;
        Field<float>(object, 0x70) = F(3) / 50.0f;
        return 0;
    }
    case 898: // :3260 object flag word +0x28 bit0
        CollectParameters(2);
        SetBit64(ObjectAt(P(0)), 0x28, 0x01, P(1) != 0);
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// 0x413EF8, script4.cpp:3313. Opcodes 900..999; no-case
// opcodes returning 0 untouched: 937, 980, 986, 991, 993. All
// other no-case opcodes (and out-of-range ids) return 0xFF
// untouched.
int8 CRunningScript::ProcessCommands900To999(int32 commandId) {
    switch (commandId) {
    case 937:
    case 980:
    case 986:
    case 991:
    case 993:
        return 0;
    case 900: { // :3477 message with string
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_theText)->Get(label);
        ReadTextLabelFromScript(label, 8);
        uint16* string =
            reinterpret_cast<CText*>(ext_theText)->Get(label);
        CollectParameters(2);
        CMessages::AddMessageJumpQWithString(
            text, static_cast<uint32>(P(0)),
            static_cast<uint16>(P(1)), string,
            ext_addNextMessageToPreviousBriefs != 0);
        ext_addNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 906: { // :3772 mission entities in cube?
        CollectParameters(6);
        CVector min(std::fmin(F(0) - F(3), F(0) + F(3)),
                    std::fmin(F(1) - F(4), F(1) + F(4)),
                    std::fmin(F(2) - F(5), F(2) + F(5)));
        CVector max(std::fmax(F(0) - F(3), F(0) + F(3)),
                    std::fmax(F(1) - F(4), F(1) + F(4)),
                    std::fmax(F(2) - F(5), F(2) + F(5)));
        int16 count = 0;
        CWorld::FindMissionEntitiesIntersectingCube(
            min, max, &count, 2, nullptr, true, true, true);
        UpdateCompareFlag(count > 0);
        return 0;
    }
    case 907: // :3835
        CTimer::Suspend();
        CStreaming::LoadAllRequestedModels(false);
        CTimer::Resume();
        return 0;
    case 908: { // :3844 object velocity +0x68, += param/50
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        Field<float>(object, 0x68) += F(1) / 50.0f;
        Field<float>(object, 0x6C) += F(2) / 50.0f;
        Field<float>(object, 0x70) += F(3) / 50.0f;
        return 0;
    }
    case 909: // :3875 intro rectangle (type 4)
    case 910: { // :3932 intro rectangle (type 3)
        CollectParameters(commandId == 909 ? 9 : 8);
        if (commandId == 909 &&
            Field<uint8>(CPad::GetPad(0), 0x122) != 0)
            return 0;
        int32 base = commandId == 909 ? 1 : 0;
        float x = F(base);
        float y = F(base + 1);
        float sizeX = F(base + 3) * 0.5f;
        float sizeY = F(base + 2) * 0.5f;
        CorrectAspect(x, y, sizeX, sizeY);
        char* rect = IntroRect();
        Field<int32>(rect, 0x00) = commandId == 909 ? 4 : 3;
        Field<uint16>(rect, 0x06) =
            commandId == 909
                ? static_cast<uint16>(P(0) + 0xFFFF)
                : static_cast<uint16>(0xFFFF);
        Field<float>(rect, 0x08) = x - sizeX;
        Field<float>(rect, 0x0C) = y - sizeY;
        Field<float>(rect, 0x10) = x + sizeX;
        Field<float>(rect, 0x14) = y + sizeY;
        Field<int32>(rect, 0x18) = 0;
        int32 colourBase = commandId == 909 ? 5 : 4;
        CRGBA colour(static_cast<uint8>(P(colourBase)),
                     static_cast<uint8>(P(colourBase + 1)),
                     static_cast<uint8>(P(colourBase + 2)),
                     static_cast<uint8>(P(colourBase + 3)));
        std::memcpy(IntroRect() + 0x1C, &colour, 4);
        Field<uint8>(IntroRect(), 0x20) = 0;
        ext_numIntroRectangles++;
        return 0;
    }
    case 911: { // :3977 load script sprite texture
        CollectParameters(1);
        char label[24];
        ReadTextLabelFromScript(label, 15);
        for (int i = 0; i < 15; i++)
            if (label[i] >= 'A' && label[i] <= 'Z')
                label[i] += 0x20;
        int32 slot = CTxdStore::FindTxdSlot("script");
        CTxdStore::PushCurrentTxd();
        CTxdStore::SetCurrentTxd(slot, nullptr);
        reinterpret_cast<CSprite2d*>(ext_scriptSprites +
                                     static_cast<std::size_t>(
                                         P(0) - 1) *
                                         8)
            ->SetTexture(label);
        CTxdStore::PopCurrentTxd();
        return 0;
    }
    case 912: { // :4023 load script txd
        char label[16];
        ReadTextLabelFromScript(label, 8);
        char path[32];
        std::memcpy(path, "models\\txd\\", 11);
        std::strncpy(path + 11, label, 8);
        std::strcpy(path + std::strlen(path), ".txd");
        int32 slot = CTxdStore::FindTxdSlot("script");
        if (slot == -1)
            slot = CTxdStore::AddTxdSlot("script", "txd", false);
        CTxdStore::LoadTxd(slot, path);
        CTxdStore::AddRef(slot);
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->AddEntityToList(1, 13);
        return 0;
    }
    case 913: // :4053
        CTheScripts::RemoveScriptTextureDictionary();
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->RemoveEntityFromList(1, 13);
        return 0;
    case 914: { // :4080 object moving-list toggle
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        uint64 flags = Field<uint64>(object, 0x28);
        // Virtual call vtable +0x28(object, bool) (TERAMATI;
        // name BELUM TERBUKTI).
        using Fn = void (*)(void*, bool);
        auto call = [object](bool arg) {
            void* vtable = Field<void*>(object, 0);
            reinterpret_cast<Fn>(Field<void*>(vtable, 0x28))(object,
                                                             arg);
        };
        if (P(1) != 0) {
            if (!(flags & 4))
                return 0;
            call(false);
            reinterpret_cast<CPhysical*>(object)->AddToMovingList();
        } else {
            if (flags & 4)
                return 0;
            call(true);
            reinterpret_cast<CPhysical*>(object)
                ->RemoveFromMovingList();
        }
        return 0;
    }
    case 915: { // :4112 set anim association field +0x3C
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[32];
        ReadTextLabelFromScript(label, 24);
        void* association = RpAnimBlendClumpGetAssociation(
            Field<RpClump*>(ped, 0x20), label);
        CollectParameters(1);
        if (association)
            Field<int32>(association, 0x3C) = P(0);
        return 0;
    }
    case 916: // :4139 play beat track
        CollectParameters(1);
        if (static_cast<uint32>(P(0) - 1) > 1)
            return 0;
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->PreloadBeatTrack(static_cast<int16>(P(0) + 10));
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->PlayPreloadedBeatTrack(1);
        return 0;
    case 917: { // :4159 clear exciting stuff
        CollectParameters(5);
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)));
        CWorld::ClearExcitingStuffFromArea(
            pos, F(3), static_cast<uint8>(P(4)));
        return 0;
    }
    case 918: // :4181 onscreen timer byte +0x151
        CollectParameters(1);
        Field<uint8>(ext_onscnTimer, 0x151) = P(0) != 0;
        return 0;
    case 919: // :4199 vehicle flag word +0x568 bit47
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 0x800000000000ULL,
                 P(1) != 0);
        return 0;
    case 924: { // :4288 vehicle byte bit2, offset by type
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 type = Field<int32>(vehicle, 0x734);
        if (type == 9)
            SetBit8(vehicle, 0x800, 0x04, P(1) != 0);
        else if (type == 0)
            SetBit8(vehicle, 0xA84, 0x04, P(1) != 0);
        return 0;
    }
    case 926: // :4332 ped flag word +0x584 bit29
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 0x20000000, P(1) != 0);
        return 0;
    case 927: { // :4355 point vehicle at point
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(0));
        const CVector& pos = PosRef(vehicle);
        float angle =
            CGeneral::GetATanOfXY(pos.x - F(1), pos.y - F(2)) +
            1.5707963705062866f;
        if (angle > 6.2831854820251465f)
            angle -= 6.2831854820251465f;
        void* mat = Field<void*>(vehicle, 0x18);
        if (mat)
            reinterpret_cast<CMatrix*>(mat)->SetRotateZOnly(angle);
        else
            Field<float>(vehicle, 0x14) = angle;
        return 0;
    }
    case 929: { // :4406 place mission marker
        CollectParameters(4);
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)));
        C3dMarkers::PlaceMarkerSet(
            static_cast<unsigned long long>(
                reinterpret_cast<uintptr_t>(PCPointer) +
                reinterpret_cast<uintptr_t>(this)),
            1, pos, F(3), COLMISSIONMARKER.r, COLMISSIONMARKER.g,
            COLMISSIONMARKER.b, 0xE4, 0x800, 0.1f, 0);
        return 0;
    }
    case 930: { // :4436 vehicle byte +0x5A created-by field
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8 byte = Field<uint8>(vehicle, 0x5A);
        if ((byte & 0xF8) == 0x10 && P(1) != 2) {
            CCarCtrl::SwitchVehicleToRealPhysics(vehicle);
            byte = Field<uint8>(vehicle, 0x5A);
        }
        Field<uint8>(vehicle, 0x5A) =
            static_cast<uint8>((byte & 0x07) | (P(1) << 3));
        return 0;
    }
    case 931: // :4458 ped int +0x720 not in {5, 22}?
        CollectParameters(1);
        UpdateCompareFlag(Field<int32>(PedAt(P(0)), 0x720) != 5 &&
                          Field<int32>(PedAt(P(0)), 0x720) != 0x16);
        return 0;
    case 932: { // :4487 set script name / odd-job save
        char label[16];
        ReadTextLabelFromScript(label, 8);
        for (int i = 0; i < 8; i++)
            if (label[i] >= 'A' && label[i] <= 'Z')
                label[i] += 0x20;
        std::strncpy(ScriptName, label, 8);
        static const char* const oddJobs[] = {
            "copcar", "ambulan", "firetru", "stunt",  "ram_2p",
            "bike_2p", "cars_2p", "heli_2p", "peds_2p",
        };
        for (const char* name : oddJobs)
            if (std::strcmp(ScriptName, name) == 0) {
                ext_isOddJob = 1;
                break;
            }
        if (!IsThisAMissionScript || bIsThisAStreamedScript)
            return 0;
        if (!CTheScripts::IsPlayerOnAMission() || ext_isOddJob)
            return 0;
        ext_missionReplaySetting = 1;
        SaveGameForPause(static_cast<eSaveTypes>(5), ScriptName);
        return 0;
    }
    case 935: // :3471 collect only
    case 936:
        CollectParameters(1);
        return 0;
    case 938: // :4627 collect only
        CollectParameters(3);
        return 0;
    case 939: // :4646 vehicle flag word +0x568 bit15
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 0x8000, P(1) != 0);
        return 0;
    case 941: // :4681
        CollectParameters(1);
        CRubbish::SetVisibility(P(0) != 0);
        return 0;
    case 943: // :4700 streaming disable flag (inverted)
        CollectParameters(1);
        ext_disableStreaming = P(0) == 0;
        return 0;
    case 944: // :4719 garage open?
    case 945: { // :4741 garage closed?
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int16 garage = CGarages::FindGarageIndex(label);
        if (garage < 0) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag(
            (commandId == 944 ? CGarages::IsGarageOpen(garage)
                              : CGarages::IsGarageClosed(garage)) &
            1);
        return 0;
    }
    case 950: { // :4812 swap building model by type
        CollectParameters(6);
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)));
        int32 oldModel = ResolveModel(P(4));
        int32 newModel = ResolveModel(P(5));
        CEntity* entities[16];
        int16 count = 0;
        CWorld::FindObjectsOfTypeInRange(
            static_cast<uint32>(oldModel), pos, F(3), true, &count,
            16, entities, true, false, false, false, false);
        if (count < 1)
            return 0;
        void* closest = nullptr;
        float best = F(3) + F(3);
        for (uint16 i = 0; i < static_cast<uint16>(count); i++) {
            const CVector& entityPos = PosRef(entities[i]);
            float dx = entityPos.x - pos.x;
            float dy = entityPos.y - pos.y;
            float dz = entityPos.z - pos.z;
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (dist < best)
                closest = entities[i];
            best = std::fmin(dist, best);
        }
        if (!closest)
            return 0;
        reinterpret_cast<CBuilding*>(closest)
            ->ReplaceWithNewModel(newModel);
        if (Field<uint8>(closest, 0x4A) != 0)
            return 0;
        // Inlined AddToBuildingSwapArray (script4.cpp:6663..):
        // 25 entries of {entity, newModel, oldModel}.
        uint16 i = 0;
        void* slotEntity;
        do {
            slotEntity = Field<void*>(
                ext_buildingSwapArray +
                    static_cast<std::size_t>(i) * 0x10,
                0);
            if (slotEntity != closest)
                i++;
        } while (i <= 0x18 && slotEntity != closest);
        if (slotEntity == closest) {
            char* entry = ext_buildingSwapArray +
                          static_cast<std::size_t>(i) * 0x10;
            if (Field<int32>(entry, 0x0C) != newModel) {
                Field<int32>(entry, 0x08) = newModel;
            } else {
                Field<void*>(entry, 0x00) = nullptr;
                Field<int32>(entry, 0x08) = -1;
                Field<int32>(entry, 0x0C) = -1;
            }
            return 0;
        }
        i = 0;
        do {
            slotEntity = Field<void*>(
                ext_buildingSwapArray +
                    static_cast<std::size_t>(i) * 0x10,
                0);
            if (slotEntity != nullptr)
                i++;
        } while (i <= 0x18 && slotEntity != nullptr);
        if (slotEntity != nullptr)
            return 0;
        char* entry = ext_buildingSwapArray +
                      static_cast<std::size_t>(i) * 0x10;
        Field<void*>(entry, 0x00) = closest;
        Field<int32>(entry, 0x08) = newModel;
        Field<int32>(entry, 0x0C) = oldModel;
        return 0;
    }
    case 951: // :4900 cutscene-only flag (inverted)
        CollectParameters(1);
        ext_processCutsceneOnly = P(0) == 0;
        return 0;
    case 954: // :4973 clear cars from area
        CollectParameters(6);
        CWorld::ClearCarsFromArea(std::fmin(F(0), F(3)),
                                  std::fmin(F(1), F(4)),
                                  std::fmin(F(2), F(5)),
                                  std::fmax(F(0), F(3)),
                                  std::fmax(F(1), F(4)),
                                  std::fmax(F(2), F(5)));
        return 0;
    case 956: { // :5031 add script sphere (inlined
                // CTheScripts::AddScriptSphere, :6627..)
        CollectParameters(4);
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)));
        CollectNextParameterWithoutIncreasingPC();
        uint32 index = 0;
        while (index <= 0xF &&
               Field<uint8>(ext_scriptSphereArray +
                                static_cast<std::size_t>(index) *
                                    0x18,
                            0) != 0)
            index++;
        // On a full array index is 16 and the original writes
        // past the end (quirk kept, as in TheScripts.cpp).
        char* sphere = ext_scriptSphereArray +
                       static_cast<std::size_t>(index) * 0x18;
        uint16 unique = Field<uint16>(sphere, 0x02);
        unique = unique >= 0xFFFE ? 1 : unique + 1;
        Field<uint16>(sphere, 0x02) = unique;
        Field<uint32>(sphere, 0x04) = static_cast<uint32>(
            reinterpret_cast<uintptr_t>(PCPointer) +
            reinterpret_cast<uintptr_t>(this) + index);
        Field<CVector>(sphere, 0x08) = pos;
        Field<int32>(sphere, 0x14) = P(3);
        Field<uint8>(sphere, 0x00) = 1;
        P(0) = static_cast<int32>(index | (unique << 16));
        StoreParameters(1);
        return 0;
    }
    case 957: { // :5077 remove script sphere (inlined, :6340..)
        CollectParameters(1);
        if (P(0) == -1)
            return 0;
        char* sphere = ext_scriptSphereArray +
                       static_cast<std::size_t>(P(0) & 0xFFFF) * 0x18;
        if (static_cast<uint32>(P(0)) >> 16 !=
            Field<uint16>(sphere, 0x02))
            return 0;
        if (Field<uint8>(sphere, 0x00) == 0)
            return 0;
        Field<uint8>(sphere, 0x00) = 0;
        Field<int32>(sphere, 0x04) = 0;
        return 0;
    }
    case 959: { // :5094 wanted byte +0x1E bit2
        CollectParameters(2);
        CPed* playerPed = Field<CPed*>(PlayerInfo(P(0)), 0);
        void* wanted = Field<void*>(playerPed, 0x540);
        if (wanted)
            wanted = Field<void*>(wanted, 0);
        if (P(1) != 0) {
            Field<uint8>(wanted, 0x1E) |= 0x04;
            CWorld::StopAllLawEnforcersInTheirTracks();
        } else {
            Field<uint8>(wanted, 0x1E) &= 0xFB;
        }
        return 0;
    }
    case 960: { // :5123 ped's vehicle handle
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        void* vehicle = (Field<uint8>(ped, 0x585) & 1)
                            ? Field<void*>(ped, 0x708)
                            : nullptr;
        // Handle computed even for nullptr (quirk, TERAMATI).
        P(0) = PoolHandle(ext_vehiclePool, vehicle, 0xC68);
        StoreParameters(1);
        return 0;
    }
    case 963: { // :5211 add onscreen clock
        uint16 var = GetIndexOfGlobalVariable();
        CollectParameters(1);
        bool arg = P(0) != 0;
        char label[16];
        ReadTextLabelFromScript(label, 8);
        reinterpret_cast<CText*>(ext_theText)->Get(label);
        reinterpret_cast<COnscreenTimer*>(ext_onscnTimer)
            ->AddClock(var, label, arg);
        return 0;
    }
    case 964: { // :5244 add onscreen counter
        uint16 var = GetIndexOfGlobalVariable();
        CollectParameters(1);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        reinterpret_cast<CText*>(ext_theText)->Get(label);
        reinterpret_cast<COnscreenTimer*>(ext_onscnTimer)
            ->AddCounter(var, static_cast<uint16>(P(0)), label, 0);
        return 0;
    }
    case 965: { // :5263 create random car
        CollectParameters(4);
        if (ext_numRandomCars > 0x2C)
            return 0;
        int32 model =
            reinterpret_cast<CLoadedCarGroup*>(
                ext_appropriateLoadedCars)
                ->PickRandomCar(false, true);
        if (model == -1)
            return 0;
        int32 type = Field<int32>(ext_modelInfoPtrs[model], 0x6C);
        CVehicle* vehicle;
        // Subclass by model type (jump table at 0x742E84);
        // allocation sizes TERAMATI per branch.
        switch (type) {
        case 1:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xBE0))
                CMonsterTruck(model, 1));
            break;
        case 2:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xC00)) CQuadBike(model, 1));
            break;
        case 3:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xC60)) CHeli(model, 1));
            break;
        case 4:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xC68)) CPlane(model, 1));
            break;
        case 9:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xA18)) CBike(model, 1));
            Field<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 10:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xA40)) CBmx(model, 1));
            Field<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 11:
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xC38)) CTrailer(model, 1));
            break;
        default: // types 5..8 and anything else
            vehicle = reinterpret_cast<CVehicle*>(new (
                CVehicle::operator new(0xBC8))
                CAutomobile(model, 1, 1));
            break;
        }
        // Virtual float getter vtable +0x1B0 (TERAMATI; name
        // BELUM TERBUKTI), added to the z parameter.
        using GetterFn = float (*)(void*);
        void* vtable = Field<void*>(vehicle, 0);
        float z = F(2) + reinterpret_cast<GetterFn>(
                             Field<void*>(vtable, 0x1B0))(vehicle);
        CVector pos(F(0), F(1), z);
        float heading = F(3) * 3.1415927410125732f / 180.0f;
        void* mat = Field<void*>(vehicle, 0x18);
        if (mat) {
            Field<CVector>(mat, 0x30) = pos;
            reinterpret_cast<CMatrix*>(mat)->SetRotateZOnly(heading);
        } else {
            Field<CVector>(vehicle, 0x08) = pos;
            Field<float>(vehicle, 0x14) = heading;
        }
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(vehicle));
        Field<uint8>(vehicle, 0x5A) =
            static_cast<uint8>((Field<uint8>(vehicle, 0x5A) & 0x07) |
                               0x20);
        uint64& flags = Field<uint64>(vehicle, 0x568);
        flags = (flags & ~0x20000008ULL) | 0x2000000;
        CCarCtrl::JoinCarWithRoadSystem(vehicle);
        uint8 byte4EA = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(byte4EA - 0x39) >= 3)
            Field<uint8>(vehicle, 0x4EA) = 0;
        Field<uint8>(vehicle, 0x4EB) = 0;
        Field<uint8>(vehicle, 0x4E9) = 0;
        Field<float>(vehicle, 0x4F8) = 9.0f;
        Field<uint8>(vehicle, 0x500) = 9;
        Field<uint16>(vehicle, 0x4E7) = 0;
        Field<uint64>(vehicle, 0x568) &= ~0x10ULL;
        CWorld::Add(reinterpret_cast<CEntity*>(vehicle));
        return 0;
    }
    case 967: // :5421 wanted int +0x14
        CollectParameters(1);
        Field<int32>(FindPlayerWanted(-1), 0x14) = P(0);
        return 0;
    case 968: // :5432
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->SetCameraDirectlyInFrontForFollowPed_CamOnAString();
        return 0;
    case 969: // :5439 vehicle u16 +0x56A bit0?
        CollectParameters(1);
        UpdateCompareFlag(Field<uint16>(VehicleAt(P(0)), 0x56A) & 1);
        return 0;
    case 970: // :5463 object exists?
        CollectParameters(1);
        UpdateCompareFlag(GetObject(P(0)) != nullptr);
        return 0;
    case 971: // :5486 load scene
        CollectParameters(3);
        CTimer::Stop();
        CStreaming::LoadScene(CVector(F(0), F(1), F(2)));
        CTimer::Update();
        return 0;
    case 972: // :5503
        CollectParameters(3);
        reinterpret_cast<CStuckCarCheck*>(ext_stuckCars)
            ->AddCarToCheck(P(0), F(1), static_cast<uint32>(P(2)), 0,
                            0, 0, 0, 0);
        return 0;
    case 973: // :5520
        CollectParameters(1);
        reinterpret_cast<CStuckCarCheck*>(ext_stuckCars)
            ->RemoveCarFromCheck(P(0));
        return 0;
    case 974: // :5536
        CollectParameters(1);
        UpdateCompareFlag(reinterpret_cast<CStuckCarCheck*>(
                              ext_stuckCars)
                              ->HasCarBeenStuckForAWhile(P(0)) &
                          0xFF);
        return 0;
    case 975: // :5558 preload mission audio
        CollectParameters(2);
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->PreloadMissionAudio(static_cast<uint8>(P(0) - 1), P(1));
        return 0;
    case 976: // :5587 mission audio loaded?
        CollectParameters(1);
        UpdateCompareFlag(
            reinterpret_cast<CAudioEngine*>(ext_audioEngine)
                ->GetMissionAudioLoadingStatus(
                    static_cast<uint8>(P(0) - 1)) == 1);
        return 0;
    case 977: // :5619 play mission audio
        CollectParameters(1);
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->PlayLoadedMissionAudio(static_cast<uint8>(P(0) - 1));
        return 0;
    case 978: // :5632 mission audio finished?
        CollectParameters(1);
        UpdateCompareFlag(
            reinterpret_cast<CAudioEngine*>(ext_audioEngine)
                ->IsMissionAudioSampleFinished(
                    static_cast<uint8>(P(0) - 1)) &
            0xFF);
        return 0;
    case 979: { // :5663 closest path node
        CollectParameters(3);
        CVector pos(F(0), F(1), GroundZ(F(0), F(1), F(2)));
        auto* paths = reinterpret_cast<CPathFind*>(ext_thePaths);
        CNodeAddress node = paths->FindNodeClosestToCoors(
            pos, 0, 999999.875f, true, false, false, false, false);
        bool ok = false;
        CVector nodePos = paths->FindNodeCoorsForScript(node, &ok);
        if (!ok) {
            P(0) = 0;
            P(1) = 0;
            P(2) = 0;
            P(3) = 0;
            StoreParameters(4);
            UpdateCompareFlag(0);
            return 0;
        }
        std::memcpy(&ScriptParams[0], &nodePos, sizeof(nodePos));
        float orientation =
            paths->FindNodeOrientationForCarPlacement(node);
        std::memcpy(&ScriptParams[3], &orientation, 4);
        StoreParameters(4);
        UpdateCompareFlag(1);
        return 0;
    }
    case 981: // :5745 clear print
    case 982: { // :5757 clear big print
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_theText)->Get(label);
        if (commandId == 981)
            CMessages::ClearThisPrint(text);
        else
            CMessages::ClearThisBigPrint(text);
        return 0;
    }
    case 983: { // :5768 mission audio position
        CollectParameters(4);
        CVector pos(F(1), F(2), F(3));
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->SetMissionAudioPosition(static_cast<uint8>(P(0) - 1),
                                      pos);
        return 0;
    }
    case 984: // :5796 init mobile menu for save
        if (!FindPlayerPed(-1))
            return 0;
        if (Field<uint8>(FindPlayerPed(-1), 0x585) & 1)
            return 0;
        reinterpret_cast<MobileMenu*>(ext_mobileMenu)->InitForSave();
        std::memset(static_cast<uint8*>(
                        static_cast<void*>(FindPlayerPed(-1))) +
                        0x68,
                    0, 0x18);
        return 0;
    case 985: // :5803 mobile menu idle?
        UpdateCompareFlag(Field<int32>(ext_mobileMenu, 0x24) == 0 &&
                          Field<void*>(ext_mobileMenu, 0x30) ==
                              nullptr);
        return 0;
    case 988: { // :5889 blip for pickup
        CollectParameters(1);
        CPickups::GetActualPickupIndex(P(0));
        int32 peek = CollectNextParameterWithoutIncreasingPC();
        CRadar::GetActualBlipArrayIndex(peek);
        int32 blip = CRadar::SetEntityBlip(
            static_cast<eBlipType>(7), P(0), 6,
            static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::ChangeBlipScale(blip, 3);
        P(0) = blip;
        StoreParameters(1);
        return 0;
    }
    case 990: // :5980
        CollectParameters(1);
        std::memcpy(&ext_pedDensityMultiplier, &ScriptParams[0], 4);
        return 0;
    case 992: // :6003 line byte +0x23
        CollectParameters(1);
        Field<uint8>(IntroLine(), 0x23) = P(0) != 0;
        return 0;
    case 995: // :6061 rectangle byte +0x04
        CollectParameters(1);
        Field<uint8>(IntroRect(), 0x04) = P(0) != 0;
        return 0;
    case 996: // :6079 line byte +0x24
        CollectParameters(1);
        Field<uint8>(IntroLine(), 0x24) = P(0) != 0;
        return 0;
    case 997: { // :6099 help message
        char label[16];
        ReadTextLabelFromScript(label, 8);
        if (std::strcmp("HELP_42", label) == 0) {
            // Quirk (TERAMATI): w0 still holds the low bits of
            // the "HELP_42" string address at the GetPad call;
            // the original never loads the pad index.
            CPad* pad = CPad::GetPad(static_cast<int32>(
                reinterpret_cast<uintptr_t>("HELP_42")));
            Field<uint8>(pad, 0x149) = 1;
            return 0;
        }
        uint16* text =
            reinterpret_cast<CText*>(ext_theText)->Get(label);
        bool show = ext_displayNonMiniGameHelpMessages != 0 ||
                    bIsThisAMiniGameScript != 0 ||
                    ext_miniGameInProgress == 0;
        if (show) {
            CHud::SetHelpMessage(label, text, false, false, false,
                                 0);
            if (ext_addNextMessageToPreviousBriefs)
                CMessages::AddToPreviousBriefArray(
                    label, text, -1, -1, -1, -1, -1, -1, nullptr);
        }
        ext_addNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 998: { // :6136 clear help message (with exceptions)
        CRunningScript* active = ext_pActiveScripts;
        if (active && std::strcmp(active->ScriptName, "strap3") == 0)
            return 0;
        void* widget = ext_widgets[0x510 / 8];
        if (active && widget &&
            std::strcmp(active->ScriptName, "heist9") == 0) {
            auto* helpWidget =
                reinterpret_cast<CWidgetHelpText*>(widget);
            uint16* text = reinterpret_cast<CText*>(ext_theText)
                               ->Get("HM9_49");
            if (helpWidget->IsStringQueued(text) & 1)
                return 0;
            text = reinterpret_cast<CText*>(ext_theText)
                       ->Get("HM9_49X");
            if (helpWidget->IsStringQueued(text) & 1)
                return 0;
        }
        CHud::SetHelpMessage(nullptr, nullptr, true, false, false,
                             0);
        return 0;
    }
    case 999: // :6161
        CollectParameters(1);
        ext_itemToFlash = static_cast<uint16>(P(0));
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script4free_anchor = 1; }
