#pragma once

#include "Coronas.h" // CRegisteredCorona canonical layout (size 0x50)

// CRegisteredCorona::Update (0x6C59AC, 564 bytes) — the single
// ledger function of this class, reimplemented in
// RegisteredCorona.cpp from the arm64 disassembly of the locked
// target. Status: reversed, NOT yet verified on device.
// Claims TERAMATI (disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class layout lives in Coronas.h (Renderer/Coronas.h:40 in
// the original; VALIDATE_SIZE 0x50 and VALIDATE_OFFSETs there)
// and is not duplicated here. Fields Update touches:
// Coordinates 0x00, Identifier 0x10, FadeSpeed 0x34,
// Intensity 0x3B, FadedIntensity 0x3C, RegisteredThisFrame
// 0x3D, LOSCheck 0x40 bit0, OffScreen 0x40 bit1, JustCreated
// 0x41, OnlyFromBelow 0x42 bit1, bIsAttachedToEntity 0x42
// bit4, pEntityAttachedTo 0x48.
//
// Behaviour (TERAMATI): an unregistered corona's Intensity is
// zeroed; an attached corona whose entity pointer has been
// nulled is killed immediately (Identifier = 0, NumCoronas--)
// WITHOUT clearing JustCreated/RegisteredThisFrame (quirk).
// Otherwise it fades out when LOSCheck fails
// (CWorld::GetIsLineOfSightClear from Coordinates to the camera
// position, buildings only), when the sun corona (Identifier
// 2) is blocked by clouds (checked only inside the LOSCheck
// branch, skipping the LOS call), when OffScreen, or when
// OnlyFromBelow and the camera is above Coordinates.z. Fading
// moves FadedIntensity toward Intensity (or 0 when fading out)
// by CTimer::ms_fTimeStep * FadeSpeed, truncated to a byte;
// while CCoronas::bChangeBrightnessImmediately is 0 the fade-in
// instead snaps FadedIntensity to Intensity (quirk: the snap
// is on the zero value, and only on the fade-in path). The sun
// corona's fade-in also lowers CCoronas::ScreenMult by
// 0.06 * ms_fTimeStep, floored at 0.6. A corona whose faded
// value reaches 0 is killed (Identifier = 0, NumCoronas--)
// unless JustCreated; JustCreated and RegisteredThisFrame are
// then cleared.
//
// Integration conflicts (do not edit those files from here):
// - tests/test_coronas.cpp strong-stubs
//   _ZN17CRegisteredCorona6UpdateEv; that stub must be removed
//   or weakened when this TU joins the build, or linking
//   test_coronas will duplicate the symbol.
// - tests/collision_stubs.cpp weak-stubs the same symbol; the
//   strong definition here wins, no action needed.
// - Coronas.h still describes Update as external; the
//   declaration there is the canonical one used here.
