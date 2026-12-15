#include "TaskSimpleBeHitWhileMoving.h"

#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Raw fields:
// - CPed: +0x20 clump, +0x30 uint16 (added to the frame
//   counter for a 0..999 jitter; name BELUM TERBUKTI), +0x150
//   pointer gating the special path (vehicle* INFERENSI from
//   the other reversed task classes), +0x920 uint32 deadline
//   written by the special path (name BELUM TERBUKTI).
// - CAnimBlendAssociation: +0x28 hierarchy pointer (its +0x18
//   float is scaled by 1000, duration INFERENSI), +0x30 float
//   (blend amount INFERENSI), +0x34 float blend delta, +0x38
//   float (current time INFERENSI), +0x44 int16 (anim id
//   INFERENSI; 0x6E/0x6F take the subtract-current-time path),
//   +0x46 uint16 flags.

namespace {

extern "C" {
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtClearLookFlag(void* ped) asm("_ZN4CPed13ClearLookFlagEv");
void ExtClearAimFlag(void* ped) asm("_ZN4CPed12ClearAimFlagEv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void ExtSetFinishCallback(void* anim, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");

extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleBeHitWhileMoving;

} // namespace

Self::CTaskSimpleBeHitWhileMoving(int32 hitLevel, int32 dirn)
    : m_bIsFinished(false), m_nHitLevel(hitLevel), m_nDirn(dirn),
      m_pAnim(nullptr) {
    // Padding stays untouched (quirk, TERAMATI).
}

Self::~CTaskSimpleBeHitWhileMoving() {
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f;
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    }
    // m_pAnim is not nulled (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    return new Self(m_nHitLevel, m_nDirn);
}

int32 Self::GetTaskType() const { return 1009; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    // Ped/event never read (TERAMATI).
    if (static_cast<uint32>(priority - 1) <= 1) {
        if (m_pAnim) {
            ExtSetFinishCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            m_pAnim = nullptr;
        }
        // m_bIsFinished is NOT set here (quirk, TERAMATI).
        return true;
    }
    if (m_pAnim) {
        At<uint16>(m_pAnim, 0x46) |= 4;
        At<float>(m_pAnim, 0x34) = -4.0f;
    }
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return false;
    StartAnim(ped);
    return false; // plain false, no re-read (TERAMATI)
}

void Self::FinishAnimBeHitWhileMovingCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;   // stored first (TERAMATI)
    self->m_bIsFinished = true;
}

void Self::StartAnim(CPed* ped) {
    int32 animId;
    bool special = false;

    if (m_nHitLevel == 4 || m_nHitLevel == 2) {
        if (!ExtIsPlayer(ped) && (std::rand() & 1)) {
            special = true;
        } else if ((std::rand() & 7) == 0) {
            special = true;
        }
    }

    if (!special) {
        if (!ExtIsPlayer(ped) && !(std::rand() & 1)) {
            std::rand(); // consumed, result discarded (TERAMATI)
            goto tail;
        }
        // Direction 1..4 -> 0x1D..0x20, anything else 0x1C.
        animId = (static_cast<uint32>(m_nDirn - 1) <= 3)
                     ? m_nDirn + 0x1C
                     : 0x1C;
        goto common;
    }

    // Special path: direction/level pick the anim, some picks
    // jump straight to the common start, the rest are gated
    // on ped+0x150 being null.
    if (m_nDirn == 1) {
        animId = 0x19;
    } else if (m_nDirn == 3) {
        animId = 0x1B;
    } else if (m_nDirn == 2) {
        int32 r = std::rand();
        animId = 0x1A + ((r & 1) << 3); // 0x1A or 0x22
        if (r & 1)
            goto common;
    } else if (m_nHitLevel == 2) {
        animId = 0x14;
    } else if (std::rand() & 1) {
        animId = 0x25;
        goto common;
    } else if (std::rand() & 1) {
        animId = 0x20;
        goto common;
    } else {
        animId = 0x13;
    }

    if (At<void*>(ped, 0x150))
        goto tail;

    ExtClearLookFlag(ped);
    ExtClearAimFlag(ped);
    {
        void* assoc =
            ExtGetAssociation(At<void*>(ped, 0x20),
                              static_cast<uint32>(animId));
        if (assoc) {
            ExtSetCurrentTime(assoc, 0.0f);
            At<float>(assoc, 0x30) = 0.0f;
            At<float>(assoc, 0x34) = 8.0f;
            At<uint16>(assoc, 0x46) |= 1;
            float hierTime =
                At<float>(At<void*>(assoc, 0x28), 0x18);
            float deadline;
            if (ExtIsPlayer(ped)) {
                deadline = __builtin_fmaf(
                    hierTime, 1000.0f,
                    static_cast<float>(timerMs));
                if ((At<int16>(assoc, 0x44) & ~1) == 0x6E) {
                    deadline = __builtin_fmaf(
                        -At<float>(assoc, 0x38), 1000.0f, deadline);
                    deadline += 100.0f;
                } else {
                    deadline += 500.0f;
                }
            } else {
                deadline = __builtin_fmaf(
                    hierTime, 1000.0f,
                    static_cast<float>(timerMs));
                deadline += 500.0f;
                deadline += static_cast<float>(
                    (frameCounter + At<uint16>(ped, 0x30)) %
                    1000);
            }
            At<uint32>(ped, 0x920) =
                static_cast<uint32>(deadline);
            // m_pAnim is NOT set to assoc (quirk, TERAMATI).
        } else {
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(At<void*>(ped, 0x20), 0,
                                  animId, 8.0f));
            ExtIsPlayer(ped); // result discarded (TERAMATI)
            At<uint32>(ped, 0x920) =
                timerMs +
                (frameCounter + At<uint16>(ped, 0x30)) % 1000 +
                1000;
        }
    }
    goto tail;

common:
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtGetAssociation(At<void*>(ped, 0x20),
                          static_cast<uint32>(animId)));
    // Blend only when missing or fading out (delta < 0; a NaN
    // delta also blends, matching fcmp/b.ge, TERAMATI).
    if (!m_pAnim || !(At<float>(m_pAnim, 0x34) >= 0.0f))
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, animId,
                              8.0f));
    ExtSetCurrentTime(m_pAnim, 0.0f);
    At<uint16>(m_pAnim, 0x46) |= 1;
    At<uint16>(m_pAnim, 0x46) |= 8;

tail:
    // Unconditional, even when no anim was started and m_pAnim
    // is nullptr or stale (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &Self::FinishAnimBeHitWhileMovingCB),
        this);
}
