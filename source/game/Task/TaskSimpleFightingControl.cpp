// CTaskSimpleFightingControl — see
// TaskSimpleFightingControl.h. Bodies reimplemented from the
// arm64 disassembly at 0x5DCED0..0x5DD83C (ctor/dtor/
// MakeAbortable/ProcessPed/CalcMoveCommand) and
// 0x5EDDE0..0x5EDE64 (Clone/GetTaskType) of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position, +0x18
//     matrix* (pos at matrix+0x30), +0x5A type byte (& 7;
//     2 vehicle, 3 ped), +0x538 ped intelligence*, +0x548
//     CharCreatedBy byte (== 2 gate), +0x6C4 heading
//     (float), +0x720 ped type (int32; == 6 gate), +0x728
//     ped stats* (uint16 at stats+0x30), weapon slots at
//     +0x730 + slot*0x20 (int32 at slot base; slot int8 at
//     +0x8DC), +0x8DD accuracy byte (INFERENSI name; the
//     fight-skill scale), +0x8FD extra melee combo byte.
//   CPedIntelligence: task manager at +0x8.
//   CEvent: vtable slot 2 GetEventType, slot 3
//     GetEventPriority (Event.h); direction CVector at
//     +0x20 (INFERENSI, subclass field).

#include "TaskSimpleFightingControl.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

uint32 CTaskSimpleFightingControl::DEFAULT_FIGHT_ATTACK_PERIOD =
    2000;

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(p) +
                                 offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

int32 EventVirtual(const CEvent* event, int32 slotOffset) {
    using Fn = int32 (*)(const void*);
    auto fn = reinterpret_cast<Fn>(
        At<void* const>(At<void* const>(event, 0), slotOffset));
    return fn(event);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGiveWeaponAtStartOfFight(void* ped)
    asm("_ZN4CPed24GiveWeaponAtStartOfFightEv");
void* ExtGetTaskFighting(const void* intelligence)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtComputeEntityBoundingBoxPlanes(float z, void* entity,
                                       CVector* dirs,
                                       float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBox"
        "PlanesEfR7CEntityP7CVectorPf");
int32 ExtComputeEntityHitSide(const CVector& vec, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7"
        "CVectorR7CEntity");

extern uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
// File-scope data of the original TaskAttack.cpp (values
// TERAMATI in .data of the locked build); no reversed TU
// defines them yet.
extern float fightControlTimeToIdle
    asm("FIGHT_CONTROL_TIME_TO_IDLE"); // 60000.0f
extern float fightControlBlockChance
    asm("FIGHT_CONTROL_BLOCK_CHANCE"); // 2.0f
extern int32 fightControlBlockMinTime
    asm("FIGHT_CONTROL_BLOCK_MINTIME"); // 500
extern int32 fightControlBlockMaxTime
    asm("FIGHT_CONTROL_BLOCK_MAXTIME"); // 2000
extern float fightingMaxHeadingDiff
    asm("FIGHTING_MAX_HEADING_DIFF"); // 0.2617994f
} // extern "C"

// One frame of block-counter decay / next-attack push-out:
// (uint32)(ms_fTimeStep / 50.0f * 1000.0f) (TERAMATI).
uint32 TimeStepMs() {
    return static_cast<uint32>(timerTimeStep / 50.0f * 1000.0f);
}

} // namespace

// 0x5DCED0. Byte +0x11 and bytes +0x34..0x37 stay allocation
// garbage (quirk, TERAMATI).
CTaskSimpleFightingControl::CTaskSimpleFightingControl(
    CEntity* target, float angle, float range)
    : m_bIsFinished(false),
      m_nComboSet(0),
      m_pTargetEntity(target),
      m_fAttackAngle(angle),
      m_fAttackRange(range),
      m_fAttackFreq(1.0f),
      m_nNextAttackTime(0),
      m_nBlockCounter(0) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

// 0x5DCF40 (D0 0x5DCF80 adds CTask::operator delete).
CTaskSimpleFightingControl::~CTaskSimpleFightingControl() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

// 0x5EDDE0. Only target/angle/range carry over; the rest
// resets through the ctor (quirk, TERAMATI).
CTask* CTaskSimpleFightingControl::Clone() const {
    return new CTaskSimpleFightingControl(
        m_pTargetEntity, m_fAttackAngle, m_fAttackRange);
}

int32 CTaskSimpleFightingControl::GetTaskType() const {
    return 1019;
}

// 0x5DCFC8. Priority 0 never aborts, 2 always does. At
// priority 1 an event with priority >= 22 and type 2/3/4
// refuses, type 1/5/6 refuses when the target is roughly
// in front of the event direction (dot > -0.707f; a null
// target accepts), and everything else delegates to the
// secondary task's MakeAbortable — fetched unchecked, and
// only when a fight task exists (else accept). The event
// type is re-read for every comparison (quirk, TERAMATI).
bool CTaskSimpleFightingControl::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (priority == 0)
        return false;
    if (priority == 2)
        return true;
    if (priority == 1 && event) {
        if (EventVirtual(event, 0x18) < 22)
            return false;
        if (EventVirtual(event, 0x10) == 2)
            return false;
        if (EventVirtual(event, 0x10) == 3)
            return false;
        if (EventVirtual(event, 0x10) == 4)
            return false;
        if (EventVirtual(event, 0x10) == 1 ||
            EventVirtual(event, 0x10) == 5 ||
            EventVirtual(event, 0x10) == 6) {
            if (!m_pTargetEntity)
                return true;
            const CVector& targetPos = EntityPos(m_pTargetEntity);
            const CVector& pedPos = EntityPos(ped);
            CVector diff(targetPos.x - pedPos.x,
                         targetPos.y - pedPos.y,
                         targetPos.z - pedPos.z);
            diff.Normalise();
            const CVector& dir = At<CVector>(event, 0x20);
            const float dot =
                std::fma(dir.x, diff.x, dir.y * diff.y) +
                dir.z * diff.z;
            if (dot > -0.707f)
                return false;
        }
    }
    void* intelligence = At<void*>(ped, 0x538);
    if (!ExtGetTaskFighting(intelligence))
        return true;
    void* secondary = ExtGetTaskSecondary(
        static_cast<char*>(intelligence) + 8, 0);
    using Fn = bool (*)(void*, void*, int32, const void*);
    auto makeAbortable = reinterpret_cast<Fn>(
        At<void* const>(At<void* const>(secondary, 0), 0x38));
    return makeAbortable(secondary, ped, priority, event);
}

// 0x5DD1A0. See the header for the command selection. The
// fight-skill scale is the accuracy byte, replaced by the
// ped-stats uint16 only when CharCreatedBy != 2, accuracy
// == 40 and ped type != 6 (TERAMATI; names INFERENSI).
bool CTaskSimpleFightingControl::ProcessPed(CPed* ped) {
    if (!m_pTargetEntity || m_bIsFinished)
        return true;

    float skill = static_cast<float>(At<uint8>(ped, 0x8DD));
    if (At<uint8>(ped, 0x548) != 2 &&
        At<uint8>(ped, 0x8DD) == 40 &&
        At<int32>(ped, 0x720) != 6) {
        void* stats = At<void*>(ped, 0x728);
        skill = static_cast<float>(At<uint16>(stats, 0x30));
    }

    ExtGiveWeaponAtStartOfFight(ped);
    void* intelligence = At<void*>(ped, 0x538);
    void* taskManager = static_cast<char*>(intelligence) + 8;

    int32 command;
    if (!ExtGetTaskSecondary(taskManager, 0)) {
        auto* fight = new CTaskSimpleFight(
            m_pTargetEntity, 0,
            static_cast<uint32>(fightControlTimeToIdle));
        ExtSetTaskSecondary(taskManager, fight, 0);
        m_nNextAttackTime = 0;
        command = 0;
    } else {
        void* secondary = ExtGetTaskSecondary(taskManager, 0);
        using Fn = int32 (*)(const void*);
        auto getTaskType = reinterpret_cast<Fn>(
            At<void* const>(At<void* const>(secondary, 0), 0x28));
        if (getTaskType(secondary) != 1016) {
            void* other = ExtGetTaskSecondary(taskManager, 0);
            using AbortFn = bool (*)(void*, void*, int32,
                                     const void*);
            auto makeAbortable = reinterpret_cast<AbortFn>(
                At<void* const>(At<void* const>(other, 0), 0x38));
            makeAbortable(other, ped, 1, nullptr);
            return false;
        }
        if (m_nNextAttackTime <= timerMs) {
            m_nNextAttackTime = 0;
            command = 11;
            if (At<uint8>(ped, 0x8FD) != 4) {
                const int32 slot = At<int8>(ped, 0x8DC);
                const int32 weaponWord = At<int32>(
                    ped, 0x730 + slot * 0x20);
                if (weaponWord == 0)
                    command = 12;
            }
        } else if ((At<uint8>(m_pTargetEntity, 0x5A) & 7) ==
                       3 &&
                   m_nBlockCounter == 0) {
            const float roll = std::fma(
                static_cast<float>(std::rand()) *
                    4.6566129e-10f, // 2^-31
                100.0f, 0.0f);
            if (roll < skill * fightControlBlockChance / 40.0f) {
                const float frac =
                    static_cast<float>(std::rand() & 0xFFFF) *
                    1.5258789e-05f; // 1/65536
                m_nBlockCounter = static_cast<uint32>(
                    fightControlBlockMinTime +
                    static_cast<int32>(
                        frac *
                        static_cast<float>(
                            fightControlBlockMaxTime -
                            fightControlBlockMinTime)));
                command = 2;
            } else {
                command = 0;
            }
        } else if (m_nBlockCounter == 0) {
            command = 0;
        } else {
            const uint32 decay = TimeStepMs();
            m_nBlockCounter = m_nBlockCounter > decay
                                  ? m_nBlockCounter - decay
                                  : 0;
            command = 2;
        }
    }

    // Tail: the secondary task is re-fetched and its combo
    // byte read before any null check (quirk, TERAMATI).
    auto* fight = static_cast<CTaskSimpleFight*>(
        ExtGetTaskSecondary(taskManager, 0));
    const int32 combo = fight->m_nComboSet;
    const int32 comboIndex = combo < 4 ? 0 : combo - 4;
    m_fAttackRange =
        CTaskSimpleFight::m_aComboData[comboIndex].fGroupRange;

    if (m_nNextAttackTime == 0) {
        const float roll = std::fma(
            static_cast<float>(std::rand()), 4.6566129e-10f,
            0.25f);
        const float divisor =
            std::fma(skill * m_fAttackFreq / 40.0f, 0.7f, 0.3f);
        m_nNextAttackTime =
            timerMs +
            static_cast<uint32>(
                roll / divisor *
                static_cast<float>(DEFAULT_FIGHT_ATTACK_PERIOD));
    }
    if (!fight)
        return false;

    if (fight->m_nComboSet <= 1) {
        const int16 move = CalcMoveCommand(ped);
        if (move >= 0)
            command = move;
    }
    // CTaskSimpleFight::ControlFight inlined (TERAMATI).
    fight->m_bIsInControl = true;
    if (fight->m_pTargetEntity != m_pTargetEntity) {
        if (fight->m_pTargetEntity)
            ExtCleanUpOldReference(
                fight->m_pTargetEntity,
                reinterpret_cast<void**>(
                    &fight->m_pTargetEntity));
        fight->m_pTargetEntity = m_pTargetEntity;
        if (fight->m_pTargetEntity)
            ExtRegisterReference(
                fight->m_pTargetEntity,
                reinterpret_cast<void**>(
                    &fight->m_pTargetEntity));
    }
    if (fight->m_nNextCommand < static_cast<int8>(command))
        fight->m_nNextCommand = static_cast<int8>(command);
    return false;
}

// 0x5DD5B4. Heading first: error beyond the global gate
// returns 0 and delays the next attack. Vehicles use the
// bounding-box plane on the ped's side (dot + plane > 0.7
// moves forward, command 3). Peds compare distance against
// m_fAttackRange with a +-0.1 dead band (random 7 inside
// it, 9 when closer than 0.8, random 8/10 beyond), other
// entities a plain +0.3 margin (TERAMATI).
int16 CTaskSimpleFightingControl::CalcMoveCommand(CPed* ped) {
    if (!m_pTargetEntity)
        return -1;
    const CVector& targetPos = EntityPos(m_pTargetEntity);
    const CVector& pedPos = EntityPos(ped);
    const float dx = targetPos.x - pedPos.x;
    const float dy = targetPos.y - pedPos.y;

    float diffAngle = std::atan2(-dx, dy) - At<float>(ped, 0x6C4);
    if (diffAngle > 3.1415927f)
        diffAngle += -6.2831855f;
    else if (diffAngle < -3.1415927f)
        diffAngle += 6.2831855f;
    if (std::fabs(diffAngle) > fightingMaxHeadingDiff) {
        m_nNextAttackTime += TimeStepMs();
        return 0;
    }

    const int32 targetType =
        At<uint8>(m_pTargetEntity, 0x5A) & 7;
    if (targetType == 2) {
        CVector dirs[4];
        float planes[4];
        ExtComputeEntityBoundingBoxPlanes(
            targetPos.z, m_pTargetEntity, dirs, planes);
        const int32 side =
            ExtComputeEntityHitSide(pedPos, m_pTargetEntity);
        const CVector& dir = dirs[side];
        const float dot =
            std::fma(pedPos.x, dir.x, pedPos.y * dir.y) +
            pedPos.z * dir.z + planes[side];
        return dot > 0.7f ? 3 : -1;
    }

    const float dz = targetPos.z - pedPos.z;
    const float dist = std::sqrt(
        std::fma(dz, dz, std::fma(dx, dx, dy * dy)));
    if (targetType != 3)
        return dist - m_fAttackRange > 0.3f ? 3 : -1;

    const int32 roll = std::rand();
    const float margin = dist - m_fAttackRange;
    if (margin > 0.1f)
        return 3;
    if (margin > -0.1f)
        return (roll & 0xF) == 0 ? 7 : -1;
    if (dist < 0.8f)
        return (roll & 0xF) == 0 ? 9 : -1;
    if ((std::rand() & 0x3F) == 0)
        return 8;
    if ((std::rand() & 0x3F) == 0)
        return 10;
    return -1;
}
