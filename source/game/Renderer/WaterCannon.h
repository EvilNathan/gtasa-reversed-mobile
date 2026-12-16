#pragma once

#include "../Core/Vector.h"

// CWaterCannon — original in Renderer/watercannon.cpp (DWARF decl
// Renderer/watercannon.h:26, size 0x3F8). All 5 ledger
// CWaterCannon functions are reimplemented in WaterCannon.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11) at
// 0x6EF4D0..0x6F01F8. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The plural CWaterCannons (aCannons[3] @ 0xD20880, Init /
// UpdateOne / Update / Render) is a separate class and is NOT
// part of this batch; Vehicles/Automobile.h still carries its
// partial declaration and Core/Game.cpp reaches Init/Update
// through asm-label externals.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEWaterCannonAudioEntity.h defines a layout-only
//   CWaterCannon (fields only, no methods). That copy must be
//   replaced by this header; until then the two cannot be
//   included together, so the embedded audio entity below is
//   opaque storage of the DWARF size (0xC8) and
//   WaterCannon.cpp calls Initialise/ClearSplashInfo/
//   SetSplashInfo through asm-label externals. Its own header
//   note already anticipates this replacement.
// - Fx/Fx.h (FxPrtMult_c/Fx_c/g_fx) cannot be included with
//   Renderer/Mirrors.h (both define RwRGBA), and Core/World.h
//   cannot be included with Core/Pools.h (both define
//   CPools/CColModelPool), so FxPrtMult_c's ctor,
//   FxSystem_c::AddParticle, g_fx and
//   CWorld::ProcessLineOfSight are reached through asm-label
//   externals in WaterCannon.cpp. Mirrors.h supplies the
//   canonical RxObjSpace3DVertex (the DWARF RwIm3DVertex,
//   0x24) for the file-static WaterCannonVertices[12] /
//   WaterCannonIndexList[18] (0xD21468 / 0xD21620).
// - No ctor/dtor symbol exists (inlined; the three aCannons
//   globals are built in _GLOBAL__sub_I_watercannon.cpp
//   0x239C50, where only the audio entity is constructed).
//   The implicit default ctor here zero-initialises the
//   CVector arrays through Core/Vector.h where the original
//   leaves aPoints/aSpeed/aPointsUsed uninitialised
//   (deviation inherited from Core/Vector.h, TERAMATI).
//
// Quirks preserved (TERAMATI):
// - Init rewrites the shared WaterCannonIndexList every call
//   and clears only ID/PointClosestToOrigin/aPointsUsed;
//   aPoints/aSpeed keep stale values. LastTimeElementStored
//   is stamped here but never refreshed by
//   Update_OncePerFrame (only the plural UpdateOne can).
// - Update_OncePerFrame advances PointClosestToOrigin (and
//   clears that slot) only when the clock is strictly more
//   than 150 ms past LastTimeElementStored; the advance uses
//   the original signed-mod-32 formula, not C++ %. PushPeds
//   runs when (m_FrameCounter + index) & 3 == 0. ID is
//   cleared only when no slot is used any more.
// - Update_NewInput indexes aPoints/aSpeed/aPointsUsed with
//   PointClosestToOrigin unchecked.
// - PushPeds: strict bounding-box test (edges excluded),
//   first point within squared distance 5.0 wins per ped,
//   peds are scanned from the last pool slot down, free slots
//   (flag bit 7) and peds without bUsesCollision are skipped.
//   It clears CPedFlags bits 0-1 (bIsStanding/bWasStanding),
//   applies move force (0, 0, ms_fTimeStep), and nudges
//   m_vecMoveSpeed.x/y toward aSpeed*0.1 only when that
//   agrees in sign with aSpeed. z speed is never nudged.
// - Render: one rand() result is discarded up front; the
//   side vectors are computed only for the first drawn
//   segment and reused stale for the rest; segments walk
//   backwards from PointClosestToOrigin, at most 31, skipping
//   unused/far (>= 25 squared) pairs without drawing; after
//   a line-of-sight hit segment is drawn the loop breaks.
//   Vertex normals/UVs are never written. Only render states
//   8/12/14 are restored at the end (8 to 1, the rest to 0);
//   states 6/10/11/1/29/30 are left as set. The first pair
//   of splash particles uses rate 0.0f/count (0 unless count
//   is 0, giving NaN), the second 1.0f/count, with count
//   recomputed from ms_fTimeStep between the pairs.

class CWaterCannon {
public:
    uint32 ID;                    // 0x00
    int16 PointClosestToOrigin;   // 0x04
    uint8 m_pad06[0x2];           // 0x06
    uint32 LastTimeElementStored; // 0x08
    CVector aPoints[32];          // 0x0C
    CVector aSpeed[32];           // 0x18C
    bool aPointsUsed[32];         // 0x30C
    uint8 m_pad32C[0x4];          // 0x32C
    // CAEWaterCannonAudioEntity (size 0xC8); opaque storage,
    // see the conflict note above.
    alignas(8) uint8 m_AEWaterCannonAudioEntity[0xC8]; // 0x330

    void Init(); // 0x6EF4D0
    // Parameter name INFERENSI: the cannon's index in
    // CWaterCannons::aCannons, used only to stagger PushPeds.
    void Update_OncePerFrame(int16 index); // 0x6EF534
    void PushPeds();                       // 0x6EF6AC
    // Parameter names INFERENSI: new point position/speed,
    // stored at PointClosestToOrigin.
    void Update_NewInput(CVector* pos, CVector* speed); // 0x6EFA88
    void Render();                                      // 0x6EFAD8
};

VALIDATE_SIZE(CWaterCannon, 0x3F8);
VALIDATE_OFFSET(CWaterCannon, ID, 0x00);
VALIDATE_OFFSET(CWaterCannon, PointClosestToOrigin, 0x04);
VALIDATE_OFFSET(CWaterCannon, LastTimeElementStored, 0x08);
VALIDATE_OFFSET(CWaterCannon, aPoints, 0x0C);
VALIDATE_OFFSET(CWaterCannon, aSpeed, 0x18C);
VALIDATE_OFFSET(CWaterCannon, aPointsUsed, 0x30C);
VALIDATE_OFFSET(CWaterCannon, m_AEWaterCannonAudioEntity, 0x330);
