// Host tests for IKChain_c (reversed, NOT verified on
// device). Externals not yet reversed are stubbed here
// (strong only in this test); stubs for already-reversed
// symbols (CEntity::RegisterReference, CPed::GetBonePosition)
// are weak so the real definitions win when linked.
// No libc/std::/new/delete/vtable/typeinfo stubs.
#include "../source/game/Peds/IKChain.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- controllable stub state ----
static int regRefCalls = 0;
static void* regRefLastEntity = nullptr;
static int testMatrixCalls = 0;
static RwMatrixTag* testMatrixLast = nullptr;
static int bonePosCalls = 0;
static uint32 bonePosTag = 0;
static int returnNodeCalls = 0;
static int blendCalls = 0;
static float blendLast = 0.0f;
static int limitCalls = 0;
static int calcCalls = 0;
static int clampDefaultCalls = 0;
static int clampCurrentCalls = 0;
static int rotateCalls = 0;
static RwV3d rotateAxis = {};
static float rotateAngle = 0.0f;
static int32 rotateCombine = 0;
static RwMatrixTag stubMatrices[8];
static int nextNode = 0;
alignas(BoneNode_c) static uint8 nodePool[8][sizeof(BoneNode_c)];

// ---- weak stubs for already-reversed symbols ----
extern "C" __attribute__((weak)) void
stub_RegisterReference(void* entity, CEntity**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void
stub_RegisterReference(void* entity, CEntity**) {
    regRefCalls++;
    regRefLastEntity = entity;
}
extern "C" __attribute__((weak)) void
stub_GetBonePosition(void*, RwV3d& pos, uint32 boneTag, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
extern "C" __attribute__((weak)) void
stub_GetBonePosition(void*, RwV3d& pos, uint32 boneTag, bool) {
    bonePosCalls++;
    bonePosTag = boneTag;
    pos = {10.0f, 0.0f, 0.0f};
}

// ---- strong stubs for not-yet-reversed externals ----
extern "C" int32 stub_ClumpOffset asm("ClumpOffset");
int32 stub_ClumpOffset = 0x40;
extern "C" alignas(8) char stub_g_boneNodeMan[64]
    asm("g_boneNodeMan");
alignas(8) char stub_g_boneNodeMan[64] = {};
extern "C" BoneInfo_t stub_ms_boneInfos[32]
    asm("_ZN17BoneNodeManager_c12ms_boneInfosE");
BoneInfo_t stub_ms_boneInfos[32] = {};

ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() = default;

BoneNode_c* BoneNodeManager_c::GetBoneNode() {
    return reinterpret_cast<BoneNode_c*>(nodePool[nextNode++]);
}
void BoneNodeManager_c::ReturnBoneNode(BoneNode_c*) {
    returnNodeCalls++;
}
bool8 BoneNode_c::Init(int32 boneTag,
                       RpHAnimBlendInterpFrame* keyFrame) {
    m_boneTag = boneTag;
    m_pAnimKeyFrame = keyFrame;
    m_parent = nullptr;
    m_speed = 2.0f;
    std::memset(static_cast<void*>(&m_wldMat), 0, sizeof(m_wldMat));
    m_wldMat.right = {1.0f, 0.0f, 0.0f};
    m_wldMat.up = {0.0f, 1.0f, 0.0f};
    m_wldMat.at = {0.0f, 0.0f, 1.0f};
    m_minLimit = m_maxLimit = {};
    return 1;
}
void BoneNode_c::AddChild(BoneNode_c* child) {
    child->m_parent = this;
}
int32 BoneNode_c::GetIdFromBoneTag(int32 boneTag) { return boneTag; }
void BoneNode_c::ClampLimitsDefault(bool8, bool8, bool8) {
clampDefaultCalls++;
}
void BoneNode_c::ClampLimitsCurrent(bool8, bool8, bool8) {
clampCurrentCalls++;
}
void BoneNode_c::GetLimits(int32 axis, float* min, float* max) {
    const float* lo = &m_minLimit.x;
    const float* hi = &m_maxLimit.x;
    *min = lo[axis];
    *max = hi[axis];
}
void BoneNode_c::SetLimits(int32 axis, float min, float max) {
    float* lo = &m_minLimit.x;
    float* hi = &m_maxLimit.x;
    lo[axis] = min;
    hi[axis] = max;
}
void BoneNode_c::Limit(float) { limitCalls++; }
float BoneNode_c::GetSpeed() { return m_speed; }
void BoneNode_c::SetSpeed(float speed) { m_speed = speed; }
void BoneNode_c::CalcWldMat(RwMatrixTag*) { calcCalls++; }
void BoneNode_c::BlendKeyframe(float blend) {
    blendCalls++;
    blendLast = blend;
}

extern "C" void* stub_GetAnimHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
extern "C" void* stub_GetAnimHierarchy(void*) {
    return stubMatrices;
}
extern "C" int32 stub_RpHAnimIDGetIndex(void*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
extern "C" int32 stub_RpHAnimIDGetIndex(void*, int32 id) {
    return id;
}
extern "C" RwMatrixTag* stub_GetMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
extern "C" RwMatrixTag* stub_GetMatrixArray(void*) {
    return stubMatrices;
}
extern "C" void stub_TestMatrix(RwMatrixTag* m)
    asm("_Z10TestMatrixP11RwMatrixTag");
extern "C" void stub_TestMatrix(RwMatrixTag* m) {
    testMatrixCalls++;
    testMatrixLast = m;
}
extern "C" RwV3d* stub_TransformVector(RwV3d* out, const RwV3d* in,
                                       const RwMatrixTag* m)
    asm("_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag");
extern "C" RwV3d* stub_TransformVector(RwV3d* out, const RwV3d* in,
                                       const RwMatrixTag* m) {
    *out = {in->x * m->right.x + in->y * m->up.x + in->z * m->at.x,
            in->x * m->right.y + in->y * m->up.y + in->z * m->at.y,
            in->x * m->right.z + in->y * m->up.z + in->z * m->at.z};
    return out;
}
extern "C" RwV3d* stub_TransformPoint(RwV3d* out, const RwV3d* in,
                                      const RwMatrixTag* m)
    asm("_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag");
extern "C" RwV3d* stub_TransformPoint(RwV3d* out, const RwV3d* in,
                                      const RwMatrixTag* m) {
    stub_TransformVector(out, in, m);
    out->x += m->pos.x;
    out->y += m->pos.y;
    out->z += m->pos.z;
    return out;
}
extern "C" float stub_RwV3dLength(const RwV3d* v)
    asm("_Z11RwV3dLengthPK5RwV3d");
extern "C" float stub_RwV3dLength(const RwV3d* v) {
    return std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}
extern "C" float stub_RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
extern "C" float stub_RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    float len = stub_RwV3dLength(in);
    if (len > 0.0f)
        *out = {in->x / len, in->y / len, in->z / len};
    return len;
}
extern "C" RtQuat* stub_ConvertFromMatrix(RtQuat* q,
                                          const RwMatrixTag*)
    asm("_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag");
extern "C" RtQuat* stub_ConvertFromMatrix(RtQuat* q,
                                          const RwMatrixTag*) {
    *q = {0.0f, 0.0f, 0.0f, 1.0f};
    return q;
}
extern "C" RwV3d* stub_TransformVectors(RwV3d* out,
                                        const RwV3d* in, int32,
                                        const RtQuat*)
    asm("_Z22RtQuatTransformVectorsP5RwV3dPKS_iPK6RtQuat");
extern "C" RwV3d* stub_TransformVectors(RwV3d* out,
                                        const RwV3d* in, int32,
                                        const RtQuat*) {
    *out = *in;
    return out;
}
extern "C" RtQuat* stub_RtQuatRotate(RtQuat* q, const RwV3d* axis,
                                     float angle, int32 combine)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
extern "C" RtQuat* stub_RtQuatRotate(RtQuat* q, const RwV3d* axis,
                                     float angle, int32 combine) {
    rotateCalls++;
    if (rotateCalls == 1) {
        rotateAxis = *axis;
        rotateAngle = angle;
        rotateCombine = combine;
    }
    return q;
}

// ---- fake ped / entity ----
alignas(8) static uint8 pedBuf[0x600];
alignas(8) static uint8 clumpBuf[0x100];
alignas(8) static uint8 clumpDataBuf[0x40];
alignas(AnimBlendFrameData) static uint8 framesBuf[8 * sizeof(AnimBlendFrameData)];
static AnimBlendFrameData* frames =
    reinterpret_cast<AnimBlendFrameData*>(framesBuf);
alignas(8) static uint8 keyFrameBufs[8][0x20];
alignas(8) static uint8 entityBuf[0x40];
alignas(8) static uint8 rwObjectBuf[0x20];
alignas(8) static uint8 frameBuf[0xC8];

static CPed* FakePed() {
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(clumpBuf, 0, sizeof(clumpBuf));
    std::memset(clumpDataBuf, 0, sizeof(clumpDataBuf));
    std::memset(framesBuf, 0, sizeof(framesBuf));
    std::memset(keyFrameBufs, 0, sizeof(keyFrameBufs));
    *reinterpret_cast<void**>(pedBuf + 0x20) = clumpBuf;
    *reinterpret_cast<void**>(clumpBuf + stub_ClumpOffset) =
        clumpDataBuf;
    *reinterpret_cast<AnimBlendFrameData**>(clumpDataBuf + 0x20) =
        frames;
    for (int i = 0; i < 8; i++) {
        frames[i].pStdKeyFrame =
            reinterpret_cast<RpHAnimBlendInterpFrame*>(keyFrameBufs[i]);
        // keyframe translation @ +0x10, nonzero by default
        *reinterpret_cast<RwV3d*>(keyFrameBufs[i] + 0x10) = {0.0f,
                                                            0.0f,
                                                            1.0f};
    }
    frames[0].Flags = static_cast<int8>(0x80);
    pedBuf[0x58F] = 0x20; // bHasBeenRendered
    return reinterpret_cast<CPed*>(pedBuf);
}

static CEntity* FakeEntity() {
    std::memset(entityBuf, 0, sizeof(entityBuf));
    std::memset(rwObjectBuf, 0, sizeof(rwObjectBuf));
    std::memset(frameBuf, 0, sizeof(frameBuf));
    *reinterpret_cast<void**>(entityBuf + 0x20) = rwObjectBuf;
    *reinterpret_cast<void**>(rwObjectBuf + 0x08) = frameBuf;
    RwMatrixTag& modelling =
        *reinterpret_cast<RwMatrixTag*>(frameBuf + 0x20);
    modelling.right = {1.0f, 0.0f, 0.0f};
    modelling.up = {0.0f, 1.0f, 0.0f};
    modelling.at = {0.0f, 0.0f, 1.0f};
    modelling.pos = {5.0f, 0.0f, 0.0f};
    return reinterpret_cast<CEntity*>(entityBuf);
}

int main() {
    // bone infos: 3 -> 2 -> 1 -> 0 (pivot)
    std::memset(stub_ms_boneInfos, 0, sizeof(stub_ms_boneInfos));
    for (int i = 0; i < 32; i++) {
        stub_ms_boneInfos[i].boneTag = static_cast<int16>(i);
        stub_ms_boneInfos[i].parentBoneTag =
            static_cast<int16>(i - 1);
    }
    for (auto& m : stubMatrices) {
        std::memset(static_cast<void*>(&m), 0, sizeof(m));
        m.right = {1.0f, 0.0f, 0.0f};
        m.up = {0.0f, 1.0f, 0.0f};
        m.at = {0.0f, 0.0f, 1.0f};
    }

    CPed* ped = FakePed();
    CEntity* entity = FakeEntity();

    // Init failures keep m_pPed stored (quirk).
    {
        IKChain_c chain;
        frames[0].Flags = static_cast<int8>(0xA0); // offscreen
        CHECK(chain.Init(nullptr, 1, ped, 3, {1, 0, 0}, 0, entity,
                         -1, {0, 0, 0}, 1.0f, 0) == 0);
        CHECK(chain.m_pPed == ped);
        frames[0].Flags = static_cast<int8>(0x80);
        pedBuf[0x58F] = 0; // not rendered
        CHECK(chain.Init(nullptr, 1, ped, 3, {1, 0, 0}, 0, entity,
                         -1, {0, 0, 0}, 1.0f, 0) == 0);
        pedBuf[0x58F] = 0x20;
        *reinterpret_cast<RwV3d*>(keyFrameBufs[3] + 0x10) = {};
        CHECK(chain.Init(nullptr, 1, ped, 3, {1, 0, 0}, 0, entity,
                         -1, {0, 0, 0}, 1.0f, 0) == 0);
        *reinterpret_cast<RwV3d*>(keyFrameBufs[3] + 0x10) = {0, 0,
                                                            1};
    }

    IKChain_c chain;
    regRefCalls = 0;
    CHECK(chain.Init(nullptr, 7, ped, 3, {1, 0, 0}, 0, entity, -1,
                     {0, 1, 0}, 0.5f, -5) == 1);
    CHECK(chain.m_numBoneNodes == 3);
    CHECK(chain.m_ppBoneNodes[0]->m_boneTag == 3);
    CHECK(chain.m_ppBoneNodes[1]->m_boneTag == 2);
    CHECK(chain.m_ppBoneNodes[2]->m_boneTag == 1);
    CHECK(chain.m_ppBoneNodes[0]->m_parent ==
          chain.m_ppBoneNodes[1]);
    CHECK(chain.m_ppBoneNodes[1]->m_parent ==
          chain.m_ppBoneNodes[2]);
    CHECK(chain.m_ppBoneNodes[2]->m_parent == nullptr);
    CHECK(chain.m_pPivotWldMat == &stubMatrices[0]);
    CHECK(chain.m_pivotBoneTag == 0);
    CHECK(chain.m_effectorBoneTag == 3);
    CHECK_F(chain.m_blend, 0.0f);
    CHECK(chain.m_slotId == 7);
    CHECK(chain.GetPriority() == -5);
    CHECK(chain.m_updateTarget == 1);
    CHECK_F(chain.m_speed, 0.5f);
    CHECK(regRefCalls == 2); // ped + entity
    CHECK(regRefLastEntity == entity);

    // Accessors / forwarding.
    chain.SetBlend(0.99f);
    CHECK_F(chain.m_blend, 0.99f);
    chain.SetOffsetBoneTag(9);
    CHECK(chain.m_offsetBoneTag == 9);
    chain.SetOffsetPos({1, 2, 3});
    CHECK_F(chain.m_offsetPos.y, 2.0f);
    CHECK(chain.GetBoneNodeFromTag(2) == chain.m_ppBoneNodes[1]);
    CHECK(chain.GetBoneNodeFromTag(31) == nullptr);
    chain.SetLimits(2, 1, -0.5f, 0.5f);
    float lo = 0.0f, hi = 0.0f;
    chain.GetLimits(2, 1, &lo, &hi);
    CHECK_F(lo, -0.5f);
    CHECK_F(hi, 0.5f);
    chain.SetBoneSpeed(3, 4.0f);
    CHECK_F(chain.GetBoneSpeed(3), 4.0f);
    chain.ClampLimits(2, 1, 0, 1, 0);
    CHECK(clampDefaultCalls == 1);
    chain.ClampLimits(2, 1, 0, 1, 1);
    CHECK(clampCurrentCalls == 1);
    chain.ClampLimits(31, 1, 1, 1, 0); // null this forwarded
    CHECK(clampDefaultCalls == 2);
    chain.UpdateOffset(-1, {0, 1, 0});
    CHECK(chain.m_offsetBoneTag == -1);
    chain.UpdateTarget(0);
    CHECK(chain.m_updateTarget == 0);
    chain.UpdateTarget(1);
    regRefCalls = 0;
    chain.UpdateEntity(nullptr);
    CHECK(chain.m_pEntity == nullptr);
    CHECK(regRefCalls == 0);
    chain.UpdateEntity(entity);
    CHECK(regRefCalls == 1);

    // IsAtTarget / IsFacingTarget: effector at origin facing +x.
    chain.m_targetPos = {1.0f, 0.0f, 0.0f};
    float outDist = -1.0f;
    CHECK(chain.IsAtTarget(1.0f, &outDist) == 1);
    CHECK_F(outDist, 1.0f);
    CHECK(chain.IsAtTarget(0.5f, nullptr) == 0);
    CHECK(chain.IsFacingTarget() == 1);
    chain.SetBlend(0.5f);
    CHECK(chain.IsAtTarget(2.0f, nullptr) == 0);
    CHECK(chain.IsFacingTarget() == 0);
    chain.SetBlend(0.99f);
    chain.m_targetPos = {0.0f, 1.0f, 0.0f};
    CHECK(chain.IsFacingTarget() == 0);

    // MoveBonesToTarget, no entity: target = offsetPos.
    chain.UpdateEntity(nullptr);
    chain.UpdateOffset(-1, {0, 1, 0});
    rotateCalls = limitCalls = calcCalls = 0;
    chain.MoveBonesToTarget();
    CHECK_F(chain.m_targetPos.y, 1.0f);
    CHECK(rotateCalls == 3);
    CHECK_F(rotateAxis.x, 0.0f);
    CHECK_F(rotateAxis.y, 0.0f);
    CHECK_F(rotateAxis.z, -1.0f); // targetDir x effectorDir
    CHECK_F(rotateAngle, 4.0f);   // node speed, not chain speed
    CHECK(rotateCombine == 2);
    CHECK(limitCalls == 3);
    CHECK(calcCalls == 3);

    // Entity path, offsetBoneTag -1: transform point by the
    // frame modelling matrix (pos 5,0,0).
    chain.UpdateEntity(entity);
    chain.UpdateOffset(-1, {0, 1, 0});
    testMatrixCalls = 0;
    chain.MoveBonesToTarget();
    CHECK_F(chain.m_targetPos.x, 5.0f);
    CHECK_F(chain.m_targetPos.y, 1.0f);
    CHECK(testMatrixCalls == 1);
    CHECK(testMatrixLast ==
          reinterpret_cast<RwMatrixTag*>(frameBuf + 0x20));

    // Entity path with bone tag: bone position + transformed
    // offset vector.
    chain.UpdateOffset(6, {0, 1, 0});
    bonePosCalls = 0;
    chain.MoveBonesToTarget();
    CHECK(bonePosCalls == 1);
    CHECK(bonePosTag == 6);
    CHECK_F(chain.m_targetPos.x, 10.0f);
    CHECK_F(chain.m_targetPos.y, 1.0f);

    // Update: pivot refresh, CalcWldMat, MoveBones (target
    // update off), BlendKeyframe per node.
    chain.UpdateTarget(0);
    chain.m_targetPos = {0.0f, 1.0f, 0.0f};
    calcCalls = blendCalls = 0;
    chain.Update(0.016f);
    CHECK(chain.m_pPivotWldMat == &stubMatrices[0]);
    CHECK(blendCalls == 3);
    CHECK_F(blendLast, 0.99f);
    CHECK(calcCalls >= 1);

    // Exit returns nodes, frees array, keeps count (quirk).
    returnNodeCalls = 0;
    chain.Exit();
    CHECK(returnNodeCalls == 3);
    CHECK(chain.m_ppBoneNodes == nullptr);
    CHECK(chain.m_numBoneNodes == 3);

    // SetupBones with effector == pivot: no nodes.
    IKChain_c empty;
    empty.m_pPed = ped;
    empty.SetupBones(0, {1, 0, 0}, 0, frames);
    CHECK(empty.m_numBoneNodes == 0);
    CHECK(empty.m_ppBoneNodes != nullptr);
    empty.Exit();
    CHECK(empty.m_ppBoneNodes == nullptr);

    if (failures == 0)
        std::printf("test_ik_chain: all checks passed\n");
    return failures ? 1 : 0;
}
