#pragma once

#include "../../core/Types.h"
#include "../Renderer/RwVector.h" // RwV2d (canonical)
#include "ControllerConfig.h"     // RsKeyCodes (canonical)
#include "Vector.h"               // CVector (canonical)

// MiscFree7 — the last 6 unmapped ledger rows, from six
// different original TUs, reimplemented in MiscFree7.cpp from
// the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy in samptest).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (disassembly/DWARF/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. Return types are INFERENSI
// (mangled names do not encode them).
//
// OSKeyboardKey is only forward-declared: the canonical full
// enum lives in HUD/HIDKeyboard.h, whose CRect copy collides
// with Core/Entity.h / Renderer/Sprite2d.h in one TU
// (TERAMATI compile probe). Values below are the DWARF
// KK_* numbers from that header.

enum OSKeyboardKey : int32;

// 0x6E9DA0, size 80, Renderer/draw.h (inlined
// CDraw::GetFarClipZ at draw.h:49; emitted in Sprite.cpp).
// Depth-buffer z for view z: with far/near =
// CDraw::ms_fFarClipZ/ms_fNearClipZ,
//   ((0.95f*z - 1) * (far+near)/(far-near)
//    - (2*far*near)/(far-near)) / (-0.95f*z - 1)
// The 0.95f factor (bits 0x3F733333, rodata 0x73AC64) and
// the negated denominator are quirks kept as-is.
float GetZVal(float z);

// 0x6F31C0, size 48, Renderer/worldscan.cpp:47.
// (b->x - a->x) / (b->y - a->y), except an infinite result
// (fabs == +inf, rodata 0x7338C4) becomes 0. Quirk: NaN
// (0/0) is NOT infinite, so NaN is returned unchanged.
float CalcNewDeltaVal(RwV2d* a, RwV2d* b);

// 0x6F45A4, size 164, Renderer/zonecull.cpp:685. True iff
// point (x, y) is on the non-negative side of all four
// directed edges (x1,y1)->(x2,y2)->(x3,y3)->(x4,y4)->(x1,y1),
// i.e. each (y-yi)*(xj-xi) - (x-xi)*(yj-yi) >= 0, tested in
// edge order with early-out. Boundary counts as inside;
// any NaN makes it false (fcmp/b.ge, TERAMATI). Winding
// order matters: the reverse winding returns false inside.
bool IsPointWithinArbitraryArea(float x, float y, float x1,
                                float y1, float x2, float y2,
                                float x3, float y3, float x4,
                                float y4);

// 0x707C9C, size 664, Weapons/Weapon.cpp:3422. One
// instant-hit round from *start to *end dealing `damage`:
// muzzle point light, line-of-sight, bullet trace, vehicle
// / ped damage, water splash or surface bullet-hit audio.
// Full call/constant detail in MiscFree7.cpp.
void FireOneInstantHitRound(CVector* start, CVector* end,
                            int32 damage);

// 0x70B7B0, size 708, win/osw_input.cpp:4. RsKeyCodes ->
// OSKeyboardKey (KK_*). ASCII letters/digits/punctuation
// (both cases, shifted symbols fold to the base key) plus
// the 1000+ special keys; anything else returns 100
// (KK_MAX). Quirks TERAMATI from the jump table at
// 0x7656FC: F1..F12 and space are unmapped (100);
// rsNUMLOCK/rsSCROLL_LOCK/rsPAUSE_BREAK all return 83
// (KK_NPDIVIDE); '/' returns 40 (KK_BACKSLASH) and '\\'
// returns 64 (KK_FORWARDSLASH) — swapped.
OSKeyboardKey RsKeyToOSWKey(RsKeyCodes key);

// 0x2375C0, size 4, Task/TaskBasic.cpp:6488. A bare `ret`:
// the compiler-generated array destructor for a TaskBasic
// static array whose element type needs no destruction.
// Invented name bound to the original symbol with a unique
// .MiscFree7 asm suffix (the plain .16 name is TU-local in
// the original and would collide across *Free TUs here).
extern "C" void MiscFree7GlobalArrayDtor()
    asm("__cxx_global_array_dtor.16.MiscFree7");
