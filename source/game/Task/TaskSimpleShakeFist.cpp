#include "TaskSimpleShakeFist.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed: RpClump* at +0x20.
// CAnimBlendAssociation: float at +0x34 (written -1.0f on abort;
// name BELUM TERBUKTI), uint16 flags at +0x46 (bits 3 and 2 set
// by StartAnim; names BELUM TERBUKTI).

namespace {

extern "C" {
void ExtSetFinishCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetDeleteCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
extern char ExtDefaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");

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

using Self = CTaskSimpleShakeFist;

} // namespace

Self::CTaskSimpleShakeFist()
    : m_bIsFinished(false), m_pAnim(nullptr) {}

Self::~CTaskSimpleShakeFist() {
    // Only the finish callback is reset to the default; unlike
    // CTaskSimpleAnim there is no flags/blend fixup and m_pAnim
    // is not cleared (TERAMATI).
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
}

CTask* Self::Clone() const {
    // State is not copied: fresh m_bIsFinished/m_pAnim (quirk,
    // TERAMATI; the ctor is inlined into Clone in the target).
    return new Self();
}

int32 Self::GetTaskType() const { return 302; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    // Unsigned range check in the target: only priority 1 or 2
    // abort. Both paths write -4.0f to the association float at
    // +0x34 when an anim is running; only the aborting path
    // resets the finish callback and clears m_pAnim (quirk).
    if (static_cast<uint32>(priority - 1) > 1) {
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -4.0f; // blendDelta, r5 A/B
        return false;
    }
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f; // blendDelta, r5 A/B
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pAnim)
        StartAnim(ped); // inlined duplicate in the target
    return false;
}

void Self::Serialize() {
    // Only the task type is written, via the usual malloc'd
    // buffer + optional data fence (TERAMATI). GetTaskType is
    // called virtually, and again for the error report.
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = GetTaskType();
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 302)
        ExtClassSerializeError(302, GetTaskType());
}

void Self::StartAnim(CPed* ped) {
    // Group 0, anim 144, blend 4.0f. No null check on the blend
    // result before touching its flags (quirk, TERAMATI); flags
    // bits 3 then 2 are set before the delete callback is
    // registered. A previous m_pAnim is overwritten without
    // cleanup if StartAnim runs twice (quirk).
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 144, 4.0f));
    At<uint16>(m_pAnim, 0x46) |= 8;
    At<uint16>(m_pAnim, 0x46) |= 4;
    ExtSetDeleteCallback(
        m_pAnim, reinterpret_cast<void*>(&FinishAnimShakeFistCB),
        this);
}

void Self::FinishAnimShakeFistCB(
    CAnimBlendAssociation* /*association*/, void* data) {
    // Order in the target: m_pAnim cleared first, then finished
    // set. No null check on data (quirk, TERAMATI).
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
