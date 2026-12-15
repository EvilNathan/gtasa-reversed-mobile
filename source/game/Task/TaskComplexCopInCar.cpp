#include "TaskComplexCopInCar.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields
// reached in other classes (no null checks anywhere the
// original has none — quirks kept):
//   ped/target/colleague +0x54C int32 state (55 = gone),
//   +0x584 dword/qword flags (bit8 = in vehicle, copied
//   to m_bTargetInVehicleAtDriveMissionStart), +0x585
//   byte bit0 in-vehicle, +0x58C qword bit6, +0x708
//   vehicle pointer, +0x538 ped-intelligence pointer.
//   vehicle +0x4A8 handling pointer (float at +0x88),
//   +0x4EA byte, +0x500 byte, +0x5A byte flags, +0x5A0
//   pointer, +0x634 float, +0x68 velocity (3 floats).
//   entity position: matrix pointer at +0x18, position
//   at matrix+0x30, or at entity+0x08 without a matrix.
//   event +0x0D/+0x48 bytes, vtable slot 2 = event type.
//   wanted +0x2C int32 wanted level.
// Timer expiry is the inlined CTaskTimer check: a stopped
// timer restarts its start time first, then the unsigned
// (start + duration) <= now comparison decides; the
// active flag is never cleared by expiry (quirk).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetDecisionMakerType(void* intelligence, int32 type)
    asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool a)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtEnterPassengerCtor(void* self, void* vehicle,
                           int32 door, bool a)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicle"
        "ib");
void ExtEnterDriverCtor(void* self, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 door,
                     int32 delay, bool a, bool b)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtStandStillCtor(void* self, int32 time, bool a,
                       bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtCarDriveMissionCtor(void* self, void* vehicle,
                            void* entity, int32 mission,
                            int32 speed, float radius)
    asm("_ZN27CTaskComplexCarDriveMissionC1EP8CVehicle"
        "P7CEntityiif");
void ExtWanderCtor(void* self, int32 moveState, uint8 dir,
                   bool sensibly, float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
int32 ExtFindPoliceCarSpeed(void* vehicle)
    asm("_ZN6CCarAI32FindPoliceCarSpeedForWantedLevel"
        "EP8CVehicle");
int8 ExtFindPoliceCarMission()
    asm("_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv");
void ExtChangeLawEnforcerState(void* vehicle, uint8 state)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
void* ExtFindPlayerWanted(int32 player)
    asm("_Z16FindPlayerWantedi");
bool ExtCanCopJoinPursuit(const void* wanted, void* ped)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
uint8 ExtIsUpsideDown(const void* vehicle)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
uint8 ExtIsOnItsSide(const void* vehicle)
    asm("_ZNK8CVehicle11IsOnItsSideEv");

extern float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
extern uint32 timerTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing the
// vtables.
extern char vtWanderCop[] asm("_ZTV21CTaskComplexWanderCop")
    __attribute__((weak));
extern char vtPolicePursuit[]
    asm("_ZTV25CTaskComplexPolicePursuit")
    __attribute__((weak));
} // extern "C"

template <typename T>
T At(const void* base, std::size_t off) {
    T value;
    std::memcpy(&value,
                static_cast<const uint8*>(base) + off,
                sizeof(T));
    return value;
}
template <typename T>
void Put(void* base, std::size_t off, T value) {
    std::memcpy(static_cast<uint8*>(base) + off, &value,
                sizeof(T));
}

using Self = CTaskComplexCopInCar;

uint8 Flags(const Self* self) {
    return At<uint8>(self, 0x48);
}
void SetFlags(Self* self, uint8 flags) {
    Put<uint8>(self, 0x48, flags);
}

// Inlined CTaskTimer::Start / out-of-time check. Start
// leaves m_bIsStopped untouched (quirk).
void StartTimer(CTaskTimer& timer, int32 duration) {
    const uint32 now = timerTimeMs;
    timer.m_bIsActive = 1;
    timer.m_iStartTime = static_cast<int32>(now);
    timer.m_iDuration = duration;
}
bool TimerOut(CTaskTimer& timer) {
    uint32 start;
    if (timer.m_bIsStopped) {
        const uint32 now = timerTimeMs;
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = static_cast<int32>(now);
        start = now;
        return start +
                   static_cast<uint32>(timer.m_iDuration) <=
               now;
    }
    start = static_cast<uint32>(timer.m_iStartTime);
    return start + static_cast<uint32>(timer.m_iDuration) <=
           timerTimeMs;
}

const float* Pos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(entity);
    return reinterpret_cast<const float*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : base + 0x8);
}
// Squared distance, fmadd order of the original:
// dy^2, fmadd(dx, dx, .), fmadd(dz, dz, .).
float Dist2(const void* a, const void* b) {
    const float* pa = Pos(a);
    const float* pb = Pos(b);
    const float dx = pa[0] - pb[0];
    const float dy = pa[1] - pb[1];
    const float dz = pa[2] - pb[2];
    float d = __builtin_fmaf(dx, dx, dy * dy);
    return __builtin_fmaf(dz, dz, d);
}
// Same but the z term is a plain fadd (ControlSubTask
// 709 driver path, TERAMATI).
float Dist2AddZ(const void* a, const void* b) {
    const float* pa = Pos(a);
    const float* pb = Pos(b);
    const float dx = pa[0] - pb[0];
    const float dy = pa[1] - pb[1];
    const float dz = pa[2] - pb[2];
    float d = __builtin_fmaf(dx, dx, dy * dy);
    return d + dz * dz;
}
// CTimer::ms_fTimeStep * |velocity|^2 * 50, velocity at
// vehicle+0x68 (fmadd order vy^2, vx, vz).
float SpeedFactor(const void* vehicle) {
    const float vx = At<float>(vehicle, 0x68);
    const float vy = At<float>(vehicle, 0x6C);
    const float vz = At<float>(vehicle, 0x70);
    float v = __builtin_fmaf(vx, vx, vy * vy);
    v = __builtin_fmaf(vz, vz, v);
    return timerTimeStep * v * 50.0f;
}

CTask* MakeCarDrive(void* vehicle) {
    void* task = ExtTaskNew(0x78);
    ExtCarDriveCtor(task, vehicle, nullptr, false);
    return static_cast<CTask*>(task);
}
CTask* MakeEnterDriver(void* vehicle, const void* ped) {
    ExtSetDecisionMakerType(At<void*>(ped, 0x538), 6);
    void* task = ExtTaskNew(0x70);
    ExtEnterDriverCtor(task, vehicle);
    return static_cast<CTask*>(task);
}
CTask* MakeLeaveCar(void* vehicle, const void* ped) {
    ExtSetDecisionMakerType(At<void*>(ped, 0x538), 1);
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, vehicle, 0, 0, true, false);
    return static_cast<CTask*>(task);
}
// Inline CTaskComplexPolicePursuit ctor (TERAMATI): only
// the low three flag bits at +0x18 are rewritten
// ((flags & 0xF8) | 0x04), the rest keep the allocation
// contents (quirk).
CTask* MakePolicePursuit() {
    void* task = ExtTaskNew(0x30);
    ExtComplexCtor(task);
    const uint8 flags = At<uint8>(task, 0x18);
    std::memset(static_cast<uint8*>(task) + 0x20, 0, 0x10);
    void* vtable = vtPolicePursuit + 0x10;
    std::memcpy(task, &vtable, sizeof(vtable));
    Put<uint8>(task, 0x18, (flags & 0xF8) | 0x04);
    return static_cast<CTask*>(task);
}
// Inline CTaskComplexWanderCop ctor (TERAMATI): wander
// base (4, rand direction 0..7, true, ms_fTargetRadius),
// then the cop fields zeroed except the two timer
// durations and padding at 0x4A/0x6A (quirk).
CTask* MakeWanderCop() {
    void* task = ExtTaskNew(0x70);
    const int32 r = std::rand();
    const float frac =
        static_cast<float>(r & 0xFFFF) * 1.52587890625e-05f;
    const uint8 dir =
        static_cast<uint8>(static_cast<int32>(frac * 8.0f));
    const float radius = wanderTargetRadius;
    ExtWanderCtor(task, 4, dir, true, radius);
    uint8* p = static_cast<uint8*>(task);
    std::memset(p + 0x4C, 0, 8);
    std::memset(p + 0x48, 0, 2);
    std::memset(p + 0x38, 0, 0x10);
    void* vtable = vtWanderCop + 0x10;
    std::memset(p + 0x68, 0, 2);
    std::memcpy(task, &vtable, sizeof(vtable));
    std::memset(p + 0x58, 0, 0x10);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexCopInCar(CVehicle* copVehicle,
                           CPed* colleague, CPed* targetPed,
                           bool isDriver)
    : m_pCopVehicle(copVehicle), m_pColleague(colleague),
      m_pTargetPed(targetPed) {
    m_DriverGetOutTimer.m_iStartTime = 0;
    m_DriverGetOutTimer.m_iDuration = 0;
    m_DriverGetOutTimer.m_bIsActive = 0;
    m_DriverGetOutTimer.m_bIsStopped = 0;
    m_NextPursuitAttemptTimer.m_iStartTime = 0;
    m_NextPursuitAttemptTimer.m_iDuration = 0;
    m_NextPursuitAttemptTimer.m_bIsActive = 0;
    m_NextPursuitAttemptTimer.m_bIsStopped = 0;
    SetFlags(this, (Flags(this) & 0xFA) |
                       (isDriver ? 0x01 : 0x00) | 0x04);
    if (m_pCopVehicle)
        ExtRegisterReference(
            m_pCopVehicle,
            reinterpret_cast<void**>(&m_pCopVehicle));
    if (CPed* c = At<CPed*>(this, 0x20))
        ExtRegisterReference(
            c, reinterpret_cast<void**>(&m_pColleague));
    if (CPed* t = At<CPed*>(this, 0x28))
        ExtRegisterReference(
            t, reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskComplexCopInCar() {
    if (m_pCopVehicle)
        ExtCleanUpOldReference(
            m_pCopVehicle,
            reinterpret_cast<void**>(&m_pCopVehicle));
    if (CPed* c = At<CPed*>(this, 0x20))
        ExtCleanUpOldReference(
            c, reinterpret_cast<void**>(&m_pColleague));
    if (CPed* t = At<CPed*>(this, 0x28))
        ExtCleanUpOldReference(
            t, reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    // Inline ctor in the original: timers reset,
    // m_bFirstTimeStoppedVehicle set again, the arrived /
    // target-in-vehicle bits are not copied (quirk).
    return new Self(m_pCopVehicle, m_pColleague, m_pTargetPed,
                    m_bIsDriver);
}

int32 Self::GetTaskType() const { return 1106; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (!m_pSubTask)
        return true;
    const bool aborted =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (!event || !aborted)
        return aborted;
    // Event type via vtable slot 2 (TERAMATI).
    const void* const* vtable =
        At<const void* const*>(event, 0);
    using GetType = int32 (*)(const void*);
    const int32 eventType = reinterpret_cast<GetType>(
        const_cast<void*>(vtable[2]))(event);
    if (eventType == 9 && At<uint8>(event, 0x48) &&
        At<uint8>(event, 0x0D) &&
        (At<uint8>(ped, 0x585) & 1) &&
        At<void*>(ped, 0x708) == m_pCopVehicle &&
        m_pCopVehicle && ExtIsDriver(m_pCopVehicle, ped)) {
        void* vehicle = m_pCopVehicle;
        Put<uint8>(vehicle, 0x5A,
                   (At<uint8>(vehicle, 0x5A) & 0x07) | 0x20);
        Put<uint8>(vehicle, 0x4EA, 0);
        Put<uint8>(vehicle, 0x500, 0);
    }
    return true;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    ExtSetDecisionMakerType(At<void*>(ped, 0x538), 6);
    if (!m_pColleague)
        SetFlags(this, Flags(this) | 0x01);
    return MakeCarDrive(m_pCopVehicle);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 1000, true, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 700: {
        ExtSetDecisionMakerType(At<void*>(ped, 0x538), 6);
        void* task = ExtTaskNew(0x70);
        ExtEnterPassengerCtor(task, m_pCopVehicle, 0, false);
        return static_cast<CTask*>(task);
    }
    case 701:
        return MakeEnterDriver(m_pCopVehicle, ped);
    case 704:
        return MakeLeaveCar(m_pCopVehicle, ped);
    case 709:
        return MakeCarDrive(m_pCopVehicle);
    case 724: {
        int32 mission;
        float speed;
        if (ExtIsPlayer(m_pTargetPed)) {
            if (At<uint8>(m_pTargetPed, 0x585) & 1) {
                mission = ExtFindPoliceCarMission();
                speed = static_cast<float>(
                    ExtFindPoliceCarSpeed(m_pCopVehicle));
            } else {
                speed = static_cast<float>(
                    ExtFindPoliceCarSpeed(m_pCopVehicle));
                mission = 43;
            }
        } else {
            const void* handling =
                At<const void*>(m_pCopVehicle, 0x4A8);
            speed = At<float>(handling, 0x88) * 60.0f * 0.9f;
            if (At<uint8>(m_pTargetPed, 0x585) & 1)
                mission = (std::rand() & 2) ? 2 : 4;
            else
                mission = 55;
        }
        void* task = ExtTaskNew(0x48);
        void* entity = m_pTargetPed;
        if (At<uint8>(m_pTargetPed, 0x585) & 1)
            entity = At<void*>(m_pTargetPed, 0x708);
        ExtCarDriveMissionCtor(task, m_pCopVehicle, entity,
                               mission,
                               static_cast<int32>(speed),
                               10.0f);
        return static_cast<CTask*>(task);
    }
    case 912:
        return MakeWanderCop();
    case 1103:
        return MakePolicePursuit();
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetPed ||
        At<int32>(m_pTargetPed, 0x54C) == 55)
        return nullptr;
    const int32 type = m_pSubTask->GetTaskType();
    switch (type) {
    case 700:
    case 701:
        if ((At<uint8>(ped, 0x585) & 1) &&
            At<void*>(ped, 0x708)) {
            ExtChangeLawEnforcerState(At<void*>(ped, 0x708),
                                      1);
            const uint8 orig = Flags(this);
            SetFlags(this, orig & 0xFB);
            const uint32 targetFlags =
                At<uint32>(m_pTargetPed, 0x584);
            SetFlags(this, (orig & 0xF3) |
                               ((targetFlags >> 5) & 8));
            return CreateSubTask(724, ped);
        }
        return MakePolicePursuit();
    case 704:
        return MakePolicePursuit();
    case 709:
        Put<uint8>(m_pCopVehicle, 0x4EA, 0);
        return MakeLeaveCar(m_pCopVehicle, ped);
    case 724:
        SetFlags(this, Flags(this) | 0x02);
        return MakeCarDrive(m_pCopVehicle);
    case 1103: {
        CTask* sub = m_pSubTask;
        void* wanted = ExtFindPlayerWanted(-1);
        if (At<int32>(wanted, 0x2C) == 0)
            return nullptr;
        if (ExtCanCopJoinPursuit(wanted, ped) &&
            (At<uint8>(sub, 0x18) & 0x04)) {
            if ((At<uint64>(m_pTargetPed, 0x58C) >> 6) & 1)
                return nullptr;
            if (((At<uint64>(m_pTargetPed, 0x584) >> 8) &
                 1) &&
                At<void*>(m_pTargetPed, 0x708) !=
                    m_pCopVehicle &&
                m_pCopVehicle) {
                if (!m_bIsDriver) {
                    StartTimer(m_NextPursuitAttemptTimer,
                               3000);
                    return CreateSubTask(912, ped);
                }
                if (At<uint8>(ped, 0x585) & 1)
                    return CreateSubTask(709, ped);
                if (Dist2(ped, m_pCopVehicle) >= 16.0f) {
                    StartTimer(m_NextPursuitAttemptTimer,
                               3000);
                    return CreateSubTask(912, ped);
                }
                return CreateSubTask(701, ped);
            }
        }
        StartTimer(m_NextPursuitAttemptTimer, 3000);
        return MakeWanderCop();
    }
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* sub = m_pSubTask;
    if (!m_pTargetPed ||
        At<int32>(m_pTargetPed, 0x54C) == 55)
        return sub->MakeAbortable(ped, 1, nullptr) ? nullptr
                                                   : sub;
    if (m_pCopVehicle &&
        !At<void*>(m_pCopVehicle, 0x5A0) &&
        At<uint8>(m_pCopVehicle, 0x4EA))
        Put<uint8>(m_pCopVehicle, 0x4EA, 0);
    if (!m_bIsDriver &&
        (!m_pColleague ||
         At<int32>(m_pColleague, 0x54C) == 55))
        SetFlags(this, Flags(this) | 0x01);

    const int32 type = m_pSubTask->GetTaskType();
    if (type == 709) {
        if (!m_bArrivedAtDestination)
            return sub;
        if (!m_bIsDriver) {
            if (!sub->MakeAbortable(ped, 1, nullptr))
                return sub;
            SetFlags(this, Flags(this) & 0xFD);
            return CreateNextSubTask(ped); // virtual
        }
        // Driver arrived: get-out timer dance.
        if (!m_DriverGetOutTimer.m_bIsActive) {
            const bool firstTime =
                m_bFirstTimeStoppedVehicle;
            const int32 base = firstTime ? 3000 : 250;
            const float table = firstTime ? 2000.0f : 1250.0f;
            const int32 r = std::rand();
            const float frac = static_cast<float>(r & 0xFFFF) *
                               1.52587890625e-05f;
            StartTimer(m_DriverGetOutTimer,
                       base + static_cast<int32>(table *
                                                 frac));
            return sub;
        }
        bool abortNow = false;
        if ((At<uint8>(m_pTargetPed, 0x585) & 1) &&
            At<void*>(m_pTargetPed, 0x708) &&
            At<void*>(m_pTargetPed, 0x708) != m_pCopVehicle) {
            void* targetVehicle =
                At<void*>(m_pTargetPed, 0x708);
            if (Dist2AddZ(targetVehicle, ped) > 100.0f)
                abortNow = true;
            else if (SpeedFactor(targetVehicle) > 1.0f)
                abortNow = true;
        }
        if (abortNow) {
            if (!sub->MakeAbortable(ped, 1, nullptr)) {
                if (!m_DriverGetOutTimer.m_bIsActive)
                    return sub;
                // fall through to the expiry check
            } else {
                const uint8 orig = Flags(this);
                m_DriverGetOutTimer.m_bIsActive = 0;
                SetFlags(this, orig & 0xF9);
                const uint32 targetFlags =
                    At<uint32>(m_pTargetPed, 0x584);
                SetFlags(this, (orig & 0xF1) |
                                   ((targetFlags >> 5) & 8));
                return CreateSubTask(724, ped);
            }
        }
        if (!TimerOut(m_DriverGetOutTimer))
            return sub;
        if (!sub->MakeAbortable(ped, 1, nullptr))
            return sub;
        m_DriverGetOutTimer.m_bIsActive = 0;
        SetFlags(this, Flags(this) & 0xFD);
        return CreateNextSubTask(ped); // virtual
    }
    if (type == 724) {
        const uint32 targetFlags =
            At<uint32>(m_pTargetPed, 0x584);
        const bool mismatch =
            ((targetFlags >> 8) & 1) !=
            ((Flags(this) >> 3) & 1);
        if (mismatch && sub->MakeAbortable(ped, 1, nullptr)) {
            const uint32 tf =
                At<uint32>(m_pTargetPed, 0x584);
            SetFlags(this,
                     (Flags(this) & 0xF7) | ((tf >> 5) & 8));
            return CreateSubTask(724, ped);
        }
        // Also reached when the abort above failed; the
        // subtask is asked again here (quirk, TERAMATI).
        if (!m_bArrivedAtDestination)
            return sub;
        if (!sub->MakeAbortable(ped, 1, nullptr))
            return sub;
        return MakeCarDrive(m_pCopVehicle);
    }
    if (type == 912) {
        if (!m_NextPursuitAttemptTimer.m_bIsActive)
            return sub;
        if (!TimerOut(m_NextPursuitAttemptTimer))
            return sub;
        if (!sub->MakeAbortable(ped, 1, nullptr))
            return sub;
        return MakePolicePursuit();
    }
    if (type == 1103) {
        if (!(At<uint8>(m_pTargetPed, 0x585) & 1))
            return sub;
        void* targetVehicle = At<void*>(m_pTargetPed, 0x708);
        if (!targetVehicle || targetVehicle == m_pCopVehicle ||
            !m_pCopVehicle || !m_bIsDriver)
            return sub;
        if (At<float>(m_pCopVehicle, 0x634) <= 0.0f)
            return sub;
        if (At<void*>(m_pCopVehicle, 0x5F8))
            return sub;
        if (ExtIsUpsideDown(m_pCopVehicle))
            return sub;
        if (ExtIsOnItsSide(m_pCopVehicle))
            return sub;
        const bool fast = SpeedFactor(targetVehicle) > 1.0f;
        const bool farTarget =
            Dist2(targetVehicle, ped) > 100.0f;
        if (Dist2(m_pCopVehicle, ped) >= 16.0f)
            return sub;
        if (!fast && !farTarget)
            return sub;
        if (!sub->MakeAbortable(ped, 1, nullptr))
            return sub;
        return MakeEnterDriver(m_pCopVehicle, ped);
    }
    return sub;
}
