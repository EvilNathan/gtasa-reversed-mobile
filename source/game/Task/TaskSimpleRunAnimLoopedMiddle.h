#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunNamedAnim.h" // CTaskSimpleAnim base, CTaskTimer

// CTaskSimpleRunAnimLoopedMiddle — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:312, size 0x80, base
// CTaskSimpleAnim directly). All 9 ledger symbols (C1/C2 share
// one body per ctor; 7 unique bodies) reimplemented in
// TaskSimpleRunAnimLoopedMiddle.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 424. Two flavours: group/id (m_pAnimHierarchy null,
// m_flags 0) and named (hierarchy resolved in the ctor via
// CAnimManager::GetAnimationBlock/GetAnimation, m_animGroup 0,
// m_animID 191 sentinel). ProcessPed (re)starts the anim and
// arms m_timer for m_loopTime ms; while the timer has not
// expired it jumps the association back to m_loopStartTime
// whenever the current time passes m_loopEndTime (looping the
// middle of the anim), after expiry it just returns false and
// lets the finish callback end the task. StartAnim only blends
// + arms the callback: it does NOT set the loop times or the
// timer (TERAMATI asymmetry). The destructor is implicit in
// the original (DWARF artificial, vtable D2 slot =
// CTaskSimpleAnim's D2, only the deleting D0 exists as a
// symbol), so none is declared here either.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleAnim comes from TaskSimplePlayHandSignalAnim.h
//   via TaskSimpleRunNamedAnim.h; CTaskTimer from
//   TaskComplexFollowNodeRoute.h via it; CTask/CTaskSimple/
//   AssocGroupId/AnimationId from TaskAttack.h via both.
//   CPed/CEvent/CAnimBlendAssociation/CAnimBlendHierarchy are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and other externals via asm
//   labels with the original mangled names.
// - No other TU references this class yet (grep TERAMATI), so
//   no stand-ins to repoint.

class CTaskSimpleRunAnimLoopedMiddle : public CTaskSimpleAnim {
public:
    // Parameter names from DWARF (TERAMATI). m_flags = 0,
    // m_pAnimHierarchy = nullptr, m_animName/m_animGroupName
    // and m_loopStartTime/m_loopEndTime left untouched
    // (quirks). Flag bits 3..7 keep whatever the allocation
    // contained; bit2 = bHoldLastFrame.
    CTaskSimpleRunAnimLoopedMiddle(AssocGroupId animGroup,
                                   AnimationId animID,
                                   float fBlendDelta,
                                   float loopStartRatio,
                                   float loopEndRatio,
                                   int32 loopTime,
                                   bool bHoldLastFrame); // 0x5D808C
    // Names strcpy'd unbounded into 24/16-byte buffers; the
    // animation block result is passed to GetAnimation with
    // NO null check (unlike CTaskSimpleRunNamedAnim).
    // m_animGroup = 0, m_animID = 191 (TERAMATI sentinel).
    CTaskSimpleRunAnimLoopedMiddle(const char* pAnimName,
                                   const char* pAnimGroupName,
                                   int32 flags, float fBlendDelta,
                                   float loopStartRatio,
                                   float loopEndRatio,
                                   int32 loopTime,
                                   bool bHoldLastFrame); // 0x5D8134
    // No destructor declared: implicit, see header comment.
    // D0 0x5D94F0, D2 slot inherited from CTaskSimpleAnim.

    // Named ctor when m_pAnimHierarchy is set (hierarchy is
    // re-resolved by name), group ctor otherwise; loop times
    // are not carried over (TERAMATI).
    CTask* Clone() const override;      // 0x5D9580
    int32 GetTaskType() const override; // 0x5D96F0, m_iTaskType
    bool ProcessPed(CPed* ped) override; // 0x5D8218
    // MakeAbortable (slot 7) and Serialize (slot 8) are
    // inherited from CTaskSimpleAnim / CTask (TERAMATI
    // vtable); this class overrides neither.

    // Protected in the original (DWARF); public here like the
    // other reversed task headers so host tests can drive it.
    // Blends (hierarchy flavour when m_pAnimHierarchy is set)
    // and arms the finish callback; no null check on the
    // blend result, no loop-time/timer setup (TERAMATI).
    void StartAnim(CPed* ped); // 0x5D8388

public: // protected in the original (DWARF)
    AssocGroupId m_animGroup; // 0x1C (reuses base tail padding)
    AnimationId m_animID;     // 0x20
    int32 m_flags;            // 0x24
    char m_animName[24];      // 0x28
    char m_animGroupName[16]; // 0x40
    CAnimBlendHierarchy* m_pAnimHierarchy; // 0x50
    float m_fBlendDelta;      // 0x58
    float m_loopStartRatio;   // 0x5C
    float m_loopEndRatio;     // 0x60
    float m_loopStartTime;    // 0x64, uninitialised by ctors
    float m_loopEndTime;      // 0x68, uninitialised by ctors
    int32 m_loopTime;         // 0x6C
    CTaskTimer m_timer;       // 0x70
    uint16 m_iTaskType;       // 0x7C
    uint8 m_pad7E[2];         // 0x7E
};
VALIDATE_SIZE(CTaskSimpleRunAnimLoopedMiddle, 0x80);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_flags, 0x24);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_animName, 0x28);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_animGroupName, 0x40);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_pAnimHierarchy, 0x50);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_fBlendDelta, 0x58);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_loopStartRatio, 0x5C);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_loopEndRatio, 0x60);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_loopStartTime, 0x64);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_loopEndTime, 0x68);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_loopTime, 0x6C);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_timer, 0x70);
VALIDATE_OFFSET(CTaskSimpleRunAnimLoopedMiddle, m_iTaskType, 0x7C);
#pragma GCC diagnostic pop
