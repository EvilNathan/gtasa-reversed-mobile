#pragma once

#include "Radar.h" // CRadar::RadarBlipSprites, CSprite2d (size 0x8)

// RadarFree — the 2 free functions of the original
// FrontEnd/Radar.cpp not yet reversed (ledger
// source_file_dwarf='FrontEnd/Radar.cpp', status != reversed,
// scope=game; the CRadar methods and the same-TU helpers
// ClipRadarTileCoords / IsPointInsideRadar / GetTextureCorners /
// LineRadarBoxCollision already live in Radar.cpp —
// GetTextureCorners at 0x5284CC is implemented there, its ledger
// row is still 'unmapped' at writing, coordinator to override).
// Reimplemented in RadarFree.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Both are compiler-generated global array destructors,
// registered with __cxa_atexit(fn, nullptr, __dso_handle) by
// _GLOBAL__sub_I_Radar.cpp (0x236154, ledger scope=library, not
// implemented here). Registration order there (TERAMATI):
// COLMISSIONMARKER/ARROW/TUBE/TORUS CRGBA ctors, circleTex
// CSprite2d ctor + atexit(~CSprite2d, circleTex), atexit for
// the empty dtor below, vec2DRadarOrigin store, 64 CSprite2d
// ctors on RadarBlipSprites[0..63], atexit for the .10 dtor.
// Invented C++ names are bound to the original symbols so the
// bodies exist with the exact names.
//
// NOTE (integration/dedupe, coordinator): Radar.h's minimal
// CSprite2d declares no destructor, so RadarFree.cpp binds
// CSprite2d::~CSprite2d (D1, 0x6ECC8C, defined by the
// already-reversed Renderer/Sprite2d.cpp) through an
// asm-labelled extern instead of including Renderer/Sprite2d.h
// (whose CSprite2d/CRGBA copies conflict with Radar.h's).
// RadarBlipSprites storage is defined in Radar.cpp.

// 0x235F34, size 4, decl Radar.cpp:63 (DWARF). Bare `ret`
// (TERAMATI): array of trivially destructible elements; which
// array is BELUM TERBUKTI (registered right after circleTex's
// atexit, before vec2DRadarOrigin/RadarBlipSprites init).
extern "C" void RadarFreeGlobalArrayDtor()
    asm("__cxx_global_array_dtor.RadarFree");

// 0x235F38, size 540, decl Radar.cpp:113 (DWARF). Destroys
// CRadar::RadarBlipSprites (DWARF Radar.h:269, CSprite2d[64]
// at 0xC24630) in reverse order, element 63 down to 0, calling
// CSprite2d::~CSprite2d (0x6ECC8C, via PLT/GOT relocation
// TERAMATI) on each; the original is fully unrolled with a
// tail call for element 0 and has no once-guard, so a second
// call re-destroys all 64 (quirk kept).
extern "C" void RadarFreeGlobalArrayDtor10()
    asm("__cxx_global_array_dtor.10.RadarFree");
