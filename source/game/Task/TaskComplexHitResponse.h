#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexHitResponse — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1370, size 0x20). All 11 ledger
// symbols reimplemented in TaskComplexHitResponse.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 230. CreateFirstSubTask switches on m_iHitSide
// (unsigned, ped unused) and builds the matching
// CTaskSimpleHitFrom{Front,Left,Back,Right} inline:
// CTaskSimpleRunAnim base ctor (group 0, anim 32/33/34/35,
// 4.0f, task type 404/405/403/406, "HitFrom...", false) with
// the vtable pointer then overwritten by the subclass's. Any
// other m_iHitSide (including negative) returns nullptr.
// CreateNextSubTask always returns nullptr; ControlSubTask
// returns m_pSubTask as-is. There is no MakeAbortable override
// (the CTaskComplex base one is inherited, TERAMATI: no such
// symbol in the ledger/nm). The pad word at 0x1C is untouched
// by the ctor (quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU); CTask/CPed/CEvent
//   forward declarations come from TaskAttack.h via it.
// - EventHandler.cpp and Task.cpp reach the ctor through
//   asm-label externals; replace with this header at dedupe.
// - Externals are reached via asm labels with the original
//   mangled names. The inline subtasks get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CTaskComplexHitResponse : public CTaskComplex {
public:
    explicit CTaskComplexHitResponse(int32 hitSide);
    // 0x5F2D00 (C1/C2)
    ~CTaskComplexHitResponse() override;
    // 0x5F2D38 (D1/D2) / D0 0x5F2D3C

    CTask* Clone() const override;       // 0x5FBC10
    int32 GetTaskType() const override;  // 0x5FBC58, returns 230
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F2D60
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F2D68
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F2E90
    void Serialize() override;                     // 0x5FBC60

public: // access in the original BELUM TERBUKTI
    int32 m_iHitSide;  // 0x18 (DWARF name/offset, TaskBasic.h:1402)
    uint8 m_pad1C[4];  // 0x1C, untouched by ctor (quirk)
};
VALIDATE_SIZE(CTaskComplexHitResponse, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexHitResponse, m_iHitSide, 0x18);
#pragma GCC diagnostic pop
