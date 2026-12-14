#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexPolicePursuit — original in Task/TaskPolice.cpp
// (DWARF decl Task/TaskPolice.h:90, size 0x30). All 16 ledger
// symbols reimplemented in TaskComplexPolicePursuit.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1103. Subtask types created/handled here: 200
// (keep current subtask), 203 stand still, 421 scratch head
// (inline-constructed), 701 steal vehicle + scratch head,
// 907 seek entity (inline-constructed), 1101 arrest ped
// (inline-constructed), 1302 (pursuit failed; CreateSubTask
// returns nullptr). DWARF also declares CouldJoinPursuit()
// (TaskPolice.h:110) but the locked build has no out-of-line
// symbol for it (TERAMATI, nm) — it is not defined here, so
// no extra symbol is emitted; its body is BELUM TERBUKTI
// beyond the m_bCouldJoinPursuit flag it presumably returns
// (INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - Events/EventHandler.cpp and tests/collision_stubs.cpp
//   carry asm-label stubs for this class's ctor; drop them
//   when this file is linked in.
// - CPed/CPlayerPed are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks
//   (421/907/1101) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CPed;
class CPlayerPed;

class CTaskComplexPolicePursuit : public CTaskComplex {
public:
    // Flags byte at 0x18: roadBlockCop bit0, playerInCullZone
    // bit1, couldJoinPursuit bit2 (DWARF bit_offset 7/6/5).
    // The ctor only rewrites those three bits
    // ((flags & 0xF8) | 0x04); the other five bits keep
    // whatever the allocation contained (quirk, TERAMATI).
    CTaskComplexPolicePursuit(); // 0x659DFC (C1/C2)
    ~CTaskComplexPolicePursuit() override; // 0x659E40 / D0 0x659EE4

    CTask* Clone() const override;        // 0x65DA74
    int32 GetTaskType() const override;   // 0x65DAC4, returns 1103
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x659F50
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x659F60
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x659F68
    CTask* ControlSubTask(CPed* ped) override;        // 0x65A328

    bool SetPursuit(CPed* ped);     // 0x659FB8
    void ClearPursuit(CPed* ped);   // 0x659EA4
    bool PersistPursuit(CPed* ped); // 0x65A554
    void SetWeapon(CPed* ped);      // 0x65A614
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x65A170

public: // member accessibility in DWARF is not recorded
    uint8 m_bRoadBlockCop : 1;     // 0x18 bit0
    uint8 m_bPlayerInCullZone : 1; // 0x18 bit1
    uint8 m_bCouldJoinPursuit : 1; // 0x18 bit2
    CPed* m_pCopPed;               // 0x20
    CPlayerPed* m_pClosestPlayer;  // 0x28
};
VALIDATE_SIZE(CTaskComplexPolicePursuit, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPolicePursuit, m_pCopPed, 0x20);
VALIDATE_OFFSET(CTaskComplexPolicePursuit, m_pClosestPlayer, 0x28);
#pragma GCC diagnostic pop
