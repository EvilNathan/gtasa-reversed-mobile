#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CVector, fwd decls

// CTaskSimplePlayerOnFoot — original in Task/TaskPlayer.cpp
// (DWARF decl Task/TaskPlayer.h:15, size 0x48). All 16 ledger
// symbols reimplemented in TaskSimplePlayerOnFoot.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks kept (TERAMATI): GetTaskType returns 0, so Serialize
// writes 0 and its ClassSerializeError(0, ...) check can only
// fire through a subclass override; the ctor never writes
// m_vecEdge/m_fEdgeHeading/m_nEdgeSurfaceType/m_pClimbEnt
// (0x10..0x2F), so they are indeterminate until TestForClimb
// fills them in PlayerControlZelda; Clone is a fresh ctor, not
// a copy; ProcessPed passes the UseGun task (not `this`) as
// the `this` of PlayerControlZeldaWeapon, which never reads
// `this`, so it is unobservable — the call here uses `this`
// (deviation in register only, noted in the .cpp); the seven
// static floats are not read by any of the 16 functions (the
// sprint/heading rates live in the callees, INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CVector come from TaskAttack.h.
//   CPed/CPlayerPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared there; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.
// - CheckForTargetToPutHandsUp (free function at 0x653140 in
//   the same original TU) is not a ledger symbol of this
//   class and is called as an external, not reimplemented.

class CTaskSimplePlayerOnFoot : public CTaskSimple {
public:
    // Statics (addresses/initial values TERAMATI from nm/.data
    // of the locked build).
    static float FIGHTER_HEADING_CHANGE_RATE; // 0x88CE6C, -0.05
    static float DUCK_HEADING_CHANGE_RATE;    // 0x88CE70, 0.05
    static float SPRINT_THRESHOLD;            // 0x88CE74, 5
    static float SPRINT_MAX;                  // 0x88CE78, 11
    static float SPRINT_TAPADD;               // 0x88CE7C, 4
    static float SPRINT_HOLDSUB;              // 0x88CE80, 0.7
    static float SPRINT_RELEASESUB;           // 0x88CE84, 0.2

    // Union so the ctor leaves it untouched (CVector has
    // default member initialisers); see quirk note above.
    union {
        CVector m_vecEdge;          // 0x10, ctor leaves it
    };
    float m_fEdgeHeading;           // 0x1C, ctor leaves it (quirk)
    uint8 m_nEdgeSurfaceType;       // 0x20, ctor leaves it (quirk)
    uint8 m_pad21[7];               // 0x21
    CEntity* m_pClimbEnt;           // 0x28, ctor leaves it (quirk)
    int32 m_nPlayerIdlesAnimBlock;  // 0x30
    uint32 m_nLastFrameProcessed;   // 0x34
    uint32 m_nFightIdleMoveCount;   // 0x38
    float m_fControlSprint;         // 0x3C
    CEntity* m_lastLookAtEntity;    // 0x40

    CTaskSimplePlayerOnFoot();              // 0x652E90 (C1/C2)
    ~CTaskSimplePlayerOnFoot() override;    // 0x652EE8 / D0 0x652EEC

    CTask* Clone() const override;          // 0x658910, fresh ctor
    int32 GetTaskType() const override;     // 0x658974, returns 0
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x652F10
    void Serialize() override;              // 0x65897C
    bool ProcessPed(CPed* ped) override;    // 0x655E28, returns false

    void ProcessPlayerWeapon(CPlayerPed* ped);   // 0x65329C
    void PlayIdleAnimations(CPlayerPed* ped);    // 0x654A8C
    void PlayerControlZelda(CPlayerPed* ped, bool flag); // 0x65596C
    void PlayerControlZeldaWeapon(CPlayerPed* ped);      // 0x6552E4
    void PlayerControlFighter(CPlayerPed* ped);          // 0x654D38
    void PlayerControlDucked(CPlayerPed* ped);           // 0x655570

    // Declared in DWARF (TaskPlayer.h:64) but with no
    // out-of-line symbol in the locked build (INFERENSI:
    // inlined/never emitted); declared only so the 16 ledger
    // symbols stay exact.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimplePlayerOnFoot, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_vecEdge, 0x10);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_fEdgeHeading, 0x1C);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_nEdgeSurfaceType, 0x20);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_pClimbEnt, 0x28);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_nPlayerIdlesAnimBlock, 0x30);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_nLastFrameProcessed, 0x34);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_nFightIdleMoveCount, 0x38);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_fControlSprint, 0x3C);
VALIDATE_OFFSET(CTaskSimplePlayerOnFoot, m_lastLookAtEntity, 0x40);
#pragma GCC diagnostic pop
