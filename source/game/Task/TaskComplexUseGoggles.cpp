#include "TaskComplexUseGoggles.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets
// (names from Ped.h DWARF layout): +0x470
// m_PedWeaponAudioEntity, +0x538 m_pPedIntelligence, +0x540
// m_pPlayerData, +0x660 m_pGogglesClump. CPlayerPedData
// +0x24 is m_fSprintEnergy (Ped.h); the bytes at +0xA0/+0xA1
// have no name yet (BELUM TERBUKTI).
//
// Quirks kept: m_pSubTask and m_pPlayerData are dereferenced
// without a null check in MakeAbortable/CreateNextSubTask/
// CreateFirstSubTask and at the top of ControlSubTask (its
// later null check on a reloaded m_pPlayerData can therefore
// only fire if the pointer changed in between). Clone/
// GetTaskType/Serialize were header-inline in the original
// (weak symbols, TERAMATI via nm); they stay weak here,
// defined out-of-line. Serialize
// saves the type before checking it and calls the virtual
// GetTaskType three times on the error path.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, int32 taskType, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtPutOnGoggles(void* ped) asm("_ZN4CPed12PutOnGogglesEv");
void ExtTakeOffGoggles(void* ped)
    asm("_ZN4CPed14TakeOffGogglesEv");
void ExtAddAudioEvent(void* entity, int32 event)
    asm("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtPlayerControlZelda(void* task, void* ped, bool flag)
    asm("_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10"
        "CPlayerPedb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

} // namespace

CTaskComplexUseGoggles::CTaskComplexUseGoggles() = default;

CTaskComplexUseGoggles::~CTaskComplexUseGoggles() = default;

__attribute__((weak)) CTask* CTaskComplexUseGoggles::Clone() const {
    return new CTaskComplexUseGoggles();
}

__attribute__((weak)) int32 CTaskComplexUseGoggles::GetTaskType() const {
    return 1604;
}

bool CTaskComplexUseGoggles::MakeAbortable(CPed* ped,
                                           int32 priority,
                                           const CEvent* event) {
    // No null check on the subtask (quirk, TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexUseGoggles::CreateNextSubTask(CPed* ped) {
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 1606) {
        ExtTakeOffGoggles(ped);
    } else if (type == 1605) {
        ExtPutOnGoggles(ped);
        // Event 145 name BELUM TERBUKTI.
        ExtAddAudioEvent(static_cast<uint8*>(static_cast<void*>(ped)) +
                             0x470,
                         145);
    }
    return nullptr;
}

CTask* CTaskComplexUseGoggles::CreateFirstSubTask(CPed* ped) {
    At<uint8>(At<void*>(ped, 0x540), 0xA1) = 1;
    const bool hasGoggles = At<void*>(ped, 0x660) != nullptr;
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 32, 224, 4.0f, hasGoggles ? 1606 : 1605,
                   hasGoggles ? "GogglesOff" : "GogglesOn", false);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexUseGoggles::ControlSubTask(CPed* ped) {
    At<uint8>(At<void*>(ped, 0x540), 0xA1) = 1;
    CTask* subTask = m_pSubTask;
    if (At<void*>(ped, 0x540)) {
        At<uint8>(At<void*>(ped, 0x540), 0xA0) = 1;
        float& sprintEnergy =
            At<float>(At<void*>(ped, 0x540), 0x24);
        // Original fcmp/b.ge: NaN also fails >= and is zeroed.
        if (!(sprintEnergy >= 0.0f))
            sprintEnergy = 0.0f;
        // Task type 0 name BELUM TERBUKTI.
        if (void* task = ExtFindTaskByType(At<void*>(ped, 0x538), 0))
            ExtPlayerControlZelda(task, ped, true);
        At<uint8>(At<void*>(ped, 0x540), 0xA0) = 0;
    }
    return subTask;
}

__attribute__((weak)) void CTaskComplexUseGoggles::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 1604)
        ExtClassSerializeError(1604, GetTaskType());
}
