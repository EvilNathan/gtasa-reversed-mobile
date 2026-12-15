#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer (+ CTaskComplex)
#include "TaskSimplePlayHandSignalAnim.h" // CTaskSimpleAnim base

// CTaskSimpleRunNamedAnim — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:175, size 0x78). All 11 ledger
// symbols (C1/C2 share one body) reimplemented in
// TaskSimpleRunNamedAnim.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 401. Plays a named animation from a named anim
// block (hierarchy resolved in the ctor via
// CAnimManager::GetAnimationBlock/GetAnimation). The four ctor
// bools land in the CTaskSimpleAnim flag byte at 0x18:
// dontInterrupt bit1, runInSequence bit4, offsetAtEnd bit5,
// holdLastFrame bit2; bits 3 and 7 keep whatever the allocation
// contained, bits 0 and 6 are cleared (TERAMATI). m_animID is
// NOT initialised by the ctor (quirk); StartAnim fills it from
// the association. The destructor is implicit in the original
// (DWARF artificial, vtable D2 slot = CTaskSimpleAnim's, only
// the deleting D0 exists as a symbol), so none is declared
// here either — declaring one would emit extra D1/D2 symbols.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleAnim comes from TaskSimplePlayHandSignalAnim.h
//   (its minimal DWARF layout + inline ctor/dtor live there);
//   CTaskTimer from TaskComplexFollowNodeRoute.h; CTask/
//   CTaskSimple from TaskAttack.h via both. CPed/CEvent/
//   CAnimBlendAssociation/CAnimBlendHierarchy are
//   forward-declared only; the .cpp reaches their fields by raw
//   offset (each offset noted) and other externals via asm
//   labels with the original mangled names.
// - Scripts/RunningScript.cpp and
//   Task/TaskComplexFollowPatrolRoute.cpp still construct this
//   task through local stand-ins / an asm-labelled ctor; point
//   them at this header when integrating.

class CAnimBlendHierarchy;

class CTaskSimpleRunNamedAnim : public CTaskSimpleAnim {
public:
    // Parameter names INFERENSI (gta-reversed PC + the flag-bit
    // destinations, TERAMATI). animName/animGroupName are
    // strcpy'd unbounded into 24/16-byte buffers (quirk kept).
    // When the anim block is missing, m_pAnimHierarchy stays
    // null and ProcessPed finishes immediately.
    CTaskSimpleRunNamedAnim(const char* animName,
                            const char* animGroupName,
                            int32 flags, float blendDelta,
                            int32 time, bool dontInterrupt,
                            bool runInSequence, bool offsetAtEnd,
                            bool holdLastFrame); // 0x5D790C
    // No destructor declared: implicit, see header comment.
    // D0 0x5D8EF4, D2 slot inherited from CTaskSimpleAnim.

    CTask* Clone() const override;      // 0x5D8F84
    int32 GetTaskType() const override; // 0x5D8FE8, returns 401
    bool ProcessPed(CPed* ped) override; // 0x5D7A10
    void Serialize() override;           // 0x5D8FF0
    // MakeAbortable is inherited from CTaskSimpleAnim
    // (vtable slot 7, TERAMATI).

    // Header-inline in the original (DWARF decls, no symbols);
    // bodies INFERENSI from the member names.
    bool GetIsDontInterrupt() { return m_bDontInterrupt != 0; }
    float GetBlendDelta() { return m_fBlendDelta; }

    static CTask* CreateTask(); // 0x585C98

    // Protected in the original (DWARF); public here like the
    // other reversed task headers so host tests can drive them.
    void StartAnim(CPed* ped);         // 0x5D7D00
    void OffsetPedPosition(CPed* ped); // 0x5D7C80
    static void FinishRunAnimMovePedCB(
        CAnimBlendAssociation* association, void* data); // 0x5D7DB0

public: // protected in the original (DWARF)
    char m_animName[24];       // 0x19 (reuses base tail padding)
    char m_animGroupName[16];  // 0x31
    uint8 m_pad41[3];          // 0x41
    float m_fBlendDelta;       // 0x44
    CAnimBlendHierarchy* m_pAnimHierarchy; // 0x48
    int32 m_iTime;             // 0x50
    CTaskTimer m_timer;        // 0x54
    CVector m_offsetAtEnd;     // 0x60
    int32 m_flags;             // 0x6C
    int16 m_animID;            // 0x70, uninitialised by ctor
    uint8 m_pad72[6];          // 0x72

protected:
    // DWARF decl Task/TaskAnims.h:242. No out-of-line symbol in
    // the target (only inlined instances, e.g. TaskGoTo.cpp);
    // declared only, body BELUM TERBUKTI.
    CTaskSimpleRunNamedAnim();
};
VALIDATE_SIZE(CTaskSimpleRunNamedAnim, 0x78);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_animName, 0x19);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_animGroupName, 0x31);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_fBlendDelta, 0x44);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_pAnimHierarchy, 0x48);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_iTime, 0x50);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_timer, 0x54);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_offsetAtEnd, 0x60);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_flags, 0x6C);
VALIDATE_OFFSET(CTaskSimpleRunNamedAnim, m_animID, 0x70);
#pragma GCC diagnostic pop
