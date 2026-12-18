#include "Entity.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "../Animation/RpAnimBlend.h" // RpAtomic/RpClump/RwFrame
#include "../ModelInfo/BaseModelInfo.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../Maths/Maths.h"           // CrossProduct, operator*
#include "Clock.h"
#include "Timer.h"

// Minimal redeclarations matching ModelInfo.h (see Entity.h
// conflict note): C2dEffect layout DWARF size 0x40, and the
// model-info pointer table _ZN10CModelInfo16ms_modelInfoPtrsE
// @ 0xB666E0.
class C2dEffect {
public:
    CVector m_posn;   // 0x00
    uint8 m_type;     // 0x0C
    char m_pad0D[3];
    uint8 attr[0x30]; // 0x10
};
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};

// CEntity bodies; see Entity.h for the symbol map. External
// dependencies not yet reversed in this repo are declared
// minimally below with their original mangled names/addresses
// (TERAMATI via PLT/GOT) for dedupe when their classes land.
// Field accesses into not-yet-reversed derived classes
// (CObject/CPhysical at +0xE0/+0x1A0/+0x1A4/+0x1A5, vehicle
// +0x67/+0x5EF) and into CCamera stay offset-based; the field
// names are BELUM TERBUKTI.

struct RpMaterial;
struct RpGeometry;
struct RwTexture;
struct CRealTimeShadow;
struct RpHAnimHierarchy;
enum RwOpCombineType : int32;
enum RwRenderState : int32;

// --- RenderWare / plugin externals ---
RpAtomic* GetFirstAtomic(RpClump* clump); // 0x6F5070
RpAtomic* AtomicRemoveAnimFromSkinCB(RpAtomic* atomic, void* data); // 0x6F5A3C
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*cb)(RpAtomic*, void*),
                              void* data); // 0x2BA020
void RpClumpDestroy(RpClump* clump);       // 0x2BAAB0
void RpClumpRender(RpClump* clump);        // 0x2BA6A4
void RpAtomicDestroy(RpAtomic* atomic);    // 0x2BA534
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame); // 0x2BA5C8
void RwFrameDestroy(RwFrame* frame);       // 0x26FD08
RwFrame* RwFrameUpdateObjects(RwFrame* frame); // 0x26F7B4
void RwFrameSetIdentity(RwFrame* frame);   // 0x270290
RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis, float angle,
                       RwOpCombineType combine); // 0x270204
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* offset,
                          RwOpCombineType combine); // 0x270060
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data); // 0x2BCE78
int32 RpMatFXAtomicQueryEffects(RpAtomic* atomic); // 0x25AB30
RpMaterial* MaterialUpdateUVAnimCB(RpMaterial* material, void* data); // 0x4CBD70
int32 RwRenderStateGet(RwRenderState state, void* value); // 0x27D6B8
int32 RwRenderStateSet(RwRenderState state, void* value); // 0x27D668
void RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy); // 0x255C20
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump); // 0x6F54CC
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(
    RpClump* clump); // 0x46623C
void RpAnimBlendClumpUpdateAnimations(RpClump* clump, float timeStep,
                                      bool onScreen); // 0x464624
void TransformPoint(RwV3d& out, const CSimpleTransform& transform,
                    const RwV3d& in); // 0x4EB7E0
void TransformVectors(RwV3d* out, int32 count, const CMatrix& matrix,
                      const RwV3d* in); // 0x4EBB54
void TransformVectors(RwV3d* out, int32 count,
                      const CSimpleTransform& transform,
                      const RwV3d* in); // 0x4EBACC
extern RwTexture* gpCoronaTexture;       // 0xCC6A18
extern RwTexture* gpShadowPedTex;        // 0xCEB1C8
extern RwTexture* gpShadowExplosionTex;  // 0xCEB1E8
extern int32 gBuildings;                 // 0xBC0FBC
extern int32 numBBfailed;                // 0xBC0FC0
extern float WindTabel[];                // 0x885CD8, spelling as original
extern float BannerWindTabel[];          // 0x885D18

// Model-index globals (uint16, TERAMATI GOT addresses).
extern uint16 MI_COLLECTABLE1;           // 0x886212
extern uint16 MI_MONEY;                  // 0x886214
extern uint16 MI_CARMINE;                // 0x886216
extern uint16 MI_NAUTICALMINE;           // 0x886218
extern uint16 MI_BRIEFCASE;              // 0x88621C
extern uint16 MI_BEACHBALL;              // 0x886272
extern uint16 MI_JELLYFISH;              // 0x886278
extern uint16 MI_JELLYFISH01;            // 0x88627A
extern uint16 MI_MAGNOCRANE_HOOK;        // 0x8862C6
extern uint16 MI_CRANE_HARNESS;          // 0x8862D6
extern uint16 MI_CRANE_MAGNET;           // 0x8862D8
extern uint16 MI_WINDSOCK;               // 0x8862E4
extern uint16 MI_WRECKING_BALL;          // 0x8862E6
extern uint16 MI_MINI_MAGNET;            // 0x8862F8
extern uint16 MI_FLARE;                  // 0x886306
extern uint16 MI_TRAFFICLIGHTS;          // 0x8861C0
extern uint16 MI_TRAFFICLIGHTS_VERTICAL; // 0x8861C2
extern uint16 MI_TRAFFICLIGHTS_MIAMI;    // 0x8861C4
extern uint16 MI_TRAFFICLIGHTS_VEGAS;    // 0x8861C6
extern uint16 MI_TRAFFICLIGHTS_TWOVERTICAL; // 0x8861C8
extern uint16 MI_TRAFFICLIGHTS_3;        // 0x8861CA
extern uint16 MI_TRAFFICLIGHTS_4;        // 0x8861CC
extern uint16 MI_TRAFFICLIGHTS_5;        // 0x8861CE
extern uint16 MI_TRAFFICLIGHTS_GAY;      // 0x8861D0
extern uint16 MI_SINGLESTREETLIGHTS1;    // 0x8861D2
extern uint16 MI_SINGLESTREETLIGHTS2;    // 0x8861D4
extern uint16 MI_SINGLESTREETLIGHTS3;    // 0x8861D6
extern uint16 MI_DOUBLESTREETLIGHTS;     // 0x8861D8

// --- Game-class externals (minimal, dedupe later) ---
class CTagManager {
public:
    static void AddTag(CEntity* entity);        // 0x430CE0
    static bool IsTag(const CEntity* entity);   // 0x430D58
    static void ResetAlpha(CEntity* entity);    // 0x430FF0
    static void RenderTagForPC(RpAtomic* atomic); // 0x431300
};
class CTrafficLights {
public:
    static bool IsMITrafficLight(int32 modelIndex); // 0x4339E4
    static void DisplayActualLight(CEntity* entity); // 0x432C2C
};
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void CreateEntityFx(CEntity* entity, char* particleAttr,
                        RwV3d* pos, RwMatrixTag* matrix); // 0x436B4C
    void DestroyEntityFx(CEntity* entity);                // 0x436BD0
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8
class CScriptsForBrains {
public:
    void RequestAttractorScriptBrainWithThisName(const char* name); // 0x3F9A44
    void MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
        const char* name); // 0x3F9AFC
};
class CTheScripts {
public:
    static CScriptsForBrains ScriptsForBrains; // 0x9F613C
};
class CEntryExitManager {
public:
    // 11 floats, 6 ints, title (mangled TERAMATI).
    static int32 AddOne(float x, float y, float z, float rot, float wx,
                        float wy, float wz, float spawnX, float spawnY,
                        float spawnZ, float spawnRot, int32 areaCode,
                        int32 flags, int32 extraColour, int32 openTime,
                        int32 shutTime, int32 unknown,
                        const char* title); // 0x3CB650
    static int32 FindNearestEntryExit(const CVector2D& pos, float range,
                                      int32 areaCode); // 0x3CCDB0
    static void DeleteOne(int32 index);                // 0x3CA134
    static void* mp_poolEntryExits;                    // 0x981F80
};
struct CRoadsignAttrFlags {
    uint16 flags;
};
class CCustomRoadsignMgr {
public:
    static RpAtomic* CreateRoadsignAtomic(float width, float height,
                                          int32 numLines, char* line1,
                                          char* line2, char* line3,
                                          char* line4, int32 numLetters,
                                          uint8 palette); // 0x6C9B48
    static void RenderRoadsignAtomic(RpAtomic* atomic,
                                     const CVector& cameraPos); // 0x6C9BC0
};
// C2dEffect roadsign flag helpers; the flags struct is passed
// by value in a register (mangled TERAMATI).
uint16 C2dEffect_RoadsignNumLines(CRoadsignAttrFlags flags)
    asm("_ZN9C2dEffect29Roadsign_GetNumLinesFromFlagsE18CRoadsignAttrFlags"); // 0x6C1354
uint16 C2dEffect_RoadsignNumLetters(CRoadsignAttrFlags flags)
    asm("_ZN9C2dEffect31Roadsign_GetNumLettersFromFlagsE18CRoadsignAttrFlags"); // 0x6C1374
uint16 C2dEffect_RoadsignPalette(CRoadsignAttrFlags flags)
    asm("_ZN9C2dEffect30Roadsign_GetPaletteIDFromFlagsE18CRoadsignAttrFlags"); // 0x6C1398
class CEscalators {
public:
    static void AddOne(const CVector& a, const CVector& b,
                       const CVector& c, const CVector& d, bool goingUp,
                       CEntity* entity); // 0x6CB278
    static char aArray[]; // 0xCC7F18, element size 0x208, 32 entries
};
extern bool deletingEscalator; // 0xCCC31C
class CStreaming {
public:
    static CLink<CEntity*>* AddEntity(CEntity* entity); // 0x398CE4
    static void RemoveEntity(CLink<CEntity*>* link);    // 0x398E24
    static void RenderEntity(CLink<CEntity*>* link);    // 0x398DE0
};
class CPhysical {
public:
    void AddToMovingList(); // 0x4E0BBC
};
class CPickups {
public:
    static void DoCollectableEffects(CEntity* entity); // 0x3E7F60
    static void DoMoneyEffects(CEntity* entity);       // 0x3E8294
    static void DoMineEffects(CEntity* entity);        // 0x3E843C
    static void DoPickUpEffects(CEntity* entity);      // 0x3E75F4
};
class CGlass {
public:
    static void AskForObjectToBeRenderedInGlass(CEntity* entity); // 0x6D14C8
};
class CShadows {
public:
    static void StoreShadowToBeRendered(
        uint8 type, RwTexture* texture, CVector* pos, float x1, float y1,
        float x2, float y2, int16 intensity, uint8 r, uint8 g, uint8 b,
        float drawDistance, bool darken, float scale,
        CRealTimeShadow* shadow, bool mirror); // 0x6DDD68
    static void StoreShadowForPole(CEntity* entity, float x, float y,
                                   float z, float height, float radius,
                                   uint32 flags); // 0x6DEC0C
};
class CPointLights {
public:
    static void AddLight(uint8 type, CVector pos, CVector dir,
                         float range, float r, float g, float b,
                         uint8 fogType, bool generateExtra,
                         CEntity* entity); // 0x6D5BC4
    static float GenerateLightsAffectingObject(const CVector* pos,
                                               float* brightness,
                                               CEntity* entity); // 0x6D5CF8
    static void RemoveLightsAffectingObject(); // 0x6D6058
};
class CCoronas {
public:
    // The 4th uint8 after the texture is not stored by
    // ProcessLightsForEntity (uninitialised stack byte in the
    // original, TERAMATI); 0 is passed here (deviation noted).
    static void RegisterCorona(unsigned long long id, CEntity* entity,
                               uint8 r,
                               uint8 g, uint8 b, uint8 a,
                               const CVector& pos, float size, float range,
                               RwTexture* texture, uint8 type, uint8 flare,
                               uint8 reflection, uint8 losCheck,
                               float nearClip, bool farClip, float fadeSpeed,
                               bool onlyFromBelow, float fadeDistance,
                               bool longDistance, bool checkObstacles); // 0x6C71D0
    static char aCoronas[]; // 0xCC6A80, 64 entries of 0x50
};
class CMotionBlurStreaks {
public:
    static void RegisterStreak(unsigned long long id, uint8 r, uint8 g,
                               uint8 b,
                               uint8 a, CVector from, CVector to); // 0x6E4978
};
class CWaterLevel {
public:
    static bool GetWaterLevelNoWaves(float x, float y, float z,
                                     float* level, float* a,
                                     float* b); // 0x6BA8DC
};
class CObject {
public:
    static float fDistToNearestTree; // 0x889E50
};
class CWeather {
public:
    static float Wind;     // 0xD21728
    static CVector WindDir; // 0xD2172C
    static float WetRoads; // 0xD21700
    static float Rain;     // 0xD21720
    static float SunGlare; // 0xD21744
};
class CWindModifiers {
public:
    static void FindWindModifier(CVector pos, float* x, float* y); // 0x6F304C
};
class CTimeCycle {
public:
    static char m_CurrentColours[];   // 0xBD75C8, fields by offset
    static int32 m_CurrentStoredValue; // 0xBDC2D0
    static CVector m_VectorToSun[];   // 0xBDC2D4
};
class CGameLogic {
public:
    static bool LaRiotsActiveHere(); // 0x3CF7C4
};
class CBridge {
public:
    static bool ShouldLightsBeFlashing(); // 0x3A6BB0
};
class CPedAttractorManager {
public:
    bool HasEmptySlot(const C2dEffect* effect,
                      const CEntity* entity) const; // 0x5A3620
};
CPedAttractorManager* GetPedAttractorManager(); // 0x5A0D64
void ActivateDirectional();   // 0x6F6678
void DeActivateDirectional(); // 0x6F6664
void SetAmbientColours();     // 0x6F6738
void SetLightColoursForPedsCarsAndObjects(float brightness); // 0x6F6788
// CCamera::IsSphereVisible 0x3C0430; CCamera itself is the
// partial declaration from BaseModelInfo.h, so the method is
// reached through an asm alias.
bool CameraIsSphereVisible(const CCamera* camera, const CVector& centre,
                           float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");

// World sector lists (Core/World.cpp in the original; layouts
// TERAMATI from Add/Remove). Dedupe against Collision.h.
struct CPtrNodeSingleLink {
    CEntity* item;
    CPtrNodeSingleLink* next;
    static void* operator new(std::size_t size); // 0x4F27F0
    static void operator delete(void* ptr);      // 0x4F2870
};
struct CPtrNodeDoubleLink {
    CEntity* item;
    CPtrNodeDoubleLink* next;
    CPtrNodeDoubleLink* prev;
    static void* operator new(std::size_t size); // 0x4F28AC
    static void operator delete(void* ptr);      // 0x4F2930
};
struct CSector {
    CPtrNodeSingleLink* buildings;
    CPtrNodeDoubleLink* dummies;
};
struct CRepeatSector {
    CPtrNodeDoubleLink* vehicles;
    CPtrNodeDoubleLink* peds;
    CPtrNodeDoubleLink* objects;
};
class CWorld {
public:
    static CSector ms_aSectors[120 * 120];       // 0xBDCB20
    static CRepeatSector ms_aRepeatSectors[16 * 16]; // 0xC14F20
    static CPtrNodeSingleLink* ms_aLodPtrLists[30 * 30]; // 0xC16720
    static CPtrNodeDoubleLink* ms_listMovingEntityPtrs;  // 0xC18340
    static void Remove(CEntity* entity); // 0x5073A0
};
class CReferences {
public:
    static CReference* pEmptyList; // 0xBC3D18
};
// Pool header layout TERAMATI from RegisterReference:
// objects +0x00, flag bytes +0x08 (bit7 = free), size +0x10.
struct CEntityPool {
    char* objects;
    int8* byteMap;
    int32 size;
    int32 firstFree;
};
// CPools is already defined in ColModel.h with only
// ms_pColModelPool; these three statics are declared with
// their original mangled names for dedupe at integration.
extern CEntityPool* ms_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern CEntityPool* ms_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern CEntityPool* ms_pObjectPool asm("_ZN6CPools14ms_pObjectPoolE");
class CVehicle {
public:
    static CColModel m_aSpecialColModel[]; // 0xCB3098, elem 0x38
};
class COcclusion {
public:
    static int32 NumActiveOccluders; // 0xCE9AE0
    static char aActiveOccluders[];  // 0xCE8810, elem 0xAC
};
class CDraw {
public:
    static float ms_fFOV; // 0x88E6BC
};
struct RsGlobalType {
    char pad[0x8];
    int32 width;  // 0x08
    int32 height; // 0x0C
};
extern RsGlobalType RsGlobal; // 0xC9B320

namespace {

// RwObject overlay: type byte +0x00 (1 atomic, 2 clump),
// frame pointer +0x08 (TERAMATI).
uint8 RwObjectType(const RwObject* object) {
    return *reinterpret_cast<const uint8*>(object);
}
RwFrame* RwObjectFrame(RwObject* object) {
    return *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(object) + 0x8);
}
RwMatrixTag* RwObjectMatrix(RwObject* object) {
    return &RwObjectFrame(object)->modelling;
}
void* AtomicGeometry(RpAtomic* atomic) {
    return *reinterpret_cast<void**>(reinterpret_cast<char*>(atomic) +
                                     0x30);
}

CBaseModelInfo* ModelOf(const CEntity& entity) {
    return CModelInfo::ms_modelInfoPtrs[entity.m_nModelIndex];
}
CColModel* ColModelOf(const CEntity& entity) {
    return ModelOf(entity)->m_pColModel;
}
CVector PositionOf(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? CVector(placeable.m_pMat->tx, placeable.m_pMat->ty,
                         placeable.m_pMat->tz)
               : placeable.m_transform.m_translate;
}
const CVector& PositionRef(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? *reinterpret_cast<const CVector*>(&placeable.m_pMat->tx)
               : placeable.m_transform.m_translate;
}
// Camera is a CPlaceable in the original; its matrix/transform
// sit at the same offsets (TERAMATI). RenderEffects passes
// this reference straight to RenderRoadsignAtomic in the
// original (csel matrix+0x30 / camera+0x8, no copy), so the
// ref form is kept beside the by-value form.
const CVector& CameraPositionRef() {
    const char* camera = reinterpret_cast<const char*>(&TheCamera);
    const CMatrix* matrix =
        *reinterpret_cast<CMatrix* const*>(camera + 0x18);
    if (matrix)
        return *reinterpret_cast<const CVector*>(&matrix->tx);
    return *reinterpret_cast<const CVector*>(camera + 0x8);
}
CVector CameraPosition() { return CameraPositionRef(); }
template <typename T>
T CameraField(std::size_t offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(&TheCamera) + offset);
}
CVector TransformEntityPoint(const CEntity& entity, const CVector& point) {
    if (entity.m_pMat)
        return *entity.m_pMat * point;
    CVector out;
    TransformPoint(reinterpret_cast<RwV3d&>(out), entity.m_transform,
                   reinterpret_cast<const RwV3d&>(point));
    return out;
}
void UpdateRwMatrixFromEntity(CEntity& entity) {
    if (!entity.m_pRwObject)
        return;
    RwMatrixTag* matrix = RwObjectMatrix(entity.m_pRwObject);
    if (entity.m_pMat)
        entity.m_pMat->UpdateRwMatrix(matrix);
    else
        entity.m_transform.UpdateRwMatrix(matrix);
    if (entity.m_pRwObject)
        RwFrameUpdateObjects(RwObjectFrame(entity.m_pRwObject));
}
template <typename T>
T& FieldAt(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Moving-list insert shared by CreateRwObject/AttachToRwObject:
// animated clumps only (checked by callers). Objects go through
// CPhysical::AddToMovingList unless the derived field at +0xE0
// is set, and are made non-static either way (TERAMATI).
void AddToMovingList(CEntity& entity) {
    if (entity.GetType() == 4) {
        if (!FieldAt<void*>(&entity, 0xE0))
            reinterpret_cast<CPhysical&>(entity).AddToMovingList();
        entity.SetIsStatic(false);
        return;
    }
    CPtrNodeDoubleLink* node = new CPtrNodeDoubleLink;
    node->item = &entity;
    node->prev = nullptr;
    node->next = CWorld::ms_listMovingEntityPtrs;
    if (node->next)
        node->next->prev = node;
    CWorld::ms_listMovingEntityPtrs = node;
}
void RemoveFromMovingList(CEntity& entity) {
    for (CPtrNodeDoubleLink* node = CWorld::ms_listMovingEntityPtrs;
         node; node = node->next) {
        if (node->item != &entity)
            continue;
        if (CWorld::ms_listMovingEntityPtrs == node)
            CWorld::ms_listMovingEntityPtrs = node->next;
        if (node->prev)
            node->prev->next = node->next;
        if (node->next)
            node->next->prev = node->prev;
        delete node;
        break;
    }
}
bool ShouldRemoveFromMovingList(CEntity& entity) {
    CBaseModelInfo* model = ModelOf(entity);
    return model->GetModelType() == 5 && (model->m_flags & 0x100) &&
           entity.GetType() != 4;
}

// Entry-exit pool access, inlined in the original: pool object
// holds the element array at +0x00 and flag bytes at +0x08,
// elements are 0x40 bytes; a set sign bit in the flag byte
// yields a null element which the original then dereferences
// (crash quirk, reproduced, not exercised by the host test).
char* EntryExitAt(int32 index) {
    char* pool = static_cast<char*>(CEntryExitManager::mp_poolEntryExits);
    if (FieldAt<int8>(pool, 0x8 + index) < 0)
        return nullptr;
    return FieldAt<char*>(pool, 0x0) + index * 0x40;
}

} // namespace

// --- Construction / destruction ---

CEntity::CEntity() {
    m_nScanCode = 0;
    m_iplIndex = 0;
    m_areaCode = 0;
    m_pRwObject = nullptr;
    // 0x20: type 0, status 4 (name BELUM TERBUKTI).
    m_info.nType = 0;
    m_info.nStatus = 4;
    // Only the flag word is stored (0x08000080: bIsVisible +
    // bBackfaceCulled); bdummy at +0x2C is left untouched
    // (r5 CDummyPed ctor diff @44 orig=ff rev=00).
    *reinterpret_cast<uint32*>(&m_nFlags) = 0x08000080u;
    m_nModelIndex = -1;
    RandomSeed = static_cast<uint16>(std::rand());
    numLodChildren = 0;
    numLodChildrenRendered = 0;
    m_pLod = nullptr;
    pReferences = nullptr;
    m_pLastRenderedLink = nullptr;
}

CEntity::~CEntity() {
    if (m_pLod)
        m_pLod->numLodChildren--; // uint8 wrap, as original
    DeleteRwObject();
    ResolveReferences();
}

// --- Small virtuals (0x33ADxx) ---

void CEntity::SetIsStatic(bool isStatic) { m_nFlags.bIsStatic = isStatic; }
void CEntity::ProcessControl() {}
void CEntity::ProcessCollision() {}
void CEntity::ProcessShift() {}
bool CEntity::TestCollision(bool) { return false; }
void CEntity::Teleport(CVector, uint8) {}
void CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&,
                                             bool&, bool&, bool&) {}
uint8 CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&) { return 1; }
void CEntity::FlagToDestroyWhenNextProcessed() {}

// --- Model index ---

void CEntity::SetModelIndex(uint32 index) {
    SetModelIndexNoCreate(index);
    CreateRwObject();
}

void CEntity::SetModelIndexNoCreate(uint32 index) {
    CBaseModelInfo* model = CModelInfo::ms_modelInfoPtrs[index];
    m_nModelIndex = static_cast<int16>(index);
    m_nFlags.bHasPreRenderEffects = HasPreRenderEffects();
    // Quirks TERAMATI: bDrawLast is only ever set here and
    // bBackfaceCulled only ever cleared; neither is recomputed
    // from the new model.
    if (model->m_flags & 0x2)
        m_nFlags.bDrawLast = 1;
    if (!(model->m_flags & 0x40))
        m_nFlags.bBackfaceCulled = 0;
    // Tag test is bit15 + type field 6, exactly as written in
    // the original (not just GetIsTag()).
    if (model->AsAtomicModelInfoPtr() &&
        (model->AsAtomicModelInfoPtr()->m_flags & 0x8000) &&
        (model->AsAtomicModelInfoPtr()->m_flags & 0x7800) == 0x3000)
        CTagManager::AddTag(this);
}

bool CEntity::HasPreRenderEffects() {
    CBaseModelInfo* model = ModelOf(*this);
    const uint32 type = model->m_flags & 0x7800;
    if (type == 0x800 || type == 0x1000 || type == 0x4800)
        return true; // tree / palm / crane
    const int32 index = m_nModelIndex;
    if (index == MI_COLLECTABLE1 || index == MI_MONEY ||
        index == MI_CARMINE || index == MI_NAUTICALMINE ||
        index == MI_BRIEFCASE || index == MI_BEACHBALL ||
        index == MI_MAGNOCRANE_HOOK || index == MI_WRECKING_BALL ||
        index == MI_CRANE_MAGNET || index == MI_MINI_MAGNET ||
        index == MI_CRANE_HARNESS || index == MI_WINDSOCK ||
        index == MI_FLARE)
        return true;
    if (index == 0x156 || index == 0x158 || index == 0x159)
        return true; // 0x157 excluded, TERAMATI
    if (GetType() == 4) {
        CAtomicModelInfo* atomic = model->AsAtomicModelInfoPtr();
        // Code-glass-ish test with bit11 masked out, as written.
        if (atomic && ((atomic->m_flags & 0x7000) | 0x800) == 0x2800)
            return true;
        if (FieldAt<uint8>(this, 0x1A4) & 0x1)
            return true;
    }
    if (CTrafficLights::IsMITrafficLight(index))
        return true;
    if (index == MI_SINGLESTREETLIGHTS1 ||
        index == MI_SINGLESTREETLIGHTS2 ||
        index == MI_SINGLESTREETLIGHTS3 ||
        index == MI_DOUBLESTREETLIGHTS)
        return true;
    for (int32 i = 0; i < model->m_num2dEffects; ++i) {
        if (model->Get2dEffect(i)->m_type == 0)
            return true;
    }
    return false;
}

// --- 2d effects ---

void CEntity::CreateEffects() {
    m_nFlags.bHasRoadsignText = 0;
    CBaseModelInfo* model = ModelOf(*this);
    for (int32 i = 0; i < model->m_num2dEffects; ++i) {
        C2dEffect* effect = model->Get2dEffect(i);
        switch (effect->m_type) {
        case 0: // light
            m_nFlags.bHasPreRenderEffects = 1;
            break;
        case 1: { // particle
            RwMatrixTag* matrix = nullptr;
            if (m_pRwObject)
                matrix = RwObjectMatrix(m_pRwObject);
            g_fx.CreateEntityFx(
                this, reinterpret_cast<char*>(effect) + 0x10,
                reinterpret_cast<RwV3d*>(&effect->m_posn), matrix);
            break;
        }
        case 3: // ped queue
            if (FieldAt<uint8>(effect, 0x34) == 5)
                CTheScripts::ScriptsForBrains
                    .RequestAttractorScriptBrainWithThisName(
                        reinterpret_cast<const char*>(effect) + 0x38);
            break;
        case 6: { // entry/exit
            CVector spawnLocal(FieldAt<float>(effect, 0x1C),
                               FieldAt<float>(effect, 0x20),
                               FieldAt<float>(effect, 0x24));
            CVector worldPos = TransformEntityPoint(*this, effect->m_posn);
            CVector worldSpawn = TransformEntityPoint(*this, spawnLocal);
            float headingDeg;
            if (m_pMat)
                headingDeg = std::atan2(-m_pMat->xy, m_pMat->yy) * 180.0f /
                             3.1415927410125732f;
            else
                headingDeg = m_transform.m_heading * 180.0f /
                             3.1415927410125732f;
            const uint8 extraFlags = FieldAt<uint8>(effect, 0x3A);
            if (extraFlags & 0x4) {
                // Quirk TERAMATI: the seed ANDs the day count
                // with the low bits of `this`, not RandomSeed.
                int32 days = CClock::ms_nGameClockDays;
                if (FieldAt<uint8>(effect, 0x38) >
                        FieldAt<uint8>(effect, 0x39) &&
                    CClock::ms_nGameClockHours <
                        FieldAt<uint8>(effect, 0x39))
                    --days;
                std::srand(static_cast<uint32>(days - 1) &
                           static_cast<uint32>(
                               reinterpret_cast<uintptr_t>(this)));
            }
            int32 index = CEntryExitManager::AddOne(
                worldPos.x, worldPos.y, worldPos.z,
                FieldAt<float>(effect, 0x10) + headingDeg,
                FieldAt<float>(effect, 0x14), FieldAt<float>(effect, 0x18),
                0.0f, worldSpawn.x, worldSpawn.y, worldSpawn.z,
                FieldAt<float>(effect, 0x28) + headingDeg,
                FieldAt<int16>(effect, 0x2C),
                FieldAt<uint8>(effect, 0x2E) | (extraFlags << 8),
                FieldAt<uint8>(effect, 0x2F), FieldAt<uint8>(effect, 0x38),
                FieldAt<uint8>(effect, 0x39), 0,
                reinterpret_cast<const char*>(effect) + 0x30);
            if (index == -1)
                break;
            char* entry = EntryExitAt(index);
            char* linked = FieldAt<char*>(entry, 0x38);
            if (!linked)
                break;
            if (FieldAt<uint8>(linked, 0x31) & 0x40)
                break;
            FieldAt<uint16>(entry, 0x30) &=
                static_cast<uint16>(~0x4000);
            break;
        }
        case 7: { // roadsign
            m_nFlags.bHasRoadsignText = 1;
            const uint16 flags = FieldAt<uint16>(effect, 0x24);
            char* text = FieldAt<char*>(effect, 0x28);
            RpAtomic* atomic = CCustomRoadsignMgr::CreateRoadsignAtomic(
                FieldAt<float>(effect, 0x10), FieldAt<float>(effect, 0x14),
                C2dEffect_RoadsignNumLines(CRoadsignAttrFlags{flags}), text,
                text + 0x10, text + 0x20, text + 0x30,
                C2dEffect_RoadsignNumLetters(CRoadsignAttrFlags{flags}),
                C2dEffect_RoadsignPalette(CRoadsignAttrFlags{flags}));
            RwFrame* frame = RwObjectFrame(
                reinterpret_cast<RwObject*>(atomic));
            static const RwV3d axisX = {1.0f, 0.0f, 0.0f}; // 0x750000
            static const RwV3d axisY = {0.0f, 1.0f, 0.0f}; // 0x75000C
            static const RwV3d axisZ = {0.0f, 0.0f, 1.0f}; // 0x750018
            RwFrameSetIdentity(frame);
            RwFrameRotate(frame, &axisZ, FieldAt<float>(effect, 0x20),
                          static_cast<RwOpCombineType>(0));
            RwFrameRotate(frame, &axisX, FieldAt<float>(effect, 0x18),
                          static_cast<RwOpCombineType>(2));
            RwFrameRotate(frame, &axisY, FieldAt<float>(effect, 0x1C),
                          static_cast<RwOpCombineType>(2));
            RwFrameTranslate(
                frame, reinterpret_cast<const RwV3d*>(&effect->m_posn),
                static_cast<RwOpCombineType>(2));
            RwFrameUpdateObjects(frame);
            FieldAt<RpAtomic*>(effect, 0x30) = atomic;
            break;
        }
        case 10: { // escalator
            CVector p0 = TransformEntityPoint(*this, effect->m_posn);
            CVector p1 = TransformEntityPoint(
                *this, CVector(FieldAt<float>(effect, 0x10),
                               FieldAt<float>(effect, 0x14),
                               FieldAt<float>(effect, 0x18)));
            CVector p2 = TransformEntityPoint(
                *this, CVector(FieldAt<float>(effect, 0x1C),
                               FieldAt<float>(effect, 0x20),
                               FieldAt<float>(effect, 0x24)));
            CVector p3 = TransformEntityPoint(
                *this, CVector(FieldAt<float>(effect, 0x28),
                               FieldAt<float>(effect, 0x2C),
                               FieldAt<float>(effect, 0x30)));
            // bGoingUp is inverted at the call (TERAMATI).
            CEscalators::AddOne(p0, p1, p2, p3,
                                FieldAt<bool>(effect, 0x34) == false, this);
            break;
        }
        default:
            break;
        }
    }
}

void CEntity::DestroyEffects() {
    CBaseModelInfo* model = ModelOf(*this);
    for (int32 i = 0; i < model->m_num2dEffects; ++i) {
        C2dEffect* effect = model->Get2dEffect(i);
        switch (effect->m_type) {
        case 1:
            g_fx.DestroyEntityFx(this);
            break;
        case 3:
            if (FieldAt<uint8>(effect, 0x34) == 5)
                CTheScripts::ScriptsForBrains
                    .MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
                        reinterpret_cast<const char*>(effect) + 0x38);
            break;
        case 6: {
            CVector worldPos = TransformEntityPoint(*this, effect->m_posn);
            int32 index = CEntryExitManager::FindNearestEntryExit(
                CVector2D(worldPos.x, worldPos.y), 1.5f, -1);
            if (index == -1)
                break;
            char* entry = EntryExitAt(index);
            if (FieldAt<uint16>(entry, 0x30) & 0x2000)
                FieldAt<uint16>(entry, 0x30) |= 0x8000;
            else
                CEntryExitManager::DeleteOne(index);
            break;
        }
        case 7: {
            RpAtomic* atomic = FieldAt<RpAtomic*>(effect, 0x30);
            if (!atomic)
                break;
            RwFrame* frame =
                RwObjectFrame(reinterpret_cast<RwObject*>(atomic));
            if (frame) {
                RpAtomicSetFrame(atomic, nullptr);
                RwFrameDestroy(frame);
            }
            RpAtomicDestroy(atomic);
            FieldAt<RpAtomic*>(effect, 0x30) = nullptr;
            break;
        }
        default:
            break;
        }
    }
}

// --- RwObject lifecycle ---

void CEntity::CreateRwObject() {
    if (!m_nFlags.bIsVisible)
        return;
    CBaseModelInfo* model = ModelOf(*this);
    if (m_nFlags.bRenderDamaged) {
        CDamageAtomicModelInfo::m_bCreateDamagedVersion = true;
        m_pRwObject = model->CreateInstance();
        CDamageAtomicModelInfo::m_bCreateDamagedVersion = false;
    } else {
        m_pRwObject = model->CreateInstance();
    }
    if (!m_pRwObject)
        return;
    if (GetType() == 1)
        ++gBuildings;
    RwMatrixTag* matrix = RwObjectMatrix(m_pRwObject);
    if (m_pMat)
        m_pMat->UpdateRwMatrix(matrix);
    else
        m_transform.UpdateRwMatrix(matrix);
    if (RwObjectType(m_pRwObject) == 2) {
        if (model->m_flags & 0x100) { // animated clump
            AddToMovingList(*this);
            if (m_pLod && m_pLod->m_pRwObject &&
                RwObjectType(m_pLod->m_pRwObject) == 2) {
                CAnimBlendAssociation* lodAssoc =
                    RpAnimBlendClumpGetFirstAssociation(
                        reinterpret_cast<RpClump*>(m_pLod->m_pRwObject));
                if (lodAssoc) {
                    CAnimBlendAssociation* assoc =
                        RpAnimBlendClumpGetFirstAssociation(
                            reinterpret_cast<RpClump*>(m_pRwObject));
                    if (assoc)
                        assoc->SetCurrentTime(lodAssoc->m_fCurrentTime);
                }
            }
        }
    } else if (RwObjectType(m_pRwObject) == 1) {
        if (CTagManager::IsTag(this))
            CTagManager::ResetAlpha(this);
    }
    model->AddRef();
    m_pLastRenderedLink = CStreaming::AddEntity(this);
    CreateEffects();
    RpAtomic* atomic = RwObjectType(m_pRwObject) == 1
                           ? reinterpret_cast<RpAtomic*>(m_pRwObject)
                           : GetFirstAtomic(
                                 reinterpret_cast<RpClump*>(m_pRwObject));
    if (!CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic))
        m_nFlags.bLightObject = 1;
}

void CEntity::AttachToRwObject(RwObject* object, bool updateMatrix) {
    if (!m_nFlags.bIsVisible)
        return;
    m_pRwObject = object;
    if (!object)
        return;
    if (updateMatrix) {
        if (!m_pMat) {
            AllocateMatrix();
            m_transform.UpdateMatrix(m_pMat);
        }
        m_pMat->UpdateMatrix(RwObjectMatrix(object));
    }
    CBaseModelInfo* model = ModelOf(*this);
    if (RwObjectType(object) == 2 && (model->m_flags & 0x100))
        AddToMovingList(*this);
    model->AddRef();
    m_pLastRenderedLink = CStreaming::AddEntity(this);
    CreateEffects();
}

void CEntity::DetachFromRwObject() {
    if (!m_pRwObject) {
        m_pRwObject = nullptr;
        return;
    }
    ModelOf(*this)->RemoveRef();
    CStreaming::RemoveEntity(m_pLastRenderedLink);
    m_pLastRenderedLink = nullptr;
    if (ShouldRemoveFromMovingList(*this))
        RemoveFromMovingList(*this);
    DestroyEffects();
    m_pRwObject = nullptr;
}

void CEntity::DeleteRwObject() {
    if (!m_pRwObject)
        return;
    if (RwObjectType(m_pRwObject) == 2) {
        RpAtomic* first =
            GetFirstAtomic(reinterpret_cast<RpClump*>(m_pRwObject));
        if (first && RpSkinGeometryGetSkin(AtomicGeometry(first)))
            RpClumpForAllAtomics(
                reinterpret_cast<RpClump*>(m_pRwObject),
                AtomicRemoveAnimFromSkinCB, nullptr);
        RpClumpDestroy(reinterpret_cast<RpClump*>(m_pRwObject));
    } else if (RwObjectType(m_pRwObject) == 1) {
        RwFrame* frame = RwObjectFrame(m_pRwObject);
        RpAtomicDestroy(reinterpret_cast<RpAtomic*>(m_pRwObject));
        RwFrameDestroy(frame);
    }
    m_pRwObject = nullptr;
    CBaseModelInfo* model = ModelOf(*this);
    model->RemoveRef();
    CStreaming::RemoveEntity(m_pLastRenderedLink);
    m_pLastRenderedLink = nullptr;
    if (GetType() == 1)
        --gBuildings;
    if (ShouldRemoveFromMovingList(*this))
        RemoveFromMovingList(*this);
    DestroyEffects();
    RemoveEscalatorsForEntity();
}

// --- Bounds ---

CRect CEntity::GetBoundRect() const {
    const CColModel* col = ColModelOf(*this);
    // Only four corners are transformed, not eight (quirk
    // TERAMATI): min, max, (max.x,min.y,min.z),
    // (min.x,max.y,max.z).
    CVector corners[4] = {
        col->m_boxBound.m_vecMin,
        col->m_boxBound.m_vecMax,
        CVector(col->m_boxBound.m_vecMax.x, col->m_boxBound.m_vecMin.y,
                col->m_boxBound.m_vecMin.z),
        CVector(col->m_boxBound.m_vecMin.x, col->m_boxBound.m_vecMax.y,
                col->m_boxBound.m_vecMax.z),
    };
    CRect rect(1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f);
    for (const CVector& corner : corners) {
        CVector world = TransformEntityPoint(*this, corner);
        rect.left = std::fmin(rect.left, world.x);
        rect.right = std::fmax(rect.right, world.x);
        rect.bottom = std::fmin(rect.bottom, world.y);
        rect.top = std::fmax(rect.top, world.y);
    }
    return rect;
}

CVector CEntity::GetBoundCentre() const {
    return TransformEntityPoint(
        *this, ColModelOf(*this)->m_sphereBound.m_vecCentre);
}

void CEntity::GetBoundCentre(CVector& out) const {
    out = GetBoundCentre();
}

void CEntity::UpdateRwFrame() {
    if (m_pRwObject)
        RwFrameUpdateObjects(RwObjectFrame(m_pRwObject));
}

void CEntity::UpdateRpHAnim() {
    // No null check on m_pRwObject in the original.
    RpAtomic* atomic =
        GetFirstAtomic(reinterpret_cast<RpClump*>(m_pRwObject));
    if (atomic && RpSkinGeometryGetSkin(AtomicGeometry(atomic)) &&
        !m_nFlags.bDontUpdateHierarchy)
        RpHAnimHierarchyUpdateMatrices(GetAnimHierarchyFromSkinClump(
            reinterpret_cast<RpClump*>(m_pRwObject)));
}

void CEntity::UpdateAnim() {
    m_nFlags.bDontUpdateHierarchy = 0;
    if (!m_pRwObject || RwObjectType(m_pRwObject) != 2)
        return;
    if (!RpAnimBlendClumpGetFirstAssociation(
            reinterpret_cast<RpClump*>(m_pRwObject)))
        return;
    if (GetType() == 4 && FieldAt<uint8>(this, 0x1A0) == 4) {
        RpAnimBlendClumpUpdateAnimations(
            reinterpret_cast<RpClump*>(m_pRwObject),
            CTimer::ms_fTimeStepNonClipped / 50.0f, true);
        return;
    }
    if (!m_nFlags.bOffscreen) {
        CVector centre = GetBoundCentre();
        m_nFlags.bOffscreen = !CameraIsSphereVisible(
            &TheCamera, centre,
            ColModelOf(*this)->m_sphereBound.m_fRadius);
    }
    RpAnimBlendClumpUpdateAnimations(
        reinterpret_cast<RpClump*>(m_pRwObject),
        CTimer::ms_fTimeStep / 50.0f, !m_nFlags.bOffscreen);
}

bool CEntity::GetIsOnScreen() {
    return CameraIsSphereVisible(
               &TheCamera, GetBoundCentre(),
               ColModelOf(*this)->m_sphereBound.m_fRadius) &
           1;
}

bool CEntity::DoesNotCollideWithFlyers() {
    const uint32 type = ModelOf(*this)->m_flags & 0x7800;
    if (type == 0x800 || type == 0x1000)
        return true;
    return (ModelOf(*this)->m_flags >> 10) & 1;
}

bool CEntity::GetIsTouching(CEntity* other) const {
    CVector a = GetBoundCentre();
    CVector b = other->GetBoundCentre();
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    const float radius =
        ColModelOf(*this)->m_sphereBound.m_fRadius +
        ColModelOf(*other)->m_sphereBound.m_fRadius;
    return dx * dx + dy * dy + dz * dz < radius * radius;
}

bool CEntity::GetIsTouching(const CVector& point, float radius) const {
    CVector centre = GetBoundCentre();
    const float dx = centre.x - point.x;
    const float dy = centre.y - point.y;
    const float dz = centre.z - point.z;
    const float total =
        ColModelOf(*this)->m_sphereBound.m_fRadius + radius;
    return dx * dx + dy * dy + dz * dz < total * total;
}

bool CEntity::IsVisible() {
    if (!m_pRwObject || !m_nFlags.bIsVisible)
        return false;
    return CameraIsSphereVisible(
               &TheCamera, GetBoundCentre(),
               ColModelOf(*this)->m_sphereBound.m_fRadius) &
           1;
}

bool CEntity::GetIsBoundingBoxOnScreen() {
    const CColModel* col = ColModelOf(*this);
    const CVector box[2] = {col->m_boxBound.m_vecMin,
                            col->m_boxBound.m_vecMax};
    // Two camera frustum points (TheCamera +0xB80) brought into
    // entity space through the inverse transform.
    CVector camPoints[2];
    if (m_pMat) {
        CMatrix inverse;
        Invert(*m_pMat, inverse);
        TransformVectors(reinterpret_cast<RwV3d*>(camPoints), 2, inverse,
                         reinterpret_cast<const RwV3d*>(
                             reinterpret_cast<const char*>(&TheCamera) +
                             0xB80));
    } else {
        CSimpleTransform inverse;
        inverse.Invert(m_transform);
        TransformVectors(reinterpret_cast<RwV3d*>(camPoints), 2, inverse,
                         reinterpret_cast<const RwV3d*>(
                             reinterpret_cast<const char*>(&TheCamera) +
                             0xB80));
    }
    for (int32 i = 0; i < 2; ++i) {
        // Corner chosen by the sign bits of the local point.
        CVector corner(
            std::signbit(camPoints[i].x) ? box[1].x : box[0].x,
            std::signbit(camPoints[i].y) ? box[1].y : box[0].y,
            std::signbit(camPoints[i].z) ? box[1].z : box[0].z);
        CVector world = TransformEntityPoint(*this, corner);
        const CVector normal =
            CameraField<CVector>(0xB80 + i * 0xC);
        const float constant = CameraField<float>(0xBE0 + i * 4);
        const float dot =
            world.x * normal.x + world.y * normal.y + world.z * normal.z;
        if (dot <= constant)
            continue;
        if (!CameraField<uint8>(0x968)) {
            ++numBBfailed;
            return false;
        }
        const CVector normal2 =
            CameraField<CVector>(0xBB0 + i * 0xC);
        const float constant2 = CameraField<float>(0xBF0 + i * 4);
        const float dot2 = world.x * normal2.x + world.y * normal2.y +
                           world.z * normal2.z;
        if (dot2 > constant2) {
            ++numBBfailed;
            return false;
        }
    }
    return true;
}

// --- PreRender / Render ---

namespace {

void StoreFlareShadow(CVector& pos, int16 r, int16 g, int16 b) {
    CShadows::StoreShadowToBeRendered(2, gpShadowExplosionTex, &pos, 8.0f,
                                      0.0f, 0.0f, -8.0f, 255,
                                      static_cast<uint8>(r),
                                      static_cast<uint8>(g),
                                      static_cast<uint8>(b), 20.0f, false,
                                      1.0f, nullptr, false);
}
void RegisterFlareCorona(CEntity* entity, const CVector& pos, uint8 r,
                         uint8 g, uint8 b, float size) {
    CCoronas::RegisterCorona(
        reinterpret_cast<uint64>(entity), nullptr, r, g, b, 255, pos, size,
        300.0f, gpCoronaTexture, 0, 1, 0, 0, 0.0f, false, 1.5f, false,
        15.0f, false, false);
}
float DistanceToCamera(const CVector& pos) {
    CVector cam = CameraPosition();
    const float dx = cam.x - pos.x;
    const float dy = cam.y - pos.y;
    const float dz = cam.z - pos.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

} // namespace

void CEntity::PreRender() {
    CBaseModelInfo* model = ModelOf(*this);
    CAtomicModelInfo* atomic = model->AsAtomicModelInfoPtr();
    if (model->m_num2dEffects)
        ProcessLightsForEntity();
    if (!(model->m_flags & 0x1)) { // hasBeenPreRendered
        model->m_flags |= 0x1;
        if (atomic && atomic->m_pRwObject &&
            RpMatFXAtomicQueryEffects(
                reinterpret_cast<RpAtomic*>(atomic->m_pRwObject)) &&
            AtomicGeometry(
                reinterpret_cast<RpAtomic*>(atomic->m_pRwObject)))
            RpGeometryForAllMaterials(
                static_cast<RpGeometry*>(AtomicGeometry(
                    reinterpret_cast<RpAtomic*>(atomic->m_pRwObject))),
                MaterialUpdateUVAnimCB, nullptr);
        model->IncreaseAlpha();
    }
    if (!m_nFlags.bHasPreRenderEffects)
        return;

    if (atomic && ((atomic->m_flags & 0x7800) == 0x800 ||
                   (atomic->m_flags & 0x7800) == 0x1000) &&
        !(GetType() == 4 && (FieldAt<uint8>(this, 0x1A4) & 0x40))) {
        CVector cam = CameraPosition();
        CVector pos = PositionOf(*this);
        const float dx = cam.x - pos.x;
        const float dy = cam.y - pos.y;
        CObject::fDistToNearestTree = std::fmin(
            CObject::fDistToNearestTree, std::sqrt(dx * dx + dy * dy));
        ModifyMatrixForTreeInWind();
    }

    const int32 type = GetType();
    if (type == 1) {
        if (atomic && (atomic->m_flags & 0x7800) == 0x4800)
            ModifyMatrixForCrane();
        return;
    }
    if (type != 4 && type != 5)
        return;

    if (type == 4) {
        const int32 index = m_nModelIndex;
        bool updateRw = false;
        if (index == MI_COLLECTABLE1) {
            CPickups::DoCollectableEffects(this);
            updateRw = true;
        } else if (index == MI_MONEY) {
            CPickups::DoMoneyEffects(this);
            updateRw = true;
        } else if (index == MI_CARMINE || index == MI_NAUTICALMINE ||
                   index == MI_BRIEFCASE) {
            if (FieldAt<uint8>(this, 0x1A4) & 0x1) {
                CPickups::DoMineEffects(this);
                updateRw = true;
            }
        } else if (index == 0x159) { // flare A
            CVector pos = PositionOf(*this);
            const float scale = (std::rand() & 0xF) * 0.0625f;
            StoreFlareShadow(pos, static_cast<int16>(scale * 200.0f),
                             static_cast<int16>(scale * 160.0f),
                             static_cast<int16>(scale * 120.0f));
            CPointLights::AddLight(0, pos, CVector(0, 0, 0), 8.0f, scale,
                                   scale * 0.8f, scale * 0.6f, 0, true,
                                   nullptr);
            RegisterFlareCorona(
                this, pos, static_cast<uint8>(scale * 255.0f),
                static_cast<uint8>(scale * 220.0f),
                static_cast<uint8>(scale * 190.0f), scale * 6.0f);
        } else if (index == MI_FLARE) { // flare B
            CVector pos = PositionOf(*this);
            const float scale =
                std::fmax((std::rand() & 0xF) * 0.0625f, 0.5f);
            const int16 v = static_cast<int16>(scale * 200.0f);
            StoreFlareShadow(pos, v, v, v);
            CPointLights::AddLight(0, pos, CVector(0, 0, 0), 32.0f, scale,
                                   scale, scale, 0, true, nullptr);
            const uint8 c = static_cast<uint8>(scale * 255.0f);
            RegisterFlareCorona(this, pos, c, c, c, scale * 6.0f);
        } else if (atomic &&
                   ((atomic->m_flags & 0x7000) | 0x800) == 0x2800 &&
                   (model->m_flags & 0x7800) != 0x2800) {
            CGlass::AskForObjectToBeRenderedInGlass(this);
            m_nFlags.bIsVisible = 0;
        } else if (FieldAt<uint8>(this, 0x1A4) & 0x1) {
            CPickups::DoPickUpEffects(this);
            updateRw = true;
        } else if (index == 0x158 || index == 0x156) { // motion streaks
            const float vx = FieldAt<float>(this, 0x68);
            const float vy = FieldAt<float>(this, 0x6C);
            if (std::sqrt(vx * vx + vy * vy) > 0.03f) {
                CVector pos = PositionOf(*this);
                bool skip = false;
                if (index == 0x158) {
                    float waterLevel;
                    if (CWaterLevel::GetWaterLevelNoWaves(
                            pos.x, pos.y, pos.z, &waterLevel, nullptr,
                            nullptr) &&
                        pos.z <= waterLevel)
                        skip = true;
                }
                if (!skip) {
                    CVector forward = CameraField<CVector>(0x970);
                    CVector offset(forward.x * 0.07f, forward.y * 0.07f,
                                   forward.z * 0.07f);
                    if (index == 0x158)
                        CMotionBlurStreaks::RegisterStreak(
                            reinterpret_cast<uint64>(this), 255, 160, 100,
                            255,
                            CVector(pos.x - offset.x, pos.y - offset.y,
                                    pos.z - offset.z),
                            CVector(pos.x + offset.x, pos.y + offset.y,
                                    pos.z + offset.z));
                    else
                        CMotionBlurStreaks::RegisterStreak(
                            reinterpret_cast<uint64>(this), 100, 100, 100,
                            255,
                            CVector(pos.x - offset.x, pos.y - offset.y,
                                    pos.z - offset.z),
                            CVector(pos.x + offset.x, pos.y + offset.y,
                                    pos.z + offset.z));
                }
            }
        } else if (index == MI_BEACHBALL) {
            CVector pos = PositionOf(*this);
            if (DistanceToCamera(pos) < 50.0f) {
                const uint16 c = FieldAt<uint16>(
                    CTimeCycle::m_CurrentColours, 0x48);
                CShadows::StoreShadowToBeRendered(
                    1, gpShadowPedTex, &pos, 0.4f, 0.0f, 0.0f, -0.4f,
                    static_cast<int16>(c), static_cast<uint8>(c),
                    static_cast<uint8>(c), static_cast<uint8>(c), 20.0f,
                    false, 1.0f, nullptr, false);
            }
        } else if (index == MI_MAGNOCRANE_HOOK ||
                   index == MI_WRECKING_BALL || index == MI_CRANE_MAGNET ||
                   index == MI_MINI_MAGNET || index == MI_CRANE_HARNESS) {
            CVector pos = PositionOf(*this);
            if (DistanceToCamera(pos) < 110.0f)
                CShadows::StoreShadowToBeRendered(
                    1, gpShadowPedTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 128,
                    128, 128, 128, 50.0f, false, 1.0f, nullptr, false);
        } else if (index == MI_WINDSOCK) {
            BuildWindSockMatrix();
        }
        if (updateRw)
            UpdateRwMatrixFromEntity(*this);
    }

    // Traffic / street lights (also reached by dummies).
    const int32 index = m_nModelIndex;
    if (index == MI_TRAFFICLIGHTS) {
        CTrafficLights::DisplayActualLight(this);
        CShadows::StoreShadowForPole(this, 2.957f, 0.147f, 0.0f, 16.0f,
                                     0.4f, 0);
    } else if (index == MI_TRAFFICLIGHTS_VERTICAL ||
               index == MI_TRAFFICLIGHTS_3 || index == MI_TRAFFICLIGHTS_4 ||
               index == MI_TRAFFICLIGHTS_5 ||
               index == MI_TRAFFICLIGHTS_GAY) {
        CTrafficLights::DisplayActualLight(this);
    } else if (index == MI_TRAFFICLIGHTS_MIAMI) {
        CTrafficLights::DisplayActualLight(this);
        CShadows::StoreShadowForPole(this, 4.81f, 0.0f, 0.0f, 16.0f, 0.4f,
                                     0);
    } else if (index == MI_TRAFFICLIGHTS_TWOVERTICAL) {
        CTrafficLights::DisplayActualLight(this);
        CShadows::StoreShadowForPole(this, 7.503f, 0.0f, 0.0f, 16.0f,
                                     0.4f, 0);
    } else if (index == MI_TRAFFICLIGHTS_VEGAS) {
        CTrafficLights::DisplayActualLight(this);
        CShadows::StoreShadowForPole(this, 7.5f, 0.2f, 0.0f, 16.0f, 0.4f,
                                     0);
    } else if (index == MI_SINGLESTREETLIGHTS1) {
        CShadows::StoreShadowForPole(this, 0.744f, 0.0f, 0.0f, 16.0f,
                                     0.4f, 0);
    } else if (index == MI_SINGLESTREETLIGHTS2) {
        CShadows::StoreShadowForPole(this, 0.043f, 0.0f, 0.0f, 16.0f,
                                     0.4f, 0);
    } else if (index == MI_SINGLESTREETLIGHTS3) {
        CShadows::StoreShadowForPole(this, 1.143f, 0.145f, 0.0f, 16.0f,
                                     0.4f, 0);
    } else if (index == MI_DOUBLESTREETLIGHTS) {
        CShadows::StoreShadowForPole(this, 0.0f, -0.048f, 0.0f, 16.0f,
                                     0.4f, 0);
    }
}

void CEntity::ModifyMatrixForTreeInWind() {
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;
    if (!m_pRwObject)
        return;
    RwFrame* frame = RwObjectFrame(m_pRwObject);
    const float wind = CWeather::Wind;
    float bend;
    if (wind < 0.5f) {
        const uint32 phaseIndex =
            (CTimer::m_snTimeInMilliseconds +
             static_cast<uint32>(reinterpret_cast<uintptr_t>(this))) &
            0xFFF;
        const float amp = wind < 0.2f ? 0.005f : 0.008f;
        bend = amp * std::sin(phaseIndex * 0.0015332031762227416f);
    } else {
        const uint32 idx =
            RandomSeed + CTimer::m_snTimeInMilliseconds * 8;
        const float frac = (idx & 0xFFF) * 0.000244140625f;
        const float a = WindTabel[(idx >> 12) & 0xF];
        const float b = WindTabel[((idx >> 12) + 1) & 0xF];
        bend = wind * ((1.0f + a * (1.0f - frac) + b * frac) * 0.015f);
    }
    frame->modelling.at.x = bend;
    if ((ModelOf(*this)->m_flags & 0x7800) == 0x1000) { // palm
        bend += wind * 0.03f;
        frame->modelling.at.x = bend;
    }
    frame->modelling.at.x = CWeather::WindDir.x * bend;
    frame->modelling.at.y = CWeather::WindDir.y * bend;
    CWindModifiers::FindWindModifier(PositionOf(*this),
                                     &frame->modelling.at.x,
                                     &frame->modelling.at.y);
    if (m_pRwObject)
        RwFrameUpdateObjects(RwObjectFrame(m_pRwObject));
}

void CEntity::ModifyMatrixForCrane() {
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;
    if (!m_pRwObject)
        return;
    CMatrix matrix(&RwObjectFrame(m_pRwObject)->modelling, false);
    matrix.SetRotateZOnly((CTimer::m_snTimeInMilliseconds & 0x3FF) *
                          0.006132812704890966f);
    matrix.UpdateRW();
    if (m_pRwObject)
        RwFrameUpdateObjects(RwObjectFrame(m_pRwObject));
}

void CEntity::PreRenderForGlassWindow() {
    if ((ModelOf(*this)->m_flags & 0x7800) != 0x2800) {
        CGlass::AskForObjectToBeRenderedInGlass(this);
        m_nFlags.bIsVisible = 0;
    }
}

void CEntity::BuildWindSockMatrix() {
    CVector dir(-(CWeather::WindDir.x + 0.01f),
                -(CWeather::WindDir.y + 0.01f), 0.1f);
    dir.Normalise();
    CVector right = CrossProduct(CVector(0, 0, 1), dir);
    right.Normalise();
    CVector up = CrossProduct(dir, right);
    CMatrix& matrix = GetMatrix();
    matrix.xx = right.x;
    matrix.yx = right.y;
    matrix.zx = right.z;
    matrix.xy = dir.x;
    matrix.yy = dir.y;
    matrix.zy = dir.z;
    matrix.xz = up.x;
    matrix.yz = up.y;
    matrix.zz = up.z;
    UpdateRwMatrixFromEntity(*this);
}

void CEntity::RenderEffects() {
    if (!m_nFlags.bHasRoadsignText)
        return;
    CBaseModelInfo* model = ModelOf(*this);
    // Count cached before the loop in the original (ldrb
    // model+0x27 once, cmp/b.ne against the register); a sink
    // mutating m_num2dEffects does not change the trip count.
    const int32 numEffects = model->m_num2dEffects;
    for (int32 i = 0; i < numEffects; ++i) {
        C2dEffect* effect = model->Get2dEffect(i);
        if (effect->m_type == 7)
            CCustomRoadsignMgr::RenderRoadsignAtomic(
                FieldAt<RpAtomic*>(effect, 0x30),
                CameraPositionRef());
    }
}

void CEntity::Render() {
    if (!m_pRwObject)
        return;
    if (RwObjectType(m_pRwObject) == 1 && CTagManager::IsTag(this)) {
        CTagManager::RenderTagForPC(
            reinterpret_cast<RpAtomic*>(m_pRwObject));
        return;
    }
    int32 savedRenderState = 0;
    const bool jellyfish =
        m_nModelIndex == MI_JELLYFISH || m_nModelIndex == MI_JELLYFISH01;
    if (jellyfish) {
        RwRenderStateGet(static_cast<RwRenderState>(30),
                         &savedRenderState);
        RwRenderStateSet(static_cast<RwRenderState>(30), nullptr);
    }
    m_nFlags.bImBeingRendered = 1;
    if (RwObjectType(m_pRwObject) == 1) {
        auto* render = FieldAt<void (*)(RpAtomic*)>(m_pRwObject, 0x70);
        render(reinterpret_cast<RpAtomic*>(m_pRwObject));
    } else {
        RpClumpRender(reinterpret_cast<RpClump*>(m_pRwObject));
    }
    CStreaming::RenderEntity(m_pLastRenderedLink);
    RenderEffects();
    if (jellyfish)
        RwRenderStateSet(
            static_cast<RwRenderState>(30),
            reinterpret_cast<void*>(
                static_cast<uintptr_t>(savedRenderState)));
    m_nFlags.bImBeingRendered = 0;
}

// --- World sector lists ---

void CEntity::Add() {
    CRect rect = GetBoundRect();
    Add(rect);
}

namespace {

struct ClampedRect {
    float left, top, right, bottom;
};
ClampedRect ClampRect(const CRect& rect) {
    ClampedRect out;
    out.left = std::fmax(rect.left, -3000.0f);
    out.right = rect.right < 3000.0f ? rect.right : 2999.0f;
    out.bottom = std::fmax(rect.bottom, -3000.0f);
    out.top = rect.top > 3000.0f ? 2999.0f : rect.top;
    return out;
}
int32 ClampSector(int32 value) {
    if (value < 0)
        value = 0;
    return value < 119 ? value : 119;
}
// List head for this entity type in sector (x, y); nullptr for
// types outside 1..5, which the original dereferences (crash
// quirk, reproduced). Building/dummy use the sector array,
// vehicle/ped/object the repeat sectors.
void** SectorList(CEntity& entity, int32 x, int32 y, bool& single) {
    switch (entity.GetType()) {
    case 1:
        single = true;
        return reinterpret_cast<void**>(
            &CWorld::ms_aSectors[ClampSector(y) * 120 + ClampSector(x)]
                 .buildings);
    case 2:
        single = false;
        return reinterpret_cast<void**>(
            &CWorld::ms_aRepeatSectors[((y & 0xF) << 4) | (x & 0xF)]
                 .vehicles);
    case 3:
        single = false;
        return reinterpret_cast<void**>(
            &CWorld::ms_aRepeatSectors[((y & 0xF) << 4) | (x & 0xF)].peds);
    case 4:
        single = false;
        return reinterpret_cast<void**>(
            &CWorld::ms_aRepeatSectors[((y & 0xF) << 4) | (x & 0xF)]
                 .objects);
    case 5:
        single = false;
        return reinterpret_cast<void**>(
            &CWorld::ms_aSectors[ClampSector(y) * 120 + ClampSector(x)]
                 .dummies);
    default:
        single = false;
        return nullptr;
    }
}
void InsertSingle(CPtrNodeSingleLink** head, CEntity* entity) {
    CPtrNodeSingleLink* node = new CPtrNodeSingleLink;
    node->item = entity;
    node->next = *head;
    *head = node;
}
void InsertDouble(CPtrNodeDoubleLink** head, CEntity* entity) {
    CPtrNodeDoubleLink* node = new CPtrNodeDoubleLink;
    node->item = entity;
    node->prev = nullptr;
    node->next = *head;
    if (node->next)
        node->next->prev = node;
    *head = node;
}
void RemoveSingle(CPtrNodeSingleLink** head, CEntity* entity) {
    CPtrNodeSingleLink* prev = nullptr;
    for (CPtrNodeSingleLink* node = *head; node; node = node->next) {
        if (node->item == entity) {
            if (*head == node)
                *head = node->next;
            else if (prev)
                prev->next = node->next;
            delete node;
            return;
        }
        prev = node;
    }
}
void RemoveDouble(CPtrNodeDoubleLink** head, CEntity* entity) {
    for (CPtrNodeDoubleLink* node = *head; node; node = node->next) {
        if (node->item != entity)
            continue;
        if (*head == node)
            *head = node->next;
        if (node->prev)
            node->prev->next = node->next;
        if (node->next)
            node->next->prev = node->prev;
        delete node;
        return;
    }
}

} // namespace

void CEntity::Add(const CRect& rect) {
    ClampedRect r = ClampRect(rect);
    if (m_nFlags.bIsBIGBuilding) {
        const int32 yStart = static_cast<int32>(r.bottom / 200.0f + 15.0f);
        const int32 yEnd = static_cast<int32>(r.top / 200.0f + 15.0f);
        const int32 xStart = static_cast<int32>(r.left / 200.0f + 15.0f);
        const int32 xEnd = static_cast<int32>(r.right / 200.0f + 15.0f);
        for (int32 y = yStart; y <= yEnd; ++y)
            for (int32 x = xStart; x <= xEnd; ++x)
                InsertSingle(&CWorld::ms_aLodPtrLists[y * 30 + x], this);
        return;
    }
    const int32 yStart =
        static_cast<int32>(std::floor(r.bottom / 50.0f + 60.0f));
    const int32 yEnd =
        static_cast<int32>(std::floor(r.top / 50.0f + 60.0f));
    const int32 xStart =
        static_cast<int32>(std::floor(r.left / 50.0f + 60.0f));
    const int32 xEnd =
        static_cast<int32>(std::floor(r.right / 50.0f + 60.0f));
    for (int32 y = yStart; y <= yEnd; ++y) {
        for (int32 x = xStart; x <= xEnd; ++x) {
            bool single;
            void** head = SectorList(*this, x, y, single);
            if (single)
                InsertSingle(
                    reinterpret_cast<CPtrNodeSingleLink**>(head), this);
            else
                InsertDouble(
                    reinterpret_cast<CPtrNodeDoubleLink**>(head), this);
        }
    }
}

void CEntity::Remove() {
    CRect rect = GetBoundRect();
    ClampedRect r = ClampRect(rect);
    if (m_nFlags.bIsBIGBuilding) {
        const int32 yStart = static_cast<int32>(r.bottom / 200.0f + 15.0f);
        const int32 yEnd = static_cast<int32>(r.top / 200.0f + 15.0f);
        const int32 xStart = static_cast<int32>(r.left / 200.0f + 15.0f);
        const int32 xEnd = static_cast<int32>(r.right / 200.0f + 15.0f);
        for (int32 y = yStart; y <= yEnd; ++y)
            for (int32 x = xStart; x <= xEnd; ++x)
                RemoveSingle(&CWorld::ms_aLodPtrLists[y * 30 + x], this);
        return;
    }
    const int32 yStart =
        static_cast<int32>(std::floor(r.bottom / 50.0f + 60.0f));
    const int32 yEnd =
        static_cast<int32>(std::floor(r.top / 50.0f + 60.0f));
    const int32 xStart =
        static_cast<int32>(std::floor(r.left / 50.0f + 60.0f));
    const int32 xEnd =
        static_cast<int32>(std::floor(r.right / 50.0f + 60.0f));
    for (int32 y = yStart; y <= yEnd; ++y) {
        for (int32 x = xStart; x <= xEnd; ++x) {
            bool single;
            void** head = SectorList(*this, x, y, single);
            if (single)
                RemoveSingle(
                    reinterpret_cast<CPtrNodeSingleLink**>(head), this);
            else
                RemoveDouble(
                    reinterpret_cast<CPtrNodeDoubleLink**>(head), this);
        }
    }
}

bool CEntity::LivesInThisNonOverlapSector(int32 x, int32 y) {
    CRect rect = GetBoundRect();
    const float centreX = (rect.left + rect.right) * 0.5f;
    const float centreY = (rect.bottom + rect.top) * 0.5f;
    const int32 sectorX =
        static_cast<int32>(std::floor(centreX / 50.0f + 60.0f));
    const int32 sectorY =
        static_cast<int32>(std::floor(centreY / 50.0f + 60.0f));
    return sectorX == x && sectorY == y;
}

float CEntity::GetDistanceFromCentreOfMassToBaseOfModel() {
    return -GetColModel().m_boxBound.m_vecMin.z;
}

CColModel& CEntity::GetColModel() {
    if (GetType() == 2) {
        const int8 special = FieldAt<int8>(this, 0x5EF);
        if (special >= 0)
            return CVehicle::m_aSpecialColModel[special];
    }
    return *ColModelOf(*this);
}

void CEntity::SetupBigBuilding() {
    // flags &= ~0x102 (clear bCollisionProcessed and
    // bIsBIGBuilding), then |= 0x10100 (set bIsBIGBuilding and
    // bDontCastShadowsOn) (TERAMATI masks).
    uint64& flags = *reinterpret_cast<uint64*>(&m_nFlags);
    flags &= ~static_cast<uint64>(0x102);
    flags |= 0x10100;
    ModelOf(*this)->m_flags |= 0x20; // isLod
}

void CEntity::ModifyMatrixForBannerInWind() {
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;
    const float wind = CWeather::Wind;
    float amp = wind < 0.8f ? 0.43f : 0.66f;
    if (wind < 0.1f)
        amp = 0.2f;
    CVector pos = PositionOf(*this);
    const uint32 idx =
        (static_cast<uint32>(static_cast<int32>(pos.x + pos.y)) << 10) +
        (CTimer::m_snTimeInMilliseconds << 4);
    const float a = BannerWindTabel[(idx >> 11) & 0x1F];
    const float b = BannerWindTabel[((idx >> 11) + 1) & 0x1F];
    const float frac = (idx & 0x7F0) * 0.00048828125f;
    const float interp = a - frac * a + b * frac;
    const float bend = amp * interp;
    const float upZ = std::sqrt(1.0f - bend * bend);
    CMatrix& matrix = GetMatrix();
    CVector cross = CrossProduct(CVector(matrix.xy, matrix.yy, matrix.zy),
                                 CVector(matrix.xz, matrix.yz, matrix.zz));
    CVector flat(cross.x, cross.y, 0.0f);
    flat.Normalise();
    CVector w(bend * flat.x, bend * flat.y, upZ);
    CVector right = CrossProduct(CVector(matrix.xy, matrix.yy, matrix.zy),
                                 w);
    matrix.xx = right.x;
    matrix.yx = right.y;
    matrix.zx = right.z;
    matrix.xz = w.x;
    matrix.yz = w.y;
    matrix.zz = w.z;
    UpdateRwMatrixFromEntity(*this);
}

namespace {
// File-local helpers of Entity.cpp in the original:
// SetCompAlphaCB 0x4CEF04, SetAtomicAlpha 0x4CE0A4.
RpMaterial* SetCompAlphaCB(RpMaterial* material, void* data) {
    FieldAt<uint8>(material, 0xB) =
        static_cast<uint8>(reinterpret_cast<intptr_t>(data));
    return material;
}
RpAtomic* SetAtomicAlpha(RpAtomic* atomic, void* data) {
    void* geometry = AtomicGeometry(atomic);
    FieldAt<uint32>(geometry, 0x10) |= 0x40;
    RpGeometryForAllMaterials(static_cast<RpGeometry*>(geometry),
                              SetCompAlphaCB, data);
    return atomic;
}
} // namespace

void CEntity::SetRwObjectAlpha(int32 alpha) {
    if (!m_pRwObject)
        return;
    void* data = reinterpret_cast<void*>(static_cast<intptr_t>(alpha));
    if (RwObjectType(m_pRwObject) == 2) {
        RpClumpForAllAtomics(reinterpret_cast<RpClump*>(m_pRwObject),
                             SetAtomicAlpha, data);
    } else if (RwObjectType(m_pRwObject) == 1) {
        void* geometry =
            AtomicGeometry(reinterpret_cast<RpAtomic*>(m_pRwObject));
        FieldAt<uint32>(geometry, 0x10) |= 0x40;
        RpGeometryForAllMaterials(static_cast<RpGeometry*>(geometry),
                                  SetCompAlphaCB, data);
    }
}

CVector CEntity::FindTriggerPointCoors(int32 index) {
    CBaseModelInfo* model = ModelOf(*this);
    for (int32 i = 0; i < model->m_num2dEffects; ++i) {
        C2dEffect* effect = model->Get2dEffect(i);
        if (effect->m_type == 8 && FieldAt<int32>(effect, 0x10) == index)
            return GetMatrix() * effect->m_posn;
    }
    return CVector(0, 0, 0);
}

void CEntity::CalculateBBProjection(CVector* a, CVector* b, CVector* c,
                                    CVector* d) {
    CMatrix& matrix = GetMatrix();
    const CColModel* col = ColModelOf(*this);
    const float extent[3] = {
        std::fmax(col->m_boxBound.m_vecMax.x, -col->m_boxBound.m_vecMin.x),
        std::fmax(col->m_boxBound.m_vecMax.y, -col->m_boxBound.m_vecMin.y),
        std::fmax(col->m_boxBound.m_vecMax.z, -col->m_boxBound.m_vecMin.z),
    };
    // 2D lengths of the three basis columns.
    const float length[3] = {
        std::sqrt(matrix.xx * matrix.xx + matrix.yx * matrix.yx),
        std::sqrt(matrix.xy * matrix.xy + matrix.yy * matrix.yy),
        std::sqrt(matrix.xz * matrix.xz + matrix.yz * matrix.yz),
    };
    const float size[3] = {2.0f * length[0] * extent[0],
                           2.0f * length[1] * extent[1],
                           2.0f * length[2] * extent[2]};
    int32 axis;
    if (size[0] > size[1] && size[0] > size[2])
        axis = 0;
    else if (size[1] > size[2])
        axis = 1;
    else
        axis = 2;
    const float columns[3][2] = {{matrix.xx, matrix.yx},
                                 {matrix.xy, matrix.yy},
                                 {matrix.xz, matrix.yz}};
    const int32 other1 = axis == 0 ? 1 : 0;
    const int32 other2 = axis == 2 ? 1 : 2;
    // The original's three branches permute which other axis
    // feeds which term; the mapping below follows the register
    // flow of each branch (TERAMATI).
    CVector dir(columns[axis][0], columns[axis][1], 0.0f);
    dir.Normalise();
    CVector pos = PositionOf(*this);
    CVector centre1(pos.x + extent[axis] * columns[axis][0],
                    pos.y + extent[axis] * columns[axis][1], pos.z);
    CVector centre2(pos.x - extent[axis] * columns[axis][0],
                    pos.y - extent[axis] * columns[axis][1], pos.z);
    const float proj1 =
        extent[other1] * (dir.x * columns[other1][0] +
                          dir.y * columns[other1][1]);
    const float proj1Neg =
        extent[other1] * (dir.y * columns[other1][1] -
                          dir.x * columns[other1][0]);
    const float proj2 =
        extent[other2] * (dir.x * columns[other2][0] +
                          dir.y * columns[other2][1]);
    // Quirk TERAMATI: extent[other1] scales only the first
    // term inside the parentheses.
    const float tail = std::fabs(
        extent[other2] * (extent[other1] * columns[other2][1] -
                          dir.y * columns[other2][0]));
    // Common tail: widen both centres along dir by
    // |proj1| + |proj2|, then offset perpendicular by
    // |proj1Neg| + tail. Signs follow the original exactly.
    const float widen = std::fabs(proj1) + std::fabs(proj2);
    const float perp = std::fabs(proj1Neg) + tail;
    CVector along(dir.x * widen, dir.y * widen, 0.0f);
    CVector side(dir.y * perp, -dir.x * perp, 0.0f);
    *a = CVector(centre1.x + along.x - side.x,
                 centre1.y + along.y + side.y, pos.z);
    *b = CVector(centre1.x + along.x + side.x,
                 centre1.y + along.y - side.y, pos.z);
    *c = CVector(centre2.x - along.x + side.x,
                 centre2.y - along.y - side.y, pos.z);
    *d = CVector(centre2.x - along.x - side.x,
                 centre2.y - along.y + side.y, pos.z);
}

C2dEffect* CEntity::GetRandom2dEffect(int32 type, uint8 checkEmpty) {
    CBaseModelInfo* model = ModelOf(*this);
    C2dEffect* found[32];
    int32 count = 0;
    for (int32 i = 0; i < model->m_num2dEffects; ++i) {
        C2dEffect* effect = model->Get2dEffect(i);
        if (effect->m_type != type)
            continue;
        if (checkEmpty &&
            !GetPedAttractorManager()->HasEmptySlot(effect, this))
            continue;
        if (count <= 31)
            found[count++] = effect;
    }
    if (!count)
        return nullptr;
    const float pick = (std::rand() & 0xFFFF) * 1.52587890625e-05f *
                       static_cast<float>(count);
    return found[static_cast<int32>(pick)];
}

// --- References (Core/references.cpp) ---

namespace {

// When the free list is empty, RegisterReference scavenges
// reference nodes from pool entities whose reference does not
// point back at themselves, in ped/vehicle/object pool order
// (TERAMATI). Returns a node taken from the free list head, or
// nullptr when nothing could be scavenged.
CReference* TakeReferenceNode() {
    if (CReferences::pEmptyList) {
        CReference* node = CReferences::pEmptyList;
        CReferences::pEmptyList = node->pNext;
        return node;
    }
    struct PoolSpec {
        CEntityPool* pool;
        int32 stride;
    };
    const PoolSpec pools[3] = {{ms_pPedPool, 0x9C8},
                               {ms_pVehiclePool, 0xC68},
                               {ms_pObjectPool, 0x220}};
    for (const PoolSpec& spec : pools) {
        CEntityPool* pool = spec.pool;
        CReference* scavenged = nullptr;
        for (int32 i = pool->size - 1; i >= 0; --i) {
            if (pool->byteMap[i] < 0)
                continue;
            char* object = pool->objects + i * spec.stride;
            if (!object)
                continue;
            CReference** head =
                reinterpret_cast<CReference**>(object + 0x38);
            CReference* node = *head;
            if (!node)
                continue;
            CReference* prev = nullptr;
            while (node) {
                CReference* next = node->pNext;
                if (*node->ppReferenceAddress !=
                    reinterpret_cast<CEntity*>(object)) {
                    *head = next;
                    node->pNext = CReferences::pEmptyList;
                    CReferences::pEmptyList = node;
                    node->ppReferenceAddress = nullptr;
                    scavenged = node;
                    prev = node;
                } else {
                    head = &node->pNext;
                }
                node = next;
            }
            if (scavenged)
                break;
            (void)prev;
        }
        if (CReferences::pEmptyList) {
            CReference* node = CReferences::pEmptyList;
            CReferences::pEmptyList = node->pNext;
            return node;
        }
    }
    return nullptr;
}

} // namespace

void CEntity::RegisterReference(CEntity** ref) {
    // Buildings without an IPL index and without the flag bits
    // 0x440 in the uint16 at +0x2A never take references
    // (TERAMATI; the +0x2A field name is BELUM TERBUKTI).
    if (GetType() == 1 && !(FieldAt<uint16>(this, 0x2A) & 0x440) &&
        m_iplIndex == 0)
        return;
    for (CReference* node = pReferences; node; node = node->pNext) {
        if (node->ppReferenceAddress == ref)
            return;
    }
    CReference* node = TakeReferenceNode();
    if (!node)
        return;
    node->pNext = pReferences;
    pReferences = node;
    node->ppReferenceAddress = ref;
}

void CEntity::PruneReferences() {
    CReference** head = &pReferences;
    while (*head) {
        CReference* node = *head;
        if (*node->ppReferenceAddress == this) {
            head = &node->pNext;
            continue;
        }
        *head = node->pNext;
        node->pNext = CReferences::pEmptyList;
        CReferences::pEmptyList = node;
        node->ppReferenceAddress = nullptr;
    }
}

void CEntity::CleanUpOldReference(CEntity** ref) {
    CReference** head = &pReferences;
    while (*head) {
        CReference* node = *head;
        if (node->ppReferenceAddress == ref) {
            *head = node->pNext;
            node->pNext = CReferences::pEmptyList;
            CReferences::pEmptyList = node;
            node->ppReferenceAddress = nullptr;
            return;
        }
        head = &node->pNext;
    }
}

void CEntity::ResolveReferences() {
    for (CReference* node = pReferences; node; node = node->pNext) {
        if (*node->ppReferenceAddress == this)
            *node->ppReferenceAddress = nullptr;
    }
    if (!pReferences)
        return;
    CReference* tail = pReferences;
    while (true) {
        CReference* next = tail->pNext;
        tail->ppReferenceAddress = nullptr;
        if (!next)
            break;
        tail = next;
    }
    tail->pNext = CReferences::pEmptyList;
    CReferences::pEmptyList = pReferences;
    pReferences = nullptr;
}

// --- Lighting ---

bool CEntity::SetupLighting() {
    if (!m_nFlags.bLightObject)
        return false;
    ActivateDirectional();
    const CVector& pos = PositionRef(*this);
    float brightness = CPointLights::GenerateLightsAffectingObject(
        &pos, nullptr, this);
    SetLightColoursForPedsCarsAndObjects(brightness * 0.5f);
    return true;
}

void CEntity::RemoveLighting(bool reset) {
    if (!reset)
        return;
    SetAmbientColours();
    DeActivateDirectional();
    CPointLights::RemoveLightsAffectingObject();
}

void CEntity::RemoveEscalatorsForEntity() {
    for (int32 i = 0; i < 32; ++i) {
        char* escalator = CEscalators::aArray + i * 0x208;
        if (!FieldAt<uint8>(escalator, 0x80))
            continue;
        if (FieldAt<CEntity*>(escalator, 0xB0) != this)
            continue;
        if (FieldAt<uint8>(escalator, 0x81)) {
            // The original reloads the step count after
            // every step and compares j against the fresh
            // sum (TERAMATI 0x6CA988); a count mutated by
            // CWorld::Remove/the virtual destructor ends
            // or extends the loop.
            for (int32 j = 0;; ++j) {
                const int32 count =
                    FieldAt<int32>(escalator, 0x84) +
                    FieldAt<int32>(escalator, 0x88) +
                    FieldAt<int32>(escalator, 0x8C);
                if (j >= count)
                    break;
                CEntity* step =
                    FieldAt<CEntity*>(escalator, 0xB8 + j * 8);
                if (!step)
                    continue;
                CWorld::Remove(step);
                step = FieldAt<CEntity*>(escalator, 0xB8 + j * 8);
                deletingEscalator = true;
                if (step) {
                    // Virtual deleting destructor (vtable slot 1).
                    auto* dtor = FieldAt<void (*)(CEntity*)>(
                        *reinterpret_cast<char**>(step), 0x8);
                    dtor(step);
                }
                FieldAt<CEntity*>(escalator, 0xB8 + j * 8) = nullptr;
                deletingEscalator = false;
            }
            FieldAt<uint8>(escalator, 0x81) = 0;
        }
        FieldAt<uint8>(escalator, 0x80) = 0;
    }
}

// --- ProcessLightsForEntity (Renderer/Coronas.cpp) ---
// Light 2d-effect attr offsets (effect-relative, TERAMATI):
// colour +0x10..0x12, corona range +0x14, point-light range
// +0x18, corona size +0x1C, flags uint16 +0x24, subtype
// +0x26, corona type/flare +0x27/+0x28, direction int8
// +0x2B..0x2D, texture +0x30.

void CEntity::ProcessLightsForEntity() {
    const float minutes =
        CClock::ms_nGameClockHours * 60.0f + CClock::ms_nGameClockMinutes +
        CClock::ms_nGameClockSeconds / 60.0f;
    float night;
    if (minutes < 360.0f)
        night = 1.0f;
    else if (minutes < 420.0f)
        night = (420.0f - minutes) / 60.0f;
    else if (minutes < 1200.0f)
        night = 0.0f;
    else if (minutes >= 1260.0f)
        night = 1.0f;
    else
        night = 1.0f + (1260.0f - minutes) / -60.0f;

    uint64 flags;
    std::memcpy(&flags, &m_nFlags, sizeof(flags));
    if ((flags & 0x280) != 0x80) // visible and not distance-fade
        return;
    if (GetType() == 2) {
        if (FieldAt<uint8>(this, 0x67) & 0x20)
            return;
    } else if (m_pMat && m_pMat->zz < 0.96f) {
        return;
    }
    CBaseModelInfo* model = ModelOf(*this);
    if (!model->m_num2dEffects)
        return;

    static const uint16 kSeedTable[8] = {0,     27034, 43861, 52326,
                                         64495, 38437, 21930, 39117};
    for (int32 i = 0; i < model->m_num2dEffects; ++i) {
        C2dEffect* effect = model->Get2dEffect(i);
        if (effect->m_type == 4) { // sun glare
            if (CWeather::SunGlare < 0.0f)
                continue;
            CVector pos = TransformEntityPoint(*this, effect->m_posn);
            CVector entityPos = PositionOf(*this);
            CVector dir(pos.x - entityPos.x, pos.y - entityPos.y,
                        pos.z - entityPos.z);
            dir.Normalise();
            CVector cam = CameraPosition();
            const float dx = cam.x - pos.x;
            const float dy = cam.y - pos.y;
            const float dz = cam.z - pos.z;
            const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            CVector vec(dir.x + dx * (2.0f / dist),
                        dir.y + dy * (2.0f / dist),
                        dir.z + dz * (2.0f / dist));
            vec.Normalise();
            const CVector& sun =
                CTimeCycle::m_VectorToSun[CTimeCycle::m_CurrentStoredValue];
            const float dot = vec.x * sun.x + vec.y * sun.y + vec.z * sun.z;
            if (dot >= -0.0f)
                continue;
            const float intensity =
                std::sqrt(-dot) * CWeather::SunGlare;
            pos.x += dx * (2.0f / dist);
            pos.y += dy * (2.0f / dist);
            pos.z += dz * (2.0f / dist);
            auto channel = [&](std::size_t offset) {
                return static_cast<uint8>(
                    intensity *
                    (FieldAt<uint16>(CTimeCycle::m_CurrentColours, offset) +
                     510) /
                    3.0f);
            };
            CCoronas::RegisterCorona(
                reinterpret_cast<uint64>(reinterpret_cast<char*>(this) +
                                         0x21 + i),
                nullptr, channel(0x30), channel(0x32), channel(0x34), 255,
                pos, std::sqrt(dist) * CWeather::SunGlare * 0.5f, 120.0f,
                gpCoronaTexture, 0, 0, 0, 0, 0.0f, false, 1.5f, false,
                15.0f, false, false);
            continue;
        }
        if (effect->m_type != 0)
            continue;

        CVector pos = TransformEntityPoint(*this, effect->m_posn);
        uint32 seed = RandomSeed;
        const uint16 lightFlags = FieldAt<uint16>(effect, 0x24);
        bool on;
        float intensityScale;
        if ((~lightFlags & 0x60) == 0) {
            on = true;
            intensityScale = 1.0f;
        } else if (night < 1.0f && (lightFlags & 0x20)) {
            on = true;
            intensityScale = 1.0f - night;
        } else {
            on = night > 0.0f && (lightFlags & 0x40);
            intensityScale = on ? night : 1.0f;
        }
        const uint8 subtype = FieldAt<uint8>(effect, 0x26);
        bool coronaDone = false;
        bool normalCorona = false;
        if (!on && !(subtype == 2 && CWeather::WetRoads > 0.5f)) {
            CGameLogic::LaRiotsActiveHere();
            coronaDone = true;
        } else if (subtype > 13) {
            CGameLogic::LaRiotsActiveHere();
            coronaDone = true;
        } else {
            seed ^= kSeedTable[i & 7];
            bool flickerOff = false; // w24
            bool decay = false;      // w28
            bool lit = true;         // w26
            float flickerScale = 1.0f; // s9
            const uint32 time = CTimer::m_snTimeInMilliseconds;
            auto randomFlicker = [&](uint32 mixed) {
                const uint32 bits =
                    ((mixed & 0x60) & ~3u) | ((seed ^ (time >> 11)) & 3);
                flickerOff = (mixed & 0x60) == 0;
                lit = bits != 0;
            };
            switch (subtype) {
            case 0:
                break;
            case 1:
            case 2:
                randomFlicker(time ^ seed);
                break;
            case 3: {
                const uint32 t = time + (static_cast<uint32>(i) << 7);
                decay = (t & 0x200) == 0;
                lit = (t >> 9) & 1;
                break;
            }
            case 4: {
                const uint32 t = time + (static_cast<uint32>(i) << 8);
                decay = (t & 0x400) == 0;
                lit = (t >> 10) & 1;
                break;
            }
            case 5: {
                const uint32 t = time + (static_cast<uint32>(i) << 9);
                decay = (t & 0x800) == 0;
                lit = (t >> 11) & 1;
                break;
            }
            case 6:
                if ((seed & 0xFF) <= 0x10)
                    randomFlicker(time ^ (seed << 3));
                break;
            case 7:
                CGameLogic::LaRiotsActiveHere();
                coronaDone = true;
                break;
            case 8: {
                uint32 bit = 0;
                if (GetType() == 4 && (FieldAt<uint8>(this, 0x1A5) & 0x8))
                    bit = (static_cast<uint32>(i) ^ (time >> 10)) & 1;
                lit = i < 4 && bit;
                break;
            }
            case 9:
                if (!CBridge::ShouldLightsBeFlashing()) {
                    CGameLogic::LaRiotsActiveHere();
                    coronaDone = true;
                } else {
                    lit = (time & 0x1FC) < 0x3C;
                }
                break;
            case 10:
                if (CWeather::Rain <= 0.0001f) {
                    CGameLogic::LaRiotsActiveHere();
                    coronaDone = true;
                }
                break;
            default: { // 11, 12, 13: hashed on/off pattern
                CVector entityPos = PositionOf(*this);
                int32 value = static_cast<int32>(
                    entityPos.x * 20.0f +
                    static_cast<float>(static_cast<int32>(
                        subtype * 0xD05 + time - 0x70C9)));
                value = static_cast<int32>(entityPos.y * 10.0f + value);
                const int32 rem = value - (value / 10000) * 10000;
                const int32 q = (rem * 9) / 10000;
                if (q == 1 || q == 2) {
                    lit = true;
                } else {
                    flickerScale =
                        static_cast<float>(rem - q * 1111) / 1111.0f;
                    if (q == 0) {
                        lit = true;
                    } else if (q != 3) {
                        CGameLogic::LaRiotsActiveHere();
                        coronaDone = true;
                    } else {
                        flickerScale = 1.0f - flickerScale;
                        lit = true;
                    }
                }
                break;
            }
            }
            if (!coronaDone) {
                const bool riots = CGameLogic::LaRiotsActiveHere();
                bool offCorona = false;
                if (lit && riots && GetType() != 2) {
                    const uint32 kind = seed & 3;
                    if (kind == 0) {
                        offCorona = true;
                    } else if (kind == 1) {
                        const uint32 mixed = time ^ (seed << 3);
                        flickerOff = flickerOff || (mixed & 0x60) != 0;
                        if ((mixed & 0x60) == 0)
                            normalCorona = true;
                        else if (flickerOff)
                            offCorona = true;
                    }
                }
                if (!normalCorona && !offCorona) {
                    if (!lit) {
                        if (flickerOff)
                            decay = true;
                        else
                            coronaDone = true;
                    } else {
                        normalCorona = true;
                    }
                }
                if (offCorona) {
                    CCoronas::RegisterCorona(
                        reinterpret_cast<uint64>(this) + i, nullptr, 0, 0,
                        0, 255, pos, FieldAt<float>(effect, 0x1C),
                        FieldAt<float>(effect, 0x14),
                        FieldAt<RwTexture*>(effect, 0x30),
                        FieldAt<uint8>(effect, 0x28),
                        FieldAt<uint8>(effect, 0x27), lightFlags & 1,
                        (lightFlags >> 4) & 1, 0.0f, false, 1.5f, false,
                        15.0f, false, false);
                    coronaDone = true;
                } else if (decay && !normalCorona) {
                    CVector cam = CameraPosition();
                    const float dx = cam.x - pos.x;
                    const float dy = cam.y - pos.y;
                    const float range = FieldAt<float>(effect, 0x14);
                    if (dx * dx + dy * dy <= range * range) {
                        // Id comparison truncates this+i to 32
                        // bits in the original (quirk TERAMATI).
                        const uint64 wanted = static_cast<uint32>(
                            reinterpret_cast<uintptr_t>(this) + i);
                        int32 slot = 0;
                        for (; slot < 64; ++slot) {
                            if (FieldAt<uint64>(
                                    CCoronas::aCoronas,
                                    slot * 0x50 + 0x10) == wanted)
                                break;
                        }
                        if (slot < 64) {
                            char* corona =
                                CCoronas::aCoronas + slot * 0x50;
                            FieldAt<CVector>(corona, 0x0) = pos;
                            FieldAt<int32>(corona, 0x24) = 0;
                        }
                    }
                    coronaDone = true;
                }
                if (normalCorona) {
                    bool facingAway = false;
                    if (lightFlags & 0x800) {
                        CVector dir(
                            static_cast<float>(
                                FieldAt<int8>(effect, 0x2B)),
                            static_cast<float>(
                                FieldAt<int8>(effect, 0x2C)),
                            static_cast<float>(
                                FieldAt<int8>(effect, 0x2D)));
                        CVector worldDir =
                            Multiply3x3(GetMatrix(), dir);
                        CVector cam = CameraPosition();
                        const float dot =
                            worldDir.x * (cam.x - pos.x) +
                            worldDir.y * (cam.y - pos.y) +
                            worldDir.z * (cam.z - pos.z);
                        facingAway = dot < 0.0f;
                    }
                    if (facingAway) {
                        if (flickerOff) {
                            CCoronas::RegisterCorona(
                                reinterpret_cast<uint64>(this) + i,
                                nullptr, 0, 0, 0, 255, pos,
                                FieldAt<float>(effect, 0x1C),
                                FieldAt<float>(effect, 0x14),
                                FieldAt<RwTexture*>(effect, 0x30),
                                FieldAt<uint8>(effect, 0x28),
                                FieldAt<uint8>(effect, 0x27),
                                lightFlags & 1, (lightFlags >> 4) & 1,
                                0.0f, false, 1.5f, false, 15.0f, false,
                                false);
                        } else if (decay) {
                            CVector cam = CameraPosition();
                            const float dx = cam.x - pos.x;
                            const float dy = cam.y - pos.y;
                            const float range =
                                FieldAt<float>(effect, 0x14);
                            if (dx * dx + dy * dy <= range * range) {
                                const uint64 wanted =
                                    static_cast<uint32>(
                                        reinterpret_cast<uintptr_t>(this) +
                                        i);
                                for (int32 slot = 0; slot < 64; ++slot) {
                                    char* corona =
                                        CCoronas::aCoronas + slot * 0x50;
                                    if (FieldAt<uint64>(corona, 0x10) ==
                                        wanted) {
                                        FieldAt<CVector>(corona, 0x0) =
                                            pos;
                                        FieldAt<int32>(corona, 0x24) = 0;
                                        break;
                                    }
                                }
                            }
                        }
                        coronaDone = true;
                    } else {
                        if (lightFlags & 0x80)
                            flickerScale +=
                                (std::rand() & 0x1F) * -0.012f *
                                flickerScale;
                        if (lightFlags & 0x200) {
                            if (((CTimer::m_FrameCounter + seed) & 3) == 0)
                                flickerScale = 0.0f;
                        }
                        if (lightFlags & 0x1000) {
                            const uint32 phase =
                                (CTimer::m_FrameCounter + seed) & 0x3F;
                            if (phase == 1)
                                flickerScale *= 0.5f;
                            else if (phase != 0)
                                flickerScale = 0.0f;
                        }
                        const uint8 alpha =
                            static_cast<uint8>(intensityScale * 255.0f);
                        float scale = m_nModelIndex == 0x1D0
                                          ? flickerScale * 255.0f
                                          : flickerScale;
                        scale *= FieldAt<float>(
                                     CTimeCycle::m_CurrentColours, 0x44) /
                                 10.0f;
                        CCoronas::RegisterCorona(
                            reinterpret_cast<uint64>(this) + i, nullptr,
                            static_cast<uint8>(
                                scale * FieldAt<uint8>(effect, 0x10)),
                            static_cast<uint8>(
                                scale * FieldAt<uint8>(effect, 0x11)),
                            static_cast<uint8>(
                                scale * FieldAt<uint8>(effect, 0x12)),
                            alpha, pos,
                            (m_nModelIndex == 0x1D0 ? 2.0f : 1.0f) *
                                FieldAt<float>(effect, 0x1C),
                            FieldAt<float>(effect, 0x14),
                            FieldAt<RwTexture*>(effect, 0x30),
                            FieldAt<uint8>(effect, 0x28),
                            FieldAt<uint8>(effect, 0x27), lightFlags & 1,
                            (lightFlags >> 4) & 1, 0.0f, false, 0.8f,
                            (lightFlags >> 8) & 1, 15.0f,
                            (lightFlags >> 10) & 1, false);
                        // Point light, only on the normal-corona
                        // path (the other entries into this block
                        // in the original are dead, TERAMATI).
                        const float pointRange =
                            FieldAt<float>(effect, 0x18);
                        const float colourScale = 0.00390625f;
                        if (pointRange != 0.0f) {
                            const uint8 r = FieldAt<uint8>(effect, 0x10);
                            const uint8 g = FieldAt<uint8>(effect, 0x11);
                            const uint8 b = FieldAt<uint8>(effect, 0x12);
                            if (r || g || b) {
                                const float s =
                                    intensityScale * flickerScale *
                                    colourScale;
                                CPointLights::AddLight(
                                    0, pos, CVector(0, 0, 0), pointRange,
                                    r * s, g * s, b * s,
                                    static_cast<uint8>(
                                        (lightFlags >> 1) & 3),
                                    true, nullptr);
                            } else {
                                CPointLights::AddLight(
                                    2, pos, CVector(0, 0, 0), pointRange,
                                    0.0f, 0.0f, 0.0f, 0, true, nullptr);
                            }
                        } else if ((lightFlags & 0x2) &&
                                   !(lightFlags & 0x4)) {
                            CPointLights::AddLight(
                                4, pos, CVector(0, 0, 0), 0.0f,
                                FieldAt<uint8>(effect, 0x10) * colourScale,
                                FieldAt<uint8>(effect, 0x11) * colourScale,
                                FieldAt<uint8>(effect, 0x12) * colourScale,
                                1, true, nullptr);
                        }
                        if (lightFlags & 0x4) {
                            CPointLights::AddLight(
                                3, pos, CVector(0, 0, 0), 0.0f,
                                FieldAt<uint8>(effect, 0x10) * colourScale,
                                FieldAt<uint8>(effect, 0x11) * colourScale,
                                FieldAt<uint8>(effect, 0x12) * colourScale,
                                2, true, nullptr);
                        }
                        coronaDone = true;
                    }
                }
            }
        }
        (void)coronaDone;
    }
}

// --- IsEntityOccluded (Renderer/occlusion.cpp) ---
// Active occluder element size 0xAC (TERAMATI): 2D edge lines
// at +0x00 (count int8 +0x7A, stride 0x14: point + direction),
// 3D planes at +0x7C (count int8 +0x7B, normals stride 0x0C
// from +0x7C, constants from +0xA0), far distance int16 +0x78.

namespace {

bool PointVisibleAgainst(const CVector& point, const char* occluder,
                     const CVector& cameraPos) {
    const int8 numLines = FieldAt<int8>(occluder, 0x7A);
    if (numLines >= 1) {
        CVector camSpace = CameraField<CMatrix>(0xA10) * point;
        if (camSpace.z <= 1.0f)
            return true;
        const float invZ = 1.0f / camSpace.z;
        const float screenX = camSpace.x * invZ * RsGlobal.width;
        const float screenY = camSpace.y * invZ * RsGlobal.height;
        for (int32 i = 0; i < numLines; ++i) {
            const char* line = occluder + i * 0x14;
            const float value =
                FieldAt<float>(line, 0xC) -
                ((screenX - FieldAt<float>(line, 0x0)) *
                     FieldAt<float>(line, 0x10) +
                 (screenY - FieldAt<float>(line, 0x4)) *
                     FieldAt<float>(line, 0x8));
            if (value < 0.0f)
                return true;
        }
    }
    const int8 numPlanes = FieldAt<int8>(occluder, 0x7B);
    for (int32 i = 0; i < numPlanes; ++i) {
        const CVector normal = FieldAt<CVector>(occluder, 0x7C + i * 0xC);
        const float constant = FieldAt<float>(occluder, 0xA0 + i * 4);
        const float pointSide = point.x * normal.x + point.y * normal.y +
                                point.z * normal.z - constant;
        const float cameraSide = cameraPos.x * normal.x +
                                 cameraPos.y * normal.y +
                                 cameraPos.z * normal.z - constant;
        if (pointSide * cameraSide >= 0.0f)
            return true;
    }
    return false;
}

} // namespace

bool CEntity::IsEntityOccluded() {
    CVector centre;
    GetBoundCentre(centre);
    if (!COcclusion::NumActiveOccluders)
        return false;
    CVector camSpace = CameraField<CMatrix>(0xA10) * centre;
    if (camSpace.z <= 1.0f)
        return false;
    if (COcclusion::NumActiveOccluders < 1)
        return false;
    const float invZ = 1.0f / camSpace.z;
    const float screenX = camSpace.x * invZ * RsGlobal.width;
    const float screenY = camSpace.y * invZ * RsGlobal.height;
    const float fovScale = 70.0f / CDraw::ms_fFOV;
    const float radius = ColModelOf(*this)->m_sphereBound.m_fRadius;
    const float screenRadius =
        std::fmax(RsGlobal.width * invZ * fovScale,
                  RsGlobal.height * invZ * fovScale) *
        radius * 0.9f;
    CVector cameraPos = CameraPosition();
    const CColModel* col = ColModelOf(*this);

    for (int32 index = 0; index < COcclusion::NumActiveOccluders; ++index) {
        const char* occluder = COcclusion::aActiveOccluders + index * 0xAC;
        const float currentRadius =
            ColModelOf(*this)->m_sphereBound.m_fRadius;
        if (camSpace.z - currentRadius <=
            static_cast<float>(FieldAt<int16>(occluder, 0x78)))
            continue;
        // Centre must be inside every 2D edge (with margin) and
        // behind every plane relative to the camera, or this
        // occluder cannot hide the entity.
        bool centreInside = true;
        const int8 numLines = FieldAt<int8>(occluder, 0x7A);
        for (int32 i = 0; i < numLines; ++i) {
            const char* line = occluder + i * 0x14;
            const float value =
                (screenY - FieldAt<float>(line, 0x4)) *
                    FieldAt<float>(line, 0x8) -
                (screenX - FieldAt<float>(line, 0x0)) *
                    FieldAt<float>(line, 0x10);
            if (value < screenRadius) {
                centreInside = false;
                break;
            }
        }
        if (centreInside) {
            const int8 numPlanes = FieldAt<int8>(occluder, 0x7B);
            for (int32 i = 0; i < numPlanes; ++i) {
                const CVector normal =
                    FieldAt<CVector>(occluder, 0x7C + i * 0xC);
                const float constant =
                    FieldAt<float>(occluder, 0xA0 + i * 4);
                const float centreSide = centre.x * normal.x +
                                         centre.y * normal.y +
                                         centre.z * normal.z - constant;
                if (std::fabs(centreSide) < currentRadius) {
                    centreInside = false;
                    break;
                }
                const float cameraSide = cameraPos.x * normal.x +
                                         cameraPos.y * normal.y +
                                         cameraPos.z * normal.z - constant;
                if (centreSide * cameraSide >= 0.0f) {
                    centreInside = false;
                    break;
                }
            }
        }
        if (!centreInside) {
            // Centre test failed the strict way: the original
            // still checks the bound-box corners when the centre
            // was rejected by an edge/plane sign test. The
            // corner sequence below is the original's.
            // Centre must still be inside every edge without
            // the radius margin, else this occluder is skipped.
            bool centreOutside = false;
            for (int32 i = 0; i < numLines; ++i) {
                const char* line = occluder + i * 0x14;
                const float value =
                    (screenY - FieldAt<float>(line, 0x4)) *
                        FieldAt<float>(line, 0x8) -
                    (screenX - FieldAt<float>(line, 0x0)) *
                        FieldAt<float>(line, 0x10);
                if (value < 0.0f) {
                    centreOutside = true;
                    break;
                }
            }
            if (centreOutside)
                continue;
            bool anyVisible = false;
            const CVector corners[4] = {
                col->m_boxBound.m_vecMin,
                col->m_boxBound.m_vecMax,
                CVector(col->m_boxBound.m_vecMin.x,
                        col->m_boxBound.m_vecMax.y,
                        col->m_boxBound.m_vecMax.z),
                CVector(col->m_boxBound.m_vecMax.x,
                        col->m_boxBound.m_vecMin.y,
                        col->m_boxBound.m_vecMax.z),
            };
            // First two corners are always tested; the last two
            // only for large boxes (TERAMATI thresholds).
            for (int32 i = 0; i < 2 && !anyVisible; ++i) {
                CVector world = GetMatrix() * corners[i];
                anyVisible = PointVisibleAgainst(world, occluder, cameraPos);
            }
            if (!anyVisible &&
                (col->m_boxBound.m_vecMax.x - col->m_boxBound.m_vecMin.x >
                     60.0f ||
                 col->m_boxBound.m_vecMax.y - col->m_boxBound.m_vecMin.y >
                     60.0f) &&
                col->m_boxBound.m_vecMax.z - col->m_boxBound.m_vecMin.z >
                    30.0f) {
                for (int32 i = 2; i < 4 && !anyVisible; ++i) {
                    CVector world = GetMatrix() * corners[i];
                    anyVisible =
                        PointVisibleAgainst(world, occluder, cameraPos);
                }
            }
            if (anyVisible)
                continue;
            return true;
        }
        return true;
    }
    return false;
}
