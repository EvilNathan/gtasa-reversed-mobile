// CTaskSimpleFinishBrain — see TaskSimpleFinishBrain.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x3F87FC..0x3F8914 of the locked target build (D0 is the
// inline dtor in the header; Clone/GetTaskType/Serialize are
// below). Reversed, NOT verified on device.
//
// Externals reached via asm labels with the original mangled
// names (TERAMATI from the PLT/GOT relocations):
// _Z12AddDataFencev (0x575BC0),
// _ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi
// (0x575490), _Z19ClassSerializeErrorii (0x575C78) and the
// UseDataFence byte (0xC88608, read with ldrb; declared
// uint8 here like the other task TUs). Clone/D0 reach only
// CTask::operator new/delete and the CTaskSimple base
// ctor/dtor, declared by TaskAttack.h with the original
// mangled names (_ZN5CTasknwEm, _ZN11CTaskSimpleC2Ev,
// _ZN11CTaskSimpleD2Ev, _ZN5CTaskdlEPv — TERAMATI).

#include "TaskSimpleFinishBrain.h"

#include <cstdlib>

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

using Self = CTaskSimpleFinishBrain;

} // namespace

// 0x3F8820 (weak in the locked build): operator new(0x10),
// CTaskSimple C2 inlined, vtable store. `this` is never
// read, so m_pParent is not copied (quirk, TERAMATI), and
// the allocation is not null-checked (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self;
}

// 0x3F885C (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 1801;
}

// 0x3F886C (weak). Saves only the virtual task type; the
// re-check against the hard-coded 1801 (and the third
// GetTaskType call feeding ClassSerializeError) is the
// original's, TERAMATI. The malloc result is stored through
// unchecked (quirk, TERAMATI).
__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 1801)
        ExtClassSerializeError(1801, GetTaskType());
}
