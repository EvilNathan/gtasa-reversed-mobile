#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CVehicle/CEvent fwd

// CTaskSimpleHurtPedWithCar — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:378, size 0x20). All 11 ledger
// symbols reimplemented in TaskSimpleHurtPedWithCar.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 507, MakeAbortable always false.
// ProcessPed always returns true and never reads
// m_fImpulseMagnitude (quirk, TERAMATI): the damage is the
// fixed ms_fDamage (30.0f at 0x7605E4, loaded as an immediate
// in ProcessPed). Weapon 49 (RAMMEDBYCAR) and hit piece 3 go
// to both the damage calculator and the CEventDamage. Unlike
// CTaskSimpleKillPedWithCar, when AffectsPed is false the
// event's m_bDamageCalculated byte (+0x4A) is NOT set
// (quirk, TERAMATI), and the event is only added to the ped's
// event group when the damage response says the ped will be
// killed (response +0x08 m_bKilled, copied into
// m_bWillKillPed). Ped velocity becomes vehicle velocity
// x/y * 0.75 with z = 0, ped flag bits 0 and 36 at +0x584
// are cleared (names BELUM TERBUKTI), and the vehicle gets
// ApplyMoveForce along the normalised ped-vehicle offset
// scaled by -60*min(mass/1400, 1). No null check on
// m_pVehicle anywhere (quirk, TERAMATI): it is passed to
// ComputePedHitSide / the calculator / the event and then
// dereferenced for velocity, position and mass. Clone and
// Serialize/CreateTask do not carry m_bWillKillPed, so a
// cloned or loaded task always starts with it false
// (quirk, TERAMATI). WillKillPed is declared in DWARF
// (TaskCollisionResponse.h:403) but has no out-of-line
// symbol in the locked build; the inline body below
// returning m_bWillKillPed is INFERENSI from the name/member.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent are forward-declared there. The .cpp reaches their
//   fields by raw offset (each offset noted) and externals
//   via asm labels with the original mangled names.
// - Task.cpp and TaskComplexHitPedWithCar.cpp still reach
//   CreateTask / this task's vtable through local asm-label
//   declarations; they can include this header at dedupe.
// - ms_fDamage is constexpr here so this TU emits no data
//   symbol for it (the original is a plain const float at
//   0x7605E4); an odr-use elsewhere emits the weak inline
//   copy with the same mangled name.

class CTaskSimpleHurtPedWithCar : public CTaskSimple {
public:
    static constexpr float ms_fDamage = 30.0f; // 0x7605E4

    CVehicle* m_pVehicle;      // 0x10
    float m_fImpulseMagnitude; // 0x18
    bool m_bWillKillPed;       // 0x1C
    // 0x1D..0x1F tail padding (untouched by the ctor)

    // Registers a reference on vehicle when non-null and
    // clears m_bWillKillPed. The impulse arg is const float
    // in DWARF (same mangling).
    CTaskSimpleHurtPedWithCar(CVehicle* vehicle,
                              float impulse); // 0x61CD28 (C1/C2)
    ~CTaskSimpleHurtPedWithCar() override; // 0x61CD90/D0 0x61CDD0

    CTask* Clone() const override;      // 0x621034
    int32 GetTaskType() const override; // 0x6210A0, returns 507
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6210A8
    bool ProcessPed(CPed* ped) override;              // 0x61CE18
    void Serialize() override;                        // 0x6210B0

    // No out-of-line symbol in the locked build (inlined);
    // body INFERENSI, see header comment.
    bool WillKillPed() const { return m_bWillKillPed; }

    static CTask* CreateTask(); // 0x5865A0
};
VALIDATE_SIZE(CTaskSimpleHurtPedWithCar, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleHurtPedWithCar, m_pVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleHurtPedWithCar, m_fImpulseMagnitude,
                0x18);
VALIDATE_OFFSET(CTaskSimpleHurtPedWithCar, m_bWillKillPed, 0x1C);
#pragma GCC diagnostic pop
