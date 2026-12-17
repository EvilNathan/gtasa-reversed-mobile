#pragma once

#include "Ped.h" // CPed, CEntity, CVector, RwV3d (canonical)
#include "../Collision/ColPrimitives.h" // CColPoint (canonical)

// PlayerPedFree2 — the 2 free functions of Peds/PlayerPed.cpp
// still unmapped in the ledger. Reimplemented in
// PlayerPedFree2.cpp from the arm64 disassembly of the locked
// target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device. Claims TERAMATI
// (disassembly/DWARF/relocations) unless marked INFERENSI /
// BELUM TERBUKTI. Parameter names are INFERENSI (DWARF carries
// none); types/addresses are TERAMATI.
//
// Integration note: PlayerPed.cpp carries a file-local static
// copy of LOSBlockedBetweenPeds whose last four
// ProcessLineOfSight bools read (false, false, true, false);
// the disassembly stack stores at 0x5C46D8..0x5C46E4 (and the
// callee's stack reads at 0x508D20..0x508D44) give
// (false, false, false, true) instead, as implemented here.
// Dedupe the static copy against this definition when
// integrating; do not keep both bool orders.

// 0x5C45D4, size 312, PlayerPed.cpp:2400 (DWARF). True when
// the line from `from` to `to` hits something other than `to`
// itself. Endpoint of a ped (entity type 3, m_info low 3 bits
// at +0x5A) is bone 4 via CPed::GetBonePosition (0x59AEE4);
// any other entity uses its position (matrix translation at
// m_pMat+0x30, else m_transform at +0x08). Quirk TERAMATI:
// only the `from` endpoint gets +0.35f on z, and only when
// that ped is ducking (byte +0x587 bit 2 = CPedFlags word 0
// bit 26, bIsDucking); the `to` endpoint never does, ducking
// or not. CWorld::ProcessLineOfSight (0x508C7C) bool order
// (World.h names): buildings, vehicles, peds, objects,
// dummies, seeThrough, shootThrough, extra =
// (true, false, false, true, false, false, false, true).
// Neither pointer is null-checked.
bool LOSBlockedBetweenPeds(CEntity* from, CEntity* to);

// 0x5C61B8, size 132, PlayerPed.cpp:3073 (DWARF). Screen-space
// tap test (roles INFERENSI from the inlined caller
// HandleTapToTarget): true when (tapX, tapY) lies strictly
// inside the box head-half .. foot+half on both axes, where
// half = size * 0.5f; then *outDistance is the distance from
// the tap point to the box centre, with the centre computed
// as ((head - half) + (foot + half)) * 0.5f per axis (float
// rounding quirk TERAMATI) and the z term ((head.z + foot.z)
// * 0.5f)^2 added as-is — there is no tap z (quirk TERAMATI).
// The leading bool is never read (TERAMATI: overwritten before
// any use). Bounds are checked x-low, y-low, x-high, then the
// out pointer for null, then y-high; on any rejection
// *outDistance is untouched. Equality on any edge rejects.
// NaN quirks TERAMATI from the condition codes: a NaN low edge
// passes its check (b.ge not taken), a NaN high edge or tap
// coordinate rejects at the high check (b.le taken), so a NaN
// head.x/head.y can still return true with a NaN distance.
bool GetTouchDistance(bool unused, float tapX, float tapY,
                      float size, CVector head, CVector foot,
                      float* outDistance);
