#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleDead — original in Task/TaskBasic.cpp (DWARF decl
// Task/TaskBasic.h:792, size 0x18). All 11 ledger symbols
// reimplemented in TaskSimpleDead.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 218 (0xDA); MakeAbortable always returns
// true; ProcessPed always returns false (all TERAMATI). The
// ctor sets m_bFirstTime and m_bHasDrowned from its bool arg,
// preserving the upper bits of the 0x14 byte (quirk kept).
// Clone copies only m_iTimeOfDeath/m_bHasDrowned, so the clone
// is first-time again and has no blood puddle (quirk kept).
// Serialize writes the task type, m_iTimeOfDeath and
// m_bHasDrowned (as a byte); CreateTask reads them back in
// that order. GetMaxBloodPoolRadius is declared in DWARF
// (TaskBasic.h:814) but has no out-of-line symbol in the
// locked build — it is inlined into ProcessPed (the radius
// cap there is the float with bits 0x3F400001, slightly above
// 0.75) — so it is declared but deliberately not defined here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CEvent are
//   forward-declared there. The .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names. Members are
//   public here, matching the other task headers in this tree.
// - EventHandler.cpp, TaskComplexFallToDeath.cpp and Task.cpp
//   still reach the ctor/CreateTask through local asm-label
//   declarations; they can include this header at dedupe.

class CTaskSimpleDead : public CTaskSimple {
public:
    int32 m_iTimeOfDeath;              // 0x10
    uint8 m_bFirstTime : 1;            // 0x14 bit0
    uint8 m_bHasDrowned : 1;           // 0x14 bit1
    uint8 m_bBloodPuddleCreated : 1;   // 0x14 bit2
    uint8 m_pad15[3];                  // 0x15

    CTaskSimpleDead(int32 iTimeOfDeath, bool bHasDrowned);
    // 0x5F0EF0 (C1/C2)
    ~CTaskSimpleDead() override; // 0x5F0F48 / D0 0x5F0F4C

    CTask* Clone() const override;      // 0x5FAF88
    int32 GetTaskType() const override; // 0x5FAFF4, returns 218
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FAFFC
    bool ProcessPed(CPed* ped) override;              // 0x5F0F70
    void Serialize() override;                        // 0x5FB004

    // Declared in DWARF, inlined in the locked build (no
    // symbol); see the header comment. Not defined here.
    float GetMaxBloodPoolRadius();
    static CTask* CreateTask(); // 0x584D58
};
VALIDATE_SIZE(CTaskSimpleDead, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDead, m_iTimeOfDeath, 0x10);
VALIDATE_OFFSET(CTaskSimpleDead, m_pad15, 0x15);
#pragma GCC diagnostic pop
