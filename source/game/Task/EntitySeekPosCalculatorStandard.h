#pragma once

#include "EntitySeekPosCalculator.h" // CEntitySeekPosCalculator (canonical base)

// CEntitySeekPosCalculatorStandard — original in
// Task/TaskSeekEntity.h (DWARF decl TaskSeekEntity.h:40, byte
// size 0x08). The single ledger symbol for this class,
// ComputeEntitySeekPos (0x3FECF8, 40 bytes, weak), is
// reimplemented in EntitySeekPosCalculatorStandard.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). The CTaskComplexSeekEntity<...Standard>
// template instantiations are a different class, not reversed
// here. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): derives from
// CEntitySeekPosCalculator, no data members of its own, so
// sizeof is exactly one pointer (0x08 on arm64) — just the
// inherited vptr at 0x00. The vtable
// (_ZTV32CEntitySeekPosCalculatorStandard, 0x82BE30, size 0x18)
// holds offset-to-top, RTTI and exactly one virtual slot:
// ComputeEntitySeekPos at +0x10 (relocation TERAMATI), the same
// single slot as the base. No destructor slot: the dtor is not
// virtual, matching the base header.
//
// Behaviour (disassembly TERAMATI): the seek position is the
// entity's own position, verbatim — m_pMat->tx/ty/tz when the
// entity has a matrix, else m_transform.m_translate. Quirk
// kept: `this` and the ped are never read, and there is no
// offset, radius or ground correction of any kind; "Standard"
// means seek exactly where the entity is. The z component is
// stored before x/y are loaded (see the .cpp), an ordering
// quirk preserved there.
//
// The ctor (DWARF decl TaskSeekEntity.h:44) has no ledger /
// out-of-line symbol in the locked build (TERAMATI via nm: the
// only symbols of this class are ComputeEntitySeekPos and the
// vtable; DWARF shows the ctor only as DW_INL_inlined), i.e.
// it is inline-only in the original. It is not declared here:
// the implicit ctor reproduces the size and vtable.
//
// Integration notes: several already-reversed TUs reference
// _ZTV32CEntitySeekPosCalculatorStandard as an external stub
// (e.g. Peds/GroupEventHandler.cpp, Events/EventHandler.cpp,
// Task/TaskComplexKillPedOnFootArmed.cpp) and
// tests/collision_stubs.cpp weak-stubs that vtable symbol; the
// real vtable emitted from this class supersedes those stubs
// at integration time. There is no Task/TaskSeekEntity.h in
// the repo yet; when it lands, this class and the base belong
// in it instead of these split headers.

class CEntitySeekPosCalculatorStandard
    : public CEntitySeekPosCalculator {
public:
    // 0x3FECF8. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are, and match the base.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorStandard, 0x8);
// No VALIDATE_OFFSET: there are no data members; the inherited
// vptr at 0x00 is artificial and cannot be named with offsetof,
// and size 0x8 pins it.
