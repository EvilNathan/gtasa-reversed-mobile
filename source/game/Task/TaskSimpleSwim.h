#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CVector, fwd decls

// CTaskSimpleSwim — original in Task/TaskPlayer.cpp (DWARF decl
// Task/TaskPlayer.h:115, size 0x80). All 19 ledger symbols
// reimplemented in TaskSimpleSwim.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Swim states (m_nSwimState, TERAMATI from the switches):
// 0 idle, 1 breaststroke, 2 crawl, 3 dive, 4 underwater,
// 5 climb-out. Anim ids: 14 idle, 311/312/313/314/315/316 the
// swim anims, 128 climb, 191 none; swim anim group 71.
//
// Quirks kept (TERAMATI): the ctor never writes m_vecEdge /
// m_fEdgeHeading / m_nEdgeSurfaceType (0x50..0x63), so they are
// indeterminate until TestForClimb fills them; Clone drops
// every field except target pos/ped (fresh ctor); Serialize
// only stores type + target ped ref + target pos; the
// underwater dive-angle clamp in ProcessControlInput never
// applies its lower bound; ProcessEffects dereferences the
// ped matrix unchecked on the state 1..3 particle path and
// ProcessControlInput does the same on the allowed-direction
// path; MakeAbortable's event checks read raw event bytes
// (+0x48, +0x0D) after the type check.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CVector come from TaskAttack.h.
//   CPed/CPlayerPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared there; RwMatrixTag/FxSystem_c below. The
//   .cpp reaches their fields by raw offset (each offset
//   noted). Externals are reached via asm labels with the
//   original mangled names.
// - DWARF marks ProcessControlInput/ProcessControlAI/
//   ProcessSwimAnims/ProcessSwimmingResistance/ProcessEffects/
//   CreateFxSystem/DestroyFxSystem private; kept public here
//   (no ABI effect) so host tests can drive them.

class RwMatrixTag;
class FxSystem_c;

class CTaskSimpleSwim : public CTaskSimple {
public:
    // Statics (addresses/initial values TERAMATI from nm/.data
    // of the locked build).
    static float SWIM_BREAST_FORCE;      // 0x88CE94, 0.1
    static float SWIM_CRAWL_FORCE;       // 0x88CE98, 0.3
    static float SWIM_STOP_TIME;         // 0x88CE9C, 15
    static float SWIM_DIVE_UNDER_ANGLE;  // 0x88CEA0, -35
    static float SWIM_CRAWL_THRESHOLD;   // 0x88CEA4, 5
    static float SWIM_CRAWL_TAPADD;      // 0x88CEA8, 4
    static float SWIM_CRAWL_HOLDSUB;     // 0x88CEAC, 0.7
    static float SWIM_CRAWL_RELEASESUB;  // 0x88CEB0, 0.2
    static float SWIM_UWATER_THRESHOLD;  // 0x88CEB4, 1
    static float SWIM_UWATER_TAPADD;     // 0x88CEB8, 4
    static float SWIM_UWATER_HOLDSUB;    // 0x88CEBC, 0.5
    static float SWIM_UWATER_RELEASESUB; // 0x88CEC0, 0.5

    bool m_bAddedIdleAnim;       // 0x10
    bool m_bAnimsReferenced;     // 0x11
    int16 m_nSwimState;          // 0x12
    AnimationId m_nSwimAnim;     // 0x14
    float m_fControlSpeed;       // 0x18, ctor sets -1
    CVector m_vecTargetPos;      // 0x1C
    CPed* m_pTargetPed;          // 0x28
    float m_fDiveAngle;          // 0x30
    float m_fRollAngle;          // 0x34
    float m_fPitchTorso;         // 0x38
    float m_fRollTorso;          // 0x3C
    float m_fDiveSurfaceSpeed;   // 0x40
    int32 m_nLastParticleTime;   // 0x44
    CEntity* m_pClimbEnt;        // 0x48
    // CVector layout without CVector's default member
    // initialisers: the original ctor leaves this member
    // untouched (r8 A/B diff), so it must not be zeroed.
    struct RawVec {
        float x, y, z;
        operator CVector() const { return CVector(x, y, z); }
        RawVec& operator=(const CVector& v) {
            x = v.x; y = v.y; z = v.z; return *this;
        }
    };
    RawVec m_vecEdge;            // 0x50, ctor leaves it (quirk)
    float m_fEdgeHeading;        // 0x5C, ctor leaves it (quirk)
    uint8 m_nEdgeSurfaceType;    // 0x60, ctor leaves it (quirk)
    uint8 m_pad61[3];            // 0x61
    float fDistanceOffset;       // 0x64
    float m_fStopTimer;          // 0x68
    uint32 m_nSwimTimer;         // 0x6C
    FxSystem_c* m_pFxSys;        // 0x70
    uint8 m_playedDiveSplash;    // 0x78 (bool8 in DWARF)
    uint8 m_pad79[7];            // 0x79

    // targetPos may be null (then m_vecTargetPos stays zero);
    // targetPed is registered as a reference when non-null.
    CTaskSimpleSwim(const CVector* targetPos, CPed* targetPed);
    // 0x655F5C (C1/C2)
    ~CTaskSimpleSwim() override; // 0x655FF0 / D0 0x65606C

    CTask* Clone() const override;      // 0x658A20
    int32 GetTaskType() const override; // 0x658ABC, returns 1304
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6560F0
    void Serialize() override;        // 0x658AC4
    static CTask* CreateTask();       // 0x58B4A4
    bool ProcessPed(CPed* ped) override; // 0x656210

    void ApplyRollAndPitch(CPed* ped); // 0x6587BC

    void ProcessControlInput(CPlayerPed* ped); // 0x6569C4
    void ProcessControlAI(CPed* ped);          // 0x656620
    void ProcessSwimAnims(CPed* ped);          // 0x657404
    void ProcessSwimmingResistance(CPed* ped); // 0x657B88
    void ProcessEffects(CPed* ped);            // 0x65816C
    // ped argument is unused in the original (TERAMATI).
    void CreateFxSystem(CPed* ped, RwMatrixTag* matrix); // 0x6588AC
    void DestroyFxSystem();                              // 0x6561E4

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 19 ledger symbols stay exact.
    float GetStopTimer() const;
    void SetStopTimer(float timer);
    float AddToStopTimer(float timer);
    void SetTargetPos(CVector& pos);
    void SetSwimSpeed(float speed);
    void SetPlayerSwimToTarget(CVector& pos, uint32 timer);
};
VALIDATE_SIZE(CTaskSimpleSwim, 0x80);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSwim, m_bAddedIdleAnim, 0x10);
VALIDATE_OFFSET(CTaskSimpleSwim, m_bAnimsReferenced, 0x11);
VALIDATE_OFFSET(CTaskSimpleSwim, m_nSwimState, 0x12);
VALIDATE_OFFSET(CTaskSimpleSwim, m_nSwimAnim, 0x14);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fControlSpeed, 0x18);
VALIDATE_OFFSET(CTaskSimpleSwim, m_vecTargetPos, 0x1C);
VALIDATE_OFFSET(CTaskSimpleSwim, m_pTargetPed, 0x28);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fDiveAngle, 0x30);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fRollAngle, 0x34);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fPitchTorso, 0x38);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fRollTorso, 0x3C);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fDiveSurfaceSpeed, 0x40);
VALIDATE_OFFSET(CTaskSimpleSwim, m_nLastParticleTime, 0x44);
VALIDATE_OFFSET(CTaskSimpleSwim, m_pClimbEnt, 0x48);
VALIDATE_OFFSET(CTaskSimpleSwim, m_vecEdge, 0x50);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fEdgeHeading, 0x5C);
VALIDATE_OFFSET(CTaskSimpleSwim, m_nEdgeSurfaceType, 0x60);
VALIDATE_OFFSET(CTaskSimpleSwim, fDistanceOffset, 0x64);
VALIDATE_OFFSET(CTaskSimpleSwim, m_fStopTimer, 0x68);
VALIDATE_OFFSET(CTaskSimpleSwim, m_nSwimTimer, 0x6C);
VALIDATE_OFFSET(CTaskSimpleSwim, m_pFxSys, 0x70);
VALIDATE_OFFSET(CTaskSimpleSwim, m_playedDiveSplash, 0x78);
#pragma GCC diagnostic pop
