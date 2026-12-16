#pragma once

#include "../Core/Vector.h" // CVector (canonical)

// CBrightLight + CBrightLights — original in
// Renderer/specialfx.cpp (DWARF decl Renderer/specialfx.h:101
// CBrightLight size 0x38, :117 CBrightLights size 0x01
// all-static, MAX_NUM_BRIGHTLIGHTS 32). All 4 ledger
// CBrightLights symbols are reimplemented in BrightLights.cpp
// from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256 12527bfd...): Init 0x6E41BC,
// Render 0x6E6940, RenderOutGeometryBuffer 0x6E6FBC,
// RegisterOne 0x6E702C. CBrightLight::Render is declared in
// DWARF (specialfx.h:113) but has no symbol in the binary —
// it is inlined into CBrightLights::Render (TERAMATI), so it
// is not declared/defined here. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI, details in BrightLights.cpp):
// - RegisterOne rejects Type 0 and NumBrightLights > 31, and
//   stores DistToCam into the next slot BEFORE the > 60
//   range reject, so a rejected light still overwrites that
//   slot's DistToCam. NaN distance is accepted (b.gt).
// - Render only emits geometry for Types 1..4 (6-vertex
//   traffic-light fan, alpha halved) and 13..15 (8-vertex
//   circle fan); Types 0, 5..12 and > 15 draw nothing, but
//   rand() is still called for every registered light and
//   the flicker colour persists across lights whose Type
//   does not set it (initial colour is black).
// - RenderOutGeometryBuffer is gated on
//   TempBufferIndicesStored, not NumBrightLights, and does
//   not clear NumBrightLights.
// - Render with NumBrightLights < 0 still sets render
//   states, zeroes the temp-buffer counters, restores one
//   state and zeroes NumBrightLights, drawing nothing.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/SpecialFX.cpp reaches NumBrightLights through
//   an asm-labelled extern (its Init inlines this Init);
//   Control/TrafficLights.cpp declares a minimal local
//   CBrightLights (RegisterOne only, parameter names
//   shifted); Renderer/Clouds.cpp and Renderer/Birds.cpp
//   reach RenderOutGeometryBuffer via asm aliases. Replace
//   all with this header.
// - tests/collision_stubs.cpp weak-stubs RegisterOne,
//   RenderOutGeometryBuffer and NumBrightLights (the last
//   as a function-shaped stub); the strong definitions here
//   win where mangling matches. tests/test_clouds.cpp,
//   test_birds.cpp, test_traffic_lights.cpp and
//   test_special_fx.cpp stub the same symbols likewise.

class CBrightLight {
public:
    // eBrightLightType (DWARF enumeration, specialfx.h:104).
    enum {
        NONE = 0,
        TRAFFICLIGHT_GREEN = 1,
        TRAFFICLIGHT_ORANGE = 2,
        TRAFFICLIGHT_RED = 3,
        CAR_WHITE_LONG = 4,
        CAR_WHITE_SMALL = 5,
        CAR_WHITE_BIG = 6,
        CAR_WHITE_TALL = 7,
        CAR_RED_LONG = 8,
        CAR_RED_SMALL = 9,
        CAR_RED_BIG = 10,
        CAR_RED_TALL = 11,
        SIREN = 12,
        TRAFFICLIGHT_GREEN_SMALL = 13,
        TRAFFICLIGHT_ORANGE_SMALL = 14,
        TRAFFICLIGHT_RED_SMALL = 15,
        LAST_BRIGHTLIGHT_TYPE = 16,
    };

    CVector Coors;    // 0x00
    CVector Up;       // 0x0C
    CVector Side;     // 0x18
    CVector Front;    // 0x24, stored, never read by Render
    float DistToCam;  // 0x30
    uint8 Type;       // 0x34
    uint8 Red;        // 0x35, stored, never read by Render
    uint8 Green;      // 0x36, stored, never read by Render
    uint8 Blue;       // 0x37, stored, never read by Render
};

VALIDATE_SIZE(CBrightLight, 0x38);
VALIDATE_OFFSET(CBrightLight, Coors, 0x00);
VALIDATE_OFFSET(CBrightLight, Up, 0x0C);
VALIDATE_OFFSET(CBrightLight, Side, 0x18);
VALIDATE_OFFSET(CBrightLight, Front, 0x24);
VALIDATE_OFFSET(CBrightLight, DistToCam, 0x30);
VALIDATE_OFFSET(CBrightLight, Type, 0x34);
VALIDATE_OFFSET(CBrightLight, Red, 0x35);
VALIDATE_OFFSET(CBrightLight, Green, 0x36);
VALIDATE_OFFSET(CBrightLight, Blue, 0x37);

class CBrightLights {
public:
    enum { MAX_NUM_BRIGHTLIGHTS = 32 };

    static CBrightLight aBrightLights[MAX_NUM_BRIGHTLIGHTS]; // 0xCFA924
    static int32 NumBrightLights;                            // 0xCFA920

    static void Init();                    // 0x6E41BC
    static void Render();                  // 0x6E6940
    static void RenderOutGeometryBuffer(); // 0x6E6FBC
    static void RegisterOne(CVector coors, CVector up,
                            CVector side, CVector front,
                            uint8 type, uint8 red, uint8 green,
                            uint8 blue); // 0x6E702C
};

VALIDATE_SIZE(CBrightLights, 0x1);
