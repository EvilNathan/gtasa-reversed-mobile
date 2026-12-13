#pragma once

#include "../../core/Types.h"

// CGeneral — Core/General.cpp in the original (DWARF decl General.h,
// byte_size 0x01: empty class, all members static). All 7 symbols
// reimplemented in General.cpp from the arm64 disassembly at
// 0x4D6CE4..0x4D70FC. Status: reversed, NOT yet verified on device
// (see ledger).
class CGeneral {
public:
    static float GetAngleBetweenPoints(float x1, float y1,
                                       float x2, float y2);
    static float GetRadianAngleBetweenPoints(float x1, float y1,
                                             float x2, float y2);
    static float LimitAngle(float angle);
    static float LimitRadianAngle(float angle);
    static float GetATanOfXY(float x, float y);
    static uint16 GetNodeHeadingFromVector(float x, float y);
    static bool SolveQuadratic(float a, float b, float c,
                               float& out1, float& out2);
};

VALIDATE_SIZE(CGeneral, 0x1);
