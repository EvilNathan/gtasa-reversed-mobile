#include "TaskSimpleEvasiveStep.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity+0x5A type-tag byte (low 3 bits: 2 vehicle, 3 ped,
// 4 object; field name BELUM TERBUKTI), ped+0x20 clump,
// anim+0x34 blendDelta float, anim+0x46 flags uint16
// (bit 2 cleared while running, set by the finish callback).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetFinishCallback(void* anim,
                          void (*cb)(void*, void*), void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_"
        "PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnim"
        "BlendAssociationPv");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12Assoc"
        "GroupId11AnimationIdf");
void ExtSay(void* ped, uint16 id, uint32 arg, float volume,
            uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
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
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleEvasiveStep;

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

Self::CTaskSimpleEvasiveStep(CEntity* targetEntity)
    : m_pTargetEntity(targetEntity),
      m_bIsFinished(false),
      m_pAnim(nullptr) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

Self::~CTaskSimpleEvasiveStep() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, &ExtDefaultAnimCB, nullptr);
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTask* Self::Clone() const { return new Self(m_pTargetEntity); }

int32 Self::GetTaskType() const { return 501; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    // Only priority 1 or 2 (unsigned priority-1 <= 1).
    if (static_cast<uint32>(priority - 1) > 1)
        return false;
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f;
        ExtSetFinishCallback(m_pAnim, &ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pTargetEntity)
        return true;
    if (m_pAnim)
        return false;
    if ((At<uint8>(m_pTargetEntity, 0x5A) & 7) == 2)
        ExtSay(ped, 0x4A, 0, 1.0f, 0, 0, 0);
    StartAnim(ped);
    return false;
}

void Self::StartAnim(CPed* ped) {
    // No null check on the blend result (quirk, TERAMATI).
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x7E, 8.0f));
    At<uint16>(m_pAnim, 0x46) &= static_cast<uint16>(~4);
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void (*)(void*, void*)>(
            &Self::FinishAnimEvasiveStepCB),
        this);
}

void Self::FinishAnimEvasiveStepCB(CAnimBlendAssociation* /*assoc*/,
                                   void* data) {
    // The association argument is ignored; the task's own
    // m_pAnim is used (quirk, TERAMATI). No null check.
    Self* task = static_cast<Self*>(data);
    At<uint16>(task->m_pAnim, 0x46) |= 4;
    if (At<float>(task->m_pAnim, 0x34) >= 0.0f)
        At<float>(task->m_pAnim, 0x34) = -4.0f;
    task->m_bIsFinished = true;
    task->m_pAnim = nullptr;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 501) {
        ExtClassSerializeError(501, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
        return;
    }
    SaveValue<int32>(At<uint8>(m_pTargetEntity, 0x5A) & 7);
    // Tag re-read; a tag other than 2/3/4 saves no pool ref
    // at all (quirk, TERAMATI); CreateTask mirrors it.
    switch (At<uint8>(m_pTargetEntity, 0x5A) & 7) {
    case 2:
        SaveValue<int32>(ExtGettPoolVehicleRef(m_pTargetEntity));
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
    return new Self(entity);
}
