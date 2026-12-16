#pragma once

#include "PedAttractor.h" // CPedAttractor, C2dEffect

// CPedScriptedAttractor -- declared in Peds/PedAttractor.h:382 in
// the original (DWARF), bodies in Peds/PedAttractor.cpp. Both
// ledger rows reimplemented in PedScriptedAttractor.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout TERAMATI: DWARF byte_size 0xD0, exactly the base size --
// no members of its own (DWARF is limited: no member DIEs for
// this class were found). Vtable _ZTV21CPedScriptedAttractor @
// 0x832518 (size 0x48, address point +0x10), slots TERAMATI from
// relocations: 0 GetType (0x5A54E0, weak in the original), 1
// ~CPedAttractor D2 (0x5A5020 -- the original has no scripted D1
// symbol; the deleting slot 2 is the weak scripted D0 0x5A54E8,
// base-dtor body + pool operator delete inlined), 3
// IsAtHeadOfQueue, 4 ComputeAttractPos, 5 ComputeAttractHeading,
// 6 BroadcastDeparture (all base). The C++-generated D1/D2 here
// are extra symbols the original optimised away (known
// deviation, same behaviour).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PedAttractorManager.cpp pokes this class's vtable
//   (_ZTV21CPedScriptedAttractor) into a base-constructed pool object
//   instead of using the ctor below; both routes must agree on
//   the ms_* parameters (they do: max 1, spacing 1, queue 30000,
//   shuffle 3000, arrive 0.125, heading 0.1, deltas 0.1 --
//   TERAMATI in .rodata, in the manager's parameter table, and
//   in the inlined construction at 0x5A234C).
class CPedScriptedAttractor : public CPedAttractor {
public:
    // .rodata constants TERAMATI (values read from the binary).
    static const int32 ms_iMaxSlots;                 // 0x75D390, 1
    static const float ms_fSpacing;                  // 0x75D394, 1.0
    static const float ms_fAchieveQueueTime;         // 0x75D398, 30000
    static const float ms_fAchieveQueueShuffleTime;  // 0x75D39C, 3000
    static const float ms_fArriveRange;              // 0x75D3A0, 0.125
    static const float ms_fHeadingRange;             // 0x75D3A4, 0.1
    static const float ms_fDeltaPos;                 // 0x75D3A8, 0.1
    static const float ms_fDeltaHeading;             // 0x75D3AC, 0.1

    // Inline-only in the original (DWARF decl line 396,
    // DW_INL_inlined at 0x5A234C in the manager, no ledger
    // symbol), forwarding the ms_* parameters to the base
    // (INFERENSI from the manager's inlined construction, whose
    // argument values match the ms_* constants exactly; the
    // inlined code loads literal-pool floats, not the ms_*
    // symbols -- TERAMATI).
    CPedScriptedAttractor(C2dEffect* effect, CEntity* entity,
                          int32 moveState)
        : CPedAttractor(effect, entity, moveState, ms_iMaxSlots,
                        ms_fSpacing, ms_fAchieveQueueTime,
                        ms_fAchieveQueueShuffleTime, ms_fArriveRange,
                        ms_fHeadingRange, ms_fDeltaPos,
                        ms_fDeltaHeading) {}

    ~CPedScriptedAttractor() override; // D0 0x5A54E8 (weak there)
    int32 GetType() const override; // 0x5A54E0, returns 7
};

VALIDATE_SIZE(CPedScriptedAttractor, 0xD0);
// No own members, so no own VALIDATE_OFFSET; base offsets are
// validated in PedAttractor.h.
