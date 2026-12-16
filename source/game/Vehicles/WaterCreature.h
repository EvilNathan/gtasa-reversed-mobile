#pragma once

// WaterCreature_c — original in Vehicles/WaterCreatures.cpp
// (DWARF decl Vehicles/WaterCreatures.h:89). All 7 ledger
// WaterCreature_c rows (C1/C2 ctor, D1/D2 dtor, Init, Exit,
// Update) reimplemented in WaterCreature.cpp from the arm64
// disassembly at 0x6B70B8..0x6B7D74 of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified). Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The layout (size 0x48, VALIDATE_SIZE/OFFSET) is NOT redefined
// here: it already lives in WaterCreatureManager.h and is
// reused by including that header. Init/Exit/Update are declared
// there too. DWARF bool8 is spelled uint8 (same ABI/mangling:
// Init returns h, while CObject(int, bool),
// CWorld::ProcessLineOfSight(..., bool x8) and
// CWaterLevel::GetWaterLevel(..., bool, ...) keep real bool = b).
//
// Integration conflict (do not edit that file from here): the
// ctor/dtor are still `= default` inline in
// WaterCreatureManager.h, so WaterCreature.cpp provides the
// out-of-line C1/C2/D1/D2 symbols through asm labels instead of
// normal member definitions. When integrating, replace those
// defaults with plain declarations (as that header's note already
// prescribes) and turn the asm-label bodies into ordinary
// WaterCreature_c::WaterCreature_c() / ~WaterCreature_c()
// definitions; behaviour is identical. One real difference from
// the defaulted ctor: the original leaves m_offsetPos (and every
// member except the ListItem_c links and m_pObject)
// uninitialised, where CVector's NSDMIs zero m_offsetPos.
//
// QUIRKS preserved (TERAMATI):
// - Init refuses only when CObject::nNoTempObjects > 149
//   (unsigned), and increments it only on success; Exit
//   decrements it unconditionally, even when m_pObject is
//   nullptr (CWorld::Remove(nullptr) also still runs).
// - Init's leaderless depth gate rewrites pos->z in place to a
//   random depth in [max(waterLevel-depth+2, waterLevel-50),
//   waterLevel-minDepth], and fails when that interval is empty
//   (strict <). Followers skip the gate entirely.
// - Init sets CPools::ms_pObjectPool->m_bDealWithNoMemory around
//   the allocation and clears it afterwards, calls the CObject
//   ctor even if operator new returned nullptr, and only then
//   checks m_pObject for nullptr. m_id/m_pLeader/m_delete and
//   the speed/heading fields are written only after that check,
//   so a failed Init leaves them stale.
// - Jellyfish (id 3/4) get bDrawLast (flags bit 14); every creature
//   object gets bUnderwater set, bUsesCollision and bDoGravity
//   cleared, ObjectCreatedBy = 5, m_areaCode = (uint8)currArea,
//   and SetIsStatic(true) through vtable slot 5.
// - A follower's speed is randomised between minSpeed and the
//   LEADER's current m_speed (not maxSpeed); a leader's between
//   minSpeed and maxSpeed. m_processingCollision starts at 1.
// - Exit unlinks from / returns to the GLOBAL g_waterCreatureMan
//   lists (there is no other list it could use; the manager's
//   own destroy path duplicates this sequence inline).
// - Update, follower: moves toward leaderPos + m_offsetPos,
//   step clamped to max(mag-0.01, 0); speed is the leader's
//   m_speedBurst while the leader's m_speedBurstMult > 0, else
//   its own m_speed, scaled by (mag-2)*1.1 when mag > 2; 5%
//   chance per frame to re-randomise m_speed toward the
//   leader's; detaches (m_pLeader = nullptr) when
//   mag > maxGrouping*5. No collision, burst or player logic.
// - Update, leaderless: rand() is consumed unconditionally for
//   the collision roll even when collCheckDist <= 0. The line
//   test runs when the roll is < 10, or m_processingCollision is
//   set, or a random turn just happened; it is skipped only
//   when roll >= 10 and not processing collision and no turn.
//   Only buildings are tested (first bool true, rest false;
//   names INFERENSI). A hit sets m_targetHeading from the
//   collision normal and m_processingCollision = 1.
// - Heading steering wraps m_targetHeading by +-2pi relative to
//   the current heading (single step, not a loop) and turns at
//   most maxTurnAngle per Update (not scaled by dt).
// - Speed bursts: while processing collision and not bursting,
//   a roll <= 7 of 1000 starts a burst (mult 5..14, length
//   1000..2499 ms); a player ped closer than 5.0 (and not
//   processing collision) starts a stronger one (mult 35..49,
//   length 2000..4499 ms), aims m_targetHeading away from the
//   player, and for id <= 2 also snaps the object heading to
//   it immediately. Burst speed decays linearly with elapsed
//   burst time; m_speedBurstTime is uint16 and wraps.
// - Jellyfish (id 3/4) are re-snapped to waterLevel-0.2 every
//   Update when GetWaterLevel succeeds.
// - Every Update ends with UpdateRwFrame, CWorld::Remove +
//   CWorld::Add (re-sectoring), and TryToExitGroup on the
//   global manager when farther than 60.0 from TheCamera
//   (squared distance > 3600.0f; exactly 60 does not trigger).
// - m_pObject / leader->m_pObject / FindPlayerPed(0) are
//   dereferenced unchecked throughout.

#include "WaterCreatureManager.h"

static_assert(sizeof(WaterCreature_c) == 0x48,
              "layout reused from WaterCreatureManager.h");
