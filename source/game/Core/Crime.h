#pragma once

#include "../../core/Types.h"
#include "Wanted.h" // eCrimeType (DWARF Core/Crime.h:12), CWanted

// CCrime — original in Core/Crime.cpp (DWARF decl Core/Crime.h:41,
// byte_size 0x01: static-only, no instance members, no vtable).
// Both ledger CCrime symbols are reimplemented in Crime.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting):
// ReportCrime 0x4C9E00 (616 bytes), FindImmediateDetectionRange
// 0x4CA068 (36 bytes). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// eCrimeType canonically belongs to this header in the original
// (Crime.h:12), but Core/Wanted.h already defines it with the
// DWARF values; reused here, not redefined. At integration, move
// the enum into this header and have Wanted.h include it.
//
// Quirks preserved (TERAMATI, detail in Crime.cpp):
// - PoliceDontCareAboutCrimesAgainstPedType is consulted before
//   the CRIME_NONE early-out, so a ped victim with type 0 still
//   triggers that call.
// - CRIME_HIT_PED on a ped being chased by police pays the
//   "GOODBOY" bonus (+50 score) instead of registering a crime,
//   but only while the committer's wanted level is exactly 0;
//   a dying/dead victim (PED_DIE/PED_DEAD) pays nothing and
//   still registers nothing.
// - The crime id handed to CWanted is the victim pointer itself
//   cast to u_native (nullptr victim => id 0).
// - A negative wanted multiplier suppresses registration but
//   not the SetWantedLevelNoDrop bump for CRIME_HIT_COP /
//   CRIME_SHOOT_COP / CRIME_STAB_COP; a NaN multiplier does not
//   suppress anything (the < 0 test is false for NaN).
// - The immediate path bumps CWanted::SetWantedLevelNoDrop(1)
//   and then the serious-crime CPlayerPed::SetWantedLevelNoDrop
//   on top of it; FindPlayerPed(-1) is re-fetched for the
//   registration and each bump instead of being cached.
// - WorkOutPolicePresence is invoked with the player ped itself
//   as `this` instead of its CWanted (harmless: that method
//   ignores `this`).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - World.cpp/Automobile.h/EventGunAimedAt.cpp/FireManager.cpp/
//   Ped.cpp/Weapon.cpp/Vehicle.cpp carry local CCrime
//   declarations or asm-label externals for ReportCrime; they
//   can include this header instead.
// - AEPoliceScannerAudioEntity.h defines a second eCrimeType;
//   it cannot be included together with Wanted.h/this header.
// - Peds/PedType.h cannot be included with Peds/Ped.h
//   (duplicate CAcquaintance), so Crime.cpp reaches
//   CPedType::PoliceDontCareAboutCrimesAgainstPedType by asm
//   label even though it is already reversed.
// - CWorld::Players in World.h is a partial CPlayerInfo without
//   Score, and PlayerInfo.h's full CPlayerInfo cannot be
//   included with Peds/Ped.h (duplicate CPlayerPedData), so
//   Crime.cpp reaches Score through an offset view pinned to
//   PlayerInfo.h's layout (Score +0xF0, stride 0x1D8).

class CEntity;
class CPed;

class CCrime {
public:
    static void ReportCrime(eCrimeType type, CEntity* victim,
                            CPed* committedBy); // 0x4C9E00
    static float
    FindImmediateDetectionRange(eCrimeType type); // 0x4CA068
};
VALIDATE_SIZE(CCrime, 0x1);
