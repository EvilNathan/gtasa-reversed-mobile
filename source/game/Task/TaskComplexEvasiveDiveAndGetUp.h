#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CVector;
                                        // CTask/CVehicle fwd via
                                        // TaskAttack.h

// CTaskComplexEvasiveDiveAndGetUp — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:208, size 0x38). All 15 ledger
// symbols reimplemented in TaskComplexEvasiveDiveAndGetUp.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 504. Subtask chain (TERAMATI): first 902
// (AchieveHeading) when m_bAchieveHeadingFirst, else 503
// (EvasiveDive); then 503 -> 202 (Pause) -> 205 (GetUp) ->
// 1302 (finished marker, CreateSubTask returns nullptr for
// it). Pause (0x20) and EvasiveDive (0x28) subtasks are built
// inline (ctors inlined); GetUp (0x20) and AchieveHeading
// (0x20) go through their real external ctors.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU); CTask/CVehicle from TaskAttack.h.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline subtasks get their vtable pointers from weak
//   extern references to the original vtable symbols, so host
//   tests link without stubbing them.

class CPed;

class CTaskComplexEvasiveDiveAndGetUp : public CTaskComplex {
public:
    CTaskComplexEvasiveDiveAndGetUp(CVehicle* targetVehicle,
                                    int32 unconsciousTime,
                                    const CVector& diveDir,
                                    bool achieveHeadingFirst);
    // 0x61BC78 (C1/C2)
    ~CTaskComplexEvasiveDiveAndGetUp() override;
    // 0x620268 (D1/D2) / D0 0x61BD04

    CTask* Clone() const override;      // 0x620AA4
    int32 GetTaskType() const override; // 0x620B2C, returns 504
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x61BD4C
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x61BDB8
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x61BF68
    CTask* ControlSubTask(CPed* ped) override;        // 0x61BF80
    void Serialize() override;                        // 0x620B34

    static CTask* CreateTask(); // 0x586308

    // GetRadianAngleBetweenPoints(m_vDiveDir.x, m_vDiveDir.y,
    // 0, 0).
    float ComputeTargetHeading() const; // 0x61BDA8

public: // protected in the original (DWARF order)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iUnconsciousTime;   // 0x20
    CVector m_vDiveDir;         // 0x24
    bool m_bAchieveHeadingFirst; // 0x30
    uint8 m_pad31[7];           // 0x31, untouched by ctor (quirk)

    // 202 -> Pause, 205 -> GetUp, 503 -> EvasiveDive,
    // 902 -> AchieveHeading, anything else nullptr.
    // (Access in the original BELUM TERBUKTI.)
    CTask* CreateSubTask(int32 type) const; // 0x61BE5C
};
VALIDATE_SIZE(CTaskComplexEvasiveDiveAndGetUp, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEvasiveDiveAndGetUp,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEvasiveDiveAndGetUp,
                m_iUnconsciousTime, 0x20);
VALIDATE_OFFSET(CTaskComplexEvasiveDiveAndGetUp, m_vDiveDir,
                0x24);
VALIDATE_OFFSET(CTaskComplexEvasiveDiveAndGetUp,
                m_bAchieveHeadingFirst, 0x30);
#pragma GCC diagnostic pop
