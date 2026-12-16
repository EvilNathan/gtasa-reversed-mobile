#pragma once

#include "../../core/Types.h"
#include "PedGroup.h" // CPedGroup/CPedGroupIntelligence/CPedTaskPair

// CPedGroupDefaultTaskAllocatorStandStill — original in
// Peds/PedGroup.cpp, decl Peds/PedGroup.h:167 (DWARF, size
// 0x08, no members of its own). Both ledger symbols
// reimplemented from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The base CPedGroupDefaultTaskAllocator (PedGroup.h:109,
// DWARF size 0x08, vptr only) is defined here because no
// canonical header defines it yet: PedGroupIntelligence.h
// only forward-declares it (a forward declaration followed
// by this definition is fine; placeholder definitions
// elsewhere must merge with this one). Its ctor
// (PedGroup.h:113) and non-virtual dtor (PedGroup.h:116)
// have no symbol in the locked build, so both were inline
// in the original header (INFERENSI) and are inline here.
// AllocateDefaultTasks (PedGroup.h:118) and GetType
// (PedGroup.h:119, returns int) are pure virtual, vtable
// slots 0 and 1 (TERAMATI: DWARF vtable_elem_location and
// the StandStill vtable _ZTV39...StandStill @ 0x832770,
// address point +0x10, exactly those two slots).
//
// StandStill ctor (PedGroup.h:171) / dtor (PedGroup.h:178)
// likewise have no symbol and are inline here (INFERENSI).
// GetType (PedGroup.h:181) is a weak symbol 0x5B429C
// returning 2, so its body was in the header (INFERENSI)
// and is inline here too. AllocateDefaultTasks 0x5ABEC0 is
// the only out-of-line body (PedGroupDefaultTaskAllocator
// StandStill.cpp).

class CPed;

class CPedGroupDefaultTaskAllocator {
public:
    CPedGroupDefaultTaskAllocator() {}
    ~CPedGroupDefaultTaskAllocator() {}

    virtual void AllocateDefaultTasks(CPedGroup* group,
                                      CPed* ped) const = 0;
    virtual int32 GetType() const = 0;
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocator, 0x8);

class CPedGroupDefaultTaskAllocatorStandStill
    : public CPedGroupDefaultTaskAllocator {
public:
    CPedGroupDefaultTaskAllocatorStandStill() {}
    ~CPedGroupDefaultTaskAllocatorStandStill() {}

    // 0x5ABEC0. For each of the 8 default ped/task pairs
    // (group->m_intelligence.m_defaultPedTaskPairs, group
    // +0x378, stride 0x20): if the pair's ped is non-null
    // and either `ped` is null (all members) or equals the
    // pair's ped, store a fresh CTaskComplexBeStill in the
    // pair's task slot. See .cpp for quirks.
    void AllocateDefaultTasks(CPedGroup* group,
                              CPed* ped) const override;
    // Weak 0x5B429C.
    int32 GetType() const override { return 2; }
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocatorStandStill, 0x8);
