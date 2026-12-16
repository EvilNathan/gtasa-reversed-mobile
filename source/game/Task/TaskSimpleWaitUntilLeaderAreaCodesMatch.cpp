#include "TaskSimpleWaitUntilLeaderAreaCodesMatch.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise. Raw
// field offsets used here:
// - CPed/CEntity +0x28 CEntity flags (whole 64 bits
//   loaded/stored; bit 0 = bUsesCollision, name from
//   Core/Entity.h), +0x4B m_areaCode (uint8), +0x538
//   m_pPedIntelligence (task manager at +8), +0x585 ped
//   flag byte (bit 0 = bInVehicle, INFERENSI from
//   siblings).
// The ped argument is dereferenced without a null check
// on every path, as in the original.

namespace {

extern "C" {
// (taskManager, type) -> active task or nullptr; reached
// by asm label so TaskManager.h is not included here.
void* ExtFindActiveTaskByType(const void* taskManager,
                              int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGettPoolPedRef(void* ped)
    asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 exitEnterState
    asm("_ZN17CEntryExitManager17ms_exitEnterStateE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

// Fence, malloc copy, save, free; the malloc result is not
// null-checked and the fence is re-read before every save
// (quirks, TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

// The 2-byte fence is loaded with UseDataFence cleared and
// restored around it, then the value itself (TERAMATI).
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

using Self = CTaskSimpleWaitUntilLeaderAreaCodesMatch;

} // namespace

CTask* Self::Clone() const {
    // Ctor re-run in the original: base fields reset,
    // leader reference registered again, m_bGrabbedStartPos
    // and m_b cleared, m_vStartPos left uninitialised
    // (quirks, TERAMATI).
    return new Self(m_pTargetPed);
}

int32 Self::GetTaskType() const { return 278; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    // Only priority 2 aborts, and it sets the ped's
    // bUsesCollision bit; ped is not null-checked (quirk
    // vs the base, TERAMATI).
    if (priority != 2)
        return false;
    At<uint64>(ped, 0x28) |= 1;
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_pTargetPed &&
        !(exitEnterState == 0 &&
          At<uint8>(m_pTargetPed, 0x4B) ==
              At<uint8>(ped, 0x4B))) {
        // Still waiting (a nonzero exit/enter state skips
        // the area test entirely, quirk): on foot the
        // StandStill base decides, in a vehicle it is not
        // consulted.
        if ((At<uint8>(ped, 0x585) & 1) || // bInVehicle
            !CTaskSimpleStandStill::ProcessPed(ped)) {
            if (!m_b) {
                // GetTaskType is called virtually
                // (vtable slot 5, TERAMATI).
                void* intelligence = At<void*>(ped, 0x538);
                void* found = ExtFindActiveTaskByType(
                    static_cast<uint8*>(intelligence) + 8,
                    GetTaskType());
                if (found) {
                    m_b = true;
                    At<uint64>(ped, 0x28) &= ~uint64(1);
                }
            }
            return false;
        }
    }
    // Finished: no leader, area codes match, or the
    // StandStill base finished. Sets bUsesCollision.
    At<uint64>(ped, 0x28) |= 1;
    return true;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). On mismatch
    // nothing beyond the type is saved, and
    // m_bGrabbedStartPos/m_vStartPos/m_b are never saved
    // (quirks).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 278) {
        ExtClassSerializeError(278, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetPed
                         ? ExtGettPoolPedRef(m_pTargetPed)
                         : -1);
}

CTask* Self::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CPed* leader = ref == -1
                       ? nullptr
                       : static_cast<CPed*>(ExtGetPed(ref));
    return new Self(leader);
}
