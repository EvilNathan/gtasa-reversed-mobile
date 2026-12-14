#include "TaskComplexGoToPointAndStandStillAndAchieveHeading.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise.
// Go-to-point subtask (900, inline ctor): +0x10 move
// state, +0x14 target, +0x20 radius, +0x24 flag byte
// masked with 0xC0, +0x25 flag byte masked with 0xE0
// (upper bits of both keep whatever the allocation
// contained). Achieve-heading subtask (902, inline
// ctor): +0x10 desired heading, +0x14 heading change
// rate frac, +0x18 heading tolerance, +0x1C flag byte
// with bit 0 cleared (other bits survive).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// CreateTask defaults (TERAMATI GOT targets):
// CTaskSimpleGoTo::ms_fTargetRadius 0x760A10 = 0.5f,
// CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac
// 0x760A14 = 0.5f, ::ms_fHeadingTolerance 0x760A18 =
// 0.2f. Declared but not defined by their own headers.
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern const float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern const float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
extern char vtAchieveHeading[]
    asm("_ZTV25CTaskSimpleAchieveHeading")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

// Raw virtual call by vtable slot (GetTaskType 5,
// CreateFirstSubTask 11).
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(
        const_cast<void*>(obj), 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self =
    CTaskComplexGoToPointAndStandStillAndAchieveHeading;

// Inline CTaskSimpleGoToPoint ctor (TERAMATI): the vtable
// is first set to CTaskSimpleGoTo's, then overwritten with
// CTaskSimpleGoToPoint's.
CTask* MakeGoToPoint(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) =
        vtGoTo ? static_cast<void*>(vtGoTo + 0x10) : nullptr;
    At<int32>(task, 0x10) = self->m_iMoveState;
    At<CVector>(task, 0x14) = self->m_vTarget;
    At<float>(task, 0x20) = self->m_fTargetRadius;
    At<uint8>(task, 0x24) &= 0xC0;
    At<void*>(task, 0) = vtGoToPoint
                             ? static_cast<void*>(vtGoToPoint +
                                                  0x10)
                             : nullptr;
    At<uint8>(task, 0x25) &= 0xE0;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleAchieveHeading ctor (TERAMATI).
CTask* MakeAchieveHeading(const Self* self) {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<float>(task, 0x10) = self->m_fDesiredHeading;
    At<float>(task, 0x14) = self->m_fHeadingChangeRateFrac;
    At<float>(task, 0x18) = self->m_fHeadingTolerance;
    At<void*>(task, 0) =
        vtAchieveHeading
            ? static_cast<void*>(vtAchieveHeading + 0x10)
            : nullptr;
    At<uint8>(task, 0x1C) &= 0xFE;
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

Self::CTaskComplexGoToPointAndStandStillAndAchieveHeading(
    int32 moveState, const CVector& target,
    float desiredHeading, float targetRadius,
    float headingChangeRateFrac, float headingTolerance)
    : m_iMoveState(moveState) {
    // Inlined SetTargetAndHeading(..., bForce=true): every
    // field stored, m_bNewTarget set, other flag bits keep
    // whatever the allocation contained (TERAMATI).
    SetTargetAndHeading(target, targetRadius, desiredHeading,
                        headingChangeRateFrac,
                        headingTolerance, true);
}

Self::~CTaskComplexGoToPointAndStandStillAndAchieveHeading() =
    default;

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vTarget, m_fDesiredHeading,
                    m_fTargetRadius,
                    m_fHeadingChangeRateFrac,
                    m_fHeadingTolerance);
}

int32 Self::GetTaskType() const { return 904; }

CTask* Self::CreateSubTask(int32 type) {
    switch (type) {
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 0, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 900:
        return MakeGoToPoint(this);
    case 902:
        return MakeAchieveHeading(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // m_pSubTask is dereferenced even when null (quirk,
    // TERAMATI); the ped is unused.
    switch (CallSlot<int32>(m_pSubTask, 5)) {
    case 203:
        return CreateSubTask(902);
    case 900:
        return CreateSubTask(203);
    case 902:
        return CreateSubTask(1302); // nullptr
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    m_bNewTarget = false;
    // Inline 900 construction, duplicated from
    // CreateSubTask rather than called (TERAMATI); the ped
    // is unused, so there is no leave-car branch.
    return MakeGoToPoint(this);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bNewTarget)
        return CallSlot<CTask*>(this, 11, ped);
    // m_pSubTask is dereferenced even when null (quirk,
    // TERAMATI).
    if (CallSlot<int32>(m_pSubTask, 5) == 900)
        At<int32>(m_pSubTask, 0x10) = m_iMoveState;
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 904) {
        ExtClassSerializeError(904, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    SaveValue<CVector>(m_vTarget);
    // Only the desired heading is saved; radius/rate/
    // tolerance are dropped (quirk, TERAMATI).
    SaveValue<float>(m_fDesiredHeading);
}

CTask* Self::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const CVector target = LoadValue<CVector>();
    const float desiredHeading = LoadValue<float>();
    return new Self(moveState, target, desiredHeading,
                    goToTargetRadius, headingChangeRateFrac,
                    headingTolerance);
}
