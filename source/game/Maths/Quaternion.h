#pragma once

#include "../../core/Types.h"

// Minimal RenderWare types, layout from DWARF in the target build
// (bamatrix.h / batypes.h). Only what CQuaternion touches; grow when a
// later class needs more.
struct RwV3d {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

VALIDATE_SIZE(RwV3d, 0xC);
VALIDATE_OFFSET(RwV3d, x, 0x0);
VALIDATE_OFFSET(RwV3d, y, 0x4);
VALIDATE_OFFSET(RwV3d, z, 0x8);

struct RwMatrixTag {
    RwV3d right;   // 0x00
    uint32 flags;  // 0x0C
    RwV3d up;      // 0x10
    uint32 pad1;   // 0x1C
    RwV3d at;      // 0x20
    uint32 pad2;   // 0x2C
    RwV3d pos;     // 0x30
    uint32 pad3;   // 0x3C
};

VALIDATE_SIZE(RwMatrixTag, 0x40);
VALIDATE_OFFSET(RwMatrixTag, right, 0x0);
VALIDATE_OFFSET(RwMatrixTag, flags, 0xC);
VALIDATE_OFFSET(RwMatrixTag, up, 0x10);
VALIDATE_OFFSET(RwMatrixTag, at, 0x20);
VALIDATE_OFFSET(RwMatrixTag, pos, 0x30);

// CQuaternion — Maths/Quaternion.cpp in the original (DWARF decl
// Quaternion.h:25, size 0x10, members x/y/z/w at 0/4/8/0xC).
// All 9 symbols reimplemented in Quaternion.cpp from the arm64
// disassembly at 0x538680..0x538EC4. Status: reversed, NOT yet
// verified on device (see ledger).
//
// Sign convention is the original's, not Hamilton's: Multiply's
// w = a.x*b.x + a.y*b.y + a.z*b.z - a.w*b.w: multiplying by
// (0,0,0,1) negates w, by (0,0,0,-1) negates x/y/z (TERAMATI
// 0x538B80).
class CQuaternion {
public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    CQuaternion() = default;
    CQuaternion(float x_, float y_, float z_, float w_)
        : x(x_), y(y_), z(z_), w(w_) {}

    void Set(const RwMatrixTag& matrix);
    void Set(float a, float b, float c);       // Euler angles
    void Set(RwV3d* axis, float angle);        // axis assumed unit
    void Get(RwMatrixTag* matrix) const;
    void Get(float* a, float* b, float* c) const;  // Euler, [0, 2pi)
    void Get(RwV3d* axis, float* angle) const;
    void Multiply(const CQuaternion& a, const CQuaternion& b);
    void Slerp(const CQuaternion& a, const CQuaternion& b,
               float angle, float invSinAngle, float t);
    void Slerp(const CQuaternion& a, const CQuaternion& b, float t);
};

VALIDATE_SIZE(CQuaternion, 0x10);
VALIDATE_OFFSET(CQuaternion, x, 0x0);
VALIDATE_OFFSET(CQuaternion, y, 0x4);
VALIDATE_OFFSET(CQuaternion, z, 0x8);
VALIDATE_OFFSET(CQuaternion, w, 0xC);
