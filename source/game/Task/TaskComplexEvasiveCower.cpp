#include "TaskComplexEvasiveCower.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The entity type tag
// in Serialize is the low 3 bits of the byte at entity+0x5A
// (field name BELUM TERBUKTI): 2 = vehicle, 3 = ped,
// 4 = object (INFERENSI from which pool ref/getter each
// value selects, TERAMATI in Serialize/CreateTask).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtAchieveHeadingCtor(void* self, float heading,
                           float arg2, float arg3)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendAmount, int32 taskType,
                    const char* name, bool arg6)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtCower[] asm("_ZTV16CTaskSimpleCower")
    __attribute__((weak));
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexEvasiveCower;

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

// The AchieveHeading construction the original inlines in
// both CreateSubTask(902) and CreateFirstSubTask (TERAMATI).
CTask* MakeAchieveHeading(const CVector& moveDir) {
    // Alloc first, heading second (original order, TERAMATI).
    void* task = ExtTaskNew(0x20);
    const float heading = ExtGetRadianAngleBetweenPoints(
        -moveDir.x, -moveDir.y, 0.0f, 0.0f);
    ExtAchieveHeadingCtor(task, heading, 2.0f,
                          headingTolerance);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexEvasiveCower(CEntity* targetEntity,
                               const CVector& moveDir)
    : m_vMoveDir(moveDir), m_pTargetEntity(targetEntity) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

Self::~CTaskComplexEvasiveCower() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetEntity, m_vMoveDir);
}

int32 Self::GetTaskType() const { return 512; }

float Self::ComputeTargetHeading() const {
    return ExtGetRadianAngleBetweenPoints(-m_vMoveDir.x,
                                          -m_vMoveDir.y, 0.0f,
                                          0.0f);
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 412: // Cower -> finished
        return CreateSubTask(1302);
    case 902: // AchieveHeading -> Cower
        return CreateSubTask(412);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return MakeAchieveHeading(m_vMoveDir);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

CTask* Self::CreateSubTask(int32 type) const {
    switch (type) {
    case 412: { // inline CTaskSimpleCower (RunAnim base)
        void* task = ExtTaskNew(0x30);
        ExtRunAnimCtor(task, 0, 143, 4.0f, 412, "Cower",
                       false);
        *static_cast<void**>(task) = vtCower + 0x10;
        return static_cast<CTask*>(task);
    }
    case 902:
        return MakeAchieveHeading(m_vMoveDir);
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 512) {
        ExtClassSerializeError(512, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        // Null entity saves type 0 and no ref (quirk,
        // TERAMATI); CreateTask reads it back as null.
        SaveValue<int32>(0);
    } else {
        SaveValue<int32>(At<uint8>(m_pTargetEntity, 0x5A) & 7);
        // The tag is re-read for the switch (TERAMATI).
        switch (At<uint8>(m_pTargetEntity, 0x5A) & 7) {
        case 2:
            SaveValue<int32>(
                ExtGettPoolVehicleRef(m_pTargetEntity));
            break;
        case 3:
            SaveValue<int32>(
                ExtGettPoolPedRef(m_pTargetEntity));
            break;
        case 4:
            SaveValue<int32>(
                ExtGettPoolObjRef(m_pTargetEntity));
            break;
        default: // unknown type: no ref saved (quirk)
            break;
        }
    }
    SaveValue<CVector>(m_vMoveDir);
}

CTask* Self::CreateTask() {
    CEntity* entity = nullptr;
    switch (LoadValue<int32>()) {
    case 2: {
        const int32 ref = LoadValue<int32>();
        entity = ref == -1 ? nullptr
                           : static_cast<CEntity*>(
                                 ExtGetVehicle(ref));
        break;
    }
    case 3: {
        const int32 ref = LoadValue<int32>();
        entity = ref == -1
                     ? nullptr
                     : static_cast<CEntity*>(ExtGetPed(ref));
        break;
    }
    case 4: {
        const int32 ref = LoadValue<int32>();
        entity = ref == -1 ? nullptr
                           : static_cast<CEntity*>(
                                 ExtGetObject(ref));
        break;
    }
    default: // includes 0 (null): no ref is loaded
        break;
    }
    const CVector moveDir = LoadValue<CVector>();
    return new Self(entity, moveDir);
}
