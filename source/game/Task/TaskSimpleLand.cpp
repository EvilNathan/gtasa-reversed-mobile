// CTaskSimpleLand — see TaskSimpleLand.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x645D9C..0x6461BC and 0x64D2F8..0x64D43C of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed/CEntity: +0x14 heading fallback float, +0x18 matrix*
//     (float at +0x28 compared against 1.0; matrix axis name
//     INFERENSI), +0x20 clump, +0x74..0x7C three floats zeroed
//     on the first frame (name BELUM TERBUKTI), +0x550 int32
//     compared against 7 (name BELUM TERBUKTI), +0x584 flags
//     (uint64; bit 10 set on the first frame, cleared on
//     finish/abort), +0x6C4 float heading handed to
//     CMatrix::SetRotateZOnly / the +0x14 fallback.
//   CAnimBlendAssociation: +0x34 m_fBlendDelta, +0x38
//     m_fCurrentTime, +0x3C m_fSpeed, +0x40 m_fTimeStep,
//     +0x44 m_animId (int16), +0x46 m_bitsFlag (uint16; bit 2
//     set on abort).

#include "TaskSimpleLand.h"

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
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
bool ExtGetSprint(void* pad, int32 player)
    asm("_ZN4CPad9GetSprintEi");
float ExtGetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
void ExtSetRotateZOnly(void* matrix, float heading)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

void SaveInt32(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

} // namespace

// 0x645D9C. The flag byte's top five bits and bytes
// 0x1D..0x1F keep whatever the allocation contained (quirk,
// TERAMATI).
CTaskSimpleLand::CTaskSimpleLand(AnimationId animID)
    : m_pAnim(nullptr), m_animID(animID) {
    m_flags1C = static_cast<uint8>(
        (m_flags1C & 0xF8) | (animID == -1 ? 0x2 : 0) | 0x4);
}

// 0x645DF4. Only the finish callback is reset (TERAMATI).
CTaskSimpleLand::~CTaskSimpleLand() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
}

// 0x64D2F8. Only m_animID carries over (the original inlines
// the ctor, TERAMATI).
CTask* CTaskSimpleLand::Clone() const {
    return new CTaskSimpleLand(m_animID);
}

int32 CTaskSimpleLand::GetTaskType() const { return 242; }

// 0x645E8C.
bool CTaskSimpleLand::MakeAbortable(CPed* ped, int32 priority,
                                    const CEvent* /*event*/) {
    if (priority != 2)
        return false;
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -1000.0f;
        At<uint16>(m_pAnim, 0x46) |= 0x4;
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    At<uint64>(ped, 0x584) &= ~uint64(0x400);
    return true;
}

// 0x64D368. Saves the type (via the vtable, TERAMATI) and
// m_animID, each through a malloc'd copy.
void CTaskSimpleLand::Serialize() {
    SaveInt32(GetTaskType());
    if (GetTaskType() != 242) {
        ExtClassSerializeError(242, GetTaskType());
        return;
    }
    SaveInt32(m_animID);
}

// 0x646104.
void CTaskSimpleLand::FinishAnimLandCB(
    CAnimBlendAssociation* anim, void* data) {
    if (data) {
        CTaskSimpleLand* task =
            static_cast<CTaskSimpleLand*>(data);
        task->m_pAnim = nullptr;
        task->m_flags1C = static_cast<uint8>(task->m_flags1C | 0x1);
    }
    if (anim) {
        const int16 id = At<int16>(anim, 0x44);
        if (id == 0x77 || id == 10)
            At<float>(anim, 0x34) = -100.0f;
    }
}

// 0x64613C / 0x64617C. Identical apart from the threshold.
bool CTaskSimpleLand::RightFootLanded() {
    if (!m_pAnim)
        return false;
    const float time = At<float>(m_pAnim, 0x38);
    if (time < 0.1f)
        return false;
    return time - At<float>(m_pAnim, 0x40) < 0.1f;
}

bool CTaskSimpleLand::LeftFootLanded() {
    if (!m_pAnim)
        return false;
    const float time = At<float>(m_pAnim, 0x38);
    if (time < 0.2f)
        return false;
    return time - At<float>(m_pAnim, 0x40) < 0.2f;
}

// 0x645F24.
bool CTaskSimpleLand::ProcessPed(CPed* ped) {
    if (m_flags1C & 0x1) { // m_bIsFinished
        At<uint64>(ped, 0x584) &= ~uint64(0x400);
        if (m_flags1C & 0x2) // m_bDontPlayAnim
            return true;
        // Rewind associations 0/1/2; m_pAnim is overwritten by
        // each lookup before being nulled (quirk, TERAMATI).
        for (uint32 id = 0; id < 3; ++id) {
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtGetAssociation(At<void*>(ped, 0x20), id));
            if (m_pAnim)
                ExtSetCurrentTime(m_pAnim, 0.0f);
        }
        m_pAnim = nullptr;
        return true;
    }
    if (!(m_flags1C & 0x2) && !m_pAnim) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, m_animID,
                              100.0f));
        // No null check on the blend result (quirk, TERAMATI).
        ExtSetFinishCallback(m_pAnim, FinishAnimLandCB, this);
    }
    if (!(m_flags1C & 0x4)) // not m_bFirstTime
        return false;

    // First frame: snap the heading unless the matrix float at
    // +0x28 is exactly 1 and the ped floats at +0x74..0x7C are
    // all zero (TERAMATI; field names BELUM TERBUKTI).
    void* matrix = At<void*>(ped, 0x18);
    const bool settled =
        At<float>(matrix, 0x28) == 1.0f &&
        At<float>(ped, 0x74) == 0.0f &&
        At<float>(ped, 0x78) == 0.0f &&
        At<float>(ped, 0x7C) == 0.0f;
    if (!settled) {
        const float heading = At<float>(ped, 0x6C4);
        At<float>(ped, 0x74) = 0.0f;
        At<uint64>(ped, 0x78) = 0;
        if (matrix)
            ExtSetRotateZOnly(matrix, heading);
        else
            At<float>(ped, 0x14) = heading;
    }
    At<uint64>(ped, 0x584) |= 0x400;
    if (ExtIsPlayer(ped)) {
        void* pad = ExtGetPadFromPlayer(ped);
        if (At<int32>(ped, 0x550) == 7 && ExtGetSprint(pad, 0))
            // No null check on m_pAnim (quirk, TERAMATI).
            At<float>(m_pAnim, 0x3C) = 2.0f;
        if (m_animID != 10)
            At<float>(m_pAnim, 0x3C) *=
                ExtGetFatAndMuscleModifier(2);
    }
    const uint8 flags = m_flags1C;
    m_flags1C = static_cast<uint8>(flags & 0xFB);
    if (flags & 0x2) // m_bDontPlayAnim: finish immediately
        m_flags1C = static_cast<uint8>((flags & 0xFA) | 0x1);
    return false;
}
