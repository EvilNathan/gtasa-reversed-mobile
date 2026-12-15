#include "TaskComplexPresentIDToCop.h"

#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Entity
// position (inlined GetPosition, TERAMATI): the matrix
// pointer at +0x18, position at matrix+0x30, or at
// entity+0x08 when there is no matrix; only x/y are
// read. Neither cop nor ped is null-checked anywhere
// (quirk).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int16 ExtPedSay(void* ped, uint16 event, uint32 arg,
                float volume, uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtAchieveHeadingCtor(void* self, float heading,
                           float headingChangeRateFrac,
                           float headingTolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRunTimedAnimCtor(void* self, int32 group,
                         int32 anim, float blend,
                         float endBlend, int32 duration,
                         int32 taskType, const char* name,
                         bool loop)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");

extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE"); // 0x760A14, 0.5f
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE"); // 0x760A18, 0.2f
// Weak: resolved from the original binary at
// integration; host tests link with this null instead
// of stubbing the vtable.
extern char vtHandsUp[] asm("_ZTV18CTaskSimpleHandsUp")
    __attribute__((weak));
} // extern "C"

template <typename T>
T At(const void* base, std::size_t off) {
    T value;
    std::memcpy(&value,
                static_cast<const uint8*>(base) + off,
                sizeof(T));
    return value;
}

void PosXY(const void* entity, float& x, float& y) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* pos =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x8;
    std::memcpy(&x, pos, sizeof(float));
    std::memcpy(&y, pos + sizeof(float), sizeof(float));
}

// Shared body of CreateSubTask(902) and
// CreateFirstSubTask (duplicated in the original,
// TERAMATI): allocation first, then the heading is
// computed from cop to ped and limited, then the
// statics are read.
CTask* MakeAchieveHeading(const CPed* cop,
                          const CPed* ped) {
    void* task = ExtTaskNew(0x20);
    float copX, copY, pedX, pedY;
    PosXY(cop, copX, copY);
    PosXY(ped, pedX, pedY);
    const float heading = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(copX, copY, pedX,
                                       pedY));
    const float rate = headingChangeRateFrac;
    const float tolerance = headingTolerance;
    ExtAchieveHeadingCtor(task, heading, rate, tolerance);
    return static_cast<CTask*>(task);
}

using Self = CTaskComplexPresentIDToCop;

} // namespace

Self::CTaskComplexPresentIDToCop(CPed* hassleCop)
    : m_pHassleCop(hassleCop) {
    ExtRegisterReference(
        hassleCop,
        reinterpret_cast<void**>(&m_pHassleCop));
}

Self::~CTaskComplexPresentIDToCop() {
    if (m_pHassleCop)
        ExtCleanUpOldReference(
            m_pHassleCop,
            reinterpret_cast<void**>(&m_pHassleCop));
}

CTask* Self::Clone() const {
    // Inline ctor in the original: the clone registers
    // the same cop again (TERAMATI).
    return new Self(m_pHassleCop);
}

int32 Self::GetTaskType() const { return 106; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    // Subtask dereferenced unchecked (quirk); its type
    // is read once.
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 413)
        return CreateSubTask(1302, ped);
    if (type == 902) {
        ExtPedSay(ped, 69, 0, 1.0f, 0, 0, 0);
        return CreateSubTask(413, ped);
    }
    return nullptr;
}

CTask* Self::CreateSubTask(int32 type,
                           const CPed* ped) const {
    if (type == 413) {
        void* task = ExtTaskNew(0x40);
        ExtRunTimedAnimCtor(task, 0, 142, 4.0f, -4.0f,
                            3000, 413, "HandsUp", false);
        void* vtable = vtHandsUp + 0x10;
        std::memcpy(task, &vtable, sizeof(vtable));
        return static_cast<CTask*>(task);
    }
    if (type == 902)
        return MakeAchieveHeading(m_pHassleCop, ped);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    return MakeAchieveHeading(m_pHassleCop, ped);
}

CTask* Self::ControlSubTask(CPed*) {
    if (m_pHassleCop)
        return m_pSubTask;
    return nullptr;
}

float Self::ComputeTargetHeading(const CPed& ped) const {
    float copX, copY, pedX, pedY;
    PosXY(m_pHassleCop, copX, copY);
    PosXY(&ped, pedX, pedY);
    return ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(copX, copY, pedX,
                                       pedY));
}
