#include "TaskInteriorSitInChair.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x08 position CVector (when no matrix), +0x14
//   heading copy (no matrix), +0x18 matrix ptr, +0x20 clump,
//   +0x634/+0x638 move-speed x/y (INFERENSI name), +0x6C4
//   heading, +0x6C8 desired heading (names INFERENSI, as in
//   the other task batches).
// - CMatrix: +0x00.. basis floats, +0x30 position CVector.
// - CAnimBlendAssociation: +0x34 blend delta float, +0x3C
//   float set to 3.0f on the stand-up anim while aborting
//   (name BELUM TERBUKTI), +0x44 anim id int16.
// - InteriorInfo_t: pos +0x04, dir +0x10 (canonical header).

// Outside extern "C" and the anonymous namespace: CVector by
// value (asm labels still pin the original mangled names).
uint8 ExtFindClosestInteriorInfo(void* group, int32 type,
                                 CVector pos, float maxDist,
                                 InteriorInfo_t** info,
                                 Interior_c** interior, float* dist)
    asm("_ZN15InteriorGroup_c23FindClosestInteriorInfoEi7CVectorf"
        "PP14InteriorInfo_tPP10Interior_cPf");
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
void* ExtGetPedsInteriorGroup(void* manager, void* ped)
    asm("_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed");
uint8 ExtIsLooking(void* manager, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* manager, void* ped, int32 blendTime)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
// Argument names BELUM TERBUKTI; values TERAMATI at the call
// site (see ProcessPed tail).
void ExtLookAt(void* manager, const char* name, void* ped,
               void* entity, int32 a, int32 b, void* pos,
               uint8 c, float d, int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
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
extern char ikChainMan asm("g_ikChainMan");
extern CVector chairAnimOffset
    asm("_ZN13CCarEnterExit24ms_vecPedChairAnimOffsetE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskInteriorSitInChair;

constexpr int32 kAnimGroup = 0x54;
constexpr int32 kAnimSitDown = 0x157;
constexpr int32 kAnimStandUp = 0x158;
constexpr int32 kAnimLoop = 0x159;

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

} // namespace

Self::CTaskInteriorSitInChair(int32 duration,
                              InteriorInfo_t* pInteriorInfo,
                              uint8 doInstantly)
    : m_duration(duration), m_pInteriorInfo(pInteriorInfo),
      m_doInstantly(doInstantly), m_pAnim(nullptr),
      m_prevAnimId(static_cast<AnimationId>(-1)),
      m_updatePedPos(0), m_taskFinished(0), m_taskAborting(0) {
    // CTaskTimer ctor inlined: start/duration/active/stopped
    // zeroed, the timer pad bytes stay untouched (TERAMATI).
    m_taskTimer.m_iStartTime = 0;
    m_taskTimer.m_iDuration = 0;
    m_taskTimer.m_bIsActive = 0;
    m_taskTimer.m_bIsStopped = 0;
    // m_pad14/m_pad21/m_pad43 stay untouched (quirk, TERAMATI).
}

Self::~CTaskInteriorSitInChair() {
    if (m_pAnim)
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    return new Self(m_duration, m_pInteriorInfo, m_doInstantly);
}

int32 Self::GetTaskType() const { return 1407; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* /*event*/) {
    if (priority == 2) {
        if (ExtIsLooking(&ikChainMan, ped))
            ExtAbortLookAt(&ikChainMan, ped, 250);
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

bool Self::ProcessPed(CPed* ped) {
    const int32 curAnimId =
        m_pAnim ? At<int16>(m_pAnim, 0x44) : -1;
    ExtSetMoveState(ped, 1);

    // Finished and the stand-up association is gone: done, no
    // heading fix and no IK abort here (quirk, TERAMATI).
    if (m_taskFinished &&
        !ExtGetAssociation(At<void*>(ped, 0x20), kAnimStandUp))
        return true;

    if (m_taskAborting) {
        if (!ExtAreAnimsLoaded(&interiorMan, 0))
            return true;
        if (curAnimId == kAnimLoop) {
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
            At<float>(m_pAnim, 0x3C) = 3.0f;
        } else if (curAnimId == kAnimSitDown) {
            // m_pAnim dereferenced with no null check; the id
            // only reads 0x157 when an anim was present.
            At<float>(m_pAnim, 0x34) = -8.0f;
            if (!m_pAnim)
                goto noAnim;
            goto haveAnim;
        }
    }

    if (!m_pAnim)
        goto noAnim;

haveAnim:
    if (m_updatePedPos) {
        void* matrix = At<void*>(ped, 0x18);
        uint8* pos = matrix
                         ? static_cast<uint8*>(matrix) + 0x30
                         : static_cast<uint8*>(static_cast<void*>(ped)) +
                               0x8;
        const float z = At<float>(pos, 0x8);
        float x, y;
        if (curAnimId == kAnimStandUp) {
            // Matrix passed through even when null (quirk).
            const CVector result =
                ExtMatrixMulVec(matrix, chairAnimOffset);
            x = result.x;
            y = result.y;
        } else if (curAnimId == kAnimLoop) {
            const CVector result =
                ExtMatrixMulVec(matrix, chairAnimOffset);
            x = result.x;
            y = result.y;
            const float heading = ExtLimitRadianAngle(
                At<float>(ped, 0x6C4) + 3.1415927410125732f);
            At<float>(ped, 0x6C8) = heading;
            At<float>(ped, 0x6C4) = heading;
            if (void* m = At<void*>(ped, 0x18))
                ExtSetRotateZOnly(m, heading);
            else
                At<float>(ped, 0x14) = heading;
        } else {
            x = At<float>(pos, 0x0);
            y = At<float>(pos, 0x4);
        }
        // Destination matrix re-read per store, as in the
        // original (TERAMATI).
        if (void* m = At<void*>(ped, 0x18)) {
            At<float>(m, 0x30) = x;
            At<float>(At<void*>(ped, 0x18), 0x34) = y;
            At<float>(At<void*>(ped, 0x18), 0x38) = z;
        } else {
            At<float>(ped, 0x8) = x;
            At<float>(ped, 0xC) = y;
            At<float>(ped, 0x10) = z;
        }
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
    }

    // Sit-down steering block: m_pAnim, m_pInteriorInfo and
    // the ped matrix are dereferenced with no null check
    // (quirk, TERAMATI).
    if (At<uint16>(m_pAnim, 0x44) == kAnimSitDown) {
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
    }
    goto tail;

noAnim:
    // No-anim path; AreAnimsLoaded is checked again even when
    // the aborting path above already did (TERAMATI). Every
    // outcome falls into the IK tail below.
    if (ExtAreAnimsLoaded(&interiorMan, 0)) {
        const int32 prev = static_cast<int32>(m_prevAnimId);
        if (prev == kAnimSitDown ||
            (prev == -1 && m_doInstantly)) {
            if (m_duration >= 0)
                TimerStart(m_taskTimer, m_duration);
            BlendAndWatch(this, ped, kAnimLoop, 1000.0f);
            m_updatePedPos = 1;
        } else if (prev == -1) {
            BlendAndWatch(this, ped, kAnimSitDown, 4.0f);
        }
        // Any other prev id: nothing starts (TERAMATI).
    }

tail:
    if (m_pAnim && At<uint16>(m_pAnim, 0x44) == kAnimLoop) {
        // Seated: occasionally look at the closest interior
        // info (roll >= 981 of 1000, TERAMATI).
        if (ExtIsLooking(&ikChainMan, ped))
            return false;
        if (RandScaled(1000.0f) < 981)
            return false;
        void* group = ExtGetPedsInteriorGroup(&interiorMan, ped);
        if (!group)
            return false;
        void* matrix = At<void*>(ped, 0x18);
        const uint8* pos =
            matrix ? static_cast<const uint8*>(matrix) + 0x30
                   : static_cast<const uint8*>(
                         static_cast<const void*>(ped)) +
                         0x8;
        const CVector pedPos{At<float>(const_cast<uint8*>(pos), 0x0),
                             At<float>(const_cast<uint8*>(pos), 0x4),
                             At<float>(const_cast<uint8*>(pos), 0x8)};
        InteriorInfo_t* info = nullptr;
        Interior_c* interior = nullptr;
        float foundDist;
        // Return value ignored; only info is checked (quirk).
        ExtFindClosestInteriorInfo(group, 0, pedPos, 10.0f, &info,
                                   &interior, &foundDist);
        if (!info)
            return false;
        const int32 lookDuration = RandScaled(10000.0f) + 10000;
        ExtLookAt(&ikChainMan, "TaskSitInChair", ped, nullptr,
                  lookDuration, -1,
                  static_cast<uint8*>(static_cast<void*>(info)) + 0x4,
                  0, 0.25f, 500, 3, 0);
        return false;
    }
    if (ExtIsLooking(&ikChainMan, ped))
        ExtAbortLookAt(&ikChainMan, ped, 250);
    return false;
}
