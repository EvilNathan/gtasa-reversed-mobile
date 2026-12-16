#pragma once

#include "../../core/Types.h"
#include "PedGroupDefaultTaskAllocatorStandStill.h"

// CPedGroupDefaultTaskAllocatorRandom — original in
// Peds/PedGroup.cpp, decl Peds/PedGroup.h:205 (DWARF, size
// 0x08, no members of its own). Both ledger symbols
// reimplemented from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The base CPedGroupDefaultTaskAllocator (original
// Peds/PedGroup.h:109, DWARF size 0x08, vptr only, pure
// virtuals AllocateDefaultTasks slot 0 / GetType slot 1) is
// NOT defined by this repo's Peds/PedGroup.h yet (checked:
// it defines CPedGroup only; PedGroupIntelligence.h merely
// forward-declares the allocator). To avoid yet another
// duplicate definition it is reused from the sibling
// StandStill header, which also brings in PedGroup.h
// (CPedGroup layout). Integration: move the base definition
// into PedGroup.h and include that here instead; the
// FollowAnyMeans/FollowLimited headers each define the base
// too and must not be included together with this one until
// then.
//
// Random ctor (PedGroup.h:209) has no out-of-line symbol
// (DWARF: inlined at the ms_randomAllocator singleton), so
// it is defaulted inline here. GetType is a weak symbol
// 0x5B42AC returning 5, so its body was in the header
// (INFERENSI) and is inline here too.
// AllocateDefaultTasks 0x5AC524 is the only out-of-line
// body. Vtable _ZTV35CPedGroupDefaultTaskAllocatorRandom @
// 0x8327B0, address point +0x10, slots TERAMATI from
// relocations: 0 AllocateDefaultTasks, 1 GetType.
//
// Behaviour (quirks TERAMATI, kept; see .cpp): despite the
// name there is no rand() call here. Pairs [0..6] get a
// CTaskComplexGangFollower, pair [7] a
// CTaskComplexGangLeader, under the usual ped filter.

class CPedGroupDefaultTaskAllocatorRandom
    : public CPedGroupDefaultTaskAllocator {
public:
    // Inline (PedGroup.h:209, no out-of-line symbol).
    CPedGroupDefaultTaskAllocatorRandom() = default;

    // 0x5AC524. For each of the 7 follower pairs
    // (group->m_intelligence.m_defaultPedTaskPairs[i],
    // group+0x378+i*0x20) whose ped is non-null and either
    // `ped` is null or equals the pair's ped: store a fresh
    // CTaskComplexGangFollower(group,
    // m_membership.m_pMembers[7], (uint8)i,
    // CVector(ms_offsets.m_offsets[i].x, .y, 0), 10.0f),
    // then SetFollowLeader(group->m_followLeader ? 1 : 0).
    // Pair [7] under the same filter gets a fresh
    // CTaskComplexGangLeader(group).
    void AllocateDefaultTasks(CPedGroup* group,
                              CPed* ped) const override;
    // Weak 0x5B42AC.
    int32 GetType() const override { return 5; }
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocatorRandom, 0x8);
