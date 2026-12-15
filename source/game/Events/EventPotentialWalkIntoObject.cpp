#include "EventPotentialWalkIntoObject.h"

#include <cstdint>

// CEventPotentialWalkIntoObject reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x446C34..0x446E5C and 0x44D2C4..0x44D3B8. Status: reversed,
// NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - TakesPriorityOver always returns true; the other event is
//    never inspected.
//  - AffectsPed rejects a player ped outright (IsPlayer bit 0),
//    before IsAlive (also bit 0 only) is even consulted.
//  - Then, in order: null object, m_iMoveState == 1, ped
//    attached to something (ped+0x150), object attached to this
//    ped (object+0x150 == ped), and object flag bit 5 at +0x64
//    (bDoorPhysics, INFERENSI name) each reject.
//  - The object's collision bounding box (modelInfo col model
//    at +0x30, min/max floats at +0x00) must span at least
//    0.01f (literal at 0x7109B4) on every axis, with no fabs:
//    an inverted or NaN extent rejects (fcmp/b.lt), hence
//    !(extent >= 0.01f) below. Model index, modelInfo and col
//    model are all dereferenced unchecked.
//  - Finally the ped's active task is consulted: no task means
//    the event affects the ped. A type-939 task
//    (CTaskComplexAvoidEntity, INFERENSI name from its reversed
//    header) whose entity (+0x18) is this object, or a
//    type-510 task (CTaskComplexWalkRoundObject, INFERENSI)
//    whose object (+0x28) is this object, rejects. GetTaskType
//    (vtable slot 5, INFERENSI name) is called twice when the
//    first check does not reject (quirk TERAMATI).
//  - CloneEditable goes through the parameter ctor, resetting
//    the CEvent/CEventEditableResponse base fields (the base
//    Clone() then copies the editable fields back over); a
//    full event pool makes the original construct on nullptr
//    (operator new is noexcept and unchecked).
//
// CPed/CObject/CTask stay opaque; fields are reached by DWARF
// offset and functions called through asm-labelled externals,
// like the other reversed classes. CPed +0x538 is
// m_pPedIntelligence (its +0x08 the task manager) and +0x150
// is CPhysical::m_pAttachToEntity; CObject +0x32 is
// CEntity::m_nModelIndex (INFERENSI names from the reversed
// Ped.h / Entity.h, offsets TERAMATI).

namespace ext {

// 0xB666E0, CBaseModelInfo* array (defined in ModelInfo.cpp).
extern void* g_modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// Bool returns are read as uintptr_t: the original tests only
// bit 0 of IsPlayer/IsAlive.
uintptr_t CPed__IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
uintptr_t CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CTask vtable slot 5 (+0x28) is GetTaskType (INFERENSI name
// from the reversed CTask layout; slot TERAMATI).
int32 taskType(const void* task) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = field<void* const*>(task, 0);
    return reinterpret_cast<Fn>(vtable[5])(task);
}

} // namespace

CEventPotentialWalkIntoObject::CEventPotentialWalkIntoObject(
    CObject* object, int32 moveState)
    : m_pObject(object), m_iMoveState(moveState) {
    if (m_pObject)
        ext::CEntity__RegisterReference(m_pObject, &m_pObject);
}

CEventPotentialWalkIntoObject::~CEventPotentialWalkIntoObject() {
    if (m_pObject)
        ext::CEntity__CleanUpOldReference(m_pObject, &m_pObject);
}

int32 CEventPotentialWalkIntoObject::GetEventType() const {
    return 44;
}

int32 CEventPotentialWalkIntoObject::GetEventPriority() const {
    return 27;
}

int32 CEventPotentialWalkIntoObject::GetLifeTime() const {
    return 0;
}

CEvent* CEventPotentialWalkIntoObject::CloneEditable() const {
    return new CEventPotentialWalkIntoObject(m_pObject,
                                             m_iMoveState);
}

bool CEventPotentialWalkIntoObject::TakesPriorityOver(
    const CEvent&) const {
    return true;
}

bool CEventPotentialWalkIntoObject::AffectsPed(CPed* ped) const {
    if (ext::CPed__IsPlayer(ped) & 1)
        return false;
    if (!(ext::CPed__IsAlive(ped) & 1))
        return false;
    if (!m_pObject)
        return false;
    if (m_iMoveState == 1)
        return false;
    if (field<const void*>(ped, 0x150)) // m_pAttachToEntity
        return false;
    if (field<const void*>(m_pObject, 0x150) == ped)
        return false;
    // Object flag bit 5 at +0x64 (bDoorPhysics, INFERENSI name).
    if (field<uint8>(m_pObject, 0x64) & 0x20)
        return false;

    // Bounding-box extents, each at least 0.01f, no fabs;
    // NaN rejects (quirk TERAMATI, see header comment).
    int16 modelIndex = field<int16>(m_pObject, 0x32);
    const void* modelInfo = ext::g_modelInfoPtrs[modelIndex];
    const float* bounds = reinterpret_cast<const float*>(
        field<const char*>(modelInfo, 0x30));
    if (!(bounds[3] - bounds[0] >= 0.01f))
        return false;
    if (!(bounds[4] - bounds[1] >= 0.01f))
        return false;
    if (!(bounds[5] - bounds[2] >= 0.01f))
        return false;

    const char* taskManager = field<const char*>(ped, 0x538) + 0x08;
    void* task = ext::CTaskManager__GetActiveTask(taskManager);
    if (!task)
        return true;
    if (taskType(task) == 939 &&
        field<const void*>(task, 0x18) == m_pObject)
        return false;
    if (taskType(task) == 510 &&
        field<const void*>(task, 0x28) == m_pObject)
        return false;
    return true;
}
