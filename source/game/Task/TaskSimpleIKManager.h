#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTaskSimple (canonical definition)

// CTaskSimpleIKManager — original in Task/TaskBasic.cpp (DWARF decl
// Task/TaskBasic.h:2871, size 0x38). All 14 ledger symbols (11
// distinct bodies; C1=C2, D1=D2) reimplemented in
// TaskSimpleIKManager.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The manager owns up to 4 CTaskSimpleIKChain slots. Quirks kept
// (all TERAMATI):
// - AddIKChainTask with slot >= 0 stores without any bounds check
//   (slot >= 4 writes past the array) and overwrites an occupied
//   slot without deleting the old task (leak). With slot < 0 it
//   takes the first empty slot; if all 4 are full it returns 0
//   WITHOUT storing the task (also a leak, and indistinguishable
//   from a successful store in slot 0).
// - RemoveIKChainTask/BlendOut/IsSlotEmpty/GetTaskAtSlot index the
//   array unchecked; BlendOut additionally dereferences the slot
//   without a null check.
// - MakeAbortable only acts at priority == 2 (deletes every slot,
//   returns true); any other priority just sets m_aborting and
//   returns false. ped/event are ignored either way.
// - ProcessPed returns true immediately while m_aborting, leaving
//   the slots untouched; otherwise it processes each slot, deletes
//   the ones that report finished, and returns true iff no slot
//   is still running (empty manager included).
// - Clone does not copy m_aborting (fresh manager, false) or
//   m_pParent (base ctor value).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleIKChain is not reversed yet; it is declared
//   minimally below (derived from CTaskSimple, only BlendOut
//   declared) so the slot array and the BlendOut call have the
//   original mangled names. Its real layout (size/members) is
//   BELUM TERBUKTI here and must replace this declaration when
//   that class is reversed; nothing here constructs it or relies
//   on its size. In the original, Manager::BlendOut inlines
//   CTaskSimpleIKChain::BlendOut (body identical to 0x5F6FA0);
//   calling it out-of-line is semantically the same.

class CTaskSimpleIKChain : public CTaskSimple {
public:
    void BlendOut(int32 time); // 0x5F6FA0, external (not reversed yet)
};

class CTaskSimpleIKManager : public CTaskSimple {
public:
    CTaskSimpleIKChain* m_pIKChainTasks[4]; // 0x10
    uint8 m_aborting;                       // 0x30 (DWARF bool8)
    uint8 m_pad31[7];                       // 0x31

    CTaskSimpleIKManager();            // 0x5F6AC4
    ~CTaskSimpleIKManager() override;  // 0x5F6B00 / D0 0x5F6B80

    CTask* Clone() const override;     // 0x5F6C08
    int32 GetTaskType() const override; // 0x5FC9EC, returns 265
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F6D34
    bool ProcessPed(CPed* ped) override;              // 0x5F6DCC

    // Returns the slot used; see quirks above. 0x5F6CB4
    int32 AddIKChainTask(CTaskSimpleIKChain* task, int32 slot);
    void RemoveIKChainTask(int32 slot); // 0x5F6F28, deletes + nulls
    void BlendOut(int32 slot, int32 time); // 0x5F6F5C
    uint8 IsSlotEmpty(int32 slot);         // 0x5F6FDC (DWARF bool8)
    CTaskSimpleIKChain* GetTaskAtSlot(int32 slot); // 0x5F6FF0
};
VALIDATE_SIZE(CTaskSimpleIKManager, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleIKManager, m_pIKChainTasks, 0x10);
VALIDATE_OFFSET(CTaskSimpleIKManager, m_aborting, 0x30);
#pragma GCC diagnostic pop
