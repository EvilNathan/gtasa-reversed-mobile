#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CCreepingFire — original in Core/Fire.cpp, declared in
// Core/Fire.h:146 (DWARF, byte_size 0x01, all-static, no
// vtable). All 3 ledger symbols reimplemented in
// CreepingFire.cpp from the arm64 disassembly + DWARF of the
// locked target build (libGTASA.so SHA-256 12527bfd...):
// TryToStartFireAtCoors 0x4D4C6C (288 bytes), SetReadyToBurn
// 0x4D58B8 (36), Update 0x4D58DC (80). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF /
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// m_aFireStatus is UInt8[32][32] at libGTASA+0xBC2000
// (DWARF Fire.h:160, nm size 0x400), indexed
// [trunc(x) & 31][trunc(y) & 31] (TERAMATI). A non-zero cell
// blocks a new creeping fire there; a started fire writes 6,
// and Update decays one cell per frame 6 -> 5 -> 4 -> 0
// (mapping TERAMATI, the decay reading is INFERENSI).
// Parameter names are INFERENSI; the first bool is never read
// in the locked build, so its name/meaning is BELUM TERBUKTI.
class CCreepingFire {
public:
    static uint8 m_aFireStatus[32][32]; // 0xBC2000

    // 0x4D4C6C. False when the cell is occupied, when fewer
    // than 6 of gFireManager's 60 fires are inactive (the
    // inlined PlentyFiresAvailable gate), when no ground is
    // found within zRange below pos, or when StartFire fails
    // (the cell is still set to 6 in that last case).
    static bool TryToStartFireAtCoors(CVector pos,
                                      int8 numGenerations,
                                      bool /*unused*/,
                                      bool createdByScript,
                                      float zRange);
    // 0x4D58B8. Zeroes the whole 32x32 status grid.
    static void SetReadyToBurn();
    // 0x4D58DC. Decays the one cell selected by
    // CTimer::m_FrameCounter: [frame & 31][(frame >> 5) & 31].
    static void Update();
};

VALIDATE_SIZE(CCreepingFire, 0x1);
static_assert(sizeof(CCreepingFire::m_aFireStatus) == 0x400,
              "m_aFireStatus size mismatch");
