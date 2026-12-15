#include "TaskComplexKillPedGroupOnFoot.h"

#include <cmath>
#include <cstdlib>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x18 matrix ptr (position at matrix+0x30, or ped+0x08
// when null), ped+0x540 player-data holder (struct at
// *holder, byte +0x18 read here; name BELUM TERBUKTI),
// ped+0x548 CharCreatedBy byte (INFERENSI), ped+0x6AC
// health float (INFERENSI), ped+0x720 ped type int
// (6 = cop, INFERENSI), ped+0x8E0 lock-on target entity
// ptr (INFERENSI; its byte +0x5A low 3 bits are the entity
// type, 3 = ped, INFERENSI). CPedGroup stride 0x4A0 in
// CPedGroups::ms_groups, membership at group+0x10.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRunTimedAnimCtor(void* self, int32 group, int32 anim,
                         float blend, float speed, int32 time,
                         int32 type, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool ExtAreInSameGroup(const void* a, const void* b)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");

extern uint8 pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing
// vtables, so the inline subtasks' vtable pointers read
// as 0x10 there.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtLookAbout[] asm("_ZTV20CTaskSimpleLookAbout")
    __attribute__((weak));
extern char vtKillPedOnFoot[]
    asm("_ZTV25CTaskComplexKillPedOnFoot")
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

// Position floats of a ped (matrix+0x30, else ped+0x08).
const float* PedPos(const void* ped) {
    const void* matrix = At<const void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix != nullptr ? matrix : ped);
    return reinterpret_cast<const float*>(
        base + (matrix != nullptr ? 0x30 : 0x08));
}

} // namespace

// 0x5EC5FC
CTaskComplexKillPedGroupOnFoot::CTaskComplexKillPedGroupOnFoot(
    int32 groupID, CPed* currentPed)
    : m_iGroupID(groupID), m_pCurrentPed(currentPed) {
    // Implicit base ctor first, then the member stores
    // (TERAMATI order: base ctor, m_iGroupID, vtable,
    // m_pCurrentPed, register).
    if (m_pCurrentPed != nullptr) {
        ExtRegisterReference(
            m_pCurrentPed,
            reinterpret_cast<void**>(&m_pCurrentPed));
    }
}

// 0x5EC660 (D0 0x5EC6A0 adds CTask::operator delete)
CTaskComplexKillPedGroupOnFoot::
    ~CTaskComplexKillPedGroupOnFoot() {
    if (m_pCurrentPed != nullptr) {
        ExtCleanUpOldReference(
            m_pCurrentPed,
            reinterpret_cast<void**>(&m_pCurrentPed));
    }
    // m_pCurrentPed is not nulled (TERAMATI); the base
    // dtor call is implicit.
}

// 0x5EF3F0
CTask* CTaskComplexKillPedGroupOnFoot::Clone() const {
    void* mem = ExtTaskNew(0x28);
    return ::new (mem) CTaskComplexKillPedGroupOnFoot(
        m_iGroupID, m_pCurrentPed);
}

// 0x5EF458
int32 CTaskComplexKillPedGroupOnFoot::GetTaskType() const {
    return 1015;
}

// 0x5EC6E8
CTask* CTaskComplexKillPedGroupOnFoot::CreateNextSubTask(
    CPed* ped) {
    if (m_pCurrentPed != nullptr) {
        ExtCleanUpOldReference(
            m_pCurrentPed,
            reinterpret_cast<void**>(&m_pCurrentPed));
        m_pCurrentPed = nullptr;
    }
    // No null check on m_pSubTask (quirk, TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 200 || type == 422) {
        // 1302 hits CreateSubTask's default: nullptr.
        return CreateSubTask(1302, ped);
    }
    if (type != 1000) {
        return nullptr;
    }
    m_pCurrentPed = ComputeNearestLivingGroupPed(*ped, false);
    if (m_pCurrentPed == nullptr) {
        return CreateSubTask(422, ped);
    }
    ExtRegisterReference(
        m_pCurrentPed,
        reinterpret_cast<void**>(&m_pCurrentPed));
    return CreateSubTask(1000, ped);
}

// 0x5ECAC0
CTask* CTaskComplexKillPedGroupOnFoot::CreateFirstSubTask(
    CPed* ped) {
    if (m_pCurrentPed != nullptr) {
        const int32 type =
            ExtAreInSameGroup(ped, m_pCurrentPed) ? 200 : 1000;
        return CreateSubTask(type, ped);
    }
    m_pCurrentPed = ComputeNearestLivingGroupPed(*ped, false);
    if (m_pCurrentPed == nullptr) {
        return CreateSubTask(200, ped);
    }
    ExtRegisterReference(
        m_pCurrentPed,
        reinterpret_cast<void**>(&m_pCurrentPed));
    return CreateSubTask(1000, ped);
}

// 0x5ECB34
CTask* CTaskComplexKillPedGroupOnFoot::ControlSubTask(CPed*) {
    return m_pSubTask;
}

// 0x5EC798. The ped argument is never read (TERAMATI).
CTask* CTaskComplexKillPedGroupOnFoot::CreateSubTask(
    int32 type, CPed*) const {
    if (type == 1000) {
        // Inline CTaskComplexKillPedOnFoot(target, -1, 0, 0,
        // 0, competence 1), field by field as inlined.
        void* task = ExtTaskNew(0x50);
        ExtTaskComplexCtor(task);
        // Flag byte at 0x18: keep bits 0/1/3/7 of the
        // allocation, set bit2 (room to drag ped out).
        At<uint8>(task, 0x18) =
            static_cast<uint8>((At<uint8>(task, 0x18) & 0x8B) |
                               0x04);
        At<void*>(task, 0) = vtKillPedOnFoot + 0x10;
        At<CPed*>(task, 0x20) = m_pCurrentPed;
        At<uint8>(task, 0x34) = 1; // competence
        At<uint64>(task, 0x28) = 0; // ducking + time to duck
        At<uint32>(task, 0x30) = 0; // percentage duck chance
        At<int32>(task, 0x3C) = -1; // duration
        At<uint16>(task, 0x48) = 0; // timer active/stopped
        At<uint64>(task, 0x40) = 0; // timer start/duration
        if (m_pCurrentPed != nullptr) {
            ExtRegisterReference(
                m_pCurrentPed,
                reinterpret_cast<void**>(
                    &At<CPed*>(task, 0x20)));
        }
        // Clear bit3 (target killed) after registering.
        At<uint8>(task, 0x18) &= static_cast<uint8>(~0x08);
        At<uint32>(task, 0x38) = timeInMilliseconds;
        return static_cast<CTask*>(task);
    }
    if (type == 200) {
        void* task = ExtTaskNew(0x10);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtNone + 0x10;
        return static_cast<CTask*>(task);
    }
    if (type == 422) {
        void* task = ExtTaskNew(0x40);
        // Duration 3000 + (rand() & 0xFFFF) / 65536 * 1000,
        // truncated (constants TERAMATI from .rodata
        // 0x71354C / 0x7338EC, string 0x743C90).
        const int32 time = static_cast<int32>(
                               static_cast<float>(
                                   std::rand() & 0xFFFF) *
                               1.52587890625e-05f * 1000.0f) +
                           3000;
        ExtRunTimedAnimCtor(task, 0, 9, 4.0f, -4.0f, time,
                            422, "LookAbout", false);
        At<void*>(task, 0) = vtLookAbout + 0x10;
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

// 0x5EC8F4
CPed* CTaskComplexKillPedGroupOnFoot::
    ComputeNearestLivingGroupPed(const CPed& ped,
                                 bool leaderSearch) const {
    const void* membership =
        pedGroups +
        static_cast<int64>(m_iGroupID) * 0x4A0 + 0x10;

    CPed* fallback = nullptr;
    if (!leaderSearch) {
        const void* group = ExtGetPedsGroup(&ped);
        if (group != nullptr) {
            CPed* leader = static_cast<CPed*>(ExtGetLeader(
                static_cast<const uint8*>(group) + 0x10));
            if (leader != nullptr && leader != &ped) {
                void* lockOn = At<void*>(leader, 0x8E0);
                if (lockOn != nullptr &&
                    (At<uint8>(lockOn, 0x5A) & 0x07) == 3) {
                    fallback = static_cast<CPed*>(lockOn);
                } else {
                    fallback = ComputeNearestLivingGroupPed(
                        *leader, true);
                }
            }
        }
    }

    float bestDist = 3.4028234663852886e38f; // FLT_MAX
    CPed* best = nullptr;
    for (int32 i = 0; i < 8; ++i) {
        CPed* member =
            static_cast<CPed*>(ExtGetMember(membership, i));
        if (member == nullptr || member == fallback ||
            !ExtIsAlive(member) || member == &ped ||
            At<float>(member, 0x6AC) <= 0.0f ||
            ExtAreInSameGroup(member, &ped)) {
            continue;
        }
        const float* memberPos = PedPos(member);
        const float* pedPos = PedPos(&ped);
        const float dx = memberPos[0] - pedPos[0];
        const float dy = memberPos[1] - pedPos[1];
        const float dz = memberPos[2] - pedPos[2];
        const float distSq =
            std::fma(dx, dx, dy * dy) + dz * dz;
        if (distSq >= bestDist) {
            continue;
        }
        // Player gate: a wanted player member is only
        // accepted for a cop ped, or when ped was not
        // created by script (CharCreatedBy != 1,
        // INFERENSI). Rejection does not update bestDist.
        bool accept = true;
        if (ExtIsPlayer(member)) {
            const void* holder = At<const void*>(member, 0x540);
            const void* wanted = At<const void*>(holder, 0);
            if (At<uint8>(wanted, 0x18) != 0 &&
                At<int32>(&ped, 0x720) != 6) {
                accept = At<uint8>(&ped, 0x548) != 1;
            }
        }
        if (accept) {
            bestDist = distSq;
            best = member;
        }
    }
    return best != nullptr ? best : fallback;
}
