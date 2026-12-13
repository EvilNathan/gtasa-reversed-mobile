#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CVehicle/... fwd

// CTaskSimpleCarDrive — original in Task/TaskCar.cpp (DWARF
// decl Task/TaskCar.h:1262, size 0x78). All 23 ledger symbols
// reimplemented in TaskSimpleCarDrive.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 0x2C5 (709). The bopping fields drive the head/arm
// music bop: m_bopStartTime == -1 means not bopping,
// m_bopPhase is the beat length in ms, m_currBop the phase
// fraction, m_currBopSide its parity. The ctor leaves
// m_currBopTime/m_bopPhase/m_currBop/m_currBopSide/
// m_headBopStartTime/m_headBopType/m_armBopStartTime and flag
// bits 6-7 uninitialised (quirk, TERAMATI); Clone with a null
// vehicle likewise leaves the flags byte as allocation
// garbage masked with 0xF8 plus the copied drive-any-car bit
// (quirk, TERAMATI, replicated in the .cpp).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (minimal DWARF
//   layout/vtable order there). CTaskTimer below is a second
//   minimal layout (size 0x0C per this class's DWARF);
//   TaskComplexFollowNodeRoute.h has the same one and
//   Events/EventHandler.h a 0x10 variant — do not include
//   those headers together with this one.
// - CPed/CVehicle/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.
// - GangWars.cpp/CarAI.cpp carry local stand-in declarations
//   of this class and PedIntelligence.cpp/GroupEventHandler.cpp
//   reach the ctor through asm labels; switch them to this
//   header at dedupe.

class CTaskUtilityLineUpPedWithCar;

// CTaskTimer (DWARF size 0x0C). Methods were inlined at every
// call site in this class (TERAMATI); the .cpp replicates the
// inlined arithmetic, including Start() not clearing
// m_bIsStopped and the unsigned out-of-time comparison.
class CTaskTimer {
public:
    int32 m_iStartTime; // 0x00
    int32 m_iDuration;  // 0x04
    uint8 m_bIsActive;  // 0x08
    uint8 m_bIsStopped; // 0x09
    uint8 m_pad[2];     // 0x0A
};
VALIDATE_SIZE(CTaskTimer, 0xC);
VALIDATE_OFFSET(CTaskTimer, m_iStartTime, 0x0);
VALIDATE_OFFSET(CTaskTimer, m_iDuration, 0x4);
VALIDATE_OFFSET(CTaskTimer, m_bIsActive, 0x8);
VALIDATE_OFFSET(CTaskTimer, m_bIsStopped, 0x9);

class CTaskSimpleCarDrive : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle;          // 0x10
    CAnimBlendAssociation* m_pAnimCloseDoor; // 0x18
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x20
    CTaskTimer m_passengerTimer;         // 0x28
    int32 m_bopStartTime;                // 0x34, -1 = not bopping
    int32 m_currBopTime;                 // 0x38, never read here
    int32 m_bopPhase;                    // 0x3C, beat length ms
    float m_currBop;                     // 0x40, phase fraction
    int32 m_currBopSide;                 // 0x44, beat parity
    int32 m_headBopStartTime;            // 0x48
    int32 m_headBopType;                 // 0x4C, 1 or 2
    float m_currHeadBop;                 // 0x50
    float m_headBopDepth;                // 0x54, 3..8 degrees
    float m_headBopBlend;                // 0x58, 0..1
    int32 m_armBopStartTime;             // 0x5C
    uint32 m_nUpsideDownCounter;         // 0x60
    CTaskTimer m_broadcastStolenCarTimer; // 0x64
    uint8 m_isHeadBopActive : 1;         // 0x70 bit 0
    uint8 m_isArmBopActive : 1;          // 0x70 bit 1
    uint8 m_bDriveAnyCar : 1;            // 0x70 bit 2
    uint8 m_bFirstTime : 1;              // 0x70 bit 3
    uint8 m_bAddedPassengerAnim : 1;     // 0x70 bit 4
    uint8 m_bSetGettingInFlag : 1;       // 0x70 bit 5
    uint8 m_pad70 : 2;                   // 0x70 bits 6-7, garbage
    uint8 m_pad71[7];                    // 0x71

    // Copies the utility's two ints at +0x14/+0x18 into a fresh
    // utility with a zero vector and door 0 (TERAMATI).
    CTaskSimpleCarDrive(CVehicle* vehicle,
                        CTaskUtilityLineUpPedWithCar* utility,
                        bool driveAnyCar); // 0x6049F4 (C1/C2)
    ~CTaskSimpleCarDrive() override;        // 0x608750 / D0 0x604AC8

    CTask* Clone() const override;      // 0x60BA00
    int32 GetTaskType() const override; // 0x60BAB4, returns 709
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x604CF0
    bool ProcessPed(CPed* ped) override;    // 0x604DD0
    bool SetPedPosition(CPed* ped) override; // 0x605AC8
    void Serialize() override;              // 0x60BABC

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 23 ledger symbols stay exact.
    CVehicle* GetVehicle() const;
    static CTask* CreateTask();

    void TriggerIK(CPed* ped); // 0x604AEC
    void AbortIK(CPed* ped);   // 0x604CA4
    void StartAnimDoorCloseRolling(const CPed* ped); // 0x6058C4
    static void FinishAnimCloseDoorRollingCB(
        CAnimBlendAssociation* anim, void* data); // 0x605C90

    // The uint8 arg gates starting/continuing the bop (the
    // driver path passes 0, passenger/non-player-driver 1,
    // TERAMATI at the ProcessPed call sites).
    void ProcessBopping(CPed* ped, uint8 arg);   // 0x605930
    void GetPedsBopInfo(CPed* ped, int32* startTime,
                        int32* phase);           // 0x605D30
    bool IsBopping();                            // 0x605AAC
    void StartBopping(CPed* ped);                // 0x605D74
    void StopBopping();                          // 0x605ABC
    void UpdateBopping();                        // 0x605F14
    // distSq is the squared distance to the camera (TERAMATI
    // at the ProcessBopping call site); bopping only rotates
    // the head/arm when it is below 64.
    void ProcessHeadBopping(CPed* ped, uint8 arg,
                            float distSq); // 0x605F5C
    void ProcessArmBopping(CPed* ped, uint8 arg,
                           float distSq);  // 0x60621C
};
VALIDATE_SIZE(CTaskSimpleCarDrive, 0x78);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_pTargetVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_pAnimCloseDoor, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_pUtility, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_passengerTimer, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_bopStartTime, 0x34);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_currBopTime, 0x38);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_bopPhase, 0x3C);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_currBop, 0x40);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_currBopSide, 0x44);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_headBopStartTime, 0x48);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_headBopType, 0x4C);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_currHeadBop, 0x50);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_headBopDepth, 0x54);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_headBopBlend, 0x58);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_armBopStartTime, 0x5C);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_nUpsideDownCounter, 0x60);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_broadcastStolenCarTimer,
                0x64);
#pragma GCC diagnostic pop
