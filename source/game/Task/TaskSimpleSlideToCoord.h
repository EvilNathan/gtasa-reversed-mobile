#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskSimpleRunNamedAnim.h" // CTaskSimpleRunNamedAnim base
                                    // (+ CTaskSimpleAnim/CTaskSimple
                                    // via TaskAttack.h)

// CTaskSimpleSlideToCoord — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1888, size 0x90). All 11 ledger
// symbols (C1/C2 and D1/D2 share bodies) reimplemented in
// TaskSimpleSlideToCoord.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF carries no member list, so
// member/parameter names are INFERENSI; offsets/types/sizes
// are TERAMATI.
//
// Task type 934 (0x3A6). Slides the ped towards a target
// position by writing speed-scaled right/forward components
// of the remaining delta into ped+0x634/+0x638, optionally
// while a named anim plays (second ctor). Own fields
// (overlay struct below): m_vecTargetPos 0x74,
// m_fTargetHeading 0x80, m_fSlideSpeed 0x84, m_flags 0x88
// (bit0 = first ProcessPed still pending, bit1 = has named
// anim; other bits keep whatever the allocation contained,
// TERAMATI), m_nEndTime 0x8C (deadline in
// CTimer::m_snTimeInMilliseconds units, -1 = not set yet).
//
// Quirks kept (all TERAMATI):
// - The no-anim ctor and a no-anim Clone never write
//   m_nEndTime; ProcessPed then reads whatever the allocation
//   held (the anim ctor/Clone set it to -1).
// - Clone drops the base dontInterrupt/offsetAtEnd/
//   holdLastFrame bools (passes false) and keeps only
//   runInSequence (bit4 of the base flag byte).
// - MakeAbortable returns true without touching anything
//   when there is no named anim; otherwise it tail-calls
//   CTaskSimpleAnim::MakeAbortable.
// - ProcessPed's deadline is only armed once m_nEndTime is
//   -1: +2000 ms with no anim, +500 ms once the anim reports
//   finished. The expiry test is unsigned
//   (m_nEndTime < now), so -1 never expires.
// - The slide delta ignores z for the distance test
//   (dist2 = dx*dx + dy*dy + 0.0f, threshold 0.0025f) but
//   includes dz in the right/forward projection; a null ped
//   matrix falls back to ped+0x08 for the position yet is
//   still dereferenced for the projection when far away.
// - First ProcessPed runs a stack CTaskSimpleStandStill
//   (ms_iStandStillTime, false, false, 8.0f), and for a
//   player ped calls MakeAbortable(ped, 2, nullptr) on the
//   task at intelligence+0x28 with no null check, then stores
//   m_fTargetHeading at ped+0x6C8 and clears flag bit0.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - m_vecTargetPos starts at 0x74, inside the base tail
//   padding, but the canonical TaskSimpleRunNamedAnim.h
//   declares m_pad72[6] there, so the own members cannot be
//   declared normally without shifting them to 0x78. They
//   are reached by raw offset in the .cpp (overlay layout
//   validated below) and m_tailStorage only pads the size
//   to 0x90. Dedupe: drop m_pad72 from
//   TaskSimpleRunNamedAnim.h and declare the members
//   normally (m_animID at 0x70 then leaves 0x72..0x73 pad).
// - The base default ctor is only declared (protected) in
//   TaskSimpleRunNamedAnim.h; the original inlines it into
//   the no-anim ctor (CTaskSimpleAnim(false) + zeroed
//   m_timer, TERAMATI), so its inline body is defined below.
//   Dedupe: move that body into TaskSimpleRunNamedAnim.h.
// - CPed/CEvent are forward-declared only (via TaskAttack.h);
//   the .cpp reaches ped fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. Serialize (vtable slot 8) is
//   inherited from CTaskSimpleRunNamedAnim (TERAMATI).

// Inline body of the base default ctor (see conflict note).
// Only m_timer is zeroed; every other base field keeps
// whatever the allocation contained (TERAMATI).
inline __attribute__((always_inline))
CTaskSimpleRunNamedAnim::CTaskSimpleRunNamedAnim()
    : CTaskSimpleAnim(false) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

class CTaskSimpleSlideToCoord : public CTaskSimpleRunNamedAnim {
public:
    // CVector m_vecTargetPos;   // 0x74, see conflict note
    // float m_fTargetHeading;   // 0x80
    // float m_fSlideSpeed;      // 0x84
    // uint8 m_flags;            // 0x88, bit0/bit1 above
    // int32 m_nEndTime;         // 0x8C, not written here
    uint8 m_tailStorage[0x18];    // 0x78..0x8F storage only

    // No named anim; flag bit0 set, bit1 cleared, other bits
    // preserved. 0x63D58C (C1/C2)
    CTaskSimpleSlideToCoord(const CVector& targetPos,
                            float targetHeading,
                            float slideSpeed);
    // Named anim via the base ctor with dontInterrupt,
    // offsetAtEnd and holdLastFrame forced false (TERAMATI);
    // flag bits 0 and 1 set, m_nEndTime = -1.
    // 0x63D600 (C1/C2)
    CTaskSimpleSlideToCoord(const CVector& targetPos,
                            float targetHeading,
                            float slideSpeed,
                            const char* animName,
                            const char* animGroupName,
                            int32 flags, float blendDelta,
                            bool runInSequence, int32 time);
    // Inherited body: CTaskSimpleAnim cleanup only.
    // 0x63D69C (D1/D2) / D0 0x63D6A0
    ~CTaskSimpleSlideToCoord() override;

    CTask* Clone() const override;      // 0x640400
    int32 GetTaskType() const override; // 0x640504, returns 934
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63D6C4
    bool ProcessPed(CPed* ped) override;              // 0x63D6D8
};
VALIDATE_SIZE(CTaskSimpleSlideToCoord, 0x90);

// Overlay of the own members (see conflict note); validates
// the offsets read from the disassembly.
struct CTaskSimpleSlideToCoordTail {
    uint8 m_pad00[0x74];
    CVector m_vecTargetPos;  // 0x74
    float m_fTargetHeading;  // 0x80
    float m_fSlideSpeed;     // 0x84
    uint8 m_flags;           // 0x88
    uint8 m_pad89[3];        // 0x89
    int32 m_nEndTime;        // 0x8C
};
VALIDATE_SIZE(CTaskSimpleSlideToCoordTail, 0x90);
VALIDATE_OFFSET(CTaskSimpleSlideToCoordTail, m_vecTargetPos, 0x74);
VALIDATE_OFFSET(CTaskSimpleSlideToCoordTail, m_fTargetHeading, 0x80);
VALIDATE_OFFSET(CTaskSimpleSlideToCoordTail, m_fSlideSpeed, 0x84);
VALIDATE_OFFSET(CTaskSimpleSlideToCoordTail, m_flags, 0x88);
VALIDATE_OFFSET(CTaskSimpleSlideToCoordTail, m_nEndTime, 0x8C);
