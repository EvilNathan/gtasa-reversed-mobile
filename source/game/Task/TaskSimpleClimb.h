#pragma once

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel
#include "../Core/Vector.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEntity/... fwd

// CTaskSimpleClimb — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:691, size 0x48). All 23 ledger
// symbols reimplemented in TaskSimpleClimb.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// m_nHeightForAnim/m_nHeightForPos are climb stages 1..6
// (TERAMATI from the StartAnim/ProcessPed switches and the
// offset tables): 1/2 hanging, 3 at-edge, 4 stand-up,
// 5 at-edge (vault entry), 6 vault. GetTaskType returns 254
// but Serialize expects 202 and always ends in
// ClassSerializeError after saving the type (quirk, TERAMATI
// 0x64D950/0x64D958) — the rest of Serialize is dead unless a
// subclass overrides GetTaskType. ms_fAtEdgeOffsetVert and
// ms_fVaultOffsetVert live in BSS and are never written by
// CreateColModel, so they stay 0.0f (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (minimal DWARF
//   layout/vtable order there).
// - CPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.
// - CPtrList is forward-declared; ScanToGrabSectorList walks
//   its head pointer / node pair by raw offset.

class CPtrList;

class CTaskSimpleClimb : public CTaskSimple {
public:
    // Statics (addresses/initial values TERAMATI from nm/.data
    // of the locked build).
    static float ms_fMinForStretchGrab;   // 0x88CDE4, 1.4
    static float ms_fHangingOffsetHorz;   // 0x88CE0C, -0.4
    static float ms_fHangingOffsetVert;   // 0x88CE10, -1.1
    static float ms_fAtEdgeOffsetHorz;    // 0x88CE14, -0.4
    static float ms_fAtEdgeOffsetVert;    // 0xC9F4F0, BSS 0
    static float ms_fStandUpOffsetHorz;   // 0x88CE18, 0.15
    static float ms_fStandUpOffsetVert;   // 0x88CE1C, 1.0
    static float ms_fVaultOffsetHorz;     // 0x88CE20, 0.5
    static float ms_fVaultOffsetVert;     // 0xC9F4F4, BSS 0
    static CColModel ms_ClimbColModel;    // 0xC9F410
    static CColModel ms_StandupColModel;  // 0xC9F448
    static CColModel ms_VaultColModel;    // 0xC9F480
    static CColModel ms_FindEdgeColModel; // 0xC9F4B8

    bool m_bIsFinished;       // 0x10
    bool m_bChangeAnimation;  // 0x11
    bool m_bChangePosition;   // 0x12
    bool m_bForceClimb;       // 0x13
    bool m_bInvalidClimb;     // 0x14
    int8 m_nHeightForAnim;    // 0x15
    int8 m_nHeightForPos;     // 0x16
    uint8 m_nSurfaceType;     // 0x17
    int8 m_nFallAfterVault;   // 0x18, -1 until measured
    uint8 m_pad19[3];         // 0x19
    float m_fHandholdHeading; // 0x1C
    CVector m_vecHandholdPos; // 0x20 (entity-local for types
                              // 2/3/4, world otherwise)
    uint8 m_pad2C[4];         // 0x2C
    CEntity* m_pClimbEnt;     // 0x30
    int16 m_nGetToPosCounter; // 0x38
    uint8 m_pad3A[6];         // 0x3A
    CAnimBlendAssociation* m_pAnim; // 0x40

    // Calls CWidgetHelpText::ConditionSatisfied(0x400) and
    // ignores the result (TERAMATI); registers m_pClimbEnt.
    CTaskSimpleClimb(CEntity* climbEnt, const CVector& handholdPos,
                     float handholdHeading, uint8 surfaceType,
                     int8 heightForAnim, bool forceClimb);
    // 0x647BB8 (C1/C2)
    ~CTaskSimpleClimb() override; // 0x647C84 / D0 0x647CE0

    static void Shutdown(); // 0x647D44, removes the 4 col models

    CTask* Clone() const override;    // 0x64D874
    int32 GetTaskType() const override; // 0x64D950, returns 254
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x647D80
    void Serialize() override;        // 0x64D958, see quirk above
    static CTask* CreateTask();       // 0x5852A8
    bool ProcessPed(CPed* ped) override; // 0x647E84

    static void DeleteAnimClimbCB(CAnimBlendAssociation* anim,
                                  void* data); // 0x648D3C
    void GetCameraTargetPos(CPed* ped, CVector& out); // 0x648D44
    // a/b/c/d are the camera stick angles/modifiers; only the
    // anim-0x81 (writes d) and anim-0x85 (writes c) cases do
    // anything (TERAMATI; parameter names BELUM TERBUKTI).
    void GetCameraStickModifier(CPed* ped, float& a, float& b,
                                float& c, float& d); // 0x648F54

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 23 ledger symbols stay exact.
    bool GetSkipLegCollision();
    bool WasInvalidClimb();

    // Second scan at the at-edge offset: if it finds anything
    // the climb is rejected, heading = -9999.9f and nullptr is
    // returned (quirk, TERAMATI).
    static CEntity* TestForClimb(CPed* ped, CVector& pos,
                                 float& heading, uint8& surface,
                                 bool force); // 0x645C20
    // Both return true when the scan finds nothing (the way
    // is clear); TestForVault also refuses vehicle climb ents.
    bool TestForVault(CPed* ped, CVector& pos,
                      float heading);   // 0x648BB4
    bool TestForStandUp(CPed* ped, CVector& pos,
                        float heading); // 0x648C88

    // Bools are (force, standUp, vault) by call-site usage
    // (INFERENSI): standUp/vault pick the col model, force
    // gates the piece-type rejections. Returns the entity, or
    // nullptr; a sector result of (CEntity*)1 (blocked piece)
    // aborts the whole scan with nullptr and leaves the ped
    // position unrestored (quirk, TERAMATI).
    static CEntity* ScanToGrab(CPed* ped, CVector& pos,
                               float& heading, uint8& surface,
                               bool force, bool standUp, bool vault,
                               CVector* pedPosOverride);
    // 0x649244
    static CEntity* ScanToGrabSectorList(CPtrList& list, CPed* ped,
                                         CVector& pos, float& heading,
                                         uint8& surface, bool force,
                                         bool standUp, bool vault);
    // 0x64A290; may return (CEntity*)1 as a blocked sentinel.
    static bool CreateColModel(); // 0x6496E8, always true

    void StartAnim(CPed* ped);              // 0x64894C
    void StartSpeech(CPed* ped) const;      // 0x647E10
};
VALIDATE_SIZE(CTaskSimpleClimb, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleClimb, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleClimb, m_bChangeAnimation, 0x11);
VALIDATE_OFFSET(CTaskSimpleClimb, m_bChangePosition, 0x12);
VALIDATE_OFFSET(CTaskSimpleClimb, m_bForceClimb, 0x13);
VALIDATE_OFFSET(CTaskSimpleClimb, m_bInvalidClimb, 0x14);
VALIDATE_OFFSET(CTaskSimpleClimb, m_nHeightForAnim, 0x15);
VALIDATE_OFFSET(CTaskSimpleClimb, m_nHeightForPos, 0x16);
VALIDATE_OFFSET(CTaskSimpleClimb, m_nSurfaceType, 0x17);
VALIDATE_OFFSET(CTaskSimpleClimb, m_nFallAfterVault, 0x18);
VALIDATE_OFFSET(CTaskSimpleClimb, m_fHandholdHeading, 0x1C);
VALIDATE_OFFSET(CTaskSimpleClimb, m_vecHandholdPos, 0x20);
VALIDATE_OFFSET(CTaskSimpleClimb, m_pClimbEnt, 0x30);
VALIDATE_OFFSET(CTaskSimpleClimb, m_nGetToPosCounter, 0x38);
VALIDATE_OFFSET(CTaskSimpleClimb, m_pAnim, 0x40);
#pragma GCC diagnostic pop
