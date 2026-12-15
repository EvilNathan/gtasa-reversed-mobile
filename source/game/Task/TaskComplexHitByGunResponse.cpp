#include "TaskComplexHitByGunResponse.h"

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
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtFront[] asm("_ZTV28CTaskSimpleHitByGunFromFront")
    __attribute__((weak));
extern char vtLeft[] asm("_ZTV27CTaskSimpleHitByGunFromLeft")
    __attribute__((weak));
extern char vtRear[] asm("_ZTV27CTaskSimpleHitByGunFromRear")
    __attribute__((weak));
extern char vtRight[] asm("_ZTV28CTaskSimpleHitByGunFromRight")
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

// The inline CTaskSimpleHitByGunFrom* construction the
// original repeats per side (TERAMATI): RunAnim base ctor,
// then the subclass vtable pointer overwrites the base one.
CTask* MakeHitByGun(int32 animId, int32 taskType,
                    const char* name, char* vtable) {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, animId, 4.0f, taskType, name, false);
    *static_cast<void**>(task) = vtable + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

using Self = CTaskComplexHitByGunResponse;

Self::CTaskComplexHitByGunResponse(int32 hitSide)
    : m_iHitSide(hitSide) {}

Self::~CTaskComplexHitByGunResponse() = default;

CTask* Self::Clone() const { return new Self(m_iHitSide); }

int32 Self::GetTaskType() const { return 231; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Unsigned (priority - 1) <= 1, i.e. priorities 1 and 2.
    // No null check on m_pSubTask in the original (quirk).
    if (static_cast<uint32>(priority - 1) > 1)
        return false;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    // Unsigned switch: negative sides hit the default too.
    switch (static_cast<uint32>(m_iHitSide)) {
    case 0:
        return MakeHitByGun(28, 408, "HitByGunFromFront",
                            vtFront);
    case 1:
        return MakeHitByGun(29, 409, "HitByGunFromLeft", vtLeft);
    case 2:
        return MakeHitByGun(30, 407, "HitByGunFromRear", vtRear);
    case 3:
        return MakeHitByGun(31, 410, "HitByGunFromRight",
                            vtRight);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 231) {
        ExtClassSerializeError(231, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iHitSide);
}
