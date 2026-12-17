#pragma once

#include "../../core/Types.h"

// CScriptedEffectPair -- original in Renderer/2dEffect.cpp
// (DWARF decl Renderer/2dEffect.h:674, byte_size 0x24).
// All 5 ledger rows (3 unique functions) reimplemented in
// ScriptedEffectPair.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...):
// ctor 0x6C09F8 (C1/C2), Flush 0x6C0A14, dtor 0x6C0A30
// (D1/D2). Status: reversed, NOT yet verified on device
// (verified only after a real-device test). Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF + disassembly, TERAMATI): no vtable, eight
// int members (2dEffect.h:693-701) at 0x00..0x1C, then
// m_bUsePartnerImmediately (bool, 2dEffect.h:703) at 0x20
// and 3 tail pad bytes at 0x21..0x23. Side 1 is the
// leader's effect/waiting/partner tasks and partner-use
// mode, side 2 the partner's (INFERENSI from the member
// names; the three functions here treat all eight ints
// identically).
//
// Quirks kept (TERAMATI):
// - Flush and the ctor are byte-identical in the original
//   (28 bytes each): seven ints = -1 (0x00..0x17 and 0x1C),
//   the bool byte = 0. Neither touches m_iPartnerTask2 at
//   0x18 or the pad bytes, so stale values there survive
//   both construction and Flush (device A/B wave15).
// - The dtor is a bare `ret`: it modifies nothing.
// - No external calls in any of the three functions.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/ScriptedEffectPairs.h currently defines this
//   same class as plain data (identical layout, no
//   methods), and Task/TaskComplexUsePairedAttractor.h
//   carries another plain-data definition that
//   Renderer/Scripted2dEffects.h reuses. Those definitions
//   cannot be reused here -- a class defined without
//   ctor/Flush/dtor declarations cannot gain them later --
//   so this header is the canonical definition (the
//   original declares the class in Renderer/2dEffect.h,
//   ahead of CScriptedEffectPairs). At integration the
//   plain definitions should be replaced by an include of
//   this header; including this header together with
//   either of them in one TU is a redefinition error
//   until then.
// - Consequence to check at integration (INFERENSI):
//   once CScriptedEffectPairs holds this class, its
//   implicit member construction/destruction will call
//   this ctor/dtor per pair where the original inlined
//   the same stores (no calls in 0x6C09A0/0x6C0A34/
//   0x6C0A8C, TERAMATI). Final state is identical,
//   including untouched pads; only the call sequence
//   differs. BELUM TERBUKTI on device.

class CScriptedEffectPair {
public:
    CScriptedEffectPair();  // 0x6C09F8 (C1/C2)
    ~CScriptedEffectPair(); // 0x6C0A30 (D1/D2), empty

    void Flush(); // 0x6C0A14

    int32 m_iEffect1;              // 0x00
    int32 m_iWaitingTask1;         // 0x04
    int32 m_iPartnerTask1;         // 0x08
    int32 m_iPartnerUseMode1;      // 0x0C
    int32 m_iEffect2;              // 0x10
    int32 m_iWaitingTask2;         // 0x14
    int32 m_iPartnerTask2;         // 0x18
    int32 m_iPartnerUseMode2;      // 0x1C
    bool m_bUsePartnerImmediately; // 0x20
    uint8 m_pad21[3];              // 0x21
};
VALIDATE_SIZE(CScriptedEffectPair, 0x24);
VALIDATE_OFFSET(CScriptedEffectPair, m_iEffect1, 0x0);
VALIDATE_OFFSET(CScriptedEffectPair, m_iWaitingTask1, 0x4);
VALIDATE_OFFSET(CScriptedEffectPair, m_iPartnerTask1, 0x8);
VALIDATE_OFFSET(CScriptedEffectPair, m_iPartnerUseMode1, 0xC);
VALIDATE_OFFSET(CScriptedEffectPair, m_iEffect2, 0x10);
VALIDATE_OFFSET(CScriptedEffectPair, m_iWaitingTask2, 0x14);
VALIDATE_OFFSET(CScriptedEffectPair, m_iPartnerTask2, 0x18);
VALIDATE_OFFSET(CScriptedEffectPair, m_iPartnerUseMode2, 0x1C);
VALIDATE_OFFSET(CScriptedEffectPair, m_bUsePartnerImmediately,
                0x20);
VALIDATE_OFFSET(CScriptedEffectPair, m_pad21, 0x21);
