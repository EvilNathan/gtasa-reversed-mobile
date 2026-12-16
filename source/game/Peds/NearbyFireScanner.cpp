#include "NearbyFireScanner.h"

#include <cmath>   // std::fabs (libm, not stubbed)
#include <cstddef>
#include <cstdint>

#include "../Core/FireManager.h" // CFire, CFireManager (canonical)

// CNearbyFireScanner body; see NearbyFireScanner.h. External
// dependencies are declared with their original mangled names
// (TERAMATI via direct PLT/GOT relocations of the locked
// build). CPed / CPedIntelligence fields are reached by raw
// offset because Ped.h carries a stand-in CPedIntelligence and
// cannot be included here: ped +0x08 position (used when the
// matrix is null), +0x18 matrix (position at +0x30), +0x538
// m_pPedIntelligence; intelligence +0x08 CTaskManager, +0xC8
// CEventGroup (offsets TERAMATI, cf. EventScanner.cpp). The
// go-to task's move state is read at task +0x10 (INFERENSI
// from its use as CEventPotentialWalkIntoFire's moveState).
// Stack events are built through asm-labelled ctor/dtor
// externals, exactly as the original calls them (C1/D1).

extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern CFireManager ext_fireManager asm("gFireManager");

CTask* TaskManagerGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
CTask* TaskManagerGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
bool TaskIsGoToTask(const CTask* task)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
bool EventGroupAdd(void* group, void* event, bool priority)
    asm("_ZN11CEventGroup3AddER6CEventb");
void EventFireNearbyCtor(void* self, const CVector& firePos)
    asm("_ZN16CEventFireNearbyC1ERK7CVector");
void EventFireNearbyDtor(void* self)
    asm("_ZN16CEventFireNearbyD1Ev");
void EventPotentialWalkIntoFireCtor(void* self,
                                    const CVector& firePos,
                                    float strength, int32 moveState)
    asm("_ZN27CEventPotentialWalkIntoFireC1ERK7CVectorfi");
void EventPotentialWalkIntoFireDtor(void* self)
    asm("_ZN27CEventPotentialWalkIntoFireD1Ev");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

const CVector& PedPosition(const CPed& ped) {
    const void* matrix = FieldAt<void*>(&ped, 0x18);
    return matrix ? FieldAt<CVector>(matrix, 0x30)
                  : FieldAt<CVector>(&ped, 0x8);
}

} // namespace

// 0x5B91AC
void CNearbyFireScanner::ScanForNearbyFires(const CPed& ped) {
    // Inlined CTaskTimer start/resume + expiry check (TERAMATI):
    // an inactive timer starts with duration 0 (so it expires
    // immediately); a stopped timer resumes from now with its
    // old duration kept, which can still gate this scan. The
    // expiry comparison is unsigned.
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        m_timer.m_iDuration = 0;
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        }
    } else if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
    }
    if (static_cast<uint32>(m_timer.m_iStartTime +
                            m_timer.m_iDuration) > ext_timeMs)
        return;
    // Restart with ms_iLatencyPeriod (100, folded literal).
    m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
    m_timer.m_iDuration = 100;
    m_timer.m_bIsActive = 1;

    void* intelligence = FieldAt<void*>(&ped, 0x538);
    const void* taskManager =
        static_cast<char*>(intelligence) + 0x8;
    void* eventGroup = static_cast<char*>(intelligence) + 0xC8;

    // Move state sampled before the fire search (TERAMATI):
    // the go-to task's +0x10, else 1.
    int32 moveState = 1;
    if (CTask* simplest =
            TaskManagerGetSimplestActiveTask(taskManager)) {
        if (TaskIsGoToTask(simplest))
            moveState = FieldAt<int32>(simplest, 0x10);
        else
            moveState = 1;
    }

    CTask* activeTask = TaskManagerGetActiveTask(taskManager);
    CFire* fire = ext_fireManager.FindNearestFire(
        PedPosition(ped), false, false);

    // Quirk TERAMATI: dz/distSq live in registers that are only
    // written when a fire was found, yet the potential-walk
    // checks below read them before the null-fire check. Zero
    // here (the original value is BELUM TERBUKTI); the call
    // sequence is preserved either way.
    float dz = 0.0f;
    float distSq = 0.0f;
    alignas(8) char event[0x30]; // largest stack event, reused
    if (fire) {
        const CVector& pedPos = PedPosition(ped);
        const float dx = fire->m_vLocation.x - pedPos.x;
        const float dy = fire->m_vLocation.y - pedPos.y;
        dz = fire->m_vLocation.z - pedPos.z;
        distSq = dx * dx + dy * dy + dz * dz;
        // ms_fNearbyFireRange^2 = 400 (folded literal). The
        // negated >= form keeps the original b.ge NaN behaviour
        // (a NaN dz/distSq queues the event, TERAMATI).
        if (!(std::fabs(dz) >= 2.0f) && !(distSq >= 400.0f)) {
            EventFireNearbyCtor(event, fire->m_vLocation);
            EventGroupAdd(eventGroup, event, false);
            EventFireNearbyDtor(event);
        }
    }
    if (!activeTask)
        return;
    // Already walking round a fire (task type 514, TERAMATI).
    if (activeTask->GetTaskType() == 514)
        return;
    CTask* simplest = TaskManagerGetSimplestActiveTask(taskManager);
    if (!simplest)
        return;
    const bool isGoTo = TaskIsGoToTask(simplest);
    // ms_fPotentialWalkIntoFireRange^2 = 16 (folded literal).
    if (std::fabs(dz) >= 2.0f || distSq >= 16.0f || !fire ||
        !isGoTo)
        return;
    EventPotentialWalkIntoFireCtor(event, fire->m_vLocation,
                                   fire->m_Strength, moveState);
    EventGroupAdd(eventGroup, event, false);
    EventPotentialWalkIntoFireDtor(event);
}
