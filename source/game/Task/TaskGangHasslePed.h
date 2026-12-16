#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskGangHasslePed — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:373, size 0x40). All 10 ledger
// symbols reimplemented in TaskGangHasslePed.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1212. CreateFirstSubTask/CreateNextSubTask build
// an inline CTaskComplexSeekEntity<Standard> subtask (size
// 0x60) seeking m_pPed at a random distance 3..5; CreateNext
// returns nullptr instead when the current subtask is type
// 1000 (kill ped on foot). m_hassleType: 0 plain speech
// (phrase 86), 1 hassle only, 2 hassle then attack — when the
// timer runs out, type 2 swaps in CTaskComplexKillPedOnFoot
// and any other type except 1 ends the task (nullptr).
// The "gangs" anim block is referenced while the player is
// far/slow (ShouldLoadGangAnims pattern, inlined here) and
// released otherwise and in the destructor.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - TaskGangHassleVehicle.cpp inline-constructs this class
//   with a weak extern reference to its vtable; point it at
//   this header at dedupe. EventHandler.cpp/
//   GroupEventHandler.cpp likewise reach the ctor via asm
//   labels (BELUM TERBUKTI, not checked line by line).
// - CPed is forward-declared only; the .cpp reaches ped/player
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline SeekEntity subtask gets its vtable pointers
//   from weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.

class CTaskGangHasslePed : public CTaskComplex {
public:
    // Registers a reference on ped when non-null. The padding
    // at 0x2D is left as whatever the allocation contained
    // (quirk, TERAMATI); the timer is fully zeroed.
    CTaskGangHasslePed(CPed* ped, int32 hassleType,
                       int32 hassleTimeMin,
                       int32 hassleTimeMax); // 0x62D1E0 (C1/C2)
    ~CTaskGangHasslePed() override; // 0x62D268 / D0 0x62D2C4

    // Fresh task from ped/type/min/max only; timer and
    // m_animsReferenced are not copied (TERAMATI).
    CTask* Clone() const override;      // 0x6311CC
    int32 GetTaskType() const override; // 0x631244, returns 1212
    // ped is never read; rand() is consumed before the
    // subtask-type check, and the subtask is dereferenced
    // with no null check (quirks, TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62D328
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62D428
    CTask* ControlSubTask(CPed* ped) override;     // 0x62D560

public: // protected in the original (INFERENSI)
    CPed* m_pPed;              // 0x18
    int32 m_hassleType;        // 0x20
    int32 m_hassleTimeMin;     // 0x24
    int32 m_hassleTimeMax;     // 0x28
    uint8 m_animsReferenced;   // 0x2C (bool8)
    uint8 m_pad2D[3];          // 0x2D, untouched by ctor
    CTaskTimer m_timer;        // 0x30
    uint8 m_pad3C[4];          // 0x3C
};
VALIDATE_SIZE(CTaskGangHasslePed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskGangHasslePed, m_pPed, 0x18);
VALIDATE_OFFSET(CTaskGangHasslePed, m_hassleType, 0x20);
VALIDATE_OFFSET(CTaskGangHasslePed, m_hassleTimeMin, 0x24);
VALIDATE_OFFSET(CTaskGangHasslePed, m_hassleTimeMax, 0x28);
VALIDATE_OFFSET(CTaskGangHasslePed, m_animsReferenced, 0x2C);
VALIDATE_OFFSET(CTaskGangHasslePed, m_timer, 0x30);
#pragma GCC diagnostic pop
