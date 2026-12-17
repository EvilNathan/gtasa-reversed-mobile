// UvAnimParam — see UvAnimParam.h. Reimplemented from the
// arm64 disassembly of the locked target at 0x25E568..0x25E7B0
// (RWMBR/SDK/plugin/uvanim/param.cpp, 6 ledger symbols).
// Status: reversed, NOT yet verified on device.

#include "UvAnimParam.h"

#include <cmath> // atan2f

// RwOpCombineType (bamatrix.h); values TERAMATI here (only 2,
// POSTCONCAT, is used), enumerator names INFERENSI. Declared
// locally as in RpUvAnim.cpp; Renderer/RwMatrix.h carries the
// same enum, so do not include it next to this TU.
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

// RenderWare externals (TERAMATI PLT calls from Apply and
// DataInitFromMatrix; same signatures in RpUvAnim.cpp and
// Renderer/RwMatrix.h).
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix); // 0x27E218
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix,
                               const RwV3d* translation,
                               RwOpCombineType combineOp);
                                                  // 0x27EC8C
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix,
                            const RwV3d* axis, float angle,
                            RwOpCombineType combineOp);
                                                  // 0x27E710

namespace {

// Float constants TERAMATI at 0x70C190 (pi), 0x70C0DC (180),
// 0x710AF8 (-180); the wrap bounds are -pi (0x710AEC),
// -2pi (0x710AF0) and +2pi (0x710AF4).
constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;

// Theta delta wrapped by +-2pi only when strictly outside
// [-pi, pi]; exactly +-pi and NaN pass through (TERAMATI
// fcmp/b.ge/b.le chain).
float ThetaDelta(float from, float to) {
    float delta = to - from;
    if (delta < -kPi)
        delta += kTwoPi;
    else if (delta > kPi)
        delta -= kTwoPi;
    return delta;
}

// Interp-frame param fields (data at +0x10).
float* InterpFields(void* frame) {
    return &static_cast<RpUVAnimInterpKeyFrame*>(frame)
                ->data.param.theta;
}
// Anim-frame param fields (data at +0x0C).
const float* AnimFields(const void* frame) {
    return &static_cast<const RpUVAnimKeyFrame*>(frame)
                ->data.param.theta;
}

} // namespace

void RpUVAnimParamKeyFrameApply(void* matrix, void* keyFrame) {
    auto* m = static_cast<RwMatrixTag*>(matrix);
    // Quirk (TERAMATI): read at the anim layout (data +0x0C)
    // although keyFrame is an interp frame (data +0x10), so
    // theta is the high half of keyFrame2 and the rest shift
    // by one float. See header.
    const RpUVAnimParamKeyFrameData& data =
        static_cast<RpUVAnimKeyFrame*>(keyFrame)->data.param;
    m->right = {data.s0, data.skew, 0.0f};
    m->up = {0.0f, data.s1, 0.0f};
    m->at = {0.0f, 0.0f, 0.0f}; // quirk: not identity (TERAMATI)
    m->pos = {data.x, data.y, 0.0f};
    // flags/pads untouched here.
    RwMatrixUpdate(m);
    RwMatrixTranslate(m, &rpUVAnimPivot, rwCOMBINEPOSTCONCAT);
    const RwV3d axis = {0.0f, 0.0f, 1.0f}; // 0x710AFC
    RwMatrixRotate(m, &axis, data.theta / kPi * 180.0f,
                   rwCOMBINEPOSTCONCAT);
    RwMatrixTranslate(m, &rpUVAnimInvPivot, rwCOMBINEPOSTCONCAT);
}

void RpUVAnimParamKeyFrameInterpolate(void* out, void* in1,
                                      void* in2, float time,
                                      void* /*customData*/) {
    const float time1 =
        static_cast<RpUVAnimKeyFrame*>(in1)->time;
    const float time2 =
        static_cast<RpUVAnimKeyFrame*>(in2)->time;
    // No clamp; equal times divide by zero (quirk, TERAMATI).
    const float alpha = (time - time1) / (time2 - time1);
    float* o = InterpFields(out);
    const float* a = AnimFields(in1);
    const float* b = AnimFields(in2);
    o[0] = a[0] + alpha * ThetaDelta(a[0], b[0]);
    for (int i = 1; i < 6; ++i)
        o[i] = a[i] + alpha * (b[i] - a[i]);
}

void RpUVAnimParamKeyFrameBlend(void* out, void* in1, void* in2,
                                float alpha) {
    float* o = InterpFields(out);
    const float* a = InterpFields(in1);
    const float* b = InterpFields(in2);
    o[0] = ThetaDelta(a[0], b[0]) * alpha + a[0];
    for (int i = 1; i < 6; ++i)
        o[i] = (b[i] - a[i]) * alpha + a[i];
}

// Both empty in the target (a bare ret, TERAMATI), unlike the
// linear counterparts.
void RpUVAnimParamKeyFrameMulRecip(void* /*out*/, void* /*in*/) {}

void RpUVAnimParamKeyFrameAdd(void* /*out*/, void* /*in1*/,
                              void* /*in2*/) {}

RpUVAnimParamKeyFrameData* RpUVAnimParamKeyFrameDataInitFromMatrix(
    RpUVAnimParamKeyFrameData* data, const RwMatrixTag* matrix) {
    RwMatrixTag copy = *matrix; // whole 0x40, flags/pads too
    data->theta = atan2f(-copy.up.x, copy.right.x);
    RwMatrixTranslate(&copy, &rpUVAnimPivot, rwCOMBINEPOSTCONCAT);
    const RwV3d axis = {0.0f, 0.0f, 1.0f}; // 0x710AFC
    RwMatrixRotate(&copy, &axis, data->theta / kPi * -180.0f,
                   rwCOMBINEPOSTCONCAT);
    RwMatrixTranslate(&copy, &rpUVAnimInvPivot,
                      rwCOMBINEPOSTCONCAT);
    data->s0 = copy.right.x;
    data->skew = copy.right.y;
    data->s1 = copy.up.y;
    data->x = copy.pos.x;
    data->y = copy.pos.y;
    return data;
}
