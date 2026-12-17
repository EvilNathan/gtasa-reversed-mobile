#include "RpAnimBlend.h"

#include <cstring> // memset
#include <strings.h> // strcasecmp

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey @ 0x4D7280

// Reimplemented from the arm64 disassembly of the locked target:
// Animation/RpAnimBlend.cpp 0x46A154..0x46A4A4 and
// Animation/RpAnimBlendClump.cpp 0x46A4A4..0x46B02C.
// External calls/globals, all via PLT/GOT in the original
// (resolved through .rela.plt):
//   GetFrameNodeName(RwFrame*) @ 0x574218,
//   SetFrameNodeName(RwFrame*, const char*) @ 0x5741DC,
//   TestMatrix(RwMatrixTag*) @ 0x43D9F8,
//   RpClumpRegisterPlugin(int, uint32, create, destroy, copy)
//     @ 0x2BC0F0,
//   RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo*)
//     @ 0x287E1C, RtAnimAnimationCreate(int, int, int, float)
//     @ 0x287F04,
//   RpHAnimKeyFrameBlend @ 0x25694C, ::Add @ 0x256FB8,
//   ::MulRecip @ 0x256EFC, ::StreamRead @ 0x256D84,
//   ::StreamWrite @ 0x256E58, ::StreamGetSize @ 0x256EEC
//     (only their addresses are registered in PluginAttach),
//   GetFirstAtomic(RpClump*) @ 0x6F5070,
//   RpSkinGeometryGetSkin(void*) @ 0x25DEA0 (C symbol),
//   RpSkinGetNumBones(RpSkin*) @ 0x25E24C (C symbol),
//   GetAnimHierarchyFromSkinClump(RpClump*) @ 0x6F54CC,
//   SkinGetBonePositionsToTable(RpClump*, RwV3d*) @ 0x6F58AC,
//   ConvertPedNode2BoneTag(int) @ 0x469AD0,
//   ConvertBoneTag2BoneName(int) @ 0x46992C,
//   RpHAnimIDGetIndex(RpHAnimHierarchy*, int) @ 0x255BE8,
//   CVisibilityPlugins::GetFrameHierarchyId(RwFrame*) @ 0x6FB770,
//   RwFrameForAllChildren(RwFrame*, callback, void*) @ 0x26FFCC,
//   CKeyGen::GetUppercaseKey(const char*) @ 0x4D7280 (reused),
//   strcasecmp, memset @ LIBC
//   ClumpOffset (int32 global) @ 0xBA962C,
//   pFrameDataFound (static AnimBlendFrameData*) @ 0xBA9630
// None of those RenderWare classes are reversed in this repo yet;
// asm labels keep the mangled names matching the binary without
// pre-empting their future headers.
extern "C" {
const char* GetFrameNodeName(RwFrame* frame)
    asm("_Z16GetFrameNodeNameP7RwFrame");
void SetFrameNodeName(RwFrame* frame, const char* name)
    asm("_Z16SetFrameNodeNameP7RwFramePKc");
void TestMatrix(RwMatrixTag* matrix) asm("_Z10TestMatrixP11RwMatrixTag");
int32 RpClumpRegisterPlugin(int32 size, uint32 pluginId,
                            void* (*create)(void*, int32, int32),
                            void* (*destroy)(void*, int32, int32),
                            void* (*copy)(void*, const void*, int32,
                                          int32))
    asm("_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
void RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* info)
    asm("_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo");
RtAnimAnimation* RtAnimAnimationCreate(int32 typeId, int32 numFrames,
                                       int32 flags, float duration)
    asm("_Z21RtAnimAnimationCreateiiif");
void RpHAnimKeyFrameBlend(void*, void*, void*, float)
    asm("_Z20RpHAnimKeyFrameBlendPvS_S_f");
void RpHAnimKeyFrameAdd(void*, void*, void*)
    asm("_Z18RpHAnimKeyFrameAddPvS_S_");
void RpHAnimKeyFrameMulRecip(void*, void*)
    asm("_Z23RpHAnimKeyFrameMulRecipPvS_");
void* RpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*)
    asm("_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation");
void* RpHAnimKeyFrameStreamWrite(const RtAnimAnimation*, RwStream*)
    asm("_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream");
int32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation*)
    asm("_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation");
RpAtomic* GetFirstAtomic(RpClump* clump)
    asm("_Z14GetFirstAtomicP7RpClump");
RpSkin* RpSkinGeometryGetSkin(void* geometry)
    asm("RpSkinGeometryGetSkin");
int32 RpSkinGetNumBones(RpSkin* skin) asm("RpSkinGetNumBones");
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void SkinGetBonePositionsToTable(RpClump* clump, RwV3d* table)
    asm("_Z27SkinGetBonePositionsToTableP7RpClumpP5RwV3d");
int32 ConvertPedNode2BoneTag(int32 node)
    asm("_Z22ConvertPedNode2BoneTagi");
const char* ConvertBoneTag2BoneName(int32 boneTag)
    asm("_Z23ConvertBoneTag2BoneNamei");
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 CVisibilityPlugins_GetFrameHierarchyId(RwFrame* frame)
    asm("_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame");
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*callback)(RwFrame*, void*),
                               void* data)
    asm("_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_");
extern int32 ClumpOffset asm("ClumpOffset");
}

namespace {
// Static in the original @ 0xBA9630; the find callbacks write
// every match here (no early stop: the last match wins).
AnimBlendFrameData* pFrameDataFound = nullptr;

CAnimBlendClumpData* ClumpData(RpClump* clump) {
    return *reinterpret_cast<CAnimBlendClumpData**>(
        reinterpret_cast<char*>(clump) + ClumpOffset);
}

// Association list node <-> object (m_list @ 0x08).
CAnimBlendAssociation* AssocFromLink(ListLink* link) {
    return reinterpret_cast<CAnimBlendAssociation*>(
        reinterpret_cast<char*>(link) - 8);
}
ListLink* HeadLink(RpClump* clump) {
    return ClumpData(clump)->GetList()->pNext;
}

// IsClumpSkinned, header-inline in the original (DWARF decl only).
bool IsClumpSkinned(RpClump* clump) {
    RpAtomic* atomic = GetFirstAtomic(clump);
    return atomic && RpSkinGeometryGetSkin(atomic->geometry);
}
} // namespace

// --- RpAnimBlend.cpp -------------------------------------------------

// 0x46A154. Tail call.
const char* RpAnimBlendFrameGetName(RwFrame* frame) {
    return GetFrameNodeName(frame);
}

// 0x46A158.
RwFrame* RpAnimBlendFrameSetName(RwFrame* frame, char* name) {
    SetFrameNodeName(frame, name);
    return frame;
}

// 0x46A17C. Any previous data pointer is overwritten (leaked).
void RpAnimBlendAllocateData(RpClump* clump) {
    *reinterpret_cast<CAnimBlendClumpData**>(
        reinterpret_cast<char*>(clump) + ClumpOffset) =
        new CAnimBlendClumpData;
}

// 0x46A1B8. Quaternion (x,y,z,w) + translation -> RwMatrix.
// Quirk: a component outside [-1.01, 1.01] (double compare, so
// NaN passes) zeroes the whole quaternion in place, giving the
// identity rotation. Matrix pads at 0x1C/0x2C/0x3C are untouched.
void RtAnimBlendKeyFrameApply(void* matrixPtr, void* keyFramePtr) {
    auto* matrix = static_cast<RwMatrixTag*>(matrixPtr);
    auto* keyFrame = static_cast<RpHAnimBlendInterpFrame*>(keyFramePtr);
    float x = keyFrame->q.x, y = keyFrame->q.y;
    float z = keyFrame->q.z, w = keyFrame->q.w;
    // !(in-range) form: the original's fcmp + b.lt takes the
    // zeroing branch on unordered (NaN) components too
    // (TERAMATI @0x46A1C8; device A/B round 1 NaN component).
    if (!(static_cast<double>(x) >= -1.01 &&
          static_cast<double>(x) <= 1.01 &&
          static_cast<double>(y) >= -1.01 &&
          static_cast<double>(y) <= 1.01 &&
          static_cast<double>(z) >= -1.01 &&
          static_cast<double>(z) <= 1.01 &&
          static_cast<double>(w) >= -1.01 &&
          static_cast<double>(w) <= 1.01)) {
        x = y = z = w = 0.0f;
        keyFrame->q = RtQuat{};
    }
    matrix->right.x = 1.0f - 2.0f * (y * y + z * z);
    matrix->right.y = 2.0f * (x * y + z * w);
    matrix->right.z = 2.0f * (x * z - y * w);
    matrix->flags = 3;
    matrix->up.x = 2.0f * (x * y - z * w);
    matrix->up.y = 1.0f - 2.0f * (x * x + z * z);
    matrix->up.z = 2.0f * (y * z + x * w);
    matrix->at.x = 2.0f * (x * z + y * w);
    matrix->at.y = 2.0f * (y * z - x * w);
    matrix->at.z = 1.0f - 2.0f * (x * x + y * y);
    matrix->pos = keyFrame->t;
    TestMatrix(matrix);
}

// 0x46A2F4. Quirk: inputs and time are ignored; the output is
// always the identity keyframe (q = 0,0,0,1, t = 0).
void RpAnimBlendKeyFrameInterpolate(void* out, void*, void*, float,
                                    void*) {
    *static_cast<RpHAnimBlendInterpFrame*>(out) =
        RpHAnimBlendInterpFrame{RtQuat{0.0f, 0.0f, 0.0f, 1.0f}, RwV3d{}};
}

static void* AnimBlendClumpCreate(void* object, int32 offset, int32);
static void* AnimBlendClumpDestroy(void* object, int32 offset, int32);
static void* AnimBlendClumpCopy(void* dst, const void* src, int32 offset,
                                int32);

// 0x46A30C.
RwBool RpAnimBlendPluginAttach() {
    ClumpOffset = RpClumpRegisterPlugin(8, 0x0253F2FB,
                                        AnimBlendClumpCreate,
                                        AnimBlendClumpDestroy,
                                        AnimBlendClumpCopy);
    if (ClumpOffset < 0)
        return 0;
    RtAnimInterpolatorInfo info; // pads untouched, as in the original
    info.typeID = 0x0253F2FB;
    info.interpKeyFrameSize = 0x1C;
    info.animKeyFrameSize = 0x30;
    info.keyFrameApplyCB = RtAnimBlendKeyFrameApply;
    info.keyFrameBlendCB = RpHAnimKeyFrameBlend;
    info.keyFrameInterpolateCB = RpAnimBlendKeyFrameInterpolate;
    info.keyFrameAddCB = RpHAnimKeyFrameAdd;
    info.keyFrameMulRecipCB = RpHAnimKeyFrameMulRecip;
    info.keyFrameStreamReadCB = RpHAnimKeyFrameStreamRead;
    info.keyFrameStreamWriteCB = RpHAnimKeyFrameStreamWrite;
    info.keyFrameStreamGetSizeCB = RpHAnimKeyFrameStreamGetSize;
    info.customDataSize = 0;
    RtAnimRegisterInterpolationScheme(&info);
    return 1;
}

// 0x46A3F4.
static void* AnimBlendClumpCreate(void* object, int32 offset, int32) {
    *reinterpret_cast<void**>(reinterpret_cast<char*>(object) + offset) =
        nullptr;
    return object;
}

// 0x46A3FC. Quirk: offset/size are ignored; the global
// ClumpOffset is used instead.
static void* AnimBlendClumpDestroy(void* object, int32, int32) {
    auto* clump = static_cast<RpClump*>(object);
    CAnimBlendClumpData* data = ClumpData(clump);
    if (data) {
        RpAnimBlendClumpRemoveAllAssociations(clump);
        delete data;
        *reinterpret_cast<CAnimBlendClumpData**>(
            reinterpret_cast<char*>(clump) + ClumpOffset) = nullptr;
    }
    return object;
}

// 0x46A458. Quirk: always fails.
static void* AnimBlendClumpCopy(void*, const void*, int32, int32) {
    return nullptr;
}

// 0x46A460.
RpHAnimAnimation* RpAnimBlendCreateAnimationForHierarchy(
    RpHAnimHierarchy* hierarchy) {
    if (!hierarchy)
        return nullptr;
    RtAnimAnimation* animation =
        RtAnimAnimationCreate(0x0253F2FB, 0, 0, 0.0f);
    if (animation)
        animation->numFrames = hierarchy->numNodes * 2;
    return animation;
}

// --- RpAnimBlendClump.cpp --------------------------------------------

static void FrameFindByNameCBskin(AnimBlendFrameData* frameData,
                                  void* data);
static void FrameFindByNameCBnonskin(AnimBlendFrameData* frameData,
                                     void* data);
static void FrameFindByHashKeyCBskin(AnimBlendFrameData* frameData,
                                     void* data);
static void FrameFindByHashKeyCBnonskin(AnimBlendFrameData* frameData,
                                        void* data);
static void FrameFindByBoneCB(AnimBlendFrameData* frameData, void* data);
static void FillFrameArrayCBnonskin(AnimBlendFrameData* frameData,
                                    void* data);
static void FrameInitCBskin(AnimBlendFrameData* frameData, void* data);
static void FrameInitCBnonskin(AnimBlendFrameData* frameData, void* data);
static RwFrame* FrameForAllChildrenCountCBnonskin(RwFrame* frame,
                                                  void* data);
static RwFrame* FrameForAllChildrenFillFrameArrayCBnonskin(RwFrame* frame,
                                                           void* data);

// 0x46A4A4.
AnimBlendFrameData* RpAnimBlendClumpFindFrame(RpClump* clump,
                                              const char* name) {
    CAnimBlendClumpData* data = ClumpData(clump);
    pFrameDataFound = nullptr;
    data->ForAllFrames(IsClumpSkinned(clump) ? FrameFindByNameCBskin
                                             : FrameFindByNameCBnonskin,
                       const_cast<char*>(name));
    return pFrameDataFound;
}

// 0x46A518.
static void FrameFindByNameCBskin(AnimBlendFrameData* frameData,
                                  void* data) {
    const char* name = ConvertBoneTag2BoneName(frameData->boneTag);
    if (name && strcasecmp(static_cast<const char*>(data), name) == 0)
        pFrameDataFound = frameData;
}

// 0x46A560.
static void FrameFindByNameCBnonskin(AnimBlendFrameData* frameData,
                                     void* data) {
    if (strcasecmp(static_cast<const char*>(data),
                   GetFrameNodeName(frameData->pFrame)) == 0)
        pFrameDataFound = frameData;
}

// 0x46A5A0.
AnimBlendFrameData* RpAnimBlendClumpFindFrameFromHashKey(RpClump* clump,
                                                         uint32 hashKey) {
    CAnimBlendClumpData* data = ClumpData(clump);
    pFrameDataFound = nullptr;
    data->ForAllFrames(
        IsClumpSkinned(clump) ? FrameFindByHashKeyCBskin
                              : FrameFindByHashKeyCBnonskin,
        reinterpret_cast<void*>(static_cast<uintptr_t>(hashKey)));
    return pFrameDataFound;
}

// 0x46A618.
static void FrameFindByHashKeyCBskin(AnimBlendFrameData* frameData,
                                     void* data) {
    const char* name = ConvertBoneTag2BoneName(frameData->boneTag);
    if (name && CKeyGen::GetUppercaseKey(name) ==
                    static_cast<uint32>(
                        reinterpret_cast<uintptr_t>(data)))
        pFrameDataFound = frameData;
}

// 0x46A658. A null frame name crashes in GetUppercaseKey (quirk).
static void FrameFindByHashKeyCBnonskin(AnimBlendFrameData* frameData,
                                        void* data) {
    if (CKeyGen::GetUppercaseKey(GetFrameNodeName(frameData->pFrame)) ==
        static_cast<uint32>(reinterpret_cast<uintptr_t>(data)))
        pFrameDataFound = frameData;
}

// 0x46A694.
AnimBlendFrameData* RpAnimBlendClumpFindBone(RpClump* clump,
                                             uint32 boneTag) {
    pFrameDataFound = nullptr;
    ClumpData(clump)->ForAllFrames(
        FrameFindByBoneCB,
        reinterpret_cast<void*>(static_cast<uintptr_t>(boneTag)));
    return pFrameDataFound;
}

// 0x46A6D8.
static void FrameFindByBoneCB(AnimBlendFrameData* frameData, void* data) {
    if (static_cast<uint32>(frameData->boneTag) ==
        static_cast<uint32>(reinterpret_cast<uintptr_t>(data)))
        pFrameDataFound = frameData;
}

// 0x46A6F0. Skinned: fills entries 1..18 (ped nodes) by bone-tag
// lookup, entry 0 untouched, a missing bone (index -1) is not
// checked (quirks). Non-skinned: indexed by frame hierarchy id.
void RpAnimBlendClumpFillFrameArray(RpClump* clump,
                                    AnimBlendFrameData** frameArray) {
    CAnimBlendClumpData* data = ClumpData(clump);
    if (IsClumpSkinned(clump)) {
        RpHAnimHierarchy* hierarchy =
            GetAnimHierarchyFromSkinClump(clump);
        AnimBlendFrameData* frames = ClumpData(clump)->GetFrameDataArray();
        for (int32 i = 1; i < 19; ++i) {
            const int32 index = RpHAnimIDGetIndex(
                hierarchy, ConvertPedNode2BoneTag(i));
            frameArray[i] = &frames[index];
        }
    } else {
        data->ForAllFrames(FillFrameArrayCBnonskin, frameArray);
    }
}

// 0x46A7A4.
static void FillFrameArrayCBnonskin(AnimBlendFrameData* frameData,
                                    void* data) {
    auto** frameArray = static_cast<AnimBlendFrameData**>(data);
    frameArray[CVisibilityPlugins_GetFrameHierarchyId(frameData->pFrame)] =
        frameData;
}

// 0x46A7D4. Skinned and non-skinned paths were separate inlined
// helpers in the original (DWARF: RpAnimBlendClumpInitSkinned /
// ...NonSkinned). Both end with ForAllFrames(init callback) and
// frame[0].Flags |= 8 (crashes when there are no frames: quirk).
void RpAnimBlendClumpInit(RpClump* clump) {
    RpAtomic* atomic = GetFirstAtomic(clump);
    RpSkin* skin = atomic ? RpSkinGeometryGetSkin(atomic->geometry)
                          : nullptr;
    if (skin) {
        RpAnimBlendAllocateData(clump);
        CAnimBlendClumpData* data = ClumpData(clump);
        // Quirk: fetched again and dereferenced unchecked.
        atomic = GetFirstAtomic(clump);
        skin = RpSkinGeometryGetSkin(atomic->geometry);
        const int32 numBones = RpSkinGetNumBones(skin);
        data->SetNumberOfBones(numBones);
        RpHAnimHierarchy* hierarchy =
            GetAnimHierarchyFromSkinClump(clump);
        RwV3d bonePositions[64];
        std::memset(static_cast<void*>(bonePositions), 0, 0x300);
        SkinGetBonePositionsToTable(clump, bonePositions);
        AnimBlendFrameData* frames = data->GetFrameDataArray();
        for (int32 i = 0; i < numBones; ++i) {
            frames[i].boneTag = hierarchy->pNodeInfo[i].nodeID;
            frames[i].pStdKeyFrame =
                reinterpret_cast<RpHAnimBlendInterpFrame*>(
                    reinterpret_cast<char*>(hierarchy->currentAnim) +
                    sizeof(RtAnimInterpolator) +
                    i * hierarchy->currentAnim
                            ->currentInterpKeyFrameSize);
            frames[i].posn = bonePositions[i];
        }
        data->ForAllFrames(FrameInitCBskin, nullptr);
    } else {
        int32 numFrames = 0;
        RpAnimBlendAllocateData(clump);
        CAnimBlendClumpData* data = ClumpData(clump);
        RwFrame* frame = clump->frame;
        RwFrameForAllChildren(frame,
                              FrameForAllChildrenCountCBnonskin,
                              &numFrames);
        data->SetNumberOfBones(numFrames);
        AnimBlendFrameData* frameData = data->GetFrameDataArray();
        RwFrameForAllChildren(
            frame, FrameForAllChildrenFillFrameArrayCBnonskin,
            &frameData);
        data->ForAllFrames(FrameInitCBnonskin, nullptr);
    }
    ClumpData(clump)->GetFrameDataArray()[0].Flags |= 8;
}

// 0x46A974.
bool RpAnimBlendClumpIsInitialized(RpClump* clump) {
    CAnimBlendClumpData* data = ClumpData(clump);
    return data && data->GetNumberOfBones() != 0;
}

// 0x46A9A0. Prepends to the association list, then Start()s it.
CAnimBlendAssociation* RpAnimBlendClumpAddAssociation(
    RpClump* clump, CAnimBlendAssociation* association, uint32 flags,
    float startTime, float blendAmount) {
    ListLink* sentinel = ClumpData(clump)->GetList();
    ListLink* link = &association->m_list;
    if (sentinel->pNext)
        sentinel->pNext->pPrev = link;
    association->m_list.pNext = sentinel->pNext;
    association->m_list.pPrev = sentinel;
    sentinel->pNext = link;
    association->Start(startTime);
    association->m_fBlendAmount = blendAmount;
    association->m_bitsFlag =
        static_cast<uint16>(association->m_bitsFlag | flags);
    return association;
}

// 0x46AA14. flags == 0 matches everything.
void RpAnimBlendClumpSetBlendDeltas(RpClump* clump, uint32 flags,
                                    float blendDelta) {
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (!flags || (association->m_bitsFlag & flags))
            association->m_fBlendDelta = blendDelta;
    }
}

// 0x46AA50. The association destructor unlinks each node, which
// is what clears the head.
void RpAnimBlendClumpRemoveAllAssociations(RpClump* clump) {
    for (ListLink* link = HeadLink(clump); link;) {
        ListLink* next = link->pNext;
        delete AssocFromLink(link);
        link = next;
    }
}

// 0x46AA98. flags == 0 matches everything.
void RpAnimBlendClumpRemoveAssociations(RpClump* clump, uint32 flags) {
    for (ListLink* link = HeadLink(clump); link;) {
        ListLink* next = link->pNext;
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (!flags || (association->m_bitsFlag & flags))
            delete association;
        link = next;
    }
}

// 0x46AAF4.
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(RpClump* clump,
                                                      const char* name) {
    const uint32 hashKey = CKeyGen::GetUppercaseKey(name);
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (association->GetAnimHierarchy()->GetHashKey() == hashKey)
            return association;
    }
    return nullptr;
}

// 0x46AB48. Quirk: the int16 animId is sign-extended before the
// compare against the uint32 argument.
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(RpClump* clump,
                                                      uint32 animId) {
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (static_cast<uint32>(
                static_cast<int32>(association->m_animId)) == animId)
            return association;
    }
    return nullptr;
}

// 0x46AB7C. Quirk: the bool argument is ignored entirely.
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(
    RpClump* clump, bool, CAnimBlendHierarchy* hierarchy) {
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (association->GetAnimHierarchy() == hierarchy)
            return association;
    }
    return nullptr;
}

// 0x46ABB0. See header: runner-up goes to the out parameters.
// Ties keep the earlier association as main; blend <= 0 (or NaN)
// never qualifies.
CAnimBlendAssociation* RpAnimBlendClumpGetMainAssociation(
    RpClump* clump, CAnimBlendAssociation** secondAssociation,
    float* secondBlendAmount) {
    CAnimBlendAssociation* main = nullptr;
    CAnimBlendAssociation* second = nullptr;
    float mainBlend = 0.0f;
    float secondBlend = 0.0f;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (association->m_bitsFlag & 0x10)
            continue;
        const float blend = association->m_fBlendAmount;
        if (blend > mainBlend) {
            second = main;
            secondBlend = mainBlend;
            main = association;
            mainBlend = blend;
        } else if (blend > secondBlend) {
            second = association;
            secondBlend = blend;
        }
    }
    if (secondAssociation)
        *secondAssociation = second;
    if (secondBlendAmount)
        *secondBlendAmount = secondBlend;
    return main;
}

// 0x46AC80.
CAnimBlendAssociation* RpAnimBlendClumpGetMainPartialAssociation(
    RpClump* clump) {
    CAnimBlendAssociation* main = nullptr;
    float mainBlend = 0.0f;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (!(association->m_bitsFlag & 0x10))
            continue;
        if (association->m_fBlendAmount > mainBlend) {
            main = association;
            mainBlend = association->m_fBlendAmount;
        }
    }
    return main;
}

// 0x46ACE8.
CAnimBlendAssociation* RpAnimBlendClumpGetMainAssociation_N(RpClump* clump,
                                                           int32 n) {
    int32 count = 0;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (association->m_bitsFlag & 0x10)
            continue;
        if (count++ == n)
            return association;
    }
    return nullptr;
}

// 0x46AD28.
CAnimBlendAssociation* RpAnimBlendClumpGetMainPartialAssociation_N(
    RpClump* clump, int32 n) {
    int32 count = 0;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (!(association->m_bitsFlag & 0x10))
            continue;
        if (count++ == n)
            return association;
    }
    return nullptr;
}

// 0x46AD68. Quirk: flags == 0 matches nothing (unlike the
// remove/set-delta variants).
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(RpClump* clump,
                                                          uint32 flags) {
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        if (association->m_bitsFlag & flags)
            return association;
    }
    return nullptr;
}

// 0x46ADAC.
CAnimBlendAssociation* RpAnimBlendGetNextAssociation(
    CAnimBlendAssociation* association) {
    ListLink* link = association->m_list.pNext;
    return link ? AssocFromLink(link) : nullptr;
}

// 0x46ADC0.
CAnimBlendAssociation* RpAnimBlendGetNextAssociation(
    CAnimBlendAssociation* association, uint32 flags) {
    for (ListLink* link = association->m_list.pNext; link;
         link = link->pNext) {
        CAnimBlendAssociation* next = AssocFromLink(link);
        if (next->m_bitsFlag & flags)
            return next;
    }
    return nullptr;
}

// 0x46ADF4.
void RpAnimBlendClumpPauseAllAnimations(RpClump* clump) {
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        association->m_bitsFlag =
            static_cast<uint16>(association->m_bitsFlag & ~1u);
    }
}

// 0x46AE24.
void RpAnimBlendClumpUnPauseAllAnimations(RpClump* clump) {
    for (ListLink* link = HeadLink(clump); link; link = link->pNext) {
        CAnimBlendAssociation* association = AssocFromLink(link);
        association->m_bitsFlag =
            static_cast<uint16>(association->m_bitsFlag | 1u);
    }
}

// 0x46AE54.
int32 RpAnimBlendClumpGetNumAssociations(RpClump* clump) {
    int32 count = 0;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext)
        ++count;
    return count;
}

// 0x46AE78.
int32 RpAnimBlendClumpGetNumPartialAssociations(RpClump* clump) {
    int32 count = 0;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext)
        count += (AssocFromLink(link)->m_bitsFlag >> 4) & 1;
    return count;
}

// 0x46AEB4.
int32 RpAnimBlendClumpGetNumNonPartialAssociations(RpClump* clump) {
    int32 count = 0;
    for (ListLink* link = HeadLink(clump); link; link = link->pNext)
        count += 1 - ((AssocFromLink(link)->m_bitsFlag >> 4) & 1);
    return count;
}

// 0x46AEF4. Detaches the whole list and returns its head.
// Quirk: no empty check (returns -8 and writes through it).
CAnimBlendAssociation* RpAnimBlendClumpExtractAssociations(RpClump* clump) {
    ListLink* sentinel = ClumpData(clump)->GetList();
    ListLink* link = sentinel->pNext;
    sentinel->pNext = nullptr;
    CAnimBlendAssociation* association = AssocFromLink(link);
    association->m_list.pPrev = nullptr;
    return association;
}

// 0x46AF18. Deletes the current associations, then adopts the
// given list head. Quirk: association->m_list.pNext is left as-is.
void RpAnimBlendClumpGiveAssociations(RpClump* clump,
                                     CAnimBlendAssociation* association) {
    RpAnimBlendClumpRemoveAllAssociations(clump);
    ListLink* sentinel = ClumpData(clump)->GetList();
    sentinel->pNext = &association->m_list;
    association->m_list.pPrev = sentinel;
}

// 0x46AF78.
static void FrameInitCBskin(AnimBlendFrameData* frameData, void*) {
    frameData->Flags = 0;
}

// 0x46AF80.
static RwFrame* FrameForAllChildrenCountCBnonskin(RwFrame* frame,
                                                  void* data) {
    ++*static_cast<int32*>(data);
    RwFrameForAllChildren(frame, FrameForAllChildrenCountCBnonskin, data);
    return frame;
}

// 0x46AFC0.
static RwFrame* FrameForAllChildrenFillFrameArrayCBnonskin(RwFrame* frame,
                                                           void* data) {
    auto** frameData = static_cast<AnimBlendFrameData**>(data);
    (*frameData)->pFrame = frame;
    ++*frameData;
    RwFrameForAllChildren(frame,
                          FrameForAllChildrenFillFrameArrayCBnonskin, data);
    return frame;
}

// 0x46B008.
static void FrameInitCBnonskin(AnimBlendFrameData* frameData, void*) {
    frameData->Flags = 0;
    frameData->posn = frameData->pFrame->modelling.pos;
    frameData->boneTag = -1;
}
