#pragma once

#include "EntitySeekPosCalculator.h" // canonical base + CVector

// CEntitySeekPosCalculatorRadiusAngleOffset — original in
// Task/TaskSeekEntity.h (DWARF decl line 54, byte size 0x10;
// there is no Task/TaskSeekEntity.h in the repo yet, so this
// header reuses the canonical EntitySeekPosCalculator.h base
// instead of duplicating it). The single ledger symbol,
// ComputeEntitySeekPos (0x6626B4, 248 bytes), is reimplemented
// in EntitySeekPosCalculatorRadiusAngleOffset.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public inheritance from
// CEntitySeekPosCalculator at 0x00 (vptr only, size 0x08),
// then m_fRadius (float, decl line 73) at 0x08 and m_fAngle
// (float, decl line 74) at 0x0C; sizeof is 0x10. The vtable
// (_ZTV41CEntitySeekPosCalculatorRadiusAngleOffset, 0x83B5D0,
// size 0x18) has the same single slot as the base:
// ComputeEntitySeekPos at vtable_elem_location 0 (DWARF decl
// line 68, virtual; slot relocation TERAMATI).
//
// The default ctor (decl line 58), the ctor taking
// (const float, const float) (line 62), the dtor (line 66,
// non-virtual) and GetSeekType() -> int (line 69, non-virtual)
// have no out-of-line symbol in the locked build (TERAMATI via
// nm: the only symbols for this class itself are
// ComputeEntitySeekPos and the vtable; the rest are
// CTaskComplexSeekEntity<...> instantiations), i.e. they are
// inline-only in the original. They are not declared here: the
// implicit ctor/dtor reproduce the size and vtable, and the
// member initialisers below reproduce the default ctor's
// zeroing of both floats (TERAMATI: the inlined construction
// in CTaskComplexSeekEntity<...>::Clone at 0x42BC94 stores
// vptr + xzr over +0x50..+0x60 of the seek task, i.e. the
// embedded calculator at +0x50 with m_fRadius/m_fAngle zeroed
// before Clone overwrites them). Which ctor parameter is
// radius vs angle is INFERENSI from member order; GetSeekType's
// return value is BELUM TERBUKTI from this class alone.
// Declaring them without definitions would only add undefined
// symbols; add them when a caller that needs them is reversed.
// Member accessibility is not reproduced (DWARF shows no
// DW_AT_accessibility on the members, i.e. private in the
// original); they are public here like the sibling calculators
// so tests/callers can set them without the undeclared ctor.
//
// Integration notes: TaskComplexSeekCoverUntilTargetDead.cpp
// references _ZTV41CEntitySeekPosCalculatorRadiusAngleOffset
// as a weak extern for its inline
// CTaskComplexSeekEntity<RadiusAngleOffset> construction
// (calculator embedded at seek-task +0x50, radius 1.5 at +0x58,
// angle pi at +0x5C — consistent with the layout above); the
// real vtable emitted from this class supersedes that extern
// at integration time. When Task/TaskSeekEntity.h lands, this
// class and the base belong in it instead of split headers.

class CEntitySeekPosCalculatorRadiusAngleOffset
    : public CEntitySeekPosCalculator {
public:
    float m_fRadius = 0.0f; // 0x08
    float m_fAngle = 0.0f;  // 0x0C

    // 0x6626B4. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are, and match the base.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorRadiusAngleOffset, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntitySeekPosCalculatorRadiusAngleOffset,
                m_fRadius, 0x8);
VALIDATE_OFFSET(CEntitySeekPosCalculatorRadiusAngleOffset,
                m_fAngle, 0xC);
#pragma GCC diagnostic pop
