#include "TaskComplexHitResponse.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendAmount, int32 taskType,
                    const char* name, bool arg6)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtFront[] asm("_ZTV23CTaskSimpleHitFromFront")
    __attribute__((weak));
extern char vtLeft[] asm("_ZTV22CTaskSimpleHitFromLeft")
    __attribute__((weak));
extern char vtBack[] asm("_ZTV22CTaskSimpleHitFromBack")
    __attribute__((weak));
extern char vtRight[] asm("_ZTV23CTaskSimpleHitFromRight")
    __attribute__((weak));
} // extern "C"

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

// The inline CTaskSimpleHitFrom* construction the original
// repeats per side (TERAMATI): RunAnim base ctor, then the
// subclass vtable pointer overwrites the base one.
CTask* MakeHit(int32 animId, int32 taskType, const char* name,
               char* vtable) {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, animId, 4.0f, taskType, name, false);
    *static_cast<void**>(task) = vtable + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

using Self = CTaskComplexHitResponse;

Self::CTaskComplexHitResponse(int32 hitSide)
    : m_iHitSide(hitSide) {}

Self::~CTaskComplexHitResponse() = default;

CTask* Self::Clone() const { return new Self(m_iHitSide); }

int32 Self::GetTaskType() const { return 230; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    // Unsigned switch: negative sides hit the default too.
    // Case order TERAMATI from the jump table at 0x75F018.
    switch (static_cast<uint32>(m_iHitSide)) {
    case 0:
        return MakeHit(32, 404, "HitFromFront", vtFront);
    case 1:
        return MakeHit(33, 405, "HitFromLeft", vtLeft);
    case 2:
        return MakeHit(34, 403, "HitFromBack", vtBack);
    case 3:
        return MakeHit(35, 406, "HitFromRight", vtRight);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 230) {
        ExtClassSerializeError(230, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iHitSide);
}
