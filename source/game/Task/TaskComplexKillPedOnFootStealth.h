#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskComplexKillPedOnFoot.h" // CTaskComplexKillPedOnFoot
                                      // (via TaskComplexFollowNodeRoute.h:
                                      // CTaskComplex; via TaskAttack.h:
                                      // CTask/CTaskSimple)

// CTaskComplexKillPedOnFootStealth — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:903, size
// 0x60). All 10 ledger symbols reimplemented in
// TaskComplexKillPedOnFootStealth.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Unlike the armed/melee variants, this class really does
// derive from CTaskComplexKillPedOnFoot (DWARF inheritance at
// +0x00, TERAMATI); m_vecLastPositionSeen sits at +0x4C, in
// the base class's tail padding (base size 0x50, its last
// member ends at 0x4C). Task type 1028. The ctor forwards
// (target, -1, 0, 0, 0, COMPETENCE_AVERAGE) to the base, seeds
// m_vecLastPositionSeen with (0, 0, -9999.9f) and
// m_iCantSeePedStartTime with -1, then overwrites the vector
// with the target position when the target is non-null — so a
// null target leaves the -9999.9f z sentinel in place, which
// ControlSubTask later uses to pick between investigating the
// last seen position (z > -9999.9f) and a stand-still /
// run-anim / scratch-head sequence (z <= -9999.9f).
// CreateFirstSubTask says line 205 and defers to the base;
// CreateNextSubTask defers to the base CreateFirstSubTask only
// when the finished subtask was type 244 or 935 and the ped
// could still be seen (m_iCantSeePedStartTime == -1),
// otherwise it aborts IK and returns nullptr. MakeAbortable
// and Serialize are inherited unchanged (vtable TERAMATI), so
// Serialize hits the base class-serialize error path because
// GetTaskType() != 1000 (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplexKillPedOnFoot comes from its own header; the
//   identical CTaskComplex copy in TaskManager.h must not be
//   included in the same TU.
// - Events/EventHandler.cpp carries a local asm-label
//   declaration of this ctor and tests/collision_stubs.cpp
//   weak-stubs it; replace those with this header at dedupe.
// - CPed is forward-declared only (via the base header); the
//   .cpp reaches its fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-built scratch-head subtask gets
//   its vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CTaskComplexKillPedOnFootStealth
    : public CTaskComplexKillPedOnFoot {
public:
    explicit CTaskComplexKillPedOnFootStealth(CPed* target);
    // 0x5E4570 (C1/C2)
    ~CTaskComplexKillPedOnFootStealth() override;
    // 0x5E3080 (D1/D2, identical-code-folded with the base
    // dtor in the locked build) / D0 0x5E4664

    CTask* Clone() const override;        // 0x5EEAD4
    int32 GetTaskType() const override;   // 0x5EEBCC, returns 1028
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5E46AC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5E4748
    CTask* ControlSubTask(CPed* ped) override;     // 0x5E4790

public: // protected in the original (DWARF decl lines 931-932)
    CVector m_vecLastPositionSeen;   // 0x4C
    int32 m_iCantSeePedStartTime;    // 0x58
};
VALIDATE_SIZE(CTaskComplexKillPedOnFootStealth, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillPedOnFootStealth,
                m_vecLastPositionSeen, 0x4C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootStealth,
                m_iCantSeePedStartTime, 0x58);
#pragma GCC diagnostic pop
