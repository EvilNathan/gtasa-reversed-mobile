// CTaskSimpleHitByGunFromLeft — see TaskSimpleHitByGunFromLeft.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x58C34C..0x58C4F8 (D0/Clone/Serialize/IsInterruptable)
// of the locked target build. Reversed, NOT verified on
// device. All three out-of-line bodies are weak in the
// target (inline in TaskAnims.h, TERAMATI), hence the weak
// attribute here; the deleting D0 comes from the implicit
// destructor (CTaskSimpleAnim D2 + CTask::operator delete,
// TERAMATI).

#include "TaskSimpleHitByGunFromLeft.h"

#include <cstdio>
#include <cstdlib>

namespace {

extern "C" {
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern uint8 useDataFence asm("UseDataFence");           // 0xC88608
extern int32 currentSaveFenceCount asm("currentSaveFenceCount"); // 0xC88610
extern uint16 dataFence asm("DataFence");                // 0x88BDBE
} // extern "C"

using Self = CTaskSimpleHitByGunFromLeft;

} // namespace

__attribute__((weak)) CTask* Self::Clone() const {
    // Original: CTask::operator new(0x30), RunAnim long ctor
    // (0, 29, 4.0f, 409, "HitByGunFromLeft", false), vptr store —
    // exactly a default-constructed copy. `this` is never
    // read (quirk, TERAMATI) and the allocation is not
    // null-checked (quirk, TERAMATI).
    return new Self();
}

__attribute__((weak)) void Self::Serialize() {
    // Saves only the virtual task type (malloc'd buffers,
    // not null-checked, TERAMATI). AddDataFence is inlined:
    // fence value (uint16)(count + DataFence), counter
    // incremented before the write, UseDataFence suppressed
    // during it and restored after (TERAMATI order).
    const int32 type = GetTaskType();
    const uint8 useFence = useDataFence;
    if (useFence) {
        const int32 count = currentSaveFenceCount;
        useDataFence = 0;
        currentSaveFenceCount = count + 1;
        const uint16 fence =
            static_cast<uint16>(count + dataFence);
        void* buf = std::malloc(sizeof(uint16));
        *static_cast<uint16*>(buf) = fence;
        ExtSaveData(buf, static_cast<int32>(sizeof(uint16)));
        std::free(buf);
        useDataFence = useFence;
    }
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    // ClassSerializeError inlined: the third GetTaskType
    // call feeds a sprintf whose result is discarded
    // (quirk, TERAMATI; format string at 0x75C9F0).
    if (GetTaskType() != 409) {
        char error[128];
        std::sprintf(error,
                     "ERROR - class %d is not type %d serialize "
                     "is not this class expected",
                     GetTaskType(), 409);
    }
}

__attribute__((weak)) bool
Self::IsInterruptable(const CPed* /*ped*/) const {
    // w0 = 0; ret — ped ignored (TERAMATI).
    return false;
}
