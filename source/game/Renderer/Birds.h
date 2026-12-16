#pragma once

#include "../Core/Vector.h"

// CBird + CBirds — original in Renderer/birds.cpp (DWARF decl
// Renderer/birds.h:87 / :114; CBird size 0x44, CBirds size 0x01,
// all-static). All 6 ledger CBirds functions reimplemented in
// Birds.cpp from the arm64 disassembly of the locked target at
// 0x6C13B4..0x6C2710. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Birds.cpp reuses the canonical Camera/Weather/Timer/Clock/
//   Game/World/WaterLevel/ColPrimitives/Mirrors headers (the
//   last for TempVertexBuffer/TempBufferRenderIndexList and,
//   through Maths.h, CMatrix + operator*(CMatrix, CVector)).
//   CSprite::CalcScreenCoors, CCollision::TestLineSphere,
//   CBrightLights::RenderOutGeometryBuffer, RwRenderStateSet
//   and gpCloudTex are reached through asm-label externals
//   because Renderer/Sprite.h (CRGBA/RwV3d/RwRaster redefs vs
//   Camera/Mirrors) and Collision/Collision.h (CEntity/
//   CCamera/CWorld redefs vs Camera/World) cannot be included
//   alongside the set above (TERAMATI by compiling the set).
// - Game.cpp, Mirrors.cpp and Weapon.cpp already reach
//   CBirds::{Init,Update,Shutdown,Render,HandleGunShot}
//   through asm-label externals; this header is canonical.
//
// Quirks preserved (TERAMATI):
// - Shutdown clears bActive/NumberOfBirds but never
//   bHasBirdBeenShot (Init clears all three groups).
// - Update spawn: two rand() calls are discarded; the spawn
//   angle is atan2(dir.x, dir.y) (args swapped, same in the
//   per-bird Orientation update); a zero camera-matrix xy is
//   patched to 0.01f before Normalise only on the even-rand
//   path, not for the target direction; vulture count is
//   clamped to 3-NumberOfBirds, other types are not clamped
//   to the 6 slots here. Only Activity==1 birds move;
//   Activity==2 birds render but never move in Update.
// - CreateNumberOfBirds writes Coors before the line-of-sight
//   test, so a rejected bird keeps the new Coors with
//   bActive untouched; flock offsets advance per attempt
//   (also on rejection / full slots), reading past the
//   6-entry X array into Y/Z exactly as the contiguous
//   .rodata layout does. Unknown types still activate the
//   bird and increment NumberOfBirds (Speed/colours/Scale
//   left stale). Pigeon colours are (rand() | 0x80) truncated
//   to a byte.
// - Render: alpha fades with the -0.3f*Range denominator;
//   mirrored vertices darken colour by 0.8f; vertex normals
//   in TempVertexBuffer are never written; render states are
//   left set after RenderOutGeometryBuffer.
// - HandleGunShot rebuilds the CColLine per bird, tests a
//   0.5f-radius sphere at Coors, and the last hit wins
//   BirdShotAt; NumberOfBirds is decremented per hit with no
//   floor.

class CBird {
public:
    CVector Coors;           // 0x00
    CVector Speed;           // 0x0C
    CVector DesiredSpeed;    // 0x18
    float Orientation;       // 0x24
    uint32 StartMovementTime; // 0x28
    uint32 FlapTime;         // 0x2C
    float Scale;             // 0x30
    float Range;             // 0x34
    uint8 Activity;          // 0x38
    uint8 R;                 // 0x39
    uint8 G;                 // 0x3A
    uint8 B;                 // 0x3B
    uint8 WingR;             // 0x3C
    uint8 WingG;             // 0x3D
    uint8 WingB;             // 0x3E
    bool bActive;            // 0x3F
    bool bCircle;            // 0x40
    // 0x41..0x43 padding
};

VALIDATE_SIZE(CBird, 0x44);
VALIDATE_OFFSET(CBird, Coors, 0x0);
VALIDATE_OFFSET(CBird, Speed, 0xC);
VALIDATE_OFFSET(CBird, DesiredSpeed, 0x18);
VALIDATE_OFFSET(CBird, Orientation, 0x24);
VALIDATE_OFFSET(CBird, StartMovementTime, 0x28);
VALIDATE_OFFSET(CBird, FlapTime, 0x2C);
VALIDATE_OFFSET(CBird, Scale, 0x30);
VALIDATE_OFFSET(CBird, Range, 0x34);
VALIDATE_OFFSET(CBird, Activity, 0x38);
VALIDATE_OFFSET(CBird, R, 0x39);
VALIDATE_OFFSET(CBird, WingR, 0x3C);
VALIDATE_OFFSET(CBird, bActive, 0x3F);
VALIDATE_OFFSET(CBird, bCircle, 0x40);

class CBirds {
public:
    // birds.h:117, unnamed enum in DWARF (values TERAMATI).
    enum {
        SEAGULL = 0,
        VULTURE = 1,
        PIGEON = 2,
    };

    // Statics (addresses TERAMATI via nm/relocations; memory
    // order is aBirds, NumberOfBirds, bHasBirdBeenShot,
    // BirdShotAt despite the declaration order).
    static int32 NumberOfBirds;    // 0xCC4CB0
    static bool bHasBirdBeenShot;  // 0xCC4CB4
    static CVector BirdShotAt;     // 0xCC4CB8
    static CBird aBirds[6];        // 0xCC4B18

    static void Init();   // 0x6C13B4
    static void Update(); // 0x6C13F0
    // Param names INFERENSI: spawn count, type (enum above),
    // checkLineOfSight gates the CWorld LOS test.
    static void CreateNumberOfBirds(CVector coors, CVector target,
                                    int32 number, int32 type,
                                    bool checkLineOfSight); // 0x6C1844
    static void Render();   // 0x6C1D6C
    static void Shutdown(); // 0x6C238C
    static void HandleGunShot(const CVector* start,
                              const CVector* end); // 0x6C23EC
};

VALIDATE_SIZE(CBirds, 0x1);
