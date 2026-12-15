// CTaskSimpleFall — see TaskSimpleFall.h. Bodies reimplemented
// from the arm64 disassembly at 0x644000..0x6446E8 and
// 0x64CCB0..0x64CD18 of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class header was not reused):
//   CPed: +0x20 clump, +0x150 ptr gating StartAnim, +0x54C
//     int32 state (0x3F special-cased), +0x584 flags uint64
//     (bit 0, bit 1, bit 36, bit 51 and the sign bit read;
//     +0x58C is its high half, bit 20 there set by ProcessPed
//     and bit 6 there read), +0x698 int32 (bit 3 set), +0x6AC
//     float compared against 1.0 in MakeAbortable.
//   CAnimBlendAssociation: +0x28 hierarchy ptr (total-time
//     float at +0x18 inside it), +0x30 blend amount, +0x34
//     blend delta, +0x38 current time, +0x3C speed, +0x40
//     time step, +0x44 anim id int16, +0x46 flags uint16
//     (byte +0x47 is its high byte).
//   CEvent: vtable slot 2 (types 9/66/93) and slot 3 (type
//     71) in MakeAbortable; type names BELUM TERBUKTI.
//   CPad: +0x110 uint16 read in ProcessPed (name BELUM
//     TERBUKTI).

#include "TaskSimpleFall.h"

#include <cstddef>

namespace {

template <typename T>
T& At(void* p, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}
template <typename T>
const T& At(const void* p, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtGetFirstAssociation(void* clump, uint32 flags)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");

extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");
} // extern "C"

void* Clump(CPed* ped) { return At<void*>(ped, 0x20); }

// Event type virtuals, called exactly as often as the original
// calls them (quirk, TERAMATI).
int32 EventSlot(const CEvent* event, int32 slot) {
    using Fn = int32 (*)(const CEvent*);
    void* const* vtable = *reinterpret_cast<void* const* const*>(event);
    return reinterpret_cast<Fn>(vtable[slot])(event);
}

using Self = CTaskSimpleFall;

} // namespace

const float Self::ms_fFallingLoopStart = 0.0f;
const float Self::ms_fFallingLoopEnd = 0.667f;

Self::CTaskSimpleFall(AnimationId animID, AssocGroupId animGroup,
                      uint32 pauseLength)
    : m_bIsFinished(false), m_animID(animID), m_animGroup(animGroup),
      m_pAnim(nullptr), m_nPauseLength(pauseLength),
      m_nPauseCountdown(pauseLength) {
    // m_pad11 / m_pad1C stay untouched (quirk, TERAMATI).
}

Self::~CTaskSimpleFall() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, &ExtDefaultAnimCB, nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    return new Self(m_animID, m_animGroup, m_nPauseLength);
}

int32 Self::GetTaskType() const { return 207; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    void* fallAnim = ExtGetAssociation(Clump(ped), 0x7D);
    if (!fallAnim)
        fallAnim = ExtGetAssociation(Clump(ped), 0x7C);
    if (priority == 2) {
        void* anim = ExtGetAssociation(Clump(ped),
                                       static_cast<uint32>(m_animID));
        if (anim)
            At<float>(anim, 0x34) = -1000.0f;
        if (fallAnim)
            At<float>(fallAnim, 0x34) = -1000.0f;
        // m_pAnim and its callback are left alone (quirk).
        m_bIsFinished = true;
        m_nPauseCountdown = 0;
        return true;
    }
    if (priority != 1 || !event)
        return false;
    bool abortable =
        (EventSlot(event, 2) == 9 && At<float>(ped, 0x6AC) < 1.0f) ||
        EventSlot(event, 2) == 66 || EventSlot(event, 3) == 71 ||
        EventSlot(event, 2) == 93;
    if (!abortable)
        return false;
    float delta =
        (EventSlot(event, 2) == 66 || EventSlot(event, 2) == 93)
            ? -8.0f
            : -2.0f;
    if (fallAnim)
        At<float>(fallAnim, 0x34) = delta;
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = delta;
        ExtSetFinishCallback(m_pAnim, &ExtDefaultAnimCB, nullptr);
    }
    m_pAnim = nullptr;
    m_bIsFinished = true;
    m_nPauseCountdown = 0;
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    At<uint32>(ped, 0x698) |= 0x8;
    At<uint64>(ped, 0x58C) |= 0x100000;
    bool finished = m_bIsFinished;
    uint64 flags = At<uint64>(ped, 0x584);
    if (finished && (flags & ((uint64(8) << 48) | 1)) != 0) {
        // Pause countdown: unsigned compare, so a countdown at
        // or below one frame's decrement expires (TERAMATI).
        uint32 decrement =
            static_cast<uint32>(timeStep / 50.0f * 1000.0f);
        if (m_nPauseCountdown <= decrement) {
            m_nPauseCountdown = 0;
            return true;
        }
        m_nPauseCountdown -= decrement;
        if (m_nPauseCountdown <= 500)
            return false;
        if (!ExtIsPlayer(ped))
            return false;
        if (At<uint8>(ped, 0x58C) & 0x40)
            return false;
        if (At<int32>(ped, 0x54C) == 0x3F)
            return false;
        if (!ExtGetPadFromPlayer(ped))
            return false;
        void* pad = ExtGetPadFromPlayer(ped); // called twice
        if (At<uint16>(pad, 0x110) != 0)
            return false;
        // Wraps if decrement > 500 (quirk, TERAMATI).
        m_nPauseCountdown = 500 - decrement;
        return false;
    }
    if (!m_pAnim && !finished)
        StartAnim(ped); // return value ignored
    ProcessFall(ped);
    return false;
}

bool Self::StartAnim(CPed* ped) {
    if (At<void*>(ped, 0x150))
        return false;
    if (m_animID == static_cast<AnimationId>(0xBF)) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtGetAssociation(Clump(ped), 0x69));
        if (!m_pAnim)
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtGetAssociation(Clump(ped), 0x6A));
        if (!m_pAnim)
            return true; // no anim, still true (quirk)
    } else {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtGetAssociation(Clump(ped),
                              static_cast<uint32>(m_animID)));
        if (m_pAnim) {
            ExtSetCurrentTime(m_pAnim, 0.0f);
            At<float>(m_pAnim, 0x30) = 0.0f;
            At<float>(m_pAnim, 0x34) = 8.0f;
            At<uint16>(m_pAnim, 0x46) |= 5;
            At<uint16>(m_pAnim, 0x46) &= static_cast<uint16>(~8);
        } else {
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(Clump(ped), m_animGroup, m_animID,
                                  8.0f));
            // Blend result dereferenced unchecked (quirk).
            At<uint16>(m_pAnim, 0x46) |= 4;
            At<uint16>(m_pAnim, 0x46) &= static_cast<uint16>(~8);
            ExtSetFinishCallback(m_pAnim, &Self::FinishAnimFallCB,
                                 this);
            if (m_animID == static_cast<AnimationId>(0x6A))
                ExtSetCurrentTime(m_pAnim, 0.4f);
            return true;
        }
    }
    ExtSetFinishCallback(m_pAnim, &Self::FinishAnimFallCB, this);
    return true;
}

void Self::ProcessFall(CPed* ped) {
    // `this` is never read (TERAMATI).
    bool isPlayer = ExtIsPlayer(ped);
    uint64 flags = At<uint64>(ped, 0x584);
    bool highFlag = ((flags >> 36) & 1) != 0 ||
                    static_cast<int64>(flags) < 0;
    void* anim = nullptr;
    if (isPlayer && !(flags & 1) && highFlag) {
        void* first = ExtGetFirstAssociation(Clump(ped), 0x10);
        if (first &&
            (At<int16>(first, 0x44) & ~1) == 0x7C) {
            anim = first;
        } else {
            anim = ExtGetAssociation(Clump(ped), 0x7C);
            if (!anim)
                anim = ExtGetAssociation(Clump(ped), 0x7D);
            if (!anim) {
                if (!first)
                    return;
                float total = At<float>(At<void*>(first, 0x28), 0x18);
                if (At<float>(first, 0x38) <= total * 0.8f)
                    return;
                // Tail call in the original; result discarded.
                ExtBlendAnimation(
                    Clump(ped), 0,
                    (At<uint8>(first, 0x47) & 0x8) ? 0x7D : 0x7C,
                    8.0f);
                return;
            }
        }
        // Falling-loop restart (literal 0.667f, see header).
        if (At<float>(anim, 0x30) <= 0.3f)
            return;
        if (At<float>(anim, 0x34) < 0.0f)
            return;
        if (At<float>(anim, 0x38) <= 0.667f)
            return;
        if (At<float>(anim, 0x38) - At<float>(anim, 0x40) <= 0.667f)
            return;
        ExtSetCurrentTime(anim, 0.0f);
        At<uint16>(anim, 0x46) |= 1;
        return;
    }
    if (flags & 2)
        return;
    if (!(flags & 1))
        return;
    if (!highFlag)
        return;
    void* fallAnim = ExtGetAssociation(Clump(ped), 0x7C);
    if (!fallAnim)
        fallAnim = ExtGetAssociation(Clump(ped), 0x7D);
    if (!fallAnim) {
        void* first = ExtGetFirstAssociation(Clump(ped), 0x10);
        if (!first || (At<uint8>(first, 0x46) & 1))
            return;
        At<uint64>(ped, 0x584) &= ~(uint64(1) << 36);
        return;
    }
    At<uint64>(ped, 0x584) &= ~(uint64(1) << 36);
    At<float>(fallAnim, 0x3C) = 3.0f;
}

void Self::FinishAnimFallCB(CAnimBlendAssociation* /*anim*/,
                            void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
