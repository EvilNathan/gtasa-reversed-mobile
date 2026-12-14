#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask via
                                        // TaskAttack.h

// CTaskComplexSitDownThenIdleThenStandUp — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:1044, size
// 0x20). All 14 ledger symbols reimplemented in
// TaskComplexSitDownThenIdleThenStandUp.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. Member names/offsets are DWARF
// (TaskBasic.h:1087-1090); ms_iDuration is the static const at
// 0x75F0CC = 20000 (TERAMATI), not used by these functions.
//
// Task type 223. Sequence (TERAMATI): CreateFirstSubTask is
// CTaskSimpleStandStill (203, 100/false/false/8.0f, ctor
// inlined); after 203 it waits with another StandStill while
// m_sitOnStep is set but the "attractors" anim block
// ref is not held yet, then goes to CTaskSimpleSitIdle (221)
// directly when m_doInstantly is set, else CTaskSimpleSitDown
// (220) -> SitIdle (221) -> CTaskSimpleStandUp (222) ->
// CreateSubTask(1302), which is nullptr (task ends). The three
// sit/stand subtask ctors are likewise inlined at every site.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU); CTask from TaskAttack.h.
// - CPed/CEvent are forward-declared only (ped is never
//   dereferenced here); externals are reached via asm labels
//   with the original mangled names. The inline subtasks get
//   their vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CPed;

class CTaskComplexSitDownThenIdleThenStandUp
    : public CTaskComplex {
public:
    static const int32 ms_iDuration; // 0x75F0CC, 20000

    // duration is handed to CTaskSimpleSitIdle; sitOnStep
    // gates the "attractors" anim-block load in ControlSubTask
    // and is passed on to SitDown/SitIdle/StandUp; doInstantly
    // jumps straight to SitIdle (behaviour TERAMATI).
    // m_animsReferenced starts 0; the padding byte
    // at 0x1F is left untouched (quirk, TERAMATI).
    CTaskComplexSitDownThenIdleThenStandUp(int32 duration,
                                           uint8 sitOnStep,
                                           uint8 doInstantly);
    // 0x5F222C (C1/C2)
    // Releases the anim block ref when held (TERAMATI).
    ~CTaskComplexSitDownThenIdleThenStandUp() override;
    // 0x5F2280 / D0 0x5F22CC

    CTask* Clone() const override;      // 0x5FB5B8
    int32 GetTaskType() const override; // 0x5FB614, returns 223
    // Priority 2 forwards to the subtask untouched; any other
    // priority zeroes m_iDuration, aborts the subtask with
    // priority 0 and returns false regardless (quirk, TERAMATI).
    // No null check on the subtask.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F2320
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x5F2368
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x5F2580
    // Loads/refs the "attractors" anim block once (when
    // m_sitOnStep and not yet referenced); always returns the
    // current subtask (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x5F25D8
    void Serialize() override;                 // 0x5FB61C

    static CTask* CreateTask(); // 0x584E88

public: // protected in the original (access BELUM TERBUKTI)
    int32 m_iDuration;           // 0x18
    uint8 m_sitOnStep;       // 0x1C
    uint8 m_doInstantly;       // 0x1D
    uint8 m_animsReferenced; // 0x1E

    // 220 -> SitDown, 221 -> SitIdle, 222 -> StandUp, anything
    // else (including 1302) nullptr.
    CTask* CreateSubTask(int32 type); // 0x5F24AC
};
VALIDATE_SIZE(CTaskComplexSitDownThenIdleThenStandUp, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSitDownThenIdleThenStandUp, m_iDuration,
                0x18);
VALIDATE_OFFSET(CTaskComplexSitDownThenIdleThenStandUp,
                m_sitOnStep, 0x1C);
VALIDATE_OFFSET(CTaskComplexSitDownThenIdleThenStandUp,
                m_doInstantly, 0x1D);
VALIDATE_OFFSET(CTaskComplexSitDownThenIdleThenStandUp,
                m_animsReferenced, 0x1E);
#pragma GCC diagnostic pop
