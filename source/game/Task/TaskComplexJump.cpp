#include "TaskComplexJump.h"

#include <cstdlib>

#include "TaskSimpleClimb.h" // CTaskSimpleClimb (254, reversed)
#include "TaskSimpleJump.h"  // CTaskSimpleJump (210, reversed)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x18 matrix pointer (position z at matrix+0x38, or
// ped+0x10 when no matrix — CEntity layout INFERENSI),
// ped+0x584 uint64 flags; event vtable slot 2 = type query,
// event+0x24 int32, event+0x48/+0x0D bytes. The InAirAndLand
// subtask (240, size 0x20) is built inline like the original:
// CTaskComplex base, bytes +0x18=1/+0x19=0 (its ctor(true,
// false) field writes, TERAMATI at 0x644CD0), byte +0x1A=0,
// raised to 1 when the previous subtask was an invalid climb.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtHitHeadCtor(void* self) asm("_ZN18CTaskSimpleHitHeadC1Ev");
bool ExtIsInPlayersGroup(const void* ped)
    asm("_ZN10CPedGroups16IsInPlayersGroupEPK4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtInAirAndLand[] asm("_ZTV24CTaskComplexInAirAndLand")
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

uint64& PedFlags(CPed* ped) { return At<uint64>(ped, 0x584); }

int32 EventType(const CEvent* event) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(event, 0);
    return reinterpret_cast<Fn>(vtable[2])(event);
}

using Self = CTaskComplexJump;

// Inline CTaskComplexInAirAndLand(true, false); byte +0x1A is
// raised when the current subtask is an invalid climb (254
// with m_bInvalidClimb set). The subtask check happens after
// construction in the original (TERAMATI); order is invisible
// here because construction has no side effects beyond the
// allocation.
CTask* MakeInAirAndLand(const Self* self) {
    void* task = ExtTaskNew(0x20);
    ExtTaskComplexCtor(task);
    At<uint16>(task, 0x18) = 1; // bytes +0x18=1, +0x19=0
    At<uint8>(task, 0x1A) = 0;
    At<void*>(task, 0) = vtInAirAndLand + 0x10;
    CTask* sub = self->m_pSubTask;
    if (sub && sub->GetTaskType() == 254 &&
        static_cast<CTaskSimpleClimb*>(sub)->m_bInvalidClimb)
        At<uint8>(task, 0x1A) = 1;
    return static_cast<CTask*>(task);
}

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

Self::CTaskComplexJump(int32 forceClimb)
    : m_nForceClimb(forceClimb), m_bUsePlayerLaunchForce(false) {}

Self::~CTaskComplexJump() {}

CTask* Self::Clone() const {
    Self* clone = new Self(m_nForceClimb);
    clone->m_bUsePlayerLaunchForce = m_bUsePlayerLaunchForce;
    return clone;
}

int32 Self::GetTaskType() const { return 211; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 1 && event) {
        const int32 type = EventType(event);
        if (type == 9) {
            if (At<int32>(event, 0x24) == 54 &&
                At<uint8>(event, 0x48) && At<uint8>(event, 0x0D)) {
                PedFlags(ped) &= ~uint64(0x600);
                return true;
            }
        } else if (EventType(event) == 10) {
            // Type queried a second time (quirk, TERAMATI).
            PedFlags(ped) &= ~uint64(0x600);
            return true;
        }
    }
    // No null check on the subtask (quirk, TERAMATI).
    if (!m_pSubTask->MakeAbortable(ped, priority, event))
        return false;
    PedFlags(ped) &= ~uint64(0x600);
    return true;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 210: { // Jump finished
        const auto* jump =
            static_cast<const CTaskSimpleJump*>(m_pSubTask);
        if (!jump->m_bHasPedJumped) {
            PedFlags(ped) &= ~uint64(0x400);
            return CreateSubTask(1302, ped);
        }
        if (jump->m_bHasHitHead) {
            PedFlags(ped) |= uint64(0x400);
            return CreateSubTask(500, ped);
        }
        PedFlags(ped) |= uint64(0x200);
        if (jump->m_pClimbEnt && m_nForceClimb != -1)
            return CreateSubTask(254, ped);
        return CreateSubTask(240, ped);
    }
    case 254: // Climb: land unless flag bit 9 already cleared
        return CreateSubTask((PedFlags(ped) & 0x200) ? 240 : 1302,
                             ped);
    case 240: // InAirAndLand
    case 500: // HitHead
        PedFlags(ped) &= ~uint64(0x400);
        return CreateSubTask(1302, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 210: { // CTaskSimpleJump
        auto* jump = new CTaskSimpleJump(m_nForceClimb == 1);
        if (m_bUsePlayerLaunchForce || ExtIsInPlayersGroup(ped))
            jump->m_bUsePlayerLaunchForce = true;
        return jump;
    }
    case 240: // CTaskComplexInAirAndLand
        return MakeInAirAndLand(this);
    case 254: { // CTaskSimpleClimb, from the finished jump
        CTask* sub = m_pSubTask;
        if (!sub || sub->GetTaskType() != 210)
            return MakeInAirAndLand(this); // fallback (quirk)
        const auto* jump = static_cast<const CTaskSimpleJump*>(sub);
        const void* matrix = At<const void*>(ped, 0x18);
        const float pedZ =
            matrix ? At<float>(matrix, 0x38) : At<float>(ped, 0x10);
        const int8 heightForAnim =
            (jump->m_vecEdge.z - pedZ <
             CTaskSimpleClimb::ms_fMinForStretchGrab)
                ? int8(3)
                : int8(1);
        return new CTaskSimpleClimb(jump->m_pClimbEnt, jump->m_vecEdge,
                                    jump->m_fEdgeHeading,
                                    jump->m_nEdgeSurfaceType,
                                    heightForAnim,
                                    m_nForceClimb == 1);
    }
    case 500: { // CTaskSimpleHitHead (ctor not yet reversed)
        void* task = ExtTaskNew(0x20);
        ExtHitHeadCtor(task);
        return static_cast<CTask*>(task);
    }
    case 1302: // terminal
        PedFlags(ped) &= ~uint64(0x200);
        return nullptr;
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // The original duplicates the 210 construction inline
    // (TERAMATI); behaviour is identical to CreateSubTask(210).
    return CreateSubTask(210, ped);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 211) {
        ExtClassSerializeError(211, GetTaskType());
        return;
    }
    // m_bUsePlayerLaunchForce is not saved (quirk, TERAMATI).
    SaveValue<int32>(m_nForceClimb);
}
