// BoneNode_c — see BoneNode.h. Bodies from the arm64
// disassembly at 0x5D1990..0x5D2330 of the locked target.
// Externals not yet reversed, reached by asm label:
//   RwMatrixMultiply        0x27E230 (RenderWare bamatrix)
//   RtQuatSetupSlerpCache   0x2B74CC (RenderWare rtslerp)
//   ListItem_c/List_c ctor/dtor/AddItem/RemoveAll and
//   BoneNodeManager_c::ms_boneInfos (declared in the header)
#include "BoneNode.h"

#include <cmath>

// RpHAnimBlendInterpFrame layout (Animation/RpAnimBlend.h,
// DWARF size 0x1C), mirrored here so this TU does not pull
// in that header's duplicate RtQuat.
struct RpHAnimBlendInterpFrame {
    RtQuat q; // 0x00
    RwV3d t;  // 0x10
};
VALIDATE_SIZE(RpHAnimBlendInterpFrame, 0x1C);
VALIDATE_OFFSET(RpHAnimBlendInterpFrame, t, 0x10);

extern "C" RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out,
                                         const RwMatrixTag* a,
                                         const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_"); // 0x27E230
extern "C" void RtQuatSetupSlerpCache(RtQuat* in1, RtQuat* in2,
                                      RtQuatSlerpCache* cache)
    asm("_Z21RtQuatSetupSlerpCacheP6RtQuatS0_P16RtQuatSlerpCache");
                                                              // 0x2B74CC

namespace {
constexpr float kPi = 3.1415927410125732f; // 0x70C190
constexpr float kDegToRad = 0.0055555556900799274f; // 1/180, 0x75E758

// Limit's clamp (TERAMATI 0x5D1D88): fcmp v, lo / b.ge skip,
// else v = lo; then fcmp v, hi / b.le skip, else v = hi.
// A NaN v (QuatToEuler of a quat with |2xz - 2yw| > 1) is
// unordered, so neither branch is taken and v becomes lo
// (then hi when lo > hi) instead of staying NaN.
float ClampAxis(float v, float lo, float hi) {
    if (!(v >= lo))
        v = lo;
    if (!(v <= hi))
        v = hi;
    return v;
}

// Taylor sin, coefficients TERAMATI 0x5D220C..0x5D2278
// (the compiler's inlined sinf approximation).
float SinApprox(float x) {
    const float x2 = x * x;
    float p = -2.5050759688838298e-08f + 1.5896910177115586e-10f * x2;
    p = 2.7557314297155244e-06f + p * x2;
    p = -0.00019841270113829523f + p * x2;
    p = 0.008333333767950535f + p * x2;
    p = -0.1666666716337204f + p * x2;
    return x + p * (x * x2);
}
} // namespace

BoneNode_c::BoneNode_c() = default;  // 0x5D1990
BoneNode_c::~BoneNode_c() = default; // 0x5D19B4

bool8 BoneNode_c::Init(int32 boneTag,
                       RpHAnimBlendInterpFrame* keyFrame) { // 0x5D19DC
    m_boneTag = boneTag;
    m_pAnimKeyFrame = keyFrame;
    m_keyFrameQuat = keyFrame->q;
    m_keyFrameTrans = keyFrame->t;
    m_parent = nullptr;
    m_childList.RemoveAll();
    InitLimits();
    m_speed = 1.0f;
    return 1;
}

void BoneNode_c::InitLimits() { // 0x5D1AA4
    // Unknown tag -> id -1 -> ms_boneInfos[-1] (quirk kept).
    const BoneInfo_t& info =
        BoneNodeManager_c::ms_boneInfos[GetIdFromBoneTag(m_boneTag)];
    m_minLimit = {info.poseRots[0] - info.xLimits[0],
                  info.poseRots[1] - info.yLimits[0],
                  info.poseRots[2] - info.zLimits[0]};
    m_maxLimit = {info.poseRots[0] + info.xLimits[1],
                  info.poseRots[1] + info.yLimits[1],
                  info.poseRots[2] + info.zLimits[1]};
}

void BoneNode_c::AddChild(BoneNode_c* child) { // 0x5D1B1C
    child->m_parent = this;
    m_childList.AddItem(child);
}

int32 BoneNode_c::GetIdFromBoneTag(int32 boneTag) { // 0x5D1B2C
    for (int32 i = 0; i < 32; i++) {
        if (BoneNodeManager_c::ms_boneInfos[i].boneTag == boneTag)
            return i;
    }
    return -1;
}

void BoneNode_c::ClampLimitsDefault(bool8, bool8, bool8) {} // 0x5D1B64
void BoneNode_c::ClampLimitsCurrent(bool8, bool8, bool8) {} // 0x5D1B68

void BoneNode_c::QuatToEuler(RtQuat* quat, RwV3d* euler) { // 0x5D1B6C
    const float x = quat->x, y = quat->y, z = quat->z, w = quat->w;
    const float s = 2.0f * x * z - 2.0f * y * w;
    const float c = std::sqrt(1.0f - s * s);
    euler->y = std::atan2(-s, c) * 180.0f / kPi;
    if (s == -1.0f || s == 1.0f) {
        euler->x = std::atan2(2.0f * x * w - 2.0f * y * z,
                              1.0f - 2.0f * x * x - 2.0f * z * z) *
                   180.0f / kPi;
        euler->z = 0.0f;
        return;
    }
    euler->x = std::atan2((2.0f * x * w + 2.0f * y * z) / c,
                          (1.0f - 2.0f * x * x - 2.0f * y * y) / c) *
               180.0f / kPi;
    euler->z = std::atan2((2.0f * x * y + 2.0f * z * w) / c,
                          (1.0f - 2.0f * y * y - 2.0f * z * z) / c) *
               180.0f / kPi;
}

void BoneNode_c::GetLimits(int32 axis, float* min, float* max) { // 0x5D1CCC
    switch (axis) {
    case 0: *min = m_minLimit.x; *max = m_maxLimit.x; break;
    case 1: *min = m_minLimit.y; *max = m_maxLimit.y; break;
    case 2: *min = m_minLimit.z; *max = m_maxLimit.z; break;
    default: break;
    }
}

void BoneNode_c::SetLimits(int32 axis, float min, float max) { // 0x5D1D18
    switch (axis) {
    case 0: m_minLimit.x = min; m_maxLimit.x = max; break;
    case 1: m_minLimit.y = min; m_maxLimit.y = max; break;
    case 2: m_minLimit.z = min; m_maxLimit.z = max; break;
    default: break;
    }
}

void BoneNode_c::EulerToQuat(RwV3d* euler, RtQuat* quat) { // 0x5D1F70
    const float hx = euler->x * kPi * kDegToRad * 0.5f;
    const float hy = euler->y * kPi * kDegToRad * 0.5f;
    const float hz = euler->z * kPi * kDegToRad * 0.5f;
    const float cx = std::cos(hx), cy = std::cos(hy), cz = std::cos(hz);
    const float sx = std::sin(hx), sy = std::sin(hy), sz = std::sin(hz);
    const float qx = cy * cz * sx - sy * cx * sz;
    const float qy = cy * sx * sz + cx * cz * sy;
    const float qz = cy * cx * sz - sy * cz * sx;
    const float qw = sy * sx * sz + cy * cx * cz;
    // Divided by the squared length, not the length (quirk).
    const float len2 = qy * qy + qx * qx + qz * qz + qw * qw;
    quat->x = qx / len2;
    quat->y = qy / len2;
    quat->z = qz / len2;
    quat->w = qw / len2;
}

void BoneNode_c::Limit(float) { // 0x5D1D54, blend unused
    RwV3d euler;
    QuatToEuler(&m_keyFrameQuat, &euler);
    euler.x = ClampAxis(euler.x, m_minLimit.x, m_maxLimit.x);
    euler.y = ClampAxis(euler.y, m_minLimit.y, m_maxLimit.y);
    float minZ = m_minLimit.z, maxZ = m_maxLimit.z;
    if (m_boneTag == 5) {
        // Lookup compares the table tag as unsigned here
        // (ldrh, TERAMATI); same result for tag 5.
        const float poseZ = BoneNodeManager_c::ms_boneInfos[
                                GetIdFromBoneTag(5)]
                                .poseRots[2];
        const float factor =
            std::fmax(1.0f + std::fabs(euler.x) / -45.0f, 0.0f);
        minZ = poseZ + (minZ - poseZ) * factor;
        maxZ = poseZ + (maxZ - poseZ) * factor;
    }
    euler.z = ClampAxis(euler.z, minZ, maxZ);
    EulerToQuat(&euler, &m_keyFrameQuat);
}

float BoneNode_c::GetSpeed() { return m_speed; }       // 0x5D2080
void BoneNode_c::SetSpeed(float speed) { m_speed = speed; } // 0x5D2088

void BoneNode_c::CalcWldMat(RwMatrixTag* parentMat) { // 0x5D2090
    const float x = m_keyFrameQuat.x, y = m_keyFrameQuat.y;
    const float z = m_keyFrameQuat.z, w = m_keyFrameQuat.w;
    const float s = 2.0f / (y * y + x * x + z * z + w * w);
    const float xs = x * s, ys = y * s, zs = z * s;
    RwMatrixTag local;
    local.right = {1.0f - (y * ys + z * zs), x * ys + w * zs,
                   x * zs - w * ys};
    local.flags = 2;
    local.up = {x * ys - w * zs, 1.0f - (z * zs + x * xs),
                y * zs + w * xs};
    local.at = {x * zs + w * ys, y * zs - w * xs,
                1.0f - (x * xs + y * ys)};
    local.pos = m_keyFrameTrans;
    RwMatrixMultiply(&m_wldMat, &local, parentMat);
    for (ListItem_c* item = m_childList.m_head; item;
         item = item->m_next) {
        static_cast<BoneNode_c*>(item)->CalcWldMat(&m_wldMat);
    }
}

void BoneNode_c::BlendKeyframe(float blend) { // 0x5D219C
    if (blend >= 1.0f) {
        m_pAnimKeyFrame->q = m_keyFrameQuat;
        return;
    }
    if (!(blend > 0.0f)) // <= 0 or NaN (b.le, TERAMATI)
        return;
    RtQuat from = m_pAnimKeyFrame->q;
    RtQuat to = m_keyFrameQuat;
    RtQuatSlerpCache cache;
    RtQuatSetupSlerpCache(&from, &to, &cache);
    float wTo = blend, wFrom = 1.0f - blend;
    if (cache.flag == 0) {
        wTo = SinApprox(wTo * cache.theta);
        wFrom = SinApprox(wFrom * cache.theta);
    }
    RtQuat& q = m_pAnimKeyFrame->q;
    q.x = cache.q1.x * wFrom + cache.q2.x * wTo;
    q.y = cache.q1.y * wFrom + cache.q2.y * wTo;
    q.z = cache.q1.z * wFrom + cache.q2.z * wTo;
    q.w = cache.q2.w * wTo + cache.q1.w * wFrom;
}
