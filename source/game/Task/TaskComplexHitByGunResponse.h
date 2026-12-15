#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexHitByGunResponse — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1409, size 0x20). All 12 ledger
// symbols reimplemented in TaskComplexHitByGunResponse.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 231. CreateFirstSubTask switches on m_iHitSide
// (unsigned, ped unused) and builds the matching
// CTaskSimpleHitByGunFrom{Front,Left,Rear,Right} inline:
// CTaskSimpleRunAnim base ctor (group 0, anim 28/29/30/31,
// 4.0f, task type 408/409/407/410, "HitByGunFrom...", false)
// with the vtable pointer then overwritten by the subclass's.
// Any other m_iHitSide (including negative) returns nullptr.
// CreateNextSubTask always returns nullptr; ControlSubTask
// returns m_pSubTask as-is. MakeAbortable only forwards
// priorities 1/2 to the subtask (no null check, quirk) and
// returns false otherwise. The pad word at 0x1C is untouched
// by the ctor (quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU); CTask/CPed/CEvent
//   forward declarations come from TaskAttack.h via it.
// - CreateTask is declared in DWARF (TaskBasic.h:1442) but
//   has no symbol in the locked build (inlined/dead,
//   TERAMATI); declared only, no body.
// - Externals are reached via asm labels with the original
//   mangled names. The inline subtasks get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CTaskComplexHitByGunResponse : public CTaskComplex {
public:
    explicit CTaskComplexHitByGunResponse(int32 hitSide);
    // 0x5F2E98 (C1/C2)
    ~CTaskComplexHitByGunResponse() override;
    // 0x5F2ED0 (D1/D2) / D0 0x5F2ED4

    CTask* Clone() const override;       // 0x5FBD34
    int32 GetTaskType() const override;  // 0x5FBD7C, returns 231
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FBD84
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F2EF8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F2F00
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F3028
    void Serialize() override;                     // 0x5FBDA8

    // DWARF-declared, no symbol in the locked build.
    static CTask* CreateTask();

public: // access in the original BELUM TERBUKTI
    int32 m_iHitSide;  // 0x18 (DWARF name/offset)
    uint8 m_pad1C[4];  // 0x1C, untouched by ctor (quirk)
};
VALIDATE_SIZE(CTaskComplexHitByGunResponse, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexHitByGunResponse, m_iHitSide, 0x18);
#pragma GCC diagnostic pop
