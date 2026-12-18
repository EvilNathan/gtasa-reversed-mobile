#include "AttractorScanner.h"

#include <cmath>
#include <cstring>
#include <strings.h> // strcasecmp (libc, not stubbed)

#include "../Core/World.h"   // CPtrList/CPtrNode, CSector, CRepeatSector
#include "../Maths/Maths.h"  // operator*(CMatrix, CVector)
#include "../Maths/Matrix.h" // CMatrix
#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo

// CAttractorScanner bodies; see AttractorScanner.h. External
// dependencies are declared with their original mangled names
// (TERAMATI via PLT/GOT relocations of the locked build).
// CPed fields are reached by raw offset because Ped.h carries
// a stand-in CPedIntelligence and cannot be included here:
//   +0x08 m_transform.m_translate, +0x18 m_pMat (CPlaceable)
//   +0x32 m_nModelIndex (int16), +0x538 m_pPedIntelligence,
//   +0x585 ped flags byte (bit0 = bInVehicle, INFERENSI from
//   Ped.h flag order), +0x720 m_nPedType.
// CEntity uses the canonical Entity.h layout via
// PedAttractor.h. CObject fields +0x1A4 (flags word; bit24
// and bit6 read here, names BELUM TERBUKTI) are raw offsets.

// Weak reference only: the scripted event's vtable is never
// defined/stubbed here (address point is +0x10, TERAMATI).
extern char kVTableEventScriptedAttractor[]
    asm("_ZTV23CEventScriptedAttractor") __attribute__((weak));

// ---- external variables (original mangled names) ----
extern const float ext_searchDistance
    asm("_ZN20CPedAttractorManager18ms_fSearchDistanceE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern CSector ext_sectors[] asm("_ZN6CWorld11ms_aSectorsE");
extern CRepeatSector ext_repeatSectors[]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
extern CBaseModelInfo* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern float ext_rain asm("_ZN8CWeather4RainE");
// CPool<CPed, CCopPed> view (Core/Pools.h cannot be included
// here: it conflicts with Collision/ColModel.h via World.h).
struct AttractorScannerPedPoolView {
    char* m_aStorage;  // 0x00
    uint8* m_aFlags;   // 0x08
    int32 m_nSize;     // 0x10
};
extern AttractorScannerPedPoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");

// CScripted2dEffects statics (DWARF Renderer/2dEffect.h:760).
// CEffectUserList is 0x24: m_userTypes[4] +0x00,
// m_userTypesByPedType[4] +0x10, m_bUseList +0x20 (TERAMATI).
struct AttractorScannerEffectUserList {
    int32 m_userTypes[4];
    int32 m_userTypesByPedType[4];
    bool m_bUseList;
    uint8 m_pad21[3];
};
static_assert(sizeof(AttractorScannerEffectUserList) == 0x24, "CEffectUserList");
extern bool ext_scriptedActivated[64]
    asm("_ZN18CScripted2dEffects12ms_activatedE");
extern AttractorScannerEffectUserList ext_scriptedUserLists[64]
    asm("_ZN18CScripted2dEffects12ms_userListsE");
extern C2dEffect ext_scriptedEffects[64]
    asm("_ZN18CScripted2dEffects10ms_effectsE");
extern float ext_scriptedRadii[64]
    asm("_ZN18CScripted2dEffects8ms_radiiE");


// ---- external functions (original mangled names) ----
// CTaskManager::GetActiveTask (task manager at intelligence+8)
void* TaskManagerGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
// CEventGroup::Add (event group at intelligence+0xC8)
bool EventGroupAdd(void* eventGroup, void* event, bool priority)
    asm("_ZN11CEventGroup3AddER6CEventb");
// CEventAttractor ctor/dtor, size 0x30. The original uses
// C2/D2 for the scripted variant and C1/D1 otherwise
// (TERAMATI, quirk kept).
void EventAttractorCtorC1(void* self, C2dEffect* effect,
                          CEntity* entity, uint8 forceUse)
    asm("_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh");
void EventAttractorCtorC2(void* self, C2dEffect* effect,
                          CEntity* entity, uint8 forceUse)
    asm("_ZN15CEventAttractorC2EP9C2dEffectP7CEntityh");
void EventAttractorDtorD1(void* self)
    asm("_ZN15CEventAttractorD1Ev");
void EventAttractorDtorD2(void* self)
    asm("_ZN15CEventAttractorD2Ev");
// CBaseModelInfo::Get2dEffect
C2dEffect* BaseModelInfoGet2dEffect(CBaseModelInfo* model,
                                    int32 index)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
// TransformPoint(RwV3d&, const CSimpleTransform&, const RwV3d&)
void TransformPoint(CVector& out, const void* transform,
                    const CVector& point)
    asm("_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_");
// CScripted2dEffects::GetIndex
int32 ScriptedGetIndex(const C2dEffect* effect)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
// GetPedAttractorManager() / manager methods. HasEmptySlot is
// const; IsApproachable is static (TERAMATI from the calls).
void* GetPedAttractorManager() asm("_Z22GetPedAttractorManagerv");
bool ManagerHasEmptySlot(const void* manager,
                         const C2dEffect* effect,
                         const CEntity* entity)
    asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity");
bool ManagerIsApproachable(C2dEffect* effect,
                           const CMatrix& matrix, int32 slot,
                           CPed* ped)
    asm("_ZN20CPedAttractorManager14IsApproachableEP9C2dEffectRK7CMatrixiP4CPed");
// CPlaceable::AllocateMatrix / CSimpleTransform::UpdateMatrix
void PlaceableAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void SimpleTransformUpdateMatrix(const void* transform,
                                 CMatrix* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
// CWorld::FindObjectsInRange
void WorldFindObjectsInRange(const CVector& pos, float radius,
                             bool dist2D, int16* count,
                             int16 maxCount, CEntity** entities,
                             bool buildings, bool vehicles,
                             bool peds, bool objects, bool dummies)
    asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// CPlaceable position: m_pMat translation when allocated,
// else m_transform.m_translate (TERAMATI at every call site).
const CVector& PlaceablePos(const void* placeable) {
    const CMatrix* mat = FieldAt<CMatrix*>(placeable, 0x18);
    if (mat)
        return *reinterpret_cast<const CVector*>(&mat->tx);
    return FieldAt<CVector>(placeable, 0x8);
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// World position of an effect attached to an entity (or the
// raw effect position when entity is null), TERAMATI in
// AddEffect/GetClosestAttractorOfType.
CVector EffectWorldPos(C2dEffect* effect, CEntity* entity) {
    if (!entity)
        return effect->m_posn;
    if (entity->m_pMat)
        return *entity->m_pMat * effect->m_posn;
    CVector out;
    TransformPoint(out, &entity->m_transform, effect->m_posn);
    return out;
}

// Active task type via vtable slot 5 (+0x28), -1 when there
// is no active task (TERAMATI; slot name INFERENSI).
int32 ActiveTaskType(const CPed& ped) {
    const void* intelligence = FieldAt<void*>(&ped, 0x538);
    void* task = TaskManagerGetActiveTask(
        static_cast<const char*>(intelligence) + 0x8);
    if (!task)
        return -1;
    using GetTaskType = int32 (*)(void*);
    void** vtable = *reinterpret_cast<void***>(task);
    return reinterpret_cast<GetTaskType>(vtable[5])(task);
}

// CEffectUserList match shared by the scripted scan and
// GetNearestPedNotUsingAttractor (TERAMATI in both): model
// index in m_userTypes, or -2 with the ped type in
// m_userTypesByPedType. Caller checks m_bUseList.
bool UserListMatches(const AttractorScannerEffectUserList& list, const CPed& ped) {
    const int32 modelIndex = FieldAt<int16>(&ped, 0x32);
    for (int32 userType : list.m_userTypes)
        if (userType == modelIndex)
            return true;
    const int32 pedType = FieldAt<int32>(&ped, 0x720);
    for (int i = 0; i < 4; i++)
        if (list.m_userTypes[i] == -2 &&
            list.m_userTypesByPedType[i] == pedType)
            return true;
    return false;
}

} // namespace

const int32 CAttractorScanner::ms_iScanPeriod = 1500;
const int32 CAttractorScanner::ms_iScanLatency = 3000;

// 0x5B66B0
CAttractorScanner::CAttractorScanner()
    : m_bActivated(true), m_pPreviousEffect(nullptr),
      m_pPreviousEntity(nullptr) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    Clear();
}

// 0x5B677C, a bare ret in the original.
CAttractorScanner::~CAttractorScanner() = default;

// 0x5B6728
void CAttractorScanner::Clear() {
    const float searchSqr = ext_searchDistance * ext_searchDistance;
    for (int i = 0; i < 10; i++) {
        m_entities[i] = nullptr;
        m_effects[i] = nullptr;
        m_minDistanceSquared[i] =
            (i == 4 || i == 7) ? searchSqr : 25.0f;
    }
}

// 0x5B6780
void CAttractorScanner::ScanForAttractorsInRange(const CPed& ped) {
    if (!m_bActivated)
        return;
    if (FieldAt<uint8>(&ped, 0x585) & 1) // in vehicle
        return;
    // Task type 233 (0xE9) defers the scan by the latency;
    // m_bIsStopped is not cleared (quirk TERAMATI).
    if (ActiveTaskType(ped) == 233) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        m_timer.m_iDuration = ms_iScanLatency;
        return;
    }
    // Inlined CTaskTimer gate (TERAMATI): an inactive timer is
    // armed for one period, a stopped timer resumes with its
    // old duration, and the scan runs only once
    // start+duration <= now (unsigned compare).
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        m_timer.m_iDuration = ms_iScanPeriod;
    }
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
    }
    if (static_cast<uint32>(m_timer.m_iDuration +
                            m_timer.m_iStartTime) > ext_timeMs)
        return;
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
    m_timer.m_iDuration = ms_iScanPeriod;
    Clear();

    const float searchDistance = ext_searchDistance;
    const CVector& pedPos = PlaceablePos(&ped);
    // Sector window: start clamped below at 0, end clamped
    // above at 119, each index re-clamped in the loop
    // (TERAMATI; fcvtms is floor).
    auto sectorOf = [](float v) {
        return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
    };
    const int32 startY = sectorOf(pedPos.y - searchDistance) < 0
                             ? 0
                             : sectorOf(pedPos.y - searchDistance);
    int32 endX = sectorOf(pedPos.x + searchDistance);
    if (endX >= 119)
        endX = 119;
    int32 endY = sectorOf(pedPos.y + searchDistance);
    if (endY >= 119)
        endY = 119;
    if (startY <= endY) {
        const int32 startXRaw = sectorOf(pedPos.x - searchDistance);
        const int32 startX = startXRaw < 0 ? 0 : startXRaw;
        for (int32 y = startY;; y++) {
            for (int32 x = startX; x <= endX; x++) {
                const int32 cx = x < 119 ? x : 119;
                const int32 cy = y < 119 ? y : 119;
                ScanForAttractorsInPtrList(
                    ext_sectors[cy * 120 + cx].m_buildingPtrListArray,
                    ped);
                ScanForAttractorsInPtrList(
                    ext_repeatSectors[((y & 15) << 4) | (x & 15)]
                        .m_ptrListArray[2],
                    ped);
            }
            if (y >= endY)
                break;
        }
    }

    for (int i = 0; i < 64; i++) {
        if (!ext_scriptedActivated[i])
            continue;
        const AttractorScannerEffectUserList& list = ext_scriptedUserLists[i];
        if (list.m_bUseList && !UserListMatches(list, ped))
            continue;
        AddEffect(&ext_scriptedEffects[i], nullptr, ped);
    }

    C2dEffect* effect = nullptr;
    CEntity* entity = nullptr;
    GetNearestAttractorInRange(effect, entity);
    if (!effect)
        return;
    if (effect == m_pPreviousEffect && entity == m_pPreviousEntity)
        return;
    void* intelligence = FieldAt<void*>(&ped, 0x538);
    void* eventGroup = static_cast<char*>(intelligence) + 0xC8;
    alignas(8) char event[0x30];
    bool added;
    if (effect->attr.q.m_type == 7) {
        if (GetNearestPedNotUsingAttractor(*effect) != &ped)
            return;
        EventAttractorCtorC2(event, effect, entity, 0);
        *reinterpret_cast<char**>(event) =
            kVTableEventScriptedAttractor + 0x10;
        added = EventGroupAdd(eventGroup, event, false);
        EventAttractorDtorD2(event);
    } else {
        EventAttractorCtorC1(event, effect, entity, 0);
        added = EventGroupAdd(eventGroup, event, false);
        EventAttractorDtorD1(event);
    }
    if (added) {
        m_pPreviousEffect = effect;
        m_pPreviousEntity = entity;
    }
}

// 0x5B6BDC
void CAttractorScanner::ScanForAttractorsInPtrList(CPtrList& list,
                                                   const CPed& ped) {
    // Set only for object entities and carried over to the
    // next entity otherwise (quirk TERAMATI).
    uint32 objectFlag = 0;
    for (CPtrNode* node = list.m_pHead; node; node = node->m_pNext) {
        CEntity* entity = static_cast<CEntity*>(node->m_pVoid);
        if ((entity->m_info.nType & 7) == 4) { // object
            const uint32 objectFlags =
                FieldAt<uint32>(entity, 0x1A4);
            objectFlag = (objectFlags >> 24) & 1;
            if (objectFlags & (1u << 6))
                continue;
            uint64 entityFlags;
            std::memcpy(&entityFlags, &entity->m_nFlags,
                        sizeof(entityFlags));
            if (!(entityFlags & 0x40004))
                continue;
        }
        CBaseModelInfo* model = ext_modelInfoPtrs[entity->m_nModelIndex];
        for (int32 i = 0; i < model->m_num2dEffects; i++) {
            C2dEffect* effect = BaseModelInfoGet2dEffect(model, i);
            if (effect->m_type != 3)
                continue;
            if (!(objectFlag || !(effect->attr.q.m_flags & 1)))
                continue;
            AddEffect(effect, entity, ped);
        }
    }
}

// 0x5B6CCC
void CAttractorScanner::AddEffect(C2dEffect* effect,
                                  CEntity* entity,
                                  const CPed& ped) {
    const uint32 type = effect->attr.q.m_type;
    // Subtype 4 is only scanned while it rains, every other
    // subtype only while it does not (TERAMATI; the subtype
    // name is INFERENSI).
    if (type == 4) {
        if (ext_rain < 0.2f)
            return;
    } else if (ext_rain >= 0.2f) {
        return;
    }
    const CVector effectPos = EffectWorldPos(effect, entity);
    const float distSq = DistSq(PlaceablePos(&ped), effectPos);
    if (distSq >= m_minDistanceSquared[type])
        return;
    if (type == 7) {
        const float radius = ext_scriptedRadii[ScriptedGetIndex(effect)];
        if (radius >= 0.0f && distSq >= radius * radius)
            return;
    }
    if (!ManagerHasEmptySlot(GetPedAttractorManager(), effect,
                             entity))
        return;
    CMatrix matrix;
    if (entity) {
        if (!entity->m_pMat) {
            PlaceableAllocateMatrix(entity);
            SimpleTransformUpdateMatrix(&entity->m_transform,
                                        entity->m_pMat);
        }
        matrix = *entity->m_pMat;
    } else {
        matrix.SetScale(1.0f);
    }
    if (ManagerIsApproachable(effect, matrix, 0,
                              const_cast<CPed*>(&ped))) {
        m_entities[type] = entity;
        m_effects[type] = effect;
        m_minDistanceSquared[type] = distSq;
    }
}

// 0x5B6EB0
void CAttractorScanner::GetNearestAttractorInRange(
    C2dEffect*& outEffect, CEntity*& outEntity) const {
    outEffect = nullptr;
    outEntity = nullptr;
    if (m_entities[4]) {
        outEffect = m_effects[4];
        outEntity = m_entities[4];
        return;
    }
    float best = 3.4028235e38f; // FLT_MAX, .rodata 0x7442C4
    for (int i = 0; i < 10; i++) {
        if (m_minDistanceSquared[i] < best && m_effects[i]) {
            best = m_minDistanceSquared[i];
            outEffect = m_effects[i];
            outEntity = m_entities[i];
        }
    }
}

// 0x5B7040. CPed pool stride 0x9C8 (TERAMATI).
CPed* CAttractorScanner::GetNearestPedNotUsingAttractor(
    const C2dEffect& effect) {
    CPed* nearest = nullptr;
    const int32 count = ext_pedPool->m_nSize;
    if (count == 0)
        return nullptr;
    float best = 3.4028235e38f; // FLT_MAX, .rodata 0x7442C4
    for (int32 i = count - 1; i >= 0; i--) {
        if (static_cast<int8>(ext_pedPool->m_aFlags[i]) < 0)
            continue; // free slot (bit7)
        char* pedBytes =
            ext_pedPool->m_aStorage +
            static_cast<std::size_t>(i) * 0x9C8;
        if (!pedBytes)
            continue;
        CPed* ped = reinterpret_cast<CPed*>(pedBytes);
        if (ActiveTaskType(*ped) == 233)
            continue;
        const float distSq =
            DistSq(effect.m_posn, PlaceablePos(ped));
        if (distSq >= best)
            continue;
        const AttractorScannerEffectUserList& list =
            ext_scriptedUserLists[ScriptedGetIndex(&effect)];
        if (list.m_bUseList && !UserListMatches(list, *ped))
            continue;
        CMatrix matrix;
        matrix.SetScale(1.0f);
        if (ManagerIsApproachable(const_cast<C2dEffect*>(&effect),
                                  matrix, 0, ped)) {
            best = distSq;
            nearest = ped;
        }
    }
    return nearest;
}

// 0x5B7298
bool CAttractorScanner::GetClosestAttractorOfType(
    const CVector& pos, float range, int32 modelIndex,
    int32 attractorType, const char* scriptName,
    bool checkEmptySlot, const C2dEffect* excludeEffect,
    C2dEffect*& outEffect, CEntity*& outEntity) {
    outEffect = nullptr;
    outEntity = nullptr;
    int16 count = -1; // overwritten by FindObjectsInRange
    CEntity* entities[0x400];
    WorldFindObjectsInRange(pos, range, false, &count, 0x400,
                            entities, true, false, false, true,
                            false);
    if (count < 1)
        return false;
    float best = 100000000.0f; // .rodata 0x75D440
    bool found = false;
    for (int32 i = 0; i < count; i++) {
        CEntity* entity = entities[i];
        if (modelIndex != -1 &&
            entity->m_nModelIndex != modelIndex)
            continue;
        CBaseModelInfo* model =
            ext_modelInfoPtrs[entity->m_nModelIndex];
        for (int32 j = 0; j < model->m_num2dEffects; j++) {
            C2dEffect* effect = BaseModelInfoGet2dEffect(model, j);
            if (excludeEffect && effect == excludeEffect)
                continue;
            if (effect->m_type != 3)
                continue;
            if (effect->attr.q.m_type != attractorType)
                continue;
            if (scriptName &&
                strcasecmp(scriptName,
                           effect->attr.q.m_scriptName) != 0)
                continue;
            if (checkEmptySlot &&
                !ManagerHasEmptySlot(GetPedAttractorManager(),
                                     effect, entity))
                continue;
            const float distSq =
                DistSq(pos, EffectWorldPos(effect, entity));
            if (distSq >= best)
                continue;
            best = distSq;
            outEffect = effect;
            outEntity = entity;
            found = true;
        }
    }
    return found;
}
