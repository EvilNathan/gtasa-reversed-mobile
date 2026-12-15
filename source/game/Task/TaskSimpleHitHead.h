#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleHitHead — original in Task/TaskCollisionResponse.cpp
// (DWARF decl Task/TaskCollisionResponse.h:20, size 0x20). All 12
// ledger rows (9 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskSimpleHitHead.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 500 (0x1F4). Anim group 0, anim 0x26, blend delta
// 8.0f (TERAMATI; anim name BELUM TERBUKTI). Quirks kept
// (TERAMATI): the ctor leaves padding 0x11..0x17 untouched;
// Clone copies no state; the dtor re-points a live anim's finish
// callback at DefaultAnimCB but does not null m_pAnim nor touch
// its blend delta; MakeAbortable ignores ped and event entirely
// (no event-priority check) — priority 1..2 fades the anim
// (blend delta -4.0f at anim+0x34), installs DefaultAnimCB,
// nulls m_pAnim, sets m_bIsFinished and returns true, while any
// other priority only writes blend delta -4.0f into a live anim
// and returns false, keeping m_pAnim, its callback and
// m_bIsFinished untouched; ProcessPed, after starting the anim,
// re-reads m_bIsFinished and returns that (not a plain false);
// StartAnim/ProcessPed pass the BlendAnimation result to
// SetFinishCallback without a null check; FinishAnimHitHeadCB
// nulls m_pAnim before setting m_bIsFinished, ignores its anim
// argument and does not null-check data; Serialize saves only
// the task type, no member. DWARF also declares a static
// CreateTask (TaskCollisionResponse.h:47) but no such symbol is
// emitted in the target or listed in the ledger, so it is not
// defined here (why it is absent: BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Members are public here, matching the other
//   task headers in this tree (original access BELUM TERBUKTI:
//   DWARF carries no accessibility tag on the members).
// - EventHandler.cpp and TaskComplexJump.cpp still call the
//   ctor through asm-label externals (the latter's comment says
//   "ctor not yet reversed"); collision_stubs.cpp has a weak
//   inert stub for the ctor and test_task_complex_jump.cpp a
//   local stub — dedupe at integration.

class CTaskSimpleHitHead : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10 (DWARF :54)
    uint8 m_pad11[7];               // 0x11, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x18 (DWARF :55)

    CTaskSimpleHitHead();            // 0x61B278 (C1/C2)
    ~CTaskSimpleHitHead() override;  // 0x61B2B0 / D0 0x61B2F8

    CTask* Clone() const override;      // 0x620428, fresh state
    int32 GetTaskType() const override; // 0x62046C, returns 500
    // Priority 1..2: abort as described above, true. Otherwise
    // only anim blend delta = -4.0f (if anim), false. Ped and
    // event are never read (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x61B348
    // Finished: true. Anim live: false. Otherwise starts the
    // anim and returns m_bIsFinished re-read afterwards.
    bool ProcessPed(CPed* ped) override; // 0x61B3BC
    void Serialize() override;           // 0x620474, type only

    // Blends group 0 / anim 0x26, delta 8.0f, and installs
    // FinishAnimHitHeadCB with this as data.
    void StartAnim(CPed* ped); // 0x61B42C
    // data->m_pAnim = nullptr, then data->m_bIsFinished = true
    // (in that order); anim unused, data not null-checked.
    static void FinishAnimHitHeadCB(CAnimBlendAssociation* anim,
                                    void* data); // 0x61B470
};
VALIDATE_SIZE(CTaskSimpleHitHead, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleHitHead, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleHitHead, m_pAnim, 0x18);
#pragma GCC diagnostic pop
