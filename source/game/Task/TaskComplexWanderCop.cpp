#include "TaskComplexWanderCop.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position at
// matrix+0x30, forward at matrix+0x10), +0x538 intelligence ptr
// (task manager +0x08, event group +0xC8, nearby-ped array
// +0x228, 16 entries), +0x540 player ptr-to-ptr whose +0x2C int
// gates the stolen-cop-car check (name BELUM TERBUKTI), +0x585
// bit0 in vehicle, +0x708 vehicle ptr, +0x720 int ped type
// (6 cop, 7..16 gang, 20 criminal), +0x984 byte that makes a cop
// stand still / not pursue (name BELUM TERBUKTI). Vehicle
// offsets: +0x5A byte (bits 3..7 == 0x28 skips), +0x568 bit0
// stolen cop car (INFERENSI from the function name), +0x59C
// uint16 (0 and 0xFFFF skip), +0x734 int (nonzero skips); field
// names BELUM TERBUKTI. CWanted +0x2C is m_WantedLevel
// (Core/Wanted.h).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtPolicePursuitCtor(void* self)
    asm("_ZN25CTaskComplexPolicePursuitC1Ev");
void* ExtFindPlayerWanted(int32 id) asm("_Z16FindPlayerWantedi");
bool ExtCanCopJoinPursuit(const void* wanted, void* cop)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* ExtFindPlayerVehicle(int32 id, bool flag)
    asm("_Z17FindPlayerVehicleib");
void ExtSetWantedLevelNoDrop(void* player, int32 level)
    asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
void* ExtGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
bool ExtLineOfSightClear(const CVector& from, const CVector& to,
                         bool a, bool b, bool c, bool d, bool e,
                         bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void ExtEventPedToChaseCtor(void* self, void* ped)
    asm("_ZN16CEventPedToChaseC1EP4CPed");
void ExtEventPedToChaseDtor(void* self)
    asm("_ZN16CEventPedToChaseD1Ev");
void ExtEventPedToFleeCtor(void* self, void* ped)
    asm("_ZN15CEventPedToFleeC1EP4CPed");
void ExtEventPedToFleeDtor(void* self)
    asm("_ZN15CEventPedToFleeD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");

extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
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
int32 PedType(const CPed* ped) { return At<int32>(ped, 0x720); }
bool InVehicle(const CPed* ped) {
    return At<uint8>(ped, 0x585) & 1;
}
void* Intelligence(const CPed* ped) {
    return At<void*>(ped, 0x538);
}

// Inlined CTaskTimer::Start (TERAMATI): m_bIsStopped is not
// cleared (quirk).
void TimerStart(CTaskTimer& timer, int32 duration) {
    timer.m_bIsActive = 1;
    timer.m_iStartTime = static_cast<int32>(timerNow);
    timer.m_iDuration = duration;
}
// Inlined out-of-time check (TERAMATI): a stopped timer is
// resumed by resetting its start to now (full duration again);
// the comparison is unsigned.
bool TimerOutOfTime(CTaskTimer& timer) {
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = static_cast<int32>(timerNow);
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <= timerNow;
}

CTask* MakePolicePursuit() {
    void* task = ExtTaskNew(0x30);
    ExtPolicePursuitCtor(task);
    return static_cast<CTask*>(task);
}

} // namespace

const int32 CTaskComplexWanderCop::ms_iScanPeriod = 50;
const float CTaskComplexWanderCop::ms_fCriminalRange = 30.0f;
const float CTaskComplexWanderCop::ms_fHasslePedRange = 10.0f;
const float CTaskComplexWanderCop::ms_fCrimeDetectionRange = 20.0f;
const int32 CTaskComplexWanderCop::ms_iCriminalScanFreeTime =
    30000;
const int32 CTaskComplexWanderCop::ms_iHasslePedFreeTime = 30000;

CTaskComplexWanderCop::~CTaskComplexWanderCop() {
    delete m_pTaskToPerform;
}

int32 CTaskComplexWanderCop::GetWanderType() const {
    return WANDER_TYPE_COP;
}

CTask* CTaskComplexWanderCop::Clone() const {
    // Fresh ctor state: only move state and dir carry over.
    return new CTaskComplexWanderCop(m_iMoveState, m_iDir);
}

bool CTaskComplexWanderCop::ShouldPursuePlayer(CPed* ped) const {
    void* wanted = ExtFindPlayerWanted(-1);
    if (At<int32>(wanted, 0x2C) < 1)
        return false;
    if (m_pSubTask && m_pSubTask->GetTaskType() == 1103)
        return false;
    return ExtCanCopJoinPursuit(ExtFindPlayerWanted(-1), ped);
}

namespace {
// Wander start shared by CreateFirst/CreateNext (TERAMATI):
// leave the car, or update dir/path nodes and go to point.
CTask* WanderStart(CTaskComplexWanderCop* self, CPed* ped) {
    if (InVehicle(ped))
        return self->CreateSubTask(ped, 704);
    self->UpdateDir(ped);
    self->UpdatePathNodes(ped, self->m_iDir, self->m_LastNode,
                          self->m_NextNode, self->m_iDir);
    return self->CreateSubTask(ped, 900);
}
} // namespace

CTask* CTaskComplexWanderCop::CreateFirstSubTask(CPed* ped) {
    if (PedType(ped) == 6) {
        if (At<uint8>(ped, 0x984)) {
            void* task = ExtTaskNew(0x28);
            ExtStandStillCtor(task, 100000, true, false, 8.0f);
            return static_cast<CTask*>(task);
        }
        if (ShouldPursuePlayer(ped))
            return MakePolicePursuit();
        if (m_pTaskToPerform)
            return m_pTaskToPerform->Clone();
    }
    return WanderStart(this, ped);
}

CTask* CTaskComplexWanderCop::CreateNextSubTask(CPed* ped) {
    if (PedType(ped) == 6) {
        if (At<uint8>(ped, 0x984))
            return nullptr;
        // No null check on m_pSubTask (quirk, TERAMATI).
        if (m_pSubTask->GetTaskType() == 1103) {
            TimerStart(m_pursuitWaitTimer, 3000);
            if (m_pTaskToPerform)
                return m_pTaskToPerform->Clone();
            return WanderStart(this, ped);
        }
        if (m_pTaskToPerform) {
            if (m_pSubTask->GetTaskType() ==
                m_pTaskToPerform->GetTaskType())
                return nullptr;
            return m_pTaskToPerform->Clone();
        }
    }
    return CTaskComplexWander::CreateNextSubTask(ped);
}

CTask* CTaskComplexWanderCop::ControlSubTask(CPed* ped) {
    if (PedType(ped) != 6)
        return CTaskComplexWander::ControlSubTask(ped);
    if (ShouldPursuePlayer(ped)) {
        if (m_pursuitWaitTimer.m_bIsActive &&
            !TimerOutOfTime(m_pursuitWaitTimer))
            return m_pSubTask;
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return MakePolicePursuit();
        return m_pSubTask;
    }
    if (m_pSubTask->GetTaskType() == 1103 || m_pTaskToPerform)
        return m_pSubTask;
    return CTaskComplexWander::ControlSubTask(ped);
}

void CTaskComplexWanderCop::ScanForStuff(CPed* ped) {
    if (!m_timer.m_bIsActive)
        TimerStart(m_timer, ms_iScanPeriod);
    if (m_pSubTask->GetTaskType() == 1103)
        return;
    if (!m_timer.m_bIsActive || !TimerOutOfTime(m_timer))
        return;
    TimerStart(m_timer, ms_iScanPeriod);
    if (timerNow >=
        static_cast<uint32>(m_iMinNextCrimeScanTime)) {
        LookForCarAlarms(ped);
        LookForStolenCopCars(ped);
    }
    if (timerNow >=
        static_cast<uint32>(m_iMinNextCriminalScanTime))
        LookForCriminals(ped);
}

void CTaskComplexWanderCop::LookForCarAlarms(CPed* ped) {
    void* vehicle = ExtFindPlayerVehicle(-1, false);
    if (!vehicle)
        return;
    if (At<int32>(vehicle, 0x734) != 0)
        return;
    uint16 field59C = At<uint16>(vehicle, 0x59C);
    if (field59C == 0 || field59C == 0xFFFF)
        return;
    if ((At<uint8>(vehicle, 0x5A) & 0xF8) == 0x28)
        return;
    const CVector& vehPos = EntityPos(vehicle);
    const CVector& pedPos = EntityPos(ped);
    float dx = vehPos.x - pedPos.x;
    float dy = vehPos.y - pedPos.y;
    float dz = vehPos.z - pedPos.z;
    float distSq = dx * dx + dy * dy + dz * dz;
    if (distSq >= ms_fCrimeDetectionRange *
                      ms_fCrimeDetectionRange)
        return;
    ExtSetWantedLevelNoDrop(ExtFindPlayerPed(-1), 1);
}

void CTaskComplexWanderCop::LookForStolenCopCars(CPed* ped) {
    (void)ped; // unused in the original (TERAMATI)
    void* player = ExtFindPlayerPed(-1);
    if (At<int32>(At<void*>(player, 0x540), 0x2C) != 0)
        return;
    void* vehicle = At<void*>(ExtFindPlayerPed(-1), 0x708);
    if (!vehicle)
        return;
    if (!(At<uint8>(vehicle, 0x568) & 1))
        return;
    ExtSetWantedLevelNoDrop(ExtFindPlayerPed(-1), 1);
}

bool CTaskComplexWanderCop::LookForCriminals(CPed* ped) {
    const CVector& pedPos = EntityPos(ped);
    void* intel = Intelligence(ped);
    // Forward vector: ped matrix dereferenced with no null
    // check (quirk, TERAMATI).
    const CVector& forward =
        At<CVector>(At<void*>(ped, 0x18), 0x10);
    for (int32 i = 0; i < 16; ++i) {
        CPed* other = At<CPed*>(intel, 0x228 + i * 8);
        if (!other)
            continue;
        int32 type = PedType(other);
        if (type != 20 &&
            static_cast<uint32>(type - 7) > 9)
            continue;
        if (other == m_pLastPed)
            continue;
        void* taskManager =
            static_cast<uint8*>(Intelligence(other)) + 8;
        if (!ExtGetActiveTask(taskManager))
            continue;
        CTask* active =
            static_cast<CTask*>(ExtGetActiveTask(taskManager));
        if (active->GetTaskType() != GetTaskType())
            continue;
        const CVector& otherPos = EntityPos(other);
        float dx = otherPos.x - pedPos.x;
        float dy = otherPos.y - pedPos.y;
        float dz = otherPos.z - pedPos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq >= ms_fHasslePedRange * ms_fHasslePedRange)
            continue;
        float dot = dx * forward.x + dy * forward.y +
                    dz * forward.z;
        if (dot <= 0.0f)
            continue;
        if (!ExtLineOfSightClear(pedPos, otherPos, true, false,
                                 false, true, false, false,
                                 false))
            continue;
        alignas(8) char chaseEvent[0x18];
        alignas(8) char fleeEvent[0x18];
        ExtEventPedToChaseCtor(chaseEvent, other);
        ExtEventGroupAdd(
            static_cast<uint8*>(Intelligence(ped)) + 0xC8,
            chaseEvent, false);
        ExtEventPedToFleeCtor(fleeEvent, ped);
        ExtEventGroupAdd(
            static_cast<uint8*>(Intelligence(other)) + 0xC8,
            fleeEvent, false);
        m_pLastPed = other;
        m_iMinNextCriminalScanTime =
            static_cast<int32>(timerNow) +
            ms_iCriminalScanFreeTime;
        ExtEventPedToFleeDtor(fleeEvent);
        ExtEventPedToChaseDtor(chaseEvent);
        return true;
    }
    return false;
}
