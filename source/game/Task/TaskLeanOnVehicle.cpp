#include "TaskLeanOnVehicle.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly of the locked build unless marked otherwise.
// Ped: +0x20 clump ptr, +0x180 vehicle slot
// (m_pNOCollisionVehicle, INFERENSI from Peds/Ped.h).
// CAnimBlendAssociation: +0x34 m_fBlendDelta, +0x3C m_fSpeed,
// +0x44 m_animId int16 (INFERENSI names from
// Animation/AnimBlendAssociation.h). Assoc group 52 =
// ANIM_GANG_PED, anims 303/304/305 = ANIM_GANG_CARLEAN_IN/
// LOOP/OUT (INFERENSI names from Animation/AnimManager.h).
// Blend deltas TERAMATI: in 4.0, loop/out 1000.0.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 animId,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void ExtSetDeleteCallback(void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallback"
        "EPFvPS_PvES1_");
void ExtSetFinishCallback(void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallback"
        "EPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCB"
        "EP21CAnimBlendAssociationPv");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

constexpr int32 kAnimGroupGangPed = 52;
constexpr int32 kAnimCarLeanIn = 303;
constexpr int32 kAnimCarLeanLoop = 304;
constexpr int32 kAnimCarLeanOut = 305;

} // namespace

CTaskLeanOnVehicle::CTaskLeanOnVehicle(CEntity* entity,
                                       int32 duration,
                                       uint8 doInstantly)
    : m_pEntity(entity), m_duration(duration),
      m_doInstantly(doInstantly), m_pAnim(nullptr),
      m_prevAnimId(-1), m_taskFinished(false),
      m_taskAborting(false), m_taskAborted(false) {
    // Timer fields zeroed individually so the pad bytes stay
    // uninitialised (quirk, TERAMATI).
    m_taskTimer.m_iStartTime = 0;
    m_taskTimer.m_iDuration = 0;
    m_taskTimer.m_bIsActive = 0;
    m_taskTimer.m_bIsStopped = 0;
    if (m_pEntity)
        ExtRegisterReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

CTaskLeanOnVehicle::~CTaskLeanOnVehicle() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
    if (m_pAnim)
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
}

CTask* CTaskLeanOnVehicle::Clone() const {
    // Only entity/duration/doInstantly carry over (TERAMATI).
    return new CTaskLeanOnVehicle(m_pEntity, m_duration,
                                  m_doInstantly);
}

int32 CTaskLeanOnVehicle::GetTaskType() const {
    return 1217;
}

bool CTaskLeanOnVehicle::MakeAbortable(CPed* ped, int32 priority,
                                       const CEvent* /*event*/) {
    if (priority != 2) {
        m_taskAborting = true;
        return false;
    }
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -1000.0f; // m_fBlendDelta
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
        m_pAnim = nullptr;
    }
    m_taskAborted = true;
    At<void*>(ped, 0x180) = nullptr;
    return true;
}

void CTaskLeanOnVehicle::FinishAnimCB(
    CAnimBlendAssociation* anim, void* data) {
    auto* task = static_cast<CTaskLeanOnVehicle*>(data);
    const int32 animId = At<int16>(anim, 0x44); // m_animId
    task->m_prevAnimId = animId;
    if (animId == kAnimCarLeanOut) {
        At<float>(anim, 0x34) = -1000.0f;
        task->m_taskFinished = true;
    }
    if (task->m_taskAborting && animId == kAnimCarLeanIn) {
        At<float>(anim, 0x34) = -1000.0f;
        task->m_taskFinished = true;
    }
    task->m_pAnim = nullptr;
}

bool CTaskLeanOnVehicle::ProcessPed(CPed* ped) {
    if (!m_pEntity)
        m_taskAborted = true;
    At<void*>(ped, 0x180) = m_pEntity;
    const int32 animId =
        m_pAnim ? At<int16>(m_pAnim, 0x44) : -1;
    if (m_taskAborted) {
        At<void*>(ped, 0x180) = nullptr;
        return true;
    }
    ExtSetMoveState(ped, 1); // eMoveState 1 (name BELUM TERBUKTI)

    auto blendTo = [this, ped](int32 id, float blendDelta) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20),
                              kAnimGroupGangPed, id, blendDelta));
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(
                &CTaskLeanOnVehicle::FinishAnimCB),
            this);
    };

    if (m_taskFinished &&
        ExtGetAssociation(At<void*>(ped, 0x20),
                          kAnimCarLeanOut)) {
        At<void*>(ped, 0x180) = nullptr;
        return true;
    }
    if (m_taskAborting) {
        if (animId == kAnimCarLeanOut) {
            At<float>(m_pAnim, 0x3C) = 3.0f; // m_fSpeed
        } else if (animId == kAnimCarLeanLoop) {
            ExtSetDeleteCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            blendTo(kAnimCarLeanOut, 1000.0f);
            return false;
        } else if (animId == kAnimCarLeanIn) {
            At<float>(m_pAnim, 0x34) = -0.5f; // m_fBlendDelta
        }
    }
    if (m_pAnim) {
        if (!m_taskTimer.m_bIsActive)
            return false;
        const uint32 now = timeInMilliseconds;
        int32 startTime;
        if (m_taskTimer.m_bIsStopped) {
            // Resume: restart the timer from now (TERAMATI).
            m_taskTimer.m_bIsStopped = 0;
            startTime = static_cast<int32>(now);
            m_taskTimer.m_iStartTime = startTime;
        } else {
            startTime = m_taskTimer.m_iStartTime;
        }
        // Unsigned expiry compare (quirk, TERAMATI).
        if (static_cast<uint32>(m_taskTimer.m_iDuration +
                                startTime) > now)
            return false;
        if (static_cast<uint16>(At<int16>(m_pAnim, 0x44)) ==
            kAnimCarLeanOut)
            return false;
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
        blendTo(kAnimCarLeanOut, 1000.0f);
        return false;
    }
    // No anim running: start the in-anim (or the loop
    // directly when instant / after the in-anim finished).
    // m_prevAnimId 304/305 here returns false forever
    // (quirk, TERAMATI).
    if (m_prevAnimId != kAnimCarLeanIn) {
        if (m_prevAnimId != -1)
            return false;
        if (!m_doInstantly) {
            blendTo(kAnimCarLeanIn, 4.0f);
            return false;
        }
    }
    if (m_duration >= 0) {
        m_taskTimer.m_bIsActive = 1;
        m_taskTimer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
        m_taskTimer.m_iDuration = m_duration;
    }
    blendTo(kAnimCarLeanLoop, 1000.0f);
    return false;
}
