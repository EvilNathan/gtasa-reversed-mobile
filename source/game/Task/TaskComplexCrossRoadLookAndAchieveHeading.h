#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexCrossRoadLookAndAchieveHeading — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:1271, size
// 0x20). All 14 ledger symbols reimplemented in
// TaskComplexCrossRoadLookAndAchieveHeading.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 227. CreateFirstSubTask builds a
// CTaskSimpleAchieveHeading (902) towards m_fHeading;
// CreateNextSubTask then builds a CTaskSimpleRunAnim (400,
// anim 4, blend 4.0, not looped) in the ped's motion anim
// group, and finishes (nullptr) after anything else.
// m_iLookDirection is stored/cloned/serialized but never read
// by any of the 14 functions (quirk, TERAMATI); its name and
// the ctor parameter name are INFERENSI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical CTaskComplex copy in TaskManager.h must not be
//   included in the same TU); CTask/CPed/CEvent come from
//   TaskAttack.h via it.
// - CPed is forward-declared only; the .cpp reads its motion
//   anim group by raw offset and reaches other externals via
//   asm labels with the original mangled names.

class CTaskComplexCrossRoadLookAndAchieveHeading
    : public CTaskComplex {
public:
    CTaskComplexCrossRoadLookAndAchieveHeading(
        int32 lookDirection, float heading); // 0x5F29C0 (C1/C2)
    ~CTaskComplexCrossRoadLookAndAchieveHeading() override;
    // 0x5F2A08 (D1/D2) / D0 0x5F2A0C

    CTask* Clone() const override;       // 0x5FB994
    int32 GetTaskType() const override;  // 0x5FB9E4, returns 227
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FB9EC
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F2ABC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F2B1C
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F2B68
    void Serialize() override;                     // 0x5FBA10

    static CTask* CreateTask(); // 0x584FDC

    // 400 -> RunAnim look, 902 -> AchieveHeading, else nullptr.
    // Access level in the original BELUM TERBUKTI.
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x5F2A30

public: // member names INFERENSI, offsets TERAMATI
    int32 m_iLookDirection; // 0x18
    float m_fHeading;       // 0x1C
};
VALIDATE_SIZE(CTaskComplexCrossRoadLookAndAchieveHeading, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexCrossRoadLookAndAchieveHeading,
                m_iLookDirection, 0x18);
VALIDATE_OFFSET(CTaskComplexCrossRoadLookAndAchieveHeading,
                m_fHeading, 0x1C);
#pragma GCC diagnostic pop
