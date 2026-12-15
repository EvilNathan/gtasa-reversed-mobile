#include "TaskSimpleHitHead.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x20 clump (passed to BlendAnimation).
// - CAnimBlendAssociation: +0x34 float blend delta (written
//   -4.0f by MakeAbortable; name INFERENSI from the other
//   reversed task classes reaching the same offset).

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtSetFinishCallback(void* anim, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Fence, malloc copy, save, free; the malloc result is not
// null-checked (quirk, TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

using Self = CTaskSimpleHitHead;

} // namespace

Self::CTaskSimpleHitHead()
    : m_bIsFinished(false), m_pAnim(nullptr) {
    // m_pad11 stays untouched (quirk, TERAMATI).
}

Self::~CTaskSimpleHitHead() {
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled, blend delta untouched (TERAMATI).
}

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 500; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    // Ped/event never read, no event-priority check (TERAMATI).
    if (static_cast<uint32>(priority - 1) <= 1) {
        if (m_pAnim) {
            At<float>(m_pAnim, 0x34) = -4.0f;
            ExtSetFinishCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            m_pAnim = nullptr;
        }
        m_bIsFinished = true;
        return true;
    }
    // Quirk: only the fade is written; anim, callback and
    // m_bIsFinished all stay as they were (TERAMATI).
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -4.0f;
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return false;
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x26, 8.0f));
    // No null check on the blend result (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimHitHeadCB), this);
    // Re-read after starting, not a plain false (quirk).
    return m_bIsFinished;
}

void Self::StartAnim(CPed* ped) {
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x26, 8.0f));
    // No null check on the blend result (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimHitHeadCB), this);
}

void Self::FinishAnimHitHeadCB(CAnimBlendAssociation* /*anim*/,
                               void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;   // stored first (TERAMATI)
    self->m_bIsFinished = true;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). Only the type is
    // saved; no member follows (quirk, TERAMATI).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 500)
        ExtClassSerializeError(500, GetTaskType());
}
