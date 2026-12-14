#include "TaskComplexSeekCoverUntilTargetDead.h"

#include <cfloat>
#include <cmath>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x18 matrix ptr (position at matrix+0x30, or ped+0x08
// when null), ped+0x730 weapon slots (0x20 stride), ped+0x8DC
// current weapon slot int8; CPedGroup stride 0x4A0 in
// CPedGroups::ms_groups with the membership at +0x10.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
bool ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float frac,
                       float tolerance)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");

extern uint8 msGroups[] asm("_ZN10CPedGroups9ms_groupsE");
// 0.5 / 0.2 in the locked build (TERAMATI, .rodata).
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtask's vtable pointers read as 0x10 there.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI41CEntitySeekPos"
        "CalculatorRadiusAngleOffsetE")
    __attribute__((weak));
extern char vtSeekPosCalc[]
    asm("_ZTV41CEntitySeekPosCalculatorRadiusAngleOffset")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

void CleanRef(CPed** ref) {
    if (*ref)
        ExtCleanUpOldReference(*ref,
                               reinterpret_cast<void**>(ref));
}
void RegisterRef(CPed** ref) {
    if (*ref)
        ExtRegisterReference(*ref,
                             reinterpret_cast<void**>(ref));
}

// Position via matrix ptr at +0x18 (matrix+0x30), else the
// inline vector at +0x08 (TERAMATI in GetCoverPed).
void GetPos(const void* ped, float out[3]) {
    const void* matrix = At<void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(ped) + 0x08);
    out[0] = *reinterpret_cast<const float*>(base);
    out[1] = *reinterpret_cast<const float*>(base + 4);
    out[2] = *reinterpret_cast<const float*>(base + 8);
}

CTask* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

// The sequence built by CreateFirstSubTask and by
// ControlSubTask's rebuild path (identical stores, TERAMATI):
// seek coverPed, turn to face targetPed, stand still 2000 ms.
CTask* BuildSequence(CPed* coverPed, CPed* targetPed) {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);

    // Inline CTaskComplexSeekEntity<RadiusAngleOffset> ctor
    // (size 0x68; member names DWARF TaskSeekEntity.h):
    // m_pEntity=coverPed, m_iMaxSeekTime=50000, m_iPeriod=1000,
    // m_fTargetRadius=1, m_fSlowDownDistance=2,
    // m_fGoToPointDistance=0,
    // m_fFollowNodeThresholdHeightChange=2, both timers zeroed,
    // calculator radius 1.5 / angle pi (names INFERENSI),
    // m_iMoveState=6, flag byte low nibble 3 (m_bPlayTiredAnim
    // + m_bFaceEntityWhenDone, INFERENSI bit order) with the
    // high nibble left as allocation garbage (quirk).
    void* seek = ExtTaskNew(0x68);
    ExtTaskComplexCtor(seek);
    At<void*>(seek, 0) = vtSeekEntity + 0x10;
    At<void*>(seek, 0x18) = coverPed;
    At<int32>(seek, 0x20) = 50000;
    At<int32>(seek, 0x24) = 1000;
    At<float>(seek, 0x28) = 1.0f;
    At<float>(seek, 0x2C) = 2.0f;
    At<float>(seek, 0x30) = 0.0f;
    At<float>(seek, 0x34) = 2.0f;
    At<uint64>(seek, 0x38) = 0;
    At<uint16>(seek, 0x40) = 0;
    At<uint64>(seek, 0x44) = 0;
    At<uint16>(seek, 0x4C) = 0;
    At<void*>(seek, 0x50) = vtSeekPosCalc + 0x10;
    At<uint64>(seek, 0x58) = 0;
    At<int32>(seek, 0x60) = 6;
    At<uint8>(seek, 0x64) =
        static_cast<uint8>((At<uint8>(seek, 0x64) & 0xF0) | 3);
    if (coverPed)
        ExtRegisterReference(coverPed, &At<void*>(seek, 0x18));
    At<float>(seek, 0x58) = 1.5f;
    At<float>(seek, 0x5C) = 3.14159265358979f;
    ExtSequenceAddTask(sequence, seek);

    void* turn = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(turn, targetPed, headingChangeRateFrac,
                      headingTolerance);
    ExtSequenceAddTask(sequence, turn);

    ExtSequenceAddTask(sequence, MakeStandStill(2000));
    return static_cast<CTask*>(sequence);
}

} // namespace

CTaskComplexSeekCoverUntilTargetDead::
    CTaskComplexSeekCoverUntilTargetDead(int32 groupId)
    : m_iGroupId(groupId), m_pTargetPed(nullptr),
      m_pCoverPed(nullptr) {}

CTaskComplexSeekCoverUntilTargetDead::
    CTaskComplexSeekCoverUntilTargetDead(CPed* targetPed)
    : m_iGroupId(-1), m_pTargetPed(targetPed),
      m_pCoverPed(nullptr) {
    RegisterRef(&m_pTargetPed);
}

CTaskComplexSeekCoverUntilTargetDead::
    ~CTaskComplexSeekCoverUntilTargetDead() {
    CleanRef(&m_pTargetPed);
    CleanRef(&m_pCoverPed);
}

CTask* CTaskComplexSeekCoverUntilTargetDead::Clone() const {
    void* mem = ExtTaskNew(0x30);
    // Any negative group id clones as ped mode (quirk); the
    // cover ped is never copied.
    if (m_iGroupId < 0)
        return ::new (mem)
            CTaskComplexSeekCoverUntilTargetDead(m_pTargetPed);
    return ::new (mem)
        CTaskComplexSeekCoverUntilTargetDead(m_iGroupId);
}

int32 CTaskComplexSeekCoverUntilTargetDead::GetTaskType() const {
    return 1034;
}

CTask* CTaskComplexSeekCoverUntilTargetDead::CreateNextSubTask(
    CPed* ped) {
    // No null check on m_pSubTask (quirk); 203 = stand still.
    if (m_pSubTask->GetTaskType() == 203)
        return nullptr;
    return CreateFirstSubTask(ped); // virtual, as original
}

CTask* CTaskComplexSeekCoverUntilTargetDead::CreateFirstSubTask(
    CPed* ped) {
    CleanRef(&m_pTargetPed);
    CleanRef(&m_pCoverPed);
    m_pCoverPed = GetCoverPed(ped);
    m_pTargetPed = GetTargetPed();
    if (!m_pTargetPed || !m_pCoverPed)
        return nullptr; // stored unregistered (quirk)
    RegisterRef(&m_pTargetPed);
    RegisterRef(&m_pCoverPed);
    return BuildSequence(m_pCoverPed, m_pTargetPed);
}

CTask* CTaskComplexSeekCoverUntilTargetDead::ControlSubTask(
    CPed* ped) {
    if (!(m_pTargetPed && ExtIsAlive(m_pTargetPed))) {
        CleanRef(&m_pTargetPed);
        m_pTargetPed = GetTargetPed();
        RegisterRef(&m_pTargetPed);
        if (!m_pTargetPed &&
            m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return MakeStandStill(-1);
    }
    if (m_pCoverPed && ExtIsAlive(m_pCoverPed))
        return m_pSubTask;
    CleanRef(&m_pCoverPed);
    // Quirk (TERAMATI): refilled from GetTargetPed(), not
    // GetCoverPed(ped).
    m_pCoverPed = GetTargetPed();
    RegisterRef(&m_pCoverPed);
    const bool coverNull = !m_pCoverPed;
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return m_pSubTask;
    if (coverNull)
        return MakeStandStill(-1);
    return BuildSequence(m_pCoverPed, m_pTargetPed);
}

CPed* CTaskComplexSeekCoverUntilTargetDead::GetTargetPed() const {
    if (m_iGroupId < 0) {
        if (m_pTargetPed && ExtIsAlive(m_pTargetPed))
            return m_pTargetPed;
        return nullptr;
    }
    // No bounds check on m_iGroupId (quirk).
    const void* membership =
        msGroups + static_cast<int64>(m_iGroupId) * 0x4A0 + 0x10;
    CPed* leader = static_cast<CPed*>(ExtGetLeader(membership));
    if (leader && ExtIsAlive(leader))
        return leader;
    for (int32 i = 0; i < 7; ++i) {
        CPed* member =
            static_cast<CPed*>(ExtGetMember(membership, i));
        if (member && ExtIsAlive(member))
            return member;
    }
    return nullptr;
}

CPed* CTaskComplexSeekCoverUntilTargetDead::GetCoverPed(
    CPed* ped) const {
    const void* group = ExtGetPedsGroup(ped);
    if (!group)
        return nullptr;
    const void* membership =
        static_cast<const uint8*>(group) + 0x10;
    CPed* best = nullptr;
    float bestDistSq = FLT_MAX;
    for (int32 i = 0; i < 8; ++i) {
        CPed* member =
            static_cast<CPed*>(ExtGetMember(membership, i));
        if (!member || member == ped)
            continue;
        const int32 slot = At<int8>(member, 0x8DC);
        const void* weapon =
            static_cast<const uint8*>(static_cast<void*>(member)) +
            slot * 32 + 0x730;
        if (ExtIsTypeMelee(weapon))
            continue;
        if (!ExtIsAlive(member))
            continue;
        float pedPos[3], memberPos[3];
        GetPos(ped, pedPos);
        GetPos(member, memberPos);
        const float dx = pedPos[0] - memberPos[0];
        const float dy = pedPos[1] - memberPos[1];
        const float dz = pedPos[2] - memberPos[2];
        const float distSq =
            std::fma(dx, dx, dy * dy) + dz * dz;
        if (distSq < bestDistSq)
            best = member;
        bestDistSq = std::fmin(distSq, bestDistSq);
    }
    return best;
}
