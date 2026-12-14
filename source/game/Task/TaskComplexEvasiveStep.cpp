#include "TaskComplexEvasiveStep.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity field offset:
// +0x5A type-tag byte, low 3 bits (2 vehicle, 3 ped,
// 4 object; field name BELUM TERBUKTI). Inline subtask
// layout (ctor inlined here): EvasiveStep 0x28: ptr +0x10 =
// m_pTargetEntity, byte +0x18 = 0 (bytes +0x19..0x1F
// untouched), ptr +0x20 = 0.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtAchieveHeadingCtor(void* self, float heading,
                           float arg2, float arg3)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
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
extern char vtEvasiveStep[] asm("_ZTV22CTaskSimpleEvasiveStep")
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

using Self = CTaskComplexEvasiveStep;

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

Self::CTaskComplexEvasiveStep(CEntity* targetEntity,
                              const CVector& moveDir)
    : m_vMoveDir(moveDir), m_pTargetEntity(targetEntity) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

Self::~CTaskComplexEvasiveStep() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetEntity, m_vMoveDir);
}

int32 Self::GetTaskType() const { return 502; }

float Self::ComputeTargetHeading() const {
    return ExtGetRadianAngleBetweenPoints(-m_vMoveDir.x,
                                          -m_vMoveDir.y, 0.0f,
                                          0.0f);
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 501: // EvasiveStep -> finished
        return CreateSubTask(1302);
    case 902: // AchieveHeading -> EvasiveStep
        return CreateSubTask(501);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    // Built directly here in the original (not via
    // CreateSubTask(902)); same construction.
    void* task = ExtTaskNew(0x20);
    const float heading = ComputeTargetHeading();
    ExtAchieveHeadingCtor(task, heading, 2.0f, headingTolerance);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

CTask* Self::CreateSubTask(int32 type) const {
    switch (type) {
    case 501: { // inline CTaskSimpleEvasiveStep(entity)
        void* task = ExtTaskNew(0x28);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtEvasiveStep + 0x10;
        At<void*>(task, 0x10) = m_pTargetEntity;
        At<uint8>(task, 0x18) = 0;
        At<void*>(task, 0x20) = nullptr;
        if (m_pTargetEntity)
            ExtRegisterReference(
                m_pTargetEntity,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x10));
        return static_cast<CTask*>(task);
    }
    case 902: { // CTaskSimpleAchieveHeading(heading, 2, tol)
        void* task = ExtTaskNew(0x20);
        const float heading = ComputeTargetHeading();
        ExtAchieveHeadingCtor(task, heading, 2.0f,
                              headingTolerance);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 502) {
        ExtClassSerializeError(502, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
    } else {
        const int32 tag = At<uint8>(m_pTargetEntity, 0x5A) & 7;
        SaveValue<int32>(tag);
        // A tag other than 2/3/4 saves no pool ref at all
        // (quirk, TERAMATI); CreateTask mirrors it.
        switch (tag) {
        case 2:
            SaveValue<int32>(
                ExtGettPoolVehicleRef(m_pTargetEntity));
            break;
        case 3:
            SaveValue<int32>(ExtGettPoolPedRef(m_pTargetEntity));
            break;
        case 4:
            SaveValue<int32>(ExtGettPoolObjRef(m_pTargetEntity));
            break;
        default:
            break;
        }
    }
    SaveValue<CVector>(m_vMoveDir);
}

CTask* Self::CreateTask() {
    const int32 tag = LoadValue<int32>();
    CEntity* entity = nullptr;
    // Only tags 2/3/4 consume a pool ref; anything else
    // (including the 0 written for a null entity) leaves it
    // null (quirk, TERAMATI).
    if (tag == 2 || tag == 3 || tag == 4) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = static_cast<CEntity*>(
                tag == 2 ? ExtGetVehicle(ref)
                : tag == 3 ? ExtGetPed(ref)
                           : ExtGetObject(ref));
    }
    const CVector moveDir = LoadValue<CVector>();
    return new Self(entity, moveDir);
}
