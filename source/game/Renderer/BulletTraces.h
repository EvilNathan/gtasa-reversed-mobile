#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (canonical)

class CEntity;

// CBulletTrace + CBulletTraces -- original in
// Renderer/specialfx.cpp (DWARF decl Renderer/specialfx.h:27 /
// :42). All 5 ledger CBulletTraces symbols reimplemented in
// BulletTraces.cpp from the arm64 disassembly of the locked
// target (libGTASA.so SHA-256 12527bfd...): Init 0x6E4154,
// Update 0x6E4D30, Render 0x6E5274, AddTrace(CVector*,
// CVector*, int, CEntity*) 0x6E612C, AddTrace(CVector*,
// CVector*, float, unsigned int, unsigned char) 0x6E633C.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CBulletTrace::Update (0x6E6700) is a separate ledger class
// (CBulletTrace, 1 row) and is NOT implemented here; it is
// only declared. CBulletTraces::Update inlines its expiry
// test plus a bIsUsed check the out-of-line copy lacks
// (TERAMATI).
//
// Layout (DWARF TERAMATI, specialfx.h:30-36): Start/End are
// CVector, bIsUsed is bool (not uint8), TimeCreated/LifeTime
// are UInt32, Size float, Opaqueness UInt8. Padding at
// +0x19..+0x1B and +0x29..+0x2B is never written by the five
// functions (TERAMATI).
//
// Quirks kept (TERAMATI, see .cpp):
// - Init/Update only touch bIsUsed; every other field keeps
//   stale values.
// - AddTrace(..., WeaponType, ...) never reads WeaponType.
// - The player-shooter speed gate only runs in ten aiming
//   camera modes (mask bits 7, 8, 34, 39, 40, 42, 45, 46,
//   51, 52) and suppresses the trace below speed 0.05f.
// - The random segment length is re-rolled once when it is
//   shorter than the remaining shot length, so the segment
//   can overshoot pEnd; it is never clamped.
// - AddTrace(..., SizeArg, LifeTimeArg, OpaquenessArg)
//   scales LifeTime by the raw bIsUsed byte sum (a byte > 1
//   counts more than once): >= 10 used -> *0.25f, >= 5 ->
//   *0.5f, truncated back to uint32.
// - When all 16 slots are used nothing is stored, but the
//   near-camera audio event still runs.
// - Render never sets the render states it resets at the
//   end (8->1, 10->5, 11->6, 20->2); the caller sets them.
// - Render's vertex normals/UVs are never written (stack
//   garbage in the original; zero here via CVector's default
//   member initialisers -- observable difference BELUM
//   TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/SpecialFX.cpp and tests/test_special_fx.cpp
//   reach aTraces/Render through asm-labelled raw storage
//   (uint8[16][0x2C]); same symbol, so this links, but they
//   should switch to this header.
// - Weapons/Weapon.cpp reaches AddTrace via an EXT asm
//   alias; replace with this header.
// - tests/collision_stubs.cpp weak-stubs AddTrace/Render/
//   aTraces; the strong definitions here win at link time.

struct CBulletTrace {
    CVector Start;       // 0x00
    CVector End;         // 0x0C
    bool bIsUsed;        // 0x18
    // 0x19..0x1B padding
    uint32 TimeCreated;  // 0x1C (UInt32)
    uint32 LifeTime;     // 0x20 (UInt32)
    float Size;          // 0x24
    uint8 Opaqueness;    // 0x28 (UInt8)
    // 0x29..0x2B padding

    // 0x6E6700, separate ledger class; declared only (see
    // header note). No bIsUsed check in the original.
    void Update();
};

VALIDATE_SIZE(CBulletTrace, 0x2C);
VALIDATE_OFFSET(CBulletTrace, Start, 0x00);
VALIDATE_OFFSET(CBulletTrace, End, 0x0C);
VALIDATE_OFFSET(CBulletTrace, bIsUsed, 0x18);
VALIDATE_OFFSET(CBulletTrace, TimeCreated, 0x1C);
VALIDATE_OFFSET(CBulletTrace, LifeTime, 0x20);
VALIDATE_OFFSET(CBulletTrace, Size, 0x24);
VALIDATE_OFFSET(CBulletTrace, Opaqueness, 0x28);

class CBulletTraces {
public:
    static CBulletTrace aTraces[16]; // 0xCFA500

    static void Init();   // 0x6E4154
    static void Update(); // 0x6E4D30
    static void Render(); // 0x6E5274
    // WeaponType is never read (TERAMATI). pFiredByEntity is
    // only compared against FindPlayerPed/FindPlayerVehicle.
    static void AddTrace(CVector* pStart, CVector* pEnd,
                         int32 WeaponType,
                         CEntity* pFiredByEntity); // 0x6E612C
    static void AddTrace(CVector* pStart, CVector* pEnd,
                         float SizeArg, uint32 LifeTimeArg,
                         uint8 OpaquenessArg); // 0x6E633C
};

VALIDATE_SIZE(CBulletTraces, 0x1);
