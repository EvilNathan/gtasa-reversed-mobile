#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleGiveCPR — original in Task/TaskEmergencyServices.cpp
// (DWARF decl Task/TaskEmergencyServices.h:20, size 0x30). All 14
// ledger symbols reimplemented in TaskSimpleGiveCPR.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 102 (0x66). StartAnim blends assoc group 46
// / anim 260 with delta 4.0 (names ANIM_MEDIC_PED / ANIM_MEDIC_CPR
// in Animation/AnimManager.h, INFERENSI from those values).
//
// Quirks kept (TERAMATI): the ctor clears only bits 0-1 of the
// 0x10 byte, sets m_bFirstTime, and leaves m_nMedicInitialHealth
// and the padding uninitialised; Clone is a fresh ctor with the
// same accident (flags/anim/health not copied); the dtor does not
// delete the accident; ReviveDeadPed ignores its ped argument and
// dereferences m_pAccident without a null check (Serialize does
// the same); MakeAbortable dereferences the event without a null
// check whenever priority != 2, re-calling GetEventType for every
// comparison; StartAnim dereferences the BlendAnimation result
// without a null check and overwrites m_pAnim unconditionally.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CAccident is only
//   forward-declared here (complete definition in
//   TaskComplexMedicTreatInjuredPed.h); the .cpp reaches its
//   fields by raw offset. CPed/CEvent/CAnimBlendAssociation are
//   forward-declared in TaskAttack.h, likewise raw-offset in the
//   .cpp. Externals are reached via asm labels with the original
//   mangled names. Members are public here, matching the other
//   task headers in this tree.

class CAccident;

class CTaskSimpleGiveCPR : public CTaskSimple {
public:
    uint8 m_bFirstTime : 1;  // 0x10 bit0
    uint8 m_bIsFinished : 1; // 0x10 bit1
    uint8 m_pad11[7];        // 0x11 (upper bits of 0x10 survive)
    CAccident* m_pAccident;  // 0x18
    CAnimBlendAssociation* m_pAnim; // 0x20
    float m_nMedicInitialHealth;    // 0x28 (float despite m_n)
    uint8 m_pad2C[4];               // 0x2C

    explicit CTaskSimpleGiveCPR(CAccident* accident); // 0x621E98
    ~CTaskSimpleGiveCPR() override; // 0x621EE0 / D0 0x621F28

    CTask* Clone() const override;      // 0x6247E8
    int32 GetTaskType() const override; // 0x624840, returns 102
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x622114
    bool ProcessPed(CPed* ped) override;              // 0x621F78
    void Serialize() override;                        // 0x624848

    static CTask* CreateTask(); // 0x584998
    static void FinishGiveCPRAnimCB(CAnimBlendAssociation* anim,
                                    void* data); // 0x622100

    void StartAnim(CPed* ped);               // 0x6220BC
    // Ped argument is never read (TERAMATI); the injured ped
    // comes from m_pAccident.
    void ReviveDeadPed(CPed* ped) const;     // 0x622048
};
VALIDATE_SIZE(CTaskSimpleGiveCPR, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGiveCPR, m_pAccident, 0x18);
VALIDATE_OFFSET(CTaskSimpleGiveCPR, m_pAnim, 0x20);
VALIDATE_OFFSET(CTaskSimpleGiveCPR, m_nMedicInitialHealth, 0x28);
#pragma GCC diagnostic pop
