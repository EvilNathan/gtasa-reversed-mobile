#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CVector, fwd decls

// CTaskSimpleJetPack — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:785, size 0x90). All 20 ledger
// symbols reimplemented in TaskSimpleJetPack.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// GetTaskType returns 1303 (0x517). Jetpack model id 370
// (0x172). m_nThrustFwd is -1/0/1, m_nThrustStop 0/1 (hover),
// m_fThrustStrafe roughly [-1,1] from input but the dead-ped
// path in ProcessPed clamps it to [-3,3].
//
// Quirks kept (TERAMATI): the ctor never writes m_fxKeyTime
// (0x88), so it is indeterminate until DoJetPackEffect creates
// an Fx system; MakeAbortable ignores its priority argument,
// returns true with no cleanup for a player + event type 58,
// and only clears m_bSwitchedWeapons when the ped is a player
// (ProcessPed's finished path never clears it); ProcessAnims
// discards the BlendAnimation result (m_pAnim is never set
// anywhere) and m_bAddedIdleAnim/m_bAnimsReferenced/
// m_bAttackButtonPressed/m_vecTargetPos AI fields are only
// (de)serialised, never driven — ProcessControlAI is a bare
// ret and ProcessPed never calls it; Serialize of a target
// whose type is not 2/3/4 writes the type but no pool ref,
// while CreateTask then reads no ref either; RenderJetPack's
// heading term is sign-only (+-0.2, never the diff itself)
// and m_fOldHeading is updated even on the no-clump path.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CVector come from TaskAttack.h.
//   CPed/CPlayerPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared there; RpClump/FxSystem_c below. The .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. JETPACK_POS_OFFSET/JETPACK_ROT_AXIS are
//   original globals, declared extern in the .cpp.
// - DWARF marks ProcessControlInput/ProcessControlAI/
//   ProcessAnims/ProcessThrust/DoJetPackEffect/
//   StopJetPackEffect private; kept public here (no ABI
//   effect) so host tests can drive them.

class RpClump;
class FxSystem_c;

class CTaskSimpleJetPack : public CTaskSimple {
public:
    // Statics (addresses/initial values TERAMATI from nm/.data
    // of the locked build).
    static float THRUST_NOMINAL;        // 0x88CE24, 0.8
    static float THRUST_FULL;           // 0x88CE28, 0.6
    static float THRUST_STRAFE;         // 0x88CE2C, 0.3
    static float THRUST_STOP;           // 0x88CE30, 0.5
    static float THRUST_MAX_ANGLE;      // 0x88CE34, 1.308997
    static float THRUST_MOVE_DAMPING;   // 0x88CE38, 0.02
    static float JETPACK_TURN_RATE;     // 0x88CE3C, -0.05
    static float JETPACK_ANGLE_RATE;    // 0x88CE40, 0.9
    static float LEG_SWING_MAX_ANGLE;   // 0x88CE44, 0.7853982
    static float LEG_SWING_DELTA_V_MULT; // 0x88CE48, -0.2
    static float LEG_SWING_GRAVITY_MULT; // 0x88CE4C, 0.01
    static float LEG_SWING_DAMP_FRAC;   // 0x88CE50, 0.98

    bool m_bIsFinished;          // 0x10
    bool m_bAddedIdleAnim;       // 0x11
    bool m_bAnimsReferenced;     // 0x12
    bool m_bAttackButtonPressed; // 0x13
    bool m_bSwitchedWeapons;     // 0x14
    int8 m_nThrustStop;          // 0x15
    int8 m_nThrustFwd;           // 0x16
    uint8 m_pad17;               // 0x17
    float m_fThrustStrafe;       // 0x18
    float m_fThrustAngle;        // 0x1C
    float m_fLegSwingFwd;        // 0x20
    float m_fLegSwingSide;       // 0x24
    float m_fLegTwist;           // 0x28
    float m_fLegSwingFwdSpeed;   // 0x2C
    float m_fLegSwingSideSpeed;  // 0x30
    float m_fLegTwistSpeed;      // 0x34
    CVector m_vecOldSpeed;       // 0x38
    float m_fOldHeading;         // 0x44
    RpClump* m_pJetPackClump;    // 0x48
    CAnimBlendAssociation* m_pAnim; // 0x50, never set (quirk)
    CVector m_vecTargetPos;      // 0x58
    float m_fCruiseHeight;       // 0x64
    int32 m_nHoverTime;          // 0x68
    uint32 m_nStartHover;        // 0x6C
    CEntity* m_pTargetEnt;       // 0x70
    FxSystem_c* m_pFxSysL;       // 0x78
    FxSystem_c* m_pFxSysR;       // 0x80
    float m_fxKeyTime;           // 0x88, ctor leaves it (quirk)
    uint8 m_pad8C[4];            // 0x8C

    // targetPos may be null (then m_vecTargetPos stays zero);
    // targetEnt is registered as a reference when non-null.
    CTaskSimpleJetPack(const CVector* targetPos, float cruiseHeight,
                       int32 hoverTime, CEntity* targetEnt);
    // 0x64A9E8 (C1/C2)
    ~CTaskSimpleJetPack() override; // 0x64AAA0 / D0 0x64AB84

    CTask* Clone() const override;      // 0x64DB7C
    int32 GetTaskType() const override; // 0x64DC30, returns 1303
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x64ABA8
    void Serialize() override;        // 0x64DC38
    static CTask* CreateTask();       // 0x58B2E0
    bool ProcessPed(CPed* ped) override; // 0x64ACA4

    void ApplyRollAndPitch(CPed* ped); // 0x64BD1C
    void RenderJetPack(CPed* ped);     // 0x64BE10
    void DropJetPack(CPed* ped);       // 0x64BC74

    void ProcessControlInput(CPlayerPed* ped); // 0x64AF7C
    void ProcessControlAI(CPed* ped);          // 0x64B6EC, bare ret
    bool ProcessAnims(CPed* ped);              // 0x64AE98
    void ProcessThrust(CPed* ped);             // 0x64B6F0
    void DoJetPackEffect(CPed* ped);           // 0x64C190
    void StopJetPackEffect();                  // 0x64AB48

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 20 ledger symbols stay exact.
    static void DeleteAnimJetPackCB(CAnimBlendAssociation* anim,
                                    void* data);
    int8 GetThrust();
};
VALIDATE_SIZE(CTaskSimpleJetPack, 0x90);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleJetPack, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_bSwitchedWeapons, 0x14);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_nThrustStop, 0x15);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_nThrustFwd, 0x16);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fThrustStrafe, 0x18);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fThrustAngle, 0x1C);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fLegSwingFwd, 0x20);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fLegSwingSide, 0x24);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fLegTwist, 0x28);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fLegSwingFwdSpeed, 0x2C);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fLegSwingSideSpeed, 0x30);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fLegTwistSpeed, 0x34);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_vecOldSpeed, 0x38);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fOldHeading, 0x44);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_pJetPackClump, 0x48);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_pAnim, 0x50);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_vecTargetPos, 0x58);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fCruiseHeight, 0x64);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_nHoverTime, 0x68);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_nStartHover, 0x6C);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_pTargetEnt, 0x70);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_pFxSysL, 0x78);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_pFxSysR, 0x80);
VALIDATE_OFFSET(CTaskSimpleJetPack, m_fxKeyTime, 0x88);
#pragma GCC diagnostic pop
