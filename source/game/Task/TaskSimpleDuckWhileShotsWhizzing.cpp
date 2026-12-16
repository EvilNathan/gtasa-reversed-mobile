// CTaskSimpleDuckWhileShotsWhizzing — see
// TaskSimpleDuckWhileShotsWhizzing.h. Bodies reimplemented
// from the arm64 disassembly at 0x660978 (D1/D2, folded with
// the base destructor), 0x661598..0x661758 (ctor/D0/
// MakeAbortable/ProcessPed) and 0x662150..0x6622B4 (Clone/
// GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CPed: +0x20 clump, +0x584 flags (uint64; bit 26 =
//     ducking, cleared on the MakeAbortable event path).
//   CEvent: vtable slot 2 returns the event type (0x31
//     tested; no other slot or field is read here, unlike
//     the base class event path).

#include "TaskSimpleDuckWhileShotsWhizzing.h"

#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

constexpr uint64 kDuckFlag = uint64(1) << 26;

} // namespace

CTaskSimpleDuckWhileShotsWhizzing::
    CTaskSimpleDuckWhileShotsWhizzing(uint16 lengthOfDuck)
    : CTaskSimpleDuck(0, lengthOfDuck, -1) {
    // The original inlines the base ctor and its 8-byte store
    // at +0x28 also zeroes m_vecMoveCommand.x; the host base
    // ctor leaves .x indeterminate, so zero it here.
    m_vecMoveCommand.x = 0.0f;
}

// Empty: all cleanup is the base destructor's (the original
// D1/D2 is ICF-folded with CTaskSimpleDuck's at 0x660978).
CTaskSimpleDuckWhileShotsWhizzing::
    ~CTaskSimpleDuckWhileShotsWhizzing() = default;

CTask* CTaskSimpleDuckWhileShotsWhizzing::Clone() const {
    return new CTaskSimpleDuckWhileShotsWhizzing(m_nLengthOfDuck);
}

int32 CTaskSimpleDuckWhileShotsWhizzing::GetTaskType() const {
    return 311;
}

bool CTaskSimpleDuckWhileShotsWhizzing::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (priority == 2 || !event) {
        return CTaskSimpleDuck::MakeAbortable(ped, priority,
                                              event);
    }
    // Event type via vtable slot 2 (TERAMATI).
    using GetEventType = int32 (*)(const CEvent*);
    void* const* vtable = At<void* const*>(
        const_cast<CEvent*>(event), 0);
    if (reinterpret_cast<GetEventType>(vtable[2])(event) !=
        0x31) {
        return CTaskSimpleDuck::MakeAbortable(ped, priority,
                                              event);
    }
    // Quirk: no duck anim means false with nothing touched,
    // including the move anim and the ped duck flag.
    if (!m_pDuckAnim)
        return false;
    ExtSetFinishCallback(m_pDuckAnim, ExtDefaultAnimCB, nullptr);
    m_pDuckAnim = nullptr;
    if (m_pMoveAnim) {
        ExtSetFinishCallback(m_pMoveAnim, ExtDefaultAnimCB,
                             nullptr);
        m_pMoveAnim = nullptr;
    }
    At<uint64>(ped, 0x584) &= ~kDuckFlag;
    // m_bNeedToSetDuckFlag is deliberately not set (quirk).
    return true;
}

bool CTaskSimpleDuckWhileShotsWhizzing::ProcessPed(CPed* ped) {
    if (!m_pDuckAnim) {
        m_pDuckAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x8D,
                              4.0f));
        // Called even when the blend returned null (quirk).
        ExtSetDeleteCallback(
            m_pDuckAnim, &CTaskSimpleDuck::DeleteDuckAnimCB,
            this);
    }
    return CTaskSimpleDuck::ProcessPed(ped);
}

void CTaskSimpleDuckWhileShotsWhizzing::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 311) {
        ExtClassSerializeError(311, GetTaskType());
        return;
    }
    SaveValue<uint16>(m_nLengthOfDuck);
}
