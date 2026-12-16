#pragma once

#include "../../core/Types.h"
#include "PedGroupDefaultTaskAllocatorStandStill.h" // base
// CPedGroupDefaultTaskAllocator + CPedGroup layout

// CPedGroupDefaultTaskAllocatorChat — original in
// Peds/PedGroup.cpp, decl Peds/PedGroup.h:186 (DWARF, size
// 0x08, no members of its own). Both ledger symbols
// reimplemented from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The base CPedGroupDefaultTaskAllocator (original
// PedGroup.h:109, DWARF size 0x08, vptr only, pure virtual
// AllocateDefaultTasks slot 0 / GetType slot 1) is reused
// from PedGroupDefaultTaskAllocatorStandStill.h, which
// currently owns its definition in this repo: the repo's
// PedGroup.h defines only CPedGroup, not the allocator
// family (TERAMATI, checked). Do not duplicate the base
// here. Integration conflict: the sibling FollowAnyMeans /
// FollowLimited headers each define the base too, so they
// must not be included together with this header until the
// base moves into PedGroup.h at dedupe.
//
// Ctor (PedGroup.h:190) has no out-of-line symbol (DWARF
// DW_INL_inlined at the ms_chatAllocator singleton), so it
// is defaulted inline here. GetType (weak 0x5B42A4,
// returns 3) likewise was in the header (INFERENSI) and is
// inline here. Vtable _ZTV33...Chat @ 0x832790, address
// point +0x10, slots TERAMATI from relocations:
// 0 AllocateDefaultTasks (0x5AC108), 1 GetType (0x5B42A4).
// AllocateDefaultTasks is the only out-of-line body (see
// PedGroupDefaultTaskAllocatorChat.cpp): it builds one
// repeating CTaskComplexSequence per present group member
// (go to own position, achieve own heading, then `count`
// rounds in which one random member chats and the rest
// stand still) and stores a Clone() of each sequence in
// the matching default ped/task pair, subject to the ped
// filter applied only at that final store.

class CPedGroupDefaultTaskAllocatorChat
    : public CPedGroupDefaultTaskAllocator {
public:
    // Inline (PedGroup.h:190, no out-of-line symbol).
    CPedGroupDefaultTaskAllocatorChat() = default;
    ~CPedGroupDefaultTaskAllocatorChat() {}

    // 0x5AC108 (1052 bytes).
    void AllocateDefaultTasks(CPedGroup* group,
                              CPed* ped) const override;
    // Weak 0x5B42A4.
    int32 GetType() const override { return 3; }
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocatorChat, 0x8);
