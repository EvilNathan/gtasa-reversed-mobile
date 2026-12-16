#include "FxPrtMult.h"

// FxPrtMult_c bodies (Effects/fxUtils.cpp), reimplemented
// from the arm64 disassembly of the locked target build.
// Status: reversed, NOT verified on device. No external
// calls: all three bodies are plain float stores (TERAMATI).

// 0x440748 (C1/C2): fmov v0.4s,#1.0 stored over m_red..
// m_alpha, then 0x3F8000003F800000 over m_size/m_rot and
// 0x3F800000 over m_life — every multiplier starts at 1.0f.
FxPrtMult_c::FxPrtMult_c()
    : m_red(1.0f), m_green(1.0f), m_blue(1.0f), m_alpha(1.0f),
      m_size(1.0f), m_rot(1.0f), m_life(1.0f) {}

// 0x440764 (C1/C2): stp s0,s1 / s2,s3 / s4,s5, str s6 —
// arguments stored in member order, unchecked.
FxPrtMult_c::FxPrtMult_c(float red, float green, float blue,
                         float alpha, float size, float rot,
                         float life)
    : m_red(red), m_green(green), m_blue(blue), m_alpha(alpha),
      m_size(size), m_rot(rot), m_life(life) {}

// 0x440778: byte-identical to the 7-float ctor body; plain
// stores, no clamping or validation (quirk preserved).
void FxPrtMult_c::SetUp(float red, float green, float blue,
                        float alpha, float size, float rot,
                        float life) {
    m_red = red;
    m_green = green;
    m_blue = blue;
    m_alpha = alpha;
    m_size = size;
    m_rot = rot;
    m_life = life;
}
