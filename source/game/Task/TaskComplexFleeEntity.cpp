#include "TaskComplexFleeEntity.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x5A type byte (low 3 bits;
// 3 = ped — INFERENSI from the look-at argument); 908 subtask
// (CTaskComplexFleePoint layout): flee pos +0x18, target pos
// +0x24 (left untouched), flee time +0x30, timer +0x34, safe
// distance +0x40, scream +0x44, new flee point +0x45.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtInterestingAdd(void* events, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
bool ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtLookAt(void* ik, const char* name, void* ped, void* entity,
               int32 a, int32 b, CVector* vec, uint8 c, float d,
               int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void ExtEventSeenPanickedPedCtor(void* self, void* ped)
    asm("_ZN21CEventSeenPanickedPedC1EP4CPed");
void ExtEventSeenPanickedPedDtor(void* self)
    asm("_ZN21CEventSeenPanickedPedD1Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char ikChainMan[] asm("g_ikChainMan");
extern char interestingEvents[] asm("g_InterestingEvents");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtFleePoint[] asm("_ZTV21CTaskComplexFleePoint")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexFleeEntity;

// CTaskComplexFleePoint built inline (its ctor inlined in the
// original at both call sites): target pos at +0x24 and the
// padding at +0x46 are left untouched; the subtask timer is
// started with duration fleeTime unless fleeTime == -1.
CTask* MakeFleePoint(const Self* self) {
    void* task = ExtTaskNew(0x48);
    ExtComplexCtor(task);
    At<void*>(task, 0) = vtFleePoint + 0x10;
    At<CVector>(task, 0x18) = self->m_vFleePos;
    At<int32>(task, 0x30) = self->m_iFleeTime;
    At<int32>(task, 0x34) = 0;
    At<int32>(task, 0x38) = 0;
    At<uint16>(task, 0x3C) = 0;
    At<float>(task, 0x40) = self->m_fSafeDistance;
    At<bool>(task, 0x44) = self->m_bScream;
    At<uint8>(task, 0x45) = 0;
    if (self->m_iFleeTime != -1) {
        At<uint8>(task, 0x3C) = 1;
        At<int32>(task, 0x34) = timeInMilliseconds;
        At<int32>(task, 0x38) = self->m_iFleeTime;
    }
    return static_cast<CTask*>(task);
}

} // namespace

const float Self::ms_fSafeDistance = 60.0f;
const int32 Self::ms_iFleeTime = 1000000;
const int32 Self::ms_iEntityPosCheckPeriod = 1000;
const float Self::ms_fEntityPosChangeThreshold = 1.0f;

Self::CTaskComplexFleeEntity(CEntity* fleeEntity, bool scream,
                             float safeDistance, int32 fleeTime,
                             int32 entityPosCheckPeriod,
                             float entityPosChangeThreshold)
    : m_pFleeEntity(fleeEntity),
      m_iFleeTime(fleeTime),
      m_fSafeDistance(safeDistance),
      m_bScream(scream),
      m_iEntityPosCheckPeriod(entityPosCheckPeriod),
      m_fEntityPosChangeThreshold(entityPosChangeThreshold) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pFleeEntity)
        ExtRegisterReference(
            m_pFleeEntity,
            reinterpret_cast<void**>(&m_pFleeEntity));
}

Self::~CTaskComplexFleeEntity() {
    if (m_pFleeEntity)
        ExtCleanUpOldReference(
            m_pFleeEntity,
            reinterpret_cast<void**>(&m_pFleeEntity));
}

CTask* Self::Clone() const {
    return new Self(m_pFleeEntity, m_bScream, m_fSafeDistance,
                    m_iFleeTime, m_iEntityPosCheckPeriod,
                    m_fEntityPosChangeThreshold);
}

int32 Self::GetTaskType() const { return 909; }

CTask* Self::CreateSubTask(int32 type) {
    if (type != 908)
        return nullptr;
    // Cached flee pos, no entity refresh and no check-timer
    // restart here (quirk, TERAMATI).
    return MakeFleePoint(this);
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    if (!m_pFleeEntity)
        return nullptr;
    // Result discarded, subtask not null-checked, and nullptr
    // is returned either way (quirks, TERAMATI).
    (void)m_pSubTask->GetTaskType();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Interesting-event type 13 (name BELUM TERBUKTI).
    ExtInterestingAdd(interestingEvents, 13, ped);
    if (!ExtIsLooking(ikChainMan, ped)) {
        // m_pFleeEntity dereferenced unchecked (quirk); no
        // in-vehicle check on the ped (TERAMATI).
        const int32 entityType = At<uint8>(m_pFleeEntity, 0x5A) & 7;
        ExtLookAt(ikChainMan, "TaskFleeEntity", ped, m_pFleeEntity,
                  3000, entityType == 3 ? 5 : -1, nullptr, 1, 0.25f,
                  500, 3, 0);
    }
    // Restart the entity-pos check timer (m_bIsStopped is NOT
    // cleared — quirk, TERAMATI) and snapshot the entity
    // position (unchecked deref again).
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration = m_iEntityPosCheckPeriod;
    m_vFleePos = EntityPos(m_pFleeEntity);
    return MakeFleePoint(this);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pFleeEntity) {
        // Result discarded (TERAMATI); subtask unchecked.
        (void)m_pSubTask->MakeAbortable(ped, 0, nullptr);
        return m_pSubTask;
    }
    if (m_pSubTask->GetTaskType() != 908)
        return m_pSubTask;
    if (!m_timer.m_bIsActive)
        return m_pSubTask;
    // CTaskTimer::IsOutOfTime inlined: a stopped timer is
    // restarted from now and unstopped, the comparison is
    // unsigned (quirks, TERAMATI).
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = timeInMilliseconds;
    }
    if (static_cast<uint32>(m_timer.m_iStartTime +
                            m_timer.m_iDuration) >
        static_cast<uint32>(timeInMilliseconds))
        return m_pSubTask;
    const CVector& pos = EntityPos(m_pFleeEntity);
    const float dx = m_vFleePos.x - pos.x;
    const float dy = m_vFleePos.y - pos.y;
    const float dz = m_vFleePos.z - pos.z;
    // Original accumulates x, then y, then z (TERAMATI).
    const float distSqr = dx * dx + dy * dy + dz * dz;
    const float threshold = m_fEntityPosChangeThreshold;
    if (distSqr <= threshold * threshold)
        return m_pSubTask;
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration = m_iEntityPosCheckPeriod;
    m_vFleePos = EntityPos(m_pFleeEntity);
    // CTaskComplexFleePoint::SetFleePosition inlined: exact
    // float compares; scream is copied either way.
    void* sub = m_pSubTask;
    if (At<float>(sub, 0x18) != m_vFleePos.x ||
        At<float>(sub, 0x1C) != m_vFleePos.y ||
        At<float>(sub, 0x20) != m_vFleePos.z ||
        At<float>(sub, 0x40) != m_fSafeDistance) {
        At<CVector>(sub, 0x18) = m_vFleePos;
        At<float>(sub, 0x40) = m_fSafeDistance;
        At<uint8>(sub, 0x45) = 1;
    }
    At<bool>(sub, 0x44) = m_bScream;
    // Raised unconditionally here (SmartFleeEntity gates it
    // on move state — TERAMATI). CEventSeenPanickedPed is
    // 0x20 bytes (DWARF, via the sibling class).
    alignas(8) char event[0x20];
    ExtEventSeenPanickedPedCtor(event, ped);
    ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
    ExtEventSeenPanickedPedDtor(event);
    return m_pSubTask;
}
