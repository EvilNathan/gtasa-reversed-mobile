#pragma once

#include "../../core/Types.h"

// CScriptedEffectPairs -- original in Renderer/2dEffect.cpp
// (DWARF decl Renderer/2dEffect.h:726, byte_size 0x94).
// All 6 ledger rows (4 unique functions) reimplemented in
// ScriptedEffectPairs.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...):
// Flush 0x6C09A0, ctor 0x6C0A34 (C1/C2), dtor 0x6C0A8C
// (D1/D2), AddPair 0x6C0B9C.
// Status: reversed, NOT yet verified on device (verified
// only after a real-device test). Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (DWARF + disassembly, TERAMATI): no vtable,
// m_iNoOfPairs (int, 2dEffect.h:740) at 0x00, m_pairs
// (CScriptedEffectPair[4], 2dEffect.h:741) at 0x04. Each
// pair (DWARF 2dEffect.h:674, size 0x24) is 8 ints then
// m_bUsePartnerImmediately (bool, 2dEffect.h:703) at +0x20
// and 3 pad bytes at +0x21..0x23.
//
// Quirks kept (TERAMATI):
// - Flush and the ctor are byte-identical in the original:
//   every pair int = -1, every bool = false, and
//   m_iNoOfPairs = 0 stored last. The pad bytes are never
//   touched by either, so stale pad bytes survive.
// - The dtor is a bare `ret`.
// - AddPair only rejects m_iNoOfPairs > 3. A negative count
//   is NOT rejected: the pair is written at
//   m_pairs[m_iNoOfPairs] (before the array). At count -1
//   the pair's bool byte lands exactly on m_iNoOfPairs's
//   low byte and is stored before the count is reloaded
//   and incremented, so adding a true pair there leaves
//   the count at -254 (0xFFFFFF01 + 1), not 0. The
//   copy is field by
//   field: the 8 ints plus the bool byte verbatim (even a
//   non-0/1 byte); the destination pad bytes are not
//   copied and keep their old values. When full (> 3) it
//   silently does nothing -- no return value, no overwrite.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task/TaskComplexUsePairedAttractor.h currently carries
//   the only other definitions of CScriptedEffectPair /
//   CScriptedEffectPairs (same layout, no methods), and
//   Renderer/Scripted2dEffects.h reuses them from there.
//   This header is the canonical Renderer home (the
//   original declares both in Renderer/2dEffect.h), so at
//   integration those definitions should be replaced by an
//   include of this header; including both definitions in
//   one TU is a redefinition error until then.
// - CScriptedEffectPair's own ctor/Flush/dtor are a
//   separate ledger class (0x6C09F8/0x6C0A14/0x6C0A30) and
//   are deliberately not declared here: the original
//   inlines them into CScriptedEffectPairs (no calls in
//   0x6C09A0/0x6C0A34/0x6C0A8C, TERAMATI), and declaring a
//   user ctor/dtor would make this class emit calls to
//   them. BELUM TERBUKTI: nothing here depends on that
//   class's eventual header beyond the layout above.

// One scripted-attractor pair (DWARF size 0x24). Plain data
// here; see the conflict note above for its own methods.
class CScriptedEffectPair {
public:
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

class CScriptedEffectPairs {
public:
    CScriptedEffectPairs();  // 0x6C0A34 (C1/C2)
    ~CScriptedEffectPairs(); // 0x6C0A8C (D1/D2), empty

    void Flush(); // 0x6C09A0
    // Silently does nothing when m_iNoOfPairs > 3; a
    // negative count writes before m_pairs (quirk above).
    void AddPair(const CScriptedEffectPair& pair); // 0x6C0B9C

    int32 m_iNoOfPairs;             // 0x00
    CScriptedEffectPair m_pairs[4]; // 0x04
};
VALIDATE_SIZE(CScriptedEffectPairs, 0x94);
VALIDATE_OFFSET(CScriptedEffectPairs, m_iNoOfPairs, 0x0);
VALIDATE_OFFSET(CScriptedEffectPairs, m_pairs, 0x4);
