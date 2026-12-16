#include "TaskInteriorLieInBed.h"

#include <cmath>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x08 position CVector (when no matrix), +0x14
//   heading copy (loop-anim path, no matrix), +0x18 matrix
//   ptr, +0x20 clump, +0x538 ptr to a struct whose +0x3E4
//   (uint16) / +0x3E6 (uint8) are written on finish/abort
//   paths (names BELUM TERBUKTI), +0x634/+0x638 move-speed
//   x/y (INFERENSI name), +0x6C4 heading, +0x6C8 desired
//   heading (names INFERENSI, as in the other task batches).
// - CMatrix: +0x00.. basis floats, +0x30 position CVector.
// - CAnimBlendAssociation: +0x34 blend delta float, +0x3C
//   float set to 3.0f on the get-up anim while aborting
//   (name BELUM TERBUKTI), +0x44 anim id int16.
// - InteriorInfo_t: pos +0x04, dir +0x10 (canonical header).

// Global scope, outside extern "C": returns CVector by value.
CVector ExtMatrixMulVec(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtSetFinishCallback(void* anim, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetDeleteCallback(void* anim, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtSetMoveState(void* ped, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
uint8 ExtAreAnimsLoaded(void* manager, int32 groupType)
    asm("_ZN17InteriorManager_c14AreAnimsLoadedEi");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void ExtSetRotateZOnly(void* matrix, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char interiorMan asm("g_interiorMan");
extern CVector bedLAnimOffset
    asm("_ZN13CCarEnterExit23ms_vecPedBedLAnimOffsetE");
extern CVector bedRAnimOffset
    asm("_ZN13CCarEnterExit23ms_vecPedBedRAnimOffsetE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskInteriorLieInBed;

constexpr int32 kAnimGroup = 0x54;

// ped+0x538 struct fields (names BELUM TERBUKTI): uint16 at
// +0x3E4 set to value, uint8 at +0x3E6 cleared. Neither the
// ped nor the struct pointer is null-checked (TERAMATI).
void WritePed538(CPed* ped, uint16 value) {
    void* s = At<void*>(ped, 0x538);
    At<uint16>(s, 0x3E4) = value;
    At<uint8>(s, 0x3E6) = 0;
}

// Inlined CTaskTimer::Start / IsOutOfTime (TERAMATI): Start
// leaves m_bIsStopped untouched; the out-of-time comparison
// is unsigned and a stopped timer restarts its start time.
void TimerStart(CTaskTimer& timer, int32 duration) {
    timer.m_bIsActive = 1;
    timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    timer.m_iDuration = duration;
}
bool TimerOutOfTime(CTaskTimer& timer) {
    const uint32 now = timeInMilliseconds;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = static_cast<int32>(now);
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <= now;
}

// Blend + finish callback; the blend result is not
// null-checked before SetFinishCallback (quirk, TERAMATI).
void BlendAndWatch(Self* self, CPed* ped, int32 animId,
                   float delta) {
    self->m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), kAnimGroup, animId,
                          delta));
    ExtSetFinishCallback(
        self->m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimCB), self);
}

} // namespace

Self::CTaskInteriorLieInBed(int32 duration,
                            InteriorInfo_t* pInteriorInfo,
                            uint8 rightHandSide, uint8 doInstantly)
    : m_duration(duration), m_pInteriorInfo(pInteriorInfo),
      m_doInstantly(doInstantly), m_pAnim(nullptr),
      m_prevAnimId(static_cast<AnimationId>(-1)),
      m_updatePedPos(0), m_taskFinished(0), m_taskAborting(0),
      m_animOffset(rightHandSide ? 0x154 : 0x151) {
    // CTaskTimer ctor inlined: start/duration/active/stopped
    // zeroed, the timer pad bytes stay untouched (TERAMATI).
    m_taskTimer.m_iStartTime = 0;
    m_taskTimer.m_iDuration = 0;
    m_taskTimer.m_bIsActive = 0;
    m_taskTimer.m_bIsStopped = 0;
    // m_rightHandSide (+0x20) and m_pad14/m_pad22/m_pad43
    // stay untouched (quirk, TERAMATI).
}

Self::~CTaskInteriorLieInBed() {
    if (m_pAnim)
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    // m_rightHandSide was never stored by the ctor, so this
    // reads back whatever byte the allocation contained and
    // the clone's m_animOffset follows from it (TERAMATI).
    return new Self(m_duration, m_pInteriorInfo, m_rightHandSide,
                    m_doInstantly);
}

int32 Self::GetTaskType() const { return 1406; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* /*event*/) {
    if (priority == 2) {
        if (m_pAnim) {
            At<float>(m_pAnim, 0x34) = -1000.0f;
            ExtSetDeleteCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            m_pAnim = nullptr;
        }
        WritePed538(ped, 1);
        return true;
    }
    m_taskAborting = 1;
    return false;
}

void Self::FinishAnimCB(CAnimBlendAssociation* anim, void* data) {
    Self* self = static_cast<Self*>(data);
    const int32 animId = At<int16>(anim, 0x44);
    self->m_prevAnimId = static_cast<AnimationId>(animId);
    if (animId == self->m_animOffset + 2) {
        At<float>(anim, 0x34) = -1000.0f;
        self->m_taskFinished = 1;
    }
    if (self->m_taskAborting &&
        static_cast<int32>(self->m_prevAnimId) ==
            self->m_animOffset) {
        At<float>(anim, 0x34) = -1000.0f;
        self->m_taskFinished = 1;
    }
    self->m_pAnim = nullptr;
}

bool Self::ProcessPed(CPed* ped) {
    const int32 curAnimId =
        m_pAnim ? At<int16>(m_pAnim, 0x44) : -1;
    ExtSetMoveState(ped, 1);

    if (m_taskFinished &&
        !ExtGetAssociation(At<void*>(ped, 0x20),
                           static_cast<uint32>(m_animOffset + 2))) {
        WritePed538(ped, 1);
        return true;
    }

    if (m_taskAborting) {
        if (!ExtAreAnimsLoaded(&interiorMan, 0)) {
            WritePed538(ped, 1);
            return true;
        }
        if (curAnimId == m_animOffset) {
            // m_pAnim dereferenced with no null check; the id
            // only reads m_animOffset when an anim was present
            // (or m_animOffset was set to -1 by hand).
            At<float>(m_pAnim, 0x34) = -8.0f;
            if (!m_pAnim)
                goto noAnim;
        } else if (curAnimId == m_animOffset + 1) {
            if (!m_updatePedPos) {
                ExtSetDeleteCallback(
                    m_pAnim,
                    reinterpret_cast<void*>(&ExtDefaultAnimCB),
                    nullptr);
                BlendAndWatch(this, ped, m_animOffset + 2,
                              1000.0f);
                m_updatePedPos = 1;
                return false;
            }
        } else if (curAnimId == m_animOffset + 2) {
            At<float>(m_pAnim, 0x3C) = 3.0f;
        }
    }

    if (!m_pAnim)
        goto noAnim;

    if (m_updatePedPos) {
        void* matrix = At<void*>(ped, 0x18);
        uint8* pos = matrix
                         ? static_cast<uint8*>(matrix) + 0x30
                         : static_cast<uint8*>(
                               static_cast<void*>(ped)) +
                               0x8;
        const float z = At<float>(pos, 0x8);
        float x, y;
        // 0x152/0x153 (left loop/get-up) use the L offset,
        // 0x155/0x156 (right loop/get-up) the R offset
        // (TERAMATI compares, independent of m_animOffset).
        if ((curAnimId | 1) == 0x153) {
            // Matrix passed through even when null (quirk).
            const CVector result =
                ExtMatrixMulVec(matrix, bedLAnimOffset);
            x = result.x;
            y = result.y;
        } else if (static_cast<uint32>(curAnimId - 0x155) <= 1) {
            const CVector result =
                ExtMatrixMulVec(matrix, bedRAnimOffset);
            x = result.x;
            y = result.y;
        } else {
            x = At<float>(pos, 0x0);
            y = At<float>(pos, 0x4);
        }
        void* matrix2 = At<void*>(ped, 0x18);
        uint8* pos2 = matrix2
                          ? static_cast<uint8*>(matrix2) + 0x30
                          : static_cast<uint8*>(
                                static_cast<void*>(ped)) +
                                0x8;
        At<float>(pos2, 0x0) = x;
        At<float>(pos2, 0x4) = y;
        At<float>(pos2, 0x8) = z;
        m_updatePedPos = 0;
        if (curAnimId == m_animOffset + 1) {
            const float heading = ExtLimitRadianAngle(
                At<float>(ped, 0x6C4) + 3.1415927410125732f);
            At<float>(ped, 0x6C8) = heading;
            At<float>(ped, 0x6C4) = heading;
            void* matrix3 = At<void*>(ped, 0x18);
            if (matrix3)
                ExtSetRotateZOnly(matrix3, heading);
            else
                At<float>(ped, 0x14) = heading;
        }
    }

    if (m_taskTimer.m_bIsActive && TimerOutOfTime(m_taskTimer)) {
        if (At<int16>(m_pAnim, 0x44) != m_animOffset + 2) {
            ExtSetDeleteCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            BlendAndWatch(this, ped, m_animOffset + 2, 1000.0f);
            m_updatePedPos = 1;
        }
    }

    // Final block: m_pAnim and the ped matrix are dereferenced
    // with no null check (quirk, TERAMATI).
    if (At<int16>(m_pAnim, 0x44) != m_animOffset)
        return false;
    {
        void* matrix = At<void*>(ped, 0x18);
        const uint8* pos =
            matrix ? static_cast<const uint8*>(matrix) + 0x30
                   : static_cast<const uint8*>(
                         static_cast<const void*>(ped)) +
                         0x8;
        float dx = At<float>(m_pInteriorInfo, 0x4) -
                   At<float>(const_cast<uint8*>(pos), 0x0);
        float dy = At<float>(m_pInteriorInfo, 0x8) -
                   At<float>(const_cast<uint8*>(pos), 0x4);
        float dz = At<float>(m_pInteriorInfo, 0xC) -
                   At<float>(const_cast<uint8*>(pos), 0x8);
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        const float inv = 1.0f / dist;
        const float capped = std::fmin(dist, 0.02f);
        dx = dx * inv * capped;
        dy = dy * inv * capped;
        dz = dz * inv * capped;
        // Basis transform exactly as ordered in the
        // disassembly: x' = m[2]*dz + (m[0]*dx + m[1]*dy),
        // y' = m[6]*dz + (m[4]*dx + m[5]*dy).
        const float* m = static_cast<const float*>(matrix);
        At<float>(ped, 0x634) = m[2] * dz + (m[0] * dx + m[1] * dy);
        At<float>(ped, 0x638) = m[6] * dz + (m[4] * dx + m[5] * dy);
        At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
            ExtGetRadianAngleBetweenPoints(
                At<float>(m_pInteriorInfo, 0x10),
                At<float>(m_pInteriorInfo, 0x14), 0.0f, 0.0f));
        return false;
    }

noAnim:
    // No-anim path; AreAnimsLoaded is checked again even when
    // the aborting path above already did (TERAMATI).
    if (!ExtAreAnimsLoaded(&interiorMan, 0))
        return false;
    {
        const int32 prev = static_cast<int32>(m_prevAnimId);
        if (prev == -1) {
            WritePed538(ped, 0);
            if (!m_doInstantly) {
                BlendAndWatch(this, ped, m_animOffset, 4.0f);
                return false;
            }
        } else if (prev != m_animOffset) {
            return false;
        }
        if (m_duration >= 0)
            TimerStart(m_taskTimer, m_duration);
        BlendAndWatch(this, ped, m_animOffset + 1, 1000.0f);
        m_updatePedPos = 1;
        return false;
    }
}
