// CTaskSimpleChat — see TaskSimpleChat.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x58C9FC..0x58CC30 (D0/Clone/Serialize/IsInterruptable)
// of the locked target build. Reversed, NOT verified on
// device. All three out-of-line bodies are weak in the
// target (inline in TaskAnims.h, TERAMATI), hence the weak
// attribute here; the deleting D0 comes from the implicit
// destructor (CTaskSimpleAnim D2 + CTask::operator delete,
// TERAMATI).
//
// Externals reached via asm labels with the original
// mangled names (TERAMATI from the PLT relocations):
// CTask::operator new (Clone's 0x40 allocation),
// CTaskSimpleRunTimedAnim long ctor C2 (the inline ctor),
// CGenericGameStorage::_SaveDataToWorkBuffer and the
// UseDataFence/currentSaveFenceCount/DataFence globals
// (Serialize's inlined AddDataFence), malloc/free (the
// save buffers) and sprintf (the inlined
// ClassSerializeError, result discarded).

#include "TaskSimpleChat.h"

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

using Self = CTaskSimpleChat;

// One fenced int32 save through a malloc'd buffer, exactly
// as inlined twice in the original (TERAMATI): when
// UseDataFence is nonzero the inlined AddDataFence first
// writes (uint16)(currentSaveFenceCount + DataFence) as
// 2 bytes, counter incremented before the write,
// UseDataFence suppressed during it and restored to its
// original byte after. Buffers not null-checked.
void SaveValue(int32 value) {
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
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

} // namespace

__attribute__((weak)) CTask* Self::Clone() const {
    // Original: CTask::operator new(0x40), inline ctor with
    // m_iDuration as the only carried-over field, vptr
    // store — exactly a fresh task with the same duration.
    // m_pParent/m_pAnim/timer/hold/task type all reset
    // (quirks, TERAMATI), allocation not null-checked.
    return new Self(m_iDuration);
}

__attribute__((weak)) void Self::Serialize() {
    // GetTaskType() is called virtually up to three times
    // in the original (TERAMATI); keep all calls.
    // ClassSerializeError is inlined: the third call feeds
    // a sprintf whose result is discarded (quirk,
    // TERAMATI; format string at 0x75C9F0).
    SaveValue(GetTaskType());
    if (GetTaskType() == 416) {
        SaveValue(m_iDuration);
    } else {
        char error[128];
        std::sprintf(error,
                     "ERROR - class %d is not type %d serialize "
                     "is not this class expected",
                     GetTaskType(), 416);
    }
}

__attribute__((weak)) bool
Self::IsInterruptable(const CPed* /*ped*/) const {
    // w0 = 0; ret — ped never touched (TERAMATI).
    return false;
}
