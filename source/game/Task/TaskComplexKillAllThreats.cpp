#include "TaskComplexKillAllThreats.h"

#include "TaskComplexKillPedOnFoot.h" // subtask layout (size 0x50)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offset:
// ped+0x538 holder whose +0x228 is passed as the CEntity**
// acquaintance array to FindClosestAcquaintance (holder/array
// names BELUM TERBUKTI).

namespace {

extern "C" {
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtFindClosestAcquaintance(void* scanner, void* ped,
                                int32 acquaintanceType,
                                void** entities, int32 maxEntities,
                                void** outPed, int32* outIndex)
    asm("_ZN23CPedAcquaintanceScanner23FindClosestAcquaintance"
        "ER4CPediPP7CEntityiRPS0_Ri");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable, so
// the inline subtask's vtable pointer reads as 0x10 there
// (or the weak definition in tests/collision_stubs.cpp).
extern char vtKillPedOnFoot[]
    asm("_ZTV25CTaskComplexKillPedOnFoot")
    __attribute__((weak));
} // extern "C"

template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// CPedAcquaintanceScanner (DWARF PedIntelligence.h:571, size
// 0x10): m_timer at 0x00, then the three activation bools. The
// original constructs it inline on the stack as (true, false,
// false) with a zeroed timer (TERAMATI field writes; ctor arg
// order INFERENSI from the bool order).
struct AcquaintanceScanner {
    CTaskTimer m_timer;              // 0x00
    bool m_bActivatedEverywhere;     // 0x0C
    bool m_bActivatedInVehicle;      // 0x0D
    bool m_bActivatedDuringScriptCommands; // 0x0E
    uint8 m_pad0F;                   // 0x0F
};
VALIDATE_SIZE(AcquaintanceScanner, 0x10);
VALIDATE_OFFSET(AcquaintanceScanner, m_timer, 0x0);
VALIDATE_OFFSET(AcquaintanceScanner, m_bActivatedEverywhere, 0xC);
VALIDATE_OFFSET(AcquaintanceScanner, m_bActivatedInVehicle, 0xD);
VALIDATE_OFFSET(AcquaintanceScanner,
                m_bActivatedDuringScriptCommands, 0xE);

// The scan shared by GetNextThreatPed/CreateFirstSubTask/
// CreateNextSubTask (inlined at all three sites, TERAMATI):
// acquaintance type 4, at most 16 entities; the result index
// is written by the callee and discarded.
CPed* FindThreatPed(CPed* ped) {
    AcquaintanceScanner scanner;
    scanner.m_timer.m_iStartTime = 0;
    scanner.m_timer.m_iDuration = 0;
    scanner.m_timer.m_bIsActive = 0;
    scanner.m_timer.m_bIsStopped = 0;
    scanner.m_bActivatedEverywhere = true;
    scanner.m_bActivatedInVehicle = false;
    scanner.m_bActivatedDuringScriptCommands = false;

    void* holder = At<void*>(ped, 0x538);
    void** entities = reinterpret_cast<void**>(
        static_cast<uint8*>(holder) + 0x228);
    CPed* threat = nullptr;
    int32 index;
    ExtFindClosestAcquaintance(&scanner, ped, 4, entities, 16,
                               reinterpret_cast<void**>(&threat),
                               &index);
    return threat;
}

// CTaskComplexKillPedOnFoot(target, -1, duckingConditions,
// timeToDuck, percentageDuckChance, COMPETENCE_AVERAGE=1),
// constructed field by field exactly as the original inlined
// that ctor (TERAMATI): flag bits 0/1/7 keep the allocation
// contents, bit2 is set, bits 3/4/5/6 are cleared (bit3 only
// after RegisterReference), the room timer is zeroed and the
// start time is the current game time.
CTask* MakeKillTask(CPed* target, uint32 duckingConditions,
                    uint32 timeToDuck,
                    uint32 percentageDuckChance) {
    void* mem = CTask::operator new(
        sizeof(CTaskComplexKillPedOnFoot));
    ExtTaskComplexCtor(mem);
    auto* task =
        static_cast<CTaskComplexKillPedOnFoot*>(mem);
    *reinterpret_cast<void**>(task) = vtKillPedOnFoot + 0x10;
    uint8& flags = *reinterpret_cast<uint8*>(
        static_cast<uint8*>(mem) + 0x18);
    flags = static_cast<uint8>((flags & 0x8B) | 0x04);
    task->m_pTargetPed = target;
    task->m_nDuckingConditions = duckingConditions;
    task->m_nTimeToDuck = timeToDuck;
    task->m_nPercentageDuckChance = percentageDuckChance;
    task->m_nCompetence = 1;
    task->m_nDuration = -1;
    task->m_RoomToLeaveCarTimer.m_iStartTime = 0;
    task->m_RoomToLeaveCarTimer.m_iDuration = 0;
    task->m_RoomToLeaveCarTimer.m_bIsActive = 0;
    task->m_RoomToLeaveCarTimer.m_bIsStopped = 0;
    ExtRegisterReference(
        target, reinterpret_cast<void**>(&task->m_pTargetPed));
    flags = static_cast<uint8>(flags & 0xF7);
    task->m_nStartTime = timeInMilliseconds;
    return task;
}

} // namespace

CTaskComplexKillAllThreats::CTaskComplexKillAllThreats(
    uint32 duckingConditions, uint32 timeToDuck,
    uint32 percentageDuckChance)
    : m_nDuckingConditions(duckingConditions),
      m_nTimeToDuck(timeToDuck),
      m_nPercentageDuckChance(percentageDuckChance) {}

CTaskComplexKillAllThreats::~CTaskComplexKillAllThreats() =
    default;

CTask* CTaskComplexKillAllThreats::Clone() const {
    return new CTaskComplexKillAllThreats(
        m_nDuckingConditions, m_nTimeToDuck,
        m_nPercentageDuckChance);
}

int32 CTaskComplexKillAllThreats::GetTaskType() const {
    return 1014;
}

CPed* CTaskComplexKillAllThreats::GetNextThreatPed(
    CPed& ped) const {
    return FindThreatPed(&ped);
}

CTask* CTaskComplexKillAllThreats::CreateFirstSubTask(CPed* ped) {
    CPed* threat = FindThreatPed(ped);
    if (!threat) {
        // CTaskSimpleStandStill(0, false, false, 8.0f), built
        // through its external ctor on a CTask allocation
        // (size 0x28, TERAMATI).
        void* mem = CTask::operator new(0x28);
        ExtStandStillCtor(mem, 0, false, false, 8.0f);
        return static_cast<CTask*>(mem);
    }
    return MakeKillTask(threat, m_nDuckingConditions,
                        m_nTimeToDuck, m_nPercentageDuckChance);
}

CTask* CTaskComplexKillAllThreats::CreateNextSubTask(CPed* ped) {
    // No null check on m_pSubTask (quirk, TERAMATI): only a
    // finished KillPedOnFoot (type 1000) subtask chains to the
    // next threat; anything else ends the task.
    if (m_pSubTask->GetTaskType() != 1000)
        return nullptr;
    CPed* threat = FindThreatPed(ped);
    if (!threat)
        return nullptr;
    return MakeKillTask(threat, m_nDuckingConditions,
                        m_nTimeToDuck, m_nPercentageDuckChance);
}

CTask* CTaskComplexKillAllThreats::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}
