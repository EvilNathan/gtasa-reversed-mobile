// CTaskSimpleInAir — see TaskSimpleInAir.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x645328..0x645C20, 0x645D98, 0x64D150..0x64D2F8 and
// 0x585114 (CreateTask) of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed/CEntity: +0x18 matrix* (column at +0x10 dotted with
//     the velocity, translation at +0x30; read with no null
//     check), +0x20 clump, +0x68 velocity xyz, +0xB0 float
//     scaling the move forces (mass INFERENSI), +0x150 ptr
//     gating the ground finish, +0x54C int32 state (0x27 and
//     0x36/0x37 special-cased), +0x584 flags (uint64; bit 0
//     set when stuck / read as "on ground" INFERENSI, bit 9
//     set while no anim and cleared on abort/finish, byte
//     +0x58A bit 3 aborts at priority 1).
//   CAnimBlendAssociation: +0x28 hierarchy ptr (total time
//     float at +0x18 inside it), +0x30 blend amount, +0x34
//     blend delta, +0x38 current time, +0x44 anim id (uint16),
//     +0x46 flags (uint16; bit 2 set on abort/finish).
//   CEvent: vtable slot 2 compared against 32 and 93, slot 3
//     against 71 in MakeAbortable (names BELUM TERBUKTI).
//   CTask parent chain: m_pParent at +0x08, GetTaskType is
//     vtable slot 5 (211 / 240 special-cased in ProcessPed;
//     the 240 parent's byte at +0x1A gates / records the
//     climb test, name BELUM TERBUKTI).

#include "TaskSimpleInAir.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSay(void* ped, uint16 id, uint32 a, float volume,
            uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtApplyMoveForce(void* physical, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
bool ExtProcessVerticalLine(const CVector& pos, float z,
                            void* colPoint, void** entity,
                            bool a, bool b, bool c, bool d,
                            bool e, bool f, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
void* ExtTestForClimb(void* ped, CVector& pos, float& heading,
                      uint8& surface, bool a)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 currArea asm("_ZN5CGame8currAreaE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

int32 VCallInt(const void* obj, std::size_t slot) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj);
}

// Blend amount / delta gate shared by the anim branches
// (TERAMATI): the anim counts as playing when fully blended
// in or still blending in.
bool AnimPlaying(const void* anim) {
    return At<float>(anim, 0x30) >= 1.0f ||
           At<float>(anim, 0x34) > 0.0f;
}

void SaveByte(uint8 value) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&value, 1);
}
uint8 LoadByte() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    uint8 value;
    ExtLoadData(&value, 1);
    return value;
}

} // namespace

// --- statics ----------------------------------------------------
int32 CTaskSimpleInAir::ms_iNumStuckFallingFramesBeforeQuitting = 10;
float CTaskSimpleInAir::ms_fMaxStuckVelocity = -0.05f;

// --- ctor / dtor / clone ---------------------------------------
// 0x645328. Edge members and the flag byte's top bits are left
// indeterminate (quirk, TERAMATI); the scream timer starts now
// with a 500 ms duration.
CTaskSimpleInAir::CTaskSimpleInAir(bool bJump, bool bFallingToDeath,
                                   bool bTumbleWhilstFalling) {
    m_pAnim = nullptr;
    m_fFallVel = 0.0f;
    m_pClimbEnt = nullptr;
    m_iNumStuckFrames = 0;
    m_flags34 = static_cast<uint8>(
        (m_flags34 & 0xF8) | (bJump ? 1 : 0) |
        (bFallingToDeath ? 2 : 0) | (bTumbleWhilstFalling ? 4 : 0));
    m_FallScreamTimer.m_bIsStopped = 0;
    m_FallScreamTimer.m_iStartTime = static_cast<int32>(timerMs);
    m_FallScreamTimer.m_iDuration = 500;
    m_FallScreamTimer.m_bIsActive = 1;
}

// 0x6453B4. The anim delete callback is reset to the default
// and the climb entity reference is dropped (TERAMATI).
CTaskSimpleInAir::~CTaskSimpleInAir() {
    if (m_pAnim)
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    if (m_pClimbEnt)
        ExtCleanUpOldReference(
            m_pClimbEnt,
            reinterpret_cast<void**>(&m_pClimbEnt));
}

// 0x64D150. Only the three flag bits carry over (the original
// inlines the ctor, TERAMATI).
CTask* CTaskSimpleInAir::Clone() const {
    return new CTaskSimpleInAir(m_bIsJumping, m_bIsFallingToDeath,
                                m_bTumbleWhilstFalling);
}

int32 CTaskSimpleInAir::GetTaskType() const { return 241; }

// 0x64D1D8. Saves the type (via the vtable, TERAMATI) and the
// three flag bits as single bytes.
void CTaskSimpleInAir::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 241) {
        ExtClassSerializeError(241, GetTaskType());
        return;
    }
    SaveByte(m_bIsJumping);
    SaveByte(m_bIsFallingToDeath);
    SaveByte(m_bTumbleWhilstFalling);
}

// 0x585114.
CTask* CTaskSimpleInAir::CreateTask() {
    const bool bJump = LoadByte() != 0;
    const bool bFallingToDeath = LoadByte() != 0;
    const bool bTumbleWhilstFalling = LoadByte() != 0;
    return new CTaskSimpleInAir(bJump, bFallingToDeath,
                                bTumbleWhilstFalling);
}

// 0x645C00.
void CTaskSimpleInAir::DeleteInAirAnimCB(
    CAnimBlendAssociation* anim, void* data) {
    if (!anim || !data)
        return;
    CTaskSimpleInAir* task = static_cast<CTaskSimpleInAir*>(data);
    if (task->m_pAnim == anim)
        task->m_pAnim = nullptr;
}

// 0x645D98. Empty in the locked build (TERAMATI).
void CTaskSimpleInAir::ApplyRollAndPitch(CPed* ped) { (void)ped; }

// 0x64546C.
bool CTaskSimpleInAir::MakeAbortable(CPed* ped, int32 priority,
                                     const CEvent* event) {
    if (priority != 2) {
        if (priority != 1)
            return false;
        if (!(At<uint8>(ped, 0x58A) & 0x8)) {
            if (!event)
                return false;
            if (!(VCallInt(event, 2) == 32 &&
                  VCallInt(event, 3) == 71) &&
                VCallInt(event, 2) != 93)
                return false;
        }
    }
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -8.0f;
        At<uint16>(m_pAnim, 0x46) |= 0x4;
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    At<uint64>(ped, 0x584) &= ~uint64(0x200);
    return true;
}

// 0x645550. Label names follow the original control flow so
// the quirks (discarded blend result, unchecked blend results,
// dead m_pAnim re-check) stay exact.
bool CTaskSimpleInAir::ProcessPed(CPed* ped) {
    const CVector pos = At<CVector>(At<void*>(ped, 0x18), 0x30);

    // Fall scream: once the timer runs out and the ped is
    // falling fast, say the scream line and stop the timer.
    if (m_FallScreamTimer.m_bIsActive) {
        int32 start = m_FallScreamTimer.m_iStartTime;
        if (m_FallScreamTimer.m_bIsStopped) {
            m_FallScreamTimer.m_bIsStopped = 0;
            start = static_cast<int32>(timerMs);
            m_FallScreamTimer.m_iStartTime = start;
        }
        if (static_cast<uint32>(start + m_FallScreamTimer.m_iDuration) <=
                timerMs &&
            At<int32>(ped, 0x54C) != 0x27 &&
            !(At<float>(ped, 0x70) * 50.0f > -20.0f)) {
            ExtSay(ped, ExtIsPlayer(ped) ? 0x166 : 0x15A, 0, 1.0f,
                   0, 0, 0);
            m_FallScreamTimer.m_bIsActive = 0;
        }
    }

    float velX, velY, velZ;
    if (m_pAnim)
        goto animCheck;

    // No anim yet: pick / blend one by state.
    At<uint64>(ped, 0x584) |= 0x200;
    if (m_bIsJumping) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtGetAssociation(At<void*>(ped, 0x20), 0x76));
        if (!m_pAnim) {
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtGetAssociation(At<void*>(ped, 0x20), 0x80));
            if (!m_pAnim)
                goto blendJumpDiscarded;
        }
        if (AnimPlaying(m_pAnim))
            goto checkAnim;
    blendJumpDiscarded:
        // Result discarded (quirk, TERAMATI).
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x76, 4.0f);
        if (m_pAnim)
            goto setDeleteCb;
        goto afterAnim;
    }
    if (m_bIsFallingToDeath) {
        if (At<float>(ped, 0x70) > 0.0f)
            goto checkAnim;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x79, 4.0f));
        // No null check on the blend result (quirk, TERAMATI).
        ExtSetDeleteCallback(m_pAnim, DeleteInAirAnimCB, this);
        At<float>(m_pAnim, 0x34) = 0.5f;
        At<float>(m_pAnim, 0x30) = 1.0f;
        if (m_pAnim)
            goto setDeleteCb;
        goto afterAnim;
    }
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtGetAssociation(At<void*>(ped, 0x20), 0x80));
    if (m_pAnim && AnimPlaying(m_pAnim))
        goto checkAnim;
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x79, 4.0f));
    if (m_pAnim)
        goto setDeleteCb;
    goto afterAnim;

checkAnim:
    if (!m_pAnim)
        goto afterAnim;
setDeleteCb:
    ExtSetDeleteCallback(m_pAnim, DeleteInAirAnimCB, this);
    if (!m_pAnim)
        goto afterAnim;

animCheck:
    if (At<uint16>(m_pAnim, 0x44) == 0x80 &&
        !(At<uint8>(ped, 0x584) & 0x1) &&
        !(At<float>(m_pAnim, 0x38) >=
          At<float>(At<void*>(m_pAnim, 0x28), 0x18)) &&
        AnimPlaying(m_pAnim)) {
        ExtApplyMoveForce(
            ped, CVector(0.0f, 0.0f,
                         At<float>(ped, 0xB0) * 0.0028f * timeStep));
        if (m_bIsJumping)
            goto climb;
        return false;
    }

afterAnim: {
    velX = At<float>(ped, 0x68);
    velY = At<float>(ped, 0x6C);
    velZ = At<float>(ped, 0x70);
    if (velZ > 0.0f && (velX != 0.0f || velY != 0.0f ||
                        velZ != 0.0f))
        goto moving;

    // Falling (or still): ground / stuck handling.
    if (!m_bIsFallingToDeath &&
        (At<int32>(ped, 0x54C) & ~1) == 0x36)
        goto moving;
    if (!(velZ >= m_fFallVel))
        m_fFallVel = velZ;
    {
        bool groundHit;
        alignas(8) char colPoint[0x30] = {};
        void* groundEntity = nullptr;
        if (!(At<uint8>(ped, 0x584) & 0x1)) {
            groundHit = ExtProcessVerticalLine(
                pos, pos.z - 4.0f, colPoint, &groundEntity, true,
                true, false, true, false, false, nullptr);
        } else {
            groundHit = true;
        }
        if (m_bIsFallingToDeath) {
            if (velZ <= 0.0f && velZ > ms_fMaxStuckVelocity) {
                const int32 stuck = m_iNumStuckFrames;
                m_iNumStuckFrames = stuck + 1;
                if (stuck >=
                    ms_iNumStuckFallingFramesBeforeQuitting) {
                    At<uint64>(ped, 0x584) |= 0x1;
                    goto groundClose;
                }
            } else {
                m_iNumStuckFrames = 0;
            }
        }
        if (!groundHit) {
            if (At<int32>(ped, 0x54C) == 0x27 ||
                velZ >= -0.1f || !m_pAnim ||
                At<uint16>(m_pAnim, 0x44) == 0x78)
                goto climbOrReturn;
            ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x78,
                                  4.0f));
            // No null check (quirk, TERAMATI).
            ExtSetDeleteCallback(m_pAnim, DeleteInAirAnimCB, this);
            goto climbOrReturn;
        }
    groundClose:
        if (At<float>(At<void*>(ped, 0x18), 0x38) -
                    At<float>(colPoint, 0x8) >=
                1.3f &&
            !(At<uint8>(ped, 0x584) & 0x1) &&
            !At<void*>(ped, 0x150))
            goto climbOrReturn;
        if (m_pAnim && m_bIsFallingToDeath) {
            At<float>(m_pAnim, 0x34) = -1000.0f;
            At<uint16>(m_pAnim, 0x46) |= 0x4;
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        At<uint64>(ped, 0x584) &= ~uint64(0x200);
        return true;
    }

moving:
    if (m_bIsFallingToDeath)
        goto climbOrReturn;
    if (m_pParent && m_pParent->m_pParent &&
        VCallInt(m_pParent->m_pParent, 5) == 0xD3) {
        const CVector& column =
            At<CVector>(At<void*>(ped, 0x18), 0x10);
        const float dot = velZ * column.z +
                          (velX * column.x + velY * column.y);
        if (!(dot >= 0.05f) && m_iNumStuckFrames <= 0x3E7) {
            const float force =
                (0.05f - dot) * At<float>(ped, 0xB0);
            ExtApplyMoveForce(
                ped, CVector(column.x * force, column.y * force,
                             column.z * force));
            m_iNumStuckFrames += static_cast<int32>(
                static_cast<uint32>(timeStep / 50.0f * 1000.0f));
            if (m_bIsJumping)
                goto climb;
            return false;
        }
    }

climbOrReturn:
    if (!m_bIsJumping)
        return false;
climb:
    if (m_pClimbEnt)
        return false;
    if ((At<int32>(ped, 0x54C) & ~1) == 0x36)
        return false;
    if (!ExtIsPlayer(ped))
        return false;
    if (currArea != 0)
        return false;
    if (!(At<float>(ped, 0x70) > -0.2f))
        return false;
    {
        const float velX2 = At<float>(ped, 0x68);
        const float velY2 = At<float>(ped, 0x6C);
        const float speed =
            std::sqrt(velY2 * velY2 + velX2 * velX2);
        if (!(speed > 0.05f))
            return false;
    }
    {
        void* parent240 = nullptr;
        if (m_pParent && VCallInt(m_pParent, 5) == 0xF0) {
            parent240 = m_pParent;
            if (At<uint8>(parent240, 0x1A))
                return false;
        }
        m_pClimbEnt = static_cast<CEntity*>(ExtTestForClimb(
            ped, m_vecEdge, m_fEdgeHeading, m_nEdgeSurfaceType,
            false));
        if (m_pClimbEnt) {
            ExtRegisterReference(
                m_pClimbEnt,
                reinterpret_cast<void**>(&m_pClimbEnt));
            return false;
        }
        if (!parent240)
            return false;
        if (m_fEdgeHeading >= -1000.0f)
            return false;
        At<uint8>(parent240, 0x1A) = 1;
        return false;
    }
}
}
