#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CVector2D — minimal, only what CRange2D needs. Layout from DWARF
// (Maths/Vector2D.h:15, size 0x8, x/y at 0/4; default ctor line 21,
// (float, float) ctor line 22). The rest of CVector2D is not reversed
// yet; grow when a later class needs it.
class CVector2D {
public:
    float x = 0.0f;
    float y = 0.0f;

    CVector2D() = default;
    CVector2D(float x_, float y_) : x(x_), y(y_) {}
};

VALIDATE_SIZE(CVector2D, 0x8);
VALIDATE_OFFSET(CVector2D, x, 0x0);
VALIDATE_OFFSET(CVector2D, y, 0x4);

// CRange2D — Core/Range2D.cpp in the original (DWARF decl Range2D.h:11,
// size 0x10, m_vec2DTopLeft at 0x0, m_vec2DBotRight at 0x8). No default
// ctor in DWARF. All 7 ledger symbols (ctor/dtor aliases counted
// separately) reimplemented in Range.cpp from the arm64 disassembly at
// 0x4F3918..0x4F39E4. Status: reversed, NOT yet verified on device.
class CRange2D {
public:
    // Private in the original (DWARF); public here like CVector so
    // VALIDATE_OFFSET can name them. Layout/mangling unaffected.
    CVector2D m_vec2DTopLeft;  // 0x00
    CVector2D m_vec2DBotRight; // 0x08

    CRange2D(CVector2D vec2DTopLeft, CVector2D vec2DBotRight);
    ~CRange2D();

    // No symbols in the original: inline in the header (INFERENSI from
    // DWARF decl lines 21-24 + absent ledger rows).
    void SetTopLeft(CVector2D vec) { m_vec2DTopLeft = vec; }
    CVector2D GetTopLeft() { return m_vec2DTopLeft; }
    void SetBotRight(CVector2D vec) { m_vec2DBotRight = vec; }
    CVector2D GetBotRight() { return m_vec2DBotRight; }

    // Strict on every side: a point exactly on an edge is out
    // (TERAMATI 0x4F3928: b.le / b.ge to the false path).
    bool IsInRange(CVector2D vec);
    // tl + (rand() % (int)fabs(br - tl)) per axis, x then y; see
    // Range.cpp for the truncation / zero-span quirks.
    CVector2D GetRandomPointInRange();
    void DebugShowRange(float, int32); // stub: single ret (0x4F39E4)
};

VALIDATE_SIZE(CRange2D, 0x10);
VALIDATE_OFFSET(CRange2D, m_vec2DTopLeft, 0x0);
VALIDATE_OFFSET(CRange2D, m_vec2DBotRight, 0x8);

// CRange3D — Core/Range3D.cpp in the original (DWARF decl Range3D.h:11,
// size 0x18, m_vecTopLeft at 0x0, m_vecBotRight at 0xC). Default ctor
// and dtor have no symbols (trivial; INFERENSI). All 5 ledger symbols
// reimplemented in Range.cpp from the arm64 disassembly at
// 0x4F39E8..0x4F3B00. Status: reversed, NOT yet verified on device.
class CRange3D {
public:
    CVector m_vecTopLeft;  // 0x00 (private in the original, see above)
    CVector m_vecBotRight; // 0x0C

    CRange3D() = default;
    CRange3D(CVector vecTopLeft, CVector vecBotRight);
    ~CRange3D() = default;

    void SetTopLeft(CVector vec) { m_vecTopLeft = vec; }
    CVector GetTopLeft() { return m_vecTopLeft; }
    void SetBotRight(CVector vec) { m_vecBotRight = vec; }
    CVector GetBotRight() { return m_vecBotRight; }

    bool IsInRange(CVector vec); // strict on every side (0x4F39F8)
    CVector GetRandomPointInRange();
    void DebugShowRange(int32); // stub: single ret (0x4F3B00)
};

VALIDATE_SIZE(CRange3D, 0x18);
VALIDATE_OFFSET(CRange3D, m_vecTopLeft, 0x0);
VALIDATE_OFFSET(CRange3D, m_vecBotRight, 0xC);
