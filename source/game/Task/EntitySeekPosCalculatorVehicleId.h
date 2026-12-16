#pragma once

#include "EntitySeekPosCalculator.h" // canonical base + CVector

// CEntitySeekPosCalculatorVehicleId — original in
// Task/TaskSeekEntity.h (DWARF decl line 115, byte size 0x10;
// there is no Task/TaskSeekEntity.h in the repo yet, so this
// header reuses the canonical EntitySeekPosCalculator.h base
// instead of duplicating it). The single ledger symbol,
// ComputeEntitySeekPos (0x6627D0, 332 bytes), is reimplemented
// in EntitySeekPosCalculatorVehicleId.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). The CTaskComplexSeekEntity<...VehicleId>
// template instantiations are a different class, not reversed
// here. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public inheritance from
// CEntitySeekPosCalculator at 0x00 (vptr only, size 0x08),
// then m_posId (int32, decl line 132) at 0x08; sizeof is 0x10
// (tail padding 0x0C..0x0F). The vtable
// (_ZTV33CEntitySeekPosCalculatorVehicleId, 0x83B618) has the
// same single slot as the base: ComputeEntitySeekPos at
// +0x10 (relocation TERAMATI; DWARF decl line 127, virtual,
// vtable_elem_location 0). No destructor slot: the dtor
// (decl line 125) is non-virtual, matching the base.
//
// The default ctor (decl line 119), the ctor taking int32
// (line 122) and the dtor have no out-of-line symbol in the
// locked build (TERAMATI via nm: the only symbols for this
// class itself are ComputeEntitySeekPos and the vtable), i.e.
// they are inline-only in the original. The inline bodies
// below reproduce the observed inlined code: the default
// ctor stores 0 into m_posId (TERAMATI in
// CTaskComplexSeekEntity<...VehicleId>::CreateTask at
// 0x589874, calculator embedded at task+0x50, m_posId at
// +0x58) and the int32 ctor storing its argument is
// INFERENSI (no inlined call site was checked; whether it is
// `explicit` is BELUM TERBUKTI). GetSeekType() -> int (decl
// line 128, non-virtual) is likewise inline-only and its
// return value is BELUM TERBUKTI from this class, so it is
// not declared here; add it when a caller that needs it is
// reversed.
//
// Behaviour (disassembly TERAMATI, see .cpp): m_posId selects
// one of six positions beside the entity's collision box —
// ids 0..2 on the box-min-x side, ids 3..5 on the
// box-max-x side, each 0.5 beyond the face, with a
// box-y offset of half of max.y (ids 0/3), none (ids 1/4) or
// half of min.y (ids 2/5). Which physical door/seat each id
// names is INFERENSI (front/middle/rear per side); the
// arithmetic per id is TERAMATI.

class CEntitySeekPosCalculatorVehicleId
    : public CEntitySeekPosCalculator {
public:
    int32 m_posId; // 0x08

    CEntitySeekPosCalculatorVehicleId() : m_posId(0) {}
    CEntitySeekPosCalculatorVehicleId(int32 posId)
        : m_posId(posId) {}

    // 0x6627D0. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are, and match the base.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorVehicleId, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntitySeekPosCalculatorVehicleId, m_posId, 0x8);
#pragma GCC diagnostic pop
