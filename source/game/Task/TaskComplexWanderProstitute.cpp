#include "TaskComplexWanderProstitute.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x538 intelligence ptr (event group +0xC8, nearby-ped array
// +0x228, 16 entries), +0x540 player data ptr (only non-null
// for the player, INFERENSI; its +0xD0 ptr is compared against
// this ped, field name BELUM TERBUKTI), +0x585 bit0 in vehicle,
// +0x708 vehicle ptr, +0x720 int ped type (6 cop). Vehicle
// offsets: +0x4A8 ptr to a struct whose +0xD8 int (value,
// INFERENSI) must beat the random threshold, +0x68 velocity
// vector; field names BELUM TERBUKTI.

namespace {

extern "C" {
void ExtAcquaintanceCtor(void* self, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void ExtAcquaintanceDtor(void* self)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void* ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
bool ExtIsTaskValid(void* ped, void* punter)
    asm("_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_");

extern uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern const float maxSolicitSpeedSqr
    asm("_ZN29CTaskComplexProstituteSolicit22ms_fMaxSolicitSpeedSqrE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtAcquaintanceRespect[]
    asm("_ZTV28CEventAcquaintancePedRespect")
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

CTaskComplexWanderStandardTail& StdTail(
    CTaskComplexWanderProstitute* self) {
    return *reinterpret_cast<CTaskComplexWanderStandardTail*>(
        self);
}
CTaskComplexWanderProstituteTail& Tail(
    CTaskComplexWanderProstitute* self) {
    return *reinterpret_cast<CTaskComplexWanderProstituteTail*>(
        self);
}

} // namespace

const uint32 CTaskComplexWanderProstitute::ms_iPunterScanFreq =
    2000;

CTaskComplexWanderProstitute::CTaskComplexWanderProstitute(
    int32 moveState, uint8 dir, bool sensibly)
    : CTaskComplexWanderStandard(moveState, dir, sensibly) {
    Tail(this).m_iTimeToNextScanForPunters = 0;
}

// The original D0 calls CTaskComplex::~CTaskComplex directly,
// skipping the empty WanderStandard/Wander dtors; the chain
// here is equivalent.
CTaskComplexWanderProstitute::~CTaskComplexWanderProstitute() =
    default;

CTask* CTaskComplexWanderProstitute::Clone() const {
    return new CTaskComplexWanderProstitute(
        m_iMoveState, m_iDir, m_bWanderSensibly != 0);
}

int32 CTaskComplexWanderProstitute::GetWanderType() const {
    return WANDER_TYPE_PROSTITUTE;
}

CTask* CTaskComplexWanderProstitute::CreateFirstSubTask(
    CPed* ped) {
    if (At<uint8>(ped, 0x585) & 1)
        return CreateSubTask(ped, 704); // leave car
    UpdateDir(ped);
    UpdatePathNodes(ped, m_iDir, m_LastNode, m_NextNode, m_iDir);
    return CreateSubTask(ped, 900); // go to point
}

void CTaskComplexWanderProstitute::ScanForStuff(CPed* ped) {
    // WanderStandard scan, but every early return there falls
    // through to the punter scan here (TERAMATI).
    CTaskTimer& timer = StdTail(this).m_timer;
    const uint32 now = timerNow;
    // Inlined CTaskTimer::Start(50) (ms_iScanPeriod literal);
    // m_bIsStopped is not cleared (quirk).
    if (!timer.m_bIsActive) {
        timer.m_iStartTime = static_cast<int32>(now);
        timer.m_iDuration = 50;
        timer.m_bIsActive = 1;
    }
    if (now >= static_cast<uint32>(
                   StdTail(this).m_iMinNextScanTime)) {
        // Inlined out-of-time check: a stopped timer is resumed
        // by resetting its start to now; comparisons unsigned.
        if (timer.m_bIsStopped) {
            timer.m_iStartTime = static_cast<int32>(now);
            timer.m_bIsStopped = 0;
        }
        if (static_cast<uint32>(timer.m_iStartTime +
                                timer.m_iDuration) <= now) {
            timer.m_iStartTime = static_cast<int32>(now);
            timer.m_iDuration = 50;
            timer.m_bIsActive = 1;
            if (!LookForGangMembers(ped) &&
                !LookForChatPartners(ped))
                LookForSexyCars(ped);
        }
    }

    // Punter scan, at most every ms_iPunterScanFreq ms (the
    // 2000 is a literal in the original). Strictly greater:
    // now == m_iTimeToNextScanForPunters still skips.
    const uint32 punterNow = timerNow;
    if (punterNow <= Tail(this).m_iTimeToNextScanForPunters)
        return;
    Tail(this).m_iTimeToNextScanForPunters = punterNow + 2000;
    void* intelligence = At<void*>(ped, 0x538);
    // Entry 0 is cached; entries 1..15 are re-read from memory
    // on every pass, including the candidate loop below
    // (quirk, TERAMATI).
    void* first = At<void*>(intelligence, 0x228);
    // Any nearby cop aborts the whole punter scan before any
    // candidate is processed (TERAMATI).
    for (int i = 0; i < 16; ++i) {
        void* other = i == 0
            ? first
            : At<void*>(intelligence, 0x228 + i * 8);
        if (other && At<int32>(other, 0x720) == 6)
            return;
    }
    void* other = first;
    for (int i = 0;;) {
        if (other) {
            void* playerData = At<void*>(other, 0x540);
            void* vehicle = At<void*>(other, 0x708);
            if (playerData && vehicle &&
                At<void*>(playerData, 0xD0) != ped) {
                // Random value threshold in [0, 49999]; the
                // vehicle value must beat it unsigned.
                const int32 threshold = static_cast<int32>(
                    static_cast<float>(std::rand() & 0xFFFF) *
                    (1.0f / 65536.0f) * 50000.0f);
                if (static_cast<uint32>(At<int32>(
                        At<void*>(vehicle, 0x4A8), 0xD8)) >
                    static_cast<uint32>(threshold)) {
                    // Velocity re-read through the ped
                    // (TERAMATI); scaled by 50 per axis, the
                    // squared sum must stay below
                    // ms_fMaxSolicitSpeedSqr (4). !(x < y)
                    // keeps the original NaN behaviour (b.ge).
                    const CVector& velocity = At<CVector>(
                        At<void*>(other, 0x708), 0x68);
                    const float vx = velocity.x * 50.0f;
                    const float vy = velocity.y * 50.0f;
                    const float vz = velocity.z * 50.0f;
                    if (vx * vx + vy * vy + vz * vz <
                            maxSolicitSpeedSqr &&
                        ExtIsTaskValid(ped, other)) {
                        // Inline
                        // CEventAcquaintancePedRespect: base
                        // ctor, uint16 at +0xE = 1309, vtable
                        // swapped.
                        alignas(8) char event[0x20];
                        ExtAcquaintanceCtor(event, other);
                        At<uint16>(event, 0xE) = 1309;
                        At<void*>(event, 0) =
                            vtAcquaintanceRespect + 0x10;
                        ExtEventGroupAdd(
                            static_cast<uint8*>(intelligence) +
                                0xC8,
                            event, false);
                        ExtAcquaintanceDtor(event);
                    }
                }
            }
        }
        if (i == 15)
            break;
        other = At<void*>(intelligence, 0x230 + i * 8);
        ++i;
    }
}
