// CCreepingFire — see CreepingFire.h for scope/status. Bodies
// from the arm64 disassembly of the locked target build;
// addresses in the header. Status: reversed, NOT verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Externals: gFireManager (0xBC12D8, GOT 0x84A8E8) and
// CFireManager::StartFire(CVector, ...) 0x4D45B0 via the
// canonical FireManager.h; CTimer::m_FrameCounter
// (0xBDC590, GOT 0x84F280) via Timer.h; CColPoint via
// Collision/ColPrimitives.h; CWorld::ProcessVerticalLine
// 0x50A700 via PLT 0x21FE60 (asm label below, as in Fire.cpp,
// instead of pulling in World.h); libc memset via PLT
// 0x21FFF0 in SetReadyToBurn.
//
// Quirks kept:
// - Cell indices are fcvtzs truncations masked with 31, so
//   negative coordinates wrap (x = -1.5 -> column 31) and a
//   NaN coordinate lands in column/row 0.
// - The plenty-of-fires gate is inlined and exits on the 6th
//   inactive fire (the > 4 test runs before the increment),
//   so 55 active fires already block a new creeping fire.
// - The cell is set to 6 before StartFire runs; if StartFire
//   returns null the cell stays 6 and the call returns false.
// - StartFire's strength / makesNoise / firstGeneration
//   registers are never set by the original (s3/w1/w5 hold
//   whatever ProcessVerticalLine left); the callee ignores
//   all three (FireManager.cpp, reversed), so explicit zeroes
//   are passed here. The original values are BELUM TERBUKTI.
// - The entity out-parameter handed to ProcessVerticalLine
//   is uninitialised stack in the original and its result is
//   never read; nullptr is passed here (BELUM TERBUKTI beyond
//   that it is unread).
// - On success the fire flags become (flags & 0xED) with
//   bit 1 = createdByScript: first-generation (bit 4) is
//   always cleared, the other bits survive.
// - Update touches exactly one cell per call, selected by
//   the frame counter, and only values 4/5/6 change
//   (4 -> 0, 5 -> 4, 6 -> 5; the original is the shift trick
//   (0x50400 >> ((v - 4) * 8)) & 0xFF).

#include "CreepingFire.h"

#include <cmath>
#include <cstring>

#include "../Collision/ColPrimitives.h"
#include "FireManager.h"
#include "Timer.h"

uint8 CCreepingFire::m_aFireStatus[32][32];

extern CFireManager gFireManager __asm__("gFireManager"); // 0xBC12D8

// CWorld::ProcessVerticalLine 0x50A700 (canonical declaration
// in World.h; bool order buildings, vehicles, peds, objects,
// dummies, seeThrough).
extern bool ext_ProcessVerticalLine(
    const CVector&, float, CColPoint&, CEntity*&, bool, bool,
    bool, bool, bool, bool, void*)
    __asm__("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
            "RP7CEntitybbbbbbP15CStoredCollPoly");

namespace {

// fcvtzs: truncate toward zero, NaN -> 0, saturate both ends.
int32 TruncToInt32(float v) {
    if (std::isnan(v))
        return 0;
    if (v >= 2147483648.0f)
        return 2147483647;
    if (v <= -2147483648.0f)
        return -2147483647 - 1;
    return static_cast<int32>(v);
}

} // namespace

// 0x4D58B8.
void CCreepingFire::SetReadyToBurn() {
    std::memset(m_aFireStatus, 0, sizeof(m_aFireStatus));
}

// 0x4D58DC.
void CCreepingFire::Update() {
    const uint32 frame = CTimer::m_FrameCounter;
    uint8& cell = m_aFireStatus[frame & 31][(frame >> 5) & 31];
    switch (cell) {
    case 4: cell = 0; break;
    case 5: cell = 4; break;
    case 6: cell = 5; break;
    default: break;
    }
}

// 0x4D4C6C.
bool CCreepingFire::TryToStartFireAtCoors(CVector pos,
                                          int8 numGenerations,
                                          bool /*unused*/,
                                          bool createdByScript,
                                          float zRange) {
    uint8& cell =
        m_aFireStatus[static_cast<uint32>(TruncToInt32(pos.x)) & 31]
                     [static_cast<uint32>(TruncToInt32(pos.y)) & 31];
    if (cell != 0)
        return false;

    // Inlined CFireManager::PlentyFiresAvailable on the global
    // manager: proceed only from the 6th inactive fire on.
    int32 inactive = 0;
    bool plenty = false;
    for (const CFire& fire : gFireManager.m_Fires) {
        if (fire.m_nFlags & 1)
            continue;
        if (inactive > 4) {
            plenty = true;
            break;
        }
        ++inactive;
    }
    if (!plenty)
        return false;

    CColPoint colPoint;
    CEntity* entity = nullptr;
    if (!ext_ProcessVerticalLine(pos, pos.z - zRange, colPoint,
                                 entity, true, false, false, false,
                                 false, false, nullptr))
        return false;

    cell = 6;
    CFire* fire = gFireManager.StartFire(
        CVector(pos.x, pos.y, colPoint.m_vecPosition.z), 0.0f, 0,
        nullptr, 20000, numGenerations, 0);
    if (!fire)
        return false;
    fire->m_nFlags = static_cast<uint8>(
        (fire->m_nFlags & 0xED) | (createdByScript ? 2 : 0));
    return true;
}
