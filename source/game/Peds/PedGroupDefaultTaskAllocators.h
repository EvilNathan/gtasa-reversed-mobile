#pragma once

#include "../../core/Types.h"
#include "PedGroup.h" // canonical CPedGroup header
#include "PedGroupDefaultTaskAllocatorChat.h"
#include "PedGroupDefaultTaskAllocatorRandom.h"
#include "PedGroupDefaultTaskAllocatorSitInLeaderCar.h"
// The three headers above reuse the base
// CPedGroupDefaultTaskAllocator + StandStill from
// PedGroupDefaultTaskAllocatorStandStill.h (which includes
// PedGroup.h); the repo's PedGroup.h defines CPedGroup only,
// not the allocator family (TERAMATI, checked), so no
// definition is duplicated here.

// CPedGroupDefaultTaskAllocators — original in
// Peds/PedGroup.cpp, decl Peds/PedGroup.h:243 (DWARF, size
// 0x01, no instance members; only statics). The single
// ledger function Get (0x5AC804, 32 bytes) is reimplemented
// in PedGroupDefaultTaskAllocators.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Ctor (PedGroup.h:247, public) has no symbol in the locked
// build, so it was inline/defaulted in the original header
// (INFERENSI) and is defaulted here. Get (PedGroup.h:250)
// is static (mangled _ZN30...3GetEi, no this) returning
// const CPedGroupDefaultTaskAllocator* (DWARF type
// TERAMATI); defined at PedGroup.cpp:722 and also inlined
// into CPedGroupIntelligence::SetDefaultTaskAllocatorType
// (call line 832, TERAMATI).
//
// The six singleton statics (PedGroup.h:252-257, each
// 0x08, BSS) in declaration order: followAnyMeans
// 0xC8C120, followLimited 0xC8C128, standStill 0xC8C130,
// chat 0xC8C138, random 0xC8C140, sitInLeaderCar 0xC8C148.
// Quirk (TERAMATI): declaration/BSS order puts random
// before sitInLeaderCar, but Get's table (and GetType
// values) order sitInLeaderCar (4) before random (5).
//
// Integration conflict: FollowAnyMeans/FollowLimited are
// forward-declared only here because their headers each
// define CPedGroupDefaultTaskAllocator again and cannot be
// included together with the StandStill chain until the
// base moves into PedGroup.h at dedupe. Their two
// singleton definitions are therefore still missing (see
// .cpp); the other four are defined there.

class CPedGroupDefaultTaskAllocatorFollowAnyMeans;
class CPedGroupDefaultTaskAllocatorFollowLimited;

class CPedGroupDefaultTaskAllocators {
public:
    CPedGroupDefaultTaskAllocators() = default;

    // 0x5AC804. Returns the singleton for allocator type
    // 0..5 (followAnyMeans, followLimited, standStill,
    // chat, sitInLeaderCar, random), nullptr otherwise
    // (unsigned compare: negative types also nullptr).
    static const CPedGroupDefaultTaskAllocator* Get(int32 type);

    static CPedGroupDefaultTaskAllocatorFollowAnyMeans
        ms_followAnyMeansAllocator;   // 0xC8C120
    static CPedGroupDefaultTaskAllocatorFollowLimited
        ms_followLimitedAllocator;    // 0xC8C128
    static CPedGroupDefaultTaskAllocatorStandStill
        ms_standStillAllocator;       // 0xC8C130
    static CPedGroupDefaultTaskAllocatorChat
        ms_chatAllocator;             // 0xC8C138
    static CPedGroupDefaultTaskAllocatorRandom
        ms_randomAllocator;           // 0xC8C140
    static CPedGroupDefaultTaskAllocatorSitInLeaderCar
        ms_sitInLeaderCarAllocator;   // 0xC8C148
};
VALIDATE_SIZE(CPedGroupDefaultTaskAllocators, 0x1);
