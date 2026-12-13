#include "IKChain.h"

#include <cmath>

// Reimplemented from the arm64 disassembly of the locked
// target: IKChain_c 0x5D247C..0x5D2FAC (24 ledger symbols).
// External calls/globals, all via PLT/GOT in the original:
//   ListItem_c ctor/dtor (declared in IKChain.h)
//   BoneNode_c / BoneNodeManager_c methods + ms_boneInfos +
//     g_boneNodeMan (declared in IKChain.h; BoneNode batch)
//   CEntity::RegisterReference(CEntity**) @ 0x4F3B58
//   CPed::GetBonePosition(RwV3d&, uint32, bool) @ 0x59AEE4
//   GetAnimHierarchyFromSkinClump(RpClump*) @ 0x6F54CC
//   RpHAnimIDGetIndex(RpHAnimHierarchy*, int32)
//   RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*)
//   TestMatrix(RwMatrixTag*) @ 0x43D9F8
//   RwV3dTransformVector/Point, RwV3dLength, RwV3dNormalize,
//     RtQuatConvertFromMatrix, RtQuatTransformVectors,
//     RtQuatRotate (RenderWare)
//   ClumpOffset (int32 global) @ 0xBA962C: byte offset of the
//     CAnimBlendClumpData* inside an RpClump
// CPed/CEntity fields are reached by DWARF offset (m_pRwObject
// @ +0x20 in both; CPedFlags @ CPed+0x584, bHasBeenRendered is
// bit 93 = byte +0x58F bit 5, TERAMATI) so this file does not
// need Ped.h/Entity.h.
extern "C" {
void CEntity_RegisterReference(void* entity, CEntity** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CPed_GetBonePosition(void* ped, RwV3d& pos, uint32 boneTag,
                          bool update)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void* GetAnimHierarchyFromSkinClump(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 RpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void TestMatrix(RwMatrixTag* matrix) asm("_Z10TestMatrixP11RwMatrixTag");
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in,
                            const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag");
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in,
                           const RwMatrixTag* matrix)
    asm("_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag");
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RtQuat* RtQuatConvertFromMatrix(RtQuat* quat,
                                const RwMatrixTag* matrix)
    asm("_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag");
RwV3d* RtQuatTransformVectors(RwV3d* out, const RwV3d* in,
                              int32 count, const RtQuat* quat)
    asm("_Z22RtQuatTransformVectorsP5RwV3dPKS_iPK6RtQuat");
RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis, float angle,
                     int32 combine)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
extern int32 ClumpOffset asm("ClumpOffset");
}

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}

// CEntity/CPed::m_pRwObject @ +0x20 (the ped's RpClump).
void* RwObjectOf(void* entity) { return At<void*>(entity, 0x20); }

AnimBlendFrameData* PedFrameData(CPed* ped) {
    void* clump = RwObjectOf(ped);
    void* clumpData = At<void*>(clump, ClumpOffset);
    return At<AnimBlendFrameData*>(clumpData, 0x20);
}

// The original's inlined GetBoneNodeFromTag: first node whose
// m_boneTag matches, else null (callers forward the null).
BoneNode_c* FindNode(IKChain_c* chain, int32 boneTag) {
    for (int32 i = 0; i < chain->m_numBoneNodes; i++) {
        if (chain->m_ppBoneNodes[i]->m_boneTag == boneTag)
            return chain->m_ppBoneNodes[i];
    }
    return nullptr;
}

} // namespace

IKChain_c::IKChain_c() = default;
IKChain_c::~IKChain_c() = default;

bool8 IKChain_c::Init(char* name, int32 slotId, CPed* ped,
                      int32 effectorBoneTag, RwV3d effectorVec,
                      int32 pivotBoneTag, CEntity* entity,
                      int32 offsetBoneTag, RwV3d offsetPos,
                      float speed, int32 priority) {
    (void)name;
    m_pPed = ped;
    AnimBlendFrameData* frameData = PedFrameData(ped);
    // Frame 0 must have been updated (0x80) and not offscreen
    // (0x20), and the ped must have been rendered.
    if ((static_cast<uint8>(frameData[0].Flags) & 0xA0) != 0x80)
        return 0;
    if (!(At<uint8>(ped, 0x58F) & 0x20)) // bHasBeenRendered
        return 0;
    void* hierarchy = GetAnimHierarchyFromSkinClump(RwObjectOf(ped));
    int32 index = RpHAnimIDGetIndex(hierarchy, effectorBoneTag);
    // Effector keyframe translation (pStdKeyFrame->t @ +0x10)
    // exactly (0,0,0) means the bone is not posed yet.
    const RwV3d& keyTrans =
        At<RwV3d>(frameData[index].pStdKeyFrame, 0x10);
    if (keyTrans.x == 0.0f && keyTrans.y == 0.0f &&
        keyTrans.z == 0.0f)
        return 0;

    CEntity_RegisterReference(ped,
                              reinterpret_cast<CEntity**>(&m_pPed));
    m_ppBoneNodes = nullptr;
    SetupBones(effectorBoneTag, effectorVec, pivotBoneTag,
               frameData);
    m_pEntity = entity;
    m_blend = 0.0f;
    m_effectorBoneTag = static_cast<int16>(effectorBoneTag);
    m_effectorVec = effectorVec;
    if (entity)
        CEntity_RegisterReference(entity, &m_pEntity);
    m_offsetBoneTag = offsetBoneTag;
    m_offsetPos = offsetPos;
    m_speed = speed;
    m_slotId = static_cast<uint8>(slotId);
    m_updateTarget = 1;
    m_priority = static_cast<int8>(priority);
    return 1;
}

void IKChain_c::SetupBones(int32 effectorBoneTag,
                           RwV3d effectorVec, int32 pivotBoneTag,
                           AnimBlendFrameData* frameData) {
    (void)effectorVec;
    m_numBoneNodes = 0;
    void* hierarchy =
        GetAnimHierarchyFromSkinClump(RwObjectOf(m_pPed));
    int32 pivotIndex = RpHAnimIDGetIndex(hierarchy, pivotBoneTag);
    m_pPivotWldMat =
        &RpHAnimHierarchyGetMatrixArray(hierarchy)[pivotIndex];
    m_pivotBoneTag = static_cast<int16>(pivotBoneTag);

    // Walk effector -> ... -> pivot's child via parentBoneTag.
    // The original collects into a fixed 32-entry stack array
    // with no bound check (TERAMATI quirk, kept).
    BoneNode_c* nodes[32];
    int32 boneTag = effectorBoneTag;
    while (boneTag != pivotBoneTag) {
        BoneNode_c* node = g_boneNodeMan.GetBoneNode();
        int32 index = RpHAnimIDGetIndex(hierarchy, boneTag);
        node->Init(boneTag, frameData[index].pStdKeyFrame);
        nodes[m_numBoneNodes++] = node;
        int32 id = BoneNode_c::GetIdFromBoneTag(boneTag);
        boneTag = BoneNodeManager_c::ms_boneInfos[id].parentBoneTag;
    }
    m_ppBoneNodes = new BoneNode_c*[m_numBoneNodes];
    for (int32 i = 0; i < m_numBoneNodes; i++)
        m_ppBoneNodes[i] = nodes[i];

    // Link each node under its parent when the parent is also
    // in the chain.
    for (int32 i = 0; i < m_numBoneNodes; i++) {
        int32 id =
            BoneNode_c::GetIdFromBoneTag(m_ppBoneNodes[i]->m_boneTag);
        int32 parentTag =
            BoneNodeManager_c::ms_boneInfos[id].parentBoneTag;
        if (parentTag < 0)
            continue;
        BoneNode_c* parent = FindNode(this, parentTag);
        if (parent)
            parent->AddChild(m_ppBoneNodes[i]);
    }
}

void IKChain_c::Exit() {
    for (int32 i = 0; i < m_numBoneNodes; i++)
        g_boneNodeMan.ReturnBoneNode(m_ppBoneNodes[i]);
    delete[] m_ppBoneNodes;
    m_ppBoneNodes = nullptr;
    // m_numBoneNodes is not reset (TERAMATI quirk).
}

void IKChain_c::Update(float timeStep) {
    (void)timeStep;
    void* hierarchy =
        GetAnimHierarchyFromSkinClump(RwObjectOf(m_pPed));
    RwMatrixTag* matrices = RpHAnimHierarchyGetMatrixArray(hierarchy);
    int32 pivotIndex = RpHAnimIDGetIndex(hierarchy, m_pivotBoneTag);
    m_pPivotWldMat = &matrices[pivotIndex];
    // Last node is the pivot's child; with 0 nodes this reads
    // m_ppBoneNodes[-1] (TERAMATI quirk, kept).
    m_ppBoneNodes[m_numBoneNodes - 1]->CalcWldMat(m_pPivotWldMat);
    MoveBonesToTarget();
    for (int32 i = 0; i < m_numBoneNodes; i++)
        m_ppBoneNodes[i]->BlendKeyframe(m_blend);
}

void IKChain_c::MoveBonesToTarget() {
    BoneNode_c* effectorNode = m_ppBoneNodes[0];
    if (m_updateTarget) {
        if (!m_pEntity) {
            m_targetPos = m_offsetPos;
        } else {
            // Entity frame modelling matrix: rwObject->frame
            // @ +0x08, RwFrame::modelling @ +0x20.
            RwMatrixTag* entityMat = nullptr;
            void* rwObject = RwObjectOf(m_pEntity);
            if (rwObject)
                entityMat = &At<RwMatrixTag>(
                    At<void*>(rwObject, 0x08), 0x20);
            TestMatrix(entityMat);
            if (m_offsetBoneTag != -1) {
                CPed_GetBonePosition(m_pEntity, m_targetPos,
                                     static_cast<uint32>(m_offsetBoneTag),
                                     false);
                if (entityMat) {
                    TestMatrix(entityMat);
                    RwV3d offset;
                    RwV3dTransformVector(&offset, &m_offsetPos,
                                         entityMat);
                    m_targetPos.x += offset.x;
                    m_targetPos.y += offset.y;
                    m_targetPos.z += offset.z;
                }
            } else if (entityMat) {
                RwV3dTransformPoint(&m_targetPos, &m_offsetPos,
                                    entityMat);
            }
        }
    }

    for (int32 i = 0; i < m_numBoneNodes; i++) {
        BoneNode_c* node = m_ppBoneNodes[i];
        RwV3d effectorVecWorld;
        RwV3dTransformVector(&effectorVecWorld, &m_effectorVec,
                             &effectorNode->m_wldMat);
        const RwV3d& effectorPos = effectorNode->m_wldMat.pos;
        const RwV3d& nodePos = node->m_wldMat.pos;
        RwV3d dirEffector = {effectorPos.x + effectorVecWorld.x -
                                 nodePos.x,
                             effectorPos.y + effectorVecWorld.y -
                                 nodePos.y,
                             effectorPos.z + effectorVecWorld.z -
                                 nodePos.z};
        if (RwV3dLength(&dirEffector) <= 1e-5f)
            continue;
        RwV3dNormalize(&dirEffector, &dirEffector);
        RwV3d dirTarget = {m_targetPos.x - nodePos.x,
                           m_targetPos.y - nodePos.y,
                           m_targetPos.z - nodePos.z};
        if (RwV3dLength(&dirTarget) <= 1e-5f)
            continue;
        RwV3dNormalize(&dirTarget, &dirTarget);
        float dot = dirTarget.x * dirEffector.x +
                    dirTarget.y * dirEffector.y +
                    dirTarget.z * dirEffector.z;
        if (dot >= 0.997f)
            continue;
        // Computed in the original but never used: the rotation
        // step below is the node's own speed alone, and this
        // angle only feeds a dead multiply (TERAMATI quirk).
        float angle = std::acos(dot) * 57.29578f * m_speed;
        (void)angle;
        float boneSpeed = node->GetSpeed();

        // axis = dirTarget x dirEffector
        RwV3d axis = {dirTarget.y * dirEffector.z -
                          dirTarget.z * dirEffector.y,
                      dirTarget.z * dirEffector.x -
                          dirTarget.x * dirEffector.z,
                      dirTarget.x * dirEffector.y -
                          dirTarget.y * dirEffector.x};
        RwMatrixTag* parentMat = node->m_parent
                                     ? &node->m_parent->m_wldMat
                                     : m_pPivotWldMat;
        RtQuat parentQuat;
        RtQuatConvertFromMatrix(&parentQuat, parentMat);
        // Inverse (conjugate / |q|^2); left uninitialised in
        // the original when |q|^2 <= 0 (TERAMATI quirk).
        RtQuat invQuat;
        float normSq = parentQuat.x * parentQuat.x +
                       parentQuat.y * parentQuat.y +
                       parentQuat.z * parentQuat.z +
                       parentQuat.w * parentQuat.w;
        if (normSq > 0.0f) {
            float inv = 1.0f / normSq;
            invQuat = {-parentQuat.x * inv, -parentQuat.y * inv,
                       -parentQuat.z * inv, parentQuat.w * inv};
        }
        RwV3d axisLocal;
        RtQuatTransformVectors(&axisLocal, &axis, 1, &invQuat);
        // combine 2 = rwCOMBINEPOSTCONCAT (INFERENSI name).
        RtQuatRotate(&node->m_keyFrameQuat, &axisLocal, boneSpeed,
                     2);
        node->Limit(m_blend);
        parentMat = node->m_parent ? &node->m_parent->m_wldMat
                                   : m_pPivotWldMat;
        node->CalcWldMat(parentMat);
    }
}

void IKChain_c::SetBlend(float blend) { m_blend = blend; }

void IKChain_c::SetOffsetBoneTag(int32 boneTag) {
    m_offsetBoneTag = boneTag;
}

void IKChain_c::SetOffsetPos(RwV3d offsetPos) {
    m_offsetPos = offsetPos;
}

void IKChain_c::ClampLimits(int32 boneTag, bool8 x, bool8 y,
                            bool8 z, int32 current) {
    BoneNode_c* node = FindNode(this, boneTag);
    if (current)
        node->ClampLimitsCurrent(x, y, z);
    else
        node->ClampLimitsDefault(x, y, z);
}

BoneNode_c* IKChain_c::GetBoneNodeFromTag(int32 boneTag) {
    return FindNode(this, boneTag);
}

void IKChain_c::GetLimits(int32 boneTag, int32 axis, float* min,
                          float* max) {
    FindNode(this, boneTag)->GetLimits(axis, min, max);
}

void IKChain_c::SetLimits(int32 boneTag, int32 axis, float min,
                          float max) {
    FindNode(this, boneTag)->SetLimits(axis, min, max);
}

float IKChain_c::GetBoneSpeed(int32 boneTag) {
    return FindNode(this, boneTag)->GetSpeed();
}

void IKChain_c::SetBoneSpeed(int32 boneTag, float speed) {
    FindNode(this, boneTag)->SetSpeed(speed);
}

int32 IKChain_c::GetPriority() { return m_priority; }

void IKChain_c::UpdateEntity(CEntity* entity) {
    m_pEntity = entity;
    if (entity)
        CEntity_RegisterReference(entity, &m_pEntity);
}

void IKChain_c::UpdateOffset(int32 boneTag, RwV3d offsetPos) {
    m_offsetBoneTag = boneTag;
    m_offsetPos = offsetPos;
}

void IKChain_c::UpdateTarget(bool8 update) {
    m_updateTarget = update;
}

bool8 IKChain_c::IsFacingTarget() {
    BoneNode_c* effectorNode = m_ppBoneNodes[0];
    RwV3d effectorDir;
    RwV3dTransformVector(&effectorDir, &m_effectorVec,
                         &effectorNode->m_wldMat);
    RwV3dNormalize(&effectorDir, &effectorDir);
    const RwV3d& effectorPos = effectorNode->m_wldMat.pos;
    RwV3d dirTarget = {m_targetPos.x - effectorPos.x,
                       m_targetPos.y - effectorPos.y,
                       m_targetPos.z - effectorPos.z};
    RwV3dNormalize(&dirTarget, &dirTarget);
    float dot = dirTarget.x * effectorDir.x +
                dirTarget.y * effectorDir.y +
                dirTarget.z * effectorDir.z;
    return (dot >= 0.95f && m_blend > 0.98f) ? 1 : 0;
}

bool8 IKChain_c::IsAtTarget(float dist, float* outDist) {
    const RwV3d& effectorPos = m_ppBoneNodes[0]->m_wldMat.pos;
    RwV3d diff = {m_targetPos.x - effectorPos.x,
                  m_targetPos.y - effectorPos.y,
                  m_targetPos.z - effectorPos.z};
    float length = RwV3dLength(&diff);
    if (outDist)
        *outDist = length;
    return (length <= dist && m_blend > 0.98f) ? 1 : 0;
}
