#include "TaskSimpleFacial.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed: +0x20 clump
// pointer (field name INFERENSI). CAnimBlendAssociation raw
// fields: +0x34 float set to -1.0 to kill the blend, +0x3C
// float re-rolled while talking, +0x46 uint16 flags ORed
// with 4 when a talking association pre-empts this facial
// (field names INFERENSI).

namespace {

extern "C" {
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 animId,
                        float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

void* PedClump(CPed* ped) { return At<void*>(ped, 0x20); }

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

constexpr int32 kTalkingAnimId = 160;

} // namespace

using Self = CTaskSimpleFacial;

Self::CTaskSimpleFacial(int32 type, int32 duration)
    : m_type(type), m_duration(duration) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_timer.m_pad[0] = 0;
    m_timer.m_pad[1] = 0;
}

Self::~CTaskSimpleFacial() = default;

CTask* Self::Clone() const {
    return new Self(m_type, m_duration);
}

int32 Self::GetTaskType() const { return 303; }

AnimationId Self::GetAnimId(int32 type) {
    // Table at 0x760F10 (TERAMATI); unsigned range check, so
    // negative types also yield -1.
    static const int32 kAnimIds[9] = {154, 155, 156, 157, 156,
                                      157, -1,  160, 161};
    if (static_cast<uint32>(type) > 8)
        return static_cast<AnimationId>(-1);
    return static_cast<AnimationId>(kAnimIds[type]);
}

bool Self::MakeAbortable(CPed* ped, int32 /*priority*/,
                         const CEvent* /*event*/) {
    void* assoc = ExtGetAssociation(
        PedClump(ped),
        static_cast<uint32>(GetAnimId(m_type)));
    if (assoc)
        At<float>(assoc, 0x34) = -1.0f;
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    const int32 animId = GetAnimId(m_type);
    void* assoc = ExtGetAssociation(
        PedClump(ped), static_cast<uint32>(animId));
    if (ExtGetAssociation(PedClump(ped), kTalkingAnimId)) {
        if (animId != kTalkingAnimId) {
            // Talking pre-empts this facial: kill its blend
            // and set flag bit 2 (TERAMATI).
            if (assoc) {
                At<float>(assoc, 0x34) = -1.0f;
                At<uint16>(assoc, 0x46) |= 4;
            }
            return true;
        }
        // Talking facial: ~40% of frames re-roll the +0x3C
        // float; either way keep running (TERAMATI constants
        // 0x71354C / 0x738F6C / 0x70C0E0).
        const int32 roll = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 100.0f);
        if (roll > 39)
            return false;
        At<float>(assoc, 0x3C) =
            0.5f + static_cast<float>(std::rand()) *
                       4.656612873077393e-10f * 2.5f;
        return false;
    }
    if (m_timer.m_bIsActive) {
        if (!assoc)
            return true;
        const int32 now = timerMs;
        if (m_timer.m_bIsStopped) {
            // Stopped timer restarts from now, then the same
            // expiry check runs (quirk, TERAMATI).
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = now;
        }
        // Unsigned expiry: start+duration <= now (TERAMATI).
        if (static_cast<uint32>(m_timer.m_iStartTime) +
                static_cast<uint32>(m_timer.m_iDuration) <=
            static_cast<uint32>(now)) {
            At<float>(assoc, 0x34) = -1.0f;
            return true;
        }
        return false;
    }
    if (assoc)
        return true; // already playing, timer never started
    ExtBlendAnimation(PedClump(ped), 0, animId, 4.0f);
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timerMs;
    m_timer.m_iDuration = m_duration;
    return false;
}

void Self::Serialize() {
    // GetTaskType is called through the vtable each time and
    // checked against 202, not 303 (quirk, TERAMATI): a real
    // facial always errors here and saves nothing further.
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 202) {
        ExtClassSerializeError(202, GetTaskType());
        return;
    }
    SaveValue<int32>(m_type);
    SaveValue<int32>(m_duration);
}

CTask* Self::CreateTask() {
    // Load order is duration, then type (quirk, TERAMATI).
    const int32 duration = LoadValue<int32>();
    const int32 type = LoadValue<int32>();
    return new Self(type, duration);
}
