#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer; CTask/
                                        // CTaskSimple via
                                        // TaskAttack.h

// CTaskSimplePlayerOnFire — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:2497, size 0x20). All 10 ledger
// rows (8 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskSimplePlayerOnFire.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 255 (0xFF). MakeAbortable always returns
// false (priority/event/ped ignored). Serialize saves only the
// task type. ms_iOnFireTime is 5000 (0x75F0E8) but ProcessPed
// uses the immediate 5000, not the static (TERAMATI).
//
// Quirks kept (TERAMATI): the ctor leaves padding 0x1A..0x1B
// (timer tail) and 0x1D..0x1F untouched; Clone copies nothing
// (fresh ctor, timer and m_bAddedDamageEvent reset);
// ProcessPed arms the timer on the
// first call and still runs the damage path in that same call;
// expiry is the unsigned compare start+duration <= now, and a
// swimming ped (GetTaskSwim non-null) extinguishes the fire
// and finishes even before expiry; a fireproof player
// (CWorld::Players[0] is the ped and FireProof at +0x18A)
// takes no damage but the task does NOT finish (returns
// false, fire left burning); bNotDamagedByFlames (physical
// flags bit 19) skips the damage calculation entirely but the
// scream still plays; when the damage kills and
// m_bAddedDamageEvent is already set, ProcessPed returns true
// without screaming or adding another event; the CEventDamage
// inflictor is nullptr even though the calculator's inflictor
// is the fire's starter entity, and its witnessedInVehicle
// flag is the ped's bInVehicle bit.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskTimer comes from TaskComplexFollowNodeRoute.h;
//   CTask/CTaskSimple from TaskAttack.h. Task.h is not included
//   in this TU (its CTask redefinition conflicts with
//   TaskAttack.h). The .cpp also includes Events/EventDamage.h
//   (CEventDamage/CPedDamageResponse layout) and Core/Timer.h
//   (CTimer statics); CPed/CFire stay forward-declared and are
//   reached by raw offset. Other externals are reached via asm
//   labels with the original mangled names.
// - DWARF declares a static CreateTask (TaskBasic.h:2520) but
//   the locked build has no such symbol and the ledger has no
//   row for it (BELUM TERBUKTI where it was inlined; presumably
//   the CTask::CreateTask factory), so it is declared only —
//   defining it would add a symbol the ledger does not have.
// - EventHandler.cpp and Task.cpp still call this class's ctor
//   through asm-label externals; collision_stubs.cpp has a weak
//   inert stub for the ctor (integration dedupes). Members are
//   public here, matching the other task headers in this tree
//   (original access for m_timer/m_bAddedDamageEvent is
//   BELUM TERBUKTI; DWARF shows no accessibility for them).

class CTaskSimplePlayerOnFire : public CTaskSimple {
public:
    static const int32 ms_iOnFireTime; // 0x75F0E8, = 5000

    CTaskTimer m_timer;        // 0x10
    bool m_bAddedDamageEvent;  // 0x1C
    uint8 m_pad1D[3];          // 0x1D, untouched by ctor

    CTaskSimplePlayerOnFire();  // 0x5F67E0 (C1/C2)
    ~CTaskSimplePlayerOnFire() override; // 0x5F681C / D0 0x5F6820

    CTask* Clone() const override;      // 0x5FC8EC
    int32 GetTaskType() const override; // 0x5FC934, returns 255
    // Always false (TERAMATI); see header quirk note.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FC93C
    bool ProcessPed(CPed* ped) override;              // 0x5F6844
    void Serialize() override;                        // 0x5FC944

    // Declared in DWARF, no out-of-line symbol in the locked
    // build; declared only so the 10 ledger rows stay exact.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimplePlayerOnFire, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePlayerOnFire, m_timer, 0x10);
VALIDATE_OFFSET(CTaskSimplePlayerOnFire, m_bAddedDamageEvent,
                0x1C);
#pragma GCC diagnostic pop
