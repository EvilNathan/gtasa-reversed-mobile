#include "TaskComplexUseScriptedAttractor.h"

#include <cstddef>
#include <cstdint>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields:
// attractor m_pEffect +0x08 (name from
// Peds/PedAttractor.h); CScripted2dEffects::ms_effects
// (0xCC14C8, 64 effects of 0x40),
// ms_effectSequenceTaskIDs (0xCC0AC4, int32 per effect),
// CTaskSequences::ms_taskSequence (0xC9CB90, stride 0x70,
// m_iRefCount +0x6C). The subtask is an inline-constructed
// CTaskComplexUseSequence (0x28): m_id +0x18,
// m_iProgress1 +0x1C = 0, m_iProgress2 +0x20 = -1,
// m_iRepeatProgress +0x24 = 0 (field names from
// TaskComplexUseSequence.h).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");

extern char msEffects[] asm("_ZN18CScripted2dEffects10ms_effectsE");
extern int32 msEffectSequenceTaskIDs[]
    asm("_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE");
extern char msTaskSequence[]
    asm("_ZN14CTaskSequences15ms_taskSequenceE");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable, so the subtask vtable pointer reads as 0x10.
extern char vtUseSequence[] asm("_ZTV23CTaskComplexUseSequence")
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

} // namespace

CTaskComplexUseScriptedAttractor::
    CTaskComplexUseScriptedAttractor(
        const CPedAttractor* attractor)
    : m_pPedAttractor(attractor) {}

CTaskComplexUseScriptedAttractor::
    ~CTaskComplexUseScriptedAttractor() = default;

CTask* CTaskComplexUseScriptedAttractor::Clone() const {
    return new CTaskComplexUseScriptedAttractor(m_pPedAttractor);
}

int32 CTaskComplexUseScriptedAttractor::GetTaskType() const {
    return 249;
}

CTask* CTaskComplexUseScriptedAttractor::CreateNextSubTask(
    CPed* /*ped*/) {
    return nullptr;
}

CTask* CTaskComplexUseScriptedAttractor::CreateFirstSubTask(
    CPed* /*ped*/) {
    // Inlined CScripted2dEffects::GetIndex(m_pEffect)
    // (0x6C0C18): exact 0x40-slot match within the first
    // 64 effects, by repeated subtraction (quirk kept; a
    // pointer before the array or between slots never
    // reaches zero and the search gives up past slot 63).
    const void* effect = At<const void*>(m_pPedAttractor, 0x8);
    int64 remaining =
        static_cast<int64>(reinterpret_cast<std::uintptr_t>(
            effect)) -
        static_cast<int64>(
            reinterpret_cast<std::uintptr_t>(msEffects)) +
        0x40;
    int64 index = 0;
    for (;;) {
        remaining -= 0x40;
        if (remaining == 0)
            break;
        if (index > 0x3E)
            return nullptr;
        ++index;
    }

    const int32 taskId = msEffectSequenceTaskIDs[index];
    void* task = ExtTaskNew(0x28);
    ExtComplexCtor(task);
    At<int32>(task, 0x18) = taskId;
    At<int32>(task, 0x24) = 0;
    // One 8-byte store at +0x1C: m_iProgress1 = 0,
    // m_iProgress2 = -1 (TERAMATI).
    At<int64>(task, 0x1C) = -0x100000000LL;
    At<void*>(task, 0) = vtUseSequence + 0x10;
    // ++ms_taskSequence[taskId].m_iRefCount, no validity
    // check on taskId (quirk, TERAMATI).
    ++At<int32>(msTaskSequence +
                    static_cast<int64>(taskId) * 0x70,
                0x6C);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexUseScriptedAttractor::ControlSubTask(
    CPed* /*ped*/) {
    return m_pSubTask;
}
