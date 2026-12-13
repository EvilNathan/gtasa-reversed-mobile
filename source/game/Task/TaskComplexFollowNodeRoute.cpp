#include "TaskComplexFollowNodeRoute.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x18 matrix ptr (position at matrix+0x30, else ped+0x08),
// +0x538 intelligence ptr (float radius at +0x178, name BELUM
// TERBUKTI), +0x585 bit0 in vehicle, +0x591 bit7 (name BELUM
// TERBUKTI; skips the wander-path check), +0x708 vehicle ptr.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtPointRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void ExtPointRouteDelete(void* ptr) asm("_ZN11CPointRoutedlEPv");
void* ExtNodeRouteNew(std::size_t size) asm("_ZN10CNodeRoutenwEm");
void ExtNodeRouteDelete(void* ptr) asm("_ZN10CNodeRoutedlEPv");
bool ExtIsTemporaryEvent(const void* event)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
bool ExtIsEntityBlockingTarget(void* entity, const CVector& target,
                               float radius)
    asm("_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntityRK7CVectorf");
int32 ExtIsWanderPathClear(const CVector& from, const CVector& to,
                           float heightChange, int32 mode)
    asm("_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi");
float ExtFindGroundZ(float x, float y, float z, bool* found,
                     void** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
void* ExtGetPedsInteriorGroup(void* mgr, void* ped)
    asm("_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed");
void* ExtGetPedsInterior(void* mgr, void* ped)
    asm("_ZN17InteriorManager_c15GetPedsInteriorEP4CPed");
void* ExtGetVectorsInterior(void* mgr, CVector* vec)
    asm("_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtGoToPointFineCtor(void* self, float ratio, CVector point,
                          float radius, void* entity)
    asm("_ZN24CTaskSimpleGoToPointFineC1Ef7CVectorfP7CEntity");
float ExtBaseRatio(int32 moveState)
    asm("_ZN24CTaskSimpleGoToPointFine9BaseRatioE10eMoveState");
void ExtSetMoveRatio(void* self, float ratio)
    asm("_ZN24CTaskSimpleGoToPointFine12SetMoveRatioEf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char interiorMan[] asm("g_interiorMan");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
extern char vtGoToPointAndStandStill[]
    asm("_ZTV34CTaskComplexGoToPointAndStandStill")
    __attribute__((weak));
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

const CVector& PedPosPtr(const CPed* ped) {
    void* matrix = At<void*>(ped, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(ped) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}
float PedRadius(const CPed* ped) {
    return At<float>(At<void*>(ped, 0x538), 0x178);
}
float Dist(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
float Clamp01(float v) {
    // NaN -> 1 (quirk of the original compares, TERAMATI).
    if (v < 0.0f)
        return 0.0f;
    if (v <= 1.0f)
        return v;
    return 1.0f;
}

// CPathNode array for a region, raw offset so an out-of-range
// region reads where the original read (quirk).
void* RegionNodes(uint16 region) {
    return At<void*>(&ThePaths, 0x1008 + region * sizeof(void*));
}
CVector NodeCoors(void* nodes, uint16 index) {
    const uint8* node =
        static_cast<const uint8*>(nodes) + index * 0x28;
    return CVector(At<int16>(node, 0x10) * 0.125f,
                   At<int16>(node, 0x12) * 0.125f,
                   At<int16>(node, 0x14) * 0.125f);
}

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}
int32 SubTaskType(const CTask* task) {
    return VCall<int32>(task, 5); // GetTaskType, no null check
}
// CPed vtable slot 15 (name BELUM TERBUKTI): called with
// (0, target) when a stand-still subtask is created/times out.
void PedSlot15(CPed* ped, const CVector& target) {
    VCall<void>(ped, 15, 0, target.x, target.y, target.z);
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 0, false, false, 8.0f);
    return static_cast<CTask*>(task);
}
CTask* MakeGoToPoint(int32 moveState, const CVector& point) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtGoTo + 0x10;
    At<int32>(task, 0x10) = moveState;
    At<CVector>(task, 0x14) = point;
    At<float>(task, 0x20) = 0.5f;
    // Flag bytes keep their high bits from the allocation.
    At<uint8>(task, 0x24) &= 0xC0;
    At<uint8>(task, 0x25) &= 0xE0;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    return static_cast<CTask*>(task);
}
CTask* MakeGoToPointFine(int32 moveState, const CVector& point) {
    void* task = ExtTaskNew(0x30);
    ExtGoToPointFineCtor(task, ExtBaseRatio(moveState), point,
                         0.5f, nullptr);
    return static_cast<CTask*>(task);
}

// Inlined CTaskTimer::IsOutOfTime (TERAMATI): a stopped timer
// resumes from now; the deadline compare is unsigned.
bool TimerOutOfTime(CTaskTimer& timer) {
    if (!timer.m_bIsActive)
        return false;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = timerMs;
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <=
           static_cast<uint32>(timerMs);
}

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

} // namespace

const float CTaskComplexFollowNodeRoute::ms_fTargetRadius = 0.5f;
const float CTaskComplexFollowNodeRoute::ms_fSlowDownDistance =
    3.0f;
const float CTaskComplexFollowNodeRoute::
    ms_fFollowNodeThresholdHeightChange = 2.0f;
const int32 CTaskComplexFollowNodeRoute::ms_iDefaultTime = 50000;

CTaskComplexFollowNodeRoute::CTaskComplexFollowNodeRoute(
    int32 moveState, const CVector& target, float targetRadius,
    float slowDownDistance, float followNodeThresholdHeightChange,
    bool keepNodesHeadingAwayFromTarget, int32 time,
    bool useBlending)
    : m_vTarget(target),
      m_iMoveState(moveState),
      m_fTargetRadius(targetRadius),
      m_fSlowDownDistance(slowDownDistance),
      m_fFollowNodeThresholdHeightChange(
          followNodeThresholdHeightChange),
      m_iProgress(0),
      m_iTime(time) {
    m_startNode.Region = 0xFFFF;
    m_CurrentNode.Region = 0xFFFF;
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_bKeepNodesHeadingAwayFromTarget =
        keepNodesHeadingAwayFromTarget ? 1 : 0;
    m_bUseBlending = useBlending ? 1 : 0;
    if (useBlending) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 0;
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
    m_pPointRoute =
        static_cast<CPointRoute*>(ExtPointRouteNew(0x64));
    m_pPointRoute->m_iRouteSize = 0;
    m_pNodeRoute =
        static_cast<CNodeRoute*>(ExtNodeRouteNew(0x24));
    m_pNodeRoute->m_iRouteSize = 0;
    for (CNodeAddress& point : m_pNodeRoute->m_routePoints)
        point.Region = 0xFFFF;
    m_CurrentNode.Region = 0xFFFF;
    m_startNode = EmptyNodeAddress;
}

CTaskComplexFollowNodeRoute::~CTaskComplexFollowNodeRoute() {
    if (m_pPointRoute)
        ExtPointRouteDelete(m_pPointRoute);
    if (m_pNodeRoute)
        ExtNodeRouteDelete(m_pNodeRoute);
}

void CTaskComplexFollowNodeRoute::StopTimer(const CEvent* event) {
    if (ExtIsTemporaryEvent(event))
        return;
    if (!m_timer.m_bIsActive)
        return;
    m_timer.m_bIsStopped = 1;
    m_timer.m_iDuration =
        m_timer.m_iStartTime + m_timer.m_iDuration - timerMs;
}

bool CTaskComplexFollowNodeRoute::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (event && m_iProgress + 1 != m_pPointRoute->m_iRouteSize) {
        const int32 eventType = VCall<int32>(event, 2);
        void* entity = (eventType == 56 || eventType == 1)
            ? At<void*>(event, 0x18)
            : nullptr;
        const int32 subType = SubTaskType(m_pSubTask);
        if ((subType == 926 || subType == 900) && entity &&
            m_pSubTask) {
            const CVector& vec = At<CVector>(entity, 0x68);
            if (vec.x * vec.x + vec.y * vec.y + vec.z * vec.z <
                    0.015625f &&
                ExtIsEntityBlockingTarget(
                    entity, At<CVector>(m_pSubTask, 0x14),
                    At<float>(m_pSubTask, 0x20))) {
                const CVector& pedPos = PedPosPtr(ped);
                const CVector& entPos =
                    PedPosPtr(static_cast<CPed*>(entity));
                const float dx = pedPos.x - entPos.x;
                const float dy = pedPos.y - entPos.y;
                At<float>(m_pSubTask, 0x20) =
                    std::sqrt(dx * dx + dy * dy);
            }
        }
    }
    return VCall<bool>(m_pSubTask, 7, ped, priority, event);
}

void CTaskComplexFollowNodeRoute::SetTarget(
    const CPed* ped, const CVector& target, float targetRadius,
    float slowDownDistance, float followNodeThresholdHeightChange,
    bool force) {
    if (!force && m_vTarget.x == target.x &&
        m_vTarget.y == target.y && m_vTarget.z == target.z &&
        m_fTargetRadius == targetRadius &&
        m_fSlowDownDistance == slowDownDistance &&
        m_fFollowNodeThresholdHeightChange ==
            followNodeThresholdHeightChange)
        return;
    m_vTarget = target;
    m_fTargetRadius = targetRadius;
    m_fSlowDownDistance = slowDownDistance;
    m_fFollowNodeThresholdHeightChange =
        followNodeThresholdHeightChange;
    if (m_bUseBlending) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 1;
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
    ComputePathNodes(ped);
    ComputeRoute();
    m_bNewTarget = 1;
}

void CTaskComplexFollowNodeRoute::ComputePathNodes(
    const CPed* ped) {
    m_pNodeRoute->m_iRouteSize = 0;
    bool found = false;
    const float groundZ = ExtFindGroundZ(
        m_vTarget.x, m_vTarget.y, m_vTarget.z + 1.0f, &found,
        nullptr);
    if (found)
        m_vTarget.z = groundZ + 1.0f;

    const CVector& pedPos = PedPosPtr(ped);
    bool straight = false;
    if (Dist(pedPos, m_vTarget) <= PedRadius(ped))
        straight = CanGoStraightThere(*ped, pedPos, m_vTarget,
                                      PedRadius(ped));
    if (!straight) {
        ThePaths.ComputeRoute(1, pedPos, m_vTarget, m_startNode,
                              *m_pNodeRoute);
        m_startNode = EmptyNodeAddress;
    }

    // Drop the route when its first node is much farther from
    // the target than the ped is (allowance 3, or 50 when the
    // height difference is at least the threshold). The ped
    // term reads (ped.z - ped.x) in the original (quirk,
    // TERAMATI from the register flow).
    if (m_pNodeRoute->m_iRouteSize >= 1 &&
        !m_bKeepNodesHeadingAwayFromTarget) {
        const CNodeAddress first = m_pNodeRoute->m_routePoints[0];
        if (static_cast<int16>(first.Region) != -1) {
            if (void* nodes = RegionNodes(first.Region)) {
                const CVector node = NodeCoors(nodes, first.Index);
                const float allowance =
                    std::fabs(pedPos.z - m_vTarget.z) <
                            m_fFollowNodeThresholdHeightChange
                        ? 3.0f
                        : 50.0f;
                const float dy = m_vTarget.y - pedPos.y;
                const float dzx = pedPos.z - pedPos.x;
                const float pedDist =
                    std::sqrt(dy * dy + dzx * dzx) + allowance;
                const float ndx = m_vTarget.x - node.x;
                const float ndy = m_vTarget.y - node.y;
                if (std::sqrt(ndx * ndx + ndy * ndy) > pedDist)
                    m_pNodeRoute->m_iRouteSize = 0;
            }
        }
    }

    void* group = ExtGetPedsInteriorGroup(interiorMan,
                                          const_cast<CPed*>(ped));
    if (group) {
        const CNodeAddress first = m_pNodeRoute->m_routePoints[0];
        if (m_pNodeRoute->m_iRouteSize != 0 &&
            static_cast<int16>(first.Region) != -1 &&
            RegionNodes(first.Region)) {
            void* pedInterior = ExtGetPedsInterior(
                interiorMan, const_cast<CPed*>(ped));
            CVector nodePos =
                NodeCoors(RegionNodes(first.Region), first.Index);
            nodePos.z += 1.0f;
            void* vecInterior =
                ExtGetVectorsInterior(interiorMan, &nodePos);
            if (pedInterior && pedInterior != vecInterior) {
                const CNodeAddress& interiorNode =
                    At<CNodeAddress>(pedInterior, 0x418);
                if (!ThePaths.These2NodesAreAdjacent(
                        first, interiorNode)) {
                    m_pNodeRoute->m_iRouteSize = 0;
                    ThePaths.ComputeRoute(1, pedPos, m_vTarget,
                                          interiorNode,
                                          *m_pNodeRoute);
                }
            } else if (!pedInterior && vecInterior) {
                const CNodeAddress& interiorNode =
                    At<CNodeAddress>(vecInterior, 0x418);
                if (!ThePaths.These2NodesAreAdjacent(
                        first, interiorNode)) {
                    m_pNodeRoute->m_iRouteSize = 0;
                    // From/to swapped, then reversed (TERAMATI).
                    ThePaths.ComputeRoute(1, m_vTarget, pedPos,
                                          interiorNode,
                                          *m_pNodeRoute);
                    const int32 size = m_pNodeRoute->m_iRouteSize;
                    for (int32 i = 0; i < size - 1 - i; i++) {
                        const CNodeAddress tmp =
                            m_pNodeRoute->m_routePoints[i];
                        m_pNodeRoute->m_routePoints[i] =
                            m_pNodeRoute
                                ->m_routePoints[size - 1 - i];
                        m_pNodeRoute->m_routePoints[size - 1 - i] =
                            tmp;
                    }
                }
            }
        }
    } else if (m_pNodeRoute->m_iRouteSize >= 1) {
        // Truncate at the first node that can go straight to
        // the target. An invalid node reuses the previous
        // position (stale stack value in the original, quirk).
        CVector nodePos;
        for (int32 i = 0; i < m_pNodeRoute->m_iRouteSize; i++) {
            const CNodeAddress addr =
                m_pNodeRoute->m_routePoints[i];
            if (addr.Region != 0xFFFF) {
                if (void* nodes = RegionNodes(addr.Region))
                    nodePos = NodeCoors(nodes, addr.Index);
            }
            nodePos.z += 1.0f;
            if (Dist(nodePos, m_vTarget) <= PedRadius(ped) &&
                CanGoStraightThere(*ped, nodePos, m_vTarget,
                                   PedRadius(ped))) {
                if (i <= 7)
                    m_pNodeRoute->m_iRouteSize = i + 1;
                break;
            }
        }
    }

    m_iProgress = 0;
    if (m_CurrentNode.Region != 0xFFFF &&
        m_pNodeRoute->m_iRouteSize >= 1) {
        for (int32 i = 0; i < m_pNodeRoute->m_iRouteSize; i++) {
            if (m_pNodeRoute->m_routePoints[i] == m_CurrentNode) {
                m_iProgress = i;
                break;
            }
        }
    }
    if (m_pNodeRoute->m_iRouteSize >= 1)
        m_CurrentNode = m_pNodeRoute->m_routePoints[m_iProgress];
}

void CTaskComplexFollowNodeRoute::ComputeRoute() {
    m_pPointRoute->m_iRouteSize = 0;
    if (m_pNodeRoute->m_iRouteSize >= 1) {
        for (int32 i = 0; i < m_pNodeRoute->m_iRouteSize; i++) {
            const CNodeAddress addr =
                m_pNodeRoute->m_routePoints[i];
            void* nodes = RegionNodes(addr.Region);
            if (!nodes)
                continue;
            if (m_pPointRoute->m_iRouteSize > 7)
                continue;
            m_pPointRoute
                ->m_routePoints[m_pPointRoute->m_iRouteSize++] =
                NodeCoors(nodes, addr.Index);
        }
    }
    bool appended = false;
    if (m_pPointRoute->m_iRouteSize <= 7) {
        m_pPointRoute
            ->m_routePoints[m_pPointRoute->m_iRouteSize++] =
            m_vTarget;
        appended = true;
    }
    m_bLastRoutePointIsTarget = appended ? 1 : 0;
}

int32 CTaskComplexFollowNodeRoute::GetRouteSize() {
    return m_pPointRoute ? m_pPointRoute->m_iRouteSize : 0;
}

int32 CTaskComplexFollowNodeRoute::CalcGoToTaskType(CPed* ped,
                                                    int32 type) {
    if (type != 900)
        return type;
    m_bWillSlowDown = 0;
    m_SpeedIncreaseAmt = m_SpeedDecreaseAmt;
    if (m_iMoveState >= 5) {
        const int32 size = m_pPointRoute->m_iRouteSize;
        const int32 idx =
            m_iProgress < size ? m_iProgress : size - 1;
        if (idx < 0)
            return 900; // flag shuffle below skipped (quirk)
        CVector prev;
        if (size == 1)
            prev = m_pPointRoute->m_routePoints[0];
        else if (m_iProgress == 0)
            prev = PedPosPtr(ped);
        else
            prev = m_pPointRoute->m_routePoints[m_iProgress - 1];
        const CVector& point = m_pPointRoute->m_routePoints[idx];
        CVector dir1(point.x - prev.x, point.y - prev.y, 0.0f);
        dir1.Normalise();
        int32 nextIdx;
        if (size == 1)
            nextIdx = 0;
        else if (m_iProgress + 1 < size)
            nextIdx = m_iProgress + 1;
        else
            nextIdx = m_iProgress - 1;
        const CVector& next = m_pPointRoute->m_routePoints[nextIdx];
        CVector dir2(next.x - point.x, next.y - point.y, 0.0f);
        dir2.Normalise();
        const float dot =
            dir1.x * dir2.x + dir1.y * dir2.y + dir1.z * dir2.z;
        if (dot < 0.707f) {
            const float ratio =
                Clamp01((dot + 1.0f) / -1.707f + 1.0f);
            const bool fast = m_iMoveState == 7;
            m_SpeedDecreaseDistance = fast ? 5.0f : 4.0f;
            m_SpeedIncreaseDistance = m_SpeedDecreaseDistance;
            m_SpeedDecreaseAmt = ratio * (fast ? 3.0f : 1.5f);
            m_bWillSlowDown = 1;
        }
    }
    const bool slowing = m_bSlowingDown != 0;
    m_bSlowingDown = 0;
    m_bSpeedingUp = slowing ? 1 : 0;
    return slowing ? 926 : 900;
}

CVector CTaskComplexFollowNodeRoute::GetLastWaypoint(CPed* ped) {
    if (m_pPointRoute->m_iRouteSize == 1)
        return m_pPointRoute->m_routePoints[0];
    if (m_iProgress == 0)
        return PedPosPtr(ped);
    return m_pPointRoute->m_routePoints[m_iProgress - 1];
}

CVector CTaskComplexFollowNodeRoute::GetNextWaypoint(CPed* ped) {
    (void)ped;
    const int32 size = m_pPointRoute->m_iRouteSize;
    int32 idx;
    if (size == 1)
        idx = 0;
    else if (m_iProgress + 1 < size)
        idx = m_iProgress + 1;
    else
        idx = m_iProgress - 1;
    return m_pPointRoute->m_routePoints[idx];
}

int32 CTaskComplexFollowNodeRoute::GetSubTaskType(
    int32 progress, bool lastRoutePointIsTarget,
    const CPointRoute& route) {
    if (!lastRoutePointIsTarget)
        return 900;
    if (route.m_iRouteSize == progress)
        return 1302;
    return progress + 1 == route.m_iRouteSize ? 903 : 900;
}

CTask* CTaskComplexFollowNodeRoute::CreateSubTask(int32 type,
                                                  CPed* ped) const {
    switch (type) {
    case 203: {
        CTask* task = MakeStandStill();
        PedSlot15(ped, m_vTarget);
        return task;
    }
    case 704: {
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                        false);
        return static_cast<CTask*>(task);
    }
    case 926:
        return MakeGoToPointFine(
            m_iMoveState, m_pPointRoute->m_routePoints[m_iProgress]);
    case 903: {
        // CTaskComplexGoToPointAndStandStill, constructed
        // inline in the original. The target fields are only
        // written when they differ from the uninitialised
        // allocation contents (quirk, TERAMATI).
        void* task = ExtTaskNew(0x38);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtGoToPointAndStandStill + 0x10;
        At<int32>(task, 0x18) = m_iMoveState;
        At<uint8>(task, 0x30) &= 0xE4;
        const CVector& point =
            m_pPointRoute->m_routePoints[m_iProgress];
        if (At<float>(task, 0x1C) != point.x ||
            At<float>(task, 0x20) != point.y ||
            At<float>(task, 0x24) != point.z ||
            At<float>(task, 0x2C) != m_fSlowDownDistance) {
            At<CVector>(task, 0x1C) = point;
            At<float>(task, 0x28) = m_fTargetRadius;
            At<float>(task, 0x2C) = m_fSlowDownDistance;
            At<uint8>(task, 0x30) |= 0x4;
        }
        return static_cast<CTask*>(task);
    }
    case 900:
        return MakeGoToPoint(
            m_iMoveState, m_pPointRoute->m_routePoints[m_iProgress]);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowNodeRoute::CreateFirstSubTask(CPed* ped) {
    if (m_iTime >= 0) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = timerMs;
        m_timer.m_iDuration = m_iTime;
    }
    if (m_bUseBlending) {
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
    if (At<uint8>(ped, 0x585) & 0x1)
        return CreateSubTask(704, ped);
    if (m_bUseBlending) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 1;
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
    ComputePathNodes(ped);
    ComputeRoute();
    m_bNewTarget = 0;
    int32 type = GetSubTaskType(m_iProgress,
                                m_bLastRoutePointIsTarget != 0,
                                *m_pPointRoute);
    if (m_bUseBlending)
        type = CalcGoToTaskType(ped, type);
    return CreateSubTask(type, ped);
}

CTask* CTaskComplexFollowNodeRoute::CreateNextSubTask(CPed* ped) {
    if (TimerOutOfTime(m_timer)) {
        if (SubTaskType(m_pSubTask) == 203) {
            PedSlot15(ped, m_vTarget);
            return nullptr;
        }
    }
    if (SubTaskType(m_pSubTask) == 704) {
        if (At<uint8>(ped, 0x585) & 0x1)
            return nullptr;
        return CreateFirstSubTask(ped); // virtual dispatch
    }
    if (!m_bLastRoutePointIsTarget) {
        if (m_iProgress + 1 != m_pPointRoute->m_iRouteSize) {
            m_iProgress++;
            m_CurrentNode =
                m_pNodeRoute->m_routePoints[m_iProgress];
            int32 type = 900;
            if (m_bUseBlending)
                type = CalcGoToTaskType(ped, type);
            return CreateSubTask(type, ped);
        }
        if (m_bUseBlending) {
            m_bSlowingDown = 0;
            m_bSpeedingUp = 1;
            m_SpeedDecreaseDistance = 0.0f;
            m_SpeedIncreaseDistance = 0.0f;
            m_SpeedDecreaseAmt = 0.0f;
            m_SpeedIncreaseAmt = 0.0f;
        }
        ComputePathNodes(ped);
        ComputeRoute();
        m_bNewTarget = 1;
        return CreateFirstSubTask(ped); // virtual dispatch
    }
    const int32 subType = SubTaskType(m_pSubTask);
    if (subType == 926 || subType == 900) {
        m_iProgress++;
        if (m_iProgress < m_pNodeRoute->m_iRouteSize)
            m_CurrentNode =
                m_pNodeRoute->m_routePoints[m_iProgress];
    } else if (subType == 903) {
        m_iProgress++;
    } else {
        return nullptr;
    }
    int32 type = GetSubTaskType(m_iProgress,
                                m_bLastRoutePointIsTarget != 0,
                                *m_pPointRoute);
    if (m_bUseBlending)
        type = CalcGoToTaskType(ped, type);
    return CreateSubTask(type, ped);
}

CTask* CTaskComplexFollowNodeRoute::ControlSubTask(CPed* ped) {
    if (m_bNewTarget && SubTaskType(m_pSubTask) != 704)
        return CreateFirstSubTask(ped); // virtual dispatch
    if (TimerOutOfTime(m_timer) &&
        SubTaskType(m_pSubTask) != 203) {
        if (!VCall<bool>(m_pSubTask, 7, ped, 1,
                         static_cast<const CEvent*>(nullptr)))
            return m_pSubTask;
        CTask* task = MakeStandStill();
        PedSlot15(ped, m_vTarget);
        return task;
    }
    if (!m_bUseBlending)
        return m_pSubTask;
    if (m_bSlowingDown) {
        if (SubTaskType(m_pSubTask) == 926) {
            float ratio = CalcBlendRatio(ped, true);
            if (ratio < 0.0f)
                ratio = ExtBaseRatio(m_iMoveState);
            ExtSetMoveRatio(m_pSubTask, ratio);
        }
    } else if (m_bSpeedingUp && SubTaskType(m_pSubTask) == 926) {
        const float ratio = CalcBlendRatio(ped, false);
        if (ratio >= 0.0f) {
            ExtSetMoveRatio(m_pSubTask, ratio);
        } else {
            m_bSpeedingUp = 0;
            ExtSetMoveRatio(m_pSubTask, ExtBaseRatio(m_iMoveState));
            return MakeGoToPoint(
                m_iMoveState,
                m_pPointRoute->m_routePoints[m_iProgress]);
        }
    }
    if (m_bWillSlowDown && !m_bSlowingDown && !m_bSpeedingUp) {
        if (SubTaskType(m_pSubTask) == 903)
            return m_pSubTask;
        const float ratio = CalcBlendRatio(ped, true);
        if (ratio < 0.0f)
            return m_pSubTask;
        m_bWillSlowDown = 0;
        m_bSlowingDown = 1;
        m_bSpeedingUp = 0;
        if (SubTaskType(m_pSubTask) == 926) {
            ExtSetMoveRatio(m_pSubTask, ratio);
            return m_pSubTask;
        }
        CTask* task = MakeGoToPointFine(
            m_iMoveState, m_pPointRoute->m_routePoints[m_iProgress]);
        ExtSetMoveRatio(task, ratio);
        return task;
    }
    return m_pSubTask;
}

float CTaskComplexFollowNodeRoute::CalcBlendRatio(CPed* ped,
                                                  bool slowingDown) {
    const CVector& pedPos = PedPosPtr(ped);
    float distSq;
    float thresholdSq;
    if (slowingDown) {
        const CVector& point =
            m_pPointRoute->m_routePoints[m_iProgress];
        const float dx = point.x - pedPos.x;
        const float dy = point.y - pedPos.y;
        const float dz = point.z - pedPos.z;
        distSq = dx * dx + dy * dy + dz * dz;
        thresholdSq =
            m_SpeedDecreaseDistance * m_SpeedDecreaseDistance;
    } else {
        const CVector last = GetLastWaypoint(ped);
        const float dx = pedPos.x - last.x;
        const float dy = pedPos.y - last.y;
        const float dz = pedPos.z - last.z;
        distSq = dx * dx + dy * dy + dz * dz;
        thresholdSq =
            m_SpeedIncreaseDistance * m_SpeedIncreaseDistance;
    }
    if (distSq >= thresholdSq)
        return -1.0f;
    const float t = Clamp01(distSq / thresholdSq);
    const float amt =
        slowingDown ? m_SpeedDecreaseAmt : m_SpeedIncreaseAmt;
    const float blended =
        ExtBaseRatio(m_iMoveState) -
        amt * (0.5f + 0.5f * std::cos(3.1415927f * t));
    const float floor = ExtBaseRatio(4) + 0.75f;
    return blended > floor ? blended : floor;
}

bool CTaskComplexFollowNodeRoute::CanGoStraightThere(
    const CPed& ped, const CVector& from, const CVector& to,
    float radius) const {
    if (Dist(from, to) > radius)
        return false;
    if (At<uint8>(&ped, 0x591) & 0x80)
        return true;
    return ExtIsWanderPathClear(
               from, to, m_fFollowNodeThresholdHeightChange, 4) ==
           4;
}

void CTaskComplexFollowNodeRoute::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 906) {
        ExtClassSerializeError(906, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    SaveValue<CVector>(m_vTarget);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<float>(m_fSlowDownDistance);
    SaveValue<float>(m_fFollowNodeThresholdHeightChange);
    SaveValue<int32>(m_bKeepNodesHeadingAwayFromTarget);
    SaveValue<int32>(m_iTime);
    SaveValue<int32>(m_bUseBlending);
}

CTask* CTaskComplexFollowNodeRoute::Clone() const {
    auto* task = new CTaskComplexFollowNodeRoute(
        m_iMoveState, m_vTarget, m_fTargetRadius,
        m_fSlowDownDistance, m_fFollowNodeThresholdHeightChange,
        m_bKeepNodesHeadingAwayFromTarget != 0, m_iTime,
        m_bUseBlending != 0);
    task->m_startNode = m_startNode;
    return task;
}

int32 CTaskComplexFollowNodeRoute::GetTaskType() const {
    return 906;
}

CTask* CTaskComplexFollowNodeRoute::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const CVector target = LoadValue<CVector>();
    const float targetRadius = LoadValue<float>();
    const float slowDownDistance = LoadValue<float>();
    const float threshold = LoadValue<float>();
    const int32 keep = LoadValue<int32>();
    const int32 time = LoadValue<int32>();
    const int32 blending = LoadValue<int32>();
    return new CTaskComplexFollowNodeRoute(
        moveState, target, targetRadius, slowDownDistance,
        threshold, keep != 0, time, blending != 0);
}
