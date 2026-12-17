#include "TaskComplexKillPedOnFootMelee.h"

#include <cmath>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x08 inline position (matrix ptr at +0x18, position at
// matrix+0x30), ped+0x65 byte bit0 on the target (name BELUM
// TERBUKTI; set = target cannot be fought standing, INFERENSI),
// ped+0x538 ped-intelligence ptr (task manager at +0x08 from
// it), ped+0x586 byte bit5 (set = pause instead of seeking,
// name BELUM TERBUKTI), ped+0x6AC health float (INFERENSI),
// ped+0x730 weapon slots (0x20 stride, type int at +0x00),
// ped+0x8DC current weapon slot int8. The secondary task's
// combo-set int8 sits at +0x38 (CTaskSimpleFight::
// m_nComboSet, TaskAttack.h).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int16 ExtSay(void* ped, uint16 id, uint32 a, float volume,
             uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetTaskFighting(const void* intelligence)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* ExtGetTaskSecondary(const void* manager, int32 index)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void ExtInterestingEventsAdd(void* events, int32 type,
                             void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcess(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
bool ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float a,
                       float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntity"
        "ff");
void ExtShakeFistCtor(void* self)
    asm("_ZN20CTaskSimpleShakeFistC1Ev");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern char interestingEvents[] asm("g_InterestingEvents");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtFightingControl[]
    asm("_ZTV26CTaskSimpleFightingControl")
    __attribute__((weak));
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32"
        "CEntitySeekPosCalculatorStandardE")
    __attribute__((weak));
extern char vtSeekCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
    __attribute__((weak));
} // extern "C"

using Self = CTaskComplexKillPedOnFootMelee;

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Position via matrix ptr at +0x18 (matrix+0x30), else the
// inline vector at +0x08 (TERAMATI at every call site).
const float* PosPtr(const void* ped) {
    const void* matrix = At<void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(ped) + 0x08);
    return reinterpret_cast<const float*>(base);
}
// (dx*dx + dy*dy) + dz*dz with fma on the first sum, matching
// the fmadd/fadd order in the binary (TERAMATI).
float DistSqToPed(const Self* self, const CPed* ped) {
    const float* pos = PosPtr(ped);
    const float dx = self->m_vecTargetPos.x - pos[0];
    const float dy = self->m_vecTargetPos.y - pos[1];
    const float dz = self->m_vecTargetPos.z - pos[2];
    return std::fma(dx, dx, dy * dy) + dz * dz;
}
bool TargetFlag65(const Self* self) {
    return At<uint8>(self->m_pTargetPed, 0x65) & 1;
}
bool PedFlag586Bit5(const CPed* ped) {
    return At<uint8>(ped, 0x586) & 0x20;
}

// 202: a stack stand-still is processed first, the pause timer
// is stamped when it was -1, then the pause task with
// duration 100 (TERAMATI). Bytes +0x1A..0x1B of the pause task
// stay allocation garbage (quirk).
CTask* MakePause(Self* self, CPed* ped) {
    alignas(8) char standStill[0x28];
    ExtStandStillCtor(standStill, 0, false, false, 8.0f);
    ExtStandStillProcess(standStill, ped);
    ExtStandStillDtor(standStill);
    if (self->m_pauseTimer == -1)
        self->m_pauseTimer =
            static_cast<int32>(timeInMilliseconds);
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtPause + 0x10;
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) = 100;
    return static_cast<CTask*>(task);
}

// 203: stand still for 2000 ms (TERAMATI).
CTask* MakeStandStill(Self* self) {
    self->m_pauseTimer = -1;
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 2000, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

// 244: sequence of turn-to-face-target and shake fist
// (TERAMATI). AddTask results are discarded.
CTask* MakeSequence(Self* self) {
    self->m_pauseTimer = -1;
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    void* turn = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(turn, self->m_pTargetPed,
                      headingChangeRateFrac, headingTolerance);
    ExtSequenceAddTask(sequence, turn);
    void* shake = ExtTaskNew(0x20);
    ExtShakeFistCtor(shake);
    ExtSequenceAddTask(sequence, shake);
    return static_cast<CTask*>(sequence);
}

// 907: seek entity, built inline (TERAMATI). The high nibble
// of byte +0x5C and bytes +0x4E..0x4F keep whatever the
// allocation contained (quirk).
CTask* MakeSeekEntity(Self* self) {
    self->m_pauseTimer = -1;
    void* task = ExtTaskNew(0x60);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSeekEntity + 0x10;
    At<void*>(task, 0x18) = self->m_pTargetPed;
    At<int32>(task, 0x20) = 50000;
    At<int32>(task, 0x24) = 1000;
    At<float>(task, 0x28) = 1.0f;
    At<float>(task, 0x2C) = 2.0f;
    At<float>(task, 0x30) = 0.0f;
    At<float>(task, 0x34) = 2.0f;
    At<void*>(task, 0x38) = nullptr;
    At<uint16>(task, 0x40) = 0;
    At<uint64>(task, 0x44) = 0;
    At<uint16>(task, 0x4C) = 0;
    At<void*>(task, 0x50) = vtSeekCalculator + 0x10;
    At<int32>(task, 0x58) = 6;
    At<uint8>(task, 0x5C) =
        static_cast<uint8>((At<uint8>(task, 0x5C) & 0xF0) | 3);
    if (self->m_pTargetPed)
        ExtRegisterReference(self->m_pTargetPed,
                             At<void**>(task, 0x18));
    return static_cast<CTask*>(task);
}

// 1019: fighting control, built inline (TERAMATI). Byte +0x11
// and bytes +0x34..0x37 stay allocation garbage (quirk).
CTask* MakeFightingControl(Self* self) {
    self->m_pauseTimer = -1;
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtFightingControl + 0x10;
    At<uint8>(task, 0x10) = 0;
    At<uint16>(task, 0x12) = 0;
    At<void*>(task, 0x18) = self->m_pTargetPed;
    if (self->m_pTargetPed)
        ExtRegisterReference(self->m_pTargetPed,
                             At<void**>(task, 0x18));
    At<float>(task, 0x20) = self->m_fAttackAngle;
    At<float>(task, 0x24) = self->m_fAttackRange;
    At<uint64>(task, 0x28) = 0x3F800000; // 1.0f, then 0
    At<int32>(task, 0x30) = 0;
    return static_cast<CTask*>(task);
}

// Shared tail of the 202 path in CreateNextSubTask once the
// target is out of arrive range and ped flag bit5 is set:
// pause until 3001 ms have elapsed since m_pauseTimer, then
// end the task (TERAMATI; unsigned comparison).
CTask* PauseOrEnd(Self* self, CPed* ped) {
    if (self->m_pauseTimer != -1 &&
        static_cast<uint32>(timeInMilliseconds -
                            static_cast<uint32>(
                                self->m_pauseTimer)) >= 3001) {
        self->m_pauseTimer = -1;
        return nullptr;
    }
    return MakePause(self, ped);
}

} // namespace

Self::CTaskComplexKillPedOnFootMelee(CPed* target)
    : m_pTargetPed(target),
      m_vecTargetPos(0.0f, 0.0f, 0.0f),
      m_fArriveRange(0.0f),
      m_fAttackRange(0.0f),
      m_fAttackAngle(0.0f),
      m_nAttackPointIndex(-1),
      m_nLastAttackTime(0), // r5 Clone A/B: orig starts at 0
      m_bShotFiredByPlayerFlag(false),
      m_bNewTarget(false),
      m_pauseTimer(-1) {
    if (m_pTargetPed)
        ExtRegisterReference(m_pTargetPed,
                             reinterpret_cast<void**>(
                                 &m_pTargetPed));
}

Self::~CTaskComplexKillPedOnFootMelee() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(m_pTargetPed,
                               reinterpret_cast<void**>(
                                   &m_pTargetPed));
}

CTask* Self::Clone() const {
    // Only the target survives the clone (TERAMATI).
    return new Self(m_pTargetPed);
}

int32 Self::GetTaskType() const { return 1001; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // No null check on m_pSubTask (quirk, TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

void Self::CalculateSearchPositionAndRanges(CPed* ped) {
    m_fAttackRange = 8.0f;
    const void* intelligence = At<void*>(ped, 0x538);
    int32 comboIndex = 0;
    if (ExtGetTaskFighting(intelligence)) {
        // Dereferenced without a null check (quirk, TERAMATI).
        const void* secondary = ExtGetTaskSecondary(
            static_cast<const uint8*>(intelligence) + 0x8, 0);
        const int32 combo = At<int8>(secondary, 0x38);
        comboIndex = combo < 4 ? 0 : combo - 4;
    }
    // comboIndex is not clamped above (quirk, TERAMATI).
    m_fArriveRange =
        CTaskSimpleFight::m_aComboData[comboIndex].fGroupRange;
    if (m_pTargetPed) {
        const float* pos = PosPtr(m_pTargetPed);
        m_vecTargetPos.x = pos[0];
        m_vecTargetPos.y = pos[1];
        m_vecTargetPos.z = pos[2];
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 202:
        return MakePause(this, ped);
    case 203:
        return MakeStandStill(this);
    case 244:
        return MakeSequence(this);
    case 907:
        return MakeSeekEntity(this);
    case 1019:
        return MakeFightingControl(this);
    case 1302:
        m_pauseTimer = -1;
        return nullptr;
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    ExtInterestingEventsAdd(interestingEvents, 19, ped);
    m_bNewTarget = false;
    // Weapon info computed (skill hardcoded 1) and discarded
    // (quirk, TERAMATI).
    const int32 slot = At<int8>(ped, 0x8DC);
    ExtGetWeaponInfo(At<int32>(ped, 0x730 + slot * 32), 1);
    if (!m_pTargetPed)
        return nullptr;
    CalculateSearchPositionAndRanges(ped);
    if (DistSqToPed(this, ped) <=
        m_fArriveRange * m_fArriveRange)
        return CreateSubTask(1019, ped);
    return CreateSubTask(PedFlag586Bit5(ped) ? 202 : 907, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetPed)
        return nullptr;
    // No null check on m_pSubTask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 202:
        CalculateSearchPositionAndRanges(ped);
        if (DistSqToPed(this, ped) <=
            m_fArriveRange * m_fArriveRange)
            return MakeFightingControl(this);
        if (!PedFlag586Bit5(ped))
            return MakeSeekEntity(this);
        return PauseOrEnd(this, ped);
    case 203:
    case 244:
        if (TargetFlag65(this))
            return MakeStandStill(this);
        return CreateFirstSubTask(ped);
    case 907:
        return MakeFightingControl(this);
    case 1019:
        if (PedFlag586Bit5(ped))
            return MakePause(this, ped);
        CalculateSearchPositionAndRanges(ped);
        if (DistSqToPed(this, ped) <=
            m_fArriveRange * m_fArriveRange)
            return MakeFightingControl(this);
        if (!PedFlag586Bit5(ped))
            return MakeSeekEntity(this);
        return PauseOrEnd(this, ped);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    // Unconditional, before any check (quirk, TERAMATI).
    ExtSay(ped, 89, 0, 1.0f, 0, 0, 0);
    if (m_bNewTarget)
        return CreateFirstSubTask(ped);
    if (!m_pTargetPed || At<float>(m_pTargetPed, 0x6AC) <= 0.0f)
        return nullptr;
    switch (subTask->GetTaskType()) {
    case 202:
    case 907:
        if (TargetFlag65(this)) {
            if (!subTask->MakeAbortable(ped, 1, nullptr))
                return subTask;
            return MakeSequence(this);
        }
        CalculateSearchPositionAndRanges(ped);
        // >= keeps the subtask here, unlike CreateNext's <=
        // (quirk, TERAMATI).
        if (DistSqToPed(this, ped) >=
            m_fArriveRange * m_fArriveRange)
            return subTask;
        if (!subTask->MakeAbortable(ped, 1, nullptr))
            return subTask;
        return MakeFightingControl(this);
    case 203:
    case 244:
        if (TargetFlag65(this))
            return subTask;
        if (!subTask->MakeAbortable(ped, 1, nullptr))
            return subTask;
        return MakeFightingControl(this);
    case 1019:
        if (TargetFlag65(this)) {
            if (!subTask->MakeAbortable(ped, 1, nullptr))
                return subTask;
            return MakeSequence(this);
        }
        CalculateSearchPositionAndRanges(ped);
        if (DistSqToPed(this, ped) <=
            m_fAttackRange * m_fAttackRange)
            return subTask;
        if (!subTask->MakeAbortable(ped, 1, nullptr))
            return subTask;
        if (PedFlag586Bit5(ped))
            return MakePause(this, ped);
        return MakeSeekEntity(this);
    default:
        return subTask;
    }
}
