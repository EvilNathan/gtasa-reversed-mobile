#include "HandShaker.h"

#include <cmath>
#include <cstdlib>

#include "Timer.h"

// Reimplemented from arm64 disassembly of the locked target build:
//   Process     0x4B283C (816 bytes, tail-calls
//               CMatrix::SetRotate(float,float,float) 0x537AD8 on
//               the matrix at +0x40 via PLT 0x219CB0)
//   SetDefaults 0x4C057C (228 bytes)
//   Reset       0x4C0660 (140 bytes)
//
// Externals (TERAMATI): libc rand() via PLT 0x229460 (GOT 0x845AE0,
// R_AARCH64_JUMP_SLOT rand@LIBC) and CTimer::ms_fTimeStepNonClipped
// via GOT 0x851380 (R_AARCH64_GLOB_DAT, libGTASA+0xBDC584).
// Random draws are (float)rand() * 2^-31 (constant 0x70C0E0, bits
// 0x30000000), so in [0, 1) for a non-negative rand().
//
// Quirks kept:
// - The outward-scale test is the original branch shape, not the
//   tidy same-sign check: a NaN angle with velocity < 0 or NaN
//   still scales, as does angle < 0 with NaN velocity.
// - Velocity increments push back toward zero only when the angle
//   is strictly positive; angle 0 / negative / NaN all add.
// - The impulse gate truncates (rand & 0xFFFF) * 2^-16 * (n - 1)
//   to int and fires only on exactly 1, where n is the truncated
//   stepFactor * m_nImpulseInterval; n - 1 wraps as int32.
// - The step factor quantises the timestep: (float)(uint32)
//   (ms_fTimeStepNonClipped / 50 * 1000) / 33.333332f, with
//   fcvtzu saturation (NaN / negative -> 0).
// - Angle clamping sends a NaN angle to -limit (the b.ge test is
//   false for unordered), and +limit wins when limit is negative
//   enough that both tests could fire.
// - SetDefaults leaves +0x3C and the matrix untouched; Reset only
//   zeroes the angles and redraws the velocities.

namespace {

// (float)rand() * 2^-31, the draw used by all three functions.
float Rand01() {
    return static_cast<float>(std::rand()) * 0x1p-31f;
}

// fmadd amp, rand01, 0: single rounding, -0 product becomes +0.
float DrawVelocity(float amp) {
    return std::fmaf(amp, Rand01(), 0.0f);
}

// fcvtzu: truncate toward zero, NaN/negative -> 0, saturate high.
uint32 TruncToUint32(float v) {
    if (!(v > 0.0f))
        return 0;
    if (v >= 4294967296.0f)
        return 0xFFFFFFFFu;
    return static_cast<uint32>(v);
}

// fcvtzs: truncate toward zero, NaN -> 0, saturate both ends.
int32 TruncToInt32(float v) {
    if (std::isnan(v))
        return 0;
    if (v >= 2147483648.0f)
        return 2147483647;
    if (v <= -2147483648.0f)
        return -2147483647 - 1;
    return static_cast<int32>(v);
}

} // namespace

// 0x4C0660. Angles zeroed, velocities redrawn in axis order.
void CHandShaker::Reset() {
    m_aAngle[0] = 0.0f;
    m_aAngle[1] = 0.0f;
    m_aAngle[2] = 0.0f;
    for (int32 i = 0; i < 3; ++i)
        m_aVelocity[i] = DrawVelocity(m_aRandAmp[i]);
}

// 0x4C057C. Field values TERAMATI (immediates + .rodata q-loads at
// 0x74EED0/0x74EEE0); the velocity draw for axis 0 uses the
// just-stored 0.0002f constant directly in the original.
void CHandShaker::SetDefaults() {
    m_aAngle[0] = 0.0f;
    m_aAngle[1] = 0.0f;
    m_aAngle[2] = 0.0f;
    m_aLimit[0] = 0.02f;
    m_aLimit[1] = 0.02f;
    m_aLimit[2] = 0.01f;
    m_aRandAmp[0] = 0.0002f;
    m_aRandAmp[1] = 0.0002f;
    m_aRandAmp[2] = 0.0001f;
    m_aScale[0] = 1.3f;
    m_aScale[1] = 1.3f;
    m_aScale[2] = 1.4f;
    m_fFactorMin = 0.3f;
    m_fFactorMax = 1.0f;
    m_nImpulseInterval = 20;
    m_fImpulseAmp = 0.001f;
    for (int32 i = 0; i < 3; ++i)
        m_aVelocity[i] = DrawVelocity(m_aRandAmp[i]);
}

// 0x4B283C.
void CHandShaker::Process(float arg) {
    // Per-axis restoring factor: lerp min..max by |angle/limit|,
    // scaled up while moving away from zero.
    float factor[3];
    const float span = m_fFactorMax - m_fFactorMin;
    for (int32 i = 0; i < 3; ++i) {
        factor[i] = std::fmaf(span,
                              std::fabs(m_aAngle[i] / m_aLimit[i]),
                              m_fFactorMin);
        const bool outward =
            (m_aAngle[i] > 0.0f && m_aVelocity[i] > 0.0f) ||
            ((m_aAngle[i] < 0.0f || std::isnan(m_aAngle[i])) &&
             !(m_aVelocity[i] >= 0.0f));
        if (outward)
            factor[i] *= m_aScale[i];
    }

    // Random velocity kick, sign opposing a positive angle only.
    for (int32 i = 0; i < 3; ++i) {
        const float kick = factor[i] * DrawVelocity(m_aRandAmp[i]);
        m_aVelocity[i] += m_aAngle[i] > 0.0f ? -kick : kick;
    }

    // Quantised step factor from the unclipped timestep.
    const float stepMs =
        CTimer::ms_fTimeStepNonClipped / 50.0f * 1000.0f;
    const float stepFactor =
        static_cast<float>(TruncToUint32(stepMs)) / 33.333332f;
    const int32 impulseN = TruncToInt32(
        stepFactor * static_cast<float>(m_nImpulseInterval));

    // Rare impulse: one draw decides, three more shape it.
    const int32 impulseNm1 =
        static_cast<int32>(static_cast<uint32>(impulseN) - 1u);
    const float gate = static_cast<float>(std::rand() & 0xFFFF) *
                       0x1p-16f * static_cast<float>(impulseNm1);
    if (TruncToInt32(gate) == 1) {
        for (int32 i = 0; i < 3; ++i) {
            // fnmsub: amp - (2*amp) * rand01, single rounding.
            m_aVelocity[i] += std::fmaf(-(m_fImpulseAmp + m_fImpulseAmp),
                                        Rand01(), m_fImpulseAmp);
        }
    }

    // Integrate and clamp to +/- limit (NaN -> -limit, see above).
    for (int32 i = 0; i < 3; ++i) {
        float angle = std::fmaf(stepFactor, m_aVelocity[i], m_aAngle[i]);
        if (angle > m_aLimit[i])
            angle = m_aLimit[i];
        else if (!(angle >= -m_aLimit[i]))
            angle = -m_aLimit[i];
        m_aAngle[i] = angle;
    }

    m_matrix.SetRotate(m_aAngle[0] * arg, m_aAngle[1] * arg,
                       m_aAngle[2] * arg);
}
