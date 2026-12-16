#include "TaskSimpleSetCharIgnoreWeaponRangeFlag.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x584 m_nPedFlags (CPedFlags, 0x10 bytes; first
//   qword loaded and stored back unchanged), +0x58C second
//   qword of the flags, bit 41 is bIgnoreWeaponRange (word at
//   +0x590 bit 9 — bit order TERAMATI from DWARF via
//   Peds/Ped.h, and the bfi #41 here).

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleSetCharIgnoreWeaponRangeFlag;

} // namespace

CTask* Self::Clone() const {
    // Original: CTask::operator new(0x18), CTaskSimple ctor,
    // raw byte at 0x10 stored unmasked, vptr (TERAMATI). The
    // inline ctor here does exactly that; padding stays as
    // allocated (quirk, TERAMATI).
    return new Self(m_bIgnoreRange);
}

int32 Self::GetTaskType() const { return 1033; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    uint64 flagsLow = At<uint64>(ped, 0x584);
    uint64 flagsHigh = At<uint64>(ped, 0x58C);
    // Only bit 41 of the high qword is replaced, from the
    // masked byte (bfi #41, TERAMATI); every other bit of
    // both qwords is preserved.
    flagsHigh = (flagsHigh & ~(uint64(1) << 41)) |
                (uint64(m_bIgnoreRange & 1) << 41);
    // The low qword is stored back unchanged, before the high
    // qword itself is stored (quirk, TERAMATI; volatile so the
    // write-back is not optimised away).
    At<volatile uint64>(ped, 0x584) = flagsLow;
    At<uint64>(ped, 0x58C) = flagsHigh;
    return true;
}
