#include "TaskComplexUsePairedAttractor.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields:
// CPedAttractor m_pEffect +0x08; CPed intelligence +0x538
// (task manager at +0x08). CScripted2dEffects::ms_effects
// elements are C2dEffect, stride 0x40 (TERAMATI).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtFindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
const CScriptedEffectPairs* ExtGetEffectPairs(const void* effect)
    asm("_ZN18CScripted2dEffects14GetEffectPairsEPK9C2dEffect");
int32 ExtGetIndex(const void* effect)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
void* ExtGetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
void* ExtGetPedUsingEffect(void* manager, const void* effect,
                           const void* entity)
    asm("_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntity");
bool ExtBroadcastDeparture(void* manager, void* ped, void* attractor)
    asm("_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractor");

extern char msEffects[] asm("_ZN18CScripted2dEffects10ms_effectsE");
extern bool msUseAgainFlags[]
    asm("_ZN18CScripted2dEffects16ms_useAgainFlagsE");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing the
// vtables, so the subtask vtable pointer reads as 0x10.
extern char vtUseAttractorPartner[]
    asm("_ZTV31CTaskComplexUseAttractorPartner")
    __attribute__((weak));
extern char vtAttractorPartnerWait[]
    asm("_ZTV32CTaskComplexAttractorPartnerWait")
    __attribute__((weak));
extern char vtUseScriptedAttractor[]
    asm("_ZTV32CTaskComplexUseScriptedAttractor")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

void* FindPartnerTask(CPed* partner, int32 type) {
    void* intelligence = At<void*>(partner, 0x538);
    return ExtFindActiveTaskByType(
        static_cast<uint8*>(intelligence) + 8, type);
}

// Inline construction of the 247/248 subtasks (0x28):
// CTaskComplex base, vtable, m_bIsLeader +0x18,
// m_pCurrentPair +0x20. Padding +0x19..0x1F untouched.
CTask* MakePartnerTask(char* vtable, bool isLeader,
                       const CScriptedEffectPair* pair) {
    void* task = ExtTaskNew(0x28);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtable + 0x10;
    At<bool>(task, 0x18) = isLeader;
    At<const CScriptedEffectPair*>(task, 0x20) = pair;
    return static_cast<CTask*>(task);
}

// Inline construction of the 249 subtask (0x20):
// CTaskComplex base, vtable, m_pPedAttractor +0x18.
CTask* MakeUseScriptedAttractor(CPedAttractor* attractor) {
    void* task = ExtTaskNew(0x20);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtUseScriptedAttractor + 0x10;
    At<CPedAttractor*>(task, 0x18) = attractor;
    return static_cast<CTask*>(task);
}

} // namespace

const int32 CTaskComplexUsePairedAttractor::
    ms_iUseAttractorAloneTime = 10000;

CTaskComplexUsePairedAttractor::CTaskComplexUsePairedAttractor(
    CPedAttractor* attractor)
    : m_pPedAttractor(attractor), m_pPartnerPed(nullptr),
      m_bIsLeader(false), m_pCurrentEffectPair(nullptr),
      m_iPartnerProgress(0), m_iSoloProgress(0) {}

// The partner reference is deliberately not cleaned up
// here (TERAMATI: D2 is a bare tail-call to the base).
CTaskComplexUsePairedAttractor::~CTaskComplexUsePairedAttractor() =
    default;

CTask* CTaskComplexUsePairedAttractor::Clone() const {
    return new CTaskComplexUsePairedAttractor(m_pPedAttractor);
}

int32 CTaskComplexUsePairedAttractor::GetTaskType() const {
    return 246;
}

void CTaskComplexUsePairedAttractor::SetPartnership(
    CPed* partner, bool isLeader,
    const CScriptedEffectPair* pair) {
    m_pPartnerPed = partner;
    ExtRegisterReference(partner,
                         reinterpret_cast<void**>(&m_pPartnerPed));
    m_bIsLeader = isLeader;
    m_pCurrentEffectPair = pair;
}

void CTaskComplexUsePairedAttractor::ClearPartnership() {
    if (m_pPartnerPed) {
        ExtCleanUpOldReference(
            m_pPartnerPed,
            reinterpret_cast<void**>(&m_pPartnerPed));
        m_pPartnerPed = nullptr;
    }
    m_bIsLeader = false;
    m_pCurrentEffectPair = nullptr;
}

void CTaskComplexUsePairedAttractor::SeekPartnership(CPed* ped) {
    const CScriptedEffectPairs* pairs =
        ExtGetEffectPairs(At<void*>(m_pPedAttractor, 0x8));
    if (pairs->m_iNoOfPairs < 1)
        return;
    for (int32 i = 4; i < 8; ++i) {
        const int32 index = (m_iPartnerProgress + i) % 4;
        const CScriptedEffectPair* pair = &pairs->m_pairs[index];
        if (pair->m_iEffect1 == -1 || pair->m_iEffect2 == -1)
            continue;
        const void* effect =
            msEffects + static_cast<int64>(pair->m_iEffect2) * 0x40;
        CPed* partner = static_cast<CPed*>(ExtGetPedUsingEffect(
            ExtGetPedAttractorManager(), effect, nullptr));
        if (!partner)
            continue;
        auto* other = static_cast<CTaskComplexUsePairedAttractor*>(
            FindPartnerTask(partner, 246));
        if (!other || other->m_pPartnerPed || m_pPartnerPed)
            continue;
        m_iPartnerProgress = index;
        m_pPartnerPed = partner;
        ExtRegisterReference(
            partner, reinterpret_cast<void**>(&m_pPartnerPed));
        m_bIsLeader = true;
        m_pCurrentEffectPair = pair;
        other->m_pPartnerPed = ped;
        ExtRegisterReference(
            ped, reinterpret_cast<void**>(&other->m_pPartnerPed));
        other->m_bIsLeader = false;
        other->m_pCurrentEffectPair = pair;
        // No break (quirk, TERAMATI): remaining slots are
        // still probed and fail the m_pPartnerPed check.
    }
}

CTask* CTaskComplexUsePairedAttractor::CreateSubTask(int32 type,
                                                     CPed* ped) {
    switch (type) {
    case 247:
    case 248:
        // Result discarded; m_pPartnerPed dereferenced
        // unchecked when not leader (TERAMATI).
        if (!m_bIsLeader)
            FindPartnerTask(m_pPartnerPed, 246);
        return MakePartnerTask(type == 247
                                   ? vtUseAttractorPartner
                                   : vtAttractorPartnerWait,
                               m_bIsLeader, m_pCurrentEffectPair);
    case 249:
        ClearPartnership();
        return MakeUseScriptedAttractor(m_pPedAttractor);
    case 1302:
        ExtBroadcastDeparture(ExtGetPedAttractorManager(), ped,
                              m_pPedAttractor);
        return nullptr;
    default:
        return nullptr;
    }
}

CTask* CTaskComplexUsePairedAttractor::CreateFirstSubTask(CPed*) {
    ClearPartnership();
    return MakeUseScriptedAttractor(m_pPedAttractor);
}

CTask* CTaskComplexUsePairedAttractor::CreateNextSubTask(
    CPed* ped) {
    switch (m_pSubTask->GetTaskType()) {
    case 247: {
        if (m_bIsLeader)
            m_iPartnerProgress = (m_iPartnerProgress + 5) % 4;
        // m_pCurrentEffectPair dereferenced unchecked.
        const int32 useMode = m_bIsLeader
            ? m_pCurrentEffectPair->m_iPartnerUseMode2
            : m_pCurrentEffectPair->m_iPartnerUseMode1;
        CTask* result = nullptr;
        if (useMode == 1)
            result = CreateSubTask(249, ped);
        else if (useMode == 0)
            result = CreateSubTask(1302, ped);
        ClearPartnership();
        return result;
    }
    case 248:
        if (!m_pPartnerPed) {
            ClearPartnership();
            return MakeUseScriptedAttractor(m_pPedAttractor);
        }
        if (!m_bIsLeader)
            FindPartnerTask(m_pPartnerPed, 246);
        return MakePartnerTask(vtAttractorPartnerWait, m_bIsLeader,
                               m_pCurrentEffectPair);
    case 249:
        ++m_iSoloProgress;
        if (m_pPartnerPed) {
            if (!m_bIsLeader)
                FindPartnerTask(m_pPartnerPed, 246);
            return MakePartnerTask(vtAttractorPartnerWait,
                                   m_bIsLeader,
                                   m_pCurrentEffectPair);
        }
        if (!msUseAgainFlags[ExtGetIndex(
                At<void*>(m_pPedAttractor, 0x8))]) {
            ExtBroadcastDeparture(ExtGetPedAttractorManager(), ped,
                                  m_pPedAttractor);
            return nullptr;
        }
        ClearPartnership();
        return MakeUseScriptedAttractor(m_pPedAttractor);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexUsePairedAttractor::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    switch (subTask->GetTaskType()) {
    case 249:
        if (!m_pPartnerPed)
            SeekPartnership(ped);
        if (!m_pPartnerPed)
            return subTask;
        // m_pCurrentEffectPair dereferenced unchecked.
        if (!m_pCurrentEffectPair->m_bUsePartnerImmediately)
            return subTask;
        break;
    case 247:
        if (!m_pPartnerPed)
            break;
        if (!FindPartnerTask(m_pPartnerPed, 246))
            break;
        if (FindPartnerTask(m_pPartnerPed, 247))
            return subTask;
        if (FindPartnerTask(m_pPartnerPed, 248))
            return subTask;
        break;
    case 248:
        if (!m_pPartnerPed) {
            ClearPartnership();
            break;
        }
        if (!FindPartnerTask(m_pPartnerPed, 246)) {
            ClearPartnership();
            break;
        }
        if (FindPartnerTask(m_pPartnerPed, m_bIsLeader ? 248 : 247))
            break;
        return subTask;
    default:
        return subTask;
    }
    subTask->MakeAbortable(ped, 0, nullptr);
    return subTask;
}
