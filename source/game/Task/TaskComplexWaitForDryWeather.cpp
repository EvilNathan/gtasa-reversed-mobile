#include "TaskComplexWaitForDryWeather.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. The
// StandStill subtask is built inline exactly as the
// original stores it: int +0x10 = 1000, qword +0x14 = 0
// (unaligned stur, covering +0x14..+0x1B), u16 +0x1C = 0,
// u16 +0x20 = 0 (both bool bytes at once), float +0x24 =
// 8.0f; bytes +0x1E..+0x1F and +0x22..+0x23 are never
// written (quirk). The
// field meanings follow the CTaskSimpleStandStill ctor
// signature (int, bool, bool, float) at 0x5EF660
// (INFERENSI for the names, TERAMATI for the stores).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern float weatherRain asm("_ZN8CWeather4RainE"); // 0xD21720
extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing it.
extern char vtStandStill[] asm("_ZTV21CTaskSimpleStandStill")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskComplexWaitForDryWeather;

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

Self::CTaskComplexWaitForDryWeather() = default;

Self::~CTaskComplexWaitForDryWeather() = default;

CTask* Self::Clone() const {
    // Fresh object; nothing is copied (TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 236; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    // Original: fcmp Rain, 0.2f; b.ge CreateFirstSubTask.
    // The >= form keeps NaN on the nullptr path, exactly
    // like the unordered b.ge not being taken (quirk).
    if (!(weatherRain >= 0.2f))
        return nullptr;
    return CreateFirstSubTask(ped);
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    void* task = ExtTaskNew(0x28);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x1C) = 0;
    At<uint64>(task, 0x14) = 0;
    At<uint16>(task, 0x20) = 0;
    At<int32>(task, 0x10) = 1000;
    At<void*>(task, 0) = vtStandStill + 0x10;
    At<float>(task, 0x24) = 8.0f;
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 236)
        ExtClassSerializeError(236, GetTaskType());
}
