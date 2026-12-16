#include "TaskComplexWaitAtAttractor.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The subtask built by
// CreateFirstSubTask is a CTaskSimpleStandStill (0x28)
// constructed inline in the original: CTaskSimple base,
// m_iDuration +0x10 = 10000, m_timer +0x14 zeroed (start and
// duration as one qword, isActive/isStopped as one strh),
// m_bForever/m_bTillStopped +0x20 zeroed with one strh
// (padding +0x22..+0x23 untouched, as in the out-of-line
// CTaskSimpleStandStill ctor), m_fIdleBlendDelta +0x24 =
// 8.0f. Field names
// from TaskSimpleStandStill.h (already reversed).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");

// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable, so the subtask vtable pointer reads as 0x10.
extern char vtStandStill[] asm("_ZTV21CTaskSimpleStandStill")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

} // namespace

CTaskComplexWaitAtAttractor::CTaskComplexWaitAtAttractor(
    CPedAttractor* attractor, int32 slot)
    : m_pAttractor(attractor), m_iSlot(slot) {}

CTaskComplexWaitAtAttractor::~CTaskComplexWaitAtAttractor() =
    default;

CTask* CTaskComplexWaitAtAttractor::Clone() const {
    return new CTaskComplexWaitAtAttractor(m_pAttractor, m_iSlot);
}

int32 CTaskComplexWaitAtAttractor::GetTaskType() const {
    return 234;
}

CTask* CTaskComplexWaitAtAttractor::CreateNextSubTask(
    CPed* /*ped*/) {
    // Always nullptr, no attractor bookkeeping (quirk,
    // TERAMATI): m_pAttractor/m_iSlot are never read here.
    return nullptr;
}

CTask* CTaskComplexWaitAtAttractor::CreateFirstSubTask(
    CPed* /*ped*/) {
    // Ped, attractor and slot all ignored (quirk, TERAMATI):
    // a fixed 10000 ms stand-still, inline-constructed.
    void* task = ExtTaskNew(0x28);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtStandStill + 0x10;
    At<int32>(task, 0x10) = 10000; // m_iDuration
    At<uint64>(task, 0x14) = 0;    // m_timer start/duration
    At<uint16>(task, 0x1C) = 0;    // m_timer isActive/isStopped
    At<uint16>(task, 0x20) = 0;    // m_bForever/m_bTillStopped
    At<float>(task, 0x24) = 8.0f;  // m_fIdleBlendDelta
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexWaitAtAttractor::ControlSubTask(
    CPed* /*ped*/) {
    return m_pSubTask;
}
