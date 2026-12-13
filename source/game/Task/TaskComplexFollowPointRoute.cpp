#include "TaskComplexFollowPointRoute.h"

#include <cmath>
#include <cfloat>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x18 matrix ptr (position at matrix+0x30, else ped+0x08),
// +0x538 intelligence ptr (int at +0x414 compared against
// CPedIntelligence::ms_iStaticCounterStuckCount, field name
// BELUM TERBUKTI), +0x585 bit0 in vehicle, +0x708 vehicle ptr.

namespace {

extern "C" {
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtPointRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void ExtPointRouteDelete(void* ptr) asm("_ZN11CPointRoutedlEPv");
bool ExtIsEntityBlockingTarget(void* entity, const CVector& target,
                               float radius)
    asm("_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntityRK7CVectorf");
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
bool ExtGoingForDoor(const void* self)
    asm("_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern const int32 standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
extern const int32 stuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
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
float Clamp01(float v) {
    // NaN -> 1 (quirk of the original compares, TERAMATI).
    if (v < 0.0f)
        return 0.0f;
    if (v <= 1.0f)
        return v;
    return 1.0f;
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

void CopyRoute(CPointRoute* dst, const CPointRoute& src) {
    // No 8-point cap in the original (quirk, TERAMATI).
    dst->m_iRouteSize = src.m_iRouteSize;
    for (int32 i = 0; i < src.m_iRouteSize; i++)
        dst->m_routePoints[i] = src.m_routePoints[i];
}

CTask* MakeGoToPoint(int32 moveState, const CVector& point,
                     bool mustOvershoot) {
    void* task = CTask::operator new(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtGoTo + 0x10;
    At<int32>(task, 0x10) = moveState;
    At<CVector>(task, 0x14) = point;
    At<float>(task, 0x20) = 0.5f;
    // Flag bytes keep their high bits from the allocation;
    // byte 0x25 bit3 is m_bMustOvershootTarget (TERAMATI).
    At<uint8>(task, 0x24) &= 0xC0;
    uint8 flags = At<uint8>(task, 0x25) & 0xE0;
    if (mustOvershoot)
        flags |= 0x8;
    At<uint8>(task, 0x25) = flags;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    return static_cast<CTask*>(task);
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
// Bool saves pass a stack byte directly, no malloc (TERAMATI).
void SaveBool(bool value) {
    uint8 byte = value ? 1 : 0;
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&byte, 1);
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

const float CTaskComplexFollowPointRoute::ms_fTargetRadius = 0.5f;
const float CTaskComplexFollowPointRoute::ms_fSlowDownDistance =
    5.0f;
CPointRoute CTaskComplexFollowPointRoute::ms_pointRoute;

CTaskComplexFollowPointRoute::CTaskComplexFollowPointRoute(
    int32 moveState, const CPointRoute& route, int32 mode,
    float targetRadius, float slowDownDistance,
    bool mustOvershootTarget, bool useBlending,
    bool standStillAfterMove) {
    m_iMode = mode;
    m_iMoveState = moveState;
    m_bMustOvershootTarget = mustOvershootTarget ? 1 : 0;
    m_bUseBlending = useBlending ? 1 : 0;
    m_bStandStillAfterMove = standStillAfterMove ? 1 : 0;
    if (useBlending) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 0;
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
    m_pRoute = static_cast<CPointRoute*>(ExtPointRouteNew(0x64));
    m_pRoute->m_iRouteSize = 0;
    CopyRoute(m_pRoute, route);
    m_fTargetRadius = targetRadius;
    m_fSlowDownDistance = slowDownDistance;
    m_iProgress = 0;
    m_iRouteTraversals = 0;
    m_bNewRoute = 1;
    if (m_bUseBlending) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 1;
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
}

CTaskComplexFollowPointRoute::~CTaskComplexFollowPointRoute() {
    if (m_pRoute)
        ExtPointRouteDelete(m_pRoute);
}

void CTaskComplexFollowPointRoute::SetRoute(
    const CPointRoute& route, float targetRadius,
    float slowDownDistance, bool force) {
    if (!force && m_pRoute->m_iRouteSize == route.m_iRouteSize) {
        bool same = true;
        for (int32 i = 0; i < route.m_iRouteSize; i++) {
            const CVector& a = m_pRoute->m_routePoints[i];
            const CVector& b = route.m_routePoints[i];
            if (a.x != b.x || a.y != b.y || a.z != b.z) {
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
    if (m_bUseBlending) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 1;
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
}

bool CTaskComplexFollowPointRoute::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (event && m_iProgress + 1 < m_pRoute->m_iRouteSize) {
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
    if (priority == 0)
        m_pRoute->m_iRouteSize = 0;
    return VCall<bool>(m_pSubTask, 7, ped, priority, event);
}

int32 CTaskComplexFollowPointRoute::GetSubTaskType() {
    const int32 size = m_pRoute->m_iRouteSize;
    if (size == 0)
        return 1302;
    if (m_iProgress + 1 < size)
        return 900;
    if (m_iProgress + 1 == size)
        return m_bStandStillAfterMove ? 903 : 900;
    if (m_iProgress != size)
        return 200;
    // Route end: count the traversal first (TERAMATI), then
    // act per mode. Modes above 3 fall out as 200.
    const int32 traversals = m_iRouteTraversals;
    m_iRouteTraversals = traversals + 1;
    const bool reverse =
        m_iMode == TICKET_SEASON ||
        (m_iMode == TICKET_RETURN && traversals == 0);
    if (m_iMode == TICKET_SINGLE) {
        if (m_bUseBlending) {
            m_bWillSlowDown = 0;
            m_bSlowingDown = 0;
            m_bSpeedingUp = 0;
        }
        return 1302;
    }
    if (!reverse && m_iMode != TICKET_LOOP)
        return m_iMode == TICKET_RETURN ? 1302 : 200;
    if (reverse && size >= 2) {
        for (int32 i = 0; i < size - 1 - i; i++) {
            const CVector tmp = m_pRoute->m_routePoints[i];
            m_pRoute->m_routePoints[i] =
                m_pRoute->m_routePoints[size - 1 - i];
            m_pRoute->m_routePoints[size - 1 - i] = tmp;
        }
    }
    m_iProgress = 0;
    return GetSubTaskType();
}

CTask* CTaskComplexFollowPointRoute::CreateSubTask(int32 type,
                                                   CPed* ped) {
    switch (type) {
    case 200: {
        void* task = CTask::operator new(0x10);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtNone + 0x10;
        return static_cast<CTask*>(task);
    }
    case 203: {
        void* task = CTask::operator new(0x28);
        ExtStandStillCtor(task, standStillTime, false, false,
                          8.0f);
        return static_cast<CTask*>(task);
    }
    case 704: {
        void* task = CTask::operator new(0x50);
        ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                        false);
        return static_cast<CTask*>(task);
    }
    case 926: {
        void* task = CTask::operator new(0x30);
        ExtGoToPointFineCtor(
            task, ExtBaseRatio(m_iMoveState),
            m_pRoute->m_routePoints[m_iProgress], 0.5f, nullptr);
        // While slowing down from a 900 subtask, the low
        // nibble of its flag byte 0x24 is copied over
        // (TERAMATI).
        if (m_bSlowingDown && m_pSubTask &&
            SubTaskType(m_pSubTask) == 900) {
            uint8 flags = At<uint8>(task, 0x24) & 0xF0;
            flags |= At<uint8>(m_pSubTask, 0x24) & 0x0F;
            At<uint8>(task, 0x24) = flags;
        }
        return static_cast<CTask*>(task);
    }
    case 903: {
        // Slow-down distance depends on mode/traversals
        // (TERAMATI): season/loop always 0; return only on
        // later traversals; single/other keep the member.
        float slowDown = m_fSlowDownDistance;
        if (m_iMode == TICKET_SEASON || m_iMode == TICKET_LOOP)
            slowDown = 0.0f;
        else if (m_iMode == TICKET_RETURN &&
                 m_iRouteTraversals == 0)
            slowDown = 0.0f;
        bool goingForDoor = false;
        if (m_pParent && SubTaskType(m_pParent) == 508)
            goingForDoor = ExtGoingForDoor(m_pParent);
        // CTaskComplexGoToPointAndStandStill, constructed
        // inline in the original. Target fields are only
        // written when they differ from the uninitialised
        // allocation contents, and flag bit1 is preserved
        // from the allocation when not going for a door
        // (quirks, TERAMATI).
        void* task = CTask::operator new(0x38);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtGoToPointAndStandStill + 0x10;
        At<int32>(task, 0x18) = m_iMoveState;
        uint8 flags = At<uint8>(task, 0x30) & 0xE3;
        if (goingForDoor)
            flags |= 0x2;
        At<uint8>(task, 0x30) = flags;
        const CVector& point = m_pRoute->m_routePoints[m_iProgress];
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
        if (flags & 0x2) {
            At<uint8>(task, 0x30) = flags & 0xFE;
            const float radius = At<float>(task, 0x28);
            const float floor = m_iMoveState < 5 ? 0.5f : 1.0f;
            At<float>(task, 0x28) = radius < floor ? floor : radius;
            At<float>(task, 0x2C) = 0.0f;
        }
        return static_cast<CTask*>(task);
    }
    case 900:
        return MakeGoToPoint(m_iMoveState,
                             m_pRoute->m_routePoints[m_iProgress],
                             m_bMustOvershootTarget != 0);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowPointRoute::CreateNextSubTask(CPed* ped) {
    // GetTaskType is re-asked for every check (TERAMATI side
    // effects if it is not a plain getter).
    if (SubTaskType(m_pSubTask) == 1302)
        return nullptr;
    if (SubTaskType(m_pSubTask) == 704) {
        if (At<uint8>(ped, 0x585) & 0x1)
            return nullptr;
        return CreateFirstSubTask(ped); // virtual dispatch
    }
    if (SubTaskType(m_pSubTask) == 200)
        return nullptr;
    if (SubTaskType(m_pSubTask) == 203)
        return nullptr;
    if (SubTaskType(m_pSubTask) == 900 &&
        m_iProgress + 1 == m_pRoute->m_iRouteSize &&
        !m_bStandStillAfterMove)
        return nullptr;
    m_iProgress++;
    int32 type = GetSubTaskType();
    if (m_bUseBlending)
        type = CalcGoToTaskType(ped, type);
    return CreateSubTask(type, ped);
}

int32 CTaskComplexFollowPointRoute::CalcGoToTaskType(CPed* ped,
                                                     int32 type) {
    m_bWillSlowDown = 0;
    m_SpeedIncreaseAmt = m_SpeedDecreaseAmt;
    if (m_iMoveState >= 5) {
        const int32 size = m_pRoute->m_iRouteSize;
        const int32 idx =
            m_iProgress < size ? m_iProgress : size - 1;
        if (idx < 0)
            return type; // flag shuffle below skipped (quirk)
        CVector prev(0.0f, 0.0f, 0.0f);
        if (size == 1)
            prev = m_pRoute->m_routePoints[0];
        else if (static_cast<uint32>(m_iMode) <= 3) {
            if (m_iProgress != 0)
                prev = m_pRoute->m_routePoints[m_iProgress - 1];
            else if (m_iRouteTraversals < 1)
                prev = PedPosPtr(ped);
            else
                prev = m_pRoute->m_routePoints[size - 1];
        }
        const CVector& point = m_pRoute->m_routePoints[idx];
        CVector dir1(point.x - prev.x, point.y - prev.y, 0.0f);
        dir1.Normalise();
        CVector next(0.0f, 0.0f, 0.0f);
        if (size == 1)
            next = m_pRoute->m_routePoints[0];
        else if (m_iMode == TICKET_LOOP)
            next = m_pRoute->m_routePoints
                [m_iProgress + 1 == size ? 0 : m_iProgress + 1];
        else if (static_cast<uint32>(m_iMode) < 3)
            next = m_pRoute->m_routePoints
                [m_iProgress + 1 < size ? m_iProgress + 1
                                        : m_iProgress - 1];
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
    if (m_bSlowingDown && (type == 903 || type == 900)) {
        m_bSlowingDown = 0;
        m_bSpeedingUp = 1;
        return 926;
    }
    m_bSlowingDown = 0;
    m_bSpeedingUp = 0;
    return type;
}

CVector CTaskComplexFollowPointRoute::GetLastWaypoint(CPed* ped) {
    const int32 size = m_pRoute->m_iRouteSize;
    if (size == 1)
        return m_pRoute->m_routePoints[0];
    if (static_cast<uint32>(m_iMode) > 3)
        return CVector(0.0f, 0.0f, 0.0f);
    if (m_iProgress != 0)
        return m_pRoute->m_routePoints[m_iProgress - 1];
    if (m_iRouteTraversals < 1)
        return PedPosPtr(ped);
    return m_pRoute->m_routePoints[size - 1];
}

CVector CTaskComplexFollowPointRoute::GetNextWaypoint(CPed* ped) {
    (void)ped;
    const int32 size = m_pRoute->m_iRouteSize;
    if (size == 1)
        return m_pRoute->m_routePoints[0];
    if (m_iMode == TICKET_LOOP)
        return m_pRoute->m_routePoints
            [m_iProgress + 1 == size ? 0 : m_iProgress + 1];
    if (static_cast<uint32>(m_iMode) < 3)
        return m_pRoute->m_routePoints
            [m_iProgress + 1 < size ? m_iProgress + 1
                                    : m_iProgress - 1];
    return CVector(0.0f, 0.0f, 0.0f);
}

CTask* CTaskComplexFollowPointRoute::CreateFirstSubTask(CPed* ped) {
    m_bNewRoute = 0;
    if (m_bUseBlending) {
        m_SpeedDecreaseDistance = 0.0f;
        m_SpeedIncreaseDistance = 0.0f;
        m_SpeedDecreaseAmt = 0.0f;
        m_SpeedIncreaseAmt = 0.0f;
    }
    const int32 size = m_pRoute->m_iRouteSize;
    if (size == 0)
        return CreateSubTask(200, ped);
    if (At<uint8>(ped, 0x585) & 0x1)
        return CreateSubTask(704, ped);
    if (m_iMode != TICKET_SINGLE) {
        // Start at the route segment (closed loop) whose
        // projection of the ped is closest; fall back to the
        // nearest point. The best-distance compare squares
        // the stored squared distance (quirk, TERAMATI), and
        // mode SINGLE leaves m_iProgress untouched (quirk).
        int32 best = -1;
        if (size >= 1) {
            const CVector& pedPos = PedPosPtr(ped);
            float bestDist = FLT_MAX;
            for (int32 i = 1; i <= size; i++) {
                const CVector& cur = m_pRoute->m_routePoints[i - 1];
                const int32 nextIdx = i == size ? 0 : i;
                const CVector& nxt =
                    m_pRoute->m_routePoints[nextIdx];
                CVector dir(nxt.x - cur.x, nxt.y - cur.y,
                            nxt.z - cur.z);
                CVector norm = dir;
                norm.Normalise();
                const float t =
                    (pedPos.x - cur.x) * norm.x +
                    (pedPos.y - cur.y) * norm.y +
                    (pedPos.z - cur.z) * norm.z;
                if (t <= 0.0f)
                    continue;
                const float segLen = std::sqrt(
                    dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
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
        m_iProgress = best;
    }
    int32 type = GetSubTaskType();
    if (m_bUseBlending)
        type = CalcGoToTaskType(ped, type);
    return CreateSubTask(type, ped);
}

float CTaskComplexFollowPointRoute::CalcBlendRatio(
    CPed* ped, bool slowingDown) {
    const CVector& pedPos = PedPosPtr(ped);
    float distSq;
    float thresholdSq;
    if (slowingDown) {
        const CVector& point = m_pRoute->m_routePoints[m_iProgress];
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
    const float floor = ExtBaseRatio(4);
    return blended > floor ? blended : floor;
}

CTask* CTaskComplexFollowPointRoute::ControlSubTask(CPed* ped) {
    if (SubTaskType(m_pSubTask) == 704)
        return m_pSubTask;
    if (At<int32>(At<void*>(ped, 0x538), 0x414) > stuckCount)
        return nullptr;
    if (m_pRoute->m_iRouteSize < 1)
        return nullptr;
    if (m_bNewRoute)
        return CreateFirstSubTask(ped); // virtual dispatch
    if (!m_bUseBlending)
        return m_pSubTask;
    if (SubTaskType(m_pSubTask) == 200) {
        m_bWillSlowDown = 0;
        m_bSlowingDown = 0;
        m_bSpeedingUp = 0;
        return m_pSubTask;
    }
    if (m_bSlowingDown && SubTaskType(m_pSubTask) == 926) {
        float ratio = CalcBlendRatio(ped, true);
        if (ratio < 0.0f)
            ratio = ExtBaseRatio(m_iMoveState);
        ExtSetMoveRatio(m_pSubTask, ratio);
    } else if (m_bSpeedingUp && SubTaskType(m_pSubTask) == 926) {
        const float ratio = CalcBlendRatio(ped, false);
        if (ratio >= 0.0f) {
            ExtSetMoveRatio(m_pSubTask, ratio);
        } else {
            m_bSpeedingUp = 0;
            ExtSetMoveRatio(m_pSubTask, ExtBaseRatio(m_iMoveState));
            return MakeGoToPoint(
                m_iMoveState, m_pRoute->m_routePoints[m_iProgress],
                m_bMustOvershootTarget != 0);
        }
    }
    if (m_bWillSlowDown && !m_bSlowingDown && !m_bSpeedingUp) {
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
        CTask* task = CreateSubTask(926, ped);
        ExtSetMoveRatio(task, ratio);
        return task;
    }
    return m_pSubTask;
}

void CTaskComplexFollowPointRoute::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 905) {
        ExtClassSerializeError(905, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    SaveValue<CPointRoute>(*m_pRoute);
    SaveValue<int32>(m_iMode);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<float>(m_fSlowDownDistance);
    SaveBool(m_bMustOvershootTarget != 0);
    SaveBool(m_bUseBlending != 0);
    SaveBool(m_bStandStillAfterMove != 0);
}

CTask* CTaskComplexFollowPointRoute::Clone() const {
    return new CTaskComplexFollowPointRoute(
        m_iMoveState, *m_pRoute, m_iMode, m_fTargetRadius,
        m_fSlowDownDistance, m_bMustOvershootTarget != 0,
        m_bUseBlending != 0, m_bStandStillAfterMove != 0);
}

int32 CTaskComplexFollowPointRoute::GetTaskType() const {
    return 905;
}

CTask* CTaskComplexFollowPointRoute::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    CPointRoute route;
    route.m_iRouteSize = 0;
    LoadInto(route);
    const int32 mode = LoadValue<int32>();
    const float targetRadius = LoadValue<float>();
    const float slowDownDistance = LoadValue<float>();
    const bool mustOvershoot = LoadValue<uint8>() != 0;
    const bool useBlending = LoadValue<uint8>() != 0;
    const bool standStill = LoadValue<uint8>() != 0;
    return new CTaskComplexFollowPointRoute(
        moveState, route, mode, targetRadius, slowDownDistance,
        mustOvershoot, useBlending, standStill);
}
