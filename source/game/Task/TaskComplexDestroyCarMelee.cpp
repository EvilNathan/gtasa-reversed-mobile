#include "TaskComplexDestroyCarMelee.h"

#include <cmath>

#include "TaskComplexGoToPointAndStandStill.h" // already reversed (903)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 inline position (matrix ptr at +0x18,
// position at matrix+0x30), vehicle +0x32 int16 model
// index, +0x68 CVector (move speed, INFERENSI), +0x634
// float health (INFERENSI, same offset DestroyCar compares
// against 0); ped +0x586 byte bit5 (set = pause instead of
// seeking, name BELUM TERBUKTI), +0x6C8 float heading
// (INFERENSI), +0x730 weapon slots (0x20 stride, type int
// at +0x00), +0x8DC current weapon slot int8; event vtable
// slot 2 = GetEventType (INFERENSI), event +0x18 entity
// ptr. Model info: ms_modelInfoPtrs[modelIndex] +0x30 col
// model ptr, its +0x24 float is the bounding radius
// (INFERENSI). The original inlines
// CalculateSearchPositionAndRanges and the 202/907/1019
// constructions at every CreateFirst/CreateNext/Control
// site; the shared helpers below are behaviourally
// identical (same reads, writes and external calls).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcess(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing
// vtables.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtFightingControl[]
    asm("_ZTV26CTaskSimpleFightingControl")
    __attribute__((weak));
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32"
        "CEntitySeekPosCalculatorStandardE")
    __attribute__((weak));
extern char vtSeekCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
    __attribute__((weak));
} // extern "C"

using Self = CTaskComplexDestroyCarMelee;

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

// Position via matrix ptr at +0x18 (matrix+0x30), else the
// inline vector at +0x08 (TERAMATI at every call site).
const float* PosPtr(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x08);
    return reinterpret_cast<const float*>(base);
}
// (dx*dx + dy*dy) + dz*dz with fma on the first sum,
// matching the fmadd/fadd order in the binary (TERAMATI).
// The original reloads the vehicle position; m_vecTargetPos
// was just set from it by CalculateSearchPositionAndRanges.
float DistSqToPed(const Self* self, const CPed* ped) {
    const float* pos = PosPtr(ped);
    const float dx = self->m_vecTargetPos.x - pos[0];
    const float dy = self->m_vecTargetPos.y - pos[1];
    const float dz = self->m_vecTargetPos.z - pos[2];
    return std::fma(dx, dx, dy * dy) + dz * dz;
}
bool PedFlag586Bit5(const CPed* ped) {
    return At<uint8>(ped, 0x586) & 0x20;
}

// 202: a stack stand-still is processed first, the pause
// timer is stamped when it was -1, then the pause task
// with duration 100 (TERAMATI). Bytes +0x1A..0x1B of the
// pause task stay allocation garbage (quirk).
CTask* MakePause(Self* self, CPed* ped) {
    alignas(8) char standStill[0x28];
    ExtStandStillCtor(standStill, 0, false, false, 8.0f);
    ExtStandStillProcess(standStill, ped);
    ExtStandStillDtor(standStill);
    if (self->m_pauseTimer == -1)
        self->m_pauseTimer =
            static_cast<int32>(timeInMilliseconds);
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtPause);
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) = 100;
    return static_cast<CTask*>(task);
}

// 907: seek entity, built inline (TERAMATI). The high
// nibble of byte +0x5C and bytes +0x4E..0x4F keep whatever
// the allocation contained (quirk).
CTask* MakeSeekEntity(Self* self) {
    self->m_pauseTimer = -1;
    void* task = ExtTaskNew(0x60);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtSeekEntity);
    At<void*>(task, 0x18) = self->m_pTargetVehicle;
    At<int32>(task, 0x20) = 50000;
    At<int32>(task, 0x24) = 1000;
    At<float>(task, 0x28) = 1.0f;
    At<float>(task, 0x2C) = 2.0f;
    At<float>(task, 0x30) = 0.0f;
    At<float>(task, 0x34) = 2.0f;
    At<void*>(task, 0x38) = nullptr;
    At<uint16>(task, 0x40) = 0;
    At<uint64>(task, 0x44) = 0;
    At<uint16>(task, 0x4C) = 0;
    SetVTable(static_cast<uint8*>(task) + 0x50,
              vtSeekCalculator);
    At<int32>(task, 0x58) = 6;
    At<uint8>(task, 0x5C) =
        static_cast<uint8>((At<uint8>(task, 0x5C) & 0xF0) | 3);
    if (self->m_pTargetVehicle)
        ExtRegisterReference(self->m_pTargetVehicle,
                             At<void**>(task, 0x18));
    return static_cast<CTask*>(task);
}

// 1019: fighting control, built inline (TERAMATI). Byte
// +0x11 and bytes +0x34..0x37 stay allocation garbage
// (quirk).
CTask* MakeFightingControl(Self* self) {
    self->m_pauseTimer = -1;
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtFightingControl);
    At<uint8>(task, 0x10) = 0;
    At<uint16>(task, 0x12) = 0;
    At<void*>(task, 0x18) = self->m_pTargetVehicle;
    if (self->m_pTargetVehicle)
        ExtRegisterReference(self->m_pTargetVehicle,
                             At<void**>(task, 0x18));
    At<float>(task, 0x20) = self->m_fAttackAngle;
    At<float>(task, 0x24) = self->m_fAttackRange;
    At<uint64>(task, 0x28) = 0x3F800000; // 1.0f, then 0
    At<int32>(task, 0x30) = 0;
    return static_cast<CTask*>(task);
}

// CreateNext 202/1019 with ped flag bit5 set: pause until
// 3001 ms have elapsed since m_pauseTimer, then end the
// task (TERAMATI; unsigned comparison).
CTask* PauseOrEnd(Self* self, CPed* ped) {
    if (self->m_pauseTimer != -1 &&
        static_cast<uint32>(timeInMilliseconds -
                            static_cast<uint32>(
                                self->m_pauseTimer)) >= 3001) {
        self->m_pauseTimer = -1;
        return nullptr;
    }
    return MakePause(self, ped);
}

int32 EventType(const CEvent* event) {
    using GetEventType = int32 (*)(const void*);
    auto getType = reinterpret_cast<GetEventType>(
        At<void*>(At<void*>(event, 0), 0x10));
    return getType(event);
}

} // namespace

Self::CTaskComplexDestroyCarMelee(CVehicle* targetVehicle)
    : m_bAbortAtLeisure(false),
      m_bNewTarget(false),
      m_pTargetVehicle(targetVehicle),
      m_vecTargetPos(0.0f, 0.0f, 0.0f),
      m_fAttackRange(0.0f),
      // m_fAttackAngle deliberately left uninitialised
      // (quirk, TERAMATI).
      m_fArriveRange(0.0f),
      m_nLastAttackTime(0),
      m_pauseTimer(-1) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexDestroyCarMelee() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Only the target survives the clone (TERAMATI).
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 1004; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2)
        // No null check on m_pSubTask (quirk, TERAMATI).
        return m_pSubTask->MakeAbortable(ped, priority, event);
    if (priority != 1) {
        m_bAbortAtLeisure = true;
        return false;
    }
    if (event) {
        if (EventType(event) == 1 && m_pTargetVehicle &&
            At<void*>(event, 0x18) == m_pTargetVehicle) {
            // Vehicle velocity (INFERENSI): a stationary
            // vehicle, or one moving slowly (< 0.15, from
            // the 0.0225 squared compare) towards the ped,
            // keeps the task (TERAMATI).
            CVector velocity =
                At<CVector>(m_pTargetVehicle, 0x68);
            const float speedSq = std::fma(
                velocity.z, velocity.z,
                std::fma(velocity.x, velocity.x,
                         velocity.y * velocity.y));
            if (speedSq == 0.0f)
                return false;
            if (speedSq < 0.0225f) {
                velocity.Normalise();
                const float* pedPos = PosPtr(ped);
                const float* vehPos =
                    PosPtr(m_pTargetVehicle);
                const float dot =
                    std::fma(pedPos[0] - vehPos[0], velocity.x,
                             (pedPos[1] - vehPos[1]) *
                                 velocity.y) +
                    (pedPos[2] - vehPos[2]) * velocity.z;
                if (dot > 0.0f)
                    return false;
            }
        }
        // The type is queried again even on the type-1
        // path above (quirk, TERAMATI). Event type names
        // BELUM TERBUKTI.
        if (EventType(event) == 56 && m_pTargetVehicle &&
            At<void*>(event, 0x18) == m_pTargetVehicle)
            return false;
    }
    return m_pSubTask->MakeAbortable(ped, 1, event);
}

void Self::CalculateSearchPositionAndRanges(CPed* ped) {
    const float* vehPos = PosPtr(m_pTargetVehicle);
    m_vecTargetPos.x = vehPos[0];
    m_vecTargetPos.y = vehPos[1];
    m_vecTargetPos.z = vehPos[2];
    const int16 modelIndex = At<int16>(m_pTargetVehicle, 0x32);
    const void* colModel =
        At<void*>(modelInfoPtrs[modelIndex], 0x30);
    const float range = At<float>(colModel, 0x24) + 0.35f;
    m_fAttackRange = range;
    m_fArriveRange = range;
    const float* pedPos = PosPtr(ped);
    // atan2f(dx, -dy): argument order TERAMATI at 0x5EA63C..
    // 0x5EA650 (s0 = pedX - targetX, s1 = -(pedY - targetY));
    // triage r13 obj+0x38 diffs in waves 9/10 were this swap.
    m_fAttackAngle =
        std::atan2(pedPos[0] - m_vecTargetPos.x,
                   -(pedPos[1] - m_vecTargetPos.y));
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 202:
        return MakePause(this, ped);
    case 903:
        m_pauseTimer = -1;
        return new CTaskComplexGoToPointAndStandStill(
            6, m_vecTargetPos, 0.25f, 0.5f, false, false);
    case 907:
        return MakeSeekEntity(this);
    case 1019:
        return MakeFightingControl(this);
    case 1302:
        m_pauseTimer = -1;
        return nullptr;
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_bNewTarget = false;
    // Weapon info computed (skill hardcoded 1) and
    // discarded (quirk, TERAMATI).
    const int32 slot = At<int8>(ped, 0x8DC);
    ExtGetWeaponInfo(At<int32>(ped, 0x730 + slot * 32), 1);
    CalculateSearchPositionAndRanges(ped);
    if (DistSqToPed(this, ped) <=
        m_fArriveRange * m_fArriveRange) {
        const float* pedPos = PosPtr(ped);
        At<float>(ped, 0x6C8) = ExtGetRadianAngleBetweenPoints(
            m_vecTargetPos.x, m_vecTargetPos.y, pedPos[0],
            pedPos[1]);
        return MakeFightingControl(this);
    }
    return PedFlag586Bit5(ped) ? MakePause(this, ped)
                               : MakeSeekEntity(this);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_bAbortAtLeisure)
        return nullptr;
    // No null check on m_pSubTask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 202:
    case 1019:
        if (PedFlag586Bit5(ped))
            return PauseOrEnd(this, ped);
        // Seek unconditionally, no distance test (quirk,
        // TERAMATI).
        CalculateSearchPositionAndRanges(ped);
        return MakeSeekEntity(this);
    case 903:
        CalculateSearchPositionAndRanges(ped);
        // Strict < here, unlike CreateFirst's <= (quirk,
        // TERAMATI).
        if (DistSqToPed(this, ped) <
            m_fArriveRange * m_fArriveRange)
            return MakeFightingControl(this);
        // Pause directly, no 3001 ms end check (TERAMATI).
        return PedFlag586Bit5(ped) ? MakePause(this, ped)
                                   : MakeSeekEntity(this);
    case 907:
        return MakeFightingControl(this);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bNewTarget)
        return CreateFirstSubTask(ped); // virtual, slot 11
    // No null check on the vehicle (quirk, TERAMATI).
    if (At<float>(m_pTargetVehicle, 0x634) <= 0.0f)
        return nullptr;
    CTask* subTask = m_pSubTask;
    switch (subTask->GetTaskType()) {
    case 903:
    case 907:
        CalculateSearchPositionAndRanges(ped);
        // >= keeps the subtask here, unlike CreateNext's <
        // (quirk, TERAMATI). No MakeAbortable check before
        // switching (TERAMATI).
        if (DistSqToPed(this, ped) >=
            m_fArriveRange * m_fArriveRange)
            return subTask;
        return MakeFightingControl(this);
    case 1019: {
        CalculateSearchPositionAndRanges(ped);
        if (std::sqrt(DistSqToPed(this, ped)) <=
            m_fAttackRange + 0.6f) {
            // Refresh the fighting control's angle/range
            // in place (TERAMATI).
            At<float>(subTask, 0x20) = m_fAttackAngle;
            At<float>(subTask, 0x24) = m_fAttackRange;
            return subTask;
        }
        return MakeSeekEntity(this);
    }
    default:
        return subTask;
    }
}
