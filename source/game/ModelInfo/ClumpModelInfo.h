#pragma once

#include "../../core/Types.h"
#include "../Animation/RpAnimBlend.h" // RpClump, RpAtomic, RwFrame,
                                       // RpHAnimHierarchy, RwMatrixTag
#include "../Collision/ColPrimitives.h" // CBoundingBox

// CClumpModelInfo — original in ModelInfo/ClumpModelInfo.cpp (DWARF
// decl ClumpModelInfo.h:50, size 0x50). Layout/vtable from DWARF +
// binary of the locked target; bodies in ClumpModelInfo.cpp from the
// arm64 disassembly at 0x45B71C..0x45BF6C (25 ledger symbols incl.
// the free/static functions of that file). Status: reversed, NOT
// yet verified on device (see ledger).
//
// Vtable _ZTV15CClumpModelInfo @ 0x82F098 (size 0xA0, address point
// +0x10), TERAMATI relocations: slot0 = CBaseModelInfo::~D2 (the
// trivial CClumpModelInfo D1 aliases it), slot1 = ~D0 0x45BF48,
// 2 AsAtomicModelInfoPtr, 3 AsDamageAtomicModelInfoPtr,
// 4 AsLodAtomicModelInfoPtr, 5 GetModelType 0x45BF4C,
// 6 GetTimeInfo, 7 Init 0x45B720, 8 Shutdown 0x45B748,
// 9 DeleteRwObject 0x45B74C, 10 GetRwModelType 0x45BF54,
// 11 CreateInstance() 0x45BAF0, 12 CreateInstance(RwMatrixTag*)
// 0x45BA94, 13 SetAnimFile 0x45BBE8, 14 ConvertAnimFileIndex
// 0x45BC40, 15 GetAnimFileIndex 0x45BF5C, 16 GetBoundingBox
// 0x45BF64, 17 SetClump 0x45B7F8. Slots 16-17 are new in this
// class; 0-15 come from CBaseModelInfo (DWARF vtable_elem_location).
//
// m_flags (CBaseModelInfo, 0x2C) bits used here, TERAMATI as byte
// 0x2D tests in the disassembly: bit8 = animated (CreateInstance),
// bit9 = complex hierarchy (SetClump/CreateInstance), bit11 =
// collision streamed with model (DeleteRwObject). Bit10 = door is
// INFERENSI from the DWARF accessor order (ClumpModelInfo.h:76-83).

#include "BaseModelInfo.h"

// RwObjectNameIdAssocation (ClumpModelInfo.h:24, size 0x10, DWARF
// member names TERAMATI; spelling as in the original). SetFrameIds
// walks an array of these terminated by pName == nullptr; entries
// with flags bit0 set are skipped (TERAMATI 0x45BEF4).
struct RwObjectNameIdAssocation {
    char* pName;   // 0x00
    int32 hierId;  // 0x08
    uint32 flags;  // 0x0C
};
VALIDATE_SIZE(RwObjectNameIdAssocation, 0x10);
VALIDATE_OFFSET(RwObjectNameIdAssocation, pName, 0x0);
VALIDATE_OFFSET(RwObjectNameIdAssocation, hierId, 0x8);
VALIDATE_OFFSET(RwObjectNameIdAssocation, flags, 0xC);

// External dependencies, not yet reversed in this repo; declared
// only so this class links (addresses TERAMATI via PLT/GOT):
//   Get2DEffectAtomic      _Z17Get2DEffectAtomicP7RpClump @ 0x6F50CC
//   GetFirstAtomic         _Z14GetFirstAtomicP7RpClump @ 0x6F5070
//   GetFrameNodeName       _Z16GetFrameNodeNameP7RwFrame @ 0x574218
//   GetAnimHierarchyFromClump _Z25GetAnimHierarchyFromClumpP7RpClump
//     @ 0x6F55D4
//   GetAnimHierarchyFromFrame _Z25GetAnimHierarchyFromFrameP7RwFrame
//     @ 0x6F5524
//   RpClumpClone   _Z12RpClumpCloneP7RpClump @ 0x2BA92C
//   RpClumpDestroy _Z14RpClumpDestroyP7RpClump @ 0x2BAAB0
//   RpClumpForAllAtomics _Z20RpClumpForAllAtomics... @ 0x2BA020
//   RwFrameForAllChildren _Z21RwFrameForAllChildren... @ 0x26FFCC
//   RpSkinGeometryGetSkin (C symbol) @ 0x25DEA0
//   RpSkinGetVertexBoneWeights (C symbol) @ 0x25E254
//   RpSkinAtomicSetHAnimHierarchy (C symbol) @ 0x25DE78
//   RtAnimInterpolatorSetCurrentAnim @ 0x288460
//   g2dEffectPluginOffset (int32 global, GOT 0x84BE90): byte offset
//     of the 2d-effect plugin data inside RpGeometry; the int32 at
//     that data is the 2d-effect count (TERAMATI usage).
// CAnimManager (AnimManager.h, already reversed) provides
// GetAnimation/AddAnimBlockRef/RemoveAnimBlockRef/BlendAnimation/
// ms_aAnimBlocks; RpAnimBlend.h provides RpAnimBlendClumpInit and
// RpAnimBlendCreateAnimationForHierarchy.
struct RpSkin;
struct RtAnimInterpolator;
struct RtAnimAnimation;

RpAtomic* Get2DEffectAtomic(RpClump* clump);
RpAtomic* GetFirstAtomic(RpClump* clump);
const char* GetFrameNodeName(RwFrame* frame);
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump* clump);
RpHAnimHierarchy* GetAnimHierarchyFromFrame(RwFrame* frame);
RpClump* RpClumpClone(RpClump* clump);
void RpClumpDestroy(RpClump* clump);
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data);
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*callback)(RwFrame*, void*),
                               void* data);
extern "C" {
RpSkin* RpSkinGeometryGetSkin(void* geometry);
float* RpSkinGetVertexBoneWeights(RpSkin* skin);
void RpSkinAtomicSetHAnimHierarchy(RpAtomic* atomic,
                                   RpHAnimHierarchy* hierarchy);
}
void RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator* interp,
                                      RtAnimAnimation* anim);
extern int32 g2dEffectPluginOffset;

class CVisibilityPlugins {
public:
    // _ZN18CVisibilityPlugins17SetClumpModelInfoEP7RpClumpP15CClumpModelInfo
    // @ 0x6FB92C
    static void SetClumpModelInfo(RpClump* clump,
                                  class CClumpModelInfo* modelInfo);
    // _ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E
    // @ 0x6FB5A4
    static void SetAtomicRenderCallback(
        RpAtomic* atomic, RpAtomic* (*callback)(RpAtomic*));
    // _ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame @ 0x6FB770
    static unsigned long long GetFrameHierarchyId(RwFrame* frame);
    // _ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey @ 0x6FB75C
    static void SetFrameHierarchyId(RwFrame* frame,
                                    unsigned long long id);
    // _ZN18CVisibilityPlugins11RenderPedCBEP8RpAtomic @ 0x6FB3CC
    static RpAtomic* RenderPedCB(RpAtomic* atomic);
    // _ZN18CVisibilityPlugins14RenderWeaponCBEP8RpAtomic @ 0x6FB4F4
    static RpAtomic* RenderWeaponCB(RpAtomic* atomic);
};

class CCustomBuildingRenderer {
public:
    static bool IsCBPCPipelineAttached(RpAtomic* atomic); // 0x38B5A8
    static void AtomicSetup(RpAtomic* atomic);            // 0x38B550
};

class CCarFXRenderer {
public:
    static bool IsCCPCPipelineAttached(RpAtomic* atomic);      // 0x38B238
    static void CustomCarPipeAtomicSetup(RpAtomic* atomic);    // 0x38B1DC
};

// Free function of ClumpModelInfo.cpp. Body is a bare ret: the
// hierarchy argument is ignored (TERAMATI 0x45B71C).
void CheckBones(RpHAnimHierarchy* hierarchy); // 0x45B71C

class CClumpModelInfo : public CBaseModelInfo {
public:
    // u_native in the original (arch64define.h:25 =
    // unsigned long long). Holds, in turn: -1 after Init, a heap
    // char* (anim file name) after SetAnimFile, then the anim
    // block index after ConvertAnimFileIndex (TERAMATI).
    unsigned long long m_animFileIndex; // 0x48

    // No ctor symbol in the binary: inlined everywhere as base
    // ctor + vtable store, m_animFileIndex left uninitialised
    // (TERAMATI _GLOBAL__sub_I_ModelInfo.cpp 0x234348).
    CClumpModelInfo() = default;
    ~CClumpModelInfo() override = default; // D0 0x45BF48 (weak)

    void Init() override;     // 0x45B720
    void Shutdown() override; // 0x45B748 (tail-calls base)
    // Returns *m_pColModel as its CBoundingBox base; no null check
    // (TERAMATI 0x45BF64).
    virtual CBoundingBox& GetBoundingBox(); // 0x45BF64, slot 16
    uint8 GetModelType() override;       // 0x45BF4C, returns 5
    int32 GetRwModelType() override;     // 0x45BF54, returns 2
    RwObject* CreateInstance() override; // 0x45BAF0
    RwObject* CreateInstance(RwMatrixTag* matrix) override; // 0x45BA94
    void DeleteRwObject() override;      // 0x45B74C
    virtual void SetClump(RpClump* clump);   // 0x45B7F8, slot 17
    // No symbol (inlined in the original); body INFERENSI.
    RpClump* GetClump() {
        return reinterpret_cast<RpClump*>(m_pRwObject);
    }
    void SetAnimFile(const char* name) override;    // 0x45BBE8
    void ConvertAnimFileIndex() override;           // 0x45BC40
    unsigned long long GetAnimFileIndex() override; // 0x45BF5C

    // No symbols (inlined in the original). Bit positions: see the
    // m_flags note at the top; setter semantics INFERENSI.
    uint32 GetIsAnimated() const { return (m_flags >> 8) & 1; }
    void SetIsAnimated(uint32 value) { SetFlag(8, value); }
    uint32 GetHasComplexHierarchy() const { return (m_flags >> 9) & 1; }
    void SetHasComplexHierarchy(uint32 value) { SetFlag(9, value); }
    uint32 GetIsDoor() const { return (m_flags >> 10) & 1; }
    void SetIsDoor(uint32 value) { SetFlag(10, value); }
    uint32 GetWasCollisionStreamedWithModel() {
        return (m_flags >> 11) & 1;
    }
    void SetCollisionWasStreamedWithModel(uint32 value) {
        SetFlag(11, value);
    }

    // Static frame searches. Only children of the clump root frame
    // are visited, never the root itself (TERAMATI: the callbacks
    // run through RwFrameForAllChildren on clump->frame).
    static RwFrame* GetFrameFromId(RpClump* clump, int32 id); // 0x45BE40
    static RwFrame* GetFrameFromName(RpClump* clump,
                                     const char* name);     // 0x45BE78
    static void FillFrameArray(RpClump* clump,
                               RwFrame** frames);           // 0x45BEAC
    // data is the render callback pointer, passed through as-is
    // (TERAMATI 0x45BC88).
    static RpAtomic* SetAtomicRendererCB(RpAtomic* atomic,
                                         void* data);       // 0x45BC88

protected:
    void SetFrameIds(RwObjectNameIdAssocation* data);       // 0x45BEC8
    static RwFrame* FindFrameFromNameCB(RwFrame* frame,
                                        void* data);        // 0x45BCAC
    static RwFrame* FindFrameFromNameWithoutIdCB(RwFrame* frame,
                                                 void* data); // 0x45BD18
    static RwFrame* FindFrameFromIdCB(RwFrame* frame,
                                      void* data);          // 0x45BD90
    static RwFrame* FillFrameArrayCB(RwFrame* frame,
                                     void* data);           // 0x45BDF4

private:
    void SetFlag(int bit, uint32 value) {
        m_flags = static_cast<uint16>(
            value ? (m_flags | (1u << bit))
                  : (m_flags & ~(1u << bit)));
    }
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CClumpModelInfo, 0x50);
VALIDATE_OFFSET(CClumpModelInfo, m_animFileIndex, 0x48);
#pragma GCC diagnostic pop
