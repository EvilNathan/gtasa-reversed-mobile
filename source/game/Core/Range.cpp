#include "Range.h"

#include <climits>
#include <cmath>
#include <cstdlib>

// Reimplemented from arm64 disassembly of the locked target build:
//   CRange2D ctor 0x4F3918, dtor 0x4F3924, IsInRange 0x4F3928,
//   GetRandomPointInRange 0x4F3968, DebugShowRange 0x4F39E4 (ret)
//   CRange3D ctor 0x4F39E8, IsInRange 0x4F39F8,
//   GetRandomPointInRange 0x4F3A50, DebugShowRange 0x4F3B00 (ret)
//
// GetRandomPointInRange calls libc rand() through the PLT at 0x229460
// (GOT slot 0x845AE0, R_AARCH64_JUMP_SLOT rand@LIBC — TERAMATI). No
// game global is touched directly; seeding (srand) happens elsewhere.
// Per axis, in x/y(/z) order: span = (int)fabs(botRight - topLeft)
// (fcvtzs: truncation toward zero, NaN -> 0, saturates at INT_MAX),
// offset = rand() % span (sdiv/msub), point = topLeft + (float)offset.
// Quirks kept: the fractional part of the span is lost, so offsets are
// whole numbers and the far edge is never reached; fabs makes a
// reversed range span positive while the base stays topLeft, so points
// can land outside it; span == 0 divides by zero in hardware, which
// yields quotient 0, so offset = rand() itself (huge), not a trap.

namespace {

// fcvtzs semantics for the span conversion.
int Span(float botRight, float topLeft) {
    const float span = std::fabs(botRight - topLeft);
    if (!(span < 2147483648.0f)) // NaN or >= 2^31
        return span != span ? 0 : INT_MAX;
    return static_cast<int>(span);
}

float RandomOffset(int span) {
    const int r = std::rand();
    return static_cast<float>(span != 0 ? r % span : r);
}

} // namespace

CRange2D::CRange2D(CVector2D vec2DTopLeft, CVector2D vec2DBotRight)
    : m_vec2DTopLeft(vec2DTopLeft), m_vec2DBotRight(vec2DBotRight) {}

CRange2D::~CRange2D() {}

bool CRange2D::IsInRange(CVector2D vec) {
    return vec.x > m_vec2DTopLeft.x && vec.x < m_vec2DBotRight.x &&
           vec.y > m_vec2DTopLeft.y && vec.y < m_vec2DBotRight.y;
}

CVector2D CRange2D::GetRandomPointInRange() {
    const int spanX = Span(m_vec2DBotRight.x, m_vec2DTopLeft.x);
    const int spanY = Span(m_vec2DBotRight.y, m_vec2DTopLeft.y);
    CVector2D point;
    point.x = m_vec2DTopLeft.x + RandomOffset(spanX);
    point.y = m_vec2DTopLeft.y + RandomOffset(spanY);
    return point;
}

void CRange2D::DebugShowRange(float, int32) {}

CRange3D::CRange3D(CVector vecTopLeft, CVector vecBotRight)
    : m_vecTopLeft(vecTopLeft), m_vecBotRight(vecBotRight) {}

bool CRange3D::IsInRange(CVector vec) {
    return vec.x > m_vecTopLeft.x && vec.x < m_vecBotRight.x &&
           vec.y > m_vecTopLeft.y && vec.y < m_vecBotRight.y &&
           vec.z > m_vecTopLeft.z && vec.z < m_vecBotRight.z;
}

CVector CRange3D::GetRandomPointInRange() {
    const int spanX = Span(m_vecBotRight.x, m_vecTopLeft.x);
    const int spanY = Span(m_vecBotRight.y, m_vecTopLeft.y);
    const int spanZ = Span(m_vecBotRight.z, m_vecTopLeft.z);
    CVector point;
    point.x = m_vecTopLeft.x + RandomOffset(spanX);
    point.y = m_vecTopLeft.y + RandomOffset(spanY);
    point.z = m_vecTopLeft.z + RandomOffset(spanZ);
    return point;
}

void CRange3D::DebugShowRange(int32) {}
