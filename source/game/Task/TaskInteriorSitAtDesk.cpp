#include "TaskInteriorSitAtDesk.h"

#include <cmath>
#include <initializer_list>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x08 position CVector (when no matrix), +0x14
//   heading copy (finished path, no matrix), +0x18 matrix ptr,
//   +0x20 clump, +0x634/+0x638 move-speed x/y (INFERENSI name),
//   +0x6C4 heading, +0x6C8 desired heading (names INFERENSI,
//   as in the other task batches).
// - CMatrix: +0x00.. basis floats, +0x30 position CVector.
// - CAnimBlendAssociation: +0x34 blend delta float, +0x3C
//   float set to 2.0f on the stand-up anim while aborting
//   (name BELUM TERBUKTI), +0x44 anim id int16.
// - InteriorInfo_t: pos +0x04, dir +0x10 (canonical header).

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
CVector ExtMatrixMulVec(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char interiorMan asm("g_interiorMan");
extern CVector deskAnimOffset
    asm("_ZN13CCarEnterExit23ms_vecPedDeskAnimOffsetE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskInteriorSitAtDesk;

constexpr int32 kAnimGroup = 0x55;
constexpr int32 kAnimSitDown = 0x148;
constexpr int32 kAnimStandUp = 0x149;

// (rand() & 0xFFFF) * 2^-16 * scale, truncated (TERAMATI
// constants 1.52587890625e-05f and the scale at each site).
int32 RandScaled(float scale) {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * scale);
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

// One-off selection shared by StartRandomOneOffAnim and its
// inlined copy in ProcessPed (TERAMATI thresholds).
int32 RollOneOffAnimId() {
    const int32 roll = RandScaled(100.0f);
    if (roll > 60)
        return 0x14F;
    if (roll > 35)
        return 0x14E;
    return roll > 10 ? 0x150 : 0x14D;
}

} // namespace

Self::CTaskInteriorSitAtDesk(int32 duration,
                             InteriorInfo_t* pInteriorInfo,
                             uint8 doInstantly)
    : m_duration(duration), m_pInteriorInfo(pInteriorInfo),
      m_doInstantly(doInstantly), m_pAnim(nullptr),
      m_prevAnimId(static_cast<AnimationId>(-1)),
      m_updatePedPos(0), m_taskFinished(0), m_taskAborting(0) {
    // CTaskTimer ctors inlined: start/duration/active/stopped
    // zeroed, the timer pad bytes stay untouched (TERAMATI).
    for (CTaskTimer* timer : {&m_taskTimer, &m_animTimer}) {
        timer->m_iStartTime = 0;
        timer->m_iDuration = 0;
        timer->m_bIsActive = 0;
        timer->m_bIsStopped = 0;
    }
    // m_pad14/m_pad21/m_pad4F stay untouched (quirk, TERAMATI).
}

Self::~CTaskInteriorSitAtDesk() {
    if (m_pAnim)
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    return new Self(m_duration, m_pInteriorInfo, m_doInstantly);
}

int32 Self::GetTaskType() const { return 1408; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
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
        return true;
    }
    m_taskAborting = 1;
    return false;
}

void Self::FinishAnimCB(CAnimBlendAssociation* anim, void* data) {
    Self* self = static_cast<Self*>(data);
    const int32 animId = At<int16>(anim, 0x44);
    self->m_prevAnimId = static_cast<AnimationId>(animId);
    if (animId == kAnimStandUp) {
        At<float>(anim, 0x34) = -1000.0f;
        self->m_taskFinished = 1;
    }
    if (self->m_taskAborting &&
        static_cast<int32>(self->m_prevAnimId) == kAnimSitDown) {
        At<float>(anim, 0x34) = -1000.0f;
        self->m_taskFinished = 1;
    }
    self->m_pAnim = nullptr;
}

void Self::StartRandomLoopAnim(CPed* ped, float blendDelta) {
    if (m_pAnim)
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    const int32 roll = RandScaled(100.0f);
    int32 animId;
    int32 duration;
    if (roll < 41) {
        duration = RandScaled(3000.0f) + 2000;
        animId = roll > 10 ? 0x14A : 0x14C;
    } else {
        duration = RandScaled(5000.0f) + 7000;
        animId = 0x14B;
    }
    BlendAndWatch(this, ped, animId, blendDelta);
    TimerStart(m_animTimer, duration);
}

void Self::StartRandomOneOffAnim(CPed* ped) {
    if (m_pAnim)
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    BlendAndWatch(this, ped, RollOneOffAnimId(), 4.0f);
}

bool Self::ProcessPed(CPed* ped) {
    const int32 curAnimId =
        m_pAnim ? At<int16>(m_pAnim, 0x44) : -1;
    ExtSetMoveState(ped, 1);

    if (m_taskFinished &&
        !ExtGetAssociation(At<void*>(ped, 0x20), kAnimStandUp)) {
        const float heading = ExtLimitRadianAngle(
            At<float>(ped, 0x6C4) + 3.1415927410125732f);
        At<float>(ped, 0x6C8) = heading;
        At<float>(ped, 0x6C4) = heading;
        void* matrix = At<void*>(ped, 0x18);
        if (matrix)
            ExtSetRotateZOnly(matrix, heading);
        else
            At<float>(ped, 0x14) = heading;
        return true;
    }

    if (m_taskAborting) {
        if (!ExtAreAnimsLoaded(&interiorMan, 2))
            return true;
        if (curAnimId == kAnimSitDown) {
            // m_pAnim dereferenced with no null check; the id
            // only reads 0x148 when an anim was present.
            At<float>(m_pAnim, 0x34) = -8.0f;
        } else if (static_cast<uint32>(curAnimId - 0x14A) <= 6) {
            if (!m_updatePedPos) {
                ExtSetDeleteCallback(
                    m_pAnim,
                    reinterpret_cast<void*>(&ExtDefaultAnimCB),
                    nullptr);
                BlendAndWatch(this, ped, kAnimStandUp, 1000.0f);
                m_updatePedPos = 1;
                return false;
            }
        } else if (curAnimId == kAnimStandUp) {
            At<float>(m_pAnim, 0x3C) = 2.0f;
        }
    }

    if (!m_pAnim) {
        // No-anim path; AreAnimsLoaded is checked again even
        // when the aborting path above already did (TERAMATI).
        if (!ExtAreAnimsLoaded(&interiorMan, 2))
            return false;
        const int32 prev = static_cast<int32>(m_prevAnimId);
        if (prev != kAnimSitDown && prev != -1) {
            if (static_cast<uint32>(prev - 0x14D) <= 3)
                StartRandomLoopAnim(ped, 4.0f);
            return false;
        }
        if (prev == -1 && !m_doInstantly) {
            BlendAndWatch(this, ped, kAnimSitDown, 4.0f);
            return false;
        }
        if (m_duration >= 0)
            TimerStart(m_taskTimer, m_duration);
        StartRandomLoopAnim(ped, 1000.0f);
        m_updatePedPos = 1;
        return false;
    }

    if (m_updatePedPos) {
        void* matrix = At<void*>(ped, 0x18);
        uint8* pos = matrix
                         ? static_cast<uint8*>(matrix) + 0x30
                         : static_cast<uint8*>(static_cast<void*>(ped)) +
                               0x8;
        const float z = At<float>(pos, 0x8);
        float x, y;
        if (static_cast<uint32>(curAnimId - 0x14A) <= 2) {
            // Matrix passed through even when null (quirk).
            const CVector result =
                ExtMatrixMulVec(matrix, deskAnimOffset);
            x = result.x;
            y = result.y;
        } else if (curAnimId == kAnimStandUp) {
            const CVector neg{-deskAnimOffset.x, -deskAnimOffset.y,
                              -deskAnimOffset.z};
            const CVector result = ExtMatrixMulVec(matrix, neg);
            x = result.x;
            y = result.y;
        } else {
            x = At<float>(pos, 0x0);
            y = At<float>(pos, 0x4);
        }
        At<float>(pos, 0x0) = x;
        At<float>(pos, 0x4) = y;
        At<float>(pos, 0x8) = z;
        m_updatePedPos = 0;
    }

    if (m_taskTimer.m_bIsActive && TimerOutOfTime(m_taskTimer)) {
        if (At<uint16>(m_pAnim, 0x44) != kAnimStandUp) {
            ExtSetDeleteCallback(
                m_pAnim,
                reinterpret_cast<void*>(&ExtDefaultAnimCB),
                nullptr);
            BlendAndWatch(this, ped, kAnimStandUp, 1000.0f);
            m_updatePedPos = 1;
        }
    } else if (m_animTimer.m_bIsActive &&
               TimerOutOfTime(m_animTimer)) {
        m_animTimer.m_bIsActive = 0;
        if (std::rand() & 1) {
            // StartRandomOneOffAnim inlined here (TERAMATI).
            if (m_pAnim)
                ExtSetDeleteCallback(
                    m_pAnim,
                    reinterpret_cast<void*>(&ExtDefaultAnimCB),
                    nullptr);
            BlendAndWatch(this, ped, RollOneOffAnimId(), 4.0f);
        } else {
            StartRandomLoopAnim(ped, 4.0f);
        }
    }

    // Final block: m_pAnim and the ped matrix are dereferenced
    // with no null check (quirk, TERAMATI).
    if (At<uint16>(m_pAnim, 0x44) != kAnimSitDown)
        return false;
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
    // Basis transform exactly as ordered in the disassembly:
    // x' = m[2]*dz + (m[0]*dx + m[1]*dy),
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
