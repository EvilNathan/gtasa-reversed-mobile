#include "TaskSimpleSitDown.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x20 clump (passed to BlendAnimation).
// - CAnimBlendAssociation: +0x34 blend delta float, +0x46 flags
//   u16 (names INFERENSI).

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

using Self = CTaskSimpleSitDown;

} // namespace

Self::CTaskSimpleSitDown(uint8 sitOnStep)
    : m_sitOnStep(sitOnStep), m_bIsFinished(false),
      m_pAnim(nullptr) {
    // m_pad12 stays untouched (quirk, TERAMATI).
}

Self::~CTaskSimpleSitDown() {
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const { return new Self(m_sitOnStep); }

int32 Self::GetTaskType() const { return 220; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    if (priority == 2 || priority == 1) {
        if (m_pAnim) {
            if (priority == 2)
                At<float>(m_pAnim, 0x34) = -1000.0f;
            ExtSetFinishCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            m_pAnim = nullptr;
        }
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
    if (!m_pAnim)
        StartAnim(ped); // inlined in the original
    return false;
}

void Self::StartAnim(CPed* ped) {
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          m_sitOnStep ? 0x35 : 0,
                          m_sitOnStep ? 0x134 : 0x94, 4.0f));
    // No null check on the blend result (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimSitDownCB),
        this);
}

void Self::FinishAnimSitDownCB(CAnimBlendAssociation* /*anim*/,
                               void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 220) {
        ExtClassSerializeError(220, GetTaskType());
        return;
    }
    // Saved straight from the object, no malloc copy.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_sitOnStep, 1);
}
