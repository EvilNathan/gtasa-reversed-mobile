#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexReactToAttack — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:731, size 0x38). All 12 ledger
// symbols reimplemented in TaskComplexReactToAttack.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1006. Subtasks: 200 CTaskSimpleNone and 1008
// CTaskSimpleBeHit built inline, 208 CTaskComplexFallAndGetUp
// (anim 26 when m_iPedHitDir == 2, else 20; group 0, 1000 ms).
// CreateFirstSubTask: a player ped hit by weapon >= 10 with no
// pad target/input (CPad fields, names BELUM TERBUKTI) gets
// 200; hit zone 3 with weapon <= 8 and ped float at +0x6AC
// (health INFERENSI) < 30 gets 208; hit zone 3 with ped byte
// +0x58B bit2 set and weapon 25/27 (or 24 on a non-player)
// gets a -5-unit knockback ApplyMoveForce (z = 5) then 208;
// everything else gets 1008, whose attacker is m_pInflictor
// only when (inflictor byte +0x5A & 7) == 3 (entity type
// INFERENSI), else nullptr. Quirks kept: CreateNextSubTask
// calls the subtask GetTaskType and discards it, always
// returning nullptr (unless aborted, also nullptr);
// ControlSubTask does the same discard when m_bNewTarget is
// false; MakeAbortable only forwards priorities 1/2 and
// latches m_bHasAborted; no null checks on m_pSubTask or on
// m_pInflictor in the knockback path; zero-distance knockback
// uses (-5, -5*dy, 5) with dy unnormalised.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU); CTask/CPed/CEntity/CEvent
//   forward declarations come from TaskAttack.h via it.
// - eWeaponType/ePedPieceTypes are forward-declared enums
//   here (full enums in Weapons/Weapon.h, not included);
//   do not include both in one TU. Weapon/zone values are
//   compared as raw ints; names BELUM TERBUKTI.
// - ContinueFightAttack(uint8) is declared in DWARF
//   (TaskAttack.h:753) but has no symbol in the locked
//   build (inlined/dead, TERAMATI); declared only, no body.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. Inline-built subtasks (200/1008) get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

enum eWeaponType : int32;
enum ePedPieceTypes : int32;

class CTaskComplexReactToAttack : public CTaskComplex {
public:
    // Registers a reference on inflictor when non-null.
    // m_bNewTarget/m_bHasAborted start false (one strh).
    CTaskComplexReactToAttack(eWeaponType weaponUsed,
                              CEntity* inflictor, float damage,
                              int32 pedHitDir,
                              ePedPieceTypes hitZone);
    // 0x5E2A60 (C1/C2)
    ~CTaskComplexReactToAttack() override; // 0x5E2AF4/D0 0x5E2B34

    CTask* Clone() const override;       // 0x5EE870
    int32 GetTaskType() const override;  // 0x5EE8F4, returns 1006
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E2B7C
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5E2BD8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5E2D78
    CTask* ControlSubTask(CPed* ped) override;     // 0x5E2F70

    // DWARF-declared, no symbol in the locked build.
    void ContinueFightAttack(uint8 arg);

public: // protected in the original (DWARF order)
    bool m_bNewTarget;  // 0x18
    bool m_bHasAborted; // 0x19
    uint8 m_pad1A[2];   // 0x1A
    const eWeaponType m_eWeaponUsed;   // 0x1C
    CEntity* m_pInflictor;             // 0x20
    float m_fDamage;                   // 0x28
    const int32 m_iPedHitDir;          // 0x2C
    const ePedPieceTypes m_eHitZone;   // 0x30
    uint8 m_pad34[4];                  // 0x34

    CTask* CreateSubTask(int32 type); // 0x5E2C0C
};
VALIDATE_SIZE(CTaskComplexReactToAttack, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_bNewTarget, 0x18);
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_bHasAborted, 0x19);
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_eWeaponUsed, 0x1C);
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_pInflictor, 0x20);
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_fDamage, 0x28);
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_iPedHitDir, 0x2C);
VALIDATE_OFFSET(CTaskComplexReactToAttack, m_eHitZone, 0x30);
#pragma GCC diagnostic pop
