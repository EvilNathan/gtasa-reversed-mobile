#include "TaskComplexFollowPedFootsteps.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x538 ped intelligence ptr
// (task manager at +0x08 of it, stuck counter int at +0x414,
// names INFERENSI), +0x585 flag byte (bit0 = in vehicle,
// INFERENSI). Seek task fields (inline construction): +0x18
// entity, +0x20/+0x24 ints 50000/1000, floats 1-or-4/2/0/2 at
// +0x28, calculator vtable at +0x50, move state int 6 at
// +0x58, flags byte +0x5C low nibble cleared then 3 set;
// +0x38 ptr, +0x40/+0x4C int16 and +0x44..0x4B zeroed, other
// bytes left as allocated. Go-to task fields reached in
// ControlSubTask: +0x10 move state int (subtask type 900),
// +0x14 target vector, +0x20 target radius float, +0x24 flags
// byte (names INFERENSI from the writes).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtPointRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void ExtPointRouteDelete(void* ptr) asm("_ZN11CPointRoutedlEPv");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtHitHeadCtor(void* self) asm("_ZN18CTaskSimpleHitHeadC1Ev");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float radius, bool a,
                      bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");

void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtPedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
bool ExtLineOfSightClear(const CVector& from, const CVector& to,
                         bool a, bool b, bool c, bool d, bool e,
                         bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void* ExtGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
bool ExtIsGoToTask(const void* task) asm("_ZN5CTask10IsGoToTaskEPKS_");
void ExtVectorNormalise(void* vec) asm("_ZN7CVector9NormaliseEv");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 staticCounterStuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
extern float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE")
    __attribute__((weak));
extern char vtStandardCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

float DistSq(const void* a, const void* b) {
    const CVector& pa = EntityPos(a);
    const CVector& pb = EntityPos(b);
    float dx = pa.x - pb.x;
    float dy = pa.y - pb.y;
    float dz = pa.z - pb.z;
    return dx * dx + dy * dy + dz * dz;
}

bool InVehicle(const void* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}

int32 SubTaskType(const CTask* task) {
    return task->GetTaskType();
}

} // namespace

CTaskComplexFollowPedFootsteps::CTaskComplexFollowPedFootsteps(
    CPed* ped)
    : m_pPedToFollow(ped),
      m_iLastPointTime(timeInMilliseconds),
      m_iLastLosTime(0),
      m_pPointRoute(nullptr),
      m_iMoveState(4) {
    // Only bit0 is cleared; the rest of the byte keeps the
    // allocation garbage (quirk, TERAMATI).
    m_bLineOfSightClear = 0;
    if (ped)
        ExtRegisterReference(ped,
                             reinterpret_cast<void**>(&m_pPedToFollow));
    void* route = ExtPointRouteNew(0x64);
    // Size zeroed before the pointer is stored and again after
    // a null check that can no longer fail (quirk, TERAMATI).
    At<int32>(route, 0) = 0;
    m_pPointRoute = static_cast<CPointRoute*>(route);
    if (route)
        At<int32>(route, 0) = 0;
}

CTaskComplexFollowPedFootsteps::~CTaskComplexFollowPedFootsteps() {
    if (m_pPedToFollow)
        ExtCleanUpOldReference(
            m_pPedToFollow,
            reinterpret_cast<void**>(&m_pPedToFollow));
    if (m_pPointRoute) {
        ExtPointRouteDelete(m_pPointRoute);
        m_pPointRoute = nullptr;
    }
}

CTask* CTaskComplexFollowPedFootsteps::Clone() const {
    // Fresh ctor: only the followed ped carries over.
    return new CTaskComplexFollowPedFootsteps(m_pPedToFollow);
}

int32 CTaskComplexFollowPedFootsteps::GetTaskType() const {
    return 936;
}

bool CTaskComplexFollowPedFootsteps::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    // No null check on the subtask (TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexFollowPedFootsteps::CreateSubTask(
    int32 type, const CPed* /*ped*/) {
    if (!m_pPedToFollow || !m_pPointRoute)
        return nullptr;
    switch (type) {
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 10000, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 500: {
        void* task = ExtTaskNew(0x20);
        ExtHitHeadCtor(task);
        return static_cast<CTask*>(task);
    }
    case 900: {
        // Pop the front point; no size guard (size 0 -> -1).
        CPointRoute& route = *m_pPointRoute;
        CVector target = route.m_routePoints[0];
        for (int32 i = 0; i + 1 < route.m_iRouteSize; ++i)
            route.m_routePoints[i] = route.m_routePoints[i + 1];
        route.m_iRouteSize -= 1;
        void* task = ExtTaskNew(0x38);
        ExtGoToPointCtor(task, m_iMoveState, target, 0.01f, false,
                         false);
        return static_cast<CTask*>(task);
    }
    case 907: {
        // Inline CTaskComplexSeekEntity<Standard> construction
        // (size 0x60, TERAMATI field writes). Radius 4 when
        // the followed ped is in a vehicle, else 1.
        float radius = InVehicle(m_pPedToFollow) ? 4.0f : 1.0f;
        void* task = ExtTaskNew(0x60);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtSeekEntity + 0x10;
        At<void*>(task, 0x18) = m_pPedToFollow;
        At<int32>(task, 0x20) = 50000;
        At<int32>(task, 0x24) = 1000;
        At<float>(task, 0x28) = radius;
        At<float>(task, 0x2C) = 2.0f;
        At<float>(task, 0x30) = 0.0f;
        At<float>(task, 0x34) = 2.0f;
        At<void*>(task, 0x38) = nullptr;
        At<int16>(task, 0x40) = 0;
        At<uint64>(task, 0x44) = 0;
        At<int16>(task, 0x4C) = 0;
        At<void*>(task, 0x50) = vtStandardCalculator + 0x10;
        At<int32>(task, 0x58) = 6;
        At<uint8>(task, 0x5C) =
            static_cast<uint8>((At<uint8>(task, 0x5C) & 0xF0) | 3);
        ExtRegisterReference(m_pPedToFollow,
                             &At<void*>(task, 0x18));
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowPedFootsteps::CreateNextSubTask(CPed* ped) {
    if (!m_pPedToFollow)
        return CreateSubTask(1302, ped);
    int32 type;
    switch (SubTaskType(m_pSubTask)) {
    case 203:
    case 900:
        type = (m_pPointRoute && m_pPointRoute->m_iRouteSize != 0)
                   ? 900
                   : 203;
        break;
    case 500:
        type = 203;
        break;
    case 907:
        // Squared distance vs 1.4, not 1.4 squared (quirk).
        type = DistSq(m_pPedToFollow, ped) > 1.4f ? 907 : 203;
        break;
    default: // includes 200
        type = 1302;
        break;
    }
    return CreateSubTask(type, ped);
}

CTask* CTaskComplexFollowPedFootsteps::CreateFirstSubTask(CPed* ped) {
    if (!m_pPedToFollow)
        return CreateSubTask(1302, ped);
    // Squared distance vs 1.4, not 1.4 squared (quirk).
    int32 type = DistSq(m_pPedToFollow, ped) > 1.4f ? 907 : 203;
    return CreateSubTask(type, ped);
}

CTask* CTaskComplexFollowPedFootsteps::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    int32 newType;
    if (!m_pPedToFollow || !m_pPointRoute ||
        !ExtPedIsAlive(m_pPedToFollow)) {
        newType = 1302;
        goto abortCurrent;
    }
    if (SubTaskType(subTask) == 907)
        return subTask;
    if (InVehicle(m_pPedToFollow)) {
        newType = 907;
        goto abortCurrent;
    }
    if (At<int32>(At<void*>(ped, 0x538), 0x414) >
        staticCounterStuckCount) {
        newType = 500;
        goto abortCurrent;
    }
    {
        const CVector& leaderPos = EntityPos(m_pPedToFollow);
        const CVector& pedPos = EntityPos(ped);
        if (static_cast<uint32>(timeInMilliseconds -
                                m_iLastLosTime) > 500u) {
            m_iLastLosTime = timeInMilliseconds;
            m_bLineOfSightClear = ExtLineOfSightClear(
                pedPos, leaderPos, true, false, false, true, false,
                false, false);
        }
        float dx = leaderPos.x - pedPos.x;
        float dy = leaderPos.y - pedPos.y;
        float dz = leaderPos.z - pedPos.z;
        float distSq2d = dx * dx + dy * dy;
        float distSq = distSq2d + dz * dz;
        if (distSq < 1.96f && SubTaskType(subTask) != 203) {
            if (!m_bLineOfSightClear)
                return subTask;
            m_pPointRoute->m_iRouteSize = 0;
            newType = 203;
            goto abortCurrent;
        }
        if (distSq > 64.0f) {
            newType = 907;
            goto abortCurrent;
        }
        if (std::sqrt(distSq2d) < 1.0f && std::fabs(dz) > 2.0f) {
            newType = 907;
            goto abortCurrent;
        }
        CPointRoute& route = *m_pPointRoute;
        if (m_bLineOfSightClear) {
            route.m_iRouteSize = 0;
            if (route.m_iRouteSize <= 7) {
                route.m_routePoints[route.m_iRouteSize] = leaderPos;
                route.m_iRouteSize += 1;
            }
            m_iLastPointTime = timeInMilliseconds - 332;
            const void* taskManager =
                static_cast<const uint8*>(At<void*>(ped, 0x538)) + 8;
            if (ExtIsGoToTask(ExtGetSimplestActiveTask(taskManager))) {
                void* simplest =
                    const_cast<void*>(ExtGetSimplestActiveTask(
                        taskManager));
                const CVector& target = At<CVector>(simplest, 0x14);
                if (target.x != leaderPos.x ||
                    target.y != leaderPos.y ||
                    target.z != leaderPos.z ||
                    At<float>(simplest, 0x20) != goToTargetRadius) {
                    At<CVector>(simplest, 0x14) = leaderPos;
                    At<float>(simplest, 0x20) = goToTargetRadius;
                    At<uint8>(simplest, 0x24) = static_cast<uint8>(
                        (At<uint8>(simplest, 0x24) & 0xD0) | 0x20);
                }
            }
        }
        if (static_cast<uint32>(timeInMilliseconds -
                                m_iLastPointTime) >= 166u &&
            route.m_iRouteSize <= 7) {
            m_iLastPointTime = timeInMilliseconds;
            if (route.m_iRouteSize == 0) {
                route.m_routePoints[0] = leaderPos;
                route.m_iRouteSize = 1;
            } else {
                const CVector& last =
                    route.m_routePoints[route.m_iRouteSize - 1];
                CVector delta{leaderPos.x - last.x,
                              leaderPos.y - last.y,
                              leaderPos.z - last.z};
                float deltaSq = delta.x * delta.x +
                                delta.y * delta.y +
                                delta.z * delta.z;
                if (deltaSq > 0.1225f) {
                    if (route.m_iRouteSize >= 2) {
                        const CVector& prev =
                            route.m_routePoints[route.m_iRouteSize - 2];
                        CVector seg{last.x - prev.x, last.y - prev.y,
                                    last.z - prev.z};
                        ExtVectorNormalise(&seg);
                        ExtVectorNormalise(&delta);
                        float dot = seg.x * delta.x + seg.y * delta.y +
                                    seg.z * delta.z;
                        if (dot >= 0.95f)
                            route.m_iRouteSize -= 1;
                    }
                    if (route.m_iRouteSize <= 7) {
                        route.m_routePoints[route.m_iRouteSize] =
                            leaderPos;
                        route.m_iRouteSize += 1;
                    }
                }
            }
        } else {
            if (SubTaskType(subTask) == 203 &&
                route.m_iRouteSize > 1) {
                newType = 900;
                goto abortCurrent;
            }
            return subTask;
        }
        // Remaining route length, squared segment by segment
        // (quirk), plus the squared distance to the leader.
        float total = 0.0f;
        for (int32 i = 1; i < route.m_iRouteSize; ++i) {
            const CVector& a = route.m_routePoints[i - 1];
            const CVector& b = route.m_routePoints[i];
            float sx = b.x - a.x;
            float sy = b.y - a.y;
            float sz = b.z - a.z;
            total += sx * sx + sy * sy + sz * sz;
        }
        total += DistSq(ped, m_pPedToFollow);
        m_iMoveState = total > 12.25f ? 6 : 4;
        if (SubTaskType(subTask) == 900)
            At<int32>(subTask, 0x10) = m_iMoveState;
        return subTask;
    }
abortCurrent:
    if (subTask->MakeAbortable(ped, 1, nullptr))
        return CreateSubTask(newType, ped);
    return subTask;
}
