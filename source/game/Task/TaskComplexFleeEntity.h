#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexFleeEntity — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:96, size 0x50). All 11 ledger
// symbols (9 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskComplexFleeEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 909 (0x38d). The only subtask created here is 908
// flee point (built inline from the cached m_vFleePos).
// CreateSubTask neither refreshes m_vFleePos from the entity
// nor restarts the entity-pos check timer (unlike
// SmartFleeEntity — quirk, TERAMATI); CreateFirstSubTask does
// both. CreateNextSubTask always returns nullptr: with a null
// flee entity it returns at once, otherwise it calls the
// subtask's GetTaskType once, discards the result, and still
// returns nullptr (quirk, TERAMATI; the subtask is not
// null-checked). CreateFirstSubTask dereferences the flee
// entity unchecked (quirk) and, unlike SmartFleeEntity, does
// not skip the look-at when the ped is in a vehicle.
// ControlSubTask with a null entity makes the subtask
// abortable (priority 0) and returns it; when the entity has
// moved past the threshold it retargets the flee-point
// subtask and unconditionally raises CEventSeenPanickedPed.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - Local asm-label references to this class exist in
//   Events/EventHandler.cpp (ctor + ms_* statics); replace
//   them with this header at dedupe. Weak inert stubs for the
//   ctor/statics also sit in tests/collision_stubs.cpp.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline 908 subtask gets its vtable pointer from a weak
//   extern reference to the original vtable symbol, so host
//   tests link without stubbing it.

class CTaskComplexFleeEntity : public CTaskComplex {
public:
    static const float ms_fSafeDistance;             // 0x7606CC, 60
    static const int32 ms_iFleeTime;                 // 0x7606D0, 1000000
    static const int32 ms_iEntityPosCheckPeriod;     // 0x7606D4, 1000
    static const float ms_fEntityPosChangeThreshold; // 0x7606D8, 1

    // m_vFleePos and the padding after m_bScream are left as
    // whatever the allocation contained (quirk, TERAMATI); the
    // timer starts inactive. A non-null entity is
    // RegisterReference()d against &m_pFleeEntity.
    CTaskComplexFleeEntity(CEntity* fleeEntity, bool scream,
                           float safeDistance, int32 fleeTime,
                           int32 entityPosCheckPeriod,
                           float entityPosChangeThreshold);
    // 0x625B90 (C1/C2)
    ~CTaskComplexFleeEntity() override; // 0x625C34 / D0 0x625C74

    // Fresh timer/flee pos (TERAMATI).
    CTask* Clone() const override;      // 0x627D80
    int32 GetTaskType() const override; // 0x627E18, returns 909
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x625D70
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x625D9C
    CTask* ControlSubTask(CPed* ped) override;     // 0x625F34

    // Inline in the original (DWARF decl only, no ledger
    // symbol); body INFERENSI from the name.
    const CEntity* GetFleeEntity() const { return m_pFleeEntity; }

    // Protected in the original (DWARF); public here like the
    // sibling flee tasks so host tests can drive it. Only
    // type 908 yields a subtask; anything else nullptr.
    CTask* CreateSubTask(int32 type); // 0x625CBC

public: // protected in the original (DWARF)
    CEntity* m_pFleeEntity; // 0x18
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_vFleePos untouched in the ctor.
    union { CVector m_vFleePos; }; // 0x20
    int32 m_iFleeTime;             // 0x2C
    CTaskTimer m_timer;            // 0x30
    float m_fSafeDistance;         // 0x3C
    bool m_bScream;                // 0x40
    uint8 m_pad41[3];              // 0x41, untouched by ctor
    int32 m_iEntityPosCheckPeriod;     // 0x44
    float m_fEntityPosChangeThreshold; // 0x48
    uint8 m_pad4C[4];                  // 0x4C, untouched by ctor
};
VALIDATE_SIZE(CTaskComplexFleeEntity, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFleeEntity, m_pFleeEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexFleeEntity, m_vFleePos, 0x20);
VALIDATE_OFFSET(CTaskComplexFleeEntity, m_iFleeTime, 0x2C);
VALIDATE_OFFSET(CTaskComplexFleeEntity, m_timer, 0x30);
VALIDATE_OFFSET(CTaskComplexFleeEntity, m_fSafeDistance, 0x3C);
VALIDATE_OFFSET(CTaskComplexFleeEntity, m_bScream, 0x40);
VALIDATE_OFFSET(CTaskComplexFleeEntity,
                m_iEntityPosCheckPeriod, 0x44);
VALIDATE_OFFSET(CTaskComplexFleeEntity,
                m_fEntityPosChangeThreshold, 0x48);
#pragma GCC diagnostic pop
