#include "TaskComplexFollowPatrolRoute.h"

#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x18 matrix ptr (position at matrix+0x30, else ped+0x08).
//
// Deviation (recorded): m_PedPositionWhenAborted is left
// untouched by the original ctor; here CVector's default
// member initialisers zero it. Everything else uninitialised
// in the original (other flag bits, subtask flag bytes,
// node-route point indices) is preserved as-is.

namespace {

extern "C" {
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtPatrolRouteNew(std::size_t size)
    asm("_ZN12CPatrolRoutenwEm");
void ExtPatrolRouteDelete(void* ptr) asm("_ZN12CPatrolRoutedlEPv");
void ExtPatrolRouteReverse(void* self)
    asm("_ZN12CPatrolRoute7ReverseEv");
void* ExtPointRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* ExtNodeRouteNew(std::size_t size) asm("_ZN10CNodeRoutenwEm");
void ExtRunNamedAnimCtor(void* self, const char* animName,
                         const char* animGroupName, int32 a,
                         float b, int32 c, bool d, bool e, bool f,
                         bool g)
    asm("_ZN23CTaskSimpleRunNamedAnimC1EPKcS1_ifibbbb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern const int32 emptyNodeAddress asm("EmptyNodeAddress");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
extern char vtGoToPointAndStandStill[]
    asm("_ZTV34CTaskComplexGoToPointAndStandStill")
    __attribute__((weak));
extern char vtFollowNodeRoute[]
    asm("_ZTV27CTaskComplexFollowNodeRoute") __attribute__((weak));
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

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}
int32 SubTaskType(const CTask* task) {
    return VCall<int32>(task, 5); // GetTaskType, no null check
}

// Inlined CPatrolRoute default ctor (TERAMATI): size 0 and
// both anim strings of every descriptor emptied; the route
// points are left untouched.
void InitRoute(CPatrolRoute* route) {
    route->m_iRouteSize = 0;
    for (CAnimNameDescriptor& anim : route->m_anims) {
        anim.m_animName[0] = '\0';
        anim.m_animGroupName[0] = '\0';
    }
}

void CopyRoute(CPatrolRoute* dst, const CPatrolRoute& src) {
    // No 8-point cap in the original (quirk, TERAMATI); the
    // loop bound re-reads the destination size each pass.
    dst->m_iRouteSize = src.m_iRouteSize;
    for (int32 i = 0; i < dst->m_iRouteSize; i++) {
        dst->m_routePoints[i] = src.m_routePoints[i];
        std::strcpy(dst->m_anims[i].m_animName,
                    src.m_anims[i].m_animName);
        std::strcpy(dst->m_anims[i].m_animGroupName,
                    src.m_anims[i].m_animGroupName);
    }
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
void LoadInto(T& value) {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
}
template <typename T>
T LoadValue() {
    T value;
    LoadInto(value);
    return value;
}

} // namespace

const float CTaskComplexFollowPatrolRoute::ms_fTargetRadius = 0.5f;
const float CTaskComplexFollowPatrolRoute::ms_fSlowDownDistance =
    5.0f;
CPatrolRoute CTaskComplexFollowPatrolRoute::ms_patrolRoute;

CTaskComplexFollowPatrolRoute::CTaskComplexFollowPatrolRoute(
    int32 moveState, const CPatrolRoute& route, int32 mode,
    float targetRadius, float slowDownDistance) {
    m_iMode = static_cast<int16>(mode);
    m_iMoveState = static_cast<int16>(moveState);
    m_bIsAborting = 0;
    m_pRoute =
        static_cast<CPatrolRoute*>(ExtPatrolRouteNew(0x1A4));
    InitRoute(m_pRoute);
    CopyRoute(m_pRoute, route);
    m_fTargetRadius = targetRadius;
    m_fSlowDownDistance = slowDownDistance;
    m_iProgress = 0;
    m_iRouteTraversals = 0;
    m_bNewRoute = 1;
}

CTaskComplexFollowPatrolRoute::~CTaskComplexFollowPatrolRoute() {
    if (m_pRoute)
        ExtPatrolRouteDelete(m_pRoute);
}

void CTaskComplexFollowPatrolRoute::SetRoute(
    const CPatrolRoute& route, float targetRadius,
    float slowDownDistance, bool force) {
    if (!force && m_pRoute->m_iRouteSize == route.m_iRouteSize) {
        bool same = true;
        for (int32 i = 0; i < route.m_iRouteSize; i++) {
            const CVector& a = m_pRoute->m_routePoints[i];
            const CVector& b = route.m_routePoints[i];
            if (a.x != b.x || a.y != b.y || a.z != b.z ||
                std::strcmp(m_pRoute->m_anims[i].m_animName,
                            route.m_anims[i].m_animName) != 0 ||
                std::strcmp(m_pRoute->m_anims[i].m_animGroupName,
                            route.m_anims[i].m_animGroupName) != 0) {
                same = false;
                break;
            }
        }
        if (same && m_fTargetRadius == targetRadius &&
            m_fSlowDownDistance == slowDownDistance)
            return;
    }
    CopyRoute(m_pRoute, route);
    m_fTargetRadius = targetRadius;
    m_fSlowDownDistance = slowDownDistance;
    m_iProgress = 0;
    m_iRouteTraversals = 0;
    m_bNewRoute = 1;
}

bool CTaskComplexFollowPatrolRoute::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (priority == 0)
        m_pRoute->m_iRouteSize = 0;
    m_PedPositionWhenAborted = PedPosPtr(ped);
    const int32 result =
        VCall<int32>(m_pSubTask, 7, ped, priority, event);
    m_bIsAborting = result & 1;
    return (result & 1) != 0;
}

int32 CTaskComplexFollowPatrolRoute::GetSubTaskType() {
    const int32 size = m_pRoute->m_iRouteSize;
    if (size == 0)
        return 1302;
    if (m_iProgress + 1 < size)
        return 900;
    if (m_iProgress + 1 == size)
        return 903;
    if (m_iProgress != size)
        return 200;
    // Route end: count the traversal first (TERAMATI; the old
    // value is read zero-extended), then act per mode. Modes
    // above 3 fall out as 200.
    const uint16 traversals =
        static_cast<uint16>(m_iRouteTraversals);
    m_iRouteTraversals = static_cast<int16>(traversals + 1);
    switch (m_iMode) {
    case TICKET_SINGLE:
        return 1302;
    case TICKET_RETURN:
        if (traversals != 0)
            return 1302;
        [[fallthrough]];
    case TICKET_SEASON:
        ExtPatrolRouteReverse(m_pRoute);
        [[fallthrough]];
    case TICKET_LOOP:
        m_iProgress = 0;
        return GetSubTaskType();
    default:
        return 200;
    }
}

CTask* CTaskComplexFollowPatrolRoute::CreateSubTask(int32 type) {
    switch (type) {
    case 200: {
        void* task = CTask::operator new(0x10);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtNone + 0x10;
        return static_cast<CTask*>(task);
    }
    case 401: {
        void* task = CTask::operator new(0x78);
        const CAnimNameDescriptor& anim =
            m_pRoute->m_anims[m_iProgress];
        ExtRunNamedAnimCtor(task, anim.m_animName,
                            anim.m_animGroupName, 88, 4.0f, -1,
                            false, false, false, false);
        return static_cast<CTask*>(task);
    }
    case 900: {
        // CTaskSimpleGoToPoint, constructed inline in the
        // original. Flag bytes keep their high bits from the
        // allocation (TERAMATI).
        void* task = CTask::operator new(0x38);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtGoTo + 0x10;
        At<int32>(task, 0x10) = m_iMoveState;
        At<CVector>(task, 0x14) =
            m_pRoute->m_routePoints[m_iProgress];
        At<float>(task, 0x20) = m_fTargetRadius;
        At<uint8>(task, 0x24) &= 0xC0;
        At<uint8>(task, 0x25) &= 0xE0;
        At<void*>(task, 0) = vtGoToPoint + 0x10;
        return static_cast<CTask*>(task);
    }
    case 903: {
        // Slow-down distance depends on mode/traversals
        // (TERAMATI): season/loop always 0; return only on
        // the first traversal; single/other keep the member.
        float slowDown = m_fSlowDownDistance;
        if (m_iMode == TICKET_SEASON || m_iMode == TICKET_LOOP)
            slowDown = 0.0f;
        else if (m_iMode == TICKET_RETURN &&
                 m_iRouteTraversals == 0)
            slowDown = 0.0f;
        // CTaskComplexGoToPointAndStandStill, constructed
        // inline in the original. Target fields are only
        // written when they differ from the uninitialised
        // allocation contents (quirk, TERAMATI).
        void* task = CTask::operator new(0x38);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtGoToPointAndStandStill + 0x10;
        At<int32>(task, 0x18) = m_iMoveState;
        uint8 flags = At<uint8>(task, 0x30) & 0xE3;
        At<uint8>(task, 0x30) = flags;
        const CVector& point =
            m_pRoute->m_routePoints[m_iProgress];
        if (At<float>(task, 0x1C) != point.x ||
            At<float>(task, 0x20) != point.y ||
            At<float>(task, 0x24) != point.z ||
            At<float>(task, 0x2C) != slowDown) {
            At<CVector>(task, 0x1C) = point;
            At<float>(task, 0x28) = m_fTargetRadius;
            At<float>(task, 0x2C) = slowDown;
            flags |= 0x4;
            At<uint8>(task, 0x30) = flags;
        }
        return static_cast<CTask*>(task);
    }
    case 906: {
        // CTaskComplexFollowNodeRoute back to the current
        // route point, constructed inline in the original
        // (moveState, point, 0.5, 3, 2, keep=false [INFERENSI],
        // time=-1, useBlending=true). Node indices and the
        // preserved flag bits keep their allocation contents
        // (quirks, TERAMATI).
        const int32 size = m_pRoute->m_iRouteSize;
        if (size == 0)
            return nullptr;
        int32 index = m_iProgress;
        if (index == size) {
            index = static_cast<int16>(
                static_cast<uint16>(index) - 1);
            m_iProgress = static_cast<int16>(index);
        }
        void* task = CTask::operator new(0x78);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtFollowNodeRoute + 0x10;
        At<CVector>(task, 0x18) = m_pRoute->m_routePoints[index];
        At<int32>(task, 0x24) = m_iMoveState;
        At<float>(task, 0x28) = 0.5f;
        At<float>(task, 0x2C) = 3.0f;
        At<float>(task, 0x30) = 2.0f;
        At<uint16>(task, 0x34) = 0xFFFF; // startNode.Region
        void* pointRoute = ExtPointRouteNew(0x64);
        At<int32>(pointRoute, 0) = 0;
        At<void*>(task, 0x40) = pointRoute;
        void* nodeRoute = ExtNodeRouteNew(0x24);
        At<int32>(nodeRoute, 0) = 0;
        for (int32 i = 0; i < 8; i++)
            At<uint16>(nodeRoute, 0x4 + i * 0x4) = 0xFFFF;
        At<void*>(task, 0x38) = nodeRoute;
        At<uint16>(task, 0x48) = 0xFFFF; // currentNode.Region
        At<int32>(task, 0x4C) = 0;       // progress
        At<int32>(task, 0x50) = -1;      // time
        At<uint64>(task, 0x54) = 0;      // timer start/duration
        At<uint16>(task, 0x5C) = 0;      // timer active/stopped
        uint8 flags = At<uint8>(task, 0x60) & 0x96;
        At<uint8>(task, 0x60) = flags | 0x08; // useBlending
        At<uint64>(task, 0x64) = 0; // speed decrease/incr dist
        At<uint64>(task, 0x6C) = 0; // speed decrease/incr amt
        At<int32>(task, 0x34) = emptyNodeAddress; // startNode
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowPatrolRoute::CreateNextSubTask(CPed*) {
    // GetTaskType is re-asked for every check (TERAMATI).
    if (SubTaskType(m_pSubTask) == 906)
        return CreateSubTask(GetSubTaskType());
    if (SubTaskType(m_pSubTask) == 200)
        return CreateSubTask(1302);
    if (SubTaskType(m_pSubTask) != 401 &&
        m_pRoute->m_anims[m_iProgress].m_animName[0] != '\0')
        return CreateSubTask(401);
    m_iProgress = static_cast<int16>(
        static_cast<uint16>(m_iProgress) + 1);
    return CreateSubTask(GetSubTaskType());
}

CTask* CTaskComplexFollowPatrolRoute::CreateFirstSubTask(
    CPed* ped) {
    m_bNewRoute = 0;
    const int32 size = m_pRoute->m_iRouteSize;
    if (size == 0)
        return CreateSubTask(200);
    // Start at the route segment (closed loop) whose
    // projection of the ped is closest; fall back to the
    // nearest point. The best-distance compare squares the
    // stored squared distance (quirk, TERAMATI).
    int32 best = -1;
    if (size >= 1) {
        const CVector& pedPos = PedPosPtr(ped);
        float bestDist = FLT_MAX;
        for (int32 i = 1; i <= size; i++) {
            const CVector& cur = m_pRoute->m_routePoints[i - 1];
            const int32 nextIdx = i == size ? 0 : i;
            const CVector& nxt = m_pRoute->m_routePoints[nextIdx];
            CVector dir(nxt.x - cur.x, nxt.y - cur.y,
                        nxt.z - cur.z);
            CVector norm = dir;
            norm.Normalise();
            const float t = (pedPos.x - cur.x) * norm.x +
                            (pedPos.y - cur.y) * norm.y +
                            (pedPos.z - cur.z) * norm.z;
            if (t <= 0.0f)
                continue;
            const float segLen = std::sqrt(dir.x * dir.x +
                                           dir.y * dir.y +
                                           dir.z * dir.z);
            if (t >= segLen)
                continue;
            const float dx = pedPos.x - (cur.x + norm.x * t);
            const float dy = pedPos.y - (cur.y + norm.y * t);
            const float dz = pedPos.z - (cur.z + norm.z * t);
            const float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq < bestDist * bestDist) {
                bestDist = distSq;
                best = nextIdx;
            }
        }
        if (best == -1) {
            float bestPointDist = FLT_MAX;
            for (int32 i = 0; i < size; i++) {
                const CVector& point = m_pRoute->m_routePoints[i];
                const float dx = pedPos.x - point.x;
                const float dy = pedPos.y - point.y;
                const float dz = pedPos.z - point.z;
                const float distSq =
                    dx * dx + dy * dy + dz * dz;
                if (distSq < bestPointDist * bestPointDist) {
                    bestPointDist = distSq;
                    best = i;
                }
            }
        }
    }
    m_iProgress = static_cast<int16>(best);
    const bool aborting = m_bIsAborting != 0;
    m_bIsAborting = 0;
    if (aborting)
        return CreateSubTask(906);
    return CreateSubTask(GetSubTaskType());
}

CTask* CTaskComplexFollowPatrolRoute::ControlSubTask(CPed* ped) {
    if (m_bNewRoute || m_bIsAborting) {
        m_iProgress = 0;
        return CreateFirstSubTask(ped); // virtual dispatch
    }
    return m_pSubTask;
}

void CTaskComplexFollowPatrolRoute::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 931) {
        ExtClassSerializeError(931, GetTaskType());
        return;
    }
    SaveValue<int16>(m_iMoveState);
    SaveValue<CPatrolRoute>(*m_pRoute);
    SaveValue<int16>(m_iMode);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<float>(m_fSlowDownDistance);
}

CTask* CTaskComplexFollowPatrolRoute::Clone() const {
    return new CTaskComplexFollowPatrolRoute(
        m_iMoveState, *m_pRoute, m_iMode, m_fTargetRadius,
        m_fSlowDownDistance);
}

int32 CTaskComplexFollowPatrolRoute::GetTaskType() const {
    return 931;
}

CTask* CTaskComplexFollowPatrolRoute::CreateTask() {
    const int16 moveState = LoadValue<int16>();
    CPatrolRoute route;
    InitRoute(&route);
    LoadInto(route);
    const int16 mode = LoadValue<int16>();
    const float targetRadius = LoadValue<float>();
    const float slowDownDistance = LoadValue<float>();
    return new CTaskComplexFollowPatrolRoute(
        moveState, route, mode, targetRadius, slowDownDistance);
}
