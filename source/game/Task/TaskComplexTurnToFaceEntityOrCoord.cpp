#include "TaskComplexTurnToFaceEntityOrCoord.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity/ped field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), entity +0x5A low 3 bits = entity
// type (2 vehicle, 3 ped), ped +0x6C4 current heading (field
// names INFERENSI from the reversed headers Core/Entity.h,
// Peds/Ped.h). AchieveHeading subtask fields: +0x10 heading,
// +0x14 heading change rate frac, +0x18 heading tolerance,
// +0x1C flag byte (bit0 cleared, rest untouched; name BELUM
// TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
float ExtGetRadianAngle(float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtAchieveHeading[]
    asm("_ZTV25CTaskSimpleAchieveHeading") __attribute__((weak));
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

using Self = CTaskComplexTurnToFaceEntityOrCoord;

// Heading towards target: the normalised 3D difference is
// projected by passing only x/y (with 0,0 as the second point).
float HeadingTowards(const CVector& target, const CPed* ped) {
    const CVector& pos = EntityPos(ped);
    CVector diff(target.x - pos.x, target.y - pos.y,
                 target.z - pos.z);
    diff.Normalise();
    return ExtGetRadianAngle(diff.x, diff.y, 0.0f, 0.0f);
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

Self::CTaskComplexTurnToFaceEntityOrCoord(
    CEntity* entity, float headingChangeRateFracArg,
    float headingToleranceArg) {
    m_pEntity = entity;
    m_bFacingEntity = true;
    if (m_pEntity)
        ExtRegisterReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
    m_fHeadingChangeRateFrac = headingChangeRateFracArg;
    m_fHeadingTolerance = headingToleranceArg;
}

Self::CTaskComplexTurnToFaceEntityOrCoord(
    const CVector& target, float headingChangeRateFracArg,
    float headingToleranceArg) {
    m_pEntity = nullptr;
    m_bFacingEntity = false;
    m_vTarget = target;
    m_fHeadingChangeRateFrac = headingChangeRateFracArg;
    m_fHeadingTolerance = headingToleranceArg;
}

Self::~CTaskComplexTurnToFaceEntityOrCoord() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

CTask* Self::Clone() const {
    return m_bFacingEntity
               ? new Self(m_pEntity, m_fHeadingChangeRateFrac,
                          m_fHeadingTolerance)
               : new Self(m_vTarget, m_fHeadingChangeRateFrac,
                          m_fHeadingTolerance);
}

int32 Self::GetTaskType() const { return 920; }

CTask* Self::CreateNextSubTask(CPed*) { return nullptr; }

float Self::ComputeTargetHeading(CPed* ped) const {
    // m_pEntity dereferenced unchecked in entity mode (quirk).
    const CVector& target =
        m_bFacingEntity ? EntityPos(m_pEntity) : m_vTarget;
    return HeadingTowards(target, ped);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (m_bFacingEntity && !m_pEntity)
        return nullptr;
    const float heading = ComputeTargetHeading(ped);
    // Inline CTaskSimpleAchieveHeading(heading, rate, tol).
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtAchieveHeading + 0x10;
    At<float>(task, 0x10) = heading;
    At<float>(task, 0x14) = m_fHeadingChangeRateFrac;
    At<float>(task, 0x18) = m_fHeadingTolerance;
    At<uint8>(task, 0x1C) &= 0xFE;
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_bFacingEntity)
        return m_pSubTask;
    // Entity gone: aim at the ped's current heading instead.
    // m_pSubTask is dereferenced unchecked (quirk, TERAMATI).
    const float heading = m_pEntity
                              ? ComputeTargetHeading(ped)
                              : At<float>(ped, 0x6C4);
    void* sub = m_pSubTask;
    if (At<float>(sub, 0x10) == heading &&
        At<float>(sub, 0x14) == m_fHeadingChangeRateFrac &&
        At<float>(sub, 0x18) == m_fHeadingTolerance)
        return m_pSubTask;
    At<float>(sub, 0x10) = heading;
    At<float>(sub, 0x14) = m_fHeadingChangeRateFrac;
    At<float>(sub, 0x18) = m_fHeadingTolerance;
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 920) {
        ExtClassSerializeError(920, GetTaskType());
        return;
    }
    const int32 entityType =
        m_pEntity ? (At<uint8>(m_pEntity, 0x5A) & 7) : 0;
    SaveValue<int32>(entityType);
    if (m_pEntity) {
        // Only vehicle/ped refs are stored; any other entity
        // type loses the entity on load (quirk, TERAMATI).
        const int32 type = At<uint8>(m_pEntity, 0x5A) & 7;
        if (type == 2)
            SaveValue<int32>(ExtGetVehicleRef(m_pEntity));
        else if (type == 3)
            SaveValue<int32>(ExtGetPedRef(m_pEntity));
    }
    // Saved straight from the member, not via a temp buffer.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bFacingEntity, 1);
    SaveValue<CVector>(m_vTarget);
}

CTask* Self::CreateTask() {
    const int32 entityType = LoadValue<int32>();
    CEntity* entity = nullptr;
    if (entityType == 2 || entityType == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = static_cast<CEntity*>(
                entityType == 2 ? ExtGetVehicle(ref)
                                : ExtGetPed(ref));
    }
    // Loaded but discarded: entity presence alone decides the
    // ctor, so a dead ref degrades to the coord ctor (quirk).
    (void)LoadValue<uint8>();
    const CVector target = LoadValue<CVector>();
    return entity ? new Self(entity, headingChangeRateFrac,
                             headingTolerance)
                  : new Self(target, headingChangeRateFrac,
                             headingTolerance);
}
