#include "TaskSimpleThrowControl.h"

#include "TaskSimpleThrowProjectile.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// CPed: +0x08 position, +0x18 matrix pointer (position at
// matrix+0x30), +0x538 ped intelligence pointer (its task
// manager is at +0x08), +0x6C8 float heading written by
// ProcessPed (name INFERENSI, desired/target heading; the
// current heading read elsewhere is +0x6C4). CEntity: +0x08
// position, +0x18 matrix pointer. Secondary-task virtuals
// are called through the vtable (GetTaskType slot +0x28,
// MakeAbortable slot +0x38) exactly as the original does,
// including the unchecked dereferences.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// eMoveState argument; only the value 1 (PEDMOVE_STILL) is
// ever passed here.
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void* ExtGetTaskThrow(const void* intelligence)
    asm("_ZNK16CPedIntelligence12GetTaskThrowEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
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
    const void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        return At<CVector>(matrix, 0x30);
    return At<CVector>(entity, 0x8);
}

int32 SecondaryTaskType(void* task) {
    using Fn = int32 (*)(const void*);
    const auto fn = reinterpret_cast<Fn>(
        At<void*>(At<void*>(task, 0), 0x28));
    return fn(task);
}
bool SecondaryMakeAbortable(void* task, CPed* ped, int32 priority,
                            const CEvent* event) {
    using Fn = bool (*)(void*, void*, int32, const void*);
    const auto fn = reinterpret_cast<Fn>(
        At<void*>(At<void*>(task, 0), 0x38));
    return fn(task, ped, priority, event);
}

constexpr int32 kThrowProjectileType = 1018; // 0x3FA

} // namespace

using Self = CTaskSimpleThrowControl;

Self::CTaskSimpleThrowControl(CEntity* target,
                              const CVector* targetPos)
    : m_bIsFinished(false), m_bStartedThrowTask(false),
      m_pTargetEntity(target), m_vecTargetPos() {
    if (m_pTargetEntity)
        ExtRegisterReference(m_pTargetEntity,
                             reinterpret_cast<void**>(
                                 &m_pTargetEntity));
    if (targetPos)
        m_vecTargetPos = *targetPos;
}

Self::~CTaskSimpleThrowControl() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(m_pTargetEntity,
                               reinterpret_cast<void**>(
                                   &m_pTargetEntity));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetEntity, &m_vecTargetPos);
}

int32 Self::GetTaskType() const { return 1021; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    void* intelligence = At<void*>(ped, 0x538);
    if (!ExtGetTaskThrow(intelligence))
        return true;
    // Secondary fetched and dereferenced unchecked (quirk);
    // priority is forwarded, never inspected here.
    void* secondary = ExtGetTaskSecondary(
        static_cast<uint8*>(intelligence) + 0x8, 0);
    return SecondaryMakeAbortable(secondary, ped, priority,
                                  event);
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    ExtSetMoveState(ped, 1);
    void* intelligence = At<void*>(ped, 0x538);
    void* taskManager = static_cast<uint8*>(intelligence) + 0x8;
    if (ExtGetTaskSecondary(taskManager, 0)) {
        void* secondary = ExtGetTaskSecondary(taskManager, 0);
        if (SecondaryTaskType(secondary) !=
            kThrowProjectileType) {
            void* other = ExtGetTaskSecondary(taskManager, 0);
            SecondaryMakeAbortable(other, ped, 1, nullptr);
            return false;
        }
    } else {
        if (m_bStartedThrowTask)
            return true;
        // Inlined CTaskSimpleThrowProjectile construction in
        // the original (alloc 0x38, same field/register/timer
        // order); reused here as the reversed class.
        auto* throwTask = new CTaskSimpleThrowProjectile(
            m_pTargetEntity, m_vecTargetPos);
        ExtSetTaskSecondary(taskManager, throwTask, 0);
        m_bStartedThrowTask = true;
    }
    auto* throwTask = static_cast<CTaskSimpleThrowProjectile*>(
        ExtGetTaskThrow(intelligence));
    const bool vecZero = m_vecTargetPos.x == 0.0f &&
                         m_vecTargetPos.y == 0.0f &&
                         m_vecTargetPos.z == 0.0f;
    const CVector* syncPos = vecZero ? nullptr : &m_vecTargetPos;
    const CVector* headingPos = nullptr;
    if (m_pTargetEntity)
        headingPos = &EntityPos(m_pTargetEntity);
    else if (syncPos)
        headingPos = syncPos;
    if (headingPos) {
        const CVector& pedPos = EntityPos(ped);
        At<float>(ped, 0x6C8) =
            std::atan2(-(headingPos->x - pedPos.x),
                       headingPos->y - pedPos.y);
    }
    if (!m_bStartedThrowTask)
        return false;
    // GetTaskThrow() result dereferenced unchecked (quirk).
    if (throwTask->m_bIsFinished)
        return true;
    if (!syncPos)
        return false;
    throwTask->m_vecTargetPos = *syncPos;
    return false;
}
