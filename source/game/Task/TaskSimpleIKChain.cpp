#include "TaskSimpleIKChain.h"

#include <cmath>

#include "../Core/Entity.h" // CEntity Register/CleanUpOldReference
#include "../Core/Timer.h"  // CTimer statics

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly (0x5F6FA0..0x5F7560, GetTaskType
// 0x5F9FF8) unless marked otherwise. Externals are the
// canonical reversed declarations (IKChainManager_c,
// IKChain_c, CEntity, CTimer), so their mangled names match
// the originals without asm labels.

namespace {
int32 NowMs() {
    // Original reads the uint32 global as a signed word and
    // compares signed (TERAMATI).
    return static_cast<int32>(CTimer::m_snTimeInMilliseconds);
}
} // namespace

CTaskSimpleIKChain::CTaskSimpleIKChain(
    char* /*name*/, int32 effectorBoneTag, RwV3d effectorVec,
    int32 pivotBoneTag, CEntity* entity, int32 offsetBoneTag,
    RwV3d offsetPos, float speed, int32 time, int32 blendTime)
    : m_time(time),
      m_blendTime(blendTime),
      m_pIKChain(nullptr),
      m_pivotBoneTag(static_cast<int16>(pivotBoneTag)),
      m_effectorBoneTag(static_cast<int16>(effectorBoneTag)),
      m_effectorVec(effectorVec),
      m_pEntity(entity),
      m_offsetBoneTag(offsetBoneTag),
      m_offsetPos(offsetPos),
      m_speed(speed),
      m_isBlendingOut(0) {
    // m_slotID, m_blend, m_endTime, m_targetBlend and
    // m_targetTime are deliberately not written (quirk).
    if (m_pEntity) {
        m_pEntity->RegisterReference(&m_pEntity);
        m_nonNullEntity = 1;
    } else {
        m_nonNullEntity = 0;
    }
}

CTaskSimpleIKChain::~CTaskSimpleIKChain() {
    if (m_pIKChain)
        g_ikChainMan.RemoveIKChain(m_pIKChain);
    if (m_pEntity)
        m_pEntity->CleanUpOldReference(&m_pEntity);
}

CTask* CTaskSimpleIKChain::Clone() const {
    // The original inlines the ctor body and copies the raw
    // fields; routing through the ctor is equivalent because
    // name is unused and the bone tags are already int16.
    // m_isBlendingOut resets to 0 and m_nonNullEntity is
    // recomputed from the (possibly dead) entity either way.
    CTaskSimpleIKChain* clone = new CTaskSimpleIKChain(
        nullptr, m_effectorBoneTag, m_effectorVec,
        m_pivotBoneTag, m_pEntity, m_offsetBoneTag, m_offsetPos,
        m_speed, m_time, m_blendTime);
    if (m_pIKChain) {
        clone->m_blend = m_blend;
        clone->m_endTime = m_endTime;
        clone->m_targetBlend = m_targetBlend;
        clone->m_targetTime = m_targetTime;
    }
    return clone;
}

int32 CTaskSimpleIKChain::GetTaskType() const { return 264; }

bool CTaskSimpleIKChain::MakeAbortable(CPed* /*ped*/,
                                       int32 priority,
                                       const CEvent* /*event*/) {
    if (priority == 2)
        return true; // no state change (quirk)
    BlendOut(250);   // inlined in the original
    return false;
}

void CTaskSimpleIKChain::BlendOut(int32 time) {
    if (m_isBlendingOut)
        return;
    if (m_time == -1)
        m_time = 0;
    m_isBlendingOut = 1;
    m_endTime = NowMs() + time;
}

bool8 CTaskSimpleIKChain::CreateIKChain(CPed* ped) {
    // Hardcoded empty name, slot 3, priority 3 (TERAMATI);
    // m_slotID is not consulted.
    char name[] = "";
    m_pIKChain = g_ikChainMan.AddIKChain(
        name, 3, ped, m_effectorBoneTag, m_effectorVec,
        m_pivotBoneTag, m_pEntity, m_offsetBoneTag, m_offsetPos,
        m_speed, 3);
    return m_pIKChain != nullptr ? 1 : 0;
}

IKChain_c* CTaskSimpleIKChain::GetIKChain() { return m_pIKChain; }

bool CTaskSimpleIKChain::ProcessPed(CPed* ped) {
    if (IKChain_c* chain = m_pIKChain) {
        const int32 now = NowMs();
        const float timeStep = CTimer::ms_fTimeStep;
        if (m_time != -1 && now > m_endTime) {
            g_ikChainMan.RemoveIKChain(chain);
            m_pIKChain = nullptr;
            return true;
        }
        if (m_nonNullEntity && !m_pEntity) {
            chain->UpdateTarget(0);
            m_nonNullEntity = 0;
            if (!m_isBlendingOut)
                BlendOut(250); // inlined in the original
        }
        if (m_time != -1 && now >= m_endTime - m_blendTime) {
            m_targetBlend = 0.0f;
            m_targetTime = m_endTime;
        }
        if (m_targetTime < now) {
            m_blend = m_targetBlend;
        } else {
            // stepMs = (int32)(timeStep / 50.0f * 1000.0f);
            // ratio = min(stepMs / (m_targetTime - (now +
            // stepMs)), 1.0f) with no zero-denominator guard
            // (constants 50.0f/1000.0f TERAMATI).
            const int32 stepMs =
                static_cast<int32>(timeStep / 50.0f * 1000.0f);
            const float ratio = std::fmin(
                static_cast<float>(stepMs) /
                    static_cast<float>(m_targetTime -
                                       (now + stepMs)),
                1.0f);
            m_blend = std::fma(ratio, m_targetBlend - m_blend,
                               m_blend);
        }
        chain->SetBlend(m_blend);
        return false;
    }

    if (m_nonNullEntity && !m_pEntity)
        return true;
    if (!CreateIKChain(ped))
        return true;
    const int32 now = NowMs();
    m_endTime = m_time == -1 ? -1 : now + m_time;
    m_targetBlend = 1.0f;
    m_targetTime = now + m_blendTime;
    // m_blend is still whatever the ctor left behind on the
    // first creation (quirk, kept).
    m_pIKChain->SetBlend(m_blend);
    return false;
}
