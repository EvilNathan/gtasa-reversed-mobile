#pragma once

#include "../../core/Types.h"
#include "TaskComplexUseEffect.h" // base (via FollowNodeRoute)

// CTaskComplexUseEffectRunning -- original in
// Task/TaskBasic.h:1755 (DWARF, size 0x40, public base
// CTaskComplexUseEffect at offset 0, no members of its
// own). All 3 ledger symbols reimplemented in
// TaskComplexUseEffectRunning.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 259 (0x103). The ctor (DWARF TaskBasic.h:1759)
// and dtor (1764) are inline-only in the original: no
// out-of-line ctor symbol, and the vtable's D1 slot
// (0x835D08) points straight at the base
// CTaskComplexUseEffect D2; only the weak D0 (0x5FD5B0),
// Clone (0x5FD614) and GetTaskType (0x5FD6A0) exist.
// Clone inlines the ctor: base ctor stores m_iMoveState
// 4, then this ctor overwrites it with 6 (TERAMATI).
//
// Quirks kept (TERAMATI): Clone carries over only
// m_pEffect/m_pEntity -- m_pAttractor/m_pPed/m_bAbort
// and the subtask/parent are dropped, and the clone's
// move state is always 6 even if the source was mutated.
// The dtor adds no cleanup of its own; D0 inlines the
// base dtor (deregister only when m_pPed and
// m_pAttractor are both set, entity reference cleanup,
// CTaskComplex dtor) and tail-calls CTask::operator
// delete.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplexUseEffect/CTaskComplex come from
//   TaskComplexUseEffect.h / TaskComplexFollowNodeRoute.h;
//   the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU.
// - TaskComplexUseClosestFreeScriptedAttractor.cpp
//   inline-constructs this class by raw layout (weak
//   extern vtable); that copy can use this header at
//   dedupe.

class CTaskComplexUseEffectRunning
    : public CTaskComplexUseEffect {
public:
    // Inline in the original; see header note.
    CTaskComplexUseEffectRunning(C2dEffect* effect,
                                 CEntity* entity)
        : CTaskComplexUseEffect(effect, entity) {
        m_iMoveState = 6;
    }
    // Weak in the original (header-defined); defined weak
    // out-of-line in the .cpp. The defaulted dtor also
    // emits D1/D2, which the target folds into the base
    // D2 (integration conflict, as in the Sprint sibling).
    ~CTaskComplexUseEffectRunning() override; // D0 0x5FD5B0
    CTask* Clone() const override;      // 0x5FD614
    int32 GetTaskType() const override; // 0x5FD6A0, 259
};
VALIDATE_SIZE(CTaskComplexUseEffectRunning, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseEffectRunning, m_pEffect, 0x18);
VALIDATE_OFFSET(CTaskComplexUseEffectRunning, m_pEntity, 0x20);
VALIDATE_OFFSET(CTaskComplexUseEffectRunning, m_iMoveState,
                0x38);
VALIDATE_OFFSET(CTaskComplexUseEffectRunning, m_bAbort, 0x3C);
#pragma GCC diagnostic pop
