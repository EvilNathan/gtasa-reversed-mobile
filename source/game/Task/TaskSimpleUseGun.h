#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D
#include "../Core/Vector.h"
#include "TaskAttack.h" // CTask/CTaskSimple/CTaskSimpleFight

// CTaskSimpleUseGun — original in Task/TaskAttack.cpp (DWARF decl
// Task/TaskAttack.h:305, size 0x58). All 26 ledger symbols
// reimplemented in TaskSimpleUseGun.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Command ids in m_nNextCommand/m_nLastCommand (TERAMATI from
// the StartAnim switch): 0 idle/finish, 1 aim, 2 aim+fire,
// 3 aim+fire burst, 4 fire, 5 pistol whip, 6 finish, 7 finish
// (reload-like; ProcessPed finishes when the anim passes
// CWeaponInfo+0x58). The inline accessors in the DWARF decl
// (SetBurstLength, GetTargetEntity, GetWeaponInfo,
// GetCurrentCommand, GetDoneFiring, GetIsFiring, GetIsAiming,
// GetIsReloading, GetIsFinished, GetSkipAim,
// IsLineOfSightBlocked, SetLineOfSightBlocked, GetAnim) have
// no ledger symbols (inlined in the original) and are not
// declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CTaskSimpleFight come from TaskAttack.h
//   (already reversed); CVector2D from Core/Range.h.
// - CPed/CEntity/CWeaponInfo/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by raw
//   offset (each offset noted). Externals are reached via asm
//   labels with the original mangled names.

class CPed;
class CEntity;
class CWeaponInfo;
class CAnimBlendAssociation;

using bool8 = uint8; // DWARF typedef (Core/dma.h:154)

class CTaskSimpleUseGun : public CTaskSimple {
public:
    static float WEAPON_RE_AIM_RATE; // 0x88CD74, 0.96f

    bool m_bIsFinished;        // 0x10
    bool m_bIsInControl;       // 0x11
    bool m_bMoveControl;       // 0x12
    bool m_bFiredGun;          // 0x13
    bool m_bBlockedLOS;        // 0x14
    uint8 m_nFireGunThisFrame; // 0x15 (bit0/1 = left/right shot)
    bool8 m_bSkipAim;          // 0x16
    int8 m_nNextCommand;       // 0x17
    int8 m_nLastCommand;       // 0x18
    uint8 m_pad19[3];          // 0x19
    CVector2D m_vecMoveCommand; // 0x1C
    uint8 m_pad24[4];          // 0x24
    CEntity* m_pTargetEntity;  // 0x28
    CVector m_vecCoords;       // 0x30
    CAnimBlendAssociation* m_pAnim; // 0x40
    CWeaponInfo* m_pWeaponInfo;     // 0x48
    int16 m_nBurstLength;      // 0x50
    int16 m_nBurstShots;       // 0x52
    uint8 m_nCountDownFrames;  // 0x54
    bool8 m_armIkInUse;        // 0x55
    bool8 m_lookIkInUse;       // 0x56
    bool8 m_bAimImmediate;     // 0x57

    CTaskSimpleUseGun(CEntity* target, CVector coords,
                      int8 command, int16 burstLength,
                      bool8 aimImmediate); // 0x5DD83C
    ~CTaskSimpleUseGun() override;         // 0x5DD8FC / D0 0x5DD954

    CTask* Clone() const override;    // 0x5EDE64
    int32 GetTaskType() const override; // 0x5EDF28, returns 1017
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5DDB04
    bool ProcessPed(CPed* ped) override;    // 0x5DDE2C
    bool SetPedPosition(CPed* ped) override; // 0x5DFCC4, always false
    void Serialize() override;              // 0x5EDF30

    // The command argument is ignored (quirk, TERAMATI); most
    // state (commands, anim, weapon info) is left untouched.
    void Reset(CPed* ped, CEntity* target, CVector coords,
               int8 command, int16 burstLength); // 0x5DD9B4
    bool ControlGun(CPed* ped, CEntity* target,
                    int8 command);               // 0x5DFB64
    bool PlayerPassiveControlGun();              // 0x5DFBF8
    bool ControlGunMove(CVector2D* move);        // 0x5DFC38
    void StartCountDown(uint8 frames,
                        bool onlyIfLess);        // 0x5DFF58
    void ClearAnim(CPed* ped);                   // 0x5DFF74
    void AbortIK(CPed* ped);                     // 0x5DDA2C

    static bool RequirePistolWhip(CPed* ped,
                                  CEntity* entity); // 0x5DFFF0
    static void FinishGunAnimCB(CAnimBlendAssociation* anim,
                                void* data);        // 0x5E01D4
    static CTask* CreateTask();                     // 0x58AAB4

    void StartAnim(CPed* ped);        // 0x5DEB50
    void SetMoveAnim(CPed* ped);      // 0x5DF684
    // The float argument is unused in the original (quirk).
    void RemoveStanceAnims(CPed* ped, float blendDelta); // 0x5DDBD0
    void FireGun(CPed* ped, bool leftHand);  // 0x5DFD50
    void AimGun(CPed* ped);                  // 0x5DEEF4
};
VALIDATE_SIZE(CTaskSimpleUseGun, 0x58);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bIsInControl, 0x11);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bMoveControl, 0x12);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bFiredGun, 0x13);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bBlockedLOS, 0x14);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_nFireGunThisFrame, 0x15);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bSkipAim, 0x16);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_nNextCommand, 0x17);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_nLastCommand, 0x18);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_vecMoveCommand, 0x1C);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_pTargetEntity, 0x28);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_vecCoords, 0x30);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_pAnim, 0x40);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_pWeaponInfo, 0x48);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_nBurstLength, 0x50);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_nBurstShots, 0x52);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_nCountDownFrames, 0x54);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_armIkInUse, 0x55);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_lookIkInUse, 0x56);
VALIDATE_OFFSET(CTaskSimpleUseGun, m_bAimImmediate, 0x57);
#pragma GCC diagnostic pop
