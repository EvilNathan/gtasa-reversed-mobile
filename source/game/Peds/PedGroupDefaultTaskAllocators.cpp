// CPedGroupDefaultTaskAllocators::Get reimplementation
// from the arm64 disassembly of the locked target build.
// Status: reversed, NOT verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Disassembly 0x5AC804 (32 bytes, TERAMATI):
//   cmp w0, #5; b.hi -> return nullptr   (unsigned: any
//   negative or >5 type returns nullptr, no assert/log)
//   x8 = 0x8327F0; ldr x0, [x8, w0, sxtw #3]; ret
// The pointer table at 0x8327F0 (.data.rel.ro, no symbol)
// has relocations in this order (TERAMATI):
//   [0] ms_followAnyMeansAllocator  [1] ms_followLimited
//   [2] ms_standStillAllocator      [3] ms_chatAllocator
//   [4] ms_sitInLeaderCarAllocator  [5] ms_randomAllocator
// i.e. index == the allocator's GetType() value, with
// sitInLeaderCar (4) before random (5) even though the
// statics are declared/placed random-first (quirk kept).
// Whether the original source spelled this as a table or
// a switch is BELUM TERBUKTI; the table below reproduces
// the observed relocations. Parameter name `type` is
// INFERENSI (DWARF formal name not recovered).
//
// Singleton definitions: standStill/chat/random/
// sitInLeaderCar are defined here (their complete types
// come via the StandStill header chain; ctors inline, so
// dynamic init only installs each vptr, as in the locked
// build). ms_followAnyMeansAllocator /
// ms_followLimitedAllocator are declared in the header
// but NOT defined here: their headers redefine the base
// class and cannot be included with the StandStill chain
// until the base is deduped into PedGroup.h (integration
// conflict, see header). Until then they remain external
// symbols, as PedGroupIntelligence.cpp already assumes.

#include "PedGroupDefaultTaskAllocators.h"

CPedGroupDefaultTaskAllocatorStandStill
    CPedGroupDefaultTaskAllocators::ms_standStillAllocator;
CPedGroupDefaultTaskAllocatorChat
    CPedGroupDefaultTaskAllocators::ms_chatAllocator;
CPedGroupDefaultTaskAllocatorRandom
    CPedGroupDefaultTaskAllocators::ms_randomAllocator;
CPedGroupDefaultTaskAllocatorSitInLeaderCar
    CPedGroupDefaultTaskAllocators::ms_sitInLeaderCarAllocator;

const CPedGroupDefaultTaskAllocator*
CPedGroupDefaultTaskAllocators::Get(int32 type) {
    // The two follow singletons are incomplete types here
    // (see header conflict), so their base conversion is a
    // reinterpret_cast; the base sits at offset 0 in every
    // derived allocator (TERAMATI). Drop the casts once
    // their headers can be included after dedupe.
    static const CPedGroupDefaultTaskAllocator* const table[6] = {
        reinterpret_cast<const CPedGroupDefaultTaskAllocator*>(
            &ms_followAnyMeansAllocator),
        reinterpret_cast<const CPedGroupDefaultTaskAllocator*>(
            &ms_followLimitedAllocator),
        &ms_standStillAllocator,     &ms_chatAllocator,
        &ms_sitInLeaderCarAllocator, &ms_randomAllocator,
    };
    return static_cast<uint32>(type) <= 5 ? table[type] : nullptr;
}
