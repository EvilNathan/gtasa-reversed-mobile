#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexTreatAccident — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:76, size 0x20). All 14 ledger
// symbols reimplemented in TaskComplexTreatAccident.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 101. Subtask types created/handled here: 102
// give CPR (inline-constructed), 200 task simple none
// (inline-constructed), 902 achieve heading. CreateSubTask
// returns nullptr for any other type.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - CAccident is forward-declared only here; its layout
//   (size 0x10, injured ped at +0x00) is defined in
//   TaskComplexMedicTreatInjuredPed.h, which may be included
//   alongside this header. The .cpp reaches the injured ped
//   by raw offset.
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline-constructed subtasks (102/200) get
//   their vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CAccident;

class CTaskComplexTreatAccident : public CTaskComplex {
public:
    explicit CTaskComplexTreatAccident(
        CAccident* accident); // 0x62226C
    // No own cleanup: tail-calls the base destructor
    // (TERAMATI).
    ~CTaskComplexTreatAccident() override; // 0x6222A4 / D0 0x6222A8

    CTask* Clone() const override;      // 0x62495C
    int32 GetTaskType() const override; // 0x6249A4, returns 101
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6222CC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6225D4
    // Returns m_pSubTask as-is (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x62269C
    void Serialize() override;                 // 0x6249AC

    static CTask* CreateTask(); // 0x5848FC

public: // protected in the original (INFERENSI)
    CAccident* m_pAccident; // 0x18

protected:
    CTask* CreateSubTask(int32 type,
                         const CPed* ped); // 0x6223F0
    // Heading from ped towards the midpoint of the injured
    // ped's bones 5 and 1 (TERAMATI); m_pAccident and its
    // injured ped are dereferenced unchecked (quirk).
    float ComputeHeading(const CPed& ped) const; // 0x622540
};
VALIDATE_SIZE(CTaskComplexTreatAccident, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexTreatAccident, m_pAccident, 0x18);
#pragma GCC diagnostic pop
