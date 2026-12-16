#pragma once

#include "../Collision/ColModel.h" // CColTriangle (canonical)

// CSerializedColTriangle — original decl Collision/ColTriangle.h:120
// in the locked target build (libGTASA.so arm64, SHA-256
// 12527bfd...); Fixup defined in Core/FileLoader.cpp:1920.
// Layout below is DWARF byte_size/member offsets (TERAMATI).
// Status: reversed, NOT yet verified on device (see ledger).
//
// The on-disk/serialized form of CColTriangle: vertex indices are
// uint16 instead of int32, so one element is 8 bytes instead of
// CColTriangle's 0x10. Fixup expands an array of these into a
// freshly malloc'd CColTriangle array (see the .cpp for quirks).
class CSerializedColTriangle {
public:
    uint16 m_nIndex1;      // 0x00
    uint16 m_nIndex2;      // 0x02
    uint16 m_nIndex3;      // 0x04
    uint8 m_nSurfaceType;  // 0x06
    uint8 m_nLighting;     // 0x07

    // 0x4D1EF4. Static (DWARF: no this parameter, TERAMATI).
    // Returns a libc-malloc'd array of `num` CColTriangle the
    // caller owns; `fromArray` is neither modified nor freed.
    static CColTriangle* Fixup(CSerializedColTriangle* fromArray,
                               int num);
};

VALIDATE_SIZE(CSerializedColTriangle, 0x8);
VALIDATE_OFFSET(CSerializedColTriangle, m_nIndex1, 0x0);
VALIDATE_OFFSET(CSerializedColTriangle, m_nIndex2, 0x2);
VALIDATE_OFFSET(CSerializedColTriangle, m_nIndex3, 0x4);
VALIDATE_OFFSET(CSerializedColTriangle, m_nSurfaceType, 0x6);
VALIDATE_OFFSET(CSerializedColTriangle, m_nLighting, 0x7);
