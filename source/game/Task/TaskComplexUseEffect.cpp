#include "TaskComplexUseEffect.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw field
// offsets: entity/ped matrix ptr +0x18 (position at
// matrix+0x30, else entity+0x08); subtask target x/y
// floats +0x20/+0x24 (name BELUM TERBUKTI, read only
// when the subtask type is 915, whose class name is also
// BELUM TERBUKTI); event entity ptr +0x18 (field name
// BELUM TERBUKTI for event types 2/3); that entity's
// move-state int +0x550 (INFERENSI m_eMoveState, cf.
// Ped.h); ped type int +0x720 (INFERENSI m_nPedType,
// 6 = cop INFERENSI); wanted int +0x2C (name BELUM
// TERBUKTI). Virtual slots read raw: subtask
// MakeAbortable slot 7, GetTaskType slot 5; event
// GetEventType slot 2 (cf. Events/Event.h).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
bool ExtDeRegisterPed(void* manager, void* ped, void* attractor)
    asm("_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13"
        "CPedAttractor");
const void* ExtGetRelevantAttractor(const void* manager,
                                    const void* ped,
                                    const void* effect,
                                    const void* entity)
    asm("_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4"
        "CPedPK9C2dEffectPK7CEntity");
void* ExtRegisterPedWithAttractor(void* manager, void* ped,
                                  void* effect, void* entity,
                                  int32 moveState)
    asm("_ZN20CPedAttractorManager24RegisterPedWithAttractorEP4"
        "CPedP9C2dEffectP7CEntityi");
void* ExtGetTaskForPed(const void* attractor, void* ped)
    asm("_ZNK13CPedAttractor13GetTaskForPedEP4CPed");
int32 ExtScriptedGetIndex(const void* effect)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
void* ExtFindPlayerWanted(int32 player)
    asm("_Z16FindPlayerWantedi");
int32 ExtCanCopJoinPursuit(const void* wanted, void* ped)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");

// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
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

// Entity position, inlined at both call sites in
// MakeAbortable (TERAMATI).
const float* EntityPos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x8;
    return reinterpret_cast<const float*>(base);
}

// 2D squared distance to the subtask target; the +0.0f
// and the >= compare (NaN falls through) match the
// original fmadd/fadd/fcmp sequence (TERAMATI).
bool FarFromSubTaskTarget(const void* entity,
                          const void* subTask) {
    const float* pos = EntityPos(entity);
    const float dx = pos[0] - At<float>(subTask, 0x20);
    const float dy = pos[1] - At<float>(subTask, 0x24);
    return dx * dx + dy * dy + 0.0f >= 2.25f;
}

// Inline CTaskSimpleNone, size 0x10 (TERAMATI).
CTask* MakeNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtNone + 0x10;
    return static_cast<CTask*>(task);
}

// Raw vtable-slot calls. The bool results are tested by
// bit 0 only in the original (tbz), so the slots are
// declared returning int32 and masked (quirk, TERAMATI).
int32 CallMakeAbortable(void* subTask, CPed* ped,
                        int32 priority, const CEvent* event) {
    using Fn = int32 (*)(void*, CPed*, int32, const CEvent*);
    void** vtable = At<void**>(subTask, 0);
    return reinterpret_cast<Fn>(vtable[7])(subTask, ped,
                                           priority, event);
}
int32 CallGetTaskType(const void* subTask) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(subTask, 0);
    return reinterpret_cast<Fn>(vtable[5])(subTask);
}
int32 CallGetEventType(const CEvent* event) {
    using Fn = int32 (*)(const CEvent*);
    void* const* vtable = At<void* const*>(event, 0);
    return reinterpret_cast<Fn>(vtable[2])(event);
}

using Self = CTaskComplexUseEffect;

} // namespace

// 0x5F3E64
Self::CTaskComplexUseEffect(C2dEffect* effect, CEntity* entity)
    : m_pEffect(effect), m_pEntity(entity),
      m_pAttractor(nullptr), m_pPed(nullptr), m_iMoveState(4),
      m_bAbort(false) {
    if (m_pEntity)
        ExtRegisterReference(m_pEntity,
                             reinterpret_cast<void**>(&m_pEntity));
}

// 0x5F9ABC (D1/D2), 0x5F3ED8 (D0)
Self::~CTaskComplexUseEffect() {
    if (m_pPed && m_pAttractor)
        ExtDeRegisterPed(ExtGetPedAttractorManager(), m_pPed,
                         m_pAttractor);
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

// 0x5FBEBC. Only effect/entity carry over (quirk).
CTask* Self::Clone() const {
    return new Self(m_pEffect, m_pEntity);
}

// 0x5FBF30
int32 Self::GetTaskType() const {
    return 233;
}

// 0x5F3F3C
bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // No null check on m_pSubTask (quirk, TERAMATI).
    if (!(CallMakeAbortable(m_pSubTask, ped, priority, event) &
          1))
        return false;
    ExtDeRegisterPed(ExtGetPedAttractorManager(), ped,
                     m_pAttractor);
    m_pAttractor = nullptr;
    m_pPed = nullptr; // no CleanUpOldReference (quirk)
    if (!event)
        return true;
    if (CallGetTaskType(m_pSubTask) != 915)
        return true;
    const int32 eventType = CallGetEventType(event);
    if ((eventType | 1) != 3) // types 2 and 3 only
        return true;
    if (FarFromSubTaskTarget(ped, m_pSubTask))
        return true;
    const void* entity = At<const void*>(event, 0x18);
    if (!entity)
        return true;
    if (FarFromSubTaskTarget(entity, m_pSubTask))
        return true;
    if (At<int32>(entity, 0x550) == 1)
        m_bAbort = true;
    return true;
}

// 0x5F4070
CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pAttractor)
        return nullptr;
    const void* relevant = ExtGetRelevantAttractor(
        ExtGetPedAttractorManager(), ped, m_pEffect, m_pEntity);
    if (relevant != m_pAttractor)
        return nullptr;
    return static_cast<CTask*>(ExtGetTaskForPed(relevant, ped));
}

// 0x5F40C8
CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (m_pPed)
        ExtCleanUpOldReference(
            m_pPed, reinterpret_cast<void**>(&m_pPed));
    m_pPed = ped;
    if (m_pPed)
        ExtRegisterReference(m_pPed,
                             reinterpret_cast<void**>(&m_pPed));
    if (m_bAbort) {
        m_pAttractor = nullptr; // no deregister (quirk)
        return MakeNone();
    }
    if (!m_pEntity && ExtScriptedGetIndex(m_pEffect) < 0) {
        m_pAttractor = nullptr;
        return MakeNone();
    }
    m_pAttractor = static_cast<CPedAttractor*>(
        ExtRegisterPedWithAttractor(ExtGetPedAttractorManager(),
                                    ped, m_pEffect, m_pEntity,
                                    m_iMoveState));
    if (!m_pAttractor)
        return MakeNone();
    return static_cast<CTask*>(ExtGetTaskForPed(m_pAttractor, ped));
}

// 0x5F41A8
CTask* Self::ControlSubTask(CPed* ped) {
    if (At<int32>(ped, 0x720) == 6) {
        // FindPlayerWanted(-1) is called twice (TERAMATI).
        if (At<int32>(ExtFindPlayerWanted(-1), 0x2C) != 0 &&
            (ExtCanCopJoinPursuit(ExtFindPlayerWanted(-1), ped) &
             1) &&
            (CallMakeAbortable(m_pSubTask, ped, 1, nullptr) & 1)) {
            ExtDeRegisterPed(ExtGetPedAttractorManager(), ped,
                             m_pAttractor);
            return nullptr; // pointers not cleared (quirk)
        }
    }
    if (m_pAttractor)
        return static_cast<CTask*>(
            ExtGetTaskForPed(m_pAttractor, ped));
    return CreateFirstSubTask(ped); // virtual, slot 11
}
