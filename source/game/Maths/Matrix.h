#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "Quaternion.h"

class CMatrix;

// RenderWare matrix functions used by CMatrix (defined in the game
// binary at 0x27E218 / 0x27F220, DWARF bamatrix.cpp; declared here,
// not reimplemented — that is RenderWare scope, not CMatrix).
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix);
int32 RwMatrixDestroy(RwMatrixTag* matrix);  // RwBool

// CMatrixSerialize — Maths/matrix.h:25 in the original, size 0x48
// (DWARF): same 16 floats as CMatrix, then a 32-bit fake pointer and
// a bool. Its own operator=(CMatrix) at 0x537304 is implemented in
// Maths.cpp (Maths batch); see the quirk note there.
struct CMatrixSerialize {
    float xx = 0.0f, yx = 0.0f, zx = 0.0f, wx = 0.0f;  // 0x00
    float xy = 0.0f, yy = 0.0f, zy = 0.0f, wy = 0.0f;  // 0x10
    float xz = 0.0f, yz = 0.0f, zz = 0.0f, wz = 0.0f;  // 0x20
    float tx = 0.0f, ty = 0.0f, tz = 0.0f, tw = 0.0f;  // 0x30
    uint32 m_pRwMat = 0;  // 0x40, DWARF type fakePtr (uint32)
    bool m_owner = false; // 0x44

    CMatrixSerialize& operator=(const CMatrix& other);  // 0x537304
};

VALIDATE_SIZE(CMatrixSerialize, 0x48);
VALIDATE_OFFSET(CMatrixSerialize, tx, 0x30);
VALIDATE_OFFSET(CMatrixSerialize, m_pRwMat, 0x40);
VALIDATE_OFFSET(CMatrixSerialize, m_owner, 0x44);

// CMatrix — Maths/Matrix.cpp + Maths/EulerAng.cpp in the original
// (DWARF decl matrix.h:43, size 0x50). All 43 ledger rows (incl.
// C1/C2 ctor/dtor aliases at the same addresses) reimplemented in
// Matrix.cpp from the arm64 disassembly at 0x536C7C..0x5382A8.
// Status: reversed, NOT yet verified on device (see ledger).
//
// Layout note (TERAMATI): the three basis vectors are the columns
// (xx,yx,zx), (xy,yy,zy), (xz,yz,zz); FromMultiply computes
// x' = tx + xx*vx + xy*vy + xz*vz etc. pad1..pad4 sit where
// RwMatrixTag keeps flags/pads, so the first 0x40 bytes overlay an
// RwMatrixTag except those four slots are never copied to/from RW.
//
// The default ctor has no symbol in the binary (inlined in the
// original, DWARF decl matrix.h:67); the one below zero-initialises,
// which also means pad1..pad4 start at 0 where the original RwMatrix
// ctor left them uninitialised (BELUM TERBUKTI what the inlined
// default ctor did). No other function reads the pads except the
// 0x40-byte copies (copy ctor/operator=/CopyOnlyMatrix).
class CMatrix {
public:
    float xx = 0.0f, yx = 0.0f, zx = 0.0f, pad1 = 0.0f;  // 0x00
    float xy = 0.0f, yy = 0.0f, zy = 0.0f, pad2 = 0.0f;  // 0x10
    float xz = 0.0f, yz = 0.0f, zz = 0.0f, pad3 = 0.0f;  // 0x20
    float tx = 0.0f, ty = 0.0f, tz = 0.0f, pad4 = 0.0f;  // 0x30
    RwMatrixTag* m_pRwMat = nullptr;  // 0x40
    uint32 m_owner = 0;               // 0x48 (DWARF: uint32, not bool)

    CMatrix() = default;
    CMatrix(const CMatrix& other);             // 0x537194
    CMatrix(const CMatrixSerialize& other);    // 0x53724C
    CMatrix(RwMatrixTag* matrix, bool owner);  // 0x53731C
    ~CMatrix();                                // 0x537438

    CMatrix& operator=(const CMatrix& other);            // 0x5371B0
    CMatrix& operator=(const CMatrixSerialize& other);   // 0x537268
    CMatrix& operator+=(const CMatrix& other);           // 0x537714

    void Attach(RwMatrixTag* matrix, bool owner);    // 0x53738C
    void AttachRW(RwMatrixTag* matrix, bool owner);  // 0x5374B8
    void Detach();                                   // 0x5375F0
    void Update();                                   // 0x537450, no null check
    void UpdateRW() const;                           // 0x53757C
    void UpdateMatrix(RwMatrixTag* matrix);          // 0x537624
    void UpdateRwMatrix(RwMatrixTag* matrix) const;  // 0x537688
    RwMatrixTag* CopyToRwMatrix(RwMatrixTag* matrix) const;  // 0x538248
    void CopyOnlyMatrix(const CMatrix& other);       // 0x5376F0

    void SetUnity();            // 0x5377C8
    void ResetOrientation();    // 0x5377F4
    void SetScale(float scale);                          // 0x537818
    void SetScale(float x, float y, float z);            // 0x537840
    void SetTranslate(float x, float y, float z);        // 0x537868
    void SetTranslateOnly(float x, float y, float z);    // 0x537894
    void SetRotateXOnly(float angle);  // 0x5378A0, keeps translation
    void SetRotateYOnly(float angle);  // 0x5378F8
    void SetRotateZOnly(float angle);  // 0x537958
    void SetRotateX(float angle);      // 0x5379B0, zeroes translation
    void SetRotateY(float angle);      // 0x537A10
    void SetRotateZ(float angle);      // 0x537A78
    void SetRotate(float x, float y, float z);        // 0x537AD8
    void SetRotate(const CQuaternion& quat);          // 0x537BB0, keeps t
    void RotateX(float angle);  // 0x537C38, see quirk note in .cpp
    void RotateY(float angle);  // 0x537CD0
    void RotateZ(float angle);  // 0x537D88
    void Rotate(float x, float y, float z);  // 0x537E20
    void Reorthogonalise();                  // 0x537FA8
    void ForceUpVector(CVector up);          // 0x538060
    void CheckIntegrity();                   // 0x5380B4, empty in original

    // EulerAng.cpp. order is the Shoemake bit packing: bit0 swap
    // first/third angle, bit1 repeat axis, bit2 parity, bits3-4
    // first axis (tables at 0x754BE8 in the original .rodata).
    void ConvertToEulerAngles(float& a, float& b, float& c, int order);   // 0x536C7C
    void ConvertFromEulerAngles(float a, float b, float c, int order);    // 0x536EE8
};

VALIDATE_SIZE(CMatrix, 0x50);
VALIDATE_OFFSET(CMatrix, xx, 0x0);
VALIDATE_OFFSET(CMatrix, xy, 0x10);
VALIDATE_OFFSET(CMatrix, xz, 0x20);
VALIDATE_OFFSET(CMatrix, tx, 0x30);
VALIDATE_OFFSET(CMatrix, m_pRwMat, 0x40);
VALIDATE_OFFSET(CMatrix, m_owner, 0x48);

// Free functions from Maths/Matrix.cpp in the original, implemented
// in Maths.cpp (Maths batch). Status: reversed, NOT yet verified.
CMatrix Invert(const CMatrix& matrix);                 // 0x5380B8
CMatrix& Invert(const CMatrix& matrix, CMatrix& out);  // 0x538150

// CCompressedMatrixNotAligned — Maths/Matrix.h:274 in the original,
// size 0x14 (DWARF): position as floats, then the right/up basis
// columns as int8 scaled by 127 (constant at 0x70C0D0 in the
// original .rodata). The at column is rebuilt by cross product on
// decompress. Implemented in Maths.cpp.
class CCompressedMatrixNotAligned {
public:
    float CoorX = 0.0f;  // 0x00
    float CoorY = 0.0f;  // 0x04
    float CoorZ = 0.0f;  // 0x08
    int8 Matrix_xx = 0;  // 0x0C
    int8 Matrix_yx = 0;  // 0x0D
    int8 Matrix_zx = 0;  // 0x0E
    int8 Matrix_xy = 0;  // 0x0F
    int8 Matrix_yy = 0;  // 0x10
    int8 Matrix_zy = 0;  // 0x11
    // 0x12..0x13 tail padding (sizeof 0x14, align 4)

    void DecompressIntoFullMatrix(CMatrix& out);    // 0x538494
    void CompressFromFullMatrix(CMatrix& matrix);   // 0x5385FC, non-const in original
};

VALIDATE_SIZE(CCompressedMatrixNotAligned, 0x14);
VALIDATE_OFFSET(CCompressedMatrixNotAligned, CoorX, 0x0);
VALIDATE_OFFSET(CCompressedMatrixNotAligned, CoorZ, 0x8);
VALIDATE_OFFSET(CCompressedMatrixNotAligned, Matrix_xx, 0xC);
VALIDATE_OFFSET(CCompressedMatrixNotAligned, Matrix_zy, 0x11);
