#include "TaskComplexReactToGunAimedAt.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x18 matrix ptr, position at matrix+0x30 or, with no
// matrix, at ped+0x08 (x/y only read here); ped+0x585 byte
// bit0 (in-vehicle INFERENSI), ped+0x6C8 float (desired
// heading INFERENSI, written in the 902 case), ped+0x708
// vehicle ptr (INFERENSI), ped+0x728 ptr whose +0x30 byte
// bit7 gates cower vs hands-up (names BELUM TERBUKTI).
// Inline subtask fields: pause (size 0x20) ptr +0x10 =
// nullptr, uint16 +0x18 = 0, int32 +0x1C = duration;
// wander-standard (size 0x48, on a CTaskComplexWander base)
// qword +0x34 = 0, uint16 +0x3C = 0, int32 +0x40 = 0 (field
// names BELUM TERBUKTI). Anim ids 143/142 and the "Cower"/
// "HandsUp" strings are TERAMATI; their enum names are
// BELUM TERBUKTI.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// CPed::Say(uint16, uint32, float, uint8, uint8, uint8).
void ExtSay(void* ped, uint16 a, uint32 b, float c, uint8 d,
            uint8 e, uint8 f) asm("_ZN4CPed3SayEtjfhhh");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
int32 ExtGetNodeHeadingFromVector(float x, float y)
    asm("_ZN8CGeneral24GetNodeHeadingFromVectorEff");
void ExtAchieveHeadingCtor(void* self, float heading, float rate,
                           float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float speed, int32 duration, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtRunTimedAnimCtor(void* self, int32 group, int32 anim,
                         float a, float b, int32 duration,
                         int32 type, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtSmartFleeEntityCtor(void* self, void* entity, bool a,
                            float safeDistance, int32 fleeTime,
                            int32 checkPeriod, float threshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
void ExtWanderCtor(void* self, int32 a, int32 heading, bool b,
                   float targetRadius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern float fleeSafeDistance
    asm("_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE");
extern int32 fleeTime
    asm("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE");
extern int32 fleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
extern float fleeThreshold asm(
    "_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
extern float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");

// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtCower[] asm("_ZTV16CTaskSimpleCower")
    __attribute__((weak));
extern char vtHandsUp[] asm("_ZTV18CTaskSimpleHandsUp")
    __attribute__((weak));
extern char vtWanderStandard[] asm("_ZTV26CTaskComplexWanderStandard")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Position x/y of an entity: matrix+0x30, else entity+0x08.
const uint8* PosXY(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    return matrix ? static_cast<const uint8*>(matrix) + 0x30
                  : static_cast<const uint8*>(entity) + 0x08;
}

bool InVehicle(const CPed* ped) {
    return At<const void*>(ped, 0x708) != nullptr &&
           (At<uint8>(ped, 0x585) & 1) != 0;
}

// 202 pause, also CreateFirstSubTask (inlined there, TERAMATI).
CTask* MakePause(CPed* ped) {
    int32 duration = 0;
    if (InVehicle(ped))
        duration = static_cast<int32>(
                       static_cast<float>(std::rand() & 0xFFFF) *
                       1.52587890625e-05f * 1000.0f) +
                   1000;
    void* mem = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(mem);
    At<uint16>(mem, 0x18) = 0;
    At<void*>(mem, 0x10) = nullptr;
    At<int32>(mem, 0x1C) = duration;
    At<void*>(mem, 0) = vtPause + 0x10;
    return static_cast<CTask*>(mem);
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

} // namespace

CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(
    CPed* aggressorPed)
    : m_pAggressorPed(aggressorPed) {
    // m_timer zeroed field-wise; its pad bytes (0x2A/0x2B) and
    // m_pad2C are left untouched (quirk, TERAMATI).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pAggressorPed)
        ExtRegisterReference(
            m_pAggressorPed,
            reinterpret_cast<void**>(&m_pAggressorPed));
}

CTaskComplexReactToGunAimedAt::~CTaskComplexReactToGunAimedAt() {
    if (m_pAggressorPed)
        ExtCleanUpOldReference(
            m_pAggressorPed,
            reinterpret_cast<void**>(&m_pAggressorPed));
}

CTask* CTaskComplexReactToGunAimedAt::Clone() const {
    // Timer reset by the ctor, not copied (TERAMATI).
    return new CTaskComplexReactToGunAimedAt(m_pAggressorPed);
}

int32 CTaskComplexReactToGunAimedAt::GetTaskType() const {
    return 601;
}

CTask* CTaskComplexReactToGunAimedAt::CreateNextSubTask(CPed* ped) {
    // No null check on m_pSubTask in the original (TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 202:
        // Leave the car first when in one (see header).
        return CreateSubTask(InVehicle(ped) ? 704 : 902, ped);
    case 412:
        ExtSay(ped, 115, 0, 1.0f, 0, 0, 0);
        return CreateSubTask(911, ped);
    case 413:
        return CreateSubTask(912, ped);
    case 704:
        return CreateSubTask(902, ped);
    case 902: {
        // No null check on ped+0x728 (quirk, TERAMATI).
        const void* ptr = At<const void*>(ped, 0x728);
        if (At<uint8>(ptr, 0x30) & 0x80)
            return CreateSubTask(412, ped);
        ExtSay(ped, 114, 0, 1.0f, 0, 0, 0);
        return CreateSubTask(413, ped);
    }
    case 911:
    case 912:
        return CreateSubTask(1302, ped); // nullptr there
    default:
        return nullptr;
    }
}

CTask* CTaskComplexReactToGunAimedAt::CreateSubTask(int32 type,
                                                    CPed* ped) {
    switch (type) {
    case 202:
        return MakePause(ped);
    case 412: {
        void* mem = ExtTaskNew(0x30);
        ExtRunAnimCtor(mem, 0, 143, 4.0f, 412, "Cower", false);
        At<void*>(mem, 0) = vtCower + 0x10;
        return static_cast<CTask*>(mem);
    }
    case 413: {
        void* mem = ExtTaskNew(0x40);
        const int32 duration =
            static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 2000.0f) +
            3000;
        ExtRunTimedAnimCtor(mem, 0, 142, 4.0f, -4.0f, duration,
                            413, "HandsUp", false);
        At<void*>(mem, 0) = vtHandsUp + 0x10;
        return static_cast<CTask*>(mem);
    }
    case 704: {
        void* mem = ExtTaskNew(0x50);
        ExtLeaveCarCtor(mem, At<void*>(ped, 0x708), 0, 0, true,
                        false);
        return static_cast<CTask*>(mem);
    }
    case 902: {
        // Face the aggressor; no null check on it (TERAMATI).
        const uint8* aggressorPos = PosXY(m_pAggressorPed);
        const uint8* pedPos = PosXY(ped);
        const float dx = At<float>(aggressorPos, 0) -
                         At<float>(pedPos, 0);
        const float dy = At<float>(aggressorPos, 4) -
                         At<float>(pedPos, 4);
        const float heading = ExtLimitRadianAngle(
            ExtGetRadianAngleBetweenPoints(dx, dy, 0.0f, 0.0f));
        At<float>(ped, 0x6C8) = heading;
        void* mem = ExtTaskNew(0x20);
        ExtAchieveHeadingCtor(mem, heading, headingChangeRateFrac,
                              headingTolerance);
        return static_cast<CTask*>(mem);
    }
    case 911: {
        void* mem = ExtTaskNew(0x50);
        ExtSmartFleeEntityCtor(mem, m_pAggressorPed, false,
                               fleeSafeDistance, fleeTime,
                               fleeCheckPeriod, fleeThreshold);
        return static_cast<CTask*>(mem);
    }
    case 912: {
        // Wander away from the aggressor, timer 10000 ms.
        const uint8* pedPos = PosXY(ped);
        const uint8* aggressorPos = PosXY(m_pAggressorPed);
        const float dx = At<float>(pedPos, 0) -
                         At<float>(aggressorPos, 0);
        const float dy = At<float>(pedPos, 4) -
                         At<float>(aggressorPos, 4);
        const int32 heading = ExtGetNodeHeadingFromVector(dx, dy);
        void* mem = ExtTaskNew(0x48);
        ExtWanderCtor(mem, 4, heading, true, wanderTargetRadius);
        At<uint16>(mem, 0x3C) = 0;
        At<uint64>(mem, 0x34) = 0;
        At<int32>(mem, 0x40) = 0;
        At<void*>(mem, 0) = vtWanderStandard + 0x10;
        // Only m_bIsActive is set; m_bIsStopped keeps its old
        // value (quirk, TERAMATI).
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = timerMs;
        m_timer.m_iDuration = 10000;
        return static_cast<CTask*>(mem);
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexReactToGunAimedAt::CreateFirstSubTask(CPed* ped) {
    return MakePause(ped);
}

CTask* CTaskComplexReactToGunAimedAt::ControlSubTask(CPed* ped) {
    if (!m_pAggressorPed)
        return nullptr;
    CTask* subTask = m_pSubTask;
    if (subTask->GetTaskType() != 912)
        return subTask;
    if (!m_timer.m_bIsActive)
        return subTask;
    int32 start, now;
    if (m_timer.m_bIsStopped) {
        // Restart a stopped timer instead of expiring (quirk).
        now = timerMs;
        m_timer.m_bIsStopped = 0;
        start = now;
        m_timer.m_iStartTime = start;
    } else {
        start = m_timer.m_iStartTime;
        now = timerMs;
    }
    // Unsigned comparison (TERAMATI).
    if (static_cast<uint32>(m_timer.m_iDuration + start) >
        static_cast<uint32>(now))
        return subTask;
    return subTask->MakeAbortable(ped, 1, nullptr) ? nullptr
                                                    : subTask;
}

void CTaskComplexReactToGunAimedAt::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 601) {
        ExtClassSerializeError(601, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pAggressorPed
                         ? ExtGettPoolPedRef(m_pAggressorPed)
                         : -1);
}
