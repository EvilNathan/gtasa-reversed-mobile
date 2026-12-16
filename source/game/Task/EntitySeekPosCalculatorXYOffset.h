#pragma once

#include "EntitySeekPosCalculator.h" // canonical base + CVector

// CEntitySeekPosCalculatorXYOffset — original in
// Task/TaskSeekEntity.h (DWARF decl line 77, byte size 0x18;
// there is no Task/TaskSeekEntity.h in the repo yet, so this
// header reuses the canonical EntitySeekPosCalculator.h base
// instead of duplicating it). The single ledger symbol,
// ComputeEntitySeekPos (0x662644, 112 bytes), is reimplemented
// in EntitySeekPosCalculatorXYOffset.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public inheritance from
// CEntitySeekPosCalculator at 0x00 (vptr only, size 0x08),
// then m_vOffset (CVector, decl line 96) at 0x08; sizeof is
// 0x18 (0x08 + 0x0C, tail-padded to pointer alignment). The
// vtable (_ZTV32CEntitySeekPosCalculatorXYOffset, 0x83B5E8)
// has the same single slot as the base: ComputeEntitySeekPos
// at vtable_elem_location 0 (DWARF decl line 91, virtual).
//
// The default ctor (decl line 81), the ctor taking
// const CVector& (line 84), the dtor (line 87, non-virtual),
// SetOffset(CVector) (line 89) and GetSeekType() -> int
// (line 92, non-virtual) have no out-of-line symbol in the
// locked build (TERAMATI via nm: the only symbols for this
// class itself are ComputeEntitySeekPos and the vtable; the
// rest are CTaskComplexSeekEntity<...> instantiations), i.e.
// they are inline-only in the original. They are not declared
// here: the implicit ctor/dtor reproduce the size and vtable
// (m_vOffset value-initialises via CVector's member
// initialisers — what the inlined original default ctor left
// in m_vOffset is BELUM TERBUKTI from this function), and
// declaring the others without definitions would only add
// undefined symbols. Add them when a caller that needs them
// is reversed.
//
// Quirk kept (see .cpp): despite the XY name, all three
// offset components — z included — are added, in world axes,
// with no rotation by the entity matrix/heading.

class CEntitySeekPosCalculatorXYOffset
    : public CEntitySeekPosCalculator {
public:
    CVector m_vOffset; // 0x08

    // 0x662644. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorXYOffset, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntitySeekPosCalculatorXYOffset, m_vOffset, 0x8);
#pragma GCC diagnostic pop
