#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexObserveTrafficLightsAndAchieveHeading —
// original in Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:1181,
// size 0x20). All 14 ledger symbols reimplemented in
// TaskComplexObserveTrafficLightsAndAchieveHeading.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 225. CreateFirstSubTask achieves m_fHeading
// (subtask type 902, CTaskSimpleAchieveHeading built via its
// external ctor with the AchieveHeading statics); when that
// finishes, CreateNextSubTask observes the traffic lights
// (subtask type 224, CTaskComplexObserveTrafficLights built
// inline, size 0x28); after that it finishes (nullptr).
// m_iTime is stored/cloned/serialised but never read by any
// function of this class (quirk, TERAMATI; name INFERENSI
// from the Wander call site). ControlSubTask always keeps
// the subtask. MakeAbortable only forwards priorities 1..2
// to the subtask (unchecked deref, quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CPed/CEvent are forward-declared only; externals are
//   reached via asm labels with the original mangled names.
//   The inline ObserveTrafficLights subtask gets its vtable
//   pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.

class CTaskComplexObserveTrafficLightsAndAchieveHeading
    : public CTaskComplex {
public:
    CTaskComplexObserveTrafficLightsAndAchieveHeading(
        int32 time, float heading); // 0x5F2808 (C1/C2)
    ~CTaskComplexObserveTrafficLightsAndAchieveHeading()
        override; // 0x5F2850 (D1/D2) / D0 0x5F2854

    CTask* Clone() const override;      // 0x5FB814
    int32 GetTaskType() const override; // 0x5FB864, returns 225
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FB86C
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x5F2908
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x5F296C
    CTask* ControlSubTask(CPed* ped) override;        // 0x5F29B8
    void Serialize() override;                        // 0x5FB890

    static CTask* CreateTask(); // 0x584F48

public: // protected in the original (INFERENSI)
    // 224 -> ObserveTrafficLights, 902 -> AchieveHeading,
    // anything else -> nullptr (TERAMATI).
    CTask* CreateSubTask(int32 type) const; // 0x5F2878

    int32 m_iTime;    // 0x18
    float m_fHeading; // 0x1C
};
VALIDATE_SIZE(CTaskComplexObserveTrafficLightsAndAchieveHeading,
              0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexObserveTrafficLightsAndAchieveHeading,
                m_iTime, 0x18);
VALIDATE_OFFSET(CTaskComplexObserveTrafficLightsAndAchieveHeading,
                m_fHeading, 0x1C);
#pragma GCC diagnostic pop
