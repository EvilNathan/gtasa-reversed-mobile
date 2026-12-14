#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexWalkRoundFire — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:871, size 0x48). All 13 ledger
// symbols (11 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexWalkRoundFire.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 514 (0x202). The subtask is a
// CTaskSimpleGoToPoint (alloc 0x38) towards the detour point
// computed round a sphere at m_vFirePos/m_fFireRadius;
// CreateNextSubTask always returns nullptr, so the task ends
// when that subtask finishes (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical CTaskComplex copy in TaskManager.h must not be
//   included in the same TU); CTask comes from TaskAttack.h
//   via it. PedGeometryAnalyser.h defines its own CPointRoute
//   — do not include it together with
//   TaskComplexFollowNodeRoute.h in one TU, so the .cpp calls
//   ComputeRouteRoundSphere through an asm label instead.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names.
// - EventHandler.cpp already references this ctor via an asm
//   label; tests/collision_stubs.cpp and
//   tests/test_event_handler.cpp have weak/inert stubs for it
//   that the real definition here supersedes.
// - ms_fFireRadius is a plain `static const float` (3.0 at
//   0x760614) in the original; it is constexpr here so this TU
//   emits no data symbol outside the 13 ledger functions.
//   Restore the out-of-line definition when integrating if
//   other TUs odr-use it (BELUM TERBUKTI that any does).

class CPed;

class CTaskComplexWalkRoundFire : public CTaskComplex {
public:
    static constexpr float ms_fFireRadius = 3.0f; // 0x760614

    // m_vStartPos is left as whatever the allocation contained
    // (quirk, TERAMATI); CreateFirstSubTask fills it from the
    // ped position.
    CTaskComplexWalkRoundFire(int32 moveState,
                              const CVector& firePos,
                              float fireRadius,
                              const CVector& target);
    // 0x61FFC8 (C1/C2)
    ~CTaskComplexWalkRoundFire() override; // 0x620040 / D0 0x620044

    // Inline ctor with the stored fields; m_vStartPos is NOT
    // copied, so the clone's is uninitialised (quirk, TERAMATI).
    CTask* Clone() const override;        // 0x621CA4
    int32 GetTaskType() const override;   // 0x621D1C, returns 514
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x620068
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x620070
    CTask* ControlSubTask(CPed* ped) override;     // 0x620190
    void Serialize() override;                     // 0x621D24

    static CTask* CreateTask(); // 0x586C64

public: // private/protected in the original (DWARF)
    const int32 m_iMoveState;        // 0x18
    union { CVector m_vFirePos; };   // 0x1C
    float m_fFireRadius;             // 0x28
    union { CVector m_vTarget; };    // 0x2C
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves m_vStartPos untouched in the ctor (quirk
    // above), so no member may be defaulted.
    union { CVector m_vStartPos; };  // 0x38

    // Sphere at m_vFirePos/m_fFireRadius, route from the
    // stored m_vStartPos (not refreshed from the ped — quirk)
    // to m_vTarget; the bool result of the route computation
    // is discarded, so on failure `detourTarget` may be left
    // untouched (quirk, TERAMATI). 0x620124
    void ComputeDetourTarget(const CPed& ped,
                             CVector& detourTarget);
};
VALIDATE_SIZE(CTaskComplexWalkRoundFire, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWalkRoundFire, m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexWalkRoundFire, m_vFirePos, 0x1C);
VALIDATE_OFFSET(CTaskComplexWalkRoundFire, m_fFireRadius, 0x28);
VALIDATE_OFFSET(CTaskComplexWalkRoundFire, m_vTarget, 0x2C);
VALIDATE_OFFSET(CTaskComplexWalkRoundFire, m_vStartPos, 0x38);
#pragma GCC diagnostic pop
