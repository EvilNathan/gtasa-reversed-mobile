#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexHitPedWithCar — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:266, size 0x38). All 16 ledger
// symbols reimplemented in TaskComplexHitPedWithCar.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 505. CreateFirstSubTask picks by impulse:
// > ms_fMinDieImpulse (12, player 20) kill (506), else
// > ms_fMinDamageImpulse (6, player 10) or impulse >
// ms_fMinVertDamageImpulse (3) with ped float at +0x138 <
// -0.8f (name BELUM TERBUKTI, vertical speed INFERENSI) hurt
// (507), else evasive step (502) along m_vMoveDir. Subtask
// 414 is a CTaskSimpleHitFromBehind built inline over a
// CTaskSimpleRunAnim base; 200 is CTaskSimpleNone inline;
// 208/507-then-done create CTaskComplexFallAndGetUp with
// anim {25,24,27}[m_iPedHitSide-1], 26 out of range (table
// 0x760618, TERAMATI). Clone/Serialize drop m_iPedHitSide,
// m_iDownTime and m_vMoveDir (ctor resets down time to 1000,
// the rest is allocation garbage in the original; quirks,
// TERAMATI). ms_iDownTime is a const float in DWARF despite
// the name (1000.0f at 0x7605C8).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU); CTask/CPed/CVehicle
//   forward declarations come from TaskAttack.h via it.
// - Events/EventHandler.cpp already declares the ctor and
//   ComputeEvasiveStepMoveDir via asm labels, and
//   tests/collision_stubs.cpp weak-stubs both; replace those
//   with this header at dedupe.
// - CPed/CVehicle are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. Inline-built subtasks (200/414/502/506/507) get
//   their vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CTaskComplexHitPedWithCar : public CTaskComplex {
public:
    static const float ms_iDownTime; // 0x7605C8, 1000.0f
    static const float ms_fMinDamageImpulse; // 0x7605CC, 6
    static const float ms_fMinDieImpulse;    // 0x7605D0, 12
    static const float
        ms_fMinPlayerDamageImpulse; // 0x7605D4, 10
    static const float ms_fMinPlayerDieImpulse; // 0x7605D8, 20
    static const float
        ms_fMinVertDamageImpulse; // 0x7605DC, 3

    // m_iPedHitSide/m_vMoveDir are left as whatever the
    // allocation contained (quirk, TERAMATI; the union below
    // keeps our CVector from zeroing m_vMoveDir). Registers a
    // reference on vehicle when non-null. The impulse arg is
    // const float in DWARF (same mangling).
    CTaskComplexHitPedWithCar(CVehicle* vehicle, float impulse);
    // 0x61BF88 (C1/C2)
    ~CTaskComplexHitPedWithCar() override; // 0x61BFF4/D0 0x61C034

    CTask* Clone() const override;      // 0x620CC4
    int32 GetTaskType() const override; // 0x620D34, returns 505
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61C07C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61C2D8
    CTask* ControlSubTask(CPed* ped) override;     // 0x61C2D0
    void Serialize() override;                     // 0x620D3C

    // Declared in DWARF (TaskCollisionResponse.h:294) but
    // inlined at every call site in the locked build; body
    // INFERENSI. No ledger symbol.
    CVehicle* GetVehicle() const { return m_pVehicle; }

    // Static in the original (no this, TERAMATI 0x61C4C8).
    // side = ComputeEntityHitSide(ped, vehicle); 0: matrix
    // vec at +0x10, 1: -vec at +0x00, 2: -vec at +0x10,
    // 3: vec at +0x00 (vehicle matrix ptr at vehicle+0x18,
    // no null check). Side > 3 returns register garbage in
    // the original; ours returns a zero vector (deviation,
    // recorded in the .cpp).
    static CVector ComputeEvasiveStepMoveDir(const CPed& ped,
                                             CVehicle* vehicle);

    static CTask* CreateTask(); // 0x586420

public: // protected in the original (INFERENSI, DWARF order)
    CVehicle* m_pVehicle;      // 0x18
    float m_fImpulseMagnitude; // 0x20
    int32 m_iPedHitSide;       // 0x24
    int32 m_iDownTime;         // 0x28
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_vMoveDir untouched in the ctor.
    union { CVector m_vMoveDir; }; // 0x2C

    CTask* CreateSubTask(int32 type); // 0x61C108
    bool HitKillsPed(CPed* ped) const; // 0x61C418
    bool HitHurtsPed(CPed* ped) const; // 0x61C458
};
VALIDATE_SIZE(CTaskComplexHitPedWithCar, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexHitPedWithCar, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexHitPedWithCar, m_fImpulseMagnitude,
                0x20);
VALIDATE_OFFSET(CTaskComplexHitPedWithCar, m_iPedHitSide, 0x24);
VALIDATE_OFFSET(CTaskComplexHitPedWithCar, m_iDownTime, 0x28);
VALIDATE_OFFSET(CTaskComplexHitPedWithCar, m_vMoveDir, 0x2C);
#pragma GCC diagnostic pop
