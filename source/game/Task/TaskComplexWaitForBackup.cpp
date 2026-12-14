#include "TaskComplexWaitForBackup.h"

#include <cstddef>
#include <cstdlib>

#include "TaskComplexLeaveCar.h" // CTaskComplexLeaveCar (704)

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Raw field
// offsets used here:
// - CEntity +0x08 position (x,y at +0x08/+0x0C), +0x18 matrix
//   ptr (position at matrix +0x30 when present) — the inlined
//   GetPosition (name INFERENSI).
// - CPed +0x585 flag byte (bit0 gates the in-car pause/leave
//   paths; name BELUM TERBUKTI), +0x6C8 float (heading the
//   ped is turned to, INFERENSI), +0x708 vehicle ptr
//   (INFERENSI), +0x730 weapon slots (0x20 stride, type int
//   at +0x00), +0x8DC int8 current weapon slot.
// - CWeaponInfo +0x00 int compared against 1 before gun
//   control is created (fire-type enum, INFERENSI; the skill
//   argument passed is the constant 1, TERAMATI).
// Subtask/event are dereferenced without null checks, as in
// the original.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtAchieveHeadingCtor(void* self, float heading,
                           float rate, float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtGunControlCtor(void* self, void* entity,
                       const void* vec1, const void* vec2,
                       int8 flag, int16 time, int32 burst)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi");
void* ExtGetPed(int32 index) asm("_ZN6CPools6GetPedEi");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE"); // 0x760A14, 0.5
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE"); // 0x760A18, 0.2
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing it.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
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

using Self = CTaskComplexWaitForBackup;

// Inlined entity position (x,y only, as used here).
const float* EntityPosXY(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? matrix : entity);
    return reinterpret_cast<const float*>(
        base + (matrix ? 0x30 : 0x08));
}

bool InCarWithFlag(const CPed* ped) {
    return At<const void*>(ped, 0x708) &&
           (At<uint8>(ped, 0x585) & 1);
}

// Inline CTaskSimplePause (TERAMATI stores: u16 +0x18 = 0,
// qword +0x10 = 0, int +0x1C = duration; bytes +0x1A..0x1B
// untouched).
CTask* MakePause(int32 duration) {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<void*>(task, 0x10) = nullptr;
    At<int32>(task, 0x1C) = duration;
    At<void*>(task, 0) = vtPause + 0x10;
    return static_cast<CTask*>(task);
}

// In a car (with the flag bit) the pause lasts
// 1000 + trunc((rand() & 0xFFFF) * 2^-16 * 1000) ms
// (constants 0x71354C/0x7338EC, TERAMATI); otherwise 0.
int32 PauseDuration(CPed* ped) {
    if (!InCarWithFlag(ped))
        return 0;
    return 1000 + static_cast<int32>(
                      static_cast<float>(std::rand() & 0xFFFF) *
                      1.52587890625e-05f * 1000.0f);
}

CTask* MakeLeaveCar(CPed* ped) {
    auto* vehicle =
        static_cast<CVehicle*>(At<void*>(ped, 0x708));
    return new CTaskComplexLeaveCar(vehicle, 0, 0, true, false);
}

// 902: turn to face the aggressor (no null check on it,
// quirk). The heading is also stored on the ped (+0x6C8)
// before the subtask is allocated (order TERAMATI).
CTask* MakeAchieveHeading(Self* self, CPed* ped) {
    const float* aggressorPos = EntityPosXY(self->m_pAggressorPed);
    const float* pedPos = EntityPosXY(ped);
    const float heading = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(
            aggressorPos[0] - pedPos[0],
            aggressorPos[1] - pedPos[1], 0.0f, 0.0f));
    At<float>(ped, 0x6C8) = heading;
    void* task = ExtTaskNew(0x20);
    ExtAchieveHeadingCtor(task, heading, headingChangeRateFrac,
                          headingTolerance);
    return static_cast<CTask*>(task);
}

// 1020: gun-control the aggressor.
CTask* MakeGunControl(Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtGunControlCtor(task, self->m_pAggressorPed, nullptr,
                      nullptr, 1, 100, 2000);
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

const int32 Self::ms_iTimer = 20000;

Self::CTaskComplexWaitForBackup(CPed* aggressorPed,
                                CPed* backupPed,
                                float waitDistance)
    : m_fWaitDistance(waitDistance),
      m_pAggressorPed(aggressorPed), m_pBackupPed(backupPed) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pAggressorPed)
        ExtRegisterReference(
            m_pAggressorPed,
            reinterpret_cast<void**>(&m_pAggressorPed));
    if (m_pBackupPed)
        ExtRegisterReference(
            m_pBackupPed,
            reinterpret_cast<void**>(&m_pBackupPed));
}

Self::~CTaskComplexWaitForBackup() {
    if (m_pAggressorPed)
        ExtCleanUpOldReference(
            m_pAggressorPed,
            reinterpret_cast<void**>(&m_pAggressorPed));
    if (m_pBackupPed)
        ExtCleanUpOldReference(
            m_pBackupPed,
            reinterpret_cast<void**>(&m_pBackupPed));
}

CTask* Self::Clone() const {
    // Timer is reset by the ctor, not copied (quirk).
    return new Self(m_pAggressorPed, m_pBackupPed,
                    m_fWaitDistance);
}

int32 Self::GetTaskType() const { return 602; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 202: // pause finished
        if (InCarWithFlag(ped))
            return MakeLeaveCar(ped);
        [[fallthrough]];
    case 704: // leave car finished
        return MakeAchieveHeading(this, ped);
    case 902: { // achieve heading finished
        const int32 slot = At<int8>(ped, 0x8DC);
        const int32 weaponType =
            At<int32>(ped, 0x730 + slot * 32);
        const void* info = ExtGetWeaponInfo(weaponType, 1);
        if (At<int32>(info, 0x00) != 1)
            return nullptr;
        return MakeGunControl(this);
    }
    case 1020: { // gun control finished
        if (!m_pBackupPed || !ExtIsAlive(m_pBackupPed))
            return nullptr;
        if (m_timer.m_bIsActive) {
            const int32 now = timeInMilliseconds;
            if (m_timer.m_bIsStopped) {
                // Restart instead of expiring (quirk).
                m_timer.m_bIsStopped = 0;
                m_timer.m_iStartTime = now;
            }
            if (static_cast<uint32>(m_timer.m_iStartTime) +
                    static_cast<uint32>(m_timer.m_iDuration) <=
                static_cast<uint32>(now))
                return nullptr;
        }
        const float* pedPos = EntityPosXY(ped);
        const float* backupPos = EntityPosXY(m_pBackupPed);
        const float dx = pedPos[0] - backupPos[0];
        const float dy = pedPos[1] - backupPos[1];
        const float distSq = dx * dx + dy * dy;
        return CreateSubTask(
            distSq < m_fWaitDistance * m_fWaitDistance ? 1302
                                                       : 902,
            ped);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_timer.m_bIsActive = 1;
    // m_bIsStopped deliberately not cleared (quirk).
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration = ms_iTimer;
    return MakePause(PauseDuration(ped));
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 202:
        return MakePause(PauseDuration(ped));
    case 704:
        return MakeLeaveCar(ped);
    case 902:
        return MakeAchieveHeading(this, ped);
    case 1020:
        return MakeGunControl(this);
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 602) {
        ExtClassSerializeError(602, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pAggressorPed
                         ? ExtGettPoolPedRef(m_pAggressorPed)
                         : -1);
    SaveValue<int32>(m_pBackupPed
                         ? ExtGettPoolPedRef(m_pBackupPed)
                         : -1);
    SaveValue<float>(m_fWaitDistance);
    // The timer is not saved (quirk, TERAMATI).
}

CTask* Self::CreateTask() {
    const int32 aggressorIndex = LoadValue<int32>();
    CPed* aggressor = aggressorIndex == -1
                          ? nullptr
                          : static_cast<CPed*>(
                                ExtGetPed(aggressorIndex));
    const int32 backupIndex = LoadValue<int32>();
    CPed* backup = backupIndex == -1
                       ? nullptr
                       : static_cast<CPed*>(
                             ExtGetPed(backupIndex));
    const float waitDistance = LoadValue<float>();
    return new Self(aggressor, backup, waitDistance);
}
