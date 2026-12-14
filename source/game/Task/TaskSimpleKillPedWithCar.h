#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CVehicle/CEvent fwd

// CTaskSimpleKillPedWithCar — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:326, size 0x20). All 13 ledger
// symbols reimplemented in TaskSimpleKillPedWithCar.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 506, MakeAbortable always false.
// ProcessPed always returns true and never reads
// m_fImpulseMagnitude (quirk, TERAMATI): the damage is the
// fixed ms_fDamage (1000.0f at 0x7605E0). It picks weapon
// 49 (RAMMEDBYCAR) or 50 (RUNOVERBYCAR) and a hit-zone value
// 4/6/9 from the ped's position relative to the vehicle
// collision box, rewrites the ped velocity in the run-over
// branches, damages the bonnet in one of them, then sends
// CEventVehicleHitAndRun + CEventDamage, jolts the pad when
// the player drives the vehicle, and applies a move force
// to the vehicle along the (normalised) ped-vehicle offset
// scaled by -100*min(mass/1400, 1). No null check on
// m_pVehicle anywhere in ProcessPed/DamageCarBonnet/
// SetPlayerPadJolt (quirk, TERAMATI; SetPlayerPadJolt only
// compares it against FindPlayerVehicle(-1, false), so a
// null vehicle matching a null player vehicle dereferences
// null). The CEventDamage hit zone is patched after
// construction while the damage calculator keeps the
// placeholder 9 (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent are forward-declared there. The .cpp reaches their
//   fields by raw offset (each offset noted) and externals
//   via asm labels with the original mangled names.
// - TaskComplexHitPedWithCar.cpp builds this task inline
//   over a weak reference to its vtable; it can use this
//   header/ctor at dedupe.
// - ms_fDamage is constexpr here so this TU emits no data
//   symbol for it (the original is a plain const float at
//   0x7605E0); an odr-use elsewhere emits the weak inline
//   copy with the same mangled name.

class CTaskSimpleKillPedWithCar : public CTaskSimple {
public:
    static constexpr float ms_fDamage = 1000.0f; // 0x7605E0

    CVehicle* m_pVehicle;      // 0x10
    float m_fImpulseMagnitude; // 0x18
    // 0x1C..0x1F tail padding (untouched by the ctor)

    // Registers a reference on vehicle when non-null. The
    // impulse arg is const float in DWARF (same mangling).
    CTaskSimpleKillPedWithCar(CVehicle* vehicle,
                              float impulse); // 0x61C554 (C1/C2)
    ~CTaskSimpleKillPedWithCar() override; // 0x61C5B8/D0 0x61C5F8

    CTask* Clone() const override;      // 0x620E7C
    int32 GetTaskType() const override; // 0x620EE4, returns 506
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x620EEC
    bool ProcessPed(CPed* ped) override;              // 0x61C724
    void Serialize() override;                        // 0x620EF4

    static CTask* CreateTask(); // 0x5864E0

    // Pad shake when FindPlayerVehicle(-1, false) is
    // m_pVehicle: freq = min((int)(speed*100*2000/mass + 80),
    // 250) with the >250 case clamped before the cast,
    // duration = 40000/freq (unsigned; freq 0 gives 0 on
    // arm64 udiv, quirk), StartShake(duration, freq, 0).
    // speed/mass are the vehicle +0x68 velocity magnitude
    // and +0xB0 float (m_fMass INFERENSI from repo layout).
    void SetPlayerPadJolt() const; // 0x61C640
    // Automobiles only (vehicle+0x738 m_vehicleType == 0):
    // RemoveBonnetInPedCollision, then the bonnet velocity
    // (+0x68) is set to ped velocity +/- right*0.1 (rand()
    // sign) + up*0.5 and it is given
    // ApplyTurnForce(up*10, forward).
    void DamageCarBonnet(const CPed* ped) const; // 0x61CC20
};
VALIDATE_SIZE(CTaskSimpleKillPedWithCar, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleKillPedWithCar, m_pVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleKillPedWithCar, m_fImpulseMagnitude,
                0x18);
#pragma GCC diagnostic pop
