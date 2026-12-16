#include "TaskSimpleAnim.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// CPed +0x20 RpClump*, +0x630 int32 anim group (name
// INFERENSI); CEvent vtable slot 2 (name BELUM TERBUKTI)
// returns the event type, +0x18 task pointer (INFERENSI);
// that task's vtable slot 5 is GetTaskType (canonical
// CTask order); CAnimBlendAssociation uint16 flags +0x46,
// floats +0x30/+0x34 (names BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 animGroup, int32 animID,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void ExtSetFinishCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackE"
        "PFvPS_PvES1_");
extern char ExtDefaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Virtual call by vtable slot on a forward-declared object.
int32 VCallInt(const void* obj, int slot) {
    using Fn = int32 (*)(const void*);
    return reinterpret_cast<Fn*>(At<void*>(obj, 0))[slot](obj);
}

using Self = CTaskSimpleAnim;

} // namespace

Self::CTaskSimpleAnim(bool bHoldLastFrame) : m_pAnim(nullptr) {
    // Bits 3..7 of the flag byte are left untouched, so they
    // keep whatever the allocation contained (quirk kept).
    m_bIsFinished = 0;
    m_bDontInterrupt = 0;
    m_bHoldLastFrame = bHoldLastFrame ? 1 : 0;
}

Self::~CTaskSimpleAnim() {
    if (m_pAnim) {
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        // m_pAnim re-read after the callback (TERAMATI); no
        // null check, so a callback clearing it would fault.
        At<uint16>(m_pAnim, 0x46) |= 4;
        if (!m_bHoldLastFrame && At<float>(m_pAnim, 0x30) > 0.0f &&
            At<float>(m_pAnim, 0x34) >= 0.0f)
            At<float>(m_pAnim, 0x34) = -1.0f;
        m_pAnim = nullptr;
    }
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    float blendOut;
    if (priority == 2) {
        // Forced abort: huge blend-out, hold cleared before
        // anything else, dont-interrupt check skipped.
        blendOut = -1000.0f; // rodata constant (TERAMATI)
        m_bHoldLastFrame = 0;
    } else {
        blendOut = -4.0f;
        if (event && m_bDontInterrupt &&
            VCallInt(event, 2) != 32)
            return false; // no side effects at all
    }

    // Event type 32 carrying a type-401 task (names
    // INFERENSI): only mark the association, no blend-out.
    // The event type is queried a second time here even when
    // the dont-interrupt check above already asked (quirk).
    bool skipBlendOut = false;
    if (event && VCallInt(event, 2) == 32) {
        const void* task = At<void*>(event, 0x18);
        if (task && VCallInt(task, 5) == 401)
            skipBlendOut = true;
    }

    if (skipBlendOut) {
        if (m_pAnim)
            At<uint16>(m_pAnim, 0x46) |= 4;
    } else if (m_pAnim) {
        At<uint16>(m_pAnim, 0x46) |= 4;
        if (!m_bHoldLastFrame) {
            if (At<uint16>(m_pAnim, 0x46) & 0x10) {
                At<float>(m_pAnim, 0x34) = blendOut;
            } else {
                // Blend anim 3 in instead; result discarded,
                // m_pAnim unchanged (TERAMATI).
                ExtBlendAnimation(At<void*>(ped, 0x20),
                                  At<int32>(ped, 0x630), 3,
                                  -blendOut);
            }
        }
    }

    // Abort succeeds for priority 1/2, or whenever holding
    // the last frame; otherwise the blend-out above still
    // happened but the task stays (quirk kept).
    if (priority != 1 && priority != 2 && !m_bHoldLastFrame)
        return false;
    if (m_pAnim) {
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
        m_bIsFinished = 1;
    }
    // No association: still true, but m_bIsFinished is not
    // set (TERAMATI quirk).
    return true;
}

void Self::FinishRunAnimCB(CAnimBlendAssociation* /*association*/,
                           void* data) {
    // Association ignored, data not null-checked (TERAMATI).
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = 1;
}
