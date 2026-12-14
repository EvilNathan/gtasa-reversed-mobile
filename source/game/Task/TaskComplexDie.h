#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask and
                                        // AnimationId/AssocGroupId
                                        // fwd-decls via TaskAttack.h

// CTaskComplexDie — original in Task/TaskBasic.cpp (DWARF decl
// Task/TaskBasic.h:699, size 0x38). All 14 ledger symbols
// reimplemented in TaskComplexDie.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 217 (0xD9). CreateFirstSubTask picks the
// death subtask: CTaskComplexLeaveCar (weapon 53, ped flag
// 0x584 bit8 set (= byte 0x585 bit0, the in-car flag),
// flag 0x58C bit39 clear, and no vehicle at
// ped+0x708 or vehicle+0x738 not in {3,4}; this path skips
// SetPedState/ClearTasks), else after SetPedState(54) +
// ClearTasks(false,true): CTaskComplexDieInCar (ped byte
// 0x585 bit0), CTaskSimpleDrown (weapon 53),
// CTaskComplexFallToDeath (m_bFallingToDeath), or
// CTaskSimpleDie. Weapon 53 / anim 140 / sample ids
// 0x155..0x157 names are BELUM TERBUKTI.
//
// Quirks kept (TERAMATI): the ctor preserves the upper 5 bits
// of the fresh allocation's 0x2C byte; CreateTask loads six
// int32s but passes only five to the ctor (the saved
// m_iFallToDeathDir is dropped, flags/dir become false/0);
// Serialize does not save the flags byte; CreateNextSubTask
// only continues for subtask type 704 (types 212/213/215/216
// set ped flag 0x58C bit8, everything else returns nullptr);
// MakeAbortable has no subtask null check; the
// FallToDeath direction vector is uninitialised stack when
// m_iFallToDeathDir > 3 unsigned.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU); CTask/AnimationId/AssocGroupId from
//   TaskAttack.h. eWeaponType is forward-declared below.
// - CPed/CEvent/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Inline subtasks get their vtable pointers
//   from weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.
// - CreateSubTask is declared in DWARF (TaskBasic.h:783) but
//   has no out-of-line ledger symbol (inlined); declared
//   only, not defined here.

class CVehicle;
enum eWeaponType : int32;

class CTaskComplexDie : public CTaskComplex {
public:
    CTaskComplexDie(eWeaponType meansOfDeath,
                    AssocGroupId animGroup, AnimationId animID,
                    float blendDelta, float animSpeed,
                    bool beingKilledByStealth,
                    bool fallingToDeath, int32 fallToDeathDir,
                    bool fallToDeathOverRailing);
    // 0x5F0A24 (C1/C2)
    ~CTaskComplexDie() override; // 0x5F0ACC / D0 0x5F0AD0

    CTask* Clone() const override;      // 0x5FAD3C
    int32 GetTaskType() const override; // 0x5FADBC, returns 217
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F0AF4
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F0BF0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F0CA0
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F0EE8
    void Serialize() override;                     // 0x5FADC4

    static CTask* CreateTask(); // 0x584C10

public: // protected in the original (access BELUM TERBUKTI)
    eWeaponType m_eMeansOfDeath; // 0x18
    AssocGroupId m_animGroup;    // 0x1C
    AnimationId m_animID;        // 0x20
    float m_fBlendDelta;         // 0x24
    float m_fAnimSpeed;          // 0x28
    uint8 m_bBeingKilledByStealth : 1;   // 0x2C bit0
    uint8 m_bFallingToDeath : 1;         // 0x2C bit1
    uint8 m_bFallToDeathOverRailing : 1; // 0x2C bit2
    uint8 m_pad2D[3];                    // 0x2D
    int32 m_iFallToDeathDir;             // 0x30
    uint8 m_pad34[4];                    // 0x34

    CTask* CreateSubTask(int32 type, CPed* ped) const; // DWARF only
    void SayDeathSample(CPed* ped) const;              // 0x5F0B18
};
VALIDATE_SIZE(CTaskComplexDie, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDie, m_eMeansOfDeath, 0x18);
VALIDATE_OFFSET(CTaskComplexDie, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskComplexDie, m_animID, 0x20);
VALIDATE_OFFSET(CTaskComplexDie, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskComplexDie, m_fAnimSpeed, 0x28);
VALIDATE_OFFSET(CTaskComplexDie, m_iFallToDeathDir, 0x30);
#pragma GCC diagnostic pop
