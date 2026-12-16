#include "TaskComplexBeStill.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed fields reached
// by raw offset: +0x585 flag byte (bit0 = in vehicle,
// INFERENSI from the branch selecting CarDrive vs
// StandStill; same offset/bit as the other task classes),
// +0x708 vehicle pointer (INFERENSI from the CarDrive ctor
// argument).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
// bool is `b` in the mangling (TERAMATI), not uint8 `h`.
void ExtCarDriveCtor(void* self, void* vehicle, void* utility,
                     bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable (the stored vptr then reads as 0x10 there).
extern char vtStandStill[] asm("_ZTV21CTaskSimpleStandStill")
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

using Self = CTaskComplexBeStill;

} // namespace

// 0x5F9C94 (weak in the locked build): operator new(0x18),
// CTaskComplex C2 inlined, vtable store. The subtask is not
// copied (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self;
}

// 0x5F9CD0 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 274;
}

// 0x5F9CD8 (weak). Saves only the virtual task type; the
// re-check against the hard-coded 274 (and the third
// GetTaskType call feeding ClassSerializeError) is the
// original's, TERAMATI.
__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 274)
        ExtClassSerializeError(274, GetTaskType());
}

// 0x5EFC58. m_pSubTask dereferenced with no null check
// (quirk, TERAMATI). 709 = CTaskSimpleCarDrive,
// 203 = CTaskSimpleStandStill (INFERENSI from the subtasks
// CreateFirstSubTask builds). The recreation is a tail
// jump through vtable slot 11, i.e. virtual dispatch on
// CreateFirstSubTask, not a direct call (TERAMATI).
CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 subType = m_pSubTask->GetTaskType();
    if (subType == 709 || subType == 203)
        return CreateFirstSubTask(ped);
    return nullptr;
}

// 0x5EFCB8.
CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (At<uint8>(ped, 0x585) & 1) {
        // In vehicle: CTaskSimpleCarDrive(vehicle, nullptr,
        // false), size 0x78 (TERAMATI).
        void* task = ExtTaskNew(0x78);
        ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr,
                        false);
        return static_cast<CTask*>(task);
    }
    // On foot: inline CTaskSimpleStandStill, size 0x28.
    // Field stores in the original's order (TERAMATI):
    // unaligned u64 zero at 0x16, u64 zero at 0x10 (covers
    // m_iDuration 0x10 and the timer at 0x14 except its pad
    // bytes 0x1E..0x1F, left untouched), u16 1 at 0x20
    // (m_bForever = 1, m_bTillStopped = 0; pad 0x22..0x23
    // untouched), vtable, m_fIdleBlendDelta 8.0f at 0x24.
    void* task = ExtTaskNew(0x28);
    ExtTaskSimpleCtor(task);
    At<uint64>(task, 0x16) = 0;
    At<uint64>(task, 0x10) = 0;
    At<uint16>(task, 0x20) = 1;
    At<void*>(task, 0) = vtStandStill + 0x10;
    At<float>(task, 0x24) = 8.0f;
    return static_cast<CTask*>(task);
}

// 0x5EFD38: `ldr x0, [x0, #0x10]; ret` — ped unused.
CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }
