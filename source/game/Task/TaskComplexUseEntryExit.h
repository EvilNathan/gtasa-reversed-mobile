#pragma once

#include "../../core/Types.h"
#include "../Control/EntryExit.h" // CEntryExit, CEntryExitManager
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexUseEntryExit — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1857, size 0x30). All 8 ledger
// symbols reimplemented in TaskComplexUseEntryExit.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...): CreateFirstSubTask
// 0x63D31C, CreateNextSubTask 0x63D3B0, UseEntryExit
// 0x63D4D4, ControlSubTask 0x63D564, MakeAbortable 0x63D56C,
// ~D0 0x63E854, Clone 0x63E878, GetTaskType 0x63E8CC.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF carries no member list,
// so member names are INFERENSI; offsets/types/sizes are
// TERAMATI.
//
// Task type 938 (0x3AA). CreateFirstSubTask sends the ped to
// the centre of the entry-exit rect (z = pz) with an inline
// CTaskSimpleGoToPoint (move state 6, radius 0.5); the ped
// argument is ignored. The first CreateNextSubTask resolves
// the target entry-exit (pLink, or itself when unlinked),
// looks for a door within 10.0 of the *source* entry-exit
// and, when one is found, returns an inline-constructed
// CTaskComplexGotoDoorAndOpen for it. With no door — and on
// every later CreateNextSubTask — it teleports the ped to
// the target's spawn point instead and returns nullptr.
// UseEntryExit performs that same teleport on demand.
// ControlSubTask just returns the subtask; MakeAbortable
// forwards only at priority 2.
//
// The ctor, Clone and GetTaskType were inline in the
// original header (TERAMATI: no ctor symbol, Clone and
// GetTaskType are weak, and the vtable's D1 slot points
// straight at CTaskComplex::~CTaskComplex, so no derived
// destructor is declared here either).
//
// Quirks kept (TERAMATI): the ctor clears only bit0 of the
// flags byte, preserving the rest of the fresh allocation;
// Clone re-runs the ctor, so the clone loses the resolved
// target and the used bit; the go-to-point subtask never
// gets the intermediate CTaskSimpleGoTo vtable, only the
// final one; the door subtask's approach/through vectors
// are left as whatever the allocation contained; the
// teleport dereferences m_pTargetEntryExit with no null
// check (calling UseEntryExit before CreateNextSubTask
// crashes like the original), writes the *source*
// entry-exit to ped +0x970 while taking area code, spawn
// point and heading from the target, and sets ped flag bit
// 0x40000 between CWorld::Remove and CWorld::Add;
// MakeAbortable dereferences m_pSubTask with no null check
// at priority 2.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copies in TaskManager.h / TaskComplex.h
//   must not be included in the same TU. CTask/CTaskSimple
//   come from TaskAttack.h via it.
// - CEntryExit/CEntryExitManager come from
//   Control/EntryExit.h (layout in EntryExitManager.h).
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline-constructed subtasks get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing
//   them.

class CPed;
class CEvent;

class CTaskComplexUseEntryExit : public CTaskComplex {
public:
    // Inline in the original (TaskGoTo.h:1860, TERAMATI).
    explicit CTaskComplexUseEntryExit(CEntryExit* entryExit)
        : m_pEntryExit(entryExit), m_pTargetEntryExit(nullptr) {
        // Raw byte RMW, not m_bUsed = false: the original
        // clears only bit0 and preserves the rest of the
        // fresh allocation, which a bitfield store is not
        // required to do for the padding bits.
        reinterpret_cast<uint8*>(this)[0x28] &= 0xFE;
    }
    // No destructor declared: the original vtable D1 slot
    // is CTaskComplex::~CTaskComplex itself (TERAMATI).

    // Inline/weak in the original (0x63E878). Re-runs the
    // ctor: target and used bit are reset (TERAMATI).
    CTask* Clone() const override {
        return new CTaskComplexUseEntryExit(m_pEntryExit);
    }
    // Inline/weak in the original (0x63E8CC), returns 938.
    int32 GetTaskType() const override { return 938; }
    // priority != 2 returns false; otherwise forwards to
    // m_pSubTask with no null check (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63D56C
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x63D3B0
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x63D31C
    // Returns m_pSubTask unchanged (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x63D564

    // Teleports the ped to m_pTargetEntryExit's spawn point
    // (no null check, TERAMATI quirk). 0x63D4D4.
    void UseEntryExit(CPed* ped);

public: // protected in the original (INFERENSI)
    CEntryExit* m_pEntryExit;       // 0x18, source
    CEntryExit* m_pTargetEntryExit; // 0x20, pLink or source,
                                    // resolved by CreateNext
    uint8 m_bUsed : 1; // 0x28 bit0, door search already done
    uint8 m_pad29[7];  // 0x29
};
VALIDATE_SIZE(CTaskComplexUseEntryExit, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseEntryExit, m_pEntryExit, 0x18);
VALIDATE_OFFSET(CTaskComplexUseEntryExit, m_pTargetEntryExit,
                0x20);
VALIDATE_OFFSET(CTaskComplexUseEntryExit, m_pad29, 0x29);
#pragma GCC diagnostic pop
