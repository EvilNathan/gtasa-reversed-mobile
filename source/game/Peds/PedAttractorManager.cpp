#include "PedAttractorManager.h"

#include <cstring>

#include "../Maths/Maths.h" // Multiply3x3 (reversed)

// CPedAttractorManager bodies; see PedAttractorManager.h.
// External dependencies not yet reversed are declared with their
// original mangled names (TERAMATI via PLT/GOT) for dedupe when
// their classes land.

const float CPedAttractorManager::ms_fSearchDistance = 15.0f;
const float CPedAttractorManager::ms_fInfluenceDistance = 10.0f;
const float CPedAttractorManager::ms_fInfluenceCosTheta = 0.25f;

// CScripted2dEffects::GetIndex 0x222F00 PLT; negative = not scripted.
int32 Scripted2dEffectsGetIndex(const C2dEffect* effect)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
// CEventAttractor::IsEffectActive 0x222190 PLT.
bool EventAttractorIsEffectActive(const CEntity* entity,
                                  const C2dEffect* effect)
    asm("_ZN15CEventAttractor14IsEffectActiveEPK7CEntityPK9C2dEffect");
// CWorld::GetIsLineOfSightClear 0x21F9A0 PLT.
bool WorldGetIsLineOfSightClear(const CVector& start, const CVector& end,
                                bool a, bool b, bool c, bool d, bool e,
                                bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
// CPedGeometryAnalyser::IsWanderPathClear 0x21F8A0 PLT.
int32 PedGeometryAnalyserIsWanderPathClear(const CVector& start,
                                           const CVector& end, float radius,
                                           int32 type)
    asm("_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi");
// CTaskManager::FindActiveTaskByType 0x21AEE0 PLT. The manager
// pointer is read from ped+0x538 then +8 (TERAMATI 0x5A3848);
// field names BELUM TERBUKTI.
CTask* TaskManagerFindActiveTaskByType(const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");

// CPedAttractor base ctor 0x59F878, called directly because the
// subclasses are constructed by hand (see header note).
void PedAttractorCtor(CPedAttractor* self, C2dEffect* effect,
                      CEntity* entity, int32 moveState, int32 maxNoOfPeds,
                      float spacing, float achieveQueueTime,
                      float achieveQueueShuffleTime, float arriveRange,
                      float headingRange, float deltaPos, float deltaHeading)
    asm("_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff");

// Subclass vtables (address point = symbol + 0x10).
extern char kVTableAtm[] asm("_ZTV16CPedAtmAttractor");
extern char kVTableSeat[] asm("_ZTV17CPedSeatAttractor");
extern char kVTableStop[] asm("_ZTV17CPedStopAttractor");
extern char kVTablePizza[] asm("_ZTV18CPedPizzaAttractor");
extern char kVTableShelter[] asm("_ZTV20CPedShelterAttractor");
extern char kVTableTriggerScript[] asm("_ZTV26CPedTriggerScriptAttractor");
extern char kVTableLookAt[] asm("_ZTV19CPedLookAtAttractor");
extern char kVTableScripted[] asm("_ZTV21CPedScriptedAttractor");
extern char kVTablePark[] asm("_ZTV17CPedParkAttractor");
extern char kVTableStep[] asm("_ZTV17CPedStepAttractor");

// CPools::ms_pPedAttractorPool 0xBC3C20. Pool layout TERAMATI
// from operator new/delete + RestoreStuffFromMem: objects +0x00,
// flags +0x08 (sign bit = free), size +0x10, firstFree +0x14,
// slot size 0xEC. Member names BELUM TERBUKTI.
struct PedAttractorPool {
    CPedAttractor* objects;
    int8* flags;
    int32 size;
    int32 firstFree;
};
extern PedAttractorPool* g_pedAttractorPool
    asm("_ZN6CPools20ms_pPedAttractorPoolE");

namespace {

// Subtype (attr.q.m_type / GetType) -> array, TERAMATI switch
// tables. Returns nullptr outside 0..9.
SArray<CPedAttractor*>* ArrayForType(CPedAttractorManager& mgr, int32 type) {
    switch (type) {
    case 0: return &mgr.m_atms;
    case 1: return &mgr.m_seats;
    case 2: return &mgr.m_stops;
    case 3: return &mgr.m_pizzas;
    case 4: return &mgr.m_shelters;
    case 5: return &mgr.m_triggerScripts;
    case 6: return &mgr.m_lookAts;
    case 7: return &mgr.m_scripted;
    case 8: return &mgr.m_parks;
    case 9: return &mgr.m_steps;
    default: return nullptr;
    }
}

const SArray<CPedAttractor*>* ArrayForType(const CPedAttractorManager& mgr,
                                           int32 type) {
    return ArrayForType(const_cast<CPedAttractorManager&>(mgr), type);
}

// Member order (seats first), as unrolled in IsPedRegistered-
// WithEffect(ped) / (ped, effect, entity) (TERAMATI offsets).
const SArray<CPedAttractor*>* MemberArrays(const CPedAttractorManager& mgr,
                                           int32 i) {
    const SArray<CPedAttractor*>* arrays[] = {
        &mgr.m_seats,   &mgr.m_atms,    &mgr.m_stops,  &mgr.m_pizzas,
        &mgr.m_shelters, &mgr.m_triggerScripts, &mgr.m_lookAts,
        &mgr.m_scripted, &mgr.m_parks,  &mgr.m_steps,
    };
    return arrays[i];
}

bool ContainsPed(const SArray<CPed*>& array, const CPed* ped) {
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] == ped) {
            return true;
        }
    }
    return false;
}

// CPedAttractor::IsRegisteredWithPed inlined (TERAMATI 0x5A4114).
bool IsRegisteredWithPed(const CPedAttractor& attractor, const CPed* ped) {
    return ContainsPed(attractor.m_attractPeds, ped) ||
           ContainsPed(attractor.m_arrivedPeds, ped);
}

// SArray remove-first inlined (TERAMATI 0x5A2F24 / 0x5A2F8C /
// 0x5A40C0): memmove shift + numEntries--, no element cleanup.
template <typename T>
bool RemoveFirst(SArray<T>& array, const T& value) {
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] == value) {
            std::memmove(&array.dataPtr[i], &array.dataPtr[i + 1],
                         static_cast<std::size_t>(array.numEntries - 1 - i) *
                             sizeof(T));
            array.numEntries--;
            return true;
        }
    }
    return false;
}

// Ped position: matrix pointer at ped+0x18, translation at
// matrix+0x30, fallback ped+0x08 (TERAMATI 0x5A4B08). Names
// BELUM TERBUKTI.
const CVector& PedPos(const CPed* ped) {
    const char* base = reinterpret_cast<const char*>(ped);
    const char* matrix = *reinterpret_cast<char* const*>(base + 0x18);
    if (!matrix) {
        return *reinterpret_cast<const CVector*>(base + 0x8);
    }
    return *reinterpret_cast<const CVector*>(matrix + 0x30);
}

} // namespace

// 0x59F9BC: tail call out.FromMultiply(matrix, effect->m_posn).
void CPedAttractorManager::ComputeEffectPos(const C2dEffect* effect,
                                            const CMatrix& matrix,
                                            CVector& pos) {
    pos.FromMultiply(matrix, effect->m_posn);
}

// 0x59F9CC / 0x59FA18 / 0x5A4A78: Multiply3x3 of the attr dirs.
void CPedAttractorManager::ComputeEffectQueueDir(const C2dEffect* effect,
                                                 const CMatrix& matrix,
                                                 CVector& dir) {
    dir = Multiply3x3(matrix, effect->attr.q.m_queueDir);
}

void CPedAttractorManager::ComputeEffectUseDir(const C2dEffect* effect,
                                               const CMatrix& matrix,
                                               CVector& dir) {
    dir = Multiply3x3(matrix, effect->attr.q.m_useDir);
}

void CPedAttractorManager::ComputeEffectForwardDir(const C2dEffect* effect,
                                                   const CMatrix& matrix,
                                                   CVector& dir) {
    dir = Multiply3x3(matrix, effect->attr.q.m_forwardDir);
}

// 0x5A3714
CPedAttractor* CPedAttractorManager::FindAssociatedAttractor(
    const C2dEffect* effect, const CEntity* entity,
    const SArray<CPedAttractor*>& array) const {
    for (uint32 i = 0; i < array.numEntries; i++) {
        CPedAttractor* attractor = array.dataPtr[i];
        if (attractor->m_pEffect == effect &&
            attractor->m_pEntity == entity) {
            return attractor;
        }
    }
    return nullptr;
}

// 0x5A4100
bool CPedAttractorManager::IsPedRegistered(
    CPed* ped, const SArray<CPedAttractor*>& array) const {
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (IsRegisteredWithPed(*array.dataPtr[i], ped)) {
            return true;
        }
    }
    return false;
}

// 0x5A4194
bool CPedAttractorManager::IsPedRegisteredWithEffect(
    CPed* ped, const C2dEffect* effect, const CEntity* entity,
    const SArray<CPedAttractor*>& array) const {
    for (uint32 i = 0; i < array.numEntries; i++) {
        const CPedAttractor* attractor = array.dataPtr[i];
        if (attractor->m_pEffect == effect &&
            attractor->m_pEntity == entity &&
            IsRegisteredWithPed(*attractor, ped)) {
            return true;
        }
    }
    return false;
}

// 0x5A14D0: member-order unroll of the SArray overload.
bool CPedAttractorManager::IsPedRegisteredWithEffect(
    CPed* ped, const C2dEffect* effect, const CEntity* entity) const {
    for (int32 i = 0; i < 10; i++) {
        if (IsPedRegisteredWithEffect(ped, effect, entity,
                                      *MemberArrays(*this, i))) {
            return true;
        }
    }
    return false;
}

// 0x5A27B8: member-order unroll of IsPedRegistered.
bool CPedAttractorManager::IsPedRegisteredWithEffect(CPed* ped) const {
    for (int32 i = 0; i < 10; i++) {
        if (IsPedRegistered(ped, *MemberArrays(*this, i))) {
            return true;
        }
    }
    return false;
}

// 0x5A49D4
const CPedAttractor* CPedAttractorManager::GetRelevantAttractor(
    const CPed* ped, const C2dEffect* effect, const CEntity* entity,
    const SArray<CPedAttractor*>& array) const {
    for (uint32 i = 0; i < array.numEntries; i++) {
        const CPedAttractor* attractor = array.dataPtr[i];
        if (attractor->m_pEffect == effect &&
            attractor->m_pEntity == entity &&
            IsRegisteredWithPed(*attractor, ped)) {
            return attractor;
        }
    }
    return nullptr;
}

// 0x5A435C: subtype order (atms first), unlike the Is* unrolls
// (TERAMATI array offsets 0x10, 0x00, 0x20, ...).
const CPedAttractor* CPedAttractorManager::GetRelevantAttractor(
    const CPed* ped, const C2dEffect* effect,
    const CEntity* entity) const {
    for (int32 type = 0; type < 10; type++) {
        const CPedAttractor* attractor = GetRelevantAttractor(
            ped, effect, entity, *ArrayForType(*this, type));
        if (attractor) {
            return attractor;
        }
    }
    return nullptr;
}

// 0x5A4304: first effect/entity match wins; if its arrived queue
// is empty the result is nullptr, no further search (quirk).
CPed* CPedAttractorManager::GetPedUsingEffect(
    const C2dEffect* effect, const CEntity* entity,
    const SArray<CPedAttractor*>& array) {
    CPedAttractor* attractor = FindAssociatedAttractor(effect, entity, array);
    if (!attractor || attractor->m_arrivedPeds.numEntries == 0) {
        return nullptr;
    }
    return attractor->m_arrivedPeds.dataPtr[0];
}

// 0x5A4248: no m_type==3 check, and subtypes 8/9 are swapped
// (8 -> m_steps, 9 -> m_parks; TERAMATI jump table 0x75D280).
CPed* CPedAttractorManager::GetPedUsingEffect(const C2dEffect* effect,
                                              const CEntity* entity) {
    switch (effect->attr.q.m_type) {
    case 8: return GetPedUsingEffect(effect, entity, m_steps);
    case 9: return GetPedUsingEffect(effect, entity, m_parks);
    default: {
        SArray<CPedAttractor*>* array =
            ArrayForType(*this, effect->attr.q.m_type);
        return array ? GetPedUsingEffect(effect, entity, *array) : nullptr;
    }
    }
}

// 0x5A3620: subtype > 9 returns true (quirk, TERAMATI 0x5A3668).
bool CPedAttractorManager::HasEmptySlot(const C2dEffect* effect,
                                        const CEntity* entity) const {
    if (!effect || effect->m_type != 3) {
        return false;
    }
    const SArray<CPedAttractor*>* array =
        ArrayForType(*this, effect->attr.q.m_type);
    if (!array) {
        return true;
    }
    const CPedAttractor* attractor =
        FindAssociatedAttractor(effect, entity, *array);
    if (!attractor) {
        return true;
    }
    return static_cast<int32>(attractor->m_attractPeds.numEntries +
                              attractor->m_arrivedPeds.numEntries) <
           attractor->m_iMaxNoOfPeds;
}

// 0x5A3758: subtype > 9 and missing/empty attractor return true.
bool CPedAttractorManager::HasQueueTailArrivedAtSlot(
    const C2dEffect* effect, const CEntity* entity) {
    if (!effect || effect->m_type != 3) {
        return false;
    }
    SArray<CPedAttractor*>* array =
        ArrayForType(*this, effect->attr.q.m_type);
    if (!array) {
        return true;
    }
    CPedAttractor* attractor = FindAssociatedAttractor(effect, entity, *array);
    if (!attractor || attractor->m_arrivedPeds.numEntries == 0) {
        return true;
    }
    const uint32 tailSlot = attractor->m_arrivedPeds.numEntries - 1;
    CPed* tail = attractor->m_arrivedPeds.dataPtr[tailSlot];
    if (!tail) {
        return true;
    }
    const char* intelligence =
        *reinterpret_cast<char* const*>(reinterpret_cast<const char*>(tail) +
                                        0x538);
    const void* taskManager = intelligence + 8;
    if (tail == attractor->m_arrivedPeds.dataPtr[0]) {
        return TaskManagerFindActiveTaskByType(taskManager, 0xEB) != nullptr;
    }
    CTask* task = TaskManagerFindActiveTaskByType(taskManager, 0xEA);
    if (!task) {
        return false;
    }
    // Task slot field at +0x20 (TERAMATI 0x5A3864); name BELUM
    // TERBUKTI.
    return *reinterpret_cast<const int32*>(
               reinterpret_cast<const char*>(task) + 0x20) ==
           static_cast<int32>(tailSlot);
}

// 0x5A3564: flushes task pairs of every attractor using the
// effect; always returns false (quirk, TERAMATI 0x5A3614). The
// task is destroyed through vtable slot 1 (TERAMATI 0x5A35D8),
// exactly as CPedTaskPair::Flush does inlined.
bool CPedAttractorManager::RemoveEffect(
    const C2dEffect* effect, const SArray<CPedAttractor*>& array) const {
    for (uint32 i = 0; i < array.numEntries; i++) {
        CPedAttractor* attractor = array.dataPtr[i];
        if (attractor->m_pEffect != effect) {
            continue;
        }
        for (uint32 j = 0; j < attractor->m_pedTaskPairs.numEntries; j++) {
            CPedTaskPair& pair = attractor->m_pedTaskPairs.dataPtr[j];
            CTask* task = pair.m_pTask;
            pair.m_pPed = nullptr;
            if (task) {
                void** vtable = *reinterpret_cast<void***>(task);
                reinterpret_cast<void (*)(CTask*)>(vtable[1])(task);
            }
            pair.m_pTask = nullptr;
            pair.m_iSlot = -1;
        }
    }
    return false;
}

// 0x5A302C: switch on subtype only, no m_type==3 check; always
// false (see overload).
bool CPedAttractorManager::RemoveEffect(const C2dEffect* effect) const {
    const SArray<CPedAttractor*>* array =
        ArrayForType(*this, effect->attr.q.m_type);
    if (array) {
        RemoveEffect(effect, *array);
    }
    return false;
}

// 0x5A2D40
bool CPedAttractorManager::BroadcastArrival(
    CPed* ped, CPedAttractor* attractor, SArray<CPedAttractor*>& array) {
    if (!attractor) {
        return false;
    }
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] == attractor) {
            attractor->BroadcastArrival(ped);
            return true;
        }
    }
    return false;
}

// 0x5A24DC
bool CPedAttractorManager::BroadcastArrival(CPed* ped,
                                            CPedAttractor* attractor) {
    if (!attractor || !IsPedRegisteredWithEffect(ped)) {
        return false;
    }
    SArray<CPedAttractor*>* array = ArrayForType(*this, attractor->GetType());
    return array && BroadcastArrival(ped, attractor, *array);
}

// 0x5A4018: after the virtual BroadcastDeparture, an attractor
// with both queues empty is removed from the array and deleted.
bool CPedAttractorManager::BroadcastDeparture(
    CPed* ped, CPedAttractor* attractor, SArray<CPedAttractor*>& array) {
    if (!attractor) {
        return false;
    }
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] != attractor) {
            continue;
        }
        attractor->BroadcastDeparture(ped);
        if (attractor->m_attractPeds.numEntries +
                attractor->m_arrivedPeds.numEntries ==
            0) {
            RemoveFirst(array, attractor);
            delete attractor;
        }
        return true;
    }
    return false;
}

// 0x5A3888
bool CPedAttractorManager::BroadcastDeparture(CPed* ped,
                                              CPedAttractor* attractor) {
    if (!attractor || !IsPedRegisteredWithEffect(ped)) {
        return false;
    }
    SArray<CPedAttractor*>* array = ArrayForType(*this, attractor->GetType());
    return array && BroadcastDeparture(ped, attractor, *array);
}

// 0x5A2E88: drops the ped's task pair (task NOT destroyed,
// quirk) and attract-queue entry; if the ped was not in the
// attract queue, BroadcastDeparture handles it instead. An
// attractor left with both queues empty is removed + deleted.
bool CPedAttractorManager::DeRegisterPed(CPed* ped,
                                         CPedAttractor* attractor,
                                         SArray<CPedAttractor*>& array) {
    if (!attractor) {
        return false;
    }
    bool found = false;
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] == attractor) {
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }
    SArray<CPedTaskPair>& pairs = attractor->m_pedTaskPairs;
    for (uint32 i = 0; i < pairs.numEntries; i++) {
        if (pairs.dataPtr[i].m_pPed == ped) {
            std::memmove(&pairs.dataPtr[i], &pairs.dataPtr[i + 1],
                         static_cast<std::size_t>(pairs.numEntries - 1 - i) *
                             sizeof(CPedTaskPair));
            pairs.numEntries--;
            break;
        }
    }
    if (!RemoveFirst(attractor->m_attractPeds, ped)) {
        attractor->BroadcastDeparture(ped);
    }
    if (attractor->m_attractPeds.numEntries +
            attractor->m_arrivedPeds.numEntries ==
        0) {
        RemoveFirst(array, attractor);
        delete attractor;
    }
    return true;
}

// 0x5A2DA8
bool CPedAttractorManager::DeRegisterPed(CPed* ped,
                                         CPedAttractor* attractor) {
    if (!attractor || !IsPedRegisteredWithEffect(ped)) {
        return false;
    }
    SArray<CPedAttractor*>* array = ArrayForType(*this, attractor->GetType());
    return array && DeRegisterPed(ped, attractor, *array);
}

namespace {

// Per-subtype ctor parameters (TERAMATI 0x5A2104..0x5A2424):
// spacing 1, achieveQueueTime 30000, shuffle 3000 for all.
struct AttractorParams {
    char* vtable;
    int32 maxNoOfPeds;
    float arriveRange;
    float headingRange;
    float deltaPos;
    float deltaHeading;
};

const AttractorParams kParams[10] = {
    {kVTableAtm,           5, 0.2f,   0.15f, 0.1f, 0.1f}, // 0 atm
    {kVTableSeat,          1, 0.125f, 0.1f,  0.1f, 0.1f}, // 1 seat
    {kVTableStop,          5, 0.2f,   0.1f,  0.1f, 0.1f}, // 2 stop
    {kVTablePizza,         5, 0.2f,   0.1f,  0.1f, 0.1f}, // 3 pizza
    {kVTableShelter,       5, 0.5f,   6.28f, 0.1f, 0.1f}, // 4 shelter
    {kVTableTriggerScript, 1, 0.125f, 0.1f,  0.1f, 0.1f}, // 5 trigger
    {kVTableLookAt,        1, 0.125f, 0.1f,  0.1f, 0.1f}, // 6 look-at
    {kVTableScripted,      1, 0.125f, 0.1f,  0.1f, 0.1f}, // 7 scripted
    {kVTablePark,          1, 0.125f, 0.1f,  0.1f, 0.1f}, // 8 park
    {kVTableStep,          1, 0.125f, 0.1f,  0.1f, 0.1f}, // 9 step
};

} // namespace

// 0x5A1B98: reuses the associated attractor if present, else
// pool-allocates the subtype class (base ctor + vtable store,
// as inlined in the original; a full pool yields nullptr into
// the ctor, quirk kept), adds it to the array, registers the ped.
CPedAttractor* CPedAttractorManager::RegisterPed(
    CPed* ped, C2dEffect* effect, CEntity* entity, int32 moveState,
    SArray<CPedAttractor*>& array) {
    CPedAttractor* attractor = FindAssociatedAttractor(effect, entity, array);
    if (!attractor) {
        const uint8 type = effect->attr.q.m_type;
        if (type > 9) {
            return nullptr;
        }
        const AttractorParams& params = kParams[type];
        attractor = static_cast<CPedAttractor*>(
            CPedAttractor::operator new(0xEC));
        PedAttractorCtor(attractor, effect, entity, moveState,
                         params.maxNoOfPeds, 1.0f, 30000.0f, 3000.0f,
                         params.arriveRange, params.headingRange,
                         params.deltaPos, params.deltaHeading);
        *reinterpret_cast<char**>(attractor) = params.vtable + 0x10;
        array.Add(attractor);
    }
    if (attractor) {
        attractor->RegisterPed(ped);
    }
    return attractor;
}

// 0x5A13B0
CPedAttractor* CPedAttractorManager::RegisterPedWithAttractor(
    CPed* ped, C2dEffect* effect, CEntity* entity, int32 moveState) {
    if (Scripted2dEffectsGetIndex(effect) < 0 &&
        !EventAttractorIsEffectActive(entity, effect)) {
        return nullptr;
    }
    if (IsPedRegisteredWithEffect(ped, effect, entity)) {
        return nullptr;
    }
    if (effect->m_type != 3) {
        return nullptr;
    }
    SArray<CPedAttractor*>* array =
        ArrayForType(*this, effect->attr.q.m_type);
    if (!array) {
        return nullptr;
    }
    return RegisterPed(ped, effect, entity, moveState, *array);
}

// 0x5A0DA8: clears numEntries only (allocations leak, quirk),
// then re-adds every live pool attractor to its subtype array,
// scanning the pool back to front.
void CPedAttractorManager::RestoreStuffFromMem() {
    for (int32 type = 0; type < 10; type++) {
        ArrayForType(*this, type)->numEntries = 0;
    }
    PedAttractorPool* pool = g_pedAttractorPool;
    for (int32 i = pool->size - 1; i >= 0; i--) {
        if (pool->flags[i] < 0) {
            continue;
        }
        CPedAttractor* attractor = reinterpret_cast<CPedAttractor*>(
            reinterpret_cast<char*>(pool->objects) + i * 0xEC);
        if (!attractor) {
            continue;
        }
        SArray<CPedAttractor*>* array =
            ArrayForType(*this, attractor->GetType());
        if (array) {
            array->Add(attractor);
        }
    }
}

// 0x5A4AC4: shelter effects (subtype 4) only need line of sight;
// others need the ped in front of the forward dir within
// ms_fInfluenceCosTheta and a clear wander path.
bool CPedAttractorManager::IsApproachable(C2dEffect* effect,
                                          const CMatrix& matrix,
                                          int32 /*moveState*/, CPed* ped) {
    CVector pos;
    ComputeEffectPos(effect, matrix, pos);
    const CVector& pedPos = PedPos(ped);
    if (effect->attr.q.m_type == 4) {
        return WorldGetIsLineOfSightClear(pedPos, pos, true, false, false,
                                          false, false, false, false);
    }
    const CVector forward = Multiply3x3(matrix, effect->attr.q.m_forwardDir);
    const float pedDot =
        forward.x * pedPos.x + forward.y * pedPos.y + forward.z * pedPos.z;
    const float posDot =
        forward.x * pos.x + forward.y * pos.y + forward.z * pos.z;
    if (pedDot - posDot <= 0.0f) {
        return false;
    }
    CVector dir(pedPos.x - pos.x, pedPos.y - pos.y, 0.0f);
    dir.Normalise();
    if (forward.x * dir.x + forward.y * dir.y + forward.z * dir.z <=
        ms_fInfluenceCosTheta) {
        return false;
    }
    return PedGeometryAnalyserIsWanderPathClear(pedPos, pos, 2.0f, 0) == 4;
}
