#pragma once

#include "EntitySeekPosCalculator.h" // CEntitySeekPosCalculator (canonical base)

// CEntitySeekPosCalculatorFixedPos — original in
// Task/TaskSeekEntity.h (DWARF decl TaskSeekEntity.h:151, byte
// size 0x18). The single ledger symbol for this class,
// ComputeEntitySeekPos (0x66292C, 20 bytes), is reimplemented
// in EntitySeekPosCalculatorFixedPos.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). The CTaskComplexSeekEntity<...FixedPos>
// template instantiations are a different class, not reversed
// here. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): publicly derives from
// CEntitySeekPosCalculator (base at 0x00, i.e. just the
// inherited vptr), then m_vecPos (CVector, decl
// TaskSeekEntity.h:167) at 0x08; sizeof 0x18 (0x08 + 0x0C of
// vector, tail-padded to pointer alignment). The vtable
// (_ZTV32CEntitySeekPosCalculatorFixedPos, 0x83B648, size
// 0x18) holds offset-to-top, RTTI and exactly one virtual
// slot: ComputeEntitySeekPos at +0x10 (relocation TERAMATI),
// vtable_elem_location 0 (decl :163) — the same single slot
// as the base. No destructor slot: the dtor (decl :161) is
// not virtual, matching the base header.
//
// Behaviour (disassembly TERAMATI): the entity argument is
// never read. The whole body tail-calls
// CPedGeometryAnalyser::ComputeClearTarget(ped, m_vecPos,
// outSeekPos) — the fixed position stored in the calculator,
// not the entity's position, is the seek target, adjusted by
// ComputeClearTarget for the ped. Quirk kept: a caller
// passing a moved entity still gets a seek position derived
// from the stale m_vecPos captured at construction.
//
// The ctors (decl :155 default, :158 taking const CVector&),
// the dtor (decl :161) and GetSeekType() (decl :164, returns
// int, non-virtual) have no ledger / out-of-line symbol in
// the locked build (TERAMATI via nm: the only symbols of this
// class are ComputeEntitySeekPos and the vtable; DWARF shows
// the default ctor only as DW_INL_inlined), i.e. they are
// inline-only in the original. They are not declared here:
// the implicit ctor/dtor reproduce the size and vtable (and
// CVector's default member initialisers zero m_vecPos, as the
// inlined construction in e.g. TaskComplexInvestigateDisturbance
// zeroes the embedded calculator's pos before overwriting
// it), and GetSeekType's return value is BELUM TERBUKTI from
// this class alone — declaring it without a definition would
// only add an undefined symbol. Add the CVector& ctor and
// GetSeekType when a caller that needs them is reversed.
//
// Integration notes: TaskComplexInvestigateDisturbance.cpp
// references _ZTV32CEntitySeekPosCalculatorFixedPos as a weak
// extern for its inline CTaskComplexSeekEntity<FixedPos>
// construction (calculator embedded at seek-task +0x50,
// m_vecPos at +0x58 — consistent with the layout above); the
// real vtable emitted from this class supersedes that extern
// at integration time. There is no Task/TaskSeekEntity.h in
// the repo yet; when it lands, this class and the base belong
// in it instead of these split headers.

class CEntitySeekPosCalculatorFixedPos
    : public CEntitySeekPosCalculator {
public:
    CVector m_vecPos; // 0x08

    // 0x66292C. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are, and match the base.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorFixedPos, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntitySeekPosCalculatorFixedPos, m_vecPos, 0x8);
#pragma GCC diagnostic pop
