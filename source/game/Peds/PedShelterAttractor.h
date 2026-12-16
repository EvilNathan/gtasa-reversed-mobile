#pragma once

#include "PedAttractor.h" // CPedAttractor, C2dEffect, SArray, CVector

// CPedShelterAttractor -- declared in Peds/PedAttractor.h:286 in
// the original (DWARF), bodies in Peds/PedAttractor.cpp. All 7
// ledger rows reimplemented in PedShelterAttractor.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout TERAMATI: DWARF byte_size 0xD0, exactly the base size --
// no members of its own. Vtable _ZTV20CPedShelterAttractor @
// 0x832318 (address point +0x10), slots TERAMATI from
// relocations: 0 GetType (0x5A4E68, weak in the original), 1
// ~CPedAttractor D2 (0x5A5020 -- the original has no shelter D1
// symbol; the deleting slot 2 is the weak shelter D0 0x5A4E70,
// base-dtor body + pool operator delete inlined), 3
// IsAtHeadOfQueue, 4 ComputeAttractPos, 5 ComputeAttractHeading,
// 6 BroadcastDeparture. The C++-generated D1/D2 here are extra
// symbols the original optimised away (known deviation, same
// behaviour).
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - PedAttractor.h says the ten subclasses "only override
//   GetType" (INFERENSI there); that is wrong for this class,
//   which overrides four more virtuals (TERAMATI above).
// - PedAttractorManager.cpp pokes this class's vtable into a
//   base-constructed pool object instead of using the ctor below;
//   both routes must agree on the ms_* parameters (they do:
//   max 5, spacing 1, queue 30000, shuffle 3000, arrive 0.5,
//   heading 6.28, deltas 0.1 -- TERAMATI in .rodata and in the
//   manager's parameter table).
class CPedShelterAttractor : public CPedAttractor {
public:
    // .rodata constants TERAMATI (values read from the binary).
    static const int32 ms_iMaxSlots;                 // 0x75D2A8, 5
    static const float ms_fSpacing;                  // 0x75D334, 1.0
    static const float ms_fAchieveQueueTime;         // 0x75D338, 30000
    static const float ms_fAchieveQueueShuffleTime;  // 0x75D33C, 3000
    static const float ms_fArriveRange;              // 0x75D340, 0.5
    static const float ms_fHeadingRange;             // 0x75D344, 6.28
    static const float ms_fDeltaPos;                 // 0x75D348, 0.1
    static const float ms_fDeltaHeading;             // 0x75D34C, 0.1

    // .bss 0xC89BE0. Filled lazily by GetDisplacement with
    // ms_iMaxSlots random points in the disc of radius 2, pairwise
    // at least 1 apart; never cleared (TERAMATI).
    static SArray<CVector> ms_displacements;

    // Inline-only in the original (DWARF: DW_INL_inlined, no
    // ledger symbol), forwarding the ms_* parameters to the base
    // (INFERENSI from the manager's inlined construction, whose
    // argument values match the ms_* constants exactly).
    CPedShelterAttractor(C2dEffect* effect, CEntity* entity,
                         int32 moveState)
        : CPedAttractor(effect, entity, moveState, ms_iMaxSlots,
                        ms_fSpacing, ms_fAchieveQueueTime,
                        ms_fAchieveQueueShuffleTime, ms_fArriveRange,
                        ms_fHeadingRange, ms_fDeltaPos,
                        ms_fDeltaHeading) {}

    ~CPedShelterAttractor() override; // D0 0x5A4E70 (weak there)
    int32 GetType() const override;   // 0x5A4E68, returns 4
    // 0x5A0958: always true, ped ignored (shelter has no queue
    // order -- every registered ped counts as head).
    bool IsAtHeadOfQueue(CPed* ped) const override;
    // 0x5A0960: m_vPos + *GetDisplacement(slot); pos left
    // untouched when m_pEffect is null (quirk kept).
    void ComputeAttractPos(int32 slot, CVector& pos) const override;
    // 0x5A0B7C: uniform random heading in [0, 2pi); slot and
    // this are ignored (quirk kept).
    void ComputeAttractHeading(int32 slot,
                               float& heading) const override;
    // 0x5A0BC0: removes a queued ped and re-tasks every walking
    // ped to the freed slot; see the .cpp for the quirks.
    bool BroadcastDeparture(CPed* ped) override;

    // 0x5A09B4, static (TERAMATI: called with the slot in w0).
    // Lazily generates the displacement table on first use and
    // returns &ms_displacements.dataPtr[slot] with no bounds
    // check (quirk kept).
    static CVector* GetDisplacement(int32 slot);
};

VALIDATE_SIZE(CPedShelterAttractor, 0xD0);
