#pragma once

#include "../../core/Types.h"

// CSpecialFX -- original in Renderer/specialfx.cpp (DWARF decl
// Renderer/specialfx.h:443, byte_size 0x01: static-only). All 6
// ledger symbols reimplemented in SpecialFX.cpp from the arm64
// disassembly of the locked target (libGTASA.so SHA-256
// 12527bfd...): Init 0x6E3F64, Shutdown 0x6E44A0,
// AddWeaponStreak 0x6E46F8, Update 0x6E4A7C, Render 0x6E50CC,
// Render2DFXs 0x6E5A78. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Statics (DWARF types TERAMATI, specialfx.h:446-449; note
// SnapShotFrames is UInt32, not int32):
//   bVideoCam       bool   0xCFE380
//   bLiftCam        bool   0xCFE381
//   SnapShotFrames  uint32 0xCFE384
//   bSnapShotActive bool   0xCFE388
// File-local (specialfx.cpp:147-148, DWARF): StreakIndexList
// RwImVertexIndex[12] at 0xCFE5B0 and StreakVertices
// RwIm3DVertex[4] at 0xCFE38C live in the .cpp; only Init
// touches them in this class (the streak renderer that reads
// them is CMotionBlurStreaks, not yet reversed).
//
// Quirks kept (TERAMATI, see .cpp):
// - Init/Update/Render inline the small Init/Update bodies of
//   CBulletTraces, CMotionBlurStreaks, CBrightLights,
//   CShinyTexts, CCheckpoints and the marker-matrix loop
//   instead of calling them; the writes are reproduced
//   directly, in the original's terms.
// - Init writes only some StreakVertices UVs (vertices 1..3,
//   not 0) and zeroes 8 bytes spanning the tail of
//   CLightFxs::m_aLightFxArray and NumActiveLightFxs.
// - AddWeaponStreak calls FindPlayerPed(-1) three times and
//   only handles weapon types 2, 5 and 8; anything else is a
//   silent no-op after the ped/weapon-clump null checks.
// - Render draws bullet traces only when
//   MobileSettings::settings[0] value field (+0x10) == 3.
// - Render2DFXs: the snapshot fade increments SnapShotFrames
//   first, so frame 21 (not 20) ends it; the fade quad is
//   only drawn while the counter is <= 9, and
//   CTimer::ms_fTimeScale is forced to 0 during the fade and
//   back to 1.0f at the end, whatever it was before.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Timer.h defines a placeholder CSpecialFX with
//   uint8 bSnapShotActive (DWARF: bool) and defines the
//   storage; Renderer/PostEffects.cpp, Renderer/Weather.cpp,
//   Control/MissionCleanup.cpp and tests reach the statics
//   via asm labels with bool/uint8/int32 spellings. Same
//   symbols, so this links, but those declarations must be
//   replaced by this header and Timer.cpp's definition
//   removed.
// - Core/Game.cpp reaches Init/Shutdown/Update via EXT asm
//   aliases; replace with this header.
// - CRGBA/CRect/CSprite2d are reused from Renderer/Sprite2d.h
//   (canonical). Renderer/3dMarkers.h, Renderer/Mirrors.h,
//   Renderer/TxdStore.h (via TextureDatabaseRuntime.h),
//   HUD/Font.h and Control/Checkpoints.h (via
//   Renderer/PostEffects.h) each define competing
//   CRGBA/RwRGBA/CRect/RwRaster copies and cannot be included
//   next to Sprite2d.h, so the .cpp reaches C3dMarkers,
//   CMirrors, CTxdStore, CFont, CCheckpoints, CTimer and
//   TheCamera through asm-labelled externals / minimal
//   declarations with identical mangling. Layouts/offsets
//   used there are from those canonical headers (cited in
//   the .cpp).

class CSpecialFX {
public:
    static bool bVideoCam;       // 0xCFE380
    static bool bLiftCam;        // 0xCFE381
    static uint32 SnapShotFrames; // 0xCFE384 (UInt32)
    static bool bSnapShotActive; // 0xCFE388

    static void Init();     // 0x6E3F64
    static void Shutdown(); // 0x6E44A0
    // weaponType: only 2, 5, 8 do anything (TERAMATI).
    static void AddWeaponStreak(int32 weaponType); // 0x6E46F8
    static void Update();      // 0x6E4A7C
    static void Render();      // 0x6E50CC
    static void Render2DFXs(); // 0x6E5A78
};

VALIDATE_SIZE(CSpecialFX, 0x1);
