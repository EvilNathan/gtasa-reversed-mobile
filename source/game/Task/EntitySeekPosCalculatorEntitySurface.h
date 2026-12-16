#pragma once

#include "EntitySeekPosCalculator.h" // canonical base (original: Task/TaskSeekEntity.h)

// CEntitySeekPosCalculatorEntitySurface — original in
// Task/TaskSeekEntity.h (DWARF decl TaskSeekEntity.h:99, byte
// size 0x08). The single ledger symbol for this class,
// ComputeEntitySeekPos (0x66291C, 16 bytes), is reimplemented
// in EntitySeekPosCalculatorEntitySurface.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public inheritance from
// CEntitySeekPosCalculator at offset 0x00, no data members of
// its own, so sizeof is exactly the base's one pointer (0x08
// on arm64). The vtable
// (_ZTV37CEntitySeekPosCalculatorEntitySurface, 0x83B600,
// size 0x18) holds offset-to-top, RTTI and exactly one virtual
// slot: ComputeEntitySeekPos at vtable_elem_location 0 (DWARF
// decl TaskSeekEntity.h:108). The destructor (decl :106) is
// NOT virtual (no DW_AT_virtuality, no second slot).
//
// Behaviour (disassembly TERAMATI, see .cpp): the whole body
// drops `this`, shifts ped/entity/out into the first three
// argument registers and tail-calls
// CPedGeometryAnalyser::ComputeClosestSurfacePoint(const CPed&,
// CEntity&, CVector&) (0x5A9554, already reversed in
// Peds/PedGeometryAnalyser.h). Quirks kept: the entity arrives
// as const CEntity& but is handed to the callee as CEntity&
// (const_cast — the callee may mutate it), and the callee's
// bool result is discarded, so a failed surface computation is
// indistinguishable to the caller and `outSeekPos` is whatever
// the callee left in it.
//
// The ctor (decl :103), dtor (decl :106) and GetSeekType()
// (decl :109, returns int, non-virtual) have no out-of-line
// symbol in the locked build (TERAMATI via nm: the only
// CEntitySeekPosCalculatorEntitySurface symbols are
// ComputeEntitySeekPos, the vtable and the
// CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>
// template instantiations), i.e. they are inline-only in the
// original. They are not declared here, matching the base
// header: the implicit ctor/dtor reproduce the size and
// vtable, and GetSeekType's body/value is BELUM TERBUKTI from
// this class alone. Add it when a caller that needs it is
// reversed.
//
// Integration notes: there is no Task/TaskSeekEntity.h in the
// repo yet (TERAMATI via grep); the canonical base definition
// is EntitySeekPosCalculator.h, reused here instead of
// duplicating it. The 11 weak
// CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>
// template symbols (CreateTask, Clone, Serialize, ...) belong
// to that template, not to this class, and are out of scope;
// Task.cpp already reaches CreateTask through an asm-label
// extern and tests/collision_stubs.cpp carries a weak stub
// for it — dedupe when the template is reversed.

class CEntitySeekPosCalculatorEntitySurface
    : public CEntitySeekPosCalculator {
public:
    // 0x66291C. Parameter names are not in DWARF (BELUM
    // TERBUKTI); the types/constness are.
    void ComputeEntitySeekPos(const CPed& ped,
                              const CEntity& entity,
                              CVector& outSeekPos) const override;
};
VALIDATE_SIZE(CEntitySeekPosCalculatorEntitySurface, 0x8);
// No VALIDATE_OFFSET: there are no data members to name with
// offsetof, and the base subobject at 0x00 (DWARF
// DW_AT_data_member_location 0) is pinned by the size being
// exactly the base's size.
