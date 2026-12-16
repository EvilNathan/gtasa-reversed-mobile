#pragma once

#include "../Animation/AnimBlendSequence.h" // CompressedVector/CompressedFloat
#include "../Collision/ColModel.h"          // CColTrianglePlane

// CSerializedColTrianglePlane — on-disk form of CColTrianglePlane,
// original decl Collision/ColTriangle.h:130, body in
// Core/FileLoader.cpp (ledger). Layout DWARF byte_size/member
// offsets of the locked target (TERAMATI), size 0x0A: compressed
// normal (3x int16), compressed offset (int16), principal axis,
// 1 tail-padding byte. Status: reversed, NOT yet verified on
// device (see ledger).
//
// Only Fixup (0x4D2780) is reversed here. The empty
// SwapEndianness<CSerializedColTrianglePlane> instantiation
// (0x4D1EE8, single ret, TERAMATI) is a separate ledger symbol
// and is NOT implemented in this batch.
class CSerializedColTrianglePlane {
public:
    CompressedVector m_compressedNormal;       // 0x00
    CompressedFloat m_compressedNormalOffset;  // 0x06
    uint8 m_nPrincipalAxis;                    // 0x08

    // Allocates count CColTrianglePlane (0x14 each) with malloc
    // and converts each serialized plane into it; returns the
    // allocation (DWARF return type CColTrianglePlane*, static:
    // no this parameter, TERAMATI). Normal xyz are scaled by
    // 1/4096, but the offset int16 is stored as a plain float
    // WITHOUT scaling (no fmul before the store at +0x0C,
    // TERAMATI 0x4D27FC..0x4D2808) — quirk kept as-is.
    // malloc is called even for count < 1 (size is the
    // sign-extended count * 0x14, so a negative count requests a
    // huge block) and its result is never null-checked; the
    // destination tail padding (0x11..0x13) stays uninitialised.
    static CColTrianglePlane* Fixup(CSerializedColTrianglePlane* planes,
                                    int count);  // 0x4D2780
};

VALIDATE_SIZE(CSerializedColTrianglePlane, 0x0A);
VALIDATE_OFFSET(CSerializedColTrianglePlane, m_compressedNormal, 0x0);
VALIDATE_OFFSET(CSerializedColTrianglePlane, m_compressedNormalOffset, 0x6);
VALIDATE_OFFSET(CSerializedColTrianglePlane, m_nPrincipalAxis, 0x8);
