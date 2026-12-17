// StdKeyHAnim — see StdKeyHAnim.h. Reimplemented from the arm64
// disassembly of the locked target at 0x256440..0x2570B4
// (RWMBR/SDK/plugin/hanim/stdkey_hanim.cpp, 8 ledger symbols).
// Status: reversed, NOT yet verified on device.
//
// Blend/Interpolate slerp: the original inlines acosf/sinf
// polynomials (with _rwSqrtf calls); libm acosf/sinf here are
// mathematically equivalent but not bit-identical (INFERENSI
// source-level form). Dot >= 0.999f (constant @ 0x7109EC,
// TERAMATI) falls back to plain lerp weights. The inlined acos
// clamps |dot| >= 1 to 0/pi, mirrored by the fminf below
// (dot is non-negative after the in-place negation).
//
// Stream format per keyframe (36 bytes, TERAMATI): time, q, t
// as reals, then prevFrame as an int32. Read divides that int32
// by 36 (the 32-bit file frame size) to get the frame index,
// but Write stores the raw 64-bit byte difference
// prevFrame - pFrames (multiples of 0x30) truncated to int32 —
// the asymmetry is in the original and preserved (quirk).
//
// MulRecip with |in.q|^2 <= 0: the original multiplies by
// uninitialised registers (TERAMATI branch skips the recip
// computation); a zero recip is used here instead (deviation,
// only reachable for a zero quaternion).

#include "StdKeyHAnim.h"

#include <cmath>

// Not-yet-reversed RenderWare externals (TERAMATI PLT calls;
// unmapped in the ledger).
RwStream* RwStreamReadReal(RwStream* stream, float* data,
                           uint32 length);
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);
RwStream* RwStreamWriteReal(RwStream* stream, const float* data,
                            uint32 length);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length);

namespace {

// Hamilton product, same convention as CQuaternion::Multiply
// (TERAMATI Add @0x256FB8 fnmsub chain; device A/B round 1:
// identity Add gave w=+4 original vs -4 here before this fix).
RtQuat QuatMul(const RtQuat& a, const RtQuat& b) {
    return {a.y * b.z - a.z * b.y + a.w * b.x + a.x * b.w,
            a.z * b.x - a.x * b.z + a.w * b.y + a.y * b.w,
            a.x * b.y - a.y * b.x + a.w * b.z + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

// Shared Blend/Interpolate body: translation lerp + quat slerp.
// in2's quaternion is negated in place on negative dot (quirk).
void Slerp(RpHAnimInterpFrame* out, const RtQuat& q1, RwV3d t1,
           RpHAnimInterpFrame* in2, float alpha) {
    out->t = {t1.x + alpha * (in2->t.x - t1.x),
              t1.y + alpha * (in2->t.y - t1.y),
              t1.z + alpha * (in2->t.z - t1.z)};

    float dot = q1.x * in2->q.x + q1.y * in2->q.y +
                q1.z * in2->q.z + q1.w * in2->q.w;
    if (dot < 0.0f) {
        dot = -dot;
        in2->q = {-in2->q.x, -in2->q.y, -in2->q.z, -in2->q.w};
    }

    float w1 = 1.0f - alpha;
    float w2 = alpha;
    if (dot < 0.999f) {
        const float theta = std::acos(std::fmin(dot, 1.0f));
        const float invSin = 1.0f / std::sin(theta);
        w1 = std::sin(w1 * theta) * invSin;
        w2 = std::sin(w2 * theta) * invSin;
    }
    out->q = {w1 * q1.x + w2 * in2->q.x, w1 * q1.y + w2 * in2->q.y,
              w1 * q1.z + w2 * in2->q.z, w1 * q1.w + w2 * in2->q.w};
}

} // namespace

void RpHAnimKeyFrameApply(void* matrix, void* keyFrame) {
    auto* m = static_cast<RwMatrixTag*>(matrix);
    const RtQuat q = static_cast<RpHAnimInterpFrame*>(keyFrame)->q;
    const RwV3d t = static_cast<RpHAnimInterpFrame*>(keyFrame)->t;

    const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
    m->right = {1.0f - 2.0f * (yy + zz), 2.0f * (q.x * q.y + q.z * q.w),
                2.0f * (q.x * q.z - q.y * q.w)};
    m->flags = 3;
    m->up = {2.0f * (q.x * q.y - q.z * q.w), 1.0f - 2.0f * (xx + zz),
             2.0f * (q.y * q.z + q.x * q.w)};
    m->at = {2.0f * (q.x * q.z + q.y * q.w),
             2.0f * (q.y * q.z - q.x * q.w), 1.0f - 2.0f * (xx + yy)};
    m->pos = t;
    // pad1/pad2/pad3 untouched, as in the original (TERAMATI).
}

void RpHAnimKeyFrameInterpolate(void* out, void* in1, void* in2,
                                float time, void* /*customData*/) {
    auto* frame1 = static_cast<RpHAnimKeyFrame*>(in1);
    auto* frame2 = static_cast<RpHAnimKeyFrame*>(in2);
    // No clamp; equal times divide by zero (quirk, TERAMATI).
    const float alpha =
        (time - frame1->time) / (frame2->time - frame1->time);
    // in2 viewed as interp frame: same q/t offsets, and the
    // in-place negation writes through to the keyframe.
    Slerp(static_cast<RpHAnimInterpFrame*>(out), frame1->q, frame1->t,
          reinterpret_cast<RpHAnimInterpFrame*>(frame2), alpha);
}

void RpHAnimKeyFrameBlend(void* out, void* in1, void* in2,
                          float alpha) {
    auto* frame1 = static_cast<RpHAnimInterpFrame*>(in1);
    Slerp(static_cast<RpHAnimInterpFrame*>(out), frame1->q, frame1->t,
          static_cast<RpHAnimInterpFrame*>(in2), alpha);
}

void* RpHAnimKeyFrameStreamRead(RwStream* stream,
                                RtAnimAnimation* animation) {
    auto* frames = static_cast<RpHAnimKeyFrame*>(animation->pFrames);
    for (int32 i = 0; i < animation->numFrames; ++i) {
        RpHAnimKeyFrame& frame = frames[i];
        if (!RwStreamReadReal(stream, &frame.time, 4) ||
            !RwStreamReadReal(stream, &frame.q.x, 0x1C))
            return nullptr;
        int32 prevOffset = 0;
        if (!RwStreamReadInt32(stream, &prevOffset, 4))
            return nullptr;
        frame.prevFrame = frames + prevOffset / 36;
    }
    return animation;
}

void* RpHAnimKeyFrameStreamWrite(const RtAnimAnimation* animation,
                                 RwStream* stream) {
    const auto* frames =
        static_cast<const RpHAnimKeyFrame*>(animation->pFrames);
    for (int32 i = 0; i < animation->numFrames; ++i) {
        const RpHAnimKeyFrame& frame = frames[i];
        if (!RwStreamWriteReal(stream, &frame.time, 0x20))
            return nullptr;
        // Raw byte difference, not divided by 36 (quirk, see top).
        const int32 prevOffset = static_cast<int32>(
            reinterpret_cast<const char*>(frame.prevFrame) -
            reinterpret_cast<const char*>(frames));
        if (!RwStreamWriteInt32(stream, &prevOffset, 4))
            return nullptr;
    }
    return reinterpret_cast<void*>(static_cast<uintptr_t>(1));
}

int32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation) {
    return animation->numFrames * 36;
}

void RpHAnimKeyFrameMulRecip(void* out, void* in) {
    auto* outFrame = static_cast<RpHAnimInterpFrame*>(out);
    const auto* inFrame = static_cast<const RpHAnimInterpFrame*>(in);
    const RtQuat q = inFrame->q;
    const float mag2 = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    RtQuat recip{0.0f, 0.0f, 0.0f, 0.0f};
    if (mag2 > 0.0f) {
        const float inv = 1.0f / mag2;
        recip = {-q.x * inv, -q.y * inv, -q.z * inv, q.w * inv};
    }
    // TERAMATI @0x256EFC: recip(in) * out, not out * recip(in).
    outFrame->q = QuatMul(recip, outFrame->q);
    outFrame->t = {outFrame->t.x - inFrame->t.x,
                   outFrame->t.y - inFrame->t.y,
                   outFrame->t.z - inFrame->t.z};
}

void RpHAnimKeyFrameAdd(void* out, void* in1, void* in2) {
    auto* outFrame = static_cast<RpHAnimInterpFrame*>(out);
    const auto* frame1 = static_cast<const RpHAnimInterpFrame*>(in1);
    const auto* frame2 = static_cast<const RpHAnimInterpFrame*>(in2);
    // Locals first: the original reloads inputs after partial
    // stores, so out aliasing in1/in2 corrupts there (quirk not
    // preserved; no known caller aliases).
    const RtQuat q = QuatMul(frame1->q, frame2->q);
    const RwV3d t = {frame1->t.x + frame2->t.x,
                     frame1->t.y + frame2->t.y,
                     frame1->t.z + frame2->t.z};
    outFrame->q = q;
    outFrame->t = t;
}
