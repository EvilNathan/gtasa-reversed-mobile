#pragma once

#include "../../core/Types.h"
#include "../Animation/RpAnimBlend.h" // RpAtomic, RpClump, RwFrame,
                                       // RwBool, RwMatrixTag, RwV3d
#include "../Core/Entity.h"            // CEntity
#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo, u_native,
                                        // TheCamera (partial)

// CVisibilityPlugins — original in RwStuff/VisibilityPlugins.cpp
// (DWARF decl VisibilityPlugins.h:38, size 0x01, static-only).
// Bodies in VisibilityPlugins.cpp from the arm64 disassembly of
// the locked target at 0x6F93AC..0x6FC4C8: all 85 ledger
// CVisibilityPlugins symbols plus the 4 other symbols of the same
// TU (setClumpForAllAtomicsFlagCB 0x6F9CF8,
// clearClumpForAllAtomicsFlagCB 0x6F9D48, SetAlphaCB 0x6F9E98,
// SetTextureCB 0x6FB360; 89 symbols total).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Plugin data (sizes TERAMATI from PluginAttach 0x6F947C, plugin
// ids 0x253F200 atomic / 0x253F201 clump / 0x253F202 frame):
// - RpAtomic, 8 bytes: int16 modelInfoIndex at +0 (-1 = none),
//   uint16 id/flags/userValue at +2 (one field, three names:
//   SetAtomicId/SetUserValue overwrite it, SetAtomicFlag ORs
//   into it), +4..+7 never touched in this TU.
// - RwFrame, 8 bytes: u_native hierarchy id — but
//   SetClumpModelInfo stores the CClumpModelInfo* of the clump
//   root frame in the same slot, and GetClumpModelInfo /
//   FrustumSphereCB / RenderWeaponCB read it back as a model
//   info pointer. The two uses share the slot (quirk kept).
// - RpClump, 0x10 bytes: visibility callback pointer at +0 and
//   int32 alpha at +4, overlapping the high half of the pointer
//   (32-bit-era layout kept on arm64). ClumpConstructor stores
//   DefaultVisibilityCB then alpha=0xFF over its high bytes, and
//   IsClumpVisible tail-calls the full 64-bit value at +0, so
//   the callback pointer is corrupted by any alpha write
//   (TERAMATI; reproduced as-is). +8..+0xF never touched here.
//   ClumpCopyConstructor copies only the 8 bytes at +0, so a
//   cloned clump inherits callback+alpha but nothing else.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - ModelInfo/ClumpModelInfo.h carries a partial
//   CVisibilityPlugins declaration (6 methods). This header is
//   the full definition and cannot be included together with
//   it; replace the partial declaration with an include of
//   this header. The 6 signatures match exactly.
// - Core/Streaming.h, Collision/Collision.h and
//   Animation/AnimManager.h each define their own
//   CLink<T>/CLinkList<T> with the same DWARF layout; the copy
//   below cannot be included together with any of them.
// - ModelInfo/VehicleModelInfo.cpp reaches several callbacks
//   through asm labels with WRONG name lengths (e.g.
//   _ZN18CVisibilityPlugins25RenderVehicleHiDetailCBEP8RpAtomic
//   for the real ...23RenderVehicleHiDetailCB...), so those
//   references do not bind to the definitions here; same for
//   its ClearClumpForAllAtomicsFlag label (…EP7RpClumpj, real
//   …EP7RpClumpi). Fix the labels when integrating.
// - tests/collision_stubs.cpp weak-stubs several methods here;
//   the strong definitions in VisibilityPlugins.cpp win.

class CPed;           // Entities/Ped.h, not yet reversed
class CClumpModelInfo; // ModelInfo/ClumpModelInfo.h
struct RwCamera;      // RenderWare, incomplete here
struct RpMaterial;    // RenderWare, incomplete here
struct RwTexture;     // RenderWare, incomplete here

// DWARF RwSphere (basphere.h), size 0x10.
struct RwSphere {
    RwV3d centre; // 0x00
    float radius; // 0x0C
};
VALIDATE_SIZE(RwSphere, 0x10);
VALIDATE_OFFSET(RwSphere, radius, 0xC);

using RpAtomicCallBackRender = RpAtomic* (*)(RpAtomic*);
using RpClumpCallBack = RwBool (*)(RpClump*);

// CLink<T> / CLinkList<T> (Templates/LinkList.h; CLinkList size
// 0x68 for pointer T, 0xA8 for AlphaObjectInfo, DWARF + the
// static spacing in .bss). Only the operations this TU inlines
// are reproduced: Init/Shutdown/Clear and link insertion.
// Free links are handed out in store order (store[0] first):
// Init inserts store[count-1]..store[0] at the free-list head
// (TERAMATI 0x6F954C).
template <typename T>
class CLink {
public:
    T item;         // 0x00
    CLink* m_pPrev; // 0x08 (0x18 for AlphaObjectInfo)
    CLink* m_pNext; // 0x10 (0x20 for AlphaObjectInfo)
};

template <typename T>
class CLinkList {
public:
    CLink<T> m_firstLink;     // sentinel, used list head
    CLink<T> m_lastLink;      // sentinel, used list tail
    CLink<T> m_firstFreeLink; // sentinel, free list head
    CLink<T> m_lastFreeLink;  // sentinel, free list tail
    CLink<T>* m_pStore;

    void Init(int32 count) {
        m_pStore = new CLink<T>[count];
        m_firstLink.m_pNext = &m_lastLink;
        m_lastLink.m_pPrev = &m_firstLink;
        m_firstFreeLink.m_pNext = &m_lastFreeLink;
        m_lastFreeLink.m_pPrev = &m_firstFreeLink;
        for (int32 i = count - 1; i >= 0; i--)
            InsertFreeLink(&m_pStore[i]);
    }
    // delete[] on the store, then null it; a null store is
    // skipped (TERAMATI Shutdown 0x6F994C).
    void Shutdown() {
        if (m_pStore)
            delete[] m_pStore;
        m_pStore = nullptr;
    }
    // Move every used link back to the free list head
    // (TERAMATI InitAlphaAtomicList 0x6FB9D8).
    void Clear() {
        while (m_firstLink.m_pNext != &m_lastLink) {
            CLink<T>* link = m_firstLink.m_pNext;
            RemoveLink(link);
            InsertFreeLink(link);
        }
    }
    static void RemoveLink(CLink<T>* link) {
        link->m_pPrev->m_pNext = link->m_pNext;
        link->m_pNext->m_pPrev = link->m_pPrev;
    }
    void InsertLink(CLink<T>* link) {
        link->m_pPrev = &m_firstLink;
        link->m_pNext = m_firstLink.m_pNext;
        m_firstLink.m_pNext->m_pPrev = link;
        m_firstLink.m_pNext = link;
    }
    void InsertFreeLink(CLink<T>* link) {
        link->m_pPrev = &m_firstFreeLink;
        link->m_pNext = m_firstFreeLink.m_pNext;
        m_firstFreeLink.m_pNext->m_pPrev = link;
        m_firstFreeLink.m_pNext = link;
    }
    // First free link, or nullptr when the free list is empty.
    // The link is NOT unlinked here; callers unlink it
    // (TERAMATI insert pattern throughout the TU).
    CLink<T>* GetFirstFreeLink() {
        CLink<T>* link = m_firstFreeLink.m_pNext;
        return link == &m_lastFreeLink ? nullptr : link;
    }
};

VALIDATE_SIZE(CLink<CPed*>, 0x18);
VALIDATE_OFFSET(CLink<CPed*>, m_pPrev, 0x8);
VALIDATE_OFFSET(CLink<CPed*>, m_pNext, 0x10);
VALIDATE_SIZE(CLinkList<CPed*>, 0x68);
VALIDATE_OFFSET(CLinkList<CPed*>, m_lastLink, 0x18);
VALIDATE_OFFSET(CLinkList<CPed*>, m_firstFreeLink, 0x30);
VALIDATE_OFFSET(CLinkList<CPed*>, m_lastFreeLink, 0x48);
VALIDATE_OFFSET(CLinkList<CPed*>, m_pStore, 0x60);

class CVisibilityPlugins {
public:
    // VisibilityPlugins.h:42-55 (DWARF). AlphaObjectInfo size
    // 0x18: pObj 0x00, RenderFn 0x08, dist 0x10.
    using RenderFunction = void (*)(void*, float);
    struct AlphaObjectInfo {
        void* pObj;           // 0x00
        RenderFunction RenderFn; // 0x08
        float dist;           // 0x10
        // 0x14..0x17 tail padding
    };

    // Statics (addresses TERAMATI via nm/GOT). The three plugin
    // offsets start at -1 (.data initial values).
    static int32 ms_atomicPluginOffset; // 0x88F624
    static int32 ms_framePluginOffset;  // 0x88F628
    static int32 ms_clumpPluginOffset;  // 0x88F62C
    static RpAtomicCallBackRender ms_defaultRenderer; // 0xD28610
    static RwCamera* ms_pCamera;                      // 0xD28618
    static RwV3d* ms_pCameraPosn;                     // 0xD28620
    // Squared distances, (re)computed by SetRenderWareCamera.
    static float ms_vehicleLod0RenderMultiPassDist; // 0xD28970
    static float ms_vehicleLod0Dist;                // 0xD28974
    static float ms_vehicleLod1Dist;                // 0xD28978
    // Declared in DWARF (VisibilityPlugins.h:200/202) but with
    // no symbol/storage in this build — eliminated, never read
    // or written in the TU (TERAMATI). Declared only; defining
    // them would create symbols the original does not have.
    static float ms_vehicleFadeDist;
    static float ms_bigVehicleLod0Dist; // 0xD2897C
    static float ms_bigVehicleLod1Dist;
    static float ms_pedLodDist;       // 0xD28980
    static float ms_pedFadeDist;      // 0xD28984
    static float ms_cullCompsDist;    // 0xD28988
    static float ms_cullBigCompsDist; // 0xD2898C
    static CLinkList<AlphaObjectInfo> m_alphaList; // 0xD28628
    static CLinkList<AlphaObjectInfo> m_alphaEntityList; // 0xD28778
    static CLinkList<AlphaObjectInfo>
        m_alphaUnderwaterEntityList; // 0xD28820
    static CLinkList<AlphaObjectInfo> m_alphaBoatAtomicList; // 0xD286D0
    static CLinkList<AlphaObjectInfo>
        m_alphaReallyDrawLastList; // 0xD288C8
    static CLinkList<CPed*> ms_weaponPedsForPC; // 0xD28990

    // Returns (atomicOffset != -1 && clumpOffset != -1); the
    // frame offset is not checked (quirk, TERAMATI 0x6F947C).
    static RwBool PluginAttach(); // 0x6F947C
    static void Initialise();     // 0x6F954C
    static void Shutdown();       // 0x6F994C
    // Clear m_alphaList (used links back to the free list).
    static void InitAlphaAtomicList(); // 0x6FB9D8
    // Clear m_alphaEntityList, m_alphaBoatAtomicList,
    // m_alphaUnderwaterEntityList and m_alphaReallyDrawLastList
    // (in that order, TERAMATI 0x6FBA24).
    static void InitAlphaEntityList(); // 0x6FBA24

    static void RenderEntity(void* entity, float dist); // 0x6FBCB4
    // Tail-calls AtomicDefaultRenderCallBack; dist ignored.
    static void RenderAtomic(void* atomic, float dist); // 0x6FBB48
    // No symbol (inlined in the original); body INFERENSI.
    static void RenderAtomicList(
        CLinkList<AlphaObjectInfo>& list) {
        RenderOrderedList(list);
    }
    static void RenderAlphaAtomics();     // 0x6FC1A8
    static void RenderBoatAlphaAtomics(); // 0x6FC22C
    static void RenderFadingEntities();   // 0x6FC284
    static void RenderFadingUnderwaterEntities(); // 0x6FC398
    static void RenderReallyDrawLastObjects();    // 0x6FC3DC
    // No symbol (inlined in the original); body INFERENSI.
    static void RenderFadingEntities(
        CLinkList<AlphaObjectInfo>& list) {
        RenderOrderedList(list);
    }
    // Render tail-to-head (descending dist): inserts keep the
    // list ascending, rendering walks m_pPrev from the tail
    // sentinel (TERAMATI 0x6FC1EC).
    static void RenderOrderedList(
        CLinkList<AlphaObjectInfo>& list); // 0x6FC1EC

    // All inserts return false when the target list has no
    // free link. InsertEntityIntoSortedList diverts
    // MI_GRASSHOUSE/MI_GASSTATION to the really-draw-last list
    // (falling back to the normal list when that is full) and
    // underwater entities to the underwater list.
    static bool InsertAtomicIntoSortedList(RpAtomic* atomic,
                                           float dist); // 0x6FA6CC
    static bool InsertAtomicIntoBoatSortedList(RpAtomic* atomic,
                                               float dist); // 0x6FB2C4
    static bool InsertEntityIntoSortedList(CEntity* entity,
                                           float dist); // 0x6FBB4C
    static bool InsertEntityIntoUnderwaterList(CEntity* entity,
                                               float dist); // 0x6FBFDC
    static bool InsertAtomicIntoReallyDrawLastList(
        RpAtomic* atomic, float dist); // 0x6FC10C
    static bool InsertEntityIntoReallyDrawLastList(
        CEntity* entity, float dist); // 0x6FBF40
    // Inserts into m_alphaEntityList (not a parameter).
    static bool InsertObjectIntoSortedList(void* object, float dist,
                                           RenderFunction fn); // 0x6FC078
    // No symbols (inlined in the original); bodies INFERENSI.
    static CLinkList<AlphaObjectInfo>& GetAlphaList() {
        return m_alphaList;
    }
    static CLinkList<AlphaObjectInfo>& GetAlphaUnderwaterList() {
        return m_alphaUnderwaterEntityList;
    }

    static void SetModelInfoIndex(RpAtomic* atomic,
                                  int32 index); // 0x6F9C58
    static int32 GetModelInfoIndex(RpAtomic* atomic); // 0x6F9C6C
    // nullptr when the index is -1, else
    // CModelInfo::ms_modelInfoPtrs[index] (no bounds check).
    static CBaseModelInfo* GetModelInfo(RpAtomic* atomic); // 0x6F9C80
    static void SetAtomicId(RpAtomic* atomic, int32 id);   // 0x6F9CB0
    static void SetAtomicFlag(RpAtomic* atomic,
                              uint16 flag); // 0x6F9CC8
    static void SetClumpForAllAtomicsFlag(RpClump* clump,
                                          int32 flag); // 0x6F9CE8
    static void ClearAtomicFlag(RpAtomic* atomic,
                                uint16 flag); // 0x6F9D18
    static void ClearClumpForAllAtomicsFlag(RpClump* clump,
                                            int32 flag); // 0x6F9D38
    static int32 GetAtomicId(RpAtomic* atomic); // 0x6F9D68
    static void SetUserValue(RpAtomic* atomic,
                             uint16 value); // 0x6F9D80
    static uint16 GetUserValue(RpAtomic* atomic); // 0x6F9D98
    static void SetFrameHierarchyId(RwFrame* frame,
                                    u_native id); // 0x6FB75C
    static u_native GetFrameHierarchyId(RwFrame* frame); // 0x6FB770
    // Stores modelInfo in the clump root frame's plugin slot;
    // for vehicle model infos (GetModelType() == 6) also sets
    // the clump visibility callback (big-vehicle variant for
    // vehicle types 6 and 8 at modelInfo+0x6C).
    static void SetClumpModelInfo(RpClump* clump,
                                  CClumpModelInfo* modelInfo); // 0x6FB92C
    static CClumpModelInfo* GetClumpModelInfo(RpClump* clump); // 0x6FB58C
    static void SetClumpAlpha(RpClump* clump, int32 alpha); // 0x6FB9C0
    static int32 GetClumpAlpha(RpClump* clump);             // 0x6FA290
    // Tail-calls the clump plugin callback at +0 (see the
    // alpha-overlap quirk at the top).
    static RwBool IsClumpVisible(RpClump* clump);   // 0x6FB9AC
    static RwBool IsAtomicVisible(RpAtomic* atomic); // 0x6FB6EC

    // Only for clumps whose RwObject type byte is 2: sets
    // gVehicleDistanceFromCamera (squared) and the file-static
    // gAngleWithHorizontal. The distance uses the frame LTM
    // position, the angle the modelling position (quirk).
    static void SetupVehicleVariables(RpClump* clump); // 0x6F9DB0

    static RpAtomic* RenderVehicleReallyLowDetailCB(
        RpAtomic* atomic); // 0x6FA1E8
    static RpAtomic* RenderVehicleHiDetailCB(
        RpAtomic* atomic); // 0x6FA3AC
    static RpAtomic* RenderVehicleHiDetailAlphaCB(
        RpAtomic* atomic); // 0x6FA4D0
    static RpAtomic* RenderTrainHiDetailCB(
        RpAtomic* atomic); // 0x6FA9FC
    static RpAtomic* RenderTrainHiDetailAlphaCB(
        RpAtomic* atomic); // 0x6FAB20
    static RpAtomic* RenderWheelAtomicCB(RpAtomic* atomic); // 0x6F9EA0
    static RpAtomic* RenderHeliRotorAlphaCB(
        RpAtomic* atomic); // 0x6FA768
    static RpAtomic* RenderHeliTailRotorAlphaCB(
        RpAtomic* atomic); // 0x6FA8A8
    static RpAtomic* RenderVehicleReallyLowDetailCB_BigVehicle(
        RpAtomic* atomic); // 0x6FAD34
    // No symbols (inlined in the original); bodies INFERENSI
    // as aliases of the really-low / hi-detail-alpha variants.
    static RpAtomic* RenderVehicleLowDetailCB_BigVehicle(
        RpAtomic* atomic) {
        return RenderVehicleReallyLowDetailCB_BigVehicle(atomic);
    }
    static RpAtomic* RenderVehicleHiDetailCB_BigVehicle(
        RpAtomic* atomic); // 0x6FAD7C
    static RpAtomic* RenderVehicleLowDetailAlphaCB_BigVehicle(
        RpAtomic* atomic) {
        return RenderVehicleHiDetailAlphaCB_BigVehicle(atomic);
    }
    static RpAtomic* RenderVehicleHiDetailAlphaCB_BigVehicle(
        RpAtomic* atomic); // 0x6FAE80
    static RpAtomic* RenderVehicleHiDetailCB_Boat(
        RpAtomic* atomic); // 0x6FB124
    static RpAtomic* RenderVehicleHiDetailAlphaCB_Boat(
        RpAtomic* atomic); // 0x6FB1A4
    static RpAtomic* RenderVehicleLoDetailCB_Boat(
        RpAtomic* atomic); // 0x6FB07C
    static RpAtomic* RenderPlayerCB(RpAtomic* atomic); // 0x6FB384
    static RpAtomic* RenderPedCB(RpAtomic* atomic);    // 0x6FB3CC
    static RpAtomic* RenderWeaponCB(RpAtomic* atomic); // 0x6FB4F4
    static RpAtomic* RenderFadingClumpCB(RpAtomic* atomic); // 0x6FB488

    // atomic+0x70 = callback, or AtomicDefaultRenderCallBack
    // when callback is nullptr.
    static void SetAtomicRenderCallback(
        RpAtomic* atomic, RpAtomicCallBackRender callback); // 0x6FB5A4
    // Sets ms_pCamera/ms_pCameraPosn and recomputes every LOD
    // distance from TheCamera multipliers (and
    // MobileSettings::settings+0x10 for the ped distances).
    static void SetRenderWareCamera(RwCamera* camera); // 0x6FB5BC
    static float GetDistanceSquaredFromCamera(RwV3d* posn); // 0x6FC490
    static void RenderWeaponPedsForPC(); // 0x6F99F4
    // No symbols (inlined in the original); bodies INFERENSI:
    // clear the list / take a free link and insert at the
    // head. BELUM TERBUKTI against call sites.
    static void ResetWeaponPedsForPC() { ms_weaponPedsForPC.Clear(); }
    static void AddWeaponPedForPC(CPed* ped) {
        CLink<CPed*>* link = ms_weaponPedsForPC.GetFirstFreeLink();
        if (!link)
            return;
        CLinkList<CPed*>::RemoveLink(link);
        link->item = ped;
        ms_weaponPedsForPC.InsertLink(link);
    }

    // Plugin constructors/destructors. The destructors and
    // DefaultVisibilityCB are trivial; constructors return
    // nothing meaningful (the object pointer is left in x0 by
    // the original codegen, TERAMATI).
    static void* AtomicConstructor(void* object, int32 offset,
                                   int32 size); // 0x6F93AC
    static void* AtomicCopyConstructor(void* dst, const void* src,
                                       int32 offset,
                                       int32 size); // 0x6F93D0
    static void* AtomicDestructor(void* object, int32 offset,
                                  int32 size); // 0x6F93FC
    static void* ClumpConstructor(void* object, int32 offset,
                                  int32 size); // 0x6F9430
    static void* ClumpCopyConstructor(void* dst, const void* src,
                                      int32 offset,
                                      int32 size); // 0x6F9460
    static void* ClumpDestructor(void* object, int32 offset,
                                 int32 size); // 0x6F9478
    static void* FrameConstructor(void* object, int32 offset,
                                  int32 size); // 0x6F9400
    static void* FrameCopyConstructor(void* dst, const void* src,
                                      int32 offset,
                                      int32 size); // 0x6F9414
    static void* FrameDestructor(void* object, int32 offset,
                                 int32 size); // 0x6F942C

    static RpAtomic* RenderObjNormalAtomic(RpAtomic* atomic); // 0x6F9EC4
    static void RenderAtomicWithAlpha(RpAtomic* atomic,
                                      int32 alpha); // 0x6F9F84
    static int32 CalculateFadingAtomicAlpha(CBaseModelInfo* modelInfo,
                                            CEntity* entity,
                                            float dist); // 0x6F9FBC
    static void SetupRenderFadingAtomic(CBaseModelInfo* modelInfo,
                                        int32 alpha); // 0x6FA084
    static void ResetRenderFadingAtomic(
        CBaseModelInfo* modelInfo); // 0x6FA09C
    static void RenderFadingAtomic(CBaseModelInfo* modelInfo,
                                   RpAtomic* atomic,
                                   int32 alpha); // 0x6FA0B4
    static void RenderFadingClump(CBaseModelInfo* modelInfo,
                                  RpClump* clump,
                                  int32 alpha); // 0x6FA180
    // data is int32* alpha; renders only when the atomic
    // RwObject type byte has bit2 set (TERAMATI 0x6FA134).
    static RpAtomic* RenderAtomicWithAlphaCB(RpAtomic* atomic,
                                             void* data); // 0x6FA134
    static RwBool DefaultVisibilityCB(RpClump* clump); // 0x6F9458
    static RwBool FrustumSphereCB(RpClump* clump);     // 0x6FB784
    static RwBool VehicleVisibilityCB(RpClump* clump); // 0x6FB7F0
    static RwBool VehicleVisibilityCB_BigVehicle(
        RpClump* clump); // 0x6FB8C0
    static float GetDistanceSquaredFromCamera(
        RwFrame* frame); // 0x6F9E50
    // flags is the atomic id/flags field; axis selection and
    // sign quirks TERAMATI at 0x6FA2A8 (see .cpp).
    static float GetDotProductWithCameraVector(
        RwMatrixTag* matrix, RwMatrixTag* vehicleMatrix,
        uint32 flags); // 0x6FA2A8
    // No symbol (inlined in the original at every vehicle
    // hi-detail callback); body TERAMATI from those sites:
    // clear flag 0x2000 when the multi-pass distance exceeds
    // dist, set it otherwise.
    static void RenderVehicleCB_ControlRenderMultiPassLOD(
        RpAtomic* atomic, float dist) {
        uint16 flags = GetAtomicId(atomic);
        if (ms_vehicleLod0RenderMultiPassDist > dist)
            flags = static_cast<uint16>(flags & ~0x2000u);
        else
            flags = static_cast<uint16>(flags | 0x2000u);
        SetAtomicId(atomic, flags);
    }
};

VALIDATE_SIZE(CVisibilityPlugins, 0x1);
VALIDATE_SIZE(CVisibilityPlugins::AlphaObjectInfo, 0x18);
VALIDATE_OFFSET(CVisibilityPlugins::AlphaObjectInfo, pObj, 0x0);
VALIDATE_OFFSET(CVisibilityPlugins::AlphaObjectInfo, RenderFn, 0x8);
VALIDATE_OFFSET(CVisibilityPlugins::AlphaObjectInfo, dist, 0x10);
VALIDATE_SIZE(CLink<CVisibilityPlugins::AlphaObjectInfo>, 0x28);
VALIDATE_OFFSET(CLink<CVisibilityPlugins::AlphaObjectInfo>, m_pPrev,
                0x18);
VALIDATE_OFFSET(CLink<CVisibilityPlugins::AlphaObjectInfo>, m_pNext,
                0x20);
VALIDATE_SIZE(CLinkList<CVisibilityPlugins::AlphaObjectInfo>, 0xA8);
VALIDATE_OFFSET(CLinkList<CVisibilityPlugins::AlphaObjectInfo>,
                m_lastLink, 0x28);
VALIDATE_OFFSET(CLinkList<CVisibilityPlugins::AlphaObjectInfo>,
                m_firstFreeLink, 0x50);
VALIDATE_OFFSET(CLinkList<CVisibilityPlugins::AlphaObjectInfo>,
                m_lastFreeLink, 0x78);
VALIDATE_OFFSET(CLinkList<CVisibilityPlugins::AlphaObjectInfo>,
                m_pStore, 0xA0);

// Free functions of VisibilityPlugins.cpp (global symbols).
// SetAlphaCB: material colour alpha byte at +0x0B =
// (uint8)(uintptr_t)data; returns material (TERAMATI 0x6F9E98).
RpMaterial* SetAlphaCB(RpMaterial* material, void* data);
// SetTextureCB: RpMaterialSetTexture(material, (RwTexture*)data);
// returns material (TERAMATI 0x6FB360).
RpMaterial* SetTextureCB(RpMaterial* material, void* data);
