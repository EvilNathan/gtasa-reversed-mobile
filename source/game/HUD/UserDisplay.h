#pragma once

#include "../../core/Types.h"
#include "../Core/CurrentVehicle.h" // CCurrentVehicle (canonical)
#include "../Core/PlaceName.h"      // CPlaceName (canonical)
#include "OnscreenTimer.h"          // COnscreenTimer (canonical)

// CUserDisplay — original in Core/user.h (DWARF decl user.h:49,
// byte_size 0x01) and Core/user.cpp; this header lives in HUD/
// per the harness assignment, not at the original path. Both
// ledger CUserDisplay rows are reimplemented in UserDisplay.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting): Init 0x504C80, Process 0x504CB8. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF, TERAMATI): an all-static class, size 0x01, no
// instance members and no vtable. The three public statics, in
// DWARF declaration order (user.h:52/56/57) which is also their
// BSS address order in the locked build:
//   PlaceName      CPlaceName      @ 0xBDC5C0 (size 0x10)
//   OnscnTimer     COnscreenTimer  @ 0xBDC5D0 (size 0x154)
//   CurrentVehicle CCurrentVehicle @ 0xBDC728 (size 0x08)
// Each static's own layout is pinned by VALIDATE_SIZE/OFFSET in
// its canonical header; statics have no offsetof, so there is
// no VALIDATE_OFFSET to add here. DWARF declares no other
// members or methods (user.h:53-55 hold nothing DWARF-visible;
// what, if anything, sits there is BELUM TERBUKTI).
//
// Behaviour summary (TERAMATI): Init() initialises PlaceName,
// OnscnTimer, then CurrentVehicle, in that order; Process()
// processes the same three in the same order. In the original
// binary PlaceName::Init, CCurrentVehicle::Init and
// CCurrentVehicle::Process are inlined into these bodies while
// COnscreenTimer::Init/Process and CPlaceName::Process are
// real calls; UserDisplay.cpp delegates to the canonical
// methods, which preserves the semantics (and quirks) exactly.

class CUserDisplay {
public:
    static CPlaceName PlaceName;           // user.h:52
    static COnscreenTimer OnscnTimer;      // user.h:56
    static CCurrentVehicle CurrentVehicle; // user.h:57

    static void Init();    // 0x504C80
    static void Process(); // 0x504CB8
};

VALIDATE_SIZE(CUserDisplay, 0x1);
