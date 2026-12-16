#include "TaskComplexGoToPointUntilCollisionAndStandStill.h"

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Virtual
// slots used: CEvent GetEventType 2 (+0x10), subtask
// MakeAbortable 7 (+0x38).

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

// Raw virtual call by vtable slot, so the event type can
// be compared unsigned and the subtask result returned
// unmasked exactly like the original.
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(
        const_cast<void*>(obj), 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self =
    CTaskComplexGoToPointUntilCollisionAndStandStill;

} // namespace

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vTarget, m_fTargetRadius,
                    m_fSlowDownDistance);
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (event) {
        // Unsigned bound check first (cmp/b.hi), so
        // negative types take the forwarding path; the
        // mask has bits 1, 5, 6 and 60 set (TERAMATI).
        const uint32 eventType =
            CallSlot<uint32>(event, 2);
        if (eventType <= 60 &&
            ((uint64(1) << eventType) &
             uint64(0x1000000000000062ULL))) {
            // Priority forced to 0, result discarded,
            // always false (quirk, TERAMATI).
            // m_pSubTask is dereferenced even when null.
            CallSlot<bool>(m_pSubTask, 7, ped, int32(0),
                           event);
            return false;
        }
    }
    return CallSlot<bool>(m_pSubTask, 7, ped, priority,
                          event);
}
