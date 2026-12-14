#include "TaskComplexGoToPointAndStandStill.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Entity
// position: +0x08, or matrix (+0x18) + 0x30 when a matrix
// is present; matrix forward vector at matrix + 0x10.
// Ped: +0x584 flag qword (bit 8 = in vehicle, INFERENSI
// from the 704 leave-car branches), +0x638 float compared
// against 0.01 (speed, INFERENSI), +0x708 vehicle pointer.
// Go-to-point subtask: +0x10 move state, +0x14 target,
// +0x20 radius, +0x24/+0x25 flag bytes (bit 3 of +0x25 =
// mustOverShootTarget, bit 4 = trackingEntity, bit 2 =
// the success flag read back by CreateNextSubTask; names
// INFERENSI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a,
                     bool b, bool c)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Raw virtual call by vtable slot (GetTaskType 5,
// MakeAbortable 7).
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self = CTaskComplexGoToPointAndStandStill;

// Squared-threshold form of SelectMoveState, as inlined
// at the call sites (the threshold constants in .rodata
// are already squared: 100.0f at 0x738F6C for move state
// 7, 1.0e16f at 0x76096C for move state 6 — TERAMATI).
// NaN distance differs by path (TERAMATI): the
// out-of-line SelectMoveState selects 4 (b.ge falls
// through), the inlined copies keep 7 (csel lt).
void SelectMoveStateSq(void* subTask, const CPed* ped,
                       float slowDownDistance,
                       float thresholdSq, bool outOfLine) {
    const CVector& pos = EntityPos(ped);
    const CVector& target = At<CVector>(subTask, 0x14);
    const float dx = pos.x - target.x;
    const float dy = pos.y - target.y;
    const float distSq = dx * dx + dy * dy;
    int32 moveState = 7;
    if (distSq < thresholdSq)
        moveState = 6;
    if (outOfLine
            ? !(distSq >= slowDownDistance * slowDownDistance)
            : distSq < slowDownDistance * slowDownDistance)
        moveState = 4;
    At<int32>(subTask, 0x10) = moveState;
}

void MaybeSelectMoveState(const Self* self, void* subTask,
                          const CPed* ped) {
    if (self->m_iMoveState == 7)
        SelectMoveStateSq(subTask, ped,
                          self->m_fSlowDownDistance, 100.0f, false);
    else if (self->m_iMoveState == 6)
        SelectMoveStateSq(subTask, ped,
                          self->m_fSlowDownDistance, 1.0e16f, false);
}

// Inline CTaskSimplePause ctor (TERAMATI): +0x10 null,
// +0x18 halfword 0, +0x1C pause time 1.
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) =
        vtPause ? static_cast<void*>(vtPause + 0x10) : nullptr;
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) = 1;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleGoToPoint ctor (TERAMATI): the vtable
// is first set to CTaskSimpleGoTo's, then overwritten with
// CTaskSimpleGoToPoint's; the upper bits of both flag
// bytes keep whatever the allocation contained.
CTask* MakeGoToPoint(const Self* self, CPed* ped) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) =
        vtGoTo ? static_cast<void*>(vtGoTo + 0x10) : nullptr;
    At<int32>(task, 0x10) = self->m_iMoveState;
    At<CVector>(task, 0x14) = self->m_vTarget;
    At<float>(task, 0x20) = self->m_fTargetRadius;
    At<uint8>(task, 0x24) &= 0xC0;
    uint8 flags = At<uint8>(task, 0x25) & ~0x1F;
    if (self->m_bMustOverShootTarget)
        flags |= 0x08;
    At<uint8>(task, 0x25) = flags;
    At<void*>(task, 0) = vtGoToPoint
                             ? static_cast<void*>(vtGoToPoint +
                                                  0x10)
                             : nullptr;
    if (self->m_bTrackingEntity)
        At<uint8>(task, 0x25) |= 0x10;
    MaybeSelectMoveState(self, task, ped);
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill(int32 time, bool b, float radius) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, b, radius);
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

const float Self::ms_fTargetRadius = 0.5f;
const float Self::ms_fSlowDownDistance = 2.0f;

Self::CTaskComplexGoToPointAndStandStill(
    int32 moveState, const CVector& target,
    float targetRadius, float slowDownDistance,
    bool mustOverShootTarget, bool stopExactly)
    : m_iMoveState(moveState) {
    // The other flag bits keep whatever the allocation
    // contained (quirk, TERAMATI); the inlined SetTarget
    // compares against the uninitialised target/slow-down
    // members and does not compare the radius.
    m_bMustOverShootTarget = mustOverShootTarget;
    m_bStopExactly = stopExactly;
    if (m_vTarget.x != target.x || m_vTarget.y != target.y ||
        m_vTarget.z != target.z ||
        m_fSlowDownDistance != slowDownDistance) {
        m_vTarget = target;
        m_fTargetRadius = targetRadius;
        m_fSlowDownDistance = slowDownDistance;
        m_bNewTarget = true;
    }
    if (m_bStopExactly) {
        m_bMustOverShootTarget = false;
        // NaN radius: kept when moveState < 5, replaced
        // by 1.0 when moveState >= 5 (TERAMATI branch
        // shapes).
        if (moveState >= 5) {
            if (!(m_fTargetRadius >= 1.0f))
                m_fTargetRadius = 1.0f;
        } else if (m_fTargetRadius < 0.5f) {
            m_fTargetRadius = 0.5f;
        }
        m_fSlowDownDistance = 0.0f;
    }
}

Self::~CTaskComplexGoToPointAndStandStill() = default;

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vTarget, m_fTargetRadius,
                    m_fSlowDownDistance,
                    m_bMustOverShootTarget, m_bStopExactly);
}

int32 Self::GetTaskType() const { return 903; }

void Self::SelectMoveState(CTaskSimpleGoToPoint* subTask,
                           CPed* ped, float slowDownDistance,
                           float thresholdDistance) const {
    SelectMoveStateSq(subTask, ped, slowDownDistance,
                      thresholdDistance * thresholdDistance, true);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 202:
        return MakePause();
    case 203: {
        // Stop-exactly arrival from a go-to-point subtask
        // gets a long stand-still whose radius is derived
        // from the ped speed and the forward dot product
        // (TERAMATI arithmetic; field names INFERENSI).
        // The matrix is dereferenced for the forward
        // vector even when null (quirk, TERAMATI).
        if (m_bStopExactly && m_pSubTask &&
            CallSlot<int32>(m_pSubTask, 5) == 900) {
            const float speed = At<float>(ped, 0x638);
            float radius;
            if (speed >= 0.01f) {
                const CVector& pos = EntityPos(ped);
                const void* matrix = At<void*>(ped, 0x18);
                const CVector& forward =
                    At<CVector>(matrix, 0x10);
                const float dot =
                    (m_vTarget.x - pos.x) * forward.x +
                    (m_vTarget.y - pos.y) * forward.y +
                    (m_vTarget.z - pos.z) * forward.z;
                if (dot > 0.01f) {
                    const float t = std::fma(
                        -(dot / (speed * 0.5f)), timeStep,
                        timeStep);
                    radius = 50.0f / t;
                    if (radius > 16.0f)
                        radius = 16.0f;
                } else {
                    radius = 16.0f;
                }
            } else {
                radius = 8.0f;
            }
            return MakeStandStill(2000, true, radius);
        }
        return MakeStandStill(1, false, 8.0f);
    }
    case 704: {
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, false,
                        true);
        return static_cast<CTask*>(task);
    }
    case 900:
        return MakeGoToPoint(this, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask is dereferenced even when null (quirk,
    // TERAMATI).
    switch (CallSlot<int32>(m_pSubTask, 5)) {
    case 203:
        return CreateSubTask(1302, ped);
    case 900:
        m_bWasSuccessful =
            (At<uint8>(m_pSubTask, 0x25) >> 2) & 1;
        return CreateSubTask(203, ped);
    case 704:
        return CreateSubTask(
            (At<uint8>(ped, 0x585) & 1) ? 1302 : 900, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_bNewTarget = false;
    return CreateSubTask(
        (At<uint64>(ped, 0x584) & 0x100) ? 704 : 900, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bNewTarget) {
        if (CallSlot<bool>(m_pSubTask, 7, ped, int32(1),
                           static_cast<const CEvent*>(nullptr)))
            return CreateFirstSubTask(ped); // virtual, slot 11
        return m_pSubTask;
    }
    if (CallSlot<int32>(m_pSubTask, 5) == 900)
        MaybeSelectMoveState(this, m_pSubTask, ped);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 903) {
        ExtClassSerializeError(903, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    SaveValue<CVector>(m_vTarget);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<float>(m_fSlowDownDistance);
}

CTask* Self::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const CVector target = LoadValue<CVector>();
    // Loaded in the opposite order to Serialize's saves:
    // the first float read becomes the slow-down distance
    // and the second the target radius (quirk, TERAMATI).
    const float slowDownDistance = LoadValue<float>();
    const float targetRadius = LoadValue<float>();
    return new Self(moveState, target, targetRadius,
                    slowDownDistance, false, false);
}
