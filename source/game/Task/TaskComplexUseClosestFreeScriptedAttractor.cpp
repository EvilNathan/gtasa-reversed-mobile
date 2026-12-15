#include "TaskComplexUseClosestFreeScriptedAttractor.h"

#include <cfloat>
#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields:
// C2dEffect position floats +0x00/+0x04/+0x08, array stride
// 0x40 (64 effects); CPed matrix* +0x18 (position floats at
// matrix +0x30), fallback position +0x08, model index int16
// +0x32, ped type int32 +0x720. The inline-constructed
// UseEffect subtask is 0x40: effect +0x18, zeros
// +0x20/+0x28/+0x30, move state +0x38, bool +0x3C = false;
// bytes +0x3D..+0x3F untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtInterestingEventsAdd(void* events, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void ExtMatrixSetScale(void* matrix, float scale)
    asm("_ZN7CMatrix8SetScaleEf");
void ExtMatrixDtor(void* matrix) asm("_ZN7CMatrixD1Ev");
void* ExtGetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
bool ExtHasEmptySlot(const void* manager, const void* effect,
                     const void* entity)
    asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern char gInterestingEvents[] asm("g_InterestingEvents");
extern uint8 useDataFence asm("UseDataFence");
extern char msEffects[] asm("_ZN18CScripted2dEffects10ms_effectsE");
extern bool msActivated[]
    asm("_ZN18CScripted2dEffects12ms_activatedE");
extern CEffectUserList msUserLists[]
    asm("_ZN18CScripted2dEffects12ms_userListsE");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing the
// vtables, so the subtask vtable pointer reads as 0x10.
extern char vtUseEffect[] asm("_ZTV21CTaskComplexUseEffect")
    __attribute__((weak));
extern char vtUseEffectRunning[]
    asm("_ZTV28CTaskComplexUseEffectRunning")
    __attribute__((weak));
extern char vtUseEffectSprinting[]
    asm("_ZTV30CTaskComplexUseEffectSprinting")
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

using Self = CTaskComplexUseClosestFreeScriptedAttractor;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

} // namespace

// The bool argument is ignored (quirk, TERAMATI).
Self::CTaskComplexUseClosestFreeScriptedAttractor(bool)
    : m_iMoveState(4) {}

Self::~CTaskComplexUseClosestFreeScriptedAttractor() = default;

// Resets m_iMoveState to 4 even when it was 6/7 (TERAMATI;
// the Run/Sprint subclasses override Clone).
CTask* Self::Clone() const {
    return new Self(false);
}

int32 Self::GetTaskType() const {
    return 258;
}

CTask* Self::CreateNextSubTask(CPed*) {
    return nullptr;
}

CTask* Self::ControlSubTask(CPed*) {
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 258)
        ExtClassSerializeError(258, GetTaskType());
}

C2dEffect* Self::ComputeClosestFreeScriptedEffect(
    const CPed& ped) const {
    float bestDistSq = FLT_MAX; // 0x7442C4, TERAMATI
    C2dEffect* bestEffect = nullptr;
    for (int32 i = 0; i < 64; ++i) {
        if (!msActivated[i])
            continue;
        const CEffectUserList& userList = msUserLists[i];
        if (userList.m_bUseList) {
            const int32 modelIndex = At<int16>(&ped, 0x32);
            bool allowed = false;
            for (int32 k = 0; k < 4; ++k)
                if (userList.m_userTypes[k] == modelIndex)
                    allowed = true;
            if (!allowed) {
                const int32 pedType = At<int32>(&ped, 0x720);
                for (int32 k = 0; k < 4; ++k)
                    if (userList.m_userTypes[k] == -2 &&
                        userList.m_userTypesByPedType[k] == pedType)
                        allowed = true;
            }
            if (!allowed)
                continue;
        }
        char* effect = msEffects + i * 0x40;
        const void* matrix = At<const void*>(&ped, 0x18);
        const uint8* pedPos =
            matrix ? static_cast<const uint8*>(matrix) + 0x30
                   : reinterpret_cast<const uint8*>(&ped) + 0x8;
        const float dx = At<float>(pedPos, 0x0) -
                         At<float>(effect, 0x0);
        const float dy = At<float>(pedPos, 0x4) -
                         At<float>(effect, 0x4);
        const float dz = At<float>(pedPos, 0x8) -
                         At<float>(effect, 0x8);
        const float distSq = dx * dx + dy * dy + dz * dz;
        // >= (not !(distSq < best)): a NaN distance passes
        // this check in the original (b.ge not taken).
        if (distSq >= bestDistSq)
            continue;
        // Dead local (quirk, TERAMATI): the matrix is scaled
        // and destroyed but never read. Only +0x40/+0x48 are
        // initialised before SetScale.
        alignas(8) char deadMatrix[0x50];
        At<void*>(deadMatrix, 0x40) = nullptr;
        At<int32>(deadMatrix, 0x48) = 0;
        ExtMatrixSetScale(deadMatrix, 1.0f);
        const bool hasEmptySlot = ExtHasEmptySlot(
            ExtGetPedAttractorManager(), effect, nullptr);
        if (hasEmptySlot) {
            bestDistSq = distSq;
            bestEffect = reinterpret_cast<C2dEffect*>(effect);
        }
        ExtMatrixDtor(deadMatrix);
    }
    return bestEffect;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    C2dEffect* effect = ComputeClosestFreeScriptedEffect(*ped);
    if (!effect)
        return nullptr;
    // Event type 3 (name INFERENSI), result discarded.
    ExtInterestingEventsAdd(gInterestingEvents, 3, ped);
    char* vtable = vtUseEffect;
    int32 moveState = 4;
    if (m_iMoveState == 7) {
        vtable = vtUseEffectSprinting;
        moveState = 7;
    } else if (m_iMoveState == 6) {
        vtable = vtUseEffectRunning;
        moveState = 6;
    }
    // Any other m_iMoveState still stores 4 (quirk).
    void* task = ExtTaskNew(0x40);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0x0) = vtable + 0x10;
    At<C2dEffect*>(task, 0x18) = effect;
    At<void*>(task, 0x20) = nullptr;
    At<void*>(task, 0x28) = nullptr;
    At<void*>(task, 0x30) = nullptr;
    At<int32>(task, 0x38) = moveState;
    At<bool>(task, 0x3C) = false;
    return static_cast<CTask*>(task);
}
