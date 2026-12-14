#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexTurnToFaceEntityOrCoord — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:1553, size
// 0x38). All 15 ledger symbols reimplemented in
// TaskComplexTurnToFaceEntityOrCoord.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 920. The subtask is a CTaskSimpleAchieveHeading
// (built inline, size 0x20) towards the entity position or
// m_vTarget. CreateNextSubTask always finishes (nullptr);
// ControlSubTask only updates the subtask in entity mode and
// is a plain "keep subtask" in coord mode (quirks, TERAMATI).
// Serialize does not store m_fHeadingChangeRateFrac /
// m_fHeadingTolerance; CreateTask rebuilds them from the
// CTaskSimpleAchieveHeading statics (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical CTaskComplex copy in TaskManager.h must not be
//   included in the same TU); CTask/CEntity/CPed come from
//   TaskAttack.h via it.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline AchieveHeading subtask gets its vtable pointer
//   from a weak extern reference to the original vtable
//   symbol, so host tests link without stubbing it.

class CTaskComplexTurnToFaceEntityOrCoord : public CTaskComplex {
public:
    // m_vTarget is left as whatever the allocation contained
    // (quirk, TERAMATI). Registers a reference on entity when
    // non-null; m_bFacingEntity is set even for a null entity.
    // Parameter names INFERENSI from the member assignment
    // order and the CreateTask statics (DWARF leaves them
    // unnamed const floats).
    CTaskComplexTurnToFaceEntityOrCoord(
        CEntity* entity, float headingChangeRateFrac,
        float headingTolerance); // 0x63BB6C (C1/C2)
    CTaskComplexTurnToFaceEntityOrCoord(
        const CVector& target, float headingChangeRateFrac,
        float headingTolerance); // 0x63BBD0 (C1/C2)
    ~CTaskComplexTurnToFaceEntityOrCoord() override;
    // 0x63BC30 (D1/D2) / D0 0x63BC70

    CTask* Clone() const override;        // 0x63FF98
    int32 GetTaskType() const override;   // 0x640054, returns 920
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x63BCB8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x63BCC0
    CTask* ControlSubTask(CPed* ped) override;     // 0x63BE80
    void Serialize() override;                     // 0x64005C

    static CTask* CreateTask(); // 0x589FBC

    // No null check on m_pEntity in entity mode (quirk,
    // TERAMATI), unlike CreateFirstSubTask/ControlSubTask.
    float ComputeTargetHeading(CPed* ped) const; // 0x63BDD4

public: // private in the original (DWARF)
    CEntity* m_pEntity;   // 0x18
    bool m_bFacingEntity; // 0x20 (pad 0x21..0x23 untouched)
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_vTarget untouched in the entity ctor
    // (quirk above), so it may not be defaulted.
    union { CVector m_vTarget; };    // 0x24
    float m_fHeadingChangeRateFrac;  // 0x30
    float m_fHeadingTolerance;       // 0x34
};
VALIDATE_SIZE(CTaskComplexTurnToFaceEntityOrCoord, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexTurnToFaceEntityOrCoord, m_pEntity,
                0x18);
VALIDATE_OFFSET(CTaskComplexTurnToFaceEntityOrCoord,
                m_bFacingEntity, 0x20);
VALIDATE_OFFSET(CTaskComplexTurnToFaceEntityOrCoord, m_vTarget,
                0x24);
VALIDATE_OFFSET(CTaskComplexTurnToFaceEntityOrCoord,
                m_fHeadingChangeRateFrac, 0x30);
VALIDATE_OFFSET(CTaskComplexTurnToFaceEntityOrCoord,
                m_fHeadingTolerance, 0x34);
#pragma GCC diagnostic pop
