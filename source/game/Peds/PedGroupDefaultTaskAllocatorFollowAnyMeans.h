#pragma once

#include "../../core/Types.h"

// CPedGroupDefaultTaskAllocatorFollowAnyMeans — original in
// Peds/PedGroup.cpp, decl Peds/PedGroup.h:128 (DWARF, size
// 0x08). Both ledger symbols (AllocateDefaultTasks 0x5ABC80,
// GetType 0x5B428C weak/inline) reimplemented here/in
// PedGroupDefaultTaskAllocatorFollowAnyMeans.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public
// CPedGroupDefaultTaskAllocator at 0x00, no data members of
// its own, size 0x08 (vptr only; no member offsets to
// validate). The base (PedGroup.h:109, DWARF size 0x08,
// vptr only) is two pure virtuals and nothing else — slot 0
// AllocateDefaultTasks (PedGroup.h:118), slot 1 GetType
// (PedGroup.h:119, returns int), ctor/dtor
// (PedGroup.h:113/116) non-virtual with no symbol in the
// locked build — and has no header of its own yet, so the
// minimal base definition lives here;
// PedGroupIntelligence.h only forward-declares it
// (compatible). Vtable
// _ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans @
// 0x832730 (address point +0x10), slots TERAMATI from
// relocations: 0 AllocateDefaultTasks (0x5ABC80), 1 GetType
// (0x5B428C, weak, returns 0; inline here as in the
// original, INFERENSI). The ctor (PedGroup.h:132) has no
// out-of-line symbol (inlined at the
// ms_followAnyMeansAllocator singleton, TERAMATI via
// nm/DWARF), so it is defaulted inline here.
//
// Behaviour (quirks TERAMATI, kept): `this` is never read.
// AllocateDefaultTasks walks the group's
// m_intelligence.m_defaultPedTaskPairs[0..6] and gives each
// pair whose m_pPed is non-null and either matches the ped
// argument or the ped argument is null a fresh
// CTaskComplexFollowLeaderAnyMeans(group,
// m_membership.m_pMembers[7] (the leader, possibly null),
// CVector(ms_offsets.m_offsets[i].x, .y, 0)), stored
// straight over pair.m_pTask — the old task is NOT deleted
// and m_iSlot/m_matchID/m_bUsedTask are untouched. Pair [7]
// instead gets a CTaskComplexWanderGang(4, direction, 5000,
// true, CTaskComplexWander::ms_fTargetRadius) under the
// same ped filter, where direction =
// trunc((rand() & 0xFFFF) * (1/65536) * 8) (fcvtzs #3),
// i.e. 0..7; rand() is called only when pair [7] matches,
// after the follower allocations (and after the leader
// task's operator new). Which task a ped gets is decided
// purely by pair index, never by membership role; the
// offset likewise follows the pair index, gaps included.
// group is dereferenced with no null check and the
// CTask::operator new result is passed to the task ctor
// unchecked.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): sibling default-allocator
// headers (StandStill, FollowLimited) each define
// CPedGroupDefaultTaskAllocator too — keep one definition,
// do not include them together. ms_offsets is declared in
// TaskComplexFollowLeaderInFormation.h but defined nowhere
// in the repo yet (BSS filled by CFollowLeaderOffSets'
// ctor, another class; weak inert stub in
// tests/collision_stubs.cpp).

class CPed;
class CPedGroup;

class CPedGroupDefaultTaskAllocator {
public:
    virtual void AllocateDefaultTasks(CPedGroup* group,
                                      CPed* ped) const = 0;
    virtual int32 GetType() const = 0;
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocator, 0x8);

class CPedGroupDefaultTaskAllocatorFollowAnyMeans
    : public CPedGroupDefaultTaskAllocator {
public:
    // Inline (PedGroup.h:132, no out-of-line symbol).
    CPedGroupDefaultTaskAllocatorFollowAnyMeans() = default;

    // 0x5ABC80
    void AllocateDefaultTasks(CPedGroup* group,
                              CPed* ped) const override;
    int32 GetType() const override { return 0; } // 0x5B428C, weak
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocatorFollowAnyMeans, 0x8);
