#pragma once

#include "../../core/Types.h"
// Base CPedGroupDefaultTaskAllocator + CPedGroup layout.
// PedGroup.h (the original owner of the allocator family,
// DWARF decls PedGroup.h:109 base / :224 this class) does
// not define the allocator base yet in this repo; the
// StandStill header currently carries that definition, so
// it is reused here instead of duplicating it a fourth
// time. Integration: move the base into PedGroup.h, drop
// this include for PedGroup.h, and dedupe the identical
// base copies in the FollowLimited/FollowAnyMeans headers.
#include "PedGroupDefaultTaskAllocatorStandStill.h"

// CPedGroupDefaultTaskAllocatorSitInLeaderCar — original
// in Peds/PedGroup.cpp, decl Peds/PedGroup.h:224 (DWARF,
// size 0x08, no members of its own). Both ledger symbols
// reimplemented from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Ctor (PedGroup.h:228) has no out-of-line symbol (only
// inlined instances in DWARF), so it is inline here
// (INFERENSI). GetType is a weak symbol 0x5B42B4 returning
// 4, so its body was in the header (INFERENSI) and is
// inline here too. AllocateDefaultTasks 0x5AC62C is the
// only out-of-line body (key function; vtable
// _ZTV43...SitInLeaderCar @ 0x8327D0 in the locked build,
// slots 0 AllocateDefaultTasks / 1 GetType, TERAMATI).
//
// Behaviour (see .cpp for quirks): if the membership
// leader (m_pMembers[7]) or its vehicle is null, nothing
// is allocated at all. Otherwise the leader pair [7] gets
// a sequence [EnterCarAsDriver, SimpleCarDrive] and each
// follower pair [i], i < vehicle m_nMaxPassengers and
// m_pMembers[i] non-null, gets [EnterCarAsPassenger(door),
// SimpleCarDrive] — subject to the usual pair-ped filter,
// applied only after the sequence is built.

class CPedGroupDefaultTaskAllocatorSitInLeaderCar
    : public CPedGroupDefaultTaskAllocator {
public:
    CPedGroupDefaultTaskAllocatorSitInLeaderCar() {}
    ~CPedGroupDefaultTaskAllocatorSitInLeaderCar() {}

    // 0x5AC62C
    void AllocateDefaultTasks(CPedGroup* group,
                              CPed* ped) const override;
    // Weak 0x5B42B4.
    int32 GetType() const override { return 4; }
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocatorSitInLeaderCar,
              0x8);
