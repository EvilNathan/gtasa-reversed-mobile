#include "TaskComplexSeekEntityAiming.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity/ped +0x18 matrix ptr (position at matrix+0x30, or
// entity+0x08 when null), entity +0x5A type in low 3 bits
// (2 vehicle, 3 ped, 4 object), ped +0x538 intelligence
// (task manager at +0x08).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtUseGunCtor(void* self, void* target, CVector coords,
                   int8 command, int16 burstLength,
                   uint8 aimImmediate)
    asm("_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash");
bool ExtControlGun(void* self, void* ped, void* target,
                   int8 command)
    asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtask's vtable pointers read as 0x10 there.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPos"
        "CalculatorStandardE")
    __attribute__((weak));
extern char vtSeekPosCalc[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Inline CTaskComplexSeekEntity<Standard> construction
// (size 0x60; member names DWARF TaskSeekEntity.h), identical
// in CreateFirstSubTask and CreateNextSubTask's 203 branch:
// m_pEntity=target, m_iMaxSeekTime=50000, m_iPeriod=1000,
// m_fTargetRadius=seekRadius, m_fSlowDownDistance=2,
// m_fGoToPointDistance=0,
// m_fFollowNodeThresholdHeightChange=2, both timers zeroed,
// calculator vtable only (no members), m_iMoveState=6, flag
// byte low nibble 3 (m_bPlayTiredAnim +
// m_bFaceEntityWhenDone, INFERENSI bit order) with the high
// nibble left as allocation garbage (quirk).
CTask* MakeSeekEntity(CEntity* target, float seekRadius) {
    void* seek = ExtTaskNew(0x60);
    ExtTaskComplexCtor(seek);
    At<void*>(seek, 0) = vtSeekEntity + 0x10;
    At<void*>(seek, 0x18) = target;
    At<int32>(seek, 0x20) = 50000;
    At<int32>(seek, 0x24) = 1000;
    At<float>(seek, 0x28) = seekRadius;
    At<float>(seek, 0x2C) = 2.0f;
    At<float>(seek, 0x30) = 0.0f;
    At<float>(seek, 0x34) = 2.0f;
    At<uint64>(seek, 0x38) = 0;
    At<uint16>(seek, 0x40) = 0;
    At<uint64>(seek, 0x44) = 0;
    At<uint16>(seek, 0x4C) = 0;
    At<void*>(seek, 0x50) = vtSeekPosCalc + 0x10;
    At<int32>(seek, 0x58) = 6;
    At<uint8>(seek, 0x5C) =
        static_cast<uint8>((At<uint8>(seek, 0x5C) & 0xF0) | 3);
    if (target)
        ExtRegisterReference(target, &At<void*>(seek, 0x18));
    return static_cast<CTask*>(seek);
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

CTaskComplexSeekEntityAiming::CTaskComplexSeekEntityAiming(
    CEntity* targetEntity, float seekRadius, float aimRadius)
    : m_pTargetEntity(targetEntity), m_fSeekRadius(seekRadius),
      m_fAimRadius(aimRadius) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTaskComplexSeekEntityAiming::~CTaskComplexSeekEntityAiming() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTask* CTaskComplexSeekEntityAiming::Clone() const {
    return new CTaskComplexSeekEntityAiming(
        m_pTargetEntity, m_fSeekRadius, m_fAimRadius);
}

int32 CTaskComplexSeekEntityAiming::GetTaskType() const {
    return 933;
}

CTask* CTaskComplexSeekEntityAiming::CreateNextSubTask(CPed*) {
    // No null check on m_pSubTask (quirk); ped unused.
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 203) { // stand still done: seek again
        if (!m_pTargetEntity)
            return nullptr;
        return MakeSeekEntity(m_pTargetEntity, m_fSeekRadius);
    }
    if (type == 907 && m_pTargetEntity) { // seek done: stand
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 2000, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* CTaskComplexSeekEntityAiming::CreateFirstSubTask(CPed*) {
    if (!m_pTargetEntity)
        return nullptr;
    return MakeSeekEntity(m_pTargetEntity, m_fSeekRadius);
}

CTask* CTaskComplexSeekEntityAiming::ControlSubTask(CPed* ped) {
    // 2D squared distance, z ignored; neither the target nor
    // the subtask is null-checked (quirks, TERAMATI).
    const void* pedMatrix = At<void*>(ped, 0x18);
    const uint8* pedPos = pedMatrix
        ? static_cast<const uint8*>(pedMatrix) + 0x30
        : static_cast<const uint8*>(static_cast<const void*>(ped)) + 0x08;
    const void* targetMatrix = At<void*>(m_pTargetEntity, 0x18);
    const uint8* targetPos = targetMatrix
        ? static_cast<const uint8*>(targetMatrix) + 0x30
        : static_cast<const uint8*>(static_cast<const void*>(m_pTargetEntity)) + 0x08;
    const float dx = *reinterpret_cast<const float*>(pedPos) -
                     *reinterpret_cast<const float*>(targetPos);
    const float dy =
        *reinterpret_cast<const float*>(pedPos + 4) -
        *reinterpret_cast<const float*>(targetPos + 4);
    const float distSq = std::fma(dx, dx, dy * dy) + 0.0f;

    void* intelligence = At<void*>(ped, 0x538);
    CTask* secondary = static_cast<CTask*>(ExtGetTaskSecondary(
        static_cast<uint8*>(intelligence) + 8, 0));
    const int32 type = m_pSubTask->GetTaskType();

    if (type == 203) { // standing still
        if (secondary && secondary->GetTaskType() == 1017)
            ExtControlGun(secondary, ped, m_pTargetEntity, 1);
        if (distSq >= m_fSeekRadius * m_fSeekRadius)
            m_pSubTask->MakeAbortable(ped, 0, nullptr);
        return m_pSubTask;
    }
    if (type != 907) // not seeking
        return m_pSubTask;
    if (distSq >= m_fAimRadius * m_fAimRadius) {
        if (secondary && secondary->GetTaskType() == 1017)
            ExtControlGun(secondary, ped, m_pTargetEntity, 6);
        return m_pSubTask;
    }
    // Inside aim radius: gun task must exist and be aiming.
    if (!secondary) {
        void* gun = ExtTaskNew(0x58);
        ExtUseGunCtor(gun, m_pTargetEntity, CVector(0, 0, 0),
                      int8(1), int16(1), uint8(0));
        // Intelligence pointer is reloaded (TERAMATI).
        intelligence = At<void*>(ped, 0x538);
        ExtSetTaskSecondary(
            static_cast<uint8*>(intelligence) + 8, gun, 0);
        return m_pSubTask;
    }
    if (secondary->GetTaskType() == 1017)
        ExtControlGun(secondary, ped, m_pTargetEntity, 1);
    return m_pSubTask;
}

void CTaskComplexSeekEntityAiming::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 933) {
        ExtClassSerializeError(933, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
    } else {
        const int32 entityType =
            At<uint8>(m_pTargetEntity, 0x5A) & 7;
        SaveValue<int32>(entityType);
        // Types other than 2/3/4 save no pool reference
        // (quirk, TERAMATI).
        if (entityType == 2)
            SaveValue<int32>(
                ExtGettPoolVehicleRef(m_pTargetEntity));
        else if (entityType == 4)
            SaveValue<int32>(
                ExtGettPoolObjRef(m_pTargetEntity));
        else if (entityType == 3)
            SaveValue<int32>(
                ExtGettPoolPedRef(m_pTargetEntity));
    }
    SaveValue<float>(m_fSeekRadius);
    SaveValue<float>(m_fAimRadius);
}

CTask* CTaskComplexSeekEntityAiming::CreateTask() {
    const int32 entityType = LoadValue<int32>();
    void* entity = nullptr;
    if (entityType == 2 || entityType == 4 || entityType == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            if (entityType == 2)
                entity = ExtPoolsGetVehicle(ref);
            else if (entityType == 4)
                entity = ExtPoolsGetObject(ref);
            else
                entity = ExtPoolsGetPed(ref);
        }
    }
    const float seekRadius = LoadValue<float>();
    const float aimRadius = LoadValue<float>();
    return new CTaskComplexSeekEntityAiming(
        static_cast<CEntity*>(entity), seekRadius, aimRadius);
}
