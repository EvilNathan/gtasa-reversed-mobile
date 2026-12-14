#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexKillPedOnFoot — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:775, size 0x50). All 15 ledger
// symbols reimplemented in TaskComplexKillPedOnFoot.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1000. It is the dispatcher: CreateFirstSubTask /
// CreateNextSubTask / ControlSubTask pick between subtask types
// 200 (none), 202 (pause while waiting for the player to be
// safe), 203 (stand still), 703 (drag ped from car), 704 (leave
// car), 719 (car drive timed), 1001 (melee, built inline),
// 1002 (armed, built inline), 1003 (destroy car, built inline),
// 1210 (signal at ped) and 1302 (abort IK, nullptr). The armed
// and melee subtasks are NOT subclasses of this class in the
// locked build (their target pointer sits at +0x18, TERAMATI);
// they are constructed field by field here, exactly as the
// original inlined their constructors.
//
// Quirks kept (TERAMATI): the ctor only writes flag bits
// 2/3/4/5/6, so m_bShotFiredByPlayerFlag, m_bNewTarget and the
// unnamed bit7 keep whatever the allocation contained; Clone
// copies only m_bAimImmediate/m_bWaitForPlayerToBeSafe (the
// rest is reset or allocation garbage) and resets the start
// time; Serialize/CreateTask carry only the target pool ref,
// dropping duration/ducking/competence; the room-to-leave-car
// timer is restarted with a literal 2000 (ms_iCheckRoomToLeave-
// CarFreq's value, INFERENSI the source used the constant) and
// its m_bIsStopped byte is left untouched by the restart.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - GangWars.cpp and Population.cpp carry local stand-in
//   declarations of this class (derived from CTask there),
//   EventHandler.cpp/GroupEventHandler.cpp reach the ctor/dtor
//   via asm labels, and tests/collision_stubs.cpp weak-stubs
//   both; replace those with this header at dedupe.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted) and
//   other externals via asm labels with the original mangled
//   names. Inline-built subtasks (200/202/1001/1002/1003/719)
//   get their vtable pointers from weak extern references to
//   the original vtable symbols, so host tests link without
//   stubbing them.

class CTaskComplexKillPedOnFoot : public CTaskComplex {
public:
    enum {
        NO_DUCKING = 0,
        DUCK_WHEN_PLAYER_SHOOTING = 1,
        DUCK_WHEN_I_SHOOT = 2,
        DUCK_RANDOMLY = 4,
    };
    enum {
        COMPETENCE_CRAP = 0,
        COMPETENCE_AVERAGE = 1,
        COMPETENCE_GOOD = 2,
    };

    static const uint32 ms_iCheckRoomToLeaveCarFreq; // 0x75EEE0, 2000

    // duration is stored at m_nDuration; competence is stored
    // truncated to int8. Registers a reference on target when
    // non-null. m_bShotFiredByPlayerFlag/m_bNewTarget are left
    // as whatever the allocation contained (quirk, TERAMATI).
    CTaskComplexKillPedOnFoot(CPed* target, int32 duration,
                              uint32 duckingConditions,
                              uint32 timeToDuck,
                              uint32 percentageDuckChance,
                              int32 competence); // 0x5E2FC0 (C1/C2)
    ~CTaskComplexKillPedOnFoot() override; // 0x5E3080 / D0 0x5E30C0

    CTask* Clone() const override;        // 0x5EE8FC
    int32 GetTaskType() const override;   // 0x5EE9F0, returns 1000
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E3108
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5E3148
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5E38C8
    CTask* ControlSubTask(CPed* ped) override;     // 0x5E3C38
    void Serialize() override;                     // 0x5EE9F8

    // Declared in DWARF (TaskAttack.h:820-823) but inlined at
    // every call site in the locked build; bodies INFERENSI
    // from the flag bit operations. No ledger symbols.
    CPed* GetTargetPed() { return m_pTargetPed; }
    void SetShotFiredByPlayerFlag(bool shot) {
        m_bShotFiredByPlayerFlag = shot;
    }
    void SetAimImmediate(const bool aim) {
        m_bAimImmediate = aim;
    }
    void SetWaitForPlayerToBeSafe(const bool wait) {
        m_bWaitForPlayerToBeSafe = wait;
    }

    // Clears bit22 of the ped qword at +0x58C (TERAMATI).
    void AbortIK(CPed* ped); // 0x5E3134

    static CTask* CreateTask(); // 0x58A908

public: // protected in the original (DWARF)
    uint8 m_bShotFiredByPlayerFlag : 1;    // 0x18 bit0
    uint8 m_bNewTarget : 1;                // bit1
    uint8 m_bRoomToDragPedOutOfCar : 1;    // bit2
    uint8 m_bTargetKilled : 1;             // bit3
    uint8 m_bAimImmediate : 1;             // bit4
    uint8 m_bWaitForPlayerToBeSafe : 1;    // bit5
    uint8 m_bWaitingForPlayerToBeSafe : 1; // bit6
    CPed* m_pTargetPed;                    // 0x20
    uint32 m_nDuckingConditions;           // 0x28
    uint32 m_nTimeToDuck;                  // 0x2C
    uint32 m_nPercentageDuckChance;        // 0x30
    int8 m_nCompetence;                    // 0x34
    uint32 m_nStartTime;                   // 0x38
    int32 m_nDuration;                     // 0x3C
    CTaskTimer m_RoomToLeaveCarTimer;      // 0x40

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5E34B4
};
VALIDATE_SIZE(CTaskComplexKillPedOnFoot, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_pTargetPed, 0x20);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_nDuckingConditions,
                0x28);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_nTimeToDuck, 0x2C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot,
                m_nPercentageDuckChance, 0x30);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_nCompetence, 0x34);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_nStartTime, 0x38);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_nDuration, 0x3C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFoot, m_RoomToLeaveCarTimer,
                0x40);
#pragma GCC diagnostic pop
