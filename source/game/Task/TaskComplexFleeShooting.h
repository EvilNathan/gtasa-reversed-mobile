#pragma once

#include "../../core/Types.h"
#include "TaskComplexSmartFleeEntity.h" // base class (reversed)

// CTaskComplexFleeShooting — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:278, size 0x68, public base
// CTaskComplexSmartFleeEntity). All 11 ledger symbols (9 unique
// addresses; C1/C2 and D1/D2 alias) reimplemented in
// TaskComplexFleeShooting.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. Member names are DWARF
// (TERAMATI); members are private in the original, public here
// like the sibling flee tasks so host tests can drive them.
//
// Task type 928 (0x3a0). It flees like the base (subtasks 910
// smart flee point / 203 stand still via the inherited
// CreateSubTask) while driving the ped's secondary-0 gun task
// (1017 CTaskSimpleUseGun): with a gun task present the move
// state is 6, without it 7. Quirks kept (all TERAMATI): the
// flee entity is RegisterReference()d twice in the ctor (once
// by the inlined base, once by this class) and
// CleanUpOldReference()d twice in the dtor; Clone resets the
// move state to 7 (the base Clone copies it) and zeroes the
// gun timer; CreateNextSubTask calls GetTaskType twice and
// discards the first result, and is otherwise identical to
// the base version; CreateFirstSubTask arms the gun timer
// (active, start=now, duration=-1) without clearing
// m_bIsStopped, even when the flee entity is null;
// MakeAbortable forwards to a 1017 secondary task first
// (result discarded) and then tail-calls the subtask's
// MakeAbortable unchecked; ControlSubTask always finishes by
// tail-calling the base ControlSubTask, and its gun-timer
// expiry test is the unsigned (start+duration) <= now, so a
// stopped timer is restarted from now before the test.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Base CTaskComplexSmartFleeEntity comes from its reversed
//   header (which pulls CTaskComplex/CTaskTimer from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - TaskComplexFleeAnyMeans.cpp builds this class inline
//   (928 subtask) with a weak extern reference to this
//   vtable; replace that with this header at dedupe. Its
//   inline layout note ("entity ptr +0x58, int16 +0x60") is
//   really m_gunTimer zeroed (start/duration/active/stopped).
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.

class CTaskComplexFleeShooting
    : public CTaskComplexSmartFleeEntity {
public:
    static const int32 ms_iShootTime;        // 0x7606F8, 4000
    static const int32 ms_iShootRecoverTime; // 0x7606FC, 4000

    // m_gunTimer starts zeroed (inactive); its padding bytes
    // and m_vFleePos are left as whatever the allocation
    // contained (quirk, TERAMATI). A non-null entity is
    // registered twice against &m_pFleeEntity (quirk).
    CTaskComplexFleeShooting(CEntity* fleeEntity, bool scream,
                             float safeDistance, int32 fleeTime,
                             int32 shootTime,
                             int32 shootRecoverTime,
                             int32 entityPosCheckPeriod,
                             float entityPosChangeThreshold);
    // 0x626EDC (C1/C2)
    ~CTaskComplexFleeShooting() override; // 0x626FD4 / D0 0x62704C

    CTask* Clone() const override;      // 0x6280F8
    int32 GetTaskType() const override; // 0x6281D4, returns 928
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6270CC
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x627168
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6271D8
    CTask* ControlSubTask(CPed* ped) override;        // 0x6271F8

public: // private in the original (DWARF)
    int32 m_iShootTime;        // 0x50
    int32 m_iShootRecoverTime; // 0x54
    CTaskTimer m_gunTimer;     // 0x58
};
VALIDATE_SIZE(CTaskComplexFleeShooting, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFleeShooting, m_iShootTime, 0x50);
VALIDATE_OFFSET(CTaskComplexFleeShooting, m_iShootRecoverTime,
                0x54);
VALIDATE_OFFSET(CTaskComplexFleeShooting, m_gunTimer, 0x58);
#pragma GCC diagnostic pop
