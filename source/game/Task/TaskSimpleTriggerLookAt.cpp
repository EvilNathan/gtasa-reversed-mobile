// CTaskSimpleTriggerLookAt — see TaskSimpleTriggerLookAt.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x585594 (CreateTask), 0x5F7D8C..0x5F8020 (ctor/dtor/
// Clone/MakeAbortable/ProcessPed) and 0x5FCA04..0x5FCC4C
// (GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map (TERAMATI): CEntity +0x5A is the type
// byte (m_info in Core/Entity.h); & 7 == 3 is a ped.

#include "TaskSimpleTriggerLookAt.h"

#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtIKLookAt(void* manager, char* name, void* ped,
                 void* entity, int32 duration, int32 boneTag,
                 RwV3d* offset, uint8 keepHeadStill, float speed,
                 int32 blendTime, int32 priority, uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern char gIkChainMan[] asm("g_ikChainMan");
} // extern "C"

// Serialize helpers, matching the original's two shapes:
// values are copied through a malloc'd buffer, while the
// bool8/int8 members are saved straight from the object
// (TERAMATI: this+0x2C/0x38/0x39 passed directly).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
void SaveDirect(void* data, int32 size) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(data, size);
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

CTaskSimpleTriggerLookAt::CTaskSimpleTriggerLookAt(
    CEntity* entity, int32 time, int32 offsetBoneTag,
    RwV3d offsetPos, uint8 useTorso, float speed,
    int32 blendTime, int32 priority)
    : m_pEntity(entity), m_time(time),
      m_offsetBoneTag(offsetBoneTag), m_offsetPos(offsetPos),
      m_useTorso(useTorso), m_speed(speed),
      m_blendTime(blendTime),
      m_priority(static_cast<int8>(priority)) {
    if (m_pEntity)
        ExtRegisterReference(m_pEntity,
                             reinterpret_cast<void**>(&m_pEntity));
    m_nonNullEntity = m_pEntity ? 1 : 0;
}

CTaskSimpleTriggerLookAt::~CTaskSimpleTriggerLookAt() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

CTask* CTaskSimpleTriggerLookAt::Clone() const {
    int32 time = m_time;
    int32 offsetBoneTag = m_offsetBoneTag;
    // Quirk (TERAMATI): a dead/null entity with a non-negative
    // bone tag clones as a 100 ms look at bone -1.
    if (offsetBoneTag >= 0 && !m_pEntity) {
        time = 100;
        offsetBoneTag = -1;
    }
    return new CTaskSimpleTriggerLookAt(
        m_pEntity, time, offsetBoneTag, m_offsetPos, m_useTorso,
        m_speed, m_blendTime, m_priority);
}

int32 CTaskSimpleTriggerLookAt::GetTaskType() const {
    return 269;
}

bool CTaskSimpleTriggerLookAt::MakeAbortable(CPed*, int32,
                                             const CEvent*) {
    return true;
}

bool CTaskSimpleTriggerLookAt::ProcessPed(CPed* ped) {
    if (m_nonNullEntity && !m_pEntity)
        return true; // entity died: finished, no look-at
    // m_useTorso lands in LookAt's keepHeadStill slot
    // (TERAMATI argument order; the naming mismatch is in
    // the original, INFERENSI which name is "right").
    ExtIKLookAt(gIkChainMan,
                const_cast<char*>("TaskTriggerLookAt"), ped,
                m_pEntity, m_time, m_offsetBoneTag, &m_offsetPos,
                m_useTorso, m_speed, m_blendTime, m_priority, 0);
    return true;
}

void CTaskSimpleTriggerLookAt::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 269) {
        ExtClassSerializeError(269, GetTaskType());
        return;
    }
    int32 ref = -1;
    if (m_pEntity && (At<uint8>(m_pEntity, 0x5A) & 0x7) == 3)
        ref = ExtGettPoolPedRef(m_pEntity);
    SaveValue<int32>(ref);
    SaveValue<int32>(m_time);
    SaveValue<int32>(m_offsetBoneTag);
    SaveValue<RwV3d>(m_offsetPos);
    SaveDirect(&m_useTorso, 1);
    SaveValue<float>(m_speed);
    SaveValue<int32>(m_blendTime);
    SaveDirect(&m_nonNullEntity, 1);
    SaveDirect(&m_priority, 1);
}

CTask* CTaskSimpleTriggerLookAt::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CEntity* entity = ref == -1
        ? nullptr
        : static_cast<CEntity*>(ExtGetPed(ref));
    const int32 time = LoadValue<int32>();
    const int32 offsetBoneTag = LoadValue<int32>();
    const RwV3d offsetPos = LoadValue<RwV3d>();
    const uint8 useTorso = LoadValue<uint8>();
    const float speed = LoadValue<float>();
    const int32 blendTime = LoadValue<int32>();
    // Read and discarded (quirk): the ctor recomputes
    // m_nonNullEntity from the entity pointer.
    (void)LoadValue<uint8>();
    const int8 priority = LoadValue<int8>();
    return new CTaskSimpleTriggerLookAt(
        entity, time, offsetBoneTag, offsetPos, useTorso, speed,
        blendTime, priority);
}
