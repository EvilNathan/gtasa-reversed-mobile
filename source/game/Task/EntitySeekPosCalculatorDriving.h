#pragma once

#include "EntitySeekPosCalculator.h" // CEntitySeekPosCalculator (canonical base)

// CEntitySeekPosCalculatorDriving — original in
// Task/TaskSeekEntity.h (DWARF decl TaskSeekEntity.h:134, byte
// size 0x18). The single ledger symbol for this class,
// ComputeEntitySeekPos (0x6627AC, 36 bytes), is reimplemented
// in EntitySeekPosCalculatorDriving.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). The CTaskComplexSeekEntity<...Driving>
// template instantiations are a different class, not reversed
// here. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): publicly derives from
// CEntitySeekPosCalculator (base at 0x00, i.e. just the
// inherited vptr), then m_vOffset (CVector, decl
// TaskSeekEntity.h:148) at 0x08; sizeof 0x18 (0x08 + 0x0C of
// vector, tail-padded to pointer alignment). The vtable
// (_ZTV31CEntitySeekPosCalculatorDriving, 0x83B630) holds
// offset-to-top, RTTI and exactly one virtual slot:
// ComputeEntitySeekPos at +0x10 (relocation TERAMATI),
// vtable_elem_location 0 (decl :143) — the same single slot
// as the base. No destructor slot: the dtor (decl :141) is
// not virtual, matching the base header.
//
// Behaviour (disassembly TERAMATI): the whole body tail-calls
// CPedGeometryAnalyser::ComputeClearTarget(ped,
// entity position, outSeekPos), where the entity position is
// passed by reference to its live storage — &m_pMat->tx when
// a matrix is allocated, else &m_transform.m_translate (the
// CEntity::GetPosition() select, but without the copy).
// Quirk kept: m_vOffset is never read by
// ComputeEntitySeekPos, unlike the XYOffset sibling — a
// non-zero offset has no effect on the driving seek
// position. Why the member exists (set by a ctor variant /
// task code, or vestigial) is BELUM TERBUKTI from this class
// alone; the inlined default construction in
// CTaskComplexSeekEntity<Driving>::CreateTask (0x589A24)
// zeroes it (stp vptr+xzr at task+0x50, str wzr at +0x60).
//
// The ctor (decl :138), the dtor (decl :141) and
// GetSeekType() (decl :144, returns int, non-virtual) have
// no ledger / out-of-line symbol in the locked build
// (TERAMATI via nm: the only symbols of this class are
// ComputeEntitySeekPos and the vtable; DWARF shows the ctor
// only as DW_INL_inlined), i.e. they are inline-only in the
// original. They are not declared here: the implicit
// ctor/dtor reproduce the size and vtable (and CVector's
// default member initialisers zero m_vOffset, as the inlined
// construction above does), and GetSeekType's return value
// is BELUM TERBUKTI from this class alone — declaring it
// without a definition would only add an undefined symbol.
// Add it when a caller that needs it is reversed.
//
// Integration notes: there is no Task/TaskSeekEntity.h in
// the repo yet; when it lands, this class and the base
// belong in it instead of these split headers. Task.cpp
// reaches CTaskComplexSeekEntity<Driving>::CreateTask
// through an asm-label extern; that template is a different
// class and is untouched here.

class CEntitySeekPosCalculatorDriving
    : public CEntitySeekPosCalculator {
public:
    CVector m_vOffset; // 0x08, not read by ComputeEntitySeekPos

    // 0x6627AC. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are, and match the base.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorDriving, 0x18);
VALIDATE_OFFSET(CEntitySeekPosCalculatorDriving, m_vOffset, 0x8);
