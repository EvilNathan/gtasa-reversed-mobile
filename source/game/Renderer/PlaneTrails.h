#pragma once

// CPlaneTrails (Renderer/fluff.h:293, size 0x01, all-static) —
// the 4 ledger functions are defined in PlaneTrails.cpp from
// the arm64 disassembly of the locked target:
// Init 0x6C9D44, Update 0x6CA174, Render 0x6CA4D8,
// RegisterPoint 0x6CA8A8. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The class layout is canonical in Renderer/MovingThings.h
// (CPlaneTrail 0x100: aPoints[16] @0x00, aTimeWhenAdded[16]
// @0xC0; CPlaneTrails aArray[3] @0xCCC01C) and is reused
// here, not redeclared. CPlaneTrail::{Init,Render,
// RegisterPoint} are declared there but not yet reversed
// (their own batch; Init 0x6CA5D4, Render 0x6CA5E4,
// RegisterPoint 0x6CA734); this TU calls Render/RegisterPoint
// as externals, exactly as the original does (TERAMATI).
//
// Quirks preserved (TERAMATI, details in PlaneTrails.cpp):
// - Init zeroes only aTimeWhenAdded of the 3 trails;
//   aPoints are left stale. RegisterPoint has no bounds
//   check on the trail index.
// - Update does nothing at all when the int32 at
//   MobileSettings::settings+0x10 (settings[0].value,
//   MS_Visuals INFERENSI) is < 2. Each trail point circles
//   with angle (m_snTimeInMilliseconds & 0x1FFFF) *
//   4.79369e-05f, re-read per trail; trail 2 swaps the
//   sin/cos axes and trail 1 negates its y radius.
// - Corona night windows differ per trail (skip hours
//   7..23 / 7..22 / 6..21) and the RegisterCorona vs
//   UpdateCoronaCoors alternation is bit 9 of the time
//   (+0/+350/+200 ms phase offsets), re-read after
//   RegisterPoint.
// - Render alpha is min(1-max(CloudCoverage,Foggyness),
//   1-Rain, max sky-bottom RGB / 256); at alpha <= 0.0001f
//   nothing renders. NaN weather values fall through the
//   compares exactly as in the original (see .cpp).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/MovingThings.cpp also defines CPlaneTrails::
//   aArray (strong) so that TU was self-contained;
//   PlaneTrails.cpp now defines it — remove the
//   MovingThings.cpp definition, and update MovingThings.h
//   comments that say the CPlaneTrails bodies are not
//   defined yet. CMovingThings::Init duplicates the Init
//   zeroing inline (as the original inlines it); keep or
//   dedupe deliberately.
// - Renderer/Coronas.h and HUD/MobileSettings.h cannot be
//   included with MovingThings.h (RwV3d/CRGBA redefinitions
//   via Sprite.h/Sprite2d.h, TERAMATI by compiling), so
//   PlaneTrails.cpp reaches CCoronas::{RegisterCorona,
//   UpdateCoronaCoors} and MobileSettings::settings through
//   asm-label externals. Signatures follow Coronas.h /
//   MobileSettings.h (canonical).
// - tests/collision_stubs.cpp weak-stubs CPlaneTrails::
//   {Update,Render} and the externals above; the strong
//   definitions here win where mangling matches (its
//   RegisterCorona stub uses host `unsigned long` m, the
//   original is u_native y). tests/test_moving_things.cpp
//   weak-stubs Update/Render likewise.

#include "MovingThings.h" // CPlaneTrail/CPlaneTrails (canonical)

VALIDATE_SIZE(CPlaneTrail, 0x100);
VALIDATE_OFFSET(CPlaneTrail, aPoints, 0x0);
VALIDATE_OFFSET(CPlaneTrail, aTimeWhenAdded, 0xC0);
VALIDATE_SIZE(CPlaneTrails, 0x1);
