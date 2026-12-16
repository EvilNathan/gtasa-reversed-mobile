#pragma once

#include "../../core/Types.h"
#include "../Core/TimeCycle.h" // CRGBA (trivial copy, canonical
                               // layout; see conflict note)
#include "../Core/Vector.h"    // CVector (canonical)

// CRegisteredMotionBlurStreak + CMotionBlurStreaks --
// original in Renderer/specialfx.cpp (DWARF decl
// Renderer/specialfx.h:64 / :79, byte_size 0x58 / 0x01:
// CMotionBlurStreaks is static-only). All 4 ledger
// CMotionBlurStreaks symbols reimplemented in
// MotionBlurStreaks.cpp from the arm64 disassembly of the
// locked target (libGTASA.so SHA-256 12527bfd...): Init
// 0x6E41A0, RegisterStreak 0x6E4978, Update 0x6E4B48,
// Render 0x6E5180. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// DWARF here carries no member DIEs (only class name, size
// and decl line, TERAMATI), so member names/types below are
// INFERENSI from the disassembly of these four functions
// plus CRegisteredMotionBlurStreak::{Update,Render}
// (0x6E6724/0x6E6790, read only); every offset, width and
// access pattern is TERAMATI:
// - id is the uint64 slot key (0 = free slot).
// - colour bytes at +0x08..+0x0B are written from the four
//   uint8 RegisterStreak args in order; +0x0B is the alpha
//   faded by CRegisteredMotionBlurStreak::Render.
// - aPosition1[3]/aPosition2[3] are the two streak
//   endpoints with two history steps: RegisterStreak writes
//   [0] of each, Update shifts [0]->[1]->[2], and the
//   per-streak Render draws segment i (i = 0,1) between
//   history i and i+1 of both endpoints.
// - bUpdated[3] at +0x54..+0x56 ages with the positions;
//   segment i draws only while bUpdated[i] and
//   bUpdated[i+1] are both nonzero. +0x57 padding is never
//   written by any of the six functions (TERAMATI).
//
// CRegisteredMotionBlurStreak::{Update,Render} are a
// separate ledger class (2 rows) and are NOT implemented
// here; they are only declared. CMotionBlurStreaks::Update
// inlines the per-streak Update body behind an id check
// the out-of-line copy lacks; CMotionBlurStreaks::Render
// calls the out-of-line per-streak Render (TERAMATI).
//
// Quirks kept (TERAMATI, see .cpp):
// - Init zeroes only the 4 ids; everything else stays
//   stale.
// - RegisterStreak on an existing id does not clear
//   bUpdated[1]/[2]; only a fresh slot gets them zeroed.
//   Registering id 0 matches the first free slot and
//   leaves it "free" (id stays 0) with bUpdated[0] set.
// - A streak survives two Updates after its last
//   RegisterStreak, then its id is cleared; the position
//   shift and byte ageing still run on that final Update.
// - Render sets its render states lazily on the first
//   active streak and resets only two of them (8->1,
//   12->0) at the end; fog/blend/texture states are left
//   as set. The fog colour packs the uint16 sky-bottom
//   channels unmasked, so values above 255 spill into the
//   neighbouring channel bits.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/SpecialFX.cpp and tests/test_special_fx.cpp
//   reach aStreaks/Update/Render/RegisterStreak through
//   asm-labelled raw storage (uint8[4][0x58]); same
//   symbols, so this links, but they should switch to this
//   header and drop the "not yet reversed" notes.
// - Core/Entity.cpp and Vehicles/Plane.h carry minimal
//   local CMotionBlurStreaks declarations (RegisterStreak
//   only, identical mangling); replace with this header.
// - CRGBA comes from Core/TimeCycle.h (trivial default
//   ctor, so the aStreaks BSS array needs no dynamic
//   init); Renderer/Sprite2d.h's CRGBA copy declares a
//   user ctor/dtor and cannot be included next to
//   TimeCycle.h (redefinition) -- one copy must win.
// - tests/collision_stubs.cpp weak-stubs
//   RegisterStreak/Update/Render/aStreaks (one stub uses
//   host `unsigned long` m, the original is u_native y);
//   the strong definitions here win where mangling
//   matches.

struct CRegisteredMotionBlurStreak {
    unsigned long long id;  // 0x00 (0 = free slot;
                            // u_native y, not uint64 m)
    CRGBA colour;           // 0x08
    CVector aPosition1[3];  // 0x0C, [0] current, [1]/[2] history
    CVector aPosition2[3];  // 0x30
    bool bUpdated[3];       // 0x54, ages with the positions
    // 0x57 padding

    // 0x6E6724 / 0x6E6790, separate ledger class; declared
    // only (see header note). Update has no id check in
    // the original.
    void Update();
    void Render();
};

VALIDATE_SIZE(CRegisteredMotionBlurStreak, 0x58);
VALIDATE_OFFSET(CRegisteredMotionBlurStreak, id, 0x00);
VALIDATE_OFFSET(CRegisteredMotionBlurStreak, colour, 0x08);
VALIDATE_OFFSET(CRegisteredMotionBlurStreak, aPosition1, 0x0C);
VALIDATE_OFFSET(CRegisteredMotionBlurStreak, aPosition2, 0x30);
VALIDATE_OFFSET(CRegisteredMotionBlurStreak, bUpdated, 0x54);

class CMotionBlurStreaks {
public:
    static CRegisteredMotionBlurStreak aStreaks[4]; // 0xCFA7C0

    static void Init(); // 0x6E41A0
    // Finds the slot with this id, else the first free
    // slot, else drops the streak silently (TERAMATI).
    static void RegisterStreak(unsigned long long id, uint8 r, uint8 g,
                               uint8 b, uint8 a,
                               CVector position1,
                               CVector position2); // 0x6E4978
    static void Update(); // 0x6E4B48
    static void Render(); // 0x6E5180
};

VALIDATE_SIZE(CMotionBlurStreaks, 0x1);
