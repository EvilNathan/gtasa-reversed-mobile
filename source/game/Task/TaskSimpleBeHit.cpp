// CTaskSimpleBeHit — see TaskSimpleBeHit.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x5E25D8..0x5E2A60 and 0x5EE7D0/0x5EE868 (Clone/GetTaskType)
// of the locked target build. Reversed, NOT verified on
// device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position (x/y read),
//     +0x18 matrix* (position at matrix+0x30), +0x20 clump,
//     +0x538 ped intelligence*, +0x6C8 desired heading (float),
//     +0x720 ped type (int32; == 8 gates the player-attacker
//     speech path, value name BELUM TERBUKTI).
//   CAnimBlendAssociation: +0x34 blend delta (float),
//     +0x46 flags (uint16; bit 0 tested, bit 2 set).
//   CTaskSimpleFight (attacker fight task): +0x38 combo set
//     (int8), +0x39 current move (int8) — the TaskAttack.h
//     layout; its m_aComboData[combo-4].nAnimGroup supplies
//     the anim group with no upper bound on combo (quirk).
//   CEvent: vtable slot 3 called for the abort threshold
//     (INFERENSI GetEventPriority, cf. Events/Event.h); the
//     task aborts only when it returns >= 62.

#include "TaskSimpleBeHit.h"

#include <cmath>

namespace {

// --- raw-offset accessors --------------------------------------
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(p) +
                                 offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

// Entity x/y: matrix position when a matrix exists, else the
// simple-transform position (TERAMATI in ProcessPed; only
// x and y are read).
float EntityX(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<float>(matrix, 0x30)
                  : At<float>(entity, 0x8);
}
float EntityY(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<float>(matrix, 0x34)
                  : At<float>(entity, 0xC);
}

// --- externals (asm labels, original mangled names) ------------
using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_Pv"
        "ES1_");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtGetTaskFighting(const void* intelligence)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtDisablePedSpeech(void* ped, int16 time)
    asm("_ZN4CPed16DisablePedSpeechEs");
void ExtEnablePedSpeech(void* ped)
    asm("_ZN4CPed15EnablePedSpeechEv");
// Declared int32 so the int16 truncation the original applies
// to the result (sxth, TERAMATI) is replicated exactly; the
// mangled name carries no return type.
int32 ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
             uint8 d, uint8 e) asm("_ZN4CPed3SayEtjfhhh");
} // extern "C"

// CEvent vtable slot 3 (INFERENSI GetEventPriority).
int32 EventPriority(const CEvent* event) {
    using Fn = int32 (*)(const void*);
    const Fn* vtable = At<const Fn*>(event, 0);
    return vtable[3](event);
}

} // namespace

CTaskSimpleBeHit::CTaskSimpleBeHit(CPed* attacker,
                                   ePedPieceTypes hitZone,
                                   int32 dir, int32 hitPower)
    : m_eHitZone(hitZone) {
    m_pAttacker = attacker;
    m_bIsFinished = false;
    m_bAnimAdded = false;
    m_nAnimId = static_cast<AnimationId>(191);
    m_nAnimGroup = static_cast<AssocGroupId>(0);
    m_nHitPower = hitPower;
    m_nDirn = dir;
    m_pAnim = nullptr;
    if (m_pAttacker) {
        ExtRegisterReference(
            m_pAttacker,
            reinterpret_cast<void**>(&m_pAttacker));
    }
}

CTaskSimpleBeHit::~CTaskSimpleBeHit() {
    if (m_pAnim) {
        // Blend out and detach the finish callback; m_pAnim
        // itself is not cleared (quirk, TERAMATI).
        At<float>(m_pAnim, 0x34) = -4.0f; // blend delta
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    }
    if (m_pAttacker) {
        ExtCleanUpOldReference(
            m_pAttacker,
            reinterpret_cast<void**>(&m_pAttacker));
    }
}

CTask* CTaskSimpleBeHit::Clone() const {
    CTaskSimpleBeHit* task = new CTaskSimpleBeHit(
        m_pAttacker, m_eHitZone, m_nDirn, m_nHitPower);
    // Copies anim id/group/added only; m_bIsFinished and
    // m_pAnim start fresh from the ctor (quirk, TERAMATI).
    task->AnimAdded(m_nAnimId, m_nAnimGroup, m_bAnimAdded);
    return task;
}

int32 CTaskSimpleBeHit::GetTaskType() const {
    return 1008;
}

bool CTaskSimpleBeHit::MakeAbortable(CPed* /*ped*/,
                                     int32 priority,
                                     const CEvent* event) {
    if (static_cast<uint32>(priority - 1) <= 1) {
        if (event && EventPriority(event) < 62) {
            return false;
        }
        if (m_pAnim) {
            // No blend-delta write on this path (quirk,
            // TERAMATI; contrast the destructor).
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        m_bIsFinished = true;
        return true;
    }
    if (m_pAnim && !(At<uint16>(m_pAnim, 0x46) & 1)) {
        At<uint16>(m_pAnim, 0x46) |= 4;
        At<float>(m_pAnim, 0x34) = -4.0f; // blend delta
    }
    return false;
}

void CTaskSimpleBeHit::FinishAnimBeHitCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    CTaskSimpleBeHit* self =
        static_cast<CTaskSimpleBeHit*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}

void CTaskSimpleBeHit::StartAnim(CPed* ped) {
    if (m_nAnimId == static_cast<AnimationId>(191)) {
        bool pickedFromFight = false;
        if (m_nDirn == 0 && m_pAttacker) {
            const void* fight = ExtGetTaskFighting(
                At<void* const>(m_pAttacker, 0x538));
            if (fight) {
                const int8 combo = At<int8>(fight, 0x38);
                const int8 move = At<int8>(fight, 0x39);
                // No upper bound on combo, no lower bound on
                // move (quirk, TERAMATI).
                if (combo >= 4 && move <= 2) {
                    m_nAnimId =
                        static_cast<AnimationId>(move + 219);
                    m_nAnimGroup = static_cast<AssocGroupId>(
                        CTaskSimpleFight::m_aComboData[combo - 4]
                            .nAnimGroup);
                    pickedFromFight = true;
                }
            }
        }
        if (!pickedFromFight) {
            int32 animId;
            if (m_eHitZone == static_cast<ePedPieceTypes>(3)) {
                animId = 32;
            } else if (m_nDirn == 3) {
                animId = 35;
            } else if (m_nDirn == 2) {
                animId = 34;
            } else if (m_nDirn == 1) {
                animId = 33;
            } else {
                animId = m_nHitPower > 5 ? 37 : 32;
            }
            m_nAnimId = static_cast<AnimationId>(animId);
        }
    }

    void* clump = At<void*>(ped, 0x20);
    if (m_bAnimAdded) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtGetAssociation(
                clump, static_cast<uint32>(m_nAnimId)));
        if (!m_pAnim) {
            m_bIsFinished = true;
            return;
        }
    } else {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump,
                              static_cast<int32>(m_nAnimGroup),
                              static_cast<int32>(m_nAnimId),
                              8.0f));
        // No null check on the blend result (quirk, TERAMATI).
        ExtSetCurrentTime(m_pAnim, 0.0f);
        m_bAnimAdded = true;
    }
    ExtSetFinishCallback(m_pAnim, FinishAnimBeHitCB, this);
}

bool CTaskSimpleBeHit::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        return true;
    }
    if (m_nDirn == 0 && m_pAttacker && !ExtIsPlayer(ped)) {
        // Face the attacker (desired heading, ped+0x6C8).
        const float dx = EntityX(m_pAttacker) - EntityX(ped);
        const float dy = EntityY(m_pAttacker) - EntityY(ped);
        At<float>(ped, 0x6C8) = atan2f(-dx, dy);
    }
    if (m_pAnim) {
        return false;
    }
    bool spoke = false;
    if (m_pAttacker && ExtIsPlayer(m_pAttacker) &&
        At<int32>(ped, 0x720) == 8) {
        ExtDisablePedSpeech(ped, 1);
        ExtEnablePedSpeech(ped);
        spoke = static_cast<int16>(ExtSay(ped, 16, 1000, 1.0f,
                                          0, 0, 0)) >= 0;
    }
    if (!spoke) {
        ExtSay(ped, 345, 0, 1.0f, 0, 0, 0);
    }
    StartAnim(ped);
    return false;
}
