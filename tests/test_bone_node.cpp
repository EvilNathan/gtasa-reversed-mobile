// Host tests for BoneNode_c (reversed, NOT verified on
// device). Externals not yet reversed (ListItem_c/List_c,
// RwMatrixMultiply, RtQuatSetupSlerpCache, ms_boneInfos)
// are stubbed strong here; no already-reversed symbol is
// stubbed, and no libc/std::/new/delete/vtable/typeinfo.
#include "../source/game/Peds/BoneNode.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-3f)

// RpHAnimBlendInterpFrame mirror (DWARF size 0x1C).
struct KeyFrame {
    RtQuat q;
    RwV3d t;
};
static RpHAnimBlendInterpFrame* AsFrame(KeyFrame& k) {
    return reinterpret_cast<RpHAnimBlendInterpFrame*>(&k);
}

// ---- strong stubs for not-yet-reversed externals ----
BoneInfo_t BoneNodeManager_c::ms_boneInfos[32] = {};

ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() = default;
List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
List_c::~List_c() = default;
void List_c::AddItem(ListItem_c* item) {
    item->m_prev = m_tail;
    item->m_next = nullptr;
    if (m_tail)
        m_tail->m_next = item;
    else
        m_head = item;
    m_tail = item;
    m_numItems++;
}
void List_c::RemoveAll() {
    m_head = m_tail = nullptr;
    m_numItems = 0;
}

static int matrixCalls = 0;
static uint32 lastLocalFlags = 0;
extern "C" RwMatrixTag* stub_RwMatrixMultiply(RwMatrixTag* out,
                                               const RwMatrixTag* a,
                                               const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
extern "C" RwMatrixTag* stub_RwMatrixMultiply(RwMatrixTag* out,
                                               const RwMatrixTag* a,
                                               const RwMatrixTag* b) {
    matrixCalls++;
    lastLocalFlags = a->flags;
    *out = *a;
    out->pos.x += b->pos.x;
    out->pos.y += b->pos.y;
    out->pos.z += b->pos.z;
    return out;
}

// INFERENSI semantics: q1/q2 pre-scaled by 1/sin(theta),
// flag=1 (linear weights) for a near-zero angle.
extern "C" void stub_RtQuatSetupSlerpCache(RtQuat* in1, RtQuat* in2,
                                           RtQuatSlerpCache* cache)
    asm("_Z21RtQuatSetupSlerpCacheP6RtQuatS0_P16RtQuatSlerpCache");
extern "C" void stub_RtQuatSetupSlerpCache(RtQuat* in1, RtQuat* in2,
                                           RtQuatSlerpCache* cache) {
    float dot = in1->x * in2->x + in1->y * in2->y +
                in1->z * in2->z + in1->w * in2->w;
    if (dot < -1.0f)
        dot = -1.0f;
    if (dot > 1.0f)
        dot = 1.0f;
    cache->theta = std::acos(dot);
    cache->q1 = *in1;
    cache->q2 = *in2;
    const float s = std::sin(cache->theta);
    if (std::fabs(s) < 1e-6f) {
        cache->flag = 1;
    } else {
        cache->flag = 0;
        const float inv = 1.0f / s;
        cache->q1.x *= inv; cache->q1.y *= inv;
        cache->q1.z *= inv; cache->q1.w *= inv;
        cache->q2.x *= inv; cache->q2.y *= inv;
        cache->q2.z *= inv; cache->q2.w *= inv;
    }
}

static void SetupTable() {
    std::memset(BoneNodeManager_c::ms_boneInfos, 0,
                sizeof(BoneNodeManager_c::ms_boneInfos));
    for (int i = 0; i < 32; i++)
        BoneNodeManager_c::ms_boneInfos[i].boneTag =
            static_cast<int16>(100 + i);
    BoneInfo_t& info = BoneNodeManager_c::ms_boneInfos[3];
    info.boneTag = 5;
    info.poseRots[0] = 10.0f;
    info.poseRots[1] = 20.0f;
    info.poseRots[2] = 30.0f;
    info.xLimits[0] = 1.0f;  info.xLimits[1] = 2.0f;
    info.yLimits[0] = 3.0f;  info.yLimits[1] = 4.0f;
    info.zLimits[0] = 5.0f;  info.zLimits[1] = 6.0f;
}

int main() {
    SetupTable();
    CHECK(BoneNode_c::GetIdFromBoneTag(5) == 3);
    CHECK(BoneNode_c::GetIdFromBoneTag(131) == 31);
    CHECK(BoneNode_c::GetIdFromBoneTag(999) == -1);

    // Init: snapshot, limits = pose -/+ limits, speed 1.
    BoneNode_c node;
    BoneNode_c child;
    node.AddChild(&child);
    CHECK(child.m_parent == &node);
    CHECK(node.m_childList.m_numItems == 1);
    KeyFrame key{{0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 2.0f, 3.0f}};
    CHECK(node.Init(5, AsFrame(key)) == 1);
    CHECK(node.m_boneTag == 5);
    CHECK(node.m_parent == nullptr);
    CHECK(node.m_childList.m_numItems == 0);
    CHECK_F(node.m_keyFrameQuat.w, 1.0f);
    CHECK_F(node.m_keyFrameTrans.z, 3.0f);
    CHECK_F(node.m_minLimit.x, 9.0f);
    CHECK_F(node.m_minLimit.y, 17.0f);
    CHECK_F(node.m_minLimit.z, 25.0f);
    CHECK_F(node.m_maxLimit.x, 12.0f);
    CHECK_F(node.m_maxLimit.y, 24.0f);
    CHECK_F(node.m_maxLimit.z, 36.0f);
    CHECK_F(node.GetSpeed(), 1.0f);
    node.SetSpeed(2.5f);
    CHECK_F(node.GetSpeed(), 2.5f);

    // Get/SetLimits + invalid axis no-op; clamp stubs no-op.
    float lo = -1.0f, hi = -1.0f;
    node.GetLimits(1, &lo, &hi);
    CHECK_F(lo, 17.0f);
    CHECK_F(hi, 24.0f);
    node.SetLimits(1, -5.0f, 5.0f);
    node.GetLimits(1, &lo, &hi);
    CHECK_F(lo, -5.0f);
    CHECK_F(hi, 5.0f);
    node.SetLimits(7, 100.0f, 100.0f);
    node.GetLimits(7, &lo, &hi);
    CHECK_F(lo, -5.0f);
    node.ClampLimitsDefault(1, 1, 1);
    node.ClampLimitsCurrent(1, 1, 1);
    node.GetLimits(1, &lo, &hi);
    CHECK_F(lo, -5.0f);

    // Euler <-> quat roundtrip (degrees).
    RwV3d euler{30.0f, -20.0f, 10.0f};
    RtQuat quat;
    BoneNode_c::EulerToQuat(&euler, &quat);
    RwV3d back;
    BoneNode_c::QuatToEuler(&quat, &back);
    CHECK_F(back.x, 30.0f);
    CHECK_F(back.y, -20.0f);
    CHECK_F(back.z, 10.0f);
    RtQuat identity{0.0f, 0.0f, 0.0f, 1.0f};
    BoneNode_c::QuatToEuler(&identity, &back);
    CHECK_F(back.x, 0.0f);
    CHECK_F(back.y, 0.0f);
    CHECK_F(back.z, 0.0f);
    // Singular: 2*x*z == 1 -> y = -90, z forced 0.
    RtQuat singular{0.5f, 0.0f, 1.0f, 0.0f}; // 2*x*z == 1 exactly
    BoneNode_c::QuatToEuler(&singular, &back);
    CHECK_F(back.y, -90.0f);
    CHECK_F(back.z, 0.0f);

    // Limit clamps euler.x to the axis limit.
    BoneNode_c limited;
    KeyFrame key2{{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}};
    limited.Init(100, AsFrame(key2));
    limited.SetLimits(0, -10.0f, 10.0f);
    limited.SetLimits(1, -90.0f, 90.0f);
    limited.SetLimits(2, -90.0f, 90.0f);
    RwV3d big{100.0f, 0.0f, 0.0f};
    BoneNode_c::EulerToQuat(&big, &limited.m_keyFrameQuat);
    limited.Limit(0.5f);
    BoneNode_c::QuatToEuler(&limited.m_keyFrameQuat, &back);
    CHECK_F(back.x, 10.0f);

    // Tag 5: |euler.x| = 45 -> z limits collapse to poseZ.
    BoneNode_c head;
    head.Init(5, AsFrame(key2));
    head.SetLimits(0, -90.0f, 90.0f);
    head.SetLimits(1, -90.0f, 90.0f);
    head.SetLimits(2, -90.0f, 90.0f);
    RwV3d tilted{45.0f, 0.0f, 80.0f};
    BoneNode_c::EulerToQuat(&tilted, &head.m_keyFrameQuat);
    head.Limit(1.0f);
    BoneNode_c::QuatToEuler(&head.m_keyFrameQuat, &back);
    CHECK_F(back.x, 45.0f);
    CHECK_F(back.z, 30.0f); // poseRots[2] of tag 5

    // CalcWldMat recurses into children, local flags = 2.
    BoneNode_c parent;
    parent.Init(100, AsFrame(key));
    BoneNode_c kid;
    KeyFrame key3{{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}};
    kid.Init(101, AsFrame(key3));
    parent.AddChild(&kid);
    RwMatrixTag root = {};
    root.pos = {10.0f, 0.0f, 0.0f};
    matrixCalls = 0;
    parent.CalcWldMat(&root);
    CHECK(matrixCalls == 2);
    CHECK(lastLocalFlags == 2);
    CHECK_F(parent.m_wldMat.pos.x, 11.0f);
    CHECK_F(kid.m_wldMat.pos.x, 11.0f);
    CHECK_F(kid.m_wldMat.pos.y, 3.0f);
    CHECK_F(parent.m_wldMat.right.x, 1.0f);

    // BlendKeyframe: >=1 copies, <=0/NaN no-op, mid slerps.
    BoneNode_c blendNode;
    KeyFrame key4{{0.0f, 0.0f, 0.0f, 1.0f}, {7.0f, 8.0f, 9.0f}};
    blendNode.Init(100, AsFrame(key4));
    RwV3d ninety{90.0f, 0.0f, 0.0f};
    BoneNode_c::EulerToQuat(&ninety, &blendNode.m_keyFrameQuat);
    blendNode.BlendKeyframe(0.0f);
    CHECK_F(key4.q.w, 1.0f);
    blendNode.BlendKeyframe(std::numeric_limits<float>::quiet_NaN());
    CHECK_F(key4.q.w, 1.0f);
    blendNode.BlendKeyframe(0.5f);
    BoneNode_c::QuatToEuler(&key4.q, &back);
    CHECK_F(back.x, 45.0f);
    CHECK_F(key4.t.x, 7.0f); // translation untouched
    blendNode.BlendKeyframe(1.0f);
    BoneNode_c::QuatToEuler(&key4.q, &back);
    CHECK_F(back.x, 90.0f);
    CHECK_F(key4.t.x, 7.0f);

    if (failures == 0)
        std::printf("test_bone_node: all checks passed\n");
    return failures ? 1 : 0;
}
