#include "TaskComplexMoveBackAndJump.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Inline subtask
// layout (ctor inlined here): HitWall 0x30, built by the
// CTaskSimpleRunAnim base ctor (AssocGroupId 0,
// AnimationId 38, blend 4.0f, int 411, "HitWall" at
// 0x75CACC, bool false; the int's role as the task type is
// INFERENSI from its value) and then the HitWall vtable
// pointer. Jump subtask: 0x20, CTaskComplexJump(0).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blend, int32 taskType,
                    const char* animName, bool arg6)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void ExtJumpCtor(void* self, int32 arg)
    asm("_ZN16CTaskComplexJumpC1Ei");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable.
extern char vtHitWall[] asm("_ZTV18CTaskSimpleHitWall")
    __attribute__((weak));
} // extern "C"

using Self = CTaskComplexMoveBackAndJump;

// Inline CTaskSimpleHitWall construction, identical at
// both call sites in the original (TERAMATI).
CTask* MakeHitWall() {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, 38, 4.0f, 411, "HitWall", false);
    *static_cast<void**>(task) = vtHitWall + 0x10;
    return static_cast<CTask*>(task);
}

// CTaskComplexJump(0), identical at both call sites.
CTask* MakeJump() {
    void* task = ExtTaskNew(0x20);
    ExtJumpCtor(task, 0);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexMoveBackAndJump() = default;

Self::~CTaskComplexMoveBackAndJump() = default;

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 511; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // No null check on the subtask, and the Jump is built
    // directly here rather than via CreateSubTask(211)
    // (quirks, TERAMATI).
    if (m_pSubTask->GetTaskType() == 411)
        return MakeJump();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    // Built directly here in the original (not via
    // CreateSubTask(411)); same construction.
    return MakeHitWall();
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}

CTask* Self::CreateSubTask(int32 type) const {
    switch (type) {
    case 411:
        return MakeHitWall();
    case 211:
        return MakeJump();
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    // Only the task type is saved; GetTaskType is called
    // virtually up to three times (quirk, TERAMATI).
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 511)
        ExtClassSerializeError(511, GetTaskType());
}
