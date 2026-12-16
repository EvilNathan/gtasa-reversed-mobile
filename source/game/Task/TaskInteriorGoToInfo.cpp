#include "TaskInteriorGoToInfo.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - InteriorInfo_t: +0x04 pos (3 floats), +0x10 dir (only
//   dir.x/dir.y read) (canonical Core/Interior.h).
// - Interior_c: +0x418 m_doorAddr (CNodeAddress: Region low
//   16 bits, Index high 16 bits).
// - CPed: +0x08 pos fallback / +0x14 heading fallback when
//   +0x18 matrix ptr is null (pos at matrix+0x30), +0x6C4
//   and +0x6C8 heading copies (names BELUM TERBUKTI).
// - ThePaths: pNodes[region] at +0x1008 (Core/PathFind.h);
//   CPathNode coors int16 at +0x10, stride 0x28, * 0.125f.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtFollowNodeRouteCtor(void* self, int32 moveState,
                            const CVector& target,
                            float targetRadius,
                            float slowDownDistance,
                            float followNodeThresholdHeightChange,
                            bool keepNodesHeadingAwayFromTarget,
                            int32 time, bool useBlending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVector"
        "fffbib");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float targetRadius,
                      bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void ExtAchieveHeadingCtor(void* self, float heading,
                           float headingChangeRateFrac,
                           float headingTolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void* ExtGetPedsInterior(void* manager, void* ped)
    asm("_ZN17InteriorManager_c15GetPedsInteriorEP4CPed");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtSetRotateZOnly(void* matrix, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");

extern char interiorMan asm("g_interiorMan");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE"); // 0x760A14, 0.5
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE"); // 0x760A18, 0.2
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

using Self = CTaskInteriorGoToInfo;

// info->pos at +0x04 (TERAMATI).
CVector InfoPos(const InteriorInfo_t* info) {
    return CVector(At<float>(info, 0x4), At<float>(info, 0x8),
                   At<float>(info, 0xC));
}

// LimitRadianAngle(GetRadianAngleBetweenPoints(dir.x, dir.y,
// 0, 0)) with dir at info+0x10 (TERAMATI).
float InfoHeading(const InteriorInfo_t* info) {
    return ExtLimitRadianAngle(ExtGetRadianAngleBetweenPoints(
        At<float>(info, 0x10), At<float>(info, 0x14), 0.0f,
        0.0f));
}

// FollowNodeRoute(4, target, 0.2f, ms_fSlowDownDistance,
// ms_fFollowNodeThresholdHeightChange, false, -1, true),
// alloc 0x78 (TERAMATI; 0.2f is the literal at 0x7109C0).
CTask* MakeFollowNodeRoute(const CVector& target) {
    void* task = ExtTaskNew(0x78);
    ExtFollowNodeRouteCtor(
        task, 4, target, 0.2f,
        CTaskComplexFollowNodeRoute::ms_fSlowDownDistance,
        CTaskComplexFollowNodeRoute::
            ms_fFollowNodeThresholdHeightChange,
        false, -1, true);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskInteriorGoToInfo(InteriorInfo_t* pInteriorInfo,
                            Interior_c* pInterior,
                            uint8 doInstantly)
    : m_pInteriorInfo(pInteriorInfo), m_pInterior(pInterior),
      m_doInstantly(doInstantly) {
    // m_pad29 stays untouched (quirk, TERAMATI).
}

Self::~CTaskInteriorGoToInfo() = default;

CTask* Self::Clone() const {
    return new Self(m_pInteriorInfo, m_pInterior, m_doInstantly);
}

int32 Self::GetTaskType() const { return 1401; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pInteriorInfo)
        return nullptr;
    // m_pSubTask/ped dereferenced with no null check, and
    // GetTaskType is called a second time when the first
    // result is not 906 (quirks, TERAMATI).
    if (m_pSubTask->GetTaskType() != 906 &&
        m_pSubTask->GetTaskType() != 900)
        return nullptr;
    const void* pedPos = At<void*>(ped, 0x18);
    pedPos = pedPos ? static_cast<const uint8*>(pedPos) + 0x30
                    : static_cast<const uint8*>(
                          static_cast<void*>(ped)) +
                          0x8;
    const float dx = At<float>(pedPos, 0x0) -
                     At<float>(m_pInteriorInfo, 0x4);
    const float dy = At<float>(pedPos, 0x4) -
                     At<float>(m_pInteriorInfo, 0x8);
    // z is ignored: the original adds a literal 0.0f (quirk).
    const float distSq = dx * dx + dy * dy + 0.0f;
    if (distSq > 0.04f) // literal at 0x74ED24
        return MakeFollowNodeRoute(InfoPos(m_pInteriorInfo));
    const float heading = InfoHeading(m_pInteriorInfo);
    void* task = ExtTaskNew(0x20);
    ExtAchieveHeadingCtor(task, heading, headingChangeRateFrac,
                          headingTolerance);
    return static_cast<CTask*>(task);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pInteriorInfo)
        return nullptr;
    if (m_doInstantly) {
        // Teleport onto info->pos facing info->dir; no
        // subtask (TERAMATI).
        const CVector pos = InfoPos(m_pInteriorInfo);
        if (void* matrix = At<void*>(ped, 0x18)) {
            At<float>(matrix, 0x30) = pos.x;
            At<float>(At<void*>(ped, 0x18), 0x34) = pos.y;
            At<float>(At<void*>(ped, 0x18), 0x38) = pos.z;
        } else {
            At<float>(ped, 0x8) = pos.x;
            At<float>(ped, 0xC) = pos.y;
            At<float>(ped, 0x10) = pos.z;
        }
        const float heading = InfoHeading(m_pInteriorInfo);
        At<float>(ped, 0x6C8) = heading;
        At<float>(ped, 0x6C4) = heading;
        if (void* matrix = At<void*>(ped, 0x18))
            ExtSetRotateZOnly(matrix, heading);
        else
            At<float>(ped, 0x14) = heading; // only here (quirk)
        return nullptr;
    }
    void* pedInterior = ExtGetPedsInterior(&interiorMan, ped);
    if (pedInterior == m_pInterior) {
        void* task = ExtTaskNew(0x38);
        ExtGoToPointCtor(task, 4, InfoPos(m_pInteriorInfo), 0.2f,
                         false, false);
        return static_cast<CTask*>(task);
    }
    // Route to m_pInterior's door node; m_pInterior is
    // dereferenced with no null check (quirk, TERAMATI).
    const uint32 doorAddr = At<uint32>(m_pInterior, 0x418);
    const void* nodes = At<void*>(
        &ThePaths, 0x1008 + (doorAddr & 0xFFFF) * sizeof(void*));
    const uint8* node = static_cast<const uint8*>(nodes) +
                        (doorAddr >> 16) * 0x28;
    const CVector target(At<int16>(node, 0x10) * 0.125f,
                         At<int16>(node, 0x12) * 0.125f,
                         At<int16>(node, 0x14) * 0.125f);
    CTask* task = MakeFollowNodeRoute(target);
    // m_startNode comes from the ped's current interior, not
    // m_pInterior (quirk, TERAMATI).
    At<uint32>(task, 0x34) = At<uint32>(pedInterior, 0x418);
    return task;
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    if (!m_pInteriorInfo)
        return nullptr;
    return m_pSubTask;
}
