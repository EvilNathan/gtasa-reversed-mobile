#include "TaskSimpleWaitUntilAreaCodesMatch.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise. Raw
// field offsets used here:
// - CPed/CEntity +0x4B m_areaCode (uint8; name from
//   Core/Entity.h), +0x585 ped flag byte (bit 0 =
//   bInVehicle, INFERENSI from siblings).
// The ped argument is dereferenced without a null check
// whenever m_pTargetPed is set, as in the original.

namespace {

extern "C" {
// CEntity reference bookkeeping: (entity, &m_pTargetPed),
// TERAMATI from the ctor/dtor register use.
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int32 ExtGettPoolPedRef(void* ped)
    asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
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

using Self = CTaskSimpleWaitUntilAreaCodesMatch;

} // namespace

Self::CTaskSimpleWaitUntilAreaCodesMatch(CPed* targetPed)
    : CTaskSimpleStandStill(1000, true, false, 8.0f),
      m_pTargetPed(targetPed) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskSimpleWaitUntilAreaCodesMatch() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    // Ctor re-run in the original: base fields reset to
    // (1000, true, false, 8.0f), target reference
    // registered again (quirks, TERAMATI).
    return new Self(m_pTargetPed);
}

int32 Self::GetTaskType() const { return 1307; }

bool Self::MakeAbortable(CPed*, int32 priority,
                         const CEvent*) {
    // Only priority 2 aborts (quirk vs the base).
    return priority == 2;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetPed)
        return true;
    // A nonzero exit/enter state skips the area test
    // entirely (quirk, TERAMATI).
    if (exitEnterState == 0 &&
        At<uint8>(m_pTargetPed, 0x4B) == At<uint8>(ped, 0x4B))
        return true;
    if (At<uint8>(ped, 0x585) & 1) // bInVehicle
        return false;
    return CTaskSimpleStandStill::ProcessPed(ped);
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). On mismatch
    // nothing beyond the type is saved (quirk).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1307) {
        ExtClassSerializeError(1307, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetPed
                         ? ExtGettPoolPedRef(m_pTargetPed)
                         : -1);
}
