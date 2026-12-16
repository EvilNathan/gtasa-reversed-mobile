#pragma once

#include "PedAttractor.h" // CPedAttractor, C2dEffect, SArray, CVector

// CPedParkAttractor -- declared in Peds/PedAttractor.h:441 in
// the original (DWARF), bodies in Peds/PedAttractor.cpp. Both
// ledger rows reimplemented in PedParkAttractor.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout TERAMATI: DWARF byte_size 0xD0, exactly the base size --
// no members of its own. Vtable _ZTV17CPedParkAttractor @
// 0x832560 (size 0x48, address point +0x10, RTTI slot null),
// slots TERAMATI from relocations: 0 GetType (0x5A55B8, weak in
// the original), 1 ~CPedAttractor D2 (0x5A5020 -- the original
// has no park D1/D2 symbol; the deleting slot 2 is the weak
// park D0 0x5A55C0, base-dtor body + pool operator delete
// inlined), 3 IsAtHeadOfQueue, 4 ComputeAttractPos, 5
// ComputeAttractHeading, 6 BroadcastDeparture (all base). No
// new virtual. The C++-generated D1/D2 and typeinfo here are
// extra symbols the original optimised away / never emitted
// (known deviation, same behaviour).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PedAttractorManager.cpp pokes this class's vtable into a
//   base-constructed pool object instead of using the ctor
//   below; both routes must agree on the ms_* parameters (they
//   do: max 1, spacing 1, queue 30000, shuffle 3000, arrive
//   0.125, heading 0.1, deltas 0.1 -- TERAMATI in .rodata and
//   in the manager's parameter table). Its GetPedUsingEffect
//   swaps subtypes 8/9 (8 -> steps, 9 -> parks); that quirk
//   lives in the manager, not here.
class CPedParkAttractor : public CPedAttractor {
public:
    // .rodata constants TERAMATI (values read from the binary;
    // ms_iMaxSlots DWARF decl PedAttractor.h:460, const int;
    // the other decl lines are BELUM TERBUKTI here).
    static const int32 ms_iMaxSlots;                 // 0x75D3B0, 1
    static const float ms_fSpacing;                  // 0x75D3B4, 1.0
    static const float ms_fAchieveQueueTime;         // 0x75D3B8, 30000
    static const float ms_fAchieveQueueShuffleTime;  // 0x75D3BC, 3000
    static const float ms_fArriveRange;              // 0x75D3C0, 0.125
    static const float ms_fHeadingRange;             // 0x75D3C4, 0.1
    static const float ms_fDeltaPos;                 // 0x75D3C8, 0.1
    static const float ms_fDeltaHeading;             // 0x75D3CC, 0.1

    // Inline-only in the original (DWARF decl line 455,
    // DW_INL_inlined at 0x5A239C in the manager, no ledger
    // symbol), forwarding the ms_* parameters to the base
    // (INFERENSI from the manager's inlined construction, whose
    // argument values match the ms_* constants exactly).
    CPedParkAttractor(C2dEffect* effect, CEntity* entity,
                      int32 moveState)
        : CPedAttractor(effect, entity, moveState, ms_iMaxSlots,
                        ms_fSpacing, ms_fAchieveQueueTime,
                        ms_fAchieveQueueShuffleTime, ms_fArriveRange,
                        ms_fHeadingRange, ms_fDeltaPos,
                        ms_fDeltaHeading) {}

    ~CPedParkAttractor() override; // D0 0x5A55C0 (weak there)
    int32 GetType() const override; // 0x5A55B8, returns 8
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CPedParkAttractor, 0xD0);
VALIDATE_OFFSET(CPedParkAttractor, m_pEffect, 0x8);
VALIDATE_OFFSET(CPedParkAttractor, m_scriptName, 0x90);
#pragma GCC diagnostic pop
