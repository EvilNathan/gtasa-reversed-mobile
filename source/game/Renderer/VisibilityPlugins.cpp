#include "VisibilityPlugins.h"

#include <cmath>
#include <cstdint>

// Bodies from the arm64 disassembly at 0x6F93AC..0x6FC4C8 of
// the locked target. External dependencies are declared
// minimally with their original mangled names (addresses
// TERAMATI via PLT/GOT); placeholder classes below collide
// with the real headers when those land — dedupe then.

struct RpGeometry;
struct RpHAnimHierarchy;

enum RwRenderState : int32;
enum RwOpCombineType : int32;
enum eWeaponType : int32;

RwBool RwRenderStateSet(RwRenderState state, void* value); // 0x27D668
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic);   // 0x2B9B08
void emu_EnableAlphaModulate(float alpha);                 // 0x24D834
void emu_DisableAlphaModulate();                           // 0x24D804
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);                // 0x26FE10
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data); // 0x2BA020
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                             const RwMatrixTag* matrix); // 0x28235C
int32 RwCameraFrustumTestSphere(const RwCamera* camera,
                                const RwSphere* sphere); // 0x26D0DC
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic); // 0x2B9B60
void _rpSkipBlendRender(bool skip);                       // 0x2CD6A8
void _rpSkipNonblendRender(bool skip);                    // 0x2CD6BC
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix, const RwV3d* offset,
                               RwOpCombineType combine); // 0x27EC8C
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                            float angle,
                            RwOpCombineType combine); // 0x27E710
RwFrame* RwFrameUpdateObjects(RwFrame* frame);        // 0x26F7B4
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy,
                        int32 id); // 0x255BE8
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy); // 0x255B68
RpClump* RpClumpRender(RpClump* clump); // 0x2BA6A4
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(
    RpClump* clump); // 0x6F54CC
float RwV3dLength(const RwV3d* vector); // 0x282104
void SetAmbientColours();               // 0x6F6738
void DeActivateDirectional();           // 0x6F6664
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*),
    void* data); // 0x2BCE78
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture); // 0x2BE620

using RwPluginObjectConstructor = void* (*)(void*, int32, int32);
using RwPluginObjectDestructor = void* (*)(void*, int32, int32);
using RwPluginObjectCopy = void* (*)(void*, const void*, int32, int32);
int32 RpAtomicRegisterPlugin(int32 size, uint32 id,
                             RwPluginObjectConstructor constructor,
                             RwPluginObjectDestructor destructor,
                             RwPluginObjectCopy copy); // 0x2BC0B8
int32 RwFrameRegisterPlugin(int32 size, uint32 id,
                            RwPluginObjectConstructor constructor,
                            RwPluginObjectDestructor destructor,
                            RwPluginObjectCopy copy); // 0x270430
int32 RpClumpRegisterPlugin(int32 size, uint32 id,
                            RwPluginObjectConstructor constructor,
                            RwPluginObjectDestructor destructor,
                            RwPluginObjectCopy copy); // 0x2BC0F0

class CRenderer {
public:
    static float ms_fFarClipPlane;   // 0xBCF8E0
    static float ms_lowLodDistScale; // 0x886368
    static void RenderOneNonRoad(CEntity* entity); // 0x4F56E0
};
class CGame {
public:
    static int32 currArea; // 0xBC2418
};
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[]; // 0xB666E0
};
class CWeaponInfo {
public:
    static CWeaponInfo* GetWeaponInfo(eWeaponType type,
                                      int8 skill); // 0x709BA8
};
class CPedIK {
public:
    static RwV3d YaxisIK; // 0x88C238
};
class CWorld {
public:
    static char Players[]; // 0xBDC738, texture ptr at +0x1C8
};
struct MobileSettingsData {
    char pad[0x10];
    int32 field10; // graphics quality (INFERENSI name)
};
class MobileSettings {
public:
    static MobileSettingsData settings; // 0x8BEB38
};
class CPed {
public:
    void SetGunFlashAlpha(bool alpha); // 0x59BD58
    void ResetGunFlashAlpha();         // 0x59BE2C
    int8 GetWeaponSkill();             // 0x597464
};

extern float FadeDistMult;              // 0x88636C
extern float gVehicleDistanceFromCamera; // 0xD289F8
extern uint16 MI_GRASSHOUSE;            // 0x8862D0
extern uint16 MI_GASSTATION;            // 0x8862D2

namespace {

// File-static in the original (_ZL20gAngleWithHorizontal
// 0xD28A00), written by SetupVehicleVariables.
float gAngleWithHorizontal;

using AlphaList = CLinkList<CVisibilityPlugins::AlphaObjectInfo>;
using AlphaLink = CLink<CVisibilityPlugins::AlphaObjectInfo>;

// Plugin data accessors. Layouts/names INFERENSI (no DWARF
// struct names); offsets and sizes TERAMATI (see header).
struct AtomicVisibilityInfo {
    int16 modelInfoIndex; // 0x00
    uint16 id;            // 0x02
    uint32 unknown;       // 0x04, never touched in this TU
};
VALIDATE_SIZE(AtomicVisibilityInfo, 0x8);
VALIDATE_OFFSET(AtomicVisibilityInfo, modelInfoIndex, 0x0);
VALIDATE_OFFSET(AtomicVisibilityInfo, id, 0x2);

struct ClumpVisibilityInfo {
    union {
        RpClumpCallBack visibilityCB; // 0x00
        struct {
            uint32 callbackLow; // 0x00
            int32 alpha;        // 0x04, overlaps the pointer
        };
    };
    uint64 unknown; // 0x08, never touched in this TU
};
VALIDATE_SIZE(ClumpVisibilityInfo, 0x10);
VALIDATE_OFFSET(ClumpVisibilityInfo, alpha, 0x4);
VALIDATE_OFFSET(ClumpVisibilityInfo, unknown, 0x8);

AtomicVisibilityInfo* AtomicInfo(RpAtomic* atomic) {
    return reinterpret_cast<AtomicVisibilityInfo*>(
        reinterpret_cast<char*>(atomic) +
        CVisibilityPlugins::ms_atomicPluginOffset);
}
ClumpVisibilityInfo* ClumpInfo(RpClump* clump) {
    return reinterpret_cast<ClumpVisibilityInfo*>(
        reinterpret_cast<char*>(clump) +
        CVisibilityPlugins::ms_clumpPluginOffset);
}
u_native* FrameInfo(RwFrame* frame) {
    return reinterpret_cast<u_native*>(
        reinterpret_cast<char*>(frame) +
        CVisibilityPlugins::ms_framePluginOffset);
}
RwFrame* AtomicFrame(RpAtomic* atomic) { // object.frame +0x08
    return *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(atomic) + 0x8);
}
RpClump* AtomicClump(RpAtomic* atomic) { // +0x58
    return *reinterpret_cast<RpClump**>(
        reinterpret_cast<char*>(atomic) + 0x58);
}
uint8 RwObjectType(const void* object) { // RwObject.type +0x00
    return *reinterpret_cast<const uint8*>(object);
}

float DistSquared(const RwV3d& a, const RwV3d& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Sorted insert, inlined at every call site in the original:
// the used list stays ascending in dist, the new link goes
// before the first link with dist >= the new dist. Returns
// false when no free link is available.
bool InsertIntoList(AlphaList& list, void* object, float dist,
                    CVisibilityPlugins::RenderFunction fn) {
    AlphaLink* link = list.m_firstLink.m_pNext;
    while (link != &list.m_lastLink && link->item.dist < dist)
        link = link->m_pNext;
    AlphaLink* freeLink = list.GetFirstFreeLink();
    if (!freeLink)
        return false;
    AlphaList::RemoveLink(freeLink);
    freeLink->item.pObj = object;
    freeLink->item.RenderFn = fn;
    freeLink->item.dist = dist;
    freeLink->m_pPrev = link->m_pPrev;
    freeLink->m_pNext = link;
    link->m_pPrev->m_pNext = freeLink;
    link->m_pPrev = freeLink;
    return true;
}

// Render tail-to-head, calling each item's RenderFn.
void RenderList(AlphaList& list) {
    for (AlphaLink* link = list.m_lastLink.m_pPrev;
         link != &list.m_firstLink; link = link->m_pPrev)
        link->item.RenderFn(link->item.pObj, link->item.dist);
}

// Render with the clump alpha as alpha modulation unless it is
// 255 (pattern TERAMATI in RenderPedCB/RenderFadingClumpCB/
// the really-low-detail callbacks).
RpAtomic* RenderWithClumpAlpha(RpAtomic* atomic) {
    int32 alpha = ClumpInfo(AtomicClump(atomic))->alpha;
    if (alpha == 0xFF) {
        AtomicDefaultRenderCallBack(atomic);
    } else {
        emu_EnableAlphaModulate(alpha / 255.0f);
        AtomicDefaultRenderCallBack(atomic);
        emu_DisableAlphaModulate();
    }
    return atomic;
}

// Shared hi-detail culling test. Returns true when the atomic
// must be culled: beyond cullDist, not flag 0x400, camera
// angle below 0.2 and a positive dot product — and, for the
// non-big-vehicle variants, flag 0x80 or dot^2 > dist * 0.1.
// dot is always computed by the alpha variants and only when
// needed by the plain variants; the observable difference is
// the RwFrameGetLTM calls, kept by the callers.
bool CullHiDetail(float dist, float cullDist, uint16 flags,
                  float dot, bool bigVehicle) {
    if (dist <= cullDist || (flags & 0x400) ||
        gAngleWithHorizontal >= 0.2f || dot <= 0.0f)
        return false;
    if (bigVehicle)
        return true;
    return (flags & 0x80) || dot * dot > dist * 0.1f;
}

float DotWithCamera(RpAtomic* atomic, uint16 flags) {
    RwMatrixTag* atomicMatrix = RwFrameGetLTM(AtomicFrame(atomic));
    RwMatrixTag* clumpMatrix =
        RwFrameGetLTM(AtomicClump(atomic)->frame);
    return CVisibilityPlugins::GetDotProductWithCameraVector(
        atomicMatrix, clumpMatrix, flags);
}

// Hi-detail alpha callbacks: cull, else insert into the alpha
// list at dist + dot (or dist - 0.0001 / dist for flag 0x40),
// rendering immediately when the list is full.
RpAtomic* RenderHiDetailAlpha(RpAtomic* atomic, float lodDist,
                              float cullDist, bool bigVehicle,
                              bool train) {
    float dist = gVehicleDistanceFromCamera;
    if (dist >= lodDist)
        return atomic;
    CVisibilityPlugins::RenderVehicleCB_ControlRenderMultiPassLOD(
        atomic, dist);
    uint16 flags = CVisibilityPlugins::GetAtomicId(atomic);
    float dot = DotWithCamera(atomic, flags);
    if (CullHiDetail(dist, cullDist, flags, dot, bigVehicle))
        return atomic;
    float insertDist;
    if (flags & 0x40)
        insertDist = train ? dist : dist - 0.0001f;
    else
        insertDist = dot + dist;
    if (!CVisibilityPlugins::InsertAtomicIntoSortedList(atomic,
                                                        insertDist))
        AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* RenderHiDetail(RpAtomic* atomic, float lodDist,
                         float cullDist, bool bigVehicle) {
    float dist = gVehicleDistanceFromCamera;
    if (dist >= lodDist)
        return atomic;
    CVisibilityPlugins::RenderVehicleCB_ControlRenderMultiPassLOD(
        atomic, dist);
    if (dist > cullDist) {
        uint16 flags = CVisibilityPlugins::GetAtomicId(atomic);
        if (!(flags & 0x400) && gAngleWithHorizontal < 0.2f &&
            CullHiDetail(dist, cullDist, flags,
                         DotWithCamera(atomic, flags), bigVehicle))
            return atomic;
    }
    AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

} // namespace

int32 CVisibilityPlugins::ms_atomicPluginOffset = -1;
int32 CVisibilityPlugins::ms_framePluginOffset = -1;
int32 CVisibilityPlugins::ms_clumpPluginOffset = -1;
RpAtomicCallBackRender CVisibilityPlugins::ms_defaultRenderer;
RwCamera* CVisibilityPlugins::ms_pCamera;
RwV3d* CVisibilityPlugins::ms_pCameraPosn;
float CVisibilityPlugins::ms_vehicleLod0RenderMultiPassDist;
float CVisibilityPlugins::ms_vehicleLod0Dist;
float CVisibilityPlugins::ms_vehicleLod1Dist;
float CVisibilityPlugins::ms_bigVehicleLod0Dist;
float CVisibilityPlugins::ms_pedLodDist;
float CVisibilityPlugins::ms_pedFadeDist;
float CVisibilityPlugins::ms_cullCompsDist;
float CVisibilityPlugins::ms_cullBigCompsDist;
AlphaList CVisibilityPlugins::m_alphaList;
AlphaList CVisibilityPlugins::m_alphaEntityList;
AlphaList CVisibilityPlugins::m_alphaUnderwaterEntityList;
AlphaList CVisibilityPlugins::m_alphaBoatAtomicList;
AlphaList CVisibilityPlugins::m_alphaReallyDrawLastList;
CLinkList<CPed*> CVisibilityPlugins::ms_weaponPedsForPC;

// --- Plugin constructors/destructors -------------------------

void* CVisibilityPlugins::AtomicConstructor(void* object, int32,
                                            int32) {
    AtomicVisibilityInfo* info =
        reinterpret_cast<AtomicVisibilityInfo*>(
            static_cast<char*>(object) + ms_atomicPluginOffset);
    info->modelInfoIndex = -1;
    info->id = 0;
    return object;
}

void* CVisibilityPlugins::AtomicCopyConstructor(void* dst,
                                                const void* src,
                                                int32, int32) {
    const AtomicVisibilityInfo* from =
        reinterpret_cast<const AtomicVisibilityInfo*>(
            static_cast<const char*>(src) + ms_atomicPluginOffset);
    AtomicVisibilityInfo* to = reinterpret_cast<AtomicVisibilityInfo*>(
        static_cast<char*>(dst) + ms_atomicPluginOffset);
    to->modelInfoIndex = from->modelInfoIndex;
    to->id = from->id;
    return dst;
}

void* CVisibilityPlugins::AtomicDestructor(void* object, int32,
                                           int32) {
    return object; // bare ret in the original
}

void* CVisibilityPlugins::FrameConstructor(void* object, int32,
                                           int32) {
    *FrameInfo(static_cast<RwFrame*>(object)) = 0;
    return object;
}

void* CVisibilityPlugins::FrameCopyConstructor(void* dst,
                                               const void* src,
                                               int32, int32) {
    *FrameInfo(static_cast<RwFrame*>(dst)) =
        *FrameInfo(static_cast<RwFrame*>(const_cast<void*>(src)));
    return dst;
}

void* CVisibilityPlugins::FrameDestructor(void* object, int32,
                                          int32) {
    return object;
}

void* CVisibilityPlugins::ClumpConstructor(void* object, int32,
                                           int32) {
    ClumpVisibilityInfo* info = ClumpInfo(static_cast<RpClump*>(object));
    info->visibilityCB = &DefaultVisibilityCB;
    info->alpha = 0xFF; // overwrites the pointer high half
    return object;
}

void* CVisibilityPlugins::ClumpCopyConstructor(void* dst,
                                               const void* src,
                                               int32, int32) {
    // Only the 8 bytes at +0 are copied (callback + alpha).
    ClumpInfo(static_cast<RpClump*>(dst))->visibilityCB =
        ClumpInfo(static_cast<RpClump*>(const_cast<void*>(src)))
            ->visibilityCB;
    return dst;
}

void* CVisibilityPlugins::ClumpDestructor(void* object, int32,
                                          int32) {
    return object;
}

RwBool CVisibilityPlugins::DefaultVisibilityCB(RpClump*) {
    return 1;
}

RwBool CVisibilityPlugins::PluginAttach() {
    ms_atomicPluginOffset = RpAtomicRegisterPlugin(
        8, 0x253F200, &AtomicConstructor, &AtomicDestructor,
        &AtomicCopyConstructor);
    ms_framePluginOffset = RwFrameRegisterPlugin(
        8, 0x253F202, &FrameConstructor, &FrameDestructor,
        &FrameCopyConstructor);
    ms_clumpPluginOffset = RpClumpRegisterPlugin(
        0x10, 0x253F201, &ClumpConstructor, &ClumpDestructor,
        &ClumpCopyConstructor);
    return ms_atomicPluginOffset != -1 &&
           ms_clumpPluginOffset != -1;
}

void CVisibilityPlugins::Initialise() {
    // Counts TERAMATI from the allocation sizes. The sentinel
    // dist values (head 0, tail 1e8) are written after each
    // alpha list Init.
    auto initAlpha = [](AlphaList& list, int32 count) {
        list.Init(count);
        list.m_firstLink.item.dist = 0.0f;
        list.m_lastLink.item.dist = 100000000.0f;
    };
    initAlpha(m_alphaList, 20);
    initAlpha(m_alphaBoatAtomicList, 20);
    initAlpha(m_alphaEntityList, 200);
    initAlpha(m_alphaUnderwaterEntityList, 100);
    initAlpha(m_alphaReallyDrawLastList, 50);
    ms_weaponPedsForPC.Init(100);
}

void CVisibilityPlugins::Shutdown() {
    m_alphaList.Shutdown();
    m_alphaBoatAtomicList.Shutdown();
    m_alphaEntityList.Shutdown();
    m_alphaUnderwaterEntityList.Shutdown();
    m_alphaReallyDrawLastList.Shutdown();
    ms_weaponPedsForPC.Shutdown();
}

void CVisibilityPlugins::InitAlphaAtomicList() {
    m_alphaList.Clear();
}

void CVisibilityPlugins::InitAlphaEntityList() {
    m_alphaEntityList.Clear();
    m_alphaBoatAtomicList.Clear();
    m_alphaUnderwaterEntityList.Clear();
    m_alphaReallyDrawLastList.Clear();
}

// --- Atomic/frame/clump plugin accessors ---------------------

void CVisibilityPlugins::SetModelInfoIndex(RpAtomic* atomic,
                                           int32 index) {
    AtomicInfo(atomic)->modelInfoIndex = static_cast<int16>(index);
}

int32 CVisibilityPlugins::GetModelInfoIndex(RpAtomic* atomic) {
    return AtomicInfo(atomic)->modelInfoIndex;
}

CBaseModelInfo* CVisibilityPlugins::GetModelInfo(RpAtomic* atomic) {
    int32 index = GetModelInfoIndex(atomic);
    if (index == -1)
        return nullptr;
    return CModelInfo::ms_modelInfoPtrs[index];
}

void CVisibilityPlugins::SetAtomicId(RpAtomic* atomic, int32 id) {
    AtomicInfo(atomic)->id = static_cast<uint16>(id);
}

void CVisibilityPlugins::SetAtomicFlag(RpAtomic* atomic, uint16 flag) {
    AtomicInfo(atomic)->id =
        static_cast<uint16>(AtomicInfo(atomic)->id | flag);
}

namespace {
RpAtomic* setClumpForAllAtomicsFlagCB(RpAtomic* atomic, void* data) {
    // 0x6F9CF8, file-local in the original.
    AtomicInfo(atomic)->id = static_cast<uint16>(
        AtomicInfo(atomic)->id |
        static_cast<uint16>(reinterpret_cast<intptr_t>(data)));
    return atomic;
}
RpAtomic* clearClumpForAllAtomicsFlagCB(RpAtomic* atomic, void* data) {
    // 0x6F9D48, file-local in the original.
    AtomicInfo(atomic)->id = static_cast<uint16>(
        AtomicInfo(atomic)->id &
        ~static_cast<uint16>(reinterpret_cast<intptr_t>(data)));
    return atomic;
}
} // namespace

void CVisibilityPlugins::SetClumpForAllAtomicsFlag(RpClump* clump,
                                                   int32 flag) {
    RpClumpForAllAtomics(clump, &setClumpForAllAtomicsFlagCB,
                         reinterpret_cast<void*>(
                             static_cast<intptr_t>(flag)));
}

void CVisibilityPlugins::ClearAtomicFlag(RpAtomic* atomic,
                                         uint16 flag) {
    AtomicInfo(atomic)->id =
        static_cast<uint16>(AtomicInfo(atomic)->id & ~flag);
}

void CVisibilityPlugins::ClearClumpForAllAtomicsFlag(RpClump* clump,
                                                     int32 flag) {
    RpClumpForAllAtomics(clump, &clearClumpForAllAtomicsFlagCB,
                         reinterpret_cast<void*>(
                             static_cast<intptr_t>(flag)));
}

int32 CVisibilityPlugins::GetAtomicId(RpAtomic* atomic) {
    return AtomicInfo(atomic)->id;
}

void CVisibilityPlugins::SetUserValue(RpAtomic* atomic, uint16 value) {
    AtomicInfo(atomic)->id = value;
}

uint16 CVisibilityPlugins::GetUserValue(RpAtomic* atomic) {
    return AtomicInfo(atomic)->id;
}

void CVisibilityPlugins::SetFrameHierarchyId(RwFrame* frame,
                                             u_native id) {
    *FrameInfo(frame) = id;
}

u_native CVisibilityPlugins::GetFrameHierarchyId(RwFrame* frame) {
    return *FrameInfo(frame);
}

void CVisibilityPlugins::SetClumpModelInfo(RpClump* clump,
                                           CClumpModelInfo* modelInfo) {
    *FrameInfo(clump->frame) =
        reinterpret_cast<u_native>(modelInfo);
    // GetModelType is vtable slot 5 (+0x28); 6 = vehicle.
    CBaseModelInfo* base =
        reinterpret_cast<CBaseModelInfo*>(modelInfo);
    if (base->GetModelType() == 6) {
        // Vehicle type at +0x6C (field name INFERENSI).
        int32 vehicleType = *reinterpret_cast<int32*>(
            reinterpret_cast<char*>(modelInfo) + 0x6C);
        ClumpInfo(clump)->visibilityCB =
            (vehicleType == 8 || vehicleType == 6)
                ? &VehicleVisibilityCB_BigVehicle
                : &VehicleVisibilityCB;
    }
}

CClumpModelInfo* CVisibilityPlugins::GetClumpModelInfo(RpClump* clump) {
    return reinterpret_cast<CClumpModelInfo*>(
        *FrameInfo(clump->frame));
}

void CVisibilityPlugins::SetClumpAlpha(RpClump* clump, int32 alpha) {
    ClumpInfo(clump)->alpha = alpha;
}

int32 CVisibilityPlugins::GetClumpAlpha(RpClump* clump) {
    return ClumpInfo(clump)->alpha;
}

RwBool CVisibilityPlugins::IsClumpVisible(RpClump* clump) {
    return ClumpInfo(clump)->visibilityCB(clump);
}

namespace {
// Frustum test of the model info collision sphere, shared by
// FrustumSphereCB and VehicleVisibilityCB_BigVehicle (same
// body in the original). The sphere is the 16 bytes at
// m_pColModel+0x18, centre transformed by the clump frame LTM.
RwBool FrustumTestClumpSphere(RpClump* clump) {
    CBaseModelInfo* modelInfo = reinterpret_cast<CBaseModelInfo*>(
        *FrameInfo(clump->frame));
    RwSphere sphere = *reinterpret_cast<RwSphere*>(
        reinterpret_cast<char*>(modelInfo->m_pColModel) + 0x18);
    RwV3dTransformPoints(&sphere.centre, &sphere.centre, 1,
                         RwFrameGetLTM(clump->frame));
    return RwCameraFrustumTestSphere(CVisibilityPlugins::ms_pCamera,
                                     &sphere) != 0;
}
} // namespace

RwBool CVisibilityPlugins::FrustumSphereCB(RpClump* clump) {
    return FrustumTestClumpSphere(clump);
}

RwBool CVisibilityPlugins::VehicleVisibilityCB_BigVehicle(
    RpClump* clump) {
    return FrustumTestClumpSphere(clump);
}

RwBool CVisibilityPlugins::VehicleVisibilityCB(RpClump* clump) {
    RwMatrixTag* ltm = RwFrameGetLTM(clump->frame);
    if (DistSquared(ltm->pos, *ms_pCameraPosn) > ms_vehicleLod1Dist)
        return 0;
    return FrustumTestClumpSphere(clump);
}

RwBool CVisibilityPlugins::IsAtomicVisible(RpAtomic* atomic) {
    // Interpolated sphere at atomic+0x38; the dirty flag is
    // bit1 of the byte at +0x78. The centre is transformed by
    // the frame modelling matrix (frame+0x20), not the LTM
    // (quirk kept).
    if (*reinterpret_cast<uint8*>(reinterpret_cast<char*>(atomic) +
                                 0x78) &
        0x2)
        _rpAtomicResyncInterpolatedSphere(atomic);
    RwSphere sphere = *reinterpret_cast<RwSphere*>(
        reinterpret_cast<char*>(atomic) + 0x38);
    RwV3dTransformPoints(
        &sphere.centre, &sphere.centre, 1,
        &AtomicFrame(atomic)->modelling);
    return RwCameraFrustumTestSphere(ms_pCamera, &sphere) != 0;
}

void CVisibilityPlugins::SetAtomicRenderCallback(
    RpAtomic* atomic, RpAtomicCallBackRender callback) {
    *reinterpret_cast<RpAtomicCallBackRender*>(
        reinterpret_cast<char*>(atomic) + 0x70) =
        callback ? callback : &AtomicDefaultRenderCallBack;
}

void CVisibilityPlugins::SetRenderWareCamera(RwCamera* camera) {
    ms_pCamera = camera;
    float lodMult = TheCamera.LODDistMultiplier;
    // CCamera::GenerationDistMultiplier at +0xF8 (the partial
    // CCamera in BaseModelInfo.h has no such field yet).
    extern char TheCameraStorage[] asm("TheCamera");
    float genMult =
        *reinterpret_cast<float*>(TheCameraStorage + 0xF8);
    float cull = 20.0f * lodMult;
    ms_cullCompsDist = cull * cull;
    float cullBig = 50.0f * lodMult;
    ms_cullBigCompsDist = cullBig * cullBig;
    float multiPass = 45.0f * genMult;
    ms_vehicleLod0RenderMultiPassDist = 2.0f * multiPass * multiPass;
    RwFrame* frame = *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(camera) + 0x8);
    ms_pCameraPosn = &frame->modelling.pos;
    float lod0 = 70.0f * genMult;
    ms_vehicleLod0Dist = 2.0f * lod0 * lod0;
    float lod1 = 150.0f * genMult;
    ms_vehicleLod1Dist = 2.0f * lod1 * lod1;
    ms_bigVehicleLod0Dist = ms_vehicleLod1Dist;
    // Ped bases depend on MobileSettings::settings+0x10.
    bool low = MobileSettings::settings.field10 == 0;
    float pedLod = lodMult * (low ? 45.0f : 60.0f);
    ms_pedLodDist = 2.0f * pedLod * pedLod;
    float pedFade = lodMult * (low ? 52.5f : 70.0f);
    ms_pedFadeDist = 2.0f * pedFade * pedFade;
}

float CVisibilityPlugins::GetDistanceSquaredFromCamera(RwV3d* posn) {
    return DistSquared(*posn, *ms_pCameraPosn);
}

float CVisibilityPlugins::GetDistanceSquaredFromCamera(RwFrame* frame) {
    return DistSquared(RwFrameGetLTM(frame)->pos, *ms_pCameraPosn);
}

void CVisibilityPlugins::SetupVehicleVariables(RpClump* clump) {
    if (RwObjectType(clump) != 2)
        return;
    RwFrame* frame = clump->frame;
    gVehicleDistanceFromCamera =
        DistSquared(RwFrameGetLTM(frame)->pos, *ms_pCameraPosn);
    // Angle uses the modelling position, not the LTM (quirk).
    RwV3d& pos = frame->modelling.pos;
    float dx = ms_pCameraPosn->x - pos.x;
    float dy = ms_pCameraPosn->y - pos.y;
    gAngleWithHorizontal = std::atan2(
        ms_pCameraPosn->z - pos.z, std::sqrt(dx * dx + dy * dy));
}

float CVisibilityPlugins::GetDotProductWithCameraVector(
    RwMatrixTag* matrix, RwMatrixTag* vehicleMatrix, uint32 flags) {
    RwV3d vec = {matrix->pos.x - ms_pCameraPosn->x,
                 matrix->pos.y - ms_pCameraPosn->y,
                 matrix->pos.z - ms_pCameraPosn->z};
    float dot = 0.0f;
    if (flags & 0x30)
        dot = vec.x * vehicleMatrix->up.x +
              vec.y * vehicleMatrix->up.y +
              vec.z * vehicleMatrix->up.z;
    else if (flags & 0x0C)
        dot = vec.x * vehicleMatrix->right.x +
              vec.y * vehicleMatrix->right.y +
              vec.z * vehicleMatrix->right.z;
    // TERAMATI 0x6FA304: tst flags,0x24; fcsel eq keeps dot,
    // so negation happens when a 0x24 bit IS set (batch36;
    // vehicle insertDist sign -10 vs +10 in w22 fail).
    if (flags & 0x24)
        dot = -dot;
    if (flags & 0x8000) {
        float scale = (flags & 0x300) == 0 ? 2.5f : 0.25f;
        dot += scale * (vec.x * vehicleMatrix->at.x +
                        vec.y * vehicleMatrix->at.y +
                        vec.z * vehicleMatrix->at.z);
    }
    if (flags & 0x300) {
        float s4;
        if (flags & 0x100)
            // TERAMATI 0x6FA378: fnmadd s4,s2,s6,s1 is
            // -(vec.z*up.z) - (vec.x*up.x + vec.y*up.y), i.e.
            // the WHOLE up dot negated, not z subtracted from
            // it (batch61 diag b61_dot_*: 8/42 failures, all
            // bit8 combos, orig = rev with s4 negated exactly).
            s4 = -(vec.z * vehicleMatrix->up.z) -
                 (vec.x * vehicleMatrix->up.x +
                  vec.y * vehicleMatrix->up.y);
        else
            s4 = vec.x * vehicleMatrix->up.x +
                 vec.y * vehicleMatrix->up.y +
                 vec.z * vehicleMatrix->up.z;
        if (s4 < 0.0f && dot < 0.0f)
            dot += s4;
        if (dot > 0.0f && s4 > 0.0f)
            dot += s4;
    }
    return dot;
}

// --- Sorted-list inserts -------------------------------------

bool CVisibilityPlugins::InsertAtomicIntoSortedList(RpAtomic* atomic,
                                                    float dist) {
    return InsertIntoList(m_alphaList, atomic, dist, &RenderAtomic);
}

bool CVisibilityPlugins::InsertAtomicIntoBoatSortedList(
    RpAtomic* atomic, float dist) {
    return InsertIntoList(m_alphaBoatAtomicList, atomic, dist,
                          &RenderAtomic);
}

bool CVisibilityPlugins::InsertAtomicIntoReallyDrawLastList(
    RpAtomic* atomic, float dist) {
    return InsertIntoList(m_alphaReallyDrawLastList, atomic, dist,
                          &RenderAtomic);
}

bool CVisibilityPlugins::InsertEntityIntoReallyDrawLastList(
    CEntity* entity, float dist) {
    return InsertIntoList(m_alphaReallyDrawLastList, entity, dist,
                          &RenderEntity);
}

bool CVisibilityPlugins::InsertEntityIntoUnderwaterList(
    CEntity* entity, float dist) {
    return InsertIntoList(m_alphaUnderwaterEntityList, entity, dist,
                          &RenderEntity);
}

bool CVisibilityPlugins::InsertObjectIntoSortedList(
    void* object, float dist, RenderFunction fn) {
    return InsertIntoList(m_alphaEntityList, object, dist, fn);
}

bool CVisibilityPlugins::InsertEntityIntoSortedList(CEntity* entity,
                                                    float dist) {
    if (entity->m_nModelIndex == MI_GRASSHOUSE ||
        entity->m_nModelIndex == MI_GASSTATION) {
        if (InsertIntoList(m_alphaReallyDrawLastList, entity, dist,
                           &RenderEntity))
            return true;
        // Falls through to the normal list when the
        // really-draw-last list is full (quirk kept).
    }
    // bUnderwater is bit20 of m_nFlags (byte +0x2A bit4).
    AlphaList& list = entity->m_nFlags.bUnderwater
                          ? m_alphaUnderwaterEntityList
                          : m_alphaEntityList;
    return InsertIntoList(list, entity, dist, &RenderEntity);
}

// --- List rendering ------------------------------------------

void CVisibilityPlugins::RenderAtomic(void* atomic, float) {
    AtomicDefaultRenderCallBack(static_cast<RpAtomic*>(atomic));
}

void CVisibilityPlugins::RenderOrderedList(AlphaList& list) {
    RenderList(list);
}

void CVisibilityPlugins::RenderAlphaAtomics() {
    RenderList(m_alphaList);
}

void CVisibilityPlugins::RenderBoatAlphaAtomics() {
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(intptr_t(1)));
    RenderList(m_alphaBoatAtomicList);
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(intptr_t(2)));
}

void CVisibilityPlugins::RenderFadingUnderwaterEntities() {
    RenderList(m_alphaUnderwaterEntityList);
}

void CVisibilityPlugins::RenderReallyDrawLastObjects() {
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    RwRenderStateSet(static_cast<RwRenderState>(6),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(8),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(intptr_t(5)));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(intptr_t(6)));
    RwRenderStateSet(static_cast<RwRenderState>(14),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(intptr_t(1)));
    SetAmbientColours();
    DeActivateDirectional();
    RenderList(m_alphaReallyDrawLastList);
    RwRenderStateSet(static_cast<RwRenderState>(14), nullptr);
}

void CVisibilityPlugins::RenderFadingEntities() {
    if (MobileSettings::settings.field10 == 3) {
        _rpSkipBlendRender(true);
        _rpSkipNonblendRender(false);
        RenderList(m_alphaEntityList);
        _rpSkipBlendRender(false);
        _rpSkipNonblendRender(true);
        RenderList(m_alphaEntityList);
        _rpSkipNonblendRender(false);
    } else {
        RenderList(m_alphaEntityList);
    }
    // RenderBoatAlphaAtomics inlined.
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(intptr_t(1)));
    RenderList(m_alphaBoatAtomicList);
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(intptr_t(2)));
}

void CVisibilityPlugins::RenderEntity(void* object, float dist) {
    CEntity* entity = static_cast<CEntity*>(object);
    void* rwObject = entity->m_pRwObject;
    if (!rwObject)
        return;
    CBaseModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex];
    // Model info flag bit3: render state 8 = nullptr before,
    // restored to 1 after (TERAMATI 0x6FBCB4).
    if (modelInfo->m_flags & 0x8)
        RwRenderStateSet(static_cast<RwRenderState>(8), nullptr);
    // bDistanceFade is bit15 of m_nFlags (byte +0x29 bit7).
    if (!entity->m_nFlags.bDistanceFade) {
        // State 30 = 100 only outdoors (currArea == 0) for
        // model infos without flag bit3, else nullptr.
        void* state30 = nullptr;
        if (CGame::currArea == 0 && !(modelInfo->m_flags & 0x8))
            state30 = reinterpret_cast<void*>(intptr_t(100));
        RwRenderStateSet(static_cast<RwRenderState>(30), state30);
        CRenderer::RenderOneNonRoad(entity);
    } else {
        RwRenderStateSet(static_cast<RwRenderState>(30), nullptr);
        int32 alpha =
            CalculateFadingAtomicAlpha(modelInfo, entity, dist);
        entity->m_nFlags.bImBeingRendered = true; // bit13
        // bBackfaceCulled (bit27) clear: state 20 = 1 / 2.
        if (!entity->m_nFlags.bBackfaceCulled)
            RwRenderStateSet(static_cast<RwRenderState>(20),
                             reinterpret_cast<void*>(intptr_t(1)));
        bool lighting = entity->SetupLighting();
        if (RwObjectType(rwObject) == 1) {
            // Atomic object.
            SetupRenderFadingAtomic(modelInfo, alpha);
            RenderAtomicWithAlpha(
                static_cast<RpAtomic*>(rwObject), alpha);
            ResetRenderFadingAtomic(modelInfo);
        } else {
            RenderFadingClump(modelInfo,
                              static_cast<RpClump*>(rwObject), alpha);
        }
        entity->RemoveLighting(lighting);
        entity->m_nFlags.bImBeingRendered = false;
        if (!entity->m_nFlags.bBackfaceCulled)
            RwRenderStateSet(static_cast<RwRenderState>(20),
                             reinterpret_cast<void*>(intptr_t(2)));
    }
    if (modelInfo->m_flags & 0x8)
        RwRenderStateSet(static_cast<RwRenderState>(8),
                         reinterpret_cast<void*>(intptr_t(1)));
}

// --- Fading ---------------------------------------------------

RpAtomic* CVisibilityPlugins::RenderAtomicWithAlphaCB(RpAtomic* atomic,
                                                      void* data) {
    // Gate is RwObject.flags byte +0x02 bit2, not type +0x00
    // (TERAMATI 0x6FA144 ldrb [x19,#2] / tbz #2; batch36).
    if (*reinterpret_cast<const uint8*>(
            reinterpret_cast<const char*>(atomic) + 0x2) &
        0x4) {
        int32 alpha = *static_cast<int32*>(data);
        emu_EnableAlphaModulate(alpha / 255.0f);
        AtomicDefaultRenderCallBack(atomic);
        emu_DisableAlphaModulate();
    }
    return atomic;
}

void CVisibilityPlugins::RenderAtomicWithAlpha(RpAtomic* atomic,
                                               int32 alpha) {
    emu_EnableAlphaModulate(alpha / 255.0f);
    AtomicDefaultRenderCallBack(atomic);
    emu_DisableAlphaModulate();
}

void CVisibilityPlugins::SetupRenderFadingAtomic(
    CBaseModelInfo* modelInfo, int32) {
    if (modelInfo->m_flags & 0x4)
        RwRenderStateSet(static_cast<RwRenderState>(11),
                         reinterpret_cast<void*>(intptr_t(2)));
}

void CVisibilityPlugins::ResetRenderFadingAtomic(
    CBaseModelInfo* modelInfo) {
    if (modelInfo->m_flags & 0x4)
        RwRenderStateSet(static_cast<RwRenderState>(11),
                         reinterpret_cast<void*>(intptr_t(6)));
}

void CVisibilityPlugins::RenderFadingAtomic(CBaseModelInfo* modelInfo,
                                            RpAtomic* atomic,
                                            int32 alpha) {
    SetupRenderFadingAtomic(modelInfo, alpha);
    emu_EnableAlphaModulate(alpha / 255.0f);
    AtomicDefaultRenderCallBack(atomic);
    emu_DisableAlphaModulate();
    ResetRenderFadingAtomic(modelInfo);
}

void CVisibilityPlugins::RenderFadingClump(CBaseModelInfo* modelInfo,
                                           RpClump* clump,
                                           int32 alpha) {
    SetupRenderFadingAtomic(modelInfo, alpha);
    RpClumpForAllAtomics(clump, &RenderAtomicWithAlphaCB, &alpha);
    ResetRenderFadingAtomic(modelInfo);
}

int32 CVisibilityPlugins::CalculateFadingAtomicAlpha(
    CBaseModelInfo* modelInfo, CEntity* entity, float dist) {
    float fadeDist = FadeDistMult * 22.0f;
    float lodDist = modelInfo->m_lodDistance *
                    TheCamera.LODDistMultiplier;
    // Collision bounding sphere radius at m_pColModel+0x24.
    float radius = *reinterpret_cast<float*>(
        reinterpret_cast<char*>(modelInfo->m_pColModel) + 0x24);
    float farDist = CRenderer::ms_fFarClipPlane + radius;
    if (lodDist > farDist)
        lodDist = farDist;
    float denom = fadeDist;
    if (!entity->m_pLod) {
        float t = modelInfo->m_lodDistance < lodDist
                      ? modelInfo->m_lodDistance
                      : lodDist;
        if (t > 150.0f)
            denom = t / 15.0f + 10.0f;
        // bIsBIGBuilding is bit8 of m_nFlags.
        if (entity->m_nFlags.bIsBIGBuilding)
            lodDist *= CRenderer::ms_lowLodDistScale;
    }
    float scale = (lodDist + fadeDist - dist) / denom * 0.8f;
    if (scale > 1.0f)
        scale = 1.0f;
    // No lower clamp (quirk kept); truncation toward zero.
    return static_cast<int32>(scale * modelInfo->m_alpha);
}

// --- Vehicle/ped render callbacks ----------------------------

RpAtomic* CVisibilityPlugins::RenderWheelAtomicCB(RpAtomic* atomic) {
    AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderVehicleReallyLowDetailCB(
    RpAtomic* atomic) {
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
        return atomic;
    SetAtomicFlag(atomic, 0x2000);
    return RenderWithClumpAlpha(atomic);
}

RpAtomic* CVisibilityPlugins::RenderVehicleLoDetailCB_Boat(
    RpAtomic* atomic) {
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
        return atomic;
    SetAtomicFlag(atomic, 0x2000);
    return RenderWithClumpAlpha(atomic);
}

RpAtomic* CVisibilityPlugins::RenderVehicleReallyLowDetailCB_BigVehicle(
    RpAtomic* atomic) {
    if (gVehicleDistanceFromCamera >= ms_bigVehicleLod0Dist)
        AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderVehicleHiDetailCB(
    RpAtomic* atomic) {
    return RenderHiDetail(atomic, ms_vehicleLod0Dist,
                          ms_cullCompsDist, false);
}

RpAtomic* CVisibilityPlugins::RenderTrainHiDetailCB(RpAtomic* atomic) {
    return RenderHiDetail(atomic, ms_bigVehicleLod0Dist,
                          ms_cullCompsDist, false);
}

RpAtomic* CVisibilityPlugins::RenderVehicleHiDetailCB_BigVehicle(
    RpAtomic* atomic) {
    return RenderHiDetail(atomic, ms_bigVehicleLod0Dist,
                          ms_cullBigCompsDist, true);
}

RpAtomic* CVisibilityPlugins::RenderVehicleHiDetailCB_Boat(
    RpAtomic* atomic) {
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist) {
        RenderVehicleCB_ControlRenderMultiPassLOD(
            atomic, gVehicleDistanceFromCamera);
        AtomicDefaultRenderCallBack(atomic);
    }
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderVehicleHiDetailAlphaCB(
    RpAtomic* atomic) {
    return RenderHiDetailAlpha(atomic, ms_vehicleLod0Dist,
                               ms_cullCompsDist, false, false);
}

RpAtomic* CVisibilityPlugins::RenderTrainHiDetailAlphaCB(
    RpAtomic* atomic) {
    return RenderHiDetailAlpha(atomic, ms_bigVehicleLod0Dist,
                               ms_cullCompsDist, false, true);
}

RpAtomic* CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_BigVehicle(
    RpAtomic* atomic) {
    return RenderHiDetailAlpha(atomic, ms_bigVehicleLod0Dist,
                               ms_cullBigCompsDist, true, false);
}

RpAtomic* CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_Boat(
    RpAtomic* atomic) {
    float dist = gVehicleDistanceFromCamera;
    if (dist >= ms_vehicleLod0Dist)
        return atomic;
    RenderVehicleCB_ControlRenderMultiPassLOD(atomic, dist);
    // Flag 0x40 atomics go to the boat alpha list, the rest
    // render immediately.
    if ((GetAtomicId(atomic) & 0x40) &&
        InsertAtomicIntoBoatSortedList(atomic, dist))
        return atomic;
    AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderHeliRotorAlphaCB(RpAtomic* atomic) {
    float dist = gVehicleDistanceFromCamera;
    if (dist >= ms_bigVehicleLod0Dist)
        return atomic;
    RwMatrixTag* clumpMatrix =
        RwFrameGetLTM(AtomicClump(atomic)->frame);
    RwV3d vec = RwFrameGetLTM(AtomicFrame(atomic))->pos;
    vec.x -= ms_pCameraPosn->x;
    vec.y -= ms_pCameraPosn->y;
    vec.z -= ms_pCameraPosn->z;
    float insertDist = (vec.x * clumpMatrix->at.x +
                        vec.y * clumpMatrix->at.y +
                        vec.z * clumpMatrix->at.z) *
                           20.0f +
                       dist;
    if (!InsertAtomicIntoSortedList(atomic, insertDist))
        AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderHeliTailRotorAlphaCB(
    RpAtomic* atomic) {
    float dist = gVehicleDistanceFromCamera;
    if (dist >= ms_vehicleLod0Dist)
        return atomic;
    RwMatrixTag* clumpMatrix =
        RwFrameGetLTM(AtomicClump(atomic)->frame);
    RwV3d vec = RwFrameGetLTM(AtomicFrame(atomic))->pos;
    vec.x -= ms_pCameraPosn->x;
    vec.y -= ms_pCameraPosn->y;
    vec.z -= ms_pCameraPosn->z;
    // z term of the right dot subtracted (quirk kept).
    float rightDot = vec.x * clumpMatrix->right.x +
                     vec.y * clumpMatrix->right.y -
                     vec.z * clumpMatrix->right.z;
    float upDot = vec.x * clumpMatrix->up.x +
                  vec.y * clumpMatrix->up.y +
                  vec.z * clumpMatrix->up.z;
    float insertDist = dist + (rightDot - upDot);
    if (!InsertAtomicIntoSortedList(atomic, insertDist))
        AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderObjNormalAtomic(RpAtomic* atomic) {
    RwMatrixTag* ltm = RwFrameGetLTM(AtomicFrame(atomic));
    RwV3d vec = {ltm->pos.x - ms_pCameraPosn->x,
                 ltm->pos.y - ms_pCameraPosn->y,
                 ltm->pos.z - ms_pCameraPosn->z};
    float len = RwV3dLength(&vec);
    float dot = vec.x * ltm->up.x + vec.y * ltm->up.y +
                vec.z * ltm->up.z;
    if (len > 8.0f && dot < len * -0.3f)
        return atomic;
    AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderFadingClumpCB(RpAtomic* atomic) {
    return RenderWithClumpAlpha(atomic);
}

RpAtomic* CVisibilityPlugins::RenderPedCB(RpAtomic* atomic) {
    RpClump* clump = AtomicClump(atomic);
    float dist = DistSquared(RwFrameGetLTM(clump->frame)->pos,
                             *ms_pCameraPosn);
    if (dist < ms_pedLodDist)
        RenderWithClumpAlpha(atomic);
    return atomic;
}

RpAtomic* CVisibilityPlugins::RenderWeaponCB(RpAtomic* atomic) {
    RpClump* clump = AtomicClump(atomic);
    CBaseModelInfo* modelInfo = reinterpret_cast<CBaseModelInfo*>(
        *FrameInfo(clump->frame));
    float lodDist = modelInfo->m_lodDistance *
                    TheCamera.LODDistMultiplier;
    float dist = DistSquared(RwFrameGetLTM(clump->frame)->pos,
                             *ms_pCameraPosn);
    if (dist < lodDist * lodDist)
        AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

RpMaterial* SetTextureCB(RpMaterial* material, void* data) {
    RpMaterialSetTexture(material, static_cast<RwTexture*>(data));
    return material;
}

RpMaterial* SetAlphaCB(RpMaterial* material, void* data) {
    // Material colour alpha byte at +0x0B.
    *reinterpret_cast<uint8*>(reinterpret_cast<char*>(material) +
                              0xB) =
        static_cast<uint8>(reinterpret_cast<intptr_t>(data));
    return material;
}

RpAtomic* CVisibilityPlugins::RenderPlayerCB(RpAtomic* atomic) {
    // Player texture pointer at CWorld::Players+0x1C8
    // (field name INFERENSI).
    void* texture = *reinterpret_cast<void**>(CWorld::Players + 0x1C8);
    if (texture) {
        RpGeometry* geometry = *reinterpret_cast<RpGeometry**>(
            reinterpret_cast<char*>(atomic) + 0x30);
        RpGeometryForAllMaterials(geometry, &SetTextureCB, texture);
    }
    AtomicDefaultRenderCallBack(atomic);
    return atomic;
}

void CVisibilityPlugins::RenderWeaponPedsForPC() {
    // Function-local statics, .data values TERAMATI.
    static const RwV3d parachuteOffset = {0.1f, -0.15f, 0.0f};
    static const RwV3d axis = {1.0f, 0.0f, 0.0f};
    static const RwV3d trans = {0.04f, -0.05f, 0.0f};

    RwRenderStateSet(static_cast<RwRenderState>(6),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(8),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(14),
                     reinterpret_cast<void*>(intptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(intptr_t(5)));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(intptr_t(6)));
    RwRenderStateSet(static_cast<RwRenderState>(30),
                     reinterpret_cast<void*>(intptr_t(20)));

    // Tail-to-head, like the alpha lists.
    for (CLink<CPed*>* link = ms_weaponPedsForPC.m_lastLink.m_pPrev;
         link != &ms_weaponPedsForPC.m_firstLink;
         link = link->m_pPrev) {
        CPed* ped = link->item;
        if (!ped)
            continue;
        char* pedBytes = reinterpret_cast<char*>(ped);
        // Weapon clump at +0x650, weapons array at +0x730
        // (stride 0x20, type first), current slot int8 at
        // +0x8DC; names INFERENSI, offsets TERAMATI.
        RpClump* weaponClump =
            *reinterpret_cast<RpClump**>(pedBytes + 0x650);
        if (!weaponClump)
            continue;
        // Virtual call at vtable+0xA0 (slot 20); name
        // BELUM TERBUKTI.
        void** vtable = *reinterpret_cast<void***>(ped);
        reinterpret_cast<void (*)(CPed*)>(vtable[20])(ped);
        int32 weaponType = *reinterpret_cast<int32*>(
            pedBytes + 0x730 + 0x20 * static_cast<int8>(pedBytes[0x8DC]));
        int32 boneId = weaponType == 46 ? 3 : 24;
        RpHAnimHierarchy* hierarchy = GetAnimHierarchyFromSkinClump(
            *reinterpret_cast<RpClump**>(pedBytes + 0x20));
        RwMatrixTag* matrixArray =
            RpHAnimHierarchyGetMatrixArray(hierarchy);
        int32 index = RpHAnimIDGetIndex(hierarchy, boneId);
        RwFrame* frame = weaponClump->frame;
        frame->modelling = matrixArray[index];
        if (weaponType == 46) {
            RwMatrixTranslate(&frame->modelling, &parachuteOffset,
                              static_cast<RwOpCombineType>(1));
            RwMatrixRotate(&frame->modelling, &CPedIK::YaxisIK, 90.0f,
                           static_cast<RwOpCombineType>(1));
        }
        ped->SetGunFlashAlpha(false);
        RwFrameUpdateObjects(frame);
        RpClumpRender(weaponClump);
        CWeaponInfo* weaponInfo = CWeaponInfo::GetWeaponInfo(
            static_cast<eWeaponType>(weaponType),
            ped->GetWeaponSkill());
        // Second pass (dual wield) when weaponInfo+0x19 bit3.
        if (*reinterpret_cast<uint8*>(
                reinterpret_cast<char*>(weaponInfo) + 0x19) &
            0x8) {
            matrixArray = RpHAnimHierarchyGetMatrixArray(hierarchy);
            index = RpHAnimIDGetIndex(hierarchy, 34);
            frame->modelling = matrixArray[index];
            RwMatrixRotate(&frame->modelling, &axis, 180.0f,
                           static_cast<RwOpCombineType>(1));
            RwMatrixTranslate(&frame->modelling, &trans,
                              static_cast<RwOpCombineType>(1));
            ped->SetGunFlashAlpha(true);
            RwFrameUpdateObjects(frame);
            RpClumpRender(weaponClump);
        }
        ped->ResetGunFlashAlpha();
    }
}
