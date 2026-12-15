#include "TaskSimpleSlideToCoord.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Own fields
// are reached by raw offset (see the header conflict note):
// target pos +0x74, target heading +0x80, slide speed +0x84,
// flags +0x88, end time +0x8C. Raw ped offsets: +0x08
// position (no matrix), +0x18 matrix ptr (right +0x00,
// forward +0x10, position +0x30), +0x538 intelligence ptr
// (task ptr at +0x28 inside it, name INFERENSI), +0x634 /
// +0x638 slide components (names BELUM TERBUKTI), +0x6C4
// current heading and +0x6C8 desired heading (INFERENSI).

namespace {

extern "C" {
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");

extern int32 standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskSimpleSlideToCoord;

} // namespace

Self::CTaskSimpleSlideToCoord(const CVector& targetPos,
                              float targetHeading,
                              float slideSpeed)
    : CTaskSimpleRunNamedAnim() {
    // m_nEndTime (0x8C) is deliberately not written (quirk).
    At<CVector>(this, 0x74) = targetPos;
    At<float>(this, 0x80) = targetHeading;
    At<float>(this, 0x84) = slideSpeed;
    At<uint8>(this, 0x88) =
        static_cast<uint8>((At<uint8>(this, 0x88) & 0xFC) | 0x01);
}

Self::CTaskSimpleSlideToCoord(const CVector& targetPos,
                              float targetHeading,
                              float slideSpeed,
                              const char* animName,
                              const char* animGroupName,
                              int32 flags, float blendDelta,
                              bool runInSequence, int32 time)
    : CTaskSimpleRunNamedAnim(animName, animGroupName, flags,
                              blendDelta, time,
                              /*dontInterrupt=*/false,
                              runInSequence,
                              /*offsetAtEnd=*/false,
                              /*holdLastFrame=*/false) {
    At<CVector>(this, 0x74) = targetPos;
    At<float>(this, 0x80) = targetHeading;
    At<float>(this, 0x84) = slideSpeed;
    At<uint8>(this, 0x88) =
        static_cast<uint8>(At<uint8>(this, 0x88) | 0x03);
    At<int32>(this, 0x8C) = -1;
}

Self::~CTaskSimpleSlideToCoord() = default;

CTask* Self::Clone() const {
    const CVector targetPos = At<CVector>(this, 0x74);
    const float targetHeading = At<float>(this, 0x80);
    const float slideSpeed = At<float>(this, 0x84);
    if (At<uint8>(this, 0x88) & 0x02) {
        // dontInterrupt/offsetAtEnd/holdLastFrame are dropped
        // by the ctor's forced falses (quirk); only
        // runInSequence survives.
        return new Self(targetPos, targetHeading, slideSpeed,
                        m_animName, m_animGroupName, m_flags,
                        m_fBlendDelta, m_bRunInSequence != 0,
                        m_iTime);
    }
    // No-anim clone also leaves m_nEndTime unwritten (quirk).
    return new Self(targetPos, targetHeading, slideSpeed);
}

int32 Self::GetTaskType() const { return 934; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (!(At<uint8>(this, 0x88) & 0x02))
        return true;
    return CTaskSimpleAnim::MakeAbortable(ped, priority, event);
}

bool Self::ProcessPed(CPed* ped) {
    const bool animFinished =
        (At<uint8>(this, 0x88) & 0x02)
            ? CTaskSimpleRunNamedAnim::ProcessPed(ped)
            : true;
    const uint8 flags = At<uint8>(this, 0x88);

    if (At<int32>(this, 0x8C) == -1) {
        if (!(flags & 0x02))
            At<int32>(this, 0x8C) =
                static_cast<int32>(timerMs + 2000);
        else if (animFinished)
            At<int32>(this, 0x8C) =
                static_cast<int32>(timerMs + 500);
    }

    if (flags & 0x01) {
        // Stack stand-still task, result ignored (TERAMATI).
        // Size 0x28 INFERENSI (sibling headers).
        alignas(8) uint8 standStill[0x28];
        ExtStandStillCtor(standStill, standStillTime, false,
                          false, 8.0f);
        ExtStandStillProcessPed(standStill, ped);
        if (ExtIsPlayer(ped)) {
            // Vtable slot 7 (MakeAbortable) on the task at
            // intelligence+0x28, no null check (quirk).
            void* task = At<void*>(At<void*>(ped, 0x538), 0x28);
            using MakeAbortableFn =
                bool (*)(void*, CPed*, int32, const CEvent*);
            void** vtable = At<void**>(task, 0);
            reinterpret_cast<MakeAbortableFn>(vtable[7])(
                task, ped, 2, nullptr);
        }
        At<float>(ped, 0x6C8) = At<float>(this, 0x80);
        At<uint8>(this, 0x88) =
            static_cast<uint8>(At<uint8>(this, 0x88) & 0xFE);
        ExtStandStillDtor(standStill);
    }

    void* matrix = At<void*>(ped, 0x18);
    const CVector& pos =
        matrix ? At<CVector>(matrix, 0x30)
               : At<CVector>(ped, 0x08);
    const CVector& target = At<CVector>(this, 0x74);
    const float dx = target.x - pos.x;
    const float dy = target.y - pos.y;
    // z is excluded from the distance (the +0.0f is in the
    // original); threshold 0.0025f = 0.05^2.
    const float dist2 = (pos.y - target.y) * (pos.y - target.y) +
                        (pos.x - target.x) * (pos.x - target.x) +
                        0.0f;

    float slideRight = 0.0f;
    float slideForward = 0.0f;
    if (!(dist2 < 0.0025f)) {
        // Matrix is dereferenced even when null (quirk); the
        // position fallback above does not cover this.
        const float speed = At<float>(this, 0x84);
        const float dz = target.z - pos.z;
        const float sx = dx * speed;
        const float sy = dy * speed;
        const float sz = dz * speed;
        slideForward = std::fma(
            sz, At<float>(matrix, 0x18),
            std::fma(sx, At<float>(matrix, 0x10),
                     sy * At<float>(matrix, 0x14)));
        slideRight = std::fma(
            sz, At<float>(matrix, 0x08),
            std::fma(sx, At<float>(matrix, 0x00),
                     sy * At<float>(matrix, 0x04)));
    }
    At<float>(ped, 0x634) = slideRight;
    At<float>(ped, 0x638) = slideForward;

    // Unsigned expiry: -1 (unset) never expires (quirk).
    if (static_cast<uint32>(At<int32>(this, 0x8C)) < timerMs)
        return true;
    if (animFinished && dist2 < 0.0025f) {
        const float diff = ExtLimitRadianAngle(
            At<float>(ped, 0x6C4) - At<float>(ped, 0x6C8));
        if (std::fabs(diff) < 0.1f)
            return true;
    }
    return false;
}
