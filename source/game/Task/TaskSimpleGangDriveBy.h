#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskAttack.h" // CTask/CTaskSimple, AssocGroupId/AnimationId

// CTaskSimpleGangDriveBy — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:1229, size 0x60). All 18
// ledger symbols reimplemented in TaskSimpleGangDriveBy.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Command ids in m_nNextCommand/m_nLastCommand (TERAMATI):
// 0 idle, 1 aim, 2/3 fire (burst), 6 abort-pending,
// 7 finishing. Required anim ids 0xE7..0xEE are the eight
// drive-by poses (seat side x quadrant), 0xBF = none yet.
// The inline accessors in the DWARF decl (GetCurrentCommand,
// GetTargetEntity, SetFromScriptCommand, SetUpForCameraFire)
// have no ledger symbols (inlined in the original) and are
// not declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (already
//   reversed); AssocGroupId/AnimationId are its forward-
//   declared enums (same size/ABI as Animation/AnimManager.h).
// - CPed/CEntity/CWeaponInfo/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached
//   via asm labels with the original mangled names.

class CPed;
class CEntity;
class CWeaponInfo;
class CAnimBlendAssociation;

class CTaskSimpleGangDriveBy : public CTaskSimple {
public:
    static float ANIM_LOOP_START; // 0x88CD8C, 0.2667f
    static float ANIM_LOOP_END;   // 0x88CD90, 0.4333f
    static float ANIM_LOOP_FIRE;  // 0x88CD94, 0.3f

    bool m_bIsFinished;        // 0x10
    bool m_bAnimsReferenced;   // 0x11
    bool m_bSeatRHS;           // 0x12
    bool m_bInRangeToShoot;    // 0x13
    bool m_bInWeaponRange;     // 0x14
    bool m_bReachedAbortRange; // 0x15
    bool m_bFromScriptCommand; // 0x16
    int8 m_nNextCommand;       // 0x17
    int8 m_nLastCommand;       // 0x18
    int8 m_nBurstShots;        // 0x19
    int8 m_nDrivebyStyle;      // 0x1A
    int8 m_nFrequencyPercentage; // 0x1B
    int8 m_nFakeShootDirn;     // 0x1C
    uint8 m_pad1D;             // 0x1D (uninitialised by ctor)
    int16 m_nAttackTimer;      // 0x1E
    uint32 m_nLOSCheckTime;    // 0x20
    bool m_bLOSBlocked;        // 0x24
    uint8 m_pad25[3];          // 0x25
    float m_fAbortRange;       // 0x28
    AnimationId m_nRequiredAnim;      // 0x2C
    AssocGroupId m_nRequiredAnimGroup; // 0x30
    uint8 m_pad34[4];          // 0x34
    CAnimBlendAssociation* m_pAnim;       // 0x38
    CWeaponInfo* m_pWeaponInfo;           // 0x40
    CEntity* m_pTargetEntity;             // 0x48
    CVector m_vecCoords;                  // 0x50

    // coords may be null (zeroed then); target is registered.
    CTaskSimpleGangDriveBy(CEntity* target,
                           const CVector* coords,
                           float abortRange,
                           int8 frequencyPercentage,
                           int8 drivebyStyle,
                           bool seatRHS); // 0x5E7D04
    ~CTaskSimpleGangDriveBy() override;   // 0x5E7DE0 / D0 0x5E7E6C

    CTask* Clone() const override;      // 0x5EED04
    int32 GetTaskType() const override; // 0x5EEDF4, returns 1022
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E7F00
    bool ProcessPed(CPed* ped) override;    // 0x5E8270
    void Serialize() override;              // 0x5EEDFC

    static CTask* CreateTask(); // 0x58AE28
    static void FinishAnimGangDriveByCB(
        CAnimBlendAssociation* anim, void* data); // 0x5E9B68

    bool ManageAnim(CPed* ped);   // 0x5E8054
    void PlayerTarget(CPed* ped); // 0x5E8A60
    void LookForTarget(CPed* ped); // 0x5E8C70
    void FireGun(CPed* ped);      // 0x5E9174
    void AimGun(CPed* ped);       // 0x5E9674
    bool LineOfSightClearForAttack(CPed* ped,
                                   CVector& coords); // 0x5E9A54
};
VALIDATE_SIZE(CTaskSimpleGangDriveBy, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bAnimsReferenced, 0x11);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bSeatRHS, 0x12);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bInRangeToShoot, 0x13);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bInWeaponRange, 0x14);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bReachedAbortRange, 0x15);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bFromScriptCommand, 0x16);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nNextCommand, 0x17);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nLastCommand, 0x18);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nBurstShots, 0x19);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nDrivebyStyle, 0x1A);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nFrequencyPercentage, 0x1B);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nFakeShootDirn, 0x1C);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nAttackTimer, 0x1E);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nLOSCheckTime, 0x20);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_bLOSBlocked, 0x24);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_fAbortRange, 0x28);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nRequiredAnim, 0x2C);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_nRequiredAnimGroup, 0x30);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_pAnim, 0x38);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_pWeaponInfo, 0x40);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_pTargetEntity, 0x48);
VALIDATE_OFFSET(CTaskSimpleGangDriveBy, m_vecCoords, 0x50);
#pragma GCC diagnostic pop
