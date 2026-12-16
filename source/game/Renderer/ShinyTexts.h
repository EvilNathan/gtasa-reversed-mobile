#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (canonical)

// CShinyText + CShinyTexts -- original in
// Renderer/specialfx.cpp (DWARF decl Renderer/specialfx.h:138
// / :153, CShinyTexts byte_size 0x01: static-only). All 4
// ledger CShinyTexts symbols reimplemented in ShinyTexts.cpp
// from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256 12527bfd...): Init 0x6E41CC, Render
// 0x6E54E8, RenderOutGeometryBuffer 0x6E7104, RegisterOne
// 0x6E7174. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (binary/DWARF/relocations) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI, specialfx.h:141-160): CShinyText
// 0x58, Type enum NONE=0/HANDMAN=1/WINDOW=2,
// MAX_NUM_SHINYTEXTS=32, aShinyTexts CShinyText[32] at
// 0xCFB028, NumShinyTexts Int32 at 0xCFB024. RegisterOne
// parameter names are INFERENSI (DWARF carries no names);
// the last float is the max distance (fade over its outer
// half, TERAMATI arithmetic).
//
// CShinyText::Render is declared in DWARF
// (specialfx.h:149) but has NO out-of-line symbol in the
// target (TERAMATI, nm): its body is inlined into
// CShinyTexts::Render, so it is only declared here and not
// defined; calling it would not link, exactly as in the
// original.
//
// Quirks kept (TERAMATI, see .cpp):
// - RegisterOne writes DistToCam into the next slot BEFORE
//   the range check, so a rejected registration still
//   clobbers that field; NumShinyTexts is not incremented.
//   Only Red/Green/Blue fade (Type does not); a NaN distance
//   passes the range check and fades the colours to 0.
// - Render draws only Type==HANDMAN entries; WINDOW (2)
//   entries are registered but silently skipped, and the
//   geometry-buffer flush check still runs for them.
// - Render with NumShinyTexts==0 touches nothing; with a
//   negative count it still sets/resets the render states
//   and zeroes the counters. NumShinyTexts is zeroed on
//   every non-empty Render, before the state reset calls.
// - Vertex normals are never written (stale buffer content
//   in the original); colour alpha is forced to 0xFF.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Control/TrafficLights.cpp declares its own minimal
//   CShinyTexts (RegisterOne only, identical mangling);
//   replace with this header.
// - Renderer/SpecialFX.cpp and tests/test_special_fx.cpp
//   reach NumShinyTexts/Render through asm-labelled
//   externals; same symbols, so this links, but they should
//   switch to this header. CSpecialFX::Init/Render inline
//   the Init zeroing / call Render as in the original.
// - tests/collision_stubs.cpp weak-stubs RegisterOne,
//   NumShinyTexts and Render; the strong definitions here
//   win at link time.

struct CShinyText {
    enum { NONE = 0, HANDMAN = 1, WINDOW = 2 };

    CVector Coors1; // 0x00
    CVector Coors2; // 0x0C
    CVector Coors3; // 0x18
    CVector Coors4; // 0x24
    float Tex1U;    // 0x30
    float Tex1V;    // 0x34
    float Tex2U;    // 0x38
    float Tex2V;    // 0x3C
    float Tex3U;    // 0x40
    float Tex3V;    // 0x44
    float Tex4U;    // 0x48
    float Tex4V;    // 0x4C
    float DistToCam; // 0x50
    uint8 Type;      // 0x54 (UInt8)
    uint8 Red;       // 0x55 (UInt8)
    uint8 Green;     // 0x56 (UInt8)
    uint8 Blue;      // 0x57 (UInt8)

    // Declared in DWARF, no out-of-line symbol (see header
    // note); inlined into CShinyTexts::Render.
    void Render();
};

VALIDATE_SIZE(CShinyText, 0x58);
VALIDATE_OFFSET(CShinyText, Coors1, 0x00);
VALIDATE_OFFSET(CShinyText, Coors2, 0x0C);
VALIDATE_OFFSET(CShinyText, Coors3, 0x18);
VALIDATE_OFFSET(CShinyText, Coors4, 0x24);
VALIDATE_OFFSET(CShinyText, Tex1U, 0x30);
VALIDATE_OFFSET(CShinyText, Tex1V, 0x34);
VALIDATE_OFFSET(CShinyText, Tex2U, 0x38);
VALIDATE_OFFSET(CShinyText, Tex2V, 0x3C);
VALIDATE_OFFSET(CShinyText, Tex3U, 0x40);
VALIDATE_OFFSET(CShinyText, Tex3V, 0x44);
VALIDATE_OFFSET(CShinyText, Tex4U, 0x48);
VALIDATE_OFFSET(CShinyText, Tex4V, 0x4C);
VALIDATE_OFFSET(CShinyText, DistToCam, 0x50);
VALIDATE_OFFSET(CShinyText, Type, 0x54);
VALIDATE_OFFSET(CShinyText, Red, 0x55);
VALIDATE_OFFSET(CShinyText, Green, 0x56);
VALIDATE_OFFSET(CShinyText, Blue, 0x57);

class CShinyTexts {
public:
    enum { MAX_NUM_SHINYTEXTS = 32 };

    static CShinyText aShinyTexts[MAX_NUM_SHINYTEXTS]; // 0xCFB028
    static int32 NumShinyTexts;                        // 0xCFB024

    static void Init();                    // 0x6E41CC
    static void Render();                  // 0x6E54E8
    static void RenderOutGeometryBuffer(); // 0x6E7104
    static void RegisterOne(CVector coors1, CVector coors2,
                            CVector coors3, CVector coors4,
                            float tex1U, float tex1V,
                            float tex2U, float tex2V,
                            float tex3U, float tex3V,
                            float tex4U, float tex4V,
                            uint8 type, uint8 red, uint8 green,
                            uint8 blue,
                            float maxDist); // 0x6E7174
};

VALIDATE_SIZE(CShinyTexts, 0x1);
