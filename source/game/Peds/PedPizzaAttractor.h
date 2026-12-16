#pragma once

#include "PedAttractor.h" // CPedAttractor, C2dEffect, SArray, CVector

// CPedPizzaAttractor -- declared in Peds/PedAttractor.h:253 in
// the original (DWARF), bodies in Peds/PedAttractor.cpp. All 3
// ledger rows reimplemented in PedPizzaAttractor.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout TERAMATI: DWARF byte_size 0xD0, exactly the base size --
// no members of its own. Vtable _ZTV18CPedPizzaAttractor @
// 0x832438 (size 0x50, address point +0x10), slots TERAMATI from
// relocations: 0 GetType (0x5A524C, weak in the original), 1
// ~CPedAttractor D2 (0x5A5020 -- the original has no pizza D1
// symbol; the deleting slot 2 is the weak pizza D0 0x5A5254,
// base-dtor body + pool operator delete inlined), 3
// IsAtHeadOfQueue, 4 ComputeAttractPos, 5 ComputeAttractHeading,
// 6 BroadcastDeparture (all base), 7 GetHeadOfQueueWaitTime
// (0x5A5324, weak) -- a NEW virtual only this subclass adds
// (DWARF: DW_VIRTUALITY_virtual, vtable_elem_location 7, float,
// non-const; every other subclass vtable is 0x48, this one
// 0x50). The C++-generated D1/D2 here are extra symbols the
// original optimised away (known deviation, same behaviour).
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - PedAttractor.h says the ten subclasses "only override
//   GetType" (INFERENSI there); that is wrong for this class,
//   which additionally introduces virtual slot 7 (TERAMATI
//   above). Who calls slot 7 is BELUM TERBUKTI here.
// - PedAttractorManager.cpp pokes this class's vtable into a
//   base-constructed pool object instead of using the ctor below;
//   both routes must agree on the ms_* parameters (they do:
//   max 5, spacing 1, queue 30000, shuffle 3000, arrive 0.2,
//   heading 0.1, deltas 0.1 -- TERAMATI in .rodata and in the
//   manager's parameter table).
class CPedPizzaAttractor : public CPedAttractor {
public:
    // .rodata constants TERAMATI (values read from the binary).
    static const int32 ms_iMaxSlots;                 // 0x75D310, 5
    static const float ms_fSpacing;                  // 0x75D314, 1.0
    static const float ms_fAchieveQueueTime;         // 0x75D318, 30000
    static const float ms_fAchieveQueueShuffleTime;  // 0x75D31C, 3000
    static const float ms_fArriveRange;              // 0x75D320, 0.2
    static const float ms_fHeadingRange;             // 0x75D324, 0.1
    static const float ms_fDeltaPos;                 // 0x75D328, 0.1
    static const float ms_fDeltaHeading;             // 0x75D32C, 0.1
    static const float ms_fPizzaOrderTime;           // 0x75D330, 2000

    // Inline-only in the original (DWARF decl line 269,
    // DW_INL_inlined at 0x5A2208 in the manager, no ledger
    // symbol), forwarding the ms_* parameters to the base
    // (INFERENSI from the manager's inlined construction, whose
    // argument values match the ms_* constants exactly).
    CPedPizzaAttractor(C2dEffect* effect, CEntity* entity,
                       int32 moveState)
        : CPedAttractor(effect, entity, moveState, ms_iMaxSlots,
                        ms_fSpacing, ms_fAchieveQueueTime,
                        ms_fAchieveQueueShuffleTime, ms_fArriveRange,
                        ms_fHeadingRange, ms_fDeltaPos,
                        ms_fDeltaHeading) {}

    ~CPedPizzaAttractor() override; // D0 0x5A5254 (weak there)
    int32 GetType() const override;  // 0x5A524C, returns 3
    // 0x5A5324 (weak there), virtual slot 7: returns the float
    // literal 2000.0 from the literal pool at 0x74483C, this
    // ignored (quirk kept); equal to ms_fPizzaOrderTime
    // (INFERENSI that the source returned that constant).
    virtual float GetHeadOfQueueWaitTime();
};

VALIDATE_SIZE(CPedPizzaAttractor, 0xD0);
