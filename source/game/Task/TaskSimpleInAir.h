#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskAttack.h"     // CTask, CTaskSimple, CPed/... fwd

// CTaskSimpleInAir — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:296, size 0x50). All 13 ledger
// symbols reimplemented in TaskSimpleInAir.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 241 (0xF1). Anim ids seen in the code
// (TERAMATI): 0x76 jump/air, 0x78 fall, 0x79 fall-to-death-ish,
// 0x80 the anim whose playing state triggers the extra move
// force (names INFERENSI).
//
// Quirks kept (TERAMATI): the ctor never writes m_vecEdge,
// m_fEdgeHeading, m_nEdgeSurfaceType, the flag byte's top five
// bits, or bytes 0x35..0x37/0x46/0x47 (indeterminate until
// TestForClimb / later writes); the jumping branch blends anim
// 0x76 and discards the returned association (m_pAnim keeps
// its previous value); the falling-to-death branch and the
// 0x78 blend dereference / register the blend result without a
// null check; Clone copies only the three flag bits (via the
// ctor) and resets everything else, scream timer included.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEntity/
//   CEvent/CAnimBlendAssociation are forward-declared only;
//   the .cpp reaches their fields by raw offset (each offset
//   noted). Externals are reached via asm labels with the
//   original mangled names.
// - CTaskTimer is defined locally (DWARF size 0x0C), like in
//   TaskComplexFollowNodeRoute.h / TaskSimpleCarDrive.h;
//   Events/EventHandler.h carries a 0x10 variant — one
//   canonical definition at dedupe.
// - PedIntelligence.h forward-declares this class;
//   TaskComplexFallToDeath.cpp builds it inline by raw offset
//   (layout matches this header) and references its vtable
//   weakly — replace with this header at dedupe.
// - DWARF marks m_vecEdge..m_nEdgeSurfaceType and the statics
//   public and gives no accessibility for the rest; all
//   members are public here for the host tests.

// CTaskTimer (DWARF size 0x0C). Methods were inlined at every
// call site in this class (TERAMATI); the .cpp replicates the
// inlined arithmetic, including the unsigned out-of-time
// comparison in ProcessPed.
class CTaskTimer {
public:
    int32 m_iStartTime; // 0x00
    int32 m_iDuration;  // 0x04
    uint8 m_bIsActive;  // 0x08
    uint8 m_bIsStopped; // 0x09
    uint8 m_pad[2];     // 0x0A
};
VALIDATE_SIZE(CTaskTimer, 0xC);
VALIDATE_OFFSET(CTaskTimer, m_iStartTime, 0x0);
VALIDATE_OFFSET(CTaskTimer, m_iDuration, 0x4);
VALIDATE_OFFSET(CTaskTimer, m_bIsActive, 0x8);
VALIDATE_OFFSET(CTaskTimer, m_bIsStopped, 0x9);

class CTaskSimpleInAir : public CTaskSimple {
public:
    // Statics (addresses/values TERAMATI from nm + .data of
    // the locked build; writable, not const).
    static int32 ms_iNumStuckFallingFramesBeforeQuitting; // 0x88CDE8, 10
    static float ms_fMaxStuckVelocity;                    // 0x88CDEC, -0.05f

    // Union so the ctor does not default-initialise the
    // vector, matching the original (see quirk above).
    union {
        CVector m_vecEdge; // 0x10
    };
    float m_fEdgeHeading;     // 0x1C
    uint8 m_nEdgeSurfaceType; // 0x20
    uint8 m_pad21[7];         // 0x21
    CAnimBlendAssociation* m_pAnim; // 0x28
    float m_fFallVel;               // 0x30
    union {                         // 0x34 flag byte
        struct {
            uint8 m_bIsJumping : 1;
            uint8 m_bIsFallingToDeath : 1;
            uint8 m_bTumbleWhilstFalling : 1;
        };
        uint8 m_flags34;
    };
    uint8 m_pad35[3];          // 0x35
    int32 m_iNumStuckFrames;   // 0x38
    CTaskTimer m_FallScreamTimer; // 0x3C
    CEntity* m_pClimbEnt;      // 0x48

    CTaskSimpleInAir(bool bJump, bool bFallingToDeath,
                     bool bTumbleWhilstFalling); // 0x645328 (C1/C2)
    ~CTaskSimpleInAir() override; // 0x6453B4 / D0 0x64540C

    CTask* Clone() const override;      // 0x64D150
    int32 GetTaskType() const override; // 0x64D1D0, returns 241
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x64546C
    void Serialize() override;        // 0x64D1D8
    bool ProcessPed(CPed* ped) override; // 0x645550

    // data is the task: clears m_pAnim if it still points at
    // anim (null anim/data tolerated, TERAMATI).
    static void DeleteInAirAnimCB(CAnimBlendAssociation* anim,
                                  void* data); // 0x645C00
    // Empty body in the locked build (single ret, TERAMATI);
    // non-static in DWARF, ped unused.
    void ApplyRollAndPitch(CPed* ped); // 0x645D98
    // Loads the three flag bytes (fence-guarded) and builds
    // the task from them (TERAMATI).
    static CTask* CreateTask(); // 0x585114

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 13 ledger symbols stay exact.
    CEntity* HasPedFoundEdge() const;
    float GetFallVelocity();
};
VALIDATE_SIZE(CTaskSimpleInAir, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleInAir, m_vecEdge, 0x10);
VALIDATE_OFFSET(CTaskSimpleInAir, m_fEdgeHeading, 0x1C);
VALIDATE_OFFSET(CTaskSimpleInAir, m_nEdgeSurfaceType, 0x20);
VALIDATE_OFFSET(CTaskSimpleInAir, m_pAnim, 0x28);
VALIDATE_OFFSET(CTaskSimpleInAir, m_fFallVel, 0x30);
VALIDATE_OFFSET(CTaskSimpleInAir, m_flags34, 0x34);
VALIDATE_OFFSET(CTaskSimpleInAir, m_iNumStuckFrames, 0x38);
VALIDATE_OFFSET(CTaskSimpleInAir, m_FallScreamTimer, 0x3C);
VALIDATE_OFFSET(CTaskSimpleInAir, m_pClimbEnt, 0x48);
#pragma GCC diagnostic pop
