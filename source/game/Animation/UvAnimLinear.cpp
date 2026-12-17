// UvAnimLinear — see UvAnimLinear.h. Reimplemented from the
// arm64 disassembly of the locked target at 0x25E2F4..0x25E534
// (RWMBR/SDK/plugin/uvanim/linear.cpp, 6 ledger symbols).
// Status: reversed, NOT yet verified on device.

#include "UvAnimLinear.h"

// Not-yet-reversed-in-this-TU RenderWare external (TERAMATI PLT
// tail call from Apply; also declared in RpUvAnim.cpp and
// Renderer/RwMatrix.h with the same signature).
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix); // 0x27E218

namespace {

// Interp-frame uv array (data at +0x10).
float* InterpUv(void* frame) {
    return static_cast<RpUVAnimInterpKeyFrame*>(frame)
        ->data.linear.uv;
}
// Anim-frame uv array (data at +0x0C).
float* AnimUv(void* frame) {
    return static_cast<RpUVAnimKeyFrame*>(frame)->data.linear.uv;
}

} // namespace

void RpUVAnimLinearKeyFrameApply(void* matrix, void* keyFrame) {
    auto* m = static_cast<RwMatrixTag*>(matrix);
    const float* uv = InterpUv(keyFrame);
    m->right = {uv[0], uv[1], 0.0f};
    m->up = {uv[2], uv[3], 0.0f};
    m->at = {0.0f, 0.0f, 0.0f}; // quirk: not identity (TERAMATI)
    m->pos = {uv[4], uv[5], 0.0f};
    // flags/pads untouched here; RwMatrixUpdate clears 0x20003.
    RwMatrixUpdate(m);
}

void RpUVAnimLinearKeyFrameInterpolate(void* out, void* in1,
                                       void* in2, float time,
                                       void* /*customData*/) {
    const float time1 =
        static_cast<RpUVAnimKeyFrame*>(in1)->time;
    const float time2 =
        static_cast<RpUVAnimKeyFrame*>(in2)->time;
    // No clamp; equal times divide by zero (quirk, TERAMATI).
    const float alpha = (time - time1) / (time2 - time1);
    float* o = InterpUv(out);
    const float* a = AnimUv(in1);
    const float* b = AnimUv(in2);
    for (int i = 0; i < 6; ++i)
        o[i] = a[i] + alpha * (b[i] - a[i]);
}

void RpUVAnimLinearKeyFrameBlend(void* out, void* in1, void* in2,
                                 float alpha) {
    float* o = InterpUv(out);
    const float* a = InterpUv(in1);
    const float* b = InterpUv(in2);
    for (int i = 0; i < 6; ++i)
        o[i] = a[i] + alpha * (b[i] - a[i]);
}

void RpUVAnimLinearKeyFrameMulRecip(void* out, void* in) {
    // Both frames read at the anim layout (data +0x0C) even
    // though the caller passes an interp frame as `in`; see the
    // header quirks. Reproduced exactly (TERAMATI).
    float* o = AnimUv(out);
    const float* i = AnimUv(in);
    const float det = i[0] * i[3] - i[1] * i[2];
    if (det != 0.0f) {
        const float recip = 1.0f / det;
        const float o0 = o[0], o1 = o[1], o2 = o[2], o3 = o[3];
        o[0] = (o0 * i[3] - o2 * i[1]) * recip;
        o[1] = (o1 * i[3] - o3 * i[1]) * recip;
        // Quirk: in.uv[2] in both terms of the second row.
        o[2] = -(o0 + o2) * i[2] * recip;
        o[3] = -(o1 + o3) * i[2] * recip;
    }
    o[4] -= i[4];
    o[5] -= i[5];
}

void RpUVAnimLinearKeyFrameAdd(void* out, void* in1, void* in2) {
    float* o = InterpUv(out);
    const float* a = InterpUv(in1);
    const float* b = InterpUv(in2);
    // Sequential field reads, as in the original: aliasing out
    // with an input corrupts later elements there too.
    o[0] = a[0] * b[0] + a[1] * b[2];
    o[1] = a[0] * b[1] + a[1] * b[3];
    o[2] = a[2] * b[0] + a[3] * b[2];
    o[3] = a[2] * b[1] + a[3] * b[3];
    o[4] = a[4] + b[4];
    o[5] = a[5] + b[5];
}

RpUVAnimLinearKeyFrameData* RpUVAnimLinearKeyFrameDataInitFromMatrix(
    RpUVAnimLinearKeyFrameData* data, const RwMatrixTag* matrix) {
    data->uv[0] = matrix->right.x;
    data->uv[1] = matrix->right.y;
    data->uv[2] = matrix->up.x;
    data->uv[3] = matrix->up.y;
    data->uv[4] = matrix->pos.x;
    data->uv[5] = matrix->pos.y;
    return data;
}
