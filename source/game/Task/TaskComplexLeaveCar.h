#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexLeaveCar — original in Task/TaskCar.cpp (DWARF
// decl Task/TaskCar.h:834, size 0x50). All 18 ledger symbols
// (16 bodies; C1/C2 and D1/D2 share addresses) reimplemented
// in TaskComplexLeaveCar.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 704. Subtask types created/seen here: 202 pause
// (inline), 206 get up and stand still, 212 die, 716 leave
// boat (inline), 719 car drive timed (inline), 806 close door
// from outside, 809 wait to slow down, 810 wait for door not
// to be in use, 813 car get out, 814 car jump out, 815 car
// force ped out, 816 car set ped out, 823 car slow be dragged
// out, 1302 (finished; CreateSubTask returns nullptr for it).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU.
// - CPed/CVehicle/CEvent/CTaskUtilityLineUpPedWithCar are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The inline-
//   constructed subtasks (202/716/719) and the leader event
//   get their vtable pointers from weak extern references to
//   the original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CVehicle;
class CEvent;
class CTaskUtilityLineUpPedWithCar;

class CTaskComplexLeaveCar : public CTaskComplex {
public:
    // m_bDie/m_nDoorFlagsSet/m_nNumGettingInSet start 0,
    // m_dieAnim 15, m_fDieAnimBlendDelta 4, m_fDieAnimSpeed 1,
    // m_bIsInAir 0, m_pTaskUtilityLineUpPedWithCar nullptr
    // (TERAMATI). The vehicle reference is registered only
    // when non-null.
    CTaskComplexLeaveCar(CVehicle* vehicle, int32 targetDoor,
                         int32 delayTime, bool sensibleLeaveCar,
                         bool forceGetOut); // 0x602ADC (C1/C2)
    // Clears the getting-out flags / num-getting-in count on
    // the vehicle and cleans up the reference; deletes the
    // line-up utility with the global operator delete.
    ~CTaskComplexLeaveCar() override; // 0x6086D4 / D0 0x602B84

    // Inline ctor with the stored fields; the two bool bytes
    // are copied as a halfword, so values > 1 survive (quirk,
    // TERAMATI), while m_bDie and the counters reset.
    CTask* Clone() const override;      // 0x60B02C
    int32 GetTaskType() const override; // 0x60B0C8, returns 704
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x602BA8
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x6032AC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6039B0
    CTask* ControlSubTask(CPed* ped) override;        // 0x603AD8
    void Serialize() override;                        // 0x60B0D0

    // Load order in the original is vehicle ref, delay, door,
    // force, sensible — door/delay and sensible/force are
    // swapped relative to Serialize (quirk, TERAMATI).
    static CTask* CreateTask(); // 0x587014

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTargetDoor;        // 0x20
    int32 m_iDelayTime;         // 0x24
    bool m_bSensibleLeaveCar;   // 0x28
    bool m_bForceGetOut;        // 0x29
    bool m_bDie;                // 0x2A
    CTaskUtilityLineUpPedWithCar*
        m_pTaskUtilityLineUpPedWithCar; // 0x30
    uint8 m_nDoorFlagsSet;              // 0x38
    uint8 m_nNumGettingInSet;           // 0x39
    int32 m_dieAnim;                    // 0x3C AnimationId
    float m_fDieAnimBlendDelta;         // 0x40
    float m_fDieAnimSpeed;              // 0x44
    uint8 m_bIsInAir;                   // 0x48

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x602FAC
    // Only computes when m_iTargetDoor is 0 (TERAMATI).
    void ComputeTargetDoor(CPed* ped); // 0x602F7C
    // mallocs (global operator new) a line-up utility for a
    // zero vector and stores it, leaking any previous one
    // (quirk, TERAMATI); the ped argument is unused.
    void CreateTaskUtilityLineUpPedWithCar(CPed* ped); // 0x603960
    void PrepareVehicleForPedExit(CPed* ped);          // 0x603884
    // Just CPed::SetPedState(ped, 0) (TERAMATI).
    void PreparePedForVehicleExit(CPed* ped); // 0x603954
};
VALIDATE_SIZE(CTaskComplexLeaveCar, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_iTargetDoor, 0x20);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_iDelayTime, 0x24);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_bSensibleLeaveCar, 0x28);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_bForceGetOut, 0x29);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_bDie, 0x2A);
VALIDATE_OFFSET(CTaskComplexLeaveCar,
                m_pTaskUtilityLineUpPedWithCar, 0x30);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_nDoorFlagsSet, 0x38);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_nNumGettingInSet, 0x39);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_dieAnim, 0x3C);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_fDieAnimBlendDelta, 0x40);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_fDieAnimSpeed, 0x44);
VALIDATE_OFFSET(CTaskComplexLeaveCar, m_bIsInAir, 0x48);
#pragma GCC diagnostic pop
