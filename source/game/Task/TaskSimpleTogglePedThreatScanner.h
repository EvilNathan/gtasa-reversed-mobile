#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask/CTaskSimple (canonical)

// CTaskSimpleTogglePedThreatScanner — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:2535,
// size 0x18, public CTaskSimple base). All 7 ledger symbols
// (CreateTask, ProcessPed, D0, Clone, GetTaskType,
// MakeAbortable, Serialize) reimplemented in
// TaskSimpleTogglePedThreatScanner.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF (TaskBasic.h:
// 2587-2589); ctor parameter names are INFERENSI (DWARF
// has none, only const bool x3).
//
// Task type 1301 (0x515). The ctor (TaskBasic.h:2539,
// _ZN33CTaskSimpleTogglePedThreatScannerC2Ebbb) and dtor
// (:2549) have no out-of-line ledger symbol: the ctor is
// inlined at every call site (DWARF DW_INL_inlined;
// CreateTask/Clone call the CTaskSimple base ctor out of
// line, store the three bools, then the vptr) and only
// the weak deleting destructor D0 (0x5F9D80, base D2 +
// CTask::operator delete) is emitted, with vtable slot 0
// pointing straight at CTaskSimple::~CTaskSimple (D2)
// (TERAMATI from the vtable relocations at 0x835B58), so
// both are defined inline/defaulted here. Clone,
// GetTaskType, MakeAbortable, Serialize and CreateTask
// are weak in the locked build (inline in the original
// header, INFERENSI); ProcessPed is strong
// (TaskBasic.cpp). They are defined out of line in the
// .cpp here, matching sibling headers; the mangled names
// are identical either way.
//
// Behaviour (TERAMATI): one-shot task. ProcessPed copies
// the three activation bools into the ped's intelligence
// (ped+0x538, name INFERENSI from siblings) at +0x3E4
// (first two as one uint16 store) and +0x3E6 — inside
// the CEventScanner block, INFERENSI the
// CPedAcquaintanceScanner activation bools (cf.
// TaskComplexKillAllThreats.cpp: timer at +0x3D8, bools
// at +0x3E4..0x3E6) — and always returns true. Neither
// ped nor the intelligence pointer is null-checked
// (quirk). MakeAbortable always returns false and
// touches nothing (quirk: the task cannot be aborted).
// Serialize writes the type id, then (only when the
// virtual GetTaskType() still returns 1301) the three
// bools, each fence-guarded; on mismatch it calls
// ClassSerializeError(1301, GetTaskType()) and writes no
// bools. CreateTask loads the three bools in member
// order and constructs; there is no pool-ref/entity
// state to restore.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; the
//   identical copies elsewhere (e.g. TaskManager.h) must
//   not be included in the same TU. CPed/CEvent stay
//   forward-declared (via TaskAttack.h); the .cpp reaches
//   ped fields by raw offset and externals by asm label.
// - Members carry no DWARF accessibility (private in the
//   original, INFERENSI); public here for the host tests,
//   matching sibling headers.

class CTaskSimpleTogglePedThreatScanner : public CTaskSimple {
public:
    CTaskSimpleTogglePedThreatScanner(
        const bool activatedEverywhere,
        const bool activatedInVehicle,
        const bool activatedDuringScriptCommands)
        : m_bActivatedEverywhere(activatedEverywhere),
          m_bActivatedInVehicle(activatedInVehicle),
          m_bActivatedDuringScriptCommands(
              activatedDuringScriptCommands) {}
    // Inlined in the original (no symbol, TERAMATI).
    ~CTaskSimpleTogglePedThreatScanner() override = default;
    // D0 0x5F9D80 (weak; no D1/D2 symbol, TERAMATI)

    CTask* Clone() const override;      // 0x5F9DA4
    int32 GetTaskType() const override; // 0x5F9DFC, 1301
    // Always false, ignores everything. 0x5F9E04
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    void Serialize() override; // 0x5F9E0C
    // Writes the three bools into the ped intelligence
    // scanner flags; always true. 0x5F6A80
    bool ProcessPed(CPed* ped) override;

    // Load the three bools, construct. 0x58B1FC
    static CTask* CreateTask();

public: // private in the original (INFERENSI, see above)
    bool m_bActivatedEverywhere;             // 0x10
    bool m_bActivatedInVehicle;              // 0x11
    bool m_bActivatedDuringScriptCommands;   // 0x12
    // 0x13..0x17 tail padding (untouched by the ctor,
    // TERAMATI: no stores past 0x12 in CreateTask/Clone)
};
VALIDATE_SIZE(CTaskSimpleTogglePedThreatScanner, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleTogglePedThreatScanner,
                m_bActivatedEverywhere, 0x10);
VALIDATE_OFFSET(CTaskSimpleTogglePedThreatScanner,
                m_bActivatedInVehicle, 0x11);
VALIDATE_OFFSET(CTaskSimpleTogglePedThreatScanner,
                m_bActivatedDuringScriptCommands, 0x12);
#pragma GCC diagnostic pop
