#include "TaskComplexGotoDoorAndOpen.h"

#include <cmath>
#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity position:
// +0x08, or matrix (+0x18) + 0x30 when a matrix is present;
// matrix right vector at matrix + 0x00, forward at + 0x10.
// Door: dword flags at +0x64. Ped: clump +0x20, intelligence
// +0x538 (task manager at intelligence + 0x08, INFERENSI),
// anim group +0x630. Pad: halfword flags +0x110.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void ExtEventAreaCodesCtor(void* self, void* ped)
    asm("_ZN15CEventAreaCodesC1EP4CPed");
void ExtEventAreaCodesDtor(void* self)
    asm("_ZN15CEventAreaCodesD1Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void* ExtGetTaskSecondary(const void* taskMgr, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskMgr, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId"
        "11AnimationIdfb");

extern uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// Weak vtable references for the inline-constructed
// subtask, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Player pad halfword at +0x110 gains bit3 (TERAMATI).
void SetPlayerPadFlag(CPed* ped) {
    if (ExtIsPlayer(ped))
        At<uint16>(ExtGetPad(0), 0x110) |= 0x8;
}

// Inline CTaskSimpleGoToPoint ctor (TERAMATI): alloc 0x38,
// CTaskSimple base, go-to vtable, move state 4, target at
// +0x14, radius at +0x20, then go-to-point vtable and flag
// bytes +0x24 &= 0xC0, +0x25 &= 0xE0. The rest of the
// allocation is left untouched.
CTask* MakeGoToPoint(const CVector& target, float radius) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtGoTo + 0x10;
    At<int32>(task, 0x10) = 4;
    std::memcpy(static_cast<uint8*>(task) + 0x14, &target,
                sizeof(CVector));
    At<float>(task, 0x20) = radius;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    At<uint8>(task, 0x24) &= 0xC0;
    At<uint8>(task, 0x25) &= 0xE0;
    return static_cast<CTask*>(task);
}

using Self = CTaskComplexGotoDoorAndOpen;

void ZeroTimer(Self* self) {
    self->m_timer.m_iStartTime = 0;
    self->m_timer.m_iDuration = 0;
    self->m_timer.m_bIsActive = 0;
    self->m_timer.m_bIsStopped = 0;
}

uint8& Flags(Self* self) { return At<uint8>(self, 0x44); }

} // namespace

CTaskComplexGotoDoorAndOpen::CTaskComplexGotoDoorAndOpen(
    CObject* door)
    : m_pDoor(door) {
    ZeroTimer(this);
    // Bits0-3 assigned, upper nibble of the fresh allocation
    // preserved (TERAMATI). Vectors untouched (see header).
    Flags(this) = (Flags(this) & 0xF0) | 0x1;
    if (door)
        ExtRegisterReference(door,
                             reinterpret_cast<void**>(&m_pDoor));
}

CTaskComplexGotoDoorAndOpen::CTaskComplexGotoDoorAndOpen(
    const CVector& approachPos, const CVector& throughPos)
    : m_pDoor(nullptr), m_vecApproach(approachPos),
      m_vecThrough(throughPos) {
    ZeroTimer(this);
    // Bits0/1/3 cleared, bit2 and the upper nibble preserved
    // (TERAMATI quirk).
    Flags(this) &= 0xF4;
}

CTaskComplexGotoDoorAndOpen::~CTaskComplexGotoDoorAndOpen() {
    if (m_pDoor)
        ExtCleanUpOldReference(
            m_pDoor, reinterpret_cast<void**>(&m_pDoor));
}

CTask* CTaskComplexGotoDoorAndOpen::Clone() const {
    // Re-runs the matching ctor (TERAMATI): the door form
    // loses the points/timer/flag bits1-3, the point form
    // keeps only the two points.
    if (m_bHasDoor)
        return new Self(m_pDoor);
    return new Self(m_vecApproach, m_vecThrough);
}

int32 CTaskComplexGotoDoorAndOpen::GetTaskType() const {
    return 932;
}

bool CTaskComplexGotoDoorAndOpen::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (priority != 2)
        return false;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexGotoDoorAndOpen::CreateFirstSubTask(
    CPed* ped) {
    if (ExtIsPlayer(ped)) {
        At<uint16>(ExtGetPad(0), 0x110) |= 0x8;
        Flags(this) |= 0x8;
    }
    alignas(8) char event[0x18]; // CEventAreaCodes, DWARF size
    ExtEventAreaCodesCtor(event, ped);
    ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);

    // Timer start; m_bIsStopped is NOT cleared (TERAMATI).
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(timerNow);
    m_timer.m_iDuration = 1000;

    CTask* result;
    if (m_pDoor) {
        void* matrix = At<void*>(m_pDoor, 0x18);
        const CVector& doorPos = EntityPos(m_pDoor);
        const CVector& pedPos = EntityPos(ped);
        // Right/forward dereferenced with no null check on
        // the matrix (TERAMATI quirk).
        const CVector& right = At<CVector>(matrix, 0x00);
        const CVector& forward = At<CVector>(matrix, 0x10);
        // Centre of the doorway: door pos + right * 0.75.
        CVector center{std::fma(right.x, 0.75f, doorPos.x),
                       std::fma(right.y, 0.75f, doorPos.y),
                       std::fma(right.z, 0.75f, doorPos.z)};
        float dot = forward.y * (doorPos.y - pedPos.y);
        dot = std::fma(forward.x, doorPos.x - pedPos.x, dot);
        dot = std::fma(forward.z, doorPos.z - pedPos.z, dot);
        CVector half{-0.5f * forward.x, -0.5f * forward.y,
                     -0.5f * forward.z};
        if (dot > 0.0f) {
            m_vecApproach = {center.x + half.x,
                             center.y + half.y,
                             center.z + half.z};
            m_vecThrough = {std::fma(forward.x, 2.0f, center.x),
                            std::fma(forward.y, 2.0f, center.y),
                            std::fma(forward.z, 2.0f, center.z)};
        } else {
            m_vecApproach = {center.x - half.x,
                             center.y - half.y,
                             center.z - half.z};
            m_vecThrough = {std::fma(-forward.x, 2.0f, center.x),
                            std::fma(-forward.y, 2.0f, center.y),
                            std::fma(-forward.z, 2.0f, center.z)};
        }
        if (At<uint8>(m_pDoor, 0x64) & 0x8) {
            Flags(this) |= 0x4;
            At<uint32>(m_pDoor, 0x64) &= ~0x8u;
            At<uint32>(m_pDoor, 0x64) &= ~0x4u;
        }
        void* clump = At<void*>(ped, 0x20);
        if (ExtGetAssociation(clump, 2))
            ExtBlendAnimation(clump, At<int32>(ped, 0x630), 0,
                              1000.0f);
        result = MakeGoToPoint(m_vecApproach, 0.35f);
    } else if (m_bHasDoor) {
        // Door reference was cleaned up: no subtask.
        result = nullptr;
    } else {
        Flags(this) |= 0x2;
        result = MakeGoToPoint(m_vecThrough, 0.5f);
    }
    ExtEventAreaCodesDtor(event);
    return result;
}

CTask* CTaskComplexGotoDoorAndOpen::CreateNextSubTask(
    CPed* ped) {
    if (m_pSubTask->GetTaskType() != 900)
        return nullptr;
    if (m_bGoingThrough) {
        SetPlayerPadFlag(ped);
        return nullptr;
    }
    void* taskMgr =
        static_cast<uint8*>(At<void*>(ped, 0x538)) + 0x8;
    if (!ExtGetTaskSecondary(taskMgr, 4)) {
        void* runAnim = ExtTaskNew(0x30);
        ExtRunAnimCtor(runAnim, 0, 153, 8.0f, false);
        ExtSetTaskSecondary(taskMgr, runAnim, 4);
    }
    CTask* result = MakeGoToPoint(m_vecThrough, 0.2f);
    Flags(this) |= 0x2;
    return result;
}

CTask* CTaskComplexGotoDoorAndOpen::ControlSubTask(CPed* ped) {
    bool expired = false;
    if (m_timer.m_bIsActive) {
        uint32 start;
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            start = timerNow;
            m_timer.m_iStartTime = static_cast<int32>(timerNow);
        } else {
            start = static_cast<uint32>(m_timer.m_iStartTime);
        }
        expired = static_cast<uint32>(m_timer.m_iDuration) +
                      start <=
                  timerNow;
    }
    if (!expired && (m_pDoor || !m_bHasDoor))
        return m_pSubTask;
    if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
        SetPlayerPadFlag(ped);
        return nullptr;
    }
    return m_pSubTask;
}
