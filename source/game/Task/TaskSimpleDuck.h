#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D
#include "TaskAttack.h"    // CTask, CTaskSimple, CPed/... fwd

// CTaskSimpleDuck — original in Task/TaskSecondary.cpp (DWARF
// decl Task/TaskSecondary.h:558, size 0x38). All 21 ledger
// symbols reimplemented in TaskSimpleDuck.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 415 (0x19F). Control types seen in the
// code (TERAMATI): 0 blends anim 0x8D instead of 0x37 in
// ProcessPed, 2 clears m_bIsInControl after one ProcessPed
// pass and enables SetMoveAnim, 4 zeroes m_nLengthOfDuck in
// SetControlType and blocks SetDuckTimer. Anim ids: 0x37 duck,
// 0x38/0x3A duck-move fwd/back, 0x39/0x3B duck-move side,
// 0x8D alternate duck (names INFERENSI).
//
// Quirks kept (TERAMATI): the ctor never writes
// m_vecMoveCommand.x (only .y = 0), so x is indeterminate
// until ControlDuckMove/DeleteDuckAnimCB writes it; the
// shot-whizzing countdown in ProcessPed subtracts from
// m_nLengthOfDuck, not from the counter itself; SetMoveAnim's
// sideways branch registers DeleteDuckAnimCB as the *finish*
// callback while the fwd/back branches use the *delete*
// callback.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CVector2D from
//   Core/Range.h. CPed/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.

class CTaskSimpleDuck : public CTaskSimple {
public:
    static const uint16 ms_nLengthOfDuck; // 0x760F04, 20000

    uint32 m_nStartTime;         // 0x10
    uint16 m_nLengthOfDuck;      // 0x14
    int16 m_nShotWhizzingCounter; // 0x16
    CAnimBlendAssociation* m_pDuckAnim; // 0x18
    CAnimBlendAssociation* m_pMoveAnim; // 0x20
    bool m_bIsFinished;          // 0x28
    bool m_bIsAborting;          // 0x29
    bool m_bNeedToSetDuckFlag;   // 0x2A
    bool m_bIsInControl;         // 0x2B
    // Union so the ctor does not default-initialise .x,
    // matching the original (see quirk above).
    union {
        CVector2D m_vecMoveCommand; // 0x2C
    };
    uint8 m_nDuckControlType;    // 0x34
    uint8 m_nCountDownFrames;    // 0x35
    uint8 m_pad36[2];            // 0x36

    CTaskSimpleDuck(uint8 controlType, uint16 lengthOfDuck,
                    int16 shotWhizzingCounter); // 0x660900 (C1/C2)
    ~CTaskSimpleDuck() override; // 0x660978 / D0 0x660A28

    CTask* Clone() const override;      // 0x661FB0
    int32 GetTaskType() const override; // 0x66202C, returns 415
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x660A4C
    void Serialize() override;        // 0x662034
    static CTask* CreateTask();       // 0x585E04
    bool ProcessPed(CPed* ped) override; // 0x660DA4

    // Returns this (DWARF return type CTask*).
    CTask* RestartTask(CPed* ped);         // 0x660D20
    bool AbortBecauseOfOtherDuck(CPed* ped); // 0x660CB0
    bool ControlDuckMove(CVector2D move);  // 0x661358
    void ForceStopMove();                  // 0x661404
    // onlyIfLess keeps the smaller of old/new frame count.
    void StartCountDown(uint8 frames, bool onlyIfLess); // 0x661414
    bool SetControlType(uint8 controlType); // 0x66142C
    void SetDuckTimer(uint16 lengthOfDuck); // 0x661488
    static bool CanPedDuck(CPed* ped);      // 0x6614AC

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 21 ledger symbols stay exact.
    void PassiveControlDuck();
    float GetMoveFwdDirection();
    bool StopAimGun();
    bool StopFireGun();
    bool GetIsFinished() const;
    bool GetIsAborting() const;
    bool AcceptShotsWhizzing();
    uint8 GetControlType() const;
    bool GetIsAborting();

protected:
    static void DeleteDuckAnimCB(CAnimBlendAssociation* anim,
                                 void* data); // 0x661144
    void SetMoveAnim(CPed* ped);              // 0x6611BC
};
VALIDATE_SIZE(CTaskSimpleDuck, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDuck, m_nStartTime, 0x10);
VALIDATE_OFFSET(CTaskSimpleDuck, m_nLengthOfDuck, 0x14);
VALIDATE_OFFSET(CTaskSimpleDuck, m_nShotWhizzingCounter, 0x16);
VALIDATE_OFFSET(CTaskSimpleDuck, m_pDuckAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleDuck, m_pMoveAnim, 0x20);
VALIDATE_OFFSET(CTaskSimpleDuck, m_bIsFinished, 0x28);
VALIDATE_OFFSET(CTaskSimpleDuck, m_bIsAborting, 0x29);
VALIDATE_OFFSET(CTaskSimpleDuck, m_bNeedToSetDuckFlag, 0x2A);
VALIDATE_OFFSET(CTaskSimpleDuck, m_bIsInControl, 0x2B);
VALIDATE_OFFSET(CTaskSimpleDuck, m_vecMoveCommand, 0x2C);
VALIDATE_OFFSET(CTaskSimpleDuck, m_nDuckControlType, 0x34);
VALIDATE_OFFSET(CTaskSimpleDuck, m_nCountDownFrames, 0x35);
#pragma GCC diagnostic pop
