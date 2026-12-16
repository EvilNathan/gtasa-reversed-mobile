#pragma once

#include "../../core/Types.h"
#include "../Maths/Matrix.h"

// CHandShaker — Core/Camera.cpp in the original (DWARF decl
// Core/Camera.h:1217, byte_size 0xA0; DWARF carries no members, so
// the layout below is TERAMATI from the three functions' accesses).
// All 3 ledger symbols reimplemented in HandShaker.cpp from the
// arm64 disassembly: Process 0x4B283C, SetDefaults 0x4C057C,
// Reset 0x4C0660. Status: reversed, NOT yet verified on device.
// Member names are INFERENSI from use (BELUM TERBUKTI); offsets and
// types are TERAMATI. Six of these sit in gHandShaker (0xBBA4F8,
// stride 0xA0 — TERAMATI in CCamera::ProcessShake).
//
// The original ctor (Camera.h:1232) has no symbol — inlined
// (DWARF); what it initialised is BELUM TERBUKTI. No ctor/dtor is
// declared here; the implicit ones only run CMatrix's (whose
// canonical header zero-initialises the matrix).
class CHandShaker {
public:
    float m_aAngle[3];     // 0x00 current shake angles
    float m_aLimit[3];     // 0x0C clamp bounds (+/-), factor divisor
    float m_aRandAmp[3];   // 0x18 random velocity amplitude per axis
    float m_aVelocity[3];  // 0x24
    float m_aScale[3];     // 0x30 factor multiplier moving outward
    float m_fField3C;      // 0x3C untouched by all 3 functions
    CMatrix m_matrix;      // 0x40 SetRotate(angle * arg) output
    float m_fFactorMin;    // 0x90 factor at angle 0
    float m_fFactorMax;    // 0x94 factor at |angle| == limit
    int32 m_nImpulseInterval; // 0x98 impulse rarity (see Process)
    float m_fImpulseAmp;   // 0x9C impulse velocity amplitude

    void Process(float arg); // 0x4B283C
    void SetDefaults();      // 0x4C057C
    void Reset();            // 0x4C0660
};

VALIDATE_SIZE(CHandShaker, 0xA0);
VALIDATE_OFFSET(CHandShaker, m_aAngle, 0x00);
VALIDATE_OFFSET(CHandShaker, m_aLimit, 0x0C);
VALIDATE_OFFSET(CHandShaker, m_aRandAmp, 0x18);
VALIDATE_OFFSET(CHandShaker, m_aVelocity, 0x24);
VALIDATE_OFFSET(CHandShaker, m_aScale, 0x30);
VALIDATE_OFFSET(CHandShaker, m_fField3C, 0x3C);
VALIDATE_OFFSET(CHandShaker, m_matrix, 0x40);
VALIDATE_OFFSET(CHandShaker, m_fFactorMin, 0x90);
VALIDATE_OFFSET(CHandShaker, m_fFactorMax, 0x94);
VALIDATE_OFFSET(CHandShaker, m_nImpulseInterval, 0x98);
VALIDATE_OFFSET(CHandShaker, m_fImpulseAmp, 0x9C);
