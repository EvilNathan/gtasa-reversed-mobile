#include "TaskAllocatorAttack.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped weapon: current-slot
// int8 at +0x8DC, weapon array at +0x730 with 0x20 stride
// (names INFERENSI). Group: CPedGroups::ms_groups stride 0x4A0,
// membership at +0x10. The stack CTaskAllocatorKillOnFoot is
// 0x18 bytes: vptr 0x00, m_pTarget 0x08, m_GroupTargetID 0x10
// (INFERENSI names, offsets TERAMATI from the inlined
// ctor/dtor here).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
void ExtKillOnFootAllocateTasks(void* self, void* intel)
    asm("_ZN24CTaskAllocatorKillOnFoot13AllocateTasks"
        "EP21CPedGroupIntelligence");

extern uint8 pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtKillOnFoot[] asm("_ZTV24CTaskAllocatorKillOnFoot")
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

const void* CurrentWeapon(const void* ped) {
    const int8 slot = At<const int8>(ped, 0x8DC);
    return static_cast<const uint8*>(ped) + 0x730 + slot * 0x20;
}

using Self = CTaskAllocatorAttack;

// Inlined CTaskAllocatorKillOnFoot(m_pTarget, m_GroupTargetID)
// on the stack, its AllocateTasks, then the inlined destructor
// (vtable reset + reference cleanup). The timer is (re)set to
// now + 3000 ms first; m_bIsStopped is left as-is (quirk
// TERAMATI — ProcessGroup's stopped branch clears it earlier).
void RunKillOnFoot(Self* self, CPedGroupIntelligence* intel) {
    self->m_NextUpdateTimer.m_iStartTime =
        static_cast<int32>(timeInMilliseconds);
    self->m_NextUpdateTimer.m_iDuration = 3000;
    self->m_NextUpdateTimer.m_bIsActive = 1;

    alignas(8) uint8 killOnFoot[0x18];
    At<void*>(killOnFoot, 0x0) = vtKillOnFoot + 0x10;
    At<CPed*>(killOnFoot, 0x8) = self->m_pTarget;
    At<int32>(killOnFoot, 0x10) = self->m_GroupTargetID;
    if (self->m_pTarget)
        ExtRegisterReference(
            self->m_pTarget,
            reinterpret_cast<void**>(killOnFoot + 0x8));
    ExtKillOnFootAllocateTasks(killOnFoot, intel);
    At<void*>(killOnFoot, 0x0) = vtKillOnFoot + 0x10;
    void* target = At<void*>(killOnFoot, 0x8);
    if (target)
        ExtCleanUpOldReference(
            target, reinterpret_cast<void**>(killOnFoot + 0x8));
}

} // namespace

// 0x669278
Self::CTaskAllocatorAttack(CPed* pAttacked, int32 groupID,
                           CPed* pOriginator)
    : m_pTarget(pAttacked), m_GroupTargetID(groupID),
      m_pOriginator(pOriginator) {
    m_NextUpdateTimer.m_iStartTime = 0;
    m_NextUpdateTimer.m_iDuration = 0;
    m_NextUpdateTimer.m_bIsActive = 0;
    m_NextUpdateTimer.m_bIsStopped = 0;
    if (m_pTarget)
        ExtRegisterReference(
            m_pTarget, reinterpret_cast<void**>(&m_pTarget));
    // Reloaded after the first registration (quirk TERAMATI).
    if (m_pOriginator)
        ExtRegisterReference(
            m_pOriginator,
            reinterpret_cast<void**>(&m_pOriginator));
}

// 0x66ACA0 (D1/D2); D0 0x6692E8 adds the pool free.
Self::~CTaskAllocatorAttack() {
    if (m_pTarget)
        ExtCleanUpOldReference(
            m_pTarget, reinterpret_cast<void**>(&m_pTarget));
    if (m_pOriginator)
        ExtCleanUpOldReference(
            m_pOriginator,
            reinterpret_cast<void**>(&m_pOriginator));
}

// 0x669654
void Self::AllocateTasks(CPedGroupIntelligence* intel) {
    RunKillOnFoot(this, intel);
}

// 0x669564
CTaskAllocator* Self::ProcessGroup(CPedGroupIntelligence* intel) {
    CTaskTimer& timer = m_NextUpdateTimer;
    if (timer.m_bIsActive) {
        const uint32 now = timeInMilliseconds;
        uint32 start;
        if (timer.m_bIsStopped) {
            // Stop() is undone by restarting the timer at now,
            // so with a positive duration this call never
            // allocates (quirk TERAMATI).
            timer.m_bIsStopped = 0;
            timer.m_iStartTime = static_cast<int32>(now);
            start = now;
        } else {
            start = static_cast<uint32>(timer.m_iStartTime);
        }
        // Unsigned expiry compare (quirk TERAMATI).
        if (start + static_cast<uint32>(timer.m_iDuration) > now)
            return this;
    }
    RunKillOnFoot(this, intel);
    return this;
}

// 0x66AEF8
int32 Self::GetType() const {
    return 1;
}

// 0x669378
uint32 Self::TargetIsArmed() {
    if (m_GroupTargetID == -1)
        return ExtIsTypeMelee(CurrentWeapon(m_pTarget)) ? 0 : 1;
    const uint8* membership =
        pedGroups + m_GroupTargetID * 0x4A0 + 0x10;
    for (int32 i = 0; i < 8; ++i) {
        if (!ExtGetMember(membership, i))
            continue;
        // Second call, result used unchecked (quirk TERAMATI).
        const void* ped = ExtGetMember(membership, i);
        if (!ExtIsTypeMelee(CurrentWeapon(ped)))
            return 1;
    }
    return 0;
}
