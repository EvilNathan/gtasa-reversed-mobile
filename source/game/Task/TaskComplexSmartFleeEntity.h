#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexSmartFleeEntity — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:204, size 0x50). All 13 ledger
// symbols reimplemented in TaskComplexSmartFleeEntity.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 911 (0x38f). Subtask types created here: 203 stand
// still (random time, (rand() & 0xFFFF) * 2^-16 * 50) and 910
// smart flee point (built inline, move state forced to 7; the
// entity's move state is copied over it in ControlSubTask).
// CreateNextSubTask calls GetTaskType twice and discards the
// first result (quirk, TERAMATI); with no flee entity it
// returns nullptr, else 910 -> CreateSubTask(1302) (nullptr),
// 203 -> 910, anything else -> nullptr. CreateFirstSubTask
// returns nullptr when the flee entity is null. ControlSubTask
// with a null entity makes the subtask abortable (priority 0)
// and returns it. Serialize writes only the entity type/ref
// (0 for a null entity, not -1 — quirk, TERAMATI); CreateTask
// rebuilds with scream=false and the ms_* defaults.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - Local asm-label references to this class exist in
//   Events/EventHandler.cpp, Peds/PlayerPed.cpp and
//   Peds/GroupEventHandler.cpp (ctor + ms_* statics); replace
//   them with this header at dedupe. Weak inert stubs for the
//   ctor/dtor/statics also sit in tests/collision_stubs.cpp.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline 910 subtask gets its vtable pointer from a weak
//   extern reference to the original vtable symbol, so host
//   tests link without stubbing it.

class CTaskComplexSmartFleeEntity : public CTaskComplex {
public:
    static const float ms_fSafeDistance;             // 0x7606E8, 60
    static const int32 ms_iFleeTime;                 // 0x7606EC, 1000000
    static const int32 ms_iEntityPosCheckPeriod;     // 0x7606F0, 1000
    static const float ms_fEntityPosChangeThreshold; // 0x7606F4, 1

    // m_vFleePos and the padding after m_bScream are left as
    // whatever the allocation contained (quirk, TERAMATI);
    // m_iMoveState starts at 7 and the timer inactive. A
    // non-null entity is RegisterReference()d against
    // &m_pFleeEntity.
    CTaskComplexSmartFleeEntity(CEntity* fleeEntity, bool scream,
                                float safeDistance, int32 fleeTime,
                                int32 entityPosCheckPeriod,
                                float entityPosChangeThreshold);
    // 0x62686C (C1/C2)
    ~CTaskComplexSmartFleeEntity() override; // 0x626918 / D0 0x626958

    // Fresh timer/flee pos; m_iMoveState copied over the
    // ctor's 7 afterwards (TERAMATI).
    CTask* Clone() const override;      // 0x627ECC
    int32 GetTaskType() const override; // 0x627F6C, returns 911
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x626AE8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x626B58
    CTask* ControlSubTask(CPed* ped) override;     // 0x626D08
    void Serialize() override;                     // 0x627F74

    static CTask* CreateTask(); // 0x589C08

    // Inline in the original (DWARF decl only, no ledger
    // symbol); bodies INFERENSI from the names.
    const CEntity* GetFleeEntity() const { return m_pFleeEntity; }
    void SetMoveState(int32 moveState) { m_iMoveState = moveState; }

    // Protected in the original (DWARF); public here like the
    // sibling flee tasks so host tests can drive it. The 910
    // path dereferences m_pFleeEntity unchecked (quirk).
    CTask* CreateSubTask(int32 type); // 0x6269A0

public: // protected in the original (DWARF)
    CEntity* m_pFleeEntity; // 0x18
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_vFleePos untouched in the ctor.
    union { CVector m_vFleePos; }; // 0x20
    int32 m_iFleeTime;             // 0x2C
    float m_fSafeDistance;         // 0x30
    bool m_bScream;                // 0x34
    uint8 m_pad35[3];              // 0x35, untouched by ctor
    int32 m_iEntityPosCheckPeriod;     // 0x38
    float m_fEntityPosChangeThreshold; // 0x3C
    int32 m_iMoveState;                // 0x40
    CTaskTimer m_timer;                // 0x44
};
VALIDATE_SIZE(CTaskComplexSmartFleeEntity, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_pFleeEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_vFleePos, 0x20);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_iFleeTime, 0x2C);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_fSafeDistance, 0x30);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_bScream, 0x34);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity,
                m_iEntityPosCheckPeriod, 0x38);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity,
                m_fEntityPosChangeThreshold, 0x3C);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_iMoveState, 0x40);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_timer, 0x44);
#pragma GCC diagnostic pop
