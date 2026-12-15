#include "TaskSimpleTurn180.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x20 clump (passed to BlendAnimation), +0x6CC float
//   heading change rate (name INFERENSI from Peds/Ped.h),
//   zeroed by ProcessPed only.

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
void ExtRestoreHeadingRate(void* ped)
    asm("_ZN4CPed18RestoreHeadingRateEv");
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

using Self = CTaskSimpleTurn180;

} // namespace

Self::CTaskSimpleTurn180()
    : m_bIsFinished(false), m_pAnim(nullptr) {
    // m_pad11 stays untouched (quirk, TERAMATI).
}

Self::~CTaskSimpleTurn180() {
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 228; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return false; // always, nothing touched (quirk, TERAMATI)
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        ExtRestoreHeadingRate(ped);
        return true;
    }
    if (!m_pAnim) {
        // StartAnim inlined, plus this zeroing that the
        // standalone StartAnim does not do (quirk, TERAMATI).
        At<float>(ped, 0x6CC) = 0.0f;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x88,
                              4.0f));
        // No null check on the blend result (quirk, TERAMATI).
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&Self::FinishAnimTurn180CB),
            this);
    }
    return false;
}

void Self::StartAnim(CPed* ped) {
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x88, 4.0f));
    // No null check on the blend result, and ped +0x6CC is not
    // zeroed here (quirks, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimTurn180CB),
        this);
}

void Self::FinishAnimTurn180CB(CAnimBlendAssociation* /*anim*/,
                               void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). Only the type is
    // saved; no member follows (quirk, TERAMATI).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 228)
        ExtClassSerializeError(228, GetTaskType());
}
