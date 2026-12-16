#pragma once

#include "../Core/TimeCycle.h" // CColourSet / CTimeCycle (canonical)

// CColourSet — original in Core/TimeCycle.cpp (DWARF decl
// Core/TimeCycle.h:48, size 0xDC). The layout and the
// [8 times][23 weathers] tables are canonical in
// Core/TimeCycle.h and reused here, not redefined. This TU
// implements the 3 ledger CColourSet symbols from the arm64
// disassembly of the locked target: C1/C2 (same address
// 0x501E6C) and Interpolate (0x5023E8). Status: reversed,
// NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TimeCycle.h still documents the ctor/Interpolate as
//   external; they are defined in ColourSet.cpp now.
// - tests/collision_stubs.cpp has weak-inert stubs for
//   _ZN10CColourSetC1Eii and
//   _ZN10CColourSet11InterpolateEPS_S0_ffb; the strong
//   definitions here win when linked together.
//
// Quirks preserved (TERAMATI, see ColourSet.cpp): the ctor
// never writes m_fAmbient*_BeforeBrightness (0x18..0x20) or
// the padding holes; Interpolate likewise never touches
// BeforeBrightness, and with flag=true also leaves the
// sky/sun/cloud fields (0x24..0x3C, 0x5C..0x66) untouched.
// Interpolate caps m_fFarClip by device/setting/vehicle
// (450/625/700/800) after blending.

// Extra offset checks beyond TimeCycle.h's, for the fields
// this TU writes that it does not already validate.
VALIDATE_OFFSET(CColourSet, m_fAmbientRed_BeforeBrightness, 0x18);
VALIDATE_OFFSET(CColourSet, m_nSunCoronaBlue, 0x3A);
VALIDATE_OFFSET(CColourSet, m_fSpriteBrightness, 0x44);
VALIDATE_OFFSET(CColourSet, m_nPoleShadowStrength, 0x4C);
VALIDATE_OFFSET(CColourSet, m_fFogStart, 0x54);
VALIDATE_OFFSET(CColourSet, m_nFluffyCloudsBottomBlue, 0x66);
VALIDATE_OFFSET(CColourSet, m_fWaterAlpha, 0x74);
VALIDATE_OFFSET(CColourSet, m_fPostFx2Alpha, 0x94);
VALIDATE_OFFSET(CColourSet, m_fCloudAlpha, 0x98);
VALIDATE_OFFSET(CColourSet, m_nWaterFogAlpha, 0xA0);
VALIDATE_OFFSET(CColourSet, m_fDirectionalLightMultiplier, 0xA4);
VALIDATE_OFFSET(CColourSet, m_vGreenGrade, 0xBC);
