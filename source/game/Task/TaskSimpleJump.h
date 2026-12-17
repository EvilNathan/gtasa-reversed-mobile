#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskAttack.h"     // CTask, CTaskSimple, CPed/... fwd

// CTaskSimpleJump — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:512, size 0x40). All 14 ledger
// symbols reimplemented in TaskSimpleJump.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 210 (0xD2). Anim ids seen in the code
// (TERAMATI): 0 walk / 1 run-ish / 2 sprint-ish blend sources
// for the launch speed and phase, 0x74/0x75 the two jump
// launch anims, 0x76 the airborne anim blended in Launch,
// 0x80 the facing-wall variant (names INFERENSI).
//
// Quirks kept (TERAMATI): the ctor never writes m_vecEdge,
// m_fEdgeHeading or m_nEdgeSurfaceType (indeterminate until
// TestForClimb writes them); HasPedHitHead shrinks every
// collision-sphere radius to 0.3f and "restores" 0.35f
// regardless of the original values, and never clears a
// previously-set m_bHasHitHead; Clone copies only
// m_bForceEdgeSearch (via the ctor) and
// m_bUsePlayerLaunchForce.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEntity/
//   CEvent/CAnimBlendAssociation are forward-declared only;
//   the .cpp reaches their fields by raw offset (each offset
//   noted). Externals are reached via asm labels with the
//   original mangled names.
// - DWARF marks m_vecEdge..m_pClimbEnt public and gives no
//   accessibility for the rest; all members are public here
//   for the host tests.

class CTaskSimpleJump : public CTaskSimple {
public:
    // Statics (addresses/values TERAMATI from nm + .rodata of
    // the locked build). Launch/StartLaunchAnim read literal
    // copies of some of these values, not the statics
    // themselves (TERAMATI).
    static const float ms_fMinJumpSpeed;       // 0x760BF8, 0.1f
    static const float ms_fRunJumpSpeed;       // 0x760BFC, 0.17f
    static const float ms_fSprintJumpSpeed;    // 0x760C00, 0.22f
    static const float ms_fPedJumpForce;       // 0x760C04, 4.5f
    static const float ms_fPlayerPedJumpForce; // 0x760C08, 8.5f

    // Union so the ctor does not default-initialise the
    // vector, matching the original (see quirk above).
    union {
        CVector m_vecEdge; // 0x10
    };
    float m_fEdgeHeading;      // 0x1C
    uint8 m_nEdgeSurfaceType;  // 0x20
    uint8 m_pad21[7];          // 0x21
    CEntity* m_pClimbEnt;      // 0x28
    bool m_bIsFinished;        // 0x30
    bool m_bHasHitHead;        // 0x31
    bool m_bFacingWall;        // 0x32
    bool m_bHasPedJumped;      // 0x33
    bool m_bForceEdgeSearch;   // 0x34
    bool m_bUsePlayerLaunchForce; // 0x35
    uint8 m_pad36[2];          // 0x36
    CAnimBlendAssociation* m_pAnim; // 0x38

    // forceEdgeSearch is the only member the ctor takes;
    // m_bUsePlayerLaunchForce starts false (TERAMATI).
    CTaskSimpleJump(bool forceEdgeSearch); // 0x646B90 (C1/C2)
    ~CTaskSimpleJump() override; // 0x646BD8 / D0 0x646C30

    CTask* Clone() const override;      // 0x64D610
    int32 GetTaskType() const override; // 0x64D678, returns 210
    // Resets the anim (flag bit 2 set, blend delta -4.0f) and
    // returns priority == 2; ped/event unused (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x646C90
    void Serialize() override;        // 0x64D680
    bool ProcessPed(CPed* ped) override; // 0x646CBC

    // Sets m_bFacingWall from a sphere test above the head,
    // then lifts the ped 0.75 along its matrix, shrinks the
    // collision spheres and asks ped vtable slot 14 (name
    // BELUM TERBUKTI); returns m_bHasHitHead (TERAMATI).
    bool HasPedHitHead(CPed* ped);    // 0x646E74
    void Launch(CPed* ped);           // 0x647078
    // False when a jump anim is already playing or the jump
    // is refused (steep slope / direction check); the refusal
    // sets bit 3 of the ped int32 at +0x698 (TERAMATI).
    bool StartLaunchAnim(CPed* ped);  // 0x64746C
    // data is the task: clears m_pAnim, sets m_bIsFinished.
    static void FinishAnimLaunchCB(CAnimBlendAssociation* anim,
                                   void* data); // 0x647658

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 14 ledger symbols stay exact.
    void SetUsePlayerLaunchForce(bool use);
    bool HasPedJumped() const;
    bool HasPedHitHead() const;
    CEntity* HasPedFoundEdge() const;
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleJump, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleJump, m_vecEdge, 0x10);
VALIDATE_OFFSET(CTaskSimpleJump, m_fEdgeHeading, 0x1C);
VALIDATE_OFFSET(CTaskSimpleJump, m_nEdgeSurfaceType, 0x20);
VALIDATE_OFFSET(CTaskSimpleJump, m_pClimbEnt, 0x28);
VALIDATE_OFFSET(CTaskSimpleJump, m_bIsFinished, 0x30);
VALIDATE_OFFSET(CTaskSimpleJump, m_bHasHitHead, 0x31);
VALIDATE_OFFSET(CTaskSimpleJump, m_bFacingWall, 0x32);
VALIDATE_OFFSET(CTaskSimpleJump, m_bHasPedJumped, 0x33);
VALIDATE_OFFSET(CTaskSimpleJump, m_bForceEdgeSearch, 0x34);
VALIDATE_OFFSET(CTaskSimpleJump, m_bUsePlayerLaunchForce, 0x35);
VALIDATE_OFFSET(CTaskSimpleJump, m_pAnim, 0x38);
#pragma GCC diagnostic pop
