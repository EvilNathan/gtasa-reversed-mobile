#pragma once

#include "../../core/Types.h"
#include "TaskSimpleNone.h" // CTaskSimpleNone (via TaskAttack.h: CTask/CTaskSimple)

// CTaskSimpleFinishBrain — original decl Task/TaskBasic.h:3452
// (DWARF size 0x10, public CTaskSimpleNone base at 0x00, no
// members of its own; the only member is the inherited
// CTask::m_pParent at 0x08). All 4 ledger symbols are
// reimplemented in TaskSimpleFinishBrain.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The scripted-brain "finished" marker task (INFERENSI from
// the name and from CTaskComplexUseScriptedBrain treating
// subtask type 1801 as finished): task type 1801 (0x709), and
// everything else is inherited from CTaskSimpleNone —
// ProcessPed and MakeAbortable always return true, so the
// task finishes on the first ProcessPed call and is always
// abortable (TERAMATI from the vtable slots below, which
// point at the CTaskSimpleNone bodies; there is no
// MakeAbortable/ProcessPed override in DWARF).
//
// Ledger symbols (4/4, all weak, TERAMATI):
// - ~CTaskSimpleFinishBrain D0 0x3F87FC (36 bytes, decl
//   TaskBasic.h:3464): calls CTaskSimple D2 (0x5D7348, via
//   PLT), then tail-jumps to CTask::operator delete. No own
//   D1/D2 symbol exists; vtable slot 0 points at CTaskSimple
//   D2 — the empty derived/base dtors were folded into it
//   (INFERENSI: identical-body ICF; the slot target itself is
//   TERAMATI).
// - Clone 0x3F8820 (60 bytes, TaskBasic.h:3468):
//   CTask::operator new(0x10), CTaskSimple C2 on the result,
//   vptr store, return. `this` is never read (quirk
//   TERAMATI): m_pParent is not copied, the clone's parent
//   is the nullptr the base ctor writes. The allocation
//   result is not null-checked before the base ctor and the
//   vptr store write through it (quirk TERAMATI).
// - GetTaskType 0x3F885C (8 bytes, TaskBasic.h:3469):
//   returns 1801.
// - Serialize 0x3F886C (168 bytes, TaskBasic.h:3475): saves
//   only the (virtual) task type — GetTaskType through
//   vtable slot 5, AddDataFence first when the UseDataFence
//   byte (0xC88608) is nonzero, then a malloc(4) buffer
//   holding the int32 type goes to
//   CGenericGameStorage::_SaveDataToWorkBuffer(buf, 4) and
//   is freed; afterwards GetTaskType is called again and a
//   mismatch against the hard-coded 1801 reports
//   ClassSerializeError(1801, GetTaskType()) — so GetTaskType
//   runs twice on the match path, three times on the
//   mismatch path (quirk kept, TERAMATI). The malloc result
//   is not null-checked before the store (quirk TERAMATI).
// All four bodies were inline in TaskBasic.h (INFERENSI from
// weakness + DWARF declaration lines inside the header);
// Clone/GetTaskType/Serialize are defined weak in the .cpp
// and the dtor is inline here, matching that. The ctor
// (TaskBasic.h:3456, body calls the CTaskSimpleNone ctor at
// 3457) has no out-of-line symbol in the target — DWARF marks
// _ZN22CTaskSimpleFinishBrainC2Ev DW_INL_inlined at every
// call site and Clone inlines it as base-ctor + vptr store
// (TERAMATI) — so it is defaulted inline here and has no
// ledger row. DWARF also declares a static CreateTask()
// (TaskBasic.h:3478) but no such symbol exists in the target
// (TERAMATI from nm; CTask::CreateTask case 1801 constructs
// the task inline instead) — declared below, deliberately
// undefined; BELUM TERBUKTI what its body was.
//
// Vtable _ZTV22CTaskSimpleFinishBrain @ 0x82BCD8 (address
// point +0x10), 11 slots TERAMATI from relocations:
// 0 CTaskSimple D2 (0x5D7348), 1 own D0 (0x3F87FC), 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 GetTaskType, 6 CTask::StopTimer,
// 7 CTaskSimpleNone::MakeAbortable (0x3F8864), 8 Serialize,
// 9 CTaskSimpleNone::ProcessPed (0x3F8914),
// 10 CTaskSimple::SetPedPosition. The target has no
// _ZTI/_ZTS for this class (TERAMATI from nm).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h via
//   TaskSimpleNone.h (non-pure form); do not include
//   TaskManager.h in the same TU. CPed/CEvent stay
//   forward-declared and are never dereferenced here.
// - Task/Task.cpp CreateTask case 1801 constructs this class
//   inline (CTaskSimple C2 + vtable store via an asm-label
//   reference to _ZTV22CTaskSimpleFinishBrain) and
//   Scripts/RunningScript.cpp carries a local stand-in
//   `class CTaskSimpleFinishBrain : public CTaskSimple {};`
//   (wrong base, same 0x10 layout); point both at this
//   header and drop the stand-in. tests/test_task.cpp
//   carries a stub _ZTV22CTaskSimpleFinishBrain storage; the
//   real vtable emitted here must win over it once this TU
//   joins the library.
// - Defining the dtor inline here still emits own D1/D2 (and
//   _ZTI/_ZTS with RTTI) in TUs that use the vtable, none of
//   which exist in the target (TERAMATI), and slot 0 then
//   points at the own D2 instead of CTaskSimple's. Same
//   known mismatch as CTaskSimpleNone/TaskSimplePause, from
//   the non-pure TaskAttack.h base. BELUM TERBUKTI: whether
//   any TU relies on the folded slot-0 target being
//   CTaskSimple's D2 specifically.

class CTaskSimpleFinishBrain : public CTaskSimpleNone {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row); only the CTaskSimpleNone base ctor + vptr
    // store (TERAMATI in Clone).
    CTaskSimpleFinishBrain() = default; // TaskBasic.h:3456
    // Inline in the original; only the weak D0 0x3F87FC is
    // emitted (calls CTaskSimple D2, then CTask operator
    // delete — TERAMATI). Slot 0 stays the folded base D2.
    ~CTaskSimpleFinishBrain() override {} // TaskBasic.h:3464

    // Fresh default-constructed copy; m_pParent not copied.
    CTask* Clone() const override;      // 0x3F8820
    int32 GetTaskType() const override; // 0x3F885C, returns 1801
    // Saves only the virtual task type (see header quirks);
    // no fields exist to save. 0x3F886C
    void Serialize() override;

    // Declared in DWARF (TaskBasic.h:3478); no symbol in the
    // target, deliberately undefined (see header note).
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleFinishBrain, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; the only member is the inherited m_pParent.
VALIDATE_OFFSET(CTaskSimpleFinishBrain, m_pParent, 0x8);
#pragma GCC diagnostic pop
