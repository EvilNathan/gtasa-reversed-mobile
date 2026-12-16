// CTaskSimpleHitByGunFromRear — see TaskSimpleHitByGunFromRear.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x58BFF4..0x58C1A0 (D0/Clone/Serialize/IsInterruptable)
// of the locked target build. Reversed, NOT verified on
// device. All three out-of-line bodies are weak in the
// target (inline in TaskAnims.h, TERAMATI), hence the weak
// attribute here; the deleting D0 comes from the implicit
// destructor (CTaskSimpleAnim D2 + CTask::operator delete,
// TERAMATI).

#include "TaskSimpleHitByGunFromRear.h"

#include <cstdio>
#include <cstdlib>

namespace {

extern "C" {
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern uint8 useDataFence asm("UseDataFence");           // 0xC88608
extern uint16 dataFence asm("DataFence");                // 0x88BDBE
extern int32 currentSaveFenceCount
    asm("currentSaveFenceCount");                        // 0xC88610
} // extern "C"

using Self = CTaskSimpleHitByGunFromRear;

} // namespace

__attribute__((weak)) CTask* Self::Clone() const {
    // Original: CTask::operator new(0x30), RunAnim long ctor
    // (0, 30, 4.0f, 407, "HitByGunFromRear", false), vptr store —
    // exactly a default-constructed copy. `this` is never
    // read (quirk, TERAMATI) and the allocation is not
    // null-checked (quirk, TERAMATI).
    return new Self();
}

__attribute__((weak)) void Self::Serialize() {
    // Saves only the virtual task type (malloc'd buffers,
    // not null-checked, TERAMATI). AddDataFence and
    // ClassSerializeError are inlined in this copy
    // (TERAMATI, unlike CTaskSimpleCower's): the fence
    // value/counter/UseDataFence handling and the discarded
    // sprintf below are the original's, quirks included.
    const int32 type = GetTaskType();
    if (const uint8 oldUseDataFence = useDataFence) {
        useDataFence = 0;
        const uint16 fence = static_cast<uint16>(
            static_cast<uint32>(currentSaveFenceCount) + dataFence);
        currentSaveFenceCount = static_cast<int32>(
            static_cast<uint32>(currentSaveFenceCount) + 1);
        void* buf = std::malloc(sizeof(uint16));
        *static_cast<uint16*>(buf) = fence;
        ExtSaveData(buf, static_cast<int32>(sizeof(uint16)));
        std::free(buf);
        useDataFence = oldUseDataFence;
    }
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 407) {
        // Inlined ClassSerializeError(407, GetTaskType()):
        // formatted, then thrown away (quirk, TERAMATI).
        char message[128];
        (void)std::sprintf(
            message,
            "ERROR - class %d is not type %d serialize is not "
            "this class expected",
            GetTaskType(), 407);
    }
}

__attribute__((weak)) bool
Self::IsInterruptable(const CPed* /*ped*/) const {
    // w0 = 0; ret — ped ignored (TERAMATI).
    return false;
}
