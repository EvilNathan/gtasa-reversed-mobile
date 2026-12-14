#include "TaskComplexSmartFleeEntity.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x5A type byte (low 3 bits;
// 2 vehicle, 3 ped, 4 object — INFERENSI from the pool calls);
// ped +0x585 flag byte (bit 0 = in vehicle, INFERENSI);
// 910 subtask (CTaskComplexSmartFleePoint layout): flee pos
// +0x24, scream +0x30, flee time +0x34, safe distance +0x38,
// move state +0x3C, timer +0x40, flee dir +0x4C, new flee
// point +0x4D.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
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
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetObjectRef(void* object) asm("_Z14GettPoolObjRefP7CObject");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
extern char ikChainMan[] asm("g_ikChainMan");
extern char interestingEvents[] asm("g_InterestingEvents");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtSmartFleePoint[]
    asm("_ZTV26CTaskComplexSmartFleePoint")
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

using Self = CTaskComplexSmartFleeEntity;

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

const float Self::ms_fSafeDistance = 60.0f;
const int32 Self::ms_iFleeTime = 1000000;
const int32 Self::ms_iEntityPosCheckPeriod = 1000;
const float Self::ms_fEntityPosChangeThreshold = 1.0f;

Self::CTaskComplexSmartFleeEntity(CEntity* fleeEntity, bool scream,
                                  float safeDistance,
                                  int32 fleeTime,
                                  int32 entityPosCheckPeriod,
                                  float entityPosChangeThreshold)
    : m_pFleeEntity(fleeEntity),
      m_iFleeTime(fleeTime),
      m_fSafeDistance(safeDistance),
      m_bScream(scream),
      m_iEntityPosCheckPeriod(entityPosCheckPeriod),
      m_fEntityPosChangeThreshold(entityPosChangeThreshold),
      m_iMoveState(7) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pFleeEntity)
        ExtRegisterReference(
            m_pFleeEntity,
            reinterpret_cast<void**>(&m_pFleeEntity));
}

Self::~CTaskComplexSmartFleeEntity() {
    if (m_pFleeEntity)
        ExtCleanUpOldReference(
            m_pFleeEntity,
            reinterpret_cast<void**>(&m_pFleeEntity));
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_pFleeEntity, m_bScream,
                           m_fSafeDistance, m_iFleeTime,
                           m_iEntityPosCheckPeriod,
                           m_fEntityPosChangeThreshold);
    clone->m_iMoveState = m_iMoveState;
    return clone;
}

int32 Self::GetTaskType() const { return 911; }

CTask* Self::CreateSubTask(int32 type) {
    switch (type) {
    case 203: {
        void* task = ExtTaskNew(0x28);
        // (rand() & 0xFFFF) * 2^-16 * 50 truncated (TERAMATI).
        const int32 time = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 50.0f);
        ExtStandStillCtor(task, time, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 910: {
        // Restart the entity-pos check timer (m_bIsStopped is
        // NOT cleared — quirk, TERAMATI) and snapshot the
        // entity position. m_pFleeEntity is dereferenced
        // unchecked (quirk).
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = timeInMilliseconds;
        m_timer.m_iDuration = m_iEntityPosCheckPeriod;
        m_vFleePos = EntityPos(m_pFleeEntity);
        // CTaskComplexSmartFleePoint built inline (its ctor
        // inlined here in the original): m_vStartPos at +0x18
        // is left untouched, move state forced to 7.
        void* task = ExtTaskNew(0x50);
        ExtComplexCtor(task);
        At<void*>(task, 0) = vtSmartFleePoint + 0x10;
        At<CVector>(task, 0x24) = m_vFleePos;
        At<bool>(task, 0x30) = m_bScream;
        At<int32>(task, 0x34) = m_iFleeTime;
        At<float>(task, 0x38) = m_fSafeDistance;
        At<int32>(task, 0x3C) = 7;
        At<int32>(task, 0x40) = 0;
        At<int32>(task, 0x44) = 0;
        At<uint16>(task, 0x48) = 0;
        At<uint16>(task, 0x4C) = 0;
        if (m_iFleeTime != -1) {
            At<uint8>(task, 0x48) = 1;
            At<int32>(task, 0x40) = timeInMilliseconds;
            At<int32>(task, 0x44) = m_iFleeTime;
        }
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // First result discarded (quirk, TERAMATI); no null check
    // on the subtask.
    (void)m_pSubTask->GetTaskType();
    const int32 type = m_pSubTask->GetTaskType();
    if (!m_pFleeEntity)
        return nullptr;
    switch (type) {
    case 910:
        return CreateSubTask(1302); // yields nullptr
    case 203:
        return CreateSubTask(910);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pFleeEntity)
        return nullptr;
    // Interesting-event type 13 (name BELUM TERBUKTI).
    ExtInterestingAdd(interestingEvents, 13, ped);
    if (!(At<uint8>(ped, 0x585) & 1) &&
        !ExtIsLooking(ikChainMan, ped)) {
        const int32 entityType = At<uint8>(m_pFleeEntity, 0x5A) & 7;
        ExtLookAt(ikChainMan, "TaskSmartFleeEntity", ped,
                  m_pFleeEntity, 3000, entityType == 3 ? 5 : -1,
                  nullptr, 1, 0.25f, 500, 3, 0);
    }
    return CreateSubTask(910);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pFleeEntity) {
        // Result discarded (TERAMATI).
        (void)m_pSubTask->MakeAbortable(ped, 0, nullptr);
        return m_pSubTask;
    }
    if (m_pSubTask->GetTaskType() != 910)
        return m_pSubTask;
    At<int32>(m_pSubTask, 0x3C) = m_iMoveState;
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
    m_vFleePos = pos;
    // CTaskComplexSmartFleePoint::SetFleePosition inlined:
    // exact float compares; scream is copied either way.
    void* sub = m_pSubTask;
    if (At<float>(sub, 0x24) != m_vFleePos.x ||
        At<float>(sub, 0x28) != m_vFleePos.y ||
        At<float>(sub, 0x2C) != m_vFleePos.z ||
        At<float>(sub, 0x38) != m_fSafeDistance) {
        At<CVector>(sub, 0x24) = m_vFleePos;
        At<float>(sub, 0x38) = m_fSafeDistance;
        At<uint8>(sub, 0x4D) = 1;
    }
    At<bool>(sub, 0x30) = m_bScream;
    if (m_iMoveState >= 5) {
        // CEventSeenPanickedPed is 0x20 bytes (DWARF).
        alignas(8) char event[0x20];
        ExtEventSeenPanickedPedCtor(event, ped);
        ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
        ExtEventSeenPanickedPedDtor(event);
    }
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 911) {
        ExtClassSerializeError(911, GetTaskType());
        return;
    }
    if (!m_pFleeEntity) {
        SaveValue<int32>(0); // not -1 (quirk, TERAMATI)
        return;
    }
    const int32 entityType = At<uint8>(m_pFleeEntity, 0x5A) & 7;
    SaveValue<int32>(entityType);
    switch (entityType) {
    case 2:
        SaveValue<int32>(ExtGetVehicleRef(m_pFleeEntity));
        break;
    case 3:
        SaveValue<int32>(ExtGetPedRef(m_pFleeEntity));
        break;
    case 4:
        SaveValue<int32>(ExtGetObjectRef(m_pFleeEntity));
        break;
    default:
        break; // type only, no ref (TERAMATI)
    }
}

CTask* Self::CreateTask() {
    const int32 entityType = LoadValue<int32>();
    void* entity = nullptr;
    switch (entityType) {
    case 2: {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = ExtGetVehicle(ref);
        break;
    }
    case 3: {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = ExtGetPed(ref);
        break;
    }
    case 4: {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = ExtGetObject(ref);
        break;
    }
    default:
        break; // no ref load (TERAMATI)
    }
    return new Self(static_cast<CEntity*>(entity), false,
                    ms_fSafeDistance, ms_iFleeTime,
                    ms_iEntityPosCheckPeriod,
                    ms_fEntityPosChangeThreshold);
}
