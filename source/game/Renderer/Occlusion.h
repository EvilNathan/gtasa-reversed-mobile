#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// COcclusion / COccluder / CActiveOccluder / COcclusionLine —
// Renderer/occlusion.cpp in the original (DWARF occlusion.h).
// All 5 COcclusion ledger symbols reimplemented in Occlusion.cpp
// from the arm64 disassembly at 0x6D2FF0..0x6D5970 of the locked
// target build (SHA-256 12527bfd...). Layout/statics from DWARF.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// COccluder (3 ledger rows) and CActiveOccluder (2 ledger rows)
// are separate classes/batches: only their layouts and the
// declarations COcclusion calls are here, NOT their bodies.
// The free helpers in the same TU (CalcScreenCoors x2,
// DoesInfiniteLineCrossFiniteLine, DoesInfiniteLineTouchScreen,
// IsPointInsideLine) are likewise not defined here; none of the
// 5 COcclusion bodies calls them (TERAMATI from PLT/GOT).
//
// NOTE (integration/dedupe, coordinator): Core/Entity.cpp defines
// a partial COcclusion (NumActiveOccluders + char aActiveOccluders[])
// and Core/FileLoader.cpp, Core/Renderer.cpp, Core/Game.cpp and
// Control/CarGenerator.cpp reach these symbols through
// asm-labelled aliases. This header supersedes those; including
// it next to them will need dedupe. tests/collision_stubs.cpp
// weak-stubs all 5 symbols plus aActiveOccluders/
// NumActiveOccluders; the strong definitions here win.

// COcclusionLine — DWARF occlusion.h:73, byte_size 0x14 (TERAMATI).
// A 2D screen-space edge: point Base, direction Delta (not
// normalised by COcclusion; length folded into Length by
// COccluder::ProcessLineSegment, BELUM TERBUKTI here).
struct COcclusionLine {
    float BaseX;  // 0x00
    float BaseY;  // 0x04
    float DeltaX; // 0x08
    float DeltaY; // 0x0C
    float Length; // 0x10
};
VALIDATE_SIZE(COcclusionLine, 0x14);
VALIDATE_OFFSET(COcclusionLine, BaseX, 0x0);
VALIDATE_OFFSET(COcclusionLine, BaseY, 0x4);
VALIDATE_OFFSET(COcclusionLine, DeltaX, 0x8);
VALIDATE_OFFSET(COcclusionLine, DeltaY, 0xC);
VALIDATE_OFFSET(COcclusionLine, Length, 0x10);

// CActiveOccluder — DWARF occlusion.h:83, byte_size 0xAC (TERAMATI).
class CActiveOccluder {
public:
    COcclusionLine Lines[6]; // 0x00
    int16 DistToCam;         // 0x78
    int8 LinesUsed;          // 0x7A
    int8 FacesUsed;          // 0x7B
    CVector FaceNormals[3];  // 0x7C
    float FaceOffset[3];     // 0xA0

    // Declared from DWARF only; separate class/batch, not
    // defined in this TU (see above).
    bool IsPointWithinOcclusionArea(float x, float y, float z); // 0x6D4A78
    bool IsPointBehindOccluder(CVector pos, float radius);      // 0x6D4AD4
};
VALIDATE_SIZE(CActiveOccluder, 0xAC);
VALIDATE_OFFSET(CActiveOccluder, Lines, 0x0);
VALIDATE_OFFSET(CActiveOccluder, DistToCam, 0x78);
VALIDATE_OFFSET(CActiveOccluder, LinesUsed, 0x7A);
VALIDATE_OFFSET(CActiveOccluder, FacesUsed, 0x7B);
VALIDATE_OFFSET(CActiveOccluder, FaceNormals, 0x7C);
VALIDATE_OFFSET(CActiveOccluder, FaceOffset, 0xA0);

// COccluder — DWARF occlusion.h:24, byte_size 0x12 (TERAMATI).
// Centre/dimension fields are fixed point x4: AddOne stores
// trunc(centre * 4) and trunc(|dim|) * 4, ProcessBeforeRendering
// reads them back * 0.25f (TERAMATI). Rotations are bytes of
// turns/256 (AddOne: degrees -> rad -> * 256/(2*pi), truncated).
class COccluder {
public:
    int16 iCenterX; // 0x00
    int16 iCenterY; // 0x02
    int16 iCenterZ; // 0x04
    int16 iLength;  // 0x06
    int16 iWidth;   // 0x08
    int16 iHeight;  // 0x0A
    uint8 iRotZ;    // 0x0C
    uint8 iRotY;    // 0x0D
    uint8 iRotX;    // 0x0E
    // 0x0F is padding (no DWARF member).
    int16 NextInList : 15; // 0x10 bits 0..14, signed
    int16 bDontStream : 1; // 0x10 bit 15, signed

    // Declared from DWARF only; separate class/batch, not
    // defined in this TU. ProcessOneOccluder is the external
    // COcclusion::ProcessBeforeRendering calls. The DWARF
    // getters/setters (GetCenterX.., SetCenterX.., GetLength..,
    // occlusion.h:41..) have no symbols in the target (inlined
    // in the original) and are not declared here.
    bool ProcessOneOccluder(CActiveOccluder* active); // 0x6D37FC
    bool ProcessLineSegment(int32 a, int32 b,
                            CActiveOccluder* active); // 0x6D4658
    bool NearCamera();                                // 0x6D3754
};
VALIDATE_SIZE(COccluder, 0x12);
VALIDATE_OFFSET(COccluder, iCenterX, 0x0);
VALIDATE_OFFSET(COccluder, iCenterY, 0x2);
VALIDATE_OFFSET(COccluder, iCenterZ, 0x4);
VALIDATE_OFFSET(COccluder, iLength, 0x6);
VALIDATE_OFFSET(COccluder, iWidth, 0x8);
VALIDATE_OFFSET(COccluder, iHeight, 0xA);
VALIDATE_OFFSET(COccluder, iRotZ, 0xC);
VALIDATE_OFFSET(COccluder, iRotY, 0xD);
VALIDATE_OFFSET(COccluder, iRotX, 0xE);

// COcclusion — DWARF occlusion.h:105, byte_size 1, all-static
// (TERAMATI). List heads are int16 indices into aOccluders,
// -1 = empty (initial .data values TERAMATI).
class COcclusion {
public:
    static COccluder aOccluders[1000];            // 0xCE3EE8
    static int32 NumOccludersOnMap;               // 0xCE8538
    static COccluder aInteriorOccluders[40];      // 0xCE853C
    static int32 NumInteriorOccludersOnMap;       // 0xCE880C
    static CActiveOccluder aActiveOccluders[28];  // 0xCE8810
    static int32 NumActiveOccluders;              // 0xCE9AE0
    static bool bRenderShadows;                   // 0xCE9AE4
    static int16 FarAwayList;                     // 0x88EB6C, init -1
    static int16 NearbyList;                      // 0x88EB6E, init -1
    static int16 ListWalkThroughFA;               // 0x88EB70, init -1
    static int16 PreviousListWalkThroughFA;       // 0x88EB72, init -1

    // Resets only the two map counts and the four list heads;
    // NumActiveOccluders/bRenderShadows are NOT touched (quirk).
    static void Init(); // 0x6D2FF0

    // DWARF also declares AddOne(CMatrix) (occlusion.h:127) but
    // it has no symbol in the target; not declared here.
    // Parameter order/names INFERENSI from the stores (TERAMATI):
    // width -> iWidth, length -> iLength, height -> iHeight,
    // then rotZ/rotY/rotX in degrees. flags != 0 sets
    // bDontStream (non-interior only); interior selects
    // aInteriorOccluders and skips list linking entirely.
    static void AddOne(float centreX, float centreY, float centreZ,
                       float width, float length, float height,
                       float rotZ, float rotY, float rotX,
                       uint32 flags, bool interior); // 0x6D3040

    static void ProcessBeforeRendering(); // 0x6D3290

    // True when every endpoint of every line of `a` lies on the
    // non-negative side of every line of `b` (i.e. a's screen
    // footprint is inside b's). Argument roles TERAMATI from
    // the loops; the name reads the other way round.
    static bool OccluderHidesBehind(CActiveOccluder* a,
                                    CActiveOccluder* b); // 0x6D4568

    static bool IsPositionOccluded(CVector pos,
                                   float radius); // 0x6D5764
};
VALIDATE_SIZE(COcclusion, 0x1);
