#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (canonical)

class CPed;    // canonical definition: Core/Physical.h
class CEntity; // canonical definition: Core/Entity.h

// CEntitySeekPosCalculator — original in Task/TaskSeekEntity.h
// (DWARF decl Task/TaskSeekEntity.h:29, byte size 0x08). The
// single ledger symbol, ComputeEntitySeekPos (0x58DF18, 4
// bytes), is reimplemented in EntitySeekPosCalculator.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): the only member is the artificial
// _vptr$CEntitySeekPosCalculator at 0x00; no data members, so
// sizeof is exactly one pointer (0x08 on arm64). The vtable
// (_ZTV24CEntitySeekPosCalculator, 0x831928, size 0x18) holds
// offset-to-top, RTTI and exactly one virtual slot:
// ComputeEntitySeekPos at vtable_elem_location 0 (DWARF
// TaskSeekEntity.h:36). The destructor (decl :34) is NOT
// virtual (no DW_AT_virtuality, no second slot).
//
// Quirk kept: the base ComputeEntitySeekPos body is a bare
// `ret`. It does not read `this`, the ped or the entity, and
// it does NOT write the out vector at all — not zeroed, not
// set to the entity position. Callers get whatever the vector
// already held unless a subclass override (Standard, XYOffset,
// ...) computes a real seek position.
//
// The ctor (decl :33), dtor (decl :34) and GetSeekType()
// (decl :37, returns int, non-virtual) have no ledger /
// out-of-line symbol in the locked build (TERAMATI via nm:
// the only CEntitySeekPosCalculator symbols are
// ComputeEntitySeekPos, the vtable and the
// CTaskComplexSeekEntity<CEntitySeekPosCalculator> template
// instantiations), i.e. they are inline-only in the original.
// They are not declared here: the implicit ctor/dtor reproduce
// the size and vtable, and GetSeekType's body is BELUM
// TERBUKTI from this class alone — declaring it without a
// definition would only add an undefined symbol. Add it (and
// the seek-type enum) when a subclass that needs it is
// reversed.
//
// Integration notes: there is no Task/TaskSeekEntity.h in the
// repo yet and no other definition of this class (TERAMATI via
// grep); the CEntitySeekPosCalculatorStandard/XYOffset/etc.
// vtables referenced as externals elsewhere are subclass
// vtables, not duplicates of this definition. When the
// subclasses are reversed they should derive from this header
// instead of redefining the base.

class CEntitySeekPosCalculator {
public:
    // 0x58DF18. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are.
    virtual void ComputeEntitySeekPos(const CPed& ped,
                                      const CEntity& entity,
                                      CVector& outSeekPos) const;
};
VALIDATE_SIZE(CEntitySeekPosCalculator, 0x8);
// No VALIDATE_OFFSET: the vptr at 0x00 is artificial and
// cannot be named with offsetof; size 0x8 with no data
// members pins it.
