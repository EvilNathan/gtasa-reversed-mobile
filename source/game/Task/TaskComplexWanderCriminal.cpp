#include "TaskComplexWanderCriminal.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x538 intelligence ptr (event
// group +0xC8, nearby-vehicle array +0x190, 16 entries; the
// array name is INFERENSI from the element use, cf. the
// nearby-ped array at +0x228 in TaskComplexWanderCop).
// The original Clone inlines the ctor (calling
// CTaskComplex::CTaskComplex directly); delegating to the
// reversed Wander ctor here is the same stores. The scan
// period / free time appear as immediates (50 / 30000) in the
// original, matching the statics; the random first delay and
// the 0.2 event gate use float literals 30000.0f / 0.2f.

namespace {

extern "C" {
bool ExtIsVehicleStealable(const void* vehicle, const void* ped)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed");
void ExtEventVehicleToStealCtor(void* self, void* vehicle)
    asm("_ZN20CEventVehicleToStealC1EP8CVehicle");
void ExtEventVehicleToStealDtor(void* self)
    asm("_ZN20CEventVehicleToStealD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");

extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

CTaskComplexWanderCriminalTail&
Tail(CTaskComplexWanderCriminal* self) {
    return *reinterpret_cast<CTaskComplexWanderCriminalTail*>(
        self);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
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

} // namespace

const int32 CTaskComplexWanderCriminal::ms_iScanPeriod = 50;
const int32
    CTaskComplexWanderCriminal::ms_iStealCarScanFreeTime = 30000;

CTaskComplexWanderCriminal::~CTaskComplexWanderCriminal() =
    default;

CTask* CTaskComplexWanderCriminal::Clone() const {
    // Fresh ctor state: only move state, dir and the sensibly
    // bit carry over; radius back to 0.5 (quirk, TERAMATI).
    return new CTaskComplexWanderCriminal(
        m_iMoveState, m_iDir, m_bWanderSensibly != 0);
}

int32 CTaskComplexWanderCriminal::GetWanderType() const {
    return WANDER_TYPE_CRIMINAL;
}

void CTaskComplexWanderCriminal::ScanForStuff(CPed* ped) {
    auto& tail = Tail(this);
    if (!tail.m_timer.m_bIsActive) {
        TimerStart(tail.m_timer, ms_iScanPeriod);
        // First scan is delayed by a random fraction of the
        // free time: (rand() & 0xFFFF) * 2^-16 * 30000.0f,
        // truncated (TERAMATI literals 0x71354C / 0x74053C).
        const float delay =
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 30000.0f;
        tail.m_iMinNextStealCarScanTime =
            tail.m_timer.m_iStartTime +
            static_cast<int32>(delay);
        // The original re-reads the active flag here and
        // bails if it cleared (TERAMATI); with the start
        // above it normally falls through to the out-of-time
        // check, which then fails for a full scan period.
        if (!tail.m_timer.m_bIsActive)
            return;
    }
    if (!TimerOutOfTime(tail.m_timer))
        return;
    TimerStart(tail.m_timer, ms_iScanPeriod);
    if (timerNow >=
        static_cast<uint32>(tail.m_iMinNextStealCarScanTime))
        LookForCarsToSteal(ped);
}

void CTaskComplexWanderCriminal::LookForCarsToSteal(CPed* ped) {
    void* intel = At<void*>(ped, 0x538);
    const CVector& pedPos = EntityPos(ped);
    void* best = nullptr;
    // FLT_MAX literal at 0x7442C4 (TERAMATI); a candidate at
    // exactly that squared distance never wins (strict <).
    float bestDistSq = 3.4028234663852886e+38f;
    for (int32 i = 0; i < 16; ++i) {
        void* vehicle = At<void*>(intel, 0x190 + i * 8);
        if (!vehicle)
            continue;
        if (!ExtIsVehicleStealable(vehicle, ped))
            continue;
        const CVector& vehPos = EntityPos(vehicle);
        const float dx = pedPos.x - vehPos.x;
        const float dy = pedPos.y - vehPos.y;
        const float dz = pedPos.z - vehPos.z;
        const float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            best = vehicle;
        }
    }
    if (!best)
        return;
    // The free time is armed before the probability gate, so
    // a suppressed event still defers the next scan (quirk).
    Tail(this).m_iMinNextStealCarScanTime =
        static_cast<int32>(timerNow) +
        ms_iStealCarScanFreeTime;
    // rand() * 2^-31 < 0.2f (literals 0x70C0E0 / 0x7109C0);
    // the full signed rand() result is converted (TERAMATI).
    if (static_cast<float>(std::rand()) *
            4.656612873077393e-10f >=
        0.2f)
        return;
    alignas(8) char event[0x18];
    ExtEventVehicleToStealCtor(event, best);
    ExtEventGroupAdd(static_cast<uint8*>(intel) + 0xC8, event,
                     false);
    ExtEventVehicleToStealDtor(event);
}
