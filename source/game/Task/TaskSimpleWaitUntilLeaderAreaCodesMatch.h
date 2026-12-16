#pragma once

#include "../../core/Types.h"
#include "TaskSimpleWaitUntilAreaCodesMatch.h" // base class
                                  // (+ CTask/CTaskSimple via
                                  // TaskAttack.h, CVector via
                                  // Core/Vector.h)

// CTaskSimpleWaitUntilLeaderAreaCodesMatch — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:3318,
// size 0x48, public base
// CTaskSimpleWaitUntilAreaCodesMatch). All 7 ledger rows
// (CreateTask, MakeAbortable, ProcessPed, D0, Clone,
// GetTaskType, Serialize) reimplemented in
// TaskSimpleWaitUntilLeaderAreaCodesMatch.cpp from the
// arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 278 (0x116). The ctor (TaskBasic.h:3322) and
// dtor (:3328) have no out-of-line ledger symbol: the ctor
// is inlined at every call site in the binary (CreateTask
// calls the base ctor out of line, Clone inlines the whole
// chain) and only the weak deleting destructor D0
// (0x5FA150) is emitted, with vtable slot 0 pointing
// straight at the base D2 (TERAMATI), so both are defined
// inline/defaulted here. The ctor builds the base with the
// leader ped and clears m_bGrabbedStartPos and m_b;
// m_vStartPos is left uninitialised (quirk, TERAMATI: no
// stores to 0x34..0x3F in CreateTask/Clone; the union
// below keeps CVector's default member initialisers from
// zeroing it). Clone re-runs the ctor with the same leader
// (registering a second reference, resetting every field
// instead of copying; quirks, TERAMATI). CreateTask loads
// one int32 pool ref, maps -1 to nullptr and anything else
// through CPools::GetPed, and constructs with that leader;
// m_bGrabbedStartPos/m_vStartPos/m_b are not saved by
// Serialize (only the type and the leader ref, as in the
// base), so they reset on load (quirk, TERAMATI).
// MakeAbortable returns true only at priority exactly 2
// and then also sets bit 0 (bUsesCollision, name from
// Core/Entity.h) of the ped's CEntity flags at +0x28; the
// ped is dereferenced without a null check at priority 2
// (quirks, TERAMATI). ProcessPed finishes (true, setting
// that same flag bit) when there is no leader, when
// CEntryExitManager::ms_exitEnterState is 0 and the ped's
// area code (+0x4B) equals the leader's, or when the
// CTaskSimpleStandStill::ProcessPed it delegates to (only
// on foot: flag byte +0x585 bit 0 clear, bInVehicle
// INFERENSI from siblings) returns true; a nonzero
// ms_exitEnterState skips the area test entirely (quirk,
// TERAMATI). While waiting it returns false: if m_b is
// already set nothing else happens, otherwise it asks the
// ped's task manager (intelligence at +0x538, manager at
// +8) for an active task of this task's own (virtual)
// type via CTaskManager::FindActiveTaskByType, and only
// when one is found does it set m_b and clear the ped's
// bUsesCollision bit. m_bGrabbedStartPos/m_vStartPos are
// never read or written by any of the 7 functions (why
// they exist: BELUM TERBUKTI). The ped argument is
// dereferenced without a null check on every path
// (TERAMATI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h through
//   TaskSimpleWaitUntilAreaCodesMatch.h /
//   TaskSimpleStandStill.h; the identical copies elsewhere
//   (e.g. TaskManager.h) must not be included in the same
//   TU. FindActiveTaskByType is reached by asm label, not
//   through TaskManager.h.
// - Task.cpp reaches CreateTask through an asm-label
//   extern and Peds/GroupEventHandler.cpp constructs this
//   class inline (base ctor + vtable pointer) and calls
//   ProcessPed through an asm label; those resolve to the
//   definitions here. tests/collision_stubs.cpp carries
//   weak inert stubs of CreateTask/ProcessPed; drop them
//   at dedupe.
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset and the externals by asm label.

class CPed;

class CTaskSimpleWaitUntilLeaderAreaCodesMatch
    : public CTaskSimpleWaitUntilAreaCodesMatch {
public:
    explicit CTaskSimpleWaitUntilLeaderAreaCodesMatch(
        CPed* leader)
        : CTaskSimpleWaitUntilAreaCodesMatch(leader),
          m_bGrabbedStartPos(false),
          m_b(false) {} // inlined in the original (no symbol)
    ~CTaskSimpleWaitUntilLeaderAreaCodesMatch() override =
        default; // D0 0x5FA150 (weak; no D1/D2, TERAMATI)

    CTask* Clone() const override;      // 0x5FA198
    int32 GetTaskType() const override; // 0x5FA228, 278
    // True only at priority 2, setting the ped's
    // bUsesCollision bit (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
                                        // 0x5F93B8
    void Serialize() override;          // 0x5FA230
    bool ProcessPed(CPed* ped) override; // 0x5F93DC

    // Load leader pool ref (-1 = none), construct.
    static CTask* CreateTask(); // 0x585944

public: // protected in the original (INFERENSI from the
        // DWARF decl order); public here for the host
        // tests, matching sibling headers.
    bool m_bGrabbedStartPos; // 0x30
    // 0x31..0x33 padding; union so the ctor leaves it
    // uninitialised as in the original (quirk, TERAMATI).
    union { CVector m_vStartPos; }; // 0x34
    bool m_b;                       // 0x40
    // 0x41..0x47 tail padding
};
VALIDATE_SIZE(CTaskSimpleWaitUntilLeaderAreaCodesMatch, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleWaitUntilLeaderAreaCodesMatch,
                m_pTargetPed, 0x28);
VALIDATE_OFFSET(CTaskSimpleWaitUntilLeaderAreaCodesMatch,
                m_bGrabbedStartPos, 0x30);
VALIDATE_OFFSET(CTaskSimpleWaitUntilLeaderAreaCodesMatch,
                m_vStartPos, 0x34);
VALIDATE_OFFSET(CTaskSimpleWaitUntilLeaderAreaCodesMatch, m_b,
                0x40);
#pragma GCC diagnostic pop
