#include "TaskComplexKillPedOnFootArmed.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x08 inline position (matrix ptr at +0x18, position at
// matrix+0x30; matrix columns at +0x00/+0x10), ped+0x4B byte
// (name BELUM TERBUKTI), ped+0x65 byte bit0 on the target
// (name BELUM TERBUKTI), ped+0x68 velocity vector (INFERENSI),
// ped+0x538 ped-intelligence ptr (task manager at +0x08 from
// it), ped+0x548 byte (2 = special, name BELUM TERBUKTI),
// ped+0x584 flags qword (bits 21/22, byte +0x02 bits 5/6,
// byte +0x03 bit0; names BELUM TERBUKTI), ped+0x585 byte bit0
// (in car, INFERENSI), ped+0x587 byte bits 0/2, ped+0x6AC
// health float (INFERENSI), ped+0x708 vehicle ptr (flags
// qword at vehicle+0x28, bit0 toggled around the LOS test),
// ped+0x720 ped type int (6 = cop, INFERENSI), ped+0x730
// weapon slots (0x20 stride, type int at +0x00), ped+0x8DC
// current weapon slot int8, ped+0x8E0 entity ptr (leader's
// target, INFERENSI), ped+0x968 cover point ptr (byte +0x01
// cover type). Weapon-info struct: float range at +0x04,
// byte +0x19 bit0 (throwable, INFERENSI). Event: vtable slot
// 2 returns the type, entity ptr at +0x18. Wanted struct:
// byte +0x18 (wanted level, INFERENSI). g_LoadMonitor int at
// +0x14 (name BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
int16 ExtSay(void* ped, uint16 id, uint32 a, float volume,
             uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
int32 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
void ExtReleaseCoverPoint(void* ped)
    asm("_ZN4CPed17ReleaseCoverPointEv");
void* ExtFindAndReserveCoverPoint(void* ped, float* pos,
                                  bool flag)
    asm("_ZN6CCover23FindAndReserveCoverPointEP4CPedR7CVectorb");
bool ExtFindCoordinatesCoverPoint(void* cover, void* ped,
                                  float* targetPos, float* out)
    asm("_ZN6CCover25FindCoordinatesCoverPointEP11CCoverPoint"
        "P4CPedR7CVectorS5_");
bool ExtDoesCoverPointStillProvideCover(void* cover, float x,
                                        float y, float z)
    asm("_ZN6CCover31DoesCoverPointStillProvideCover"
        "EP11CCoverPoint7CVector");
bool ExtLineOfSightClear(const float* a, const float* b,
                         bool c, bool d, bool e, bool f, bool g,
                         bool h, bool i)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void ExtSetTaskDuckSecondary(void* intelligence, uint16 time)
    asm("_ZN16CPedIntelligence20SetTaskDuckSecondaryEt");
void ExtClearTaskDuckSecondary(void* intelligence)
    asm("_ZN16CPedIntelligence22ClearTaskDuckSecondaryEv");
void* ExtGetTaskDuck(const void* intelligence, bool secondary)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* ExtGetTaskUseGun(const void* intelligence)
    asm("_ZNK16CPedIntelligence12GetTaskUseGunEv");
void* ExtGetTaskSecondary(const void* manager, int32 index)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const float* pos, float radius, bool a,
                      bool b)
    asm("_ZN21CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void ExtGoToPointAndStandStillCtor(void* self, int32 moveState,
                                   const float* pos,
                                   float radius, float slowDown,
                                   bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcess(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtDuckCtor(void* self, uint8 type, uint16 time,
                 int16 count)
    asm("_ZN15CTaskSimpleDuckC1Ehts");
bool ExtControlDuckMove(void* self, float x, float y)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
void ExtSetDuckTimer(void* self, uint16 time)
    asm("_ZN15CTaskSimpleDuck12SetDuckTimerEt");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtFindPlayerWanted(int32 index)
    asm("_Z16FindPlayerWantedi");
void ExtGetTransformedBonePosition(void* ped, float* out,
                                   uint32 bone, bool flag)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
void ExtNormalise(float* vec) asm("_ZN7CVector9NormaliseEv");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern int32 currArea asm("_ZN5CGame8currAreaE");
extern uint8 loadMonitor[] asm("g_LoadMonitor");
extern int32 standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
extern float goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE");
extern float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtGunControl[] asm("_ZTV21CTaskSimpleGunControl")
    __attribute__((weak));
extern char vtThrowControl[]
    asm("_ZTV23CTaskSimpleThrowControl")
    __attribute__((weak));
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32"
        "CEntitySeekPosCalculatorStandardE")
    __attribute__((weak));
extern char vtSeekCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
    __attribute__((weak));
} // extern "C"

using Self = CTaskComplexKillPedOnFootArmed;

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
void GetPos(const void* ped, float out[3]) {
    const float* pos = PosPtr(ped);
    out[0] = pos[0];
    out[1] = pos[1];
    out[2] = pos[2];
}
float DistSq(const float a[3], const float b[3]) {
    const float dx = a[0] - b[0];
    const float dy = a[1] - b[1];
    const float dz = a[2] - b[2];
    return std::fma(dz, dz, std::fma(dx, dx, dy * dy));
}
float Dist(const float a[3], const float b[3]) {
    return std::sqrt(DistSq(a, b));
}

void* WeaponInfo(CPed* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    const int32 type = At<int32>(ped, 0x730 + slot * 32);
    return ExtGetWeaponInfo(
        type, static_cast<int8>(ExtGetWeaponSkill(ped)));
}
float WeaponRange(const void* info) {
    return At<float>(info, 0x04);
}
bool WeaponInfoFlag19(const void* info) {
    return At<uint8>(info, 0x19) & 1;
}
bool CurrentWeaponIsMelee(const void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return ExtIsTypeMelee(static_cast<const uint8*>(ped) +
                          slot * 32 + 0x730);
}
void* Intelligence(CPed* ped) { return At<void*>(ped, 0x538); }

// (rand() & 0xFFFF) * 2^-16 * scale, truncated (constants
// 0x71354C and the scale, TERAMATI).
int32 RandScaled(float scale) {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * scale);
}

// 202: a stack stand-still is processed first, then the pause
// task with duration 100 (TERAMATI).
CTask* MakePause(CPed* ped) {
    alignas(8) char standStill[0x28];
    ExtStandStillCtor(standStill, 0, false, false, 8.0f);
    ExtStandStillProcess(standStill, ped);
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtPause + 0x10;
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) = 100;
    ExtStandStillDtor(standStill);
    return static_cast<CTask*>(task);
}

// Inline seek-entity subtask (901/907, field by field,
// TERAMATI). The +0x5C byte keeps its allocation high nibble
// (quirk); when zeroThird is false the +0x30 float is left as
// allocation garbage (quirk, the computed-radius variant).
CTask* MakeSeekEntity(CPed* target, float radius,
                      bool zeroThird) {
    void* task = ExtTaskNew(0x60);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSeekEntity + 0x10;
    At<void*>(task, 0x18) = target;
    At<int32>(task, 0x20) = 50000;
    At<int32>(task, 0x24) = 1000;
    At<float>(task, 0x28) = radius;
    At<float>(task, 0x2C) = 2.0f;
    if (zeroThird)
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
    if (target)
        ExtRegisterReference(
            target, reinterpret_cast<void**>(
                        static_cast<uint8*>(task) + 0x18));
    return static_cast<CTask*>(task);
}

// Inline gun-control subtask (1020, field by field, TERAMATI).
// Consumes and clears m_bAimImmediate.
CTask* MakeGunControl(Self* self, uint8 mode) {
    void* task = ExtTaskNew(0x50);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtGunControl + 0x10;
    At<uint8>(task, 0x10) = 0;
    At<void*>(task, 0x18) = self->m_pTargetPed;
    At<uint64>(task, 0x20) = 0;
    At<uint64>(task, 0x28) = 0;
    At<uint64>(task, 0x30) = 0;
    if (self->m_pTargetPed)
        ExtRegisterReference(
            self->m_pTargetPed,
            reinterpret_cast<void**>(
                static_cast<uint8*>(task) + 0x18));
    At<int32>(task, 0x38) = -1;
    At<uint16>(task, 0x3C) = 5;
    At<uint8>(task, 0x3E) = mode;
    At<float>(task, 0x40) = 1.0f;
    At<float>(task, 0x44) = 0.0f;
    At<uint16>(task, 0x48) = 1;
    At<uint8>(task, 0x4A) = self->m_bAimImmediate ? 1 : 0;
    self->m_bAimImmediate = 0;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexKillPedOnFootArmed(CPed* target,
                                     uint32 duckingConditions,
                                     uint32 timeToDuck,
                                     uint32 percentageDuckChance,
                                     int32 competence)
    : m_pTargetPed(target),
      m_nShootTimer(0),
      m_nLastAttackTime(0),
      m_nTimeOfLastRoll(0),
      m_nDuckingConditions(duckingConditions),
      m_nTimeToDuck(timeToDuck),
      m_nPercentageDuckChance(percentageDuckChance),
      m_nDuckTimer(0),
      m_nStrafeTimer(0),
      m_nCompetence(static_cast<int8>(competence)),
      m_StrafeDirection(0),
      m_bStrafeBack(false),
      m_bShotFiredByPlayerFlag(false),
      m_bNewTarget(false),
      m_bAimImmediate(0),
      m_vecLosBlockedOurPos{0.0f, 0.0f, -9999.0f},
      m_vecLosBlockedTargetPos{0.0f, 0.0f, -9999.0f},
      m_nLosBlockedTime(0),
      m_nLosClearTime(0),
      m_iNeedToMoveInCloserTime(0) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskComplexKillPedOnFootArmed() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    auto* task = new Self(m_pTargetPed, m_nDuckingConditions,
                          m_nTimeToDuck,
                          m_nPercentageDuckChance, m_nCompetence);
    // Only the aim flag survives the clone (TERAMATI).
    task->m_bAimImmediate = m_bAimImmediate;
    return task;
}

int32 Self::GetTaskType() const { return 1002; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 1 && event) {
        // Event vtable slot 2 = GetEventType (INFERENSI);
        // type 31 from the target cannot abort (TERAMATI).
        using GetType = int32 (*)(const void*);
        const auto getType = reinterpret_cast<GetType>(
            At<void*>(At<void*>(event, 0), 0x10));
        if (getType(event) == 31 &&
            At<void*>(event, 0x18) == m_pTargetPed)
            return false;
    }
    // Only priorities 1 and 2 delegate (unsigned check,
    // TERAMATI); no null check on the subtask.
    if (static_cast<uint32>(priority - 1) <= 1)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_bNewTarget = false;
    void* info = WeaponInfo(ped);
    if (!m_pTargetPed)
        return nullptr;
    float pedPos[3], targetPos[3];
    GetPos(m_pTargetPed, targetPos);
    GetPos(ped, pedPos);
    const float distSq = DistSq(targetPos, pedPos);
    const bool targetMelee = CurrentWeaponIsMelee(m_pTargetPed);
    // Cover attempt: competent, coin flip, ped flag byte clear,
    // and the target far away or melee-armed (TERAMATI).
    if (!(At<uint8>(ped, 0x586) & 0x20) && (std::rand() & 1) &&
        m_nCompetence >= 1) {
        const float dist = std::sqrt(distSq);
        if (dist > 30.0f || !(targetMelee || dist <= 6.0f)) {
            ExtReleaseCoverPoint(ped);
            void* cover = ExtFindAndReserveCoverPoint(
                ped, targetPos, false);
            At<void*>(ped, 0x968) = cover;
            if (cover) {
                float coverPos[3];
                const bool found = ExtFindCoordinatesCoverPoint(
                    cover, ped, targetPos, coverPos);
                coverPos[2] += 1.0f;
                if (found &&
                    ExtLineOfSightClear(coverPos, pedPos, true,
                                        true, false, false,
                                        false, false, false)) {
                    ExtSetTaskDuckSecondary(Intelligence(ped),
                                            6000);
                    void* task = ExtTaskNew(0x38);
                    ExtGoToPointCtor(task, 6, coverPos, 0.5f,
                                     true, false);
                    if (task)
                        return static_cast<CTask*>(task);
                } else {
                    ExtReleaseCoverPoint(ped);
                }
            }
        }
    }
    const float range = WeaponRange(info);
    int32 type;
    if (distSq <= range * (range * 0.25f) &&
        LineOfSightClearForAttack(ped)) {
        type = 1020;
    } else if ((At<uint8>(ped, 0x586) & 0x60) == 0) {
        type = 907;
    } else if (LineOfSightClearForAttack(ped) ||
               WeaponInfoFlag19(info)) {
        type = 202;
    } else {
        type = 1020;
    }
    return CreateSubTask(type, ped);
}

bool Self::LineOfSightClearForAttack(CPed* ped) {
    // Computed and discarded (quirk, TERAMATI).
    (void)WeaponInfo(ped);
    uint32 interval;
    float radiusSq;
    const bool special =
        At<uint8>(ped, 0x4B) != 0 ||
        (m_pTargetPed && ExtIsPlayer(m_pTargetPed) &&
         (currArea != 0 || At<uint8>(ped, 0x548) == 2));
    if (special) {
        radiusSq = At<int32>(loadMonitor, 0x14) < 2 ? 4.0f
                                                     : 9.0f;
        interval = 5000;
    } else {
        radiusSq = 9.0f;
        interval = 10000;
    }
    const uint32 now = timeInMilliseconds;
    if (now - m_nLosClearTime < interval)
        return true;
    if (now - m_nLosBlockedTime <= interval) {
        float pos[3];
        if (m_pTargetPed) {
            GetPos(m_pTargetPed, pos);
            const float blocked[3] = {m_vecLosBlockedTargetPos.x,
                                      m_vecLosBlockedTargetPos.y,
                                      m_vecLosBlockedTargetPos.z};
            if (DistSq(pos, blocked) > radiusSq)
                goto recompute;
        }
        GetPos(ped, pos);
        const float blocked[3] = {m_vecLosBlockedOurPos.x,
                                  m_vecLosBlockedOurPos.y,
                                  m_vecLosBlockedOurPos.z};
        if (DistSq(pos, blocked) <= radiusSq)
            return false;
    }
recompute:
    float pedBone[3] = {0.1f, 0.0f, 0.0f};
    if (At<uint8>(ped, 0x587) & 0x04) {
        GetPos(ped, pedBone);
        pedBone[2] += 0.25f;
    } else {
        ExtGetTransformedBonePosition(ped, pedBone, 5, false);
    }
    float targetBone[3] = {0.1f, 0.0f, 0.0f};
    // No null check on the target (quirk, TERAMATI).
    ExtGetTransformedBonePosition(m_pTargetPed, targetBone, 5,
                                  false);
    void* vehicle = nullptr;
    uint64 vehicleBit = 0;
    if (m_pTargetPed && (At<uint8>(m_pTargetPed, 0x585) & 1)) {
        vehicle = At<void*>(m_pTargetPed, 0x708);
        if (vehicle) {
            vehicleBit = At<uint64>(vehicle, 0x28) & 1;
            At<uint64>(vehicle, 0x28) &= ~uint64(1);
        }
    }
    const bool clear = ExtLineOfSightClear(
        pedBone, targetBone, true, true, false, true, false,
        true, false);
    if (clear) {
        m_nLosBlockedTime = 0;
        m_nLosClearTime = timeInMilliseconds;
    } else {
        m_nLosClearTime = 0;
        m_nLosBlockedTime = timeInMilliseconds;
        float pos[3];
        GetPos(m_pTargetPed, pos);
        m_vecLosBlockedTargetPos = {pos[0], pos[1], pos[2]};
        GetPos(ped, pos);
        m_vecLosBlockedOurPos = {pos[0], pos[1], pos[2]};
    }
    if (vehicle) {
        At<uint64>(vehicle, 0x28) =
            (At<uint64>(vehicle, 0x28) & ~uint64(1)) | vehicleBit;
    }
    return clear;
}

namespace {

// Speech tail shared by the 907 seek/go-to subtasks
// (TERAMATI): only when the target is the player.
CTask* SeekSpeechTail(CTask* task, Self* self, CPed* ped) {
    CPed* target = self->m_pTargetPed;
    if (!target || !ExtIsPlayer(target))
        return task;
    if (At<int32>(ped, 0x720) == 6) {
        void* wanted = ExtFindPlayerWanted(-1);
        const uint16 id = At<uint8>(wanted, 0x18) < 2 ? 0xC7
                                                      : 0x2B;
        const int16 said =
            ExtSay(ped, id, 0, 1.0f, 0, 0, 0);
        if (said >= 0)
            ExtSay(target, 0x2C, 0xDAC, 1.0f, 0, 0, 0);
    } else if (ExtGetPedsGroup(ped)) {
        ExtSay(ped, 0x2B, 0, 1.0f, 0, 0, 0);
    }
    return task;
}

} // namespace

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    void* info = WeaponInfo(ped);
    switch (type) {
    case 202:
        return MakePause(ped);
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, standStillTime, false, false,
                          8.0f);
        return static_cast<CTask*>(task);
    }
    case 415: {
        void* task = ExtTaskNew(0x38);
        ExtDuckCtor(task, 0,
                    static_cast<uint16>(m_nTimeToDuck), -1);
        return static_cast<CTask*>(task);
    }
    case 907: {
        CTask* task;
        if (m_iNeedToMoveInCloserTime == 0) {
            task = MakeSeekEntity(m_pTargetPed, 6.0f, true);
        } else {
            const uint32 elapsed =
                timeInMilliseconds -
                static_cast<uint32>(m_iNeedToMoveInCloserTime);
            if (elapsed <= 2999) {
                task = MakeSeekEntity(m_pTargetPed, 6.0f, true);
            } else if (elapsed < 8001) {
                // Radius shrinks 6 -> 1 over the window; the
                // +0x30 float stays garbage (quirk, TERAMATI).
                const float radius =
                    ((static_cast<float>(elapsed) - 3000.0f) *
                     -5.0f) /
                        5000.0f +
                    6.0f;
                task = MakeSeekEntity(m_pTargetPed, radius,
                                      false);
            } else {
                // Try a side point next to the target.
                float pedPos[3], targetPos[3];
                GetPos(m_pTargetPed, targetPos);
                GetPos(ped, pedPos);
                float dir[3] = {targetPos[0] - pedPos[0],
                                targetPos[1] - pedPos[1], 0.0f};
                ExtNormalise(dir);
                const float offX = dir[1] * -1.5f;
                const float offY = dir[0] * 1.5f;
                float point[3] = {targetPos[0] + offX,
                                  targetPos[1] + offY,
                                  targetPos[2]};
                float other[3] = {targetPos[0] - offX,
                                  targetPos[1] - offY,
                                  targetPos[2]};
                if (ExtLineOfSightClear(point, other, true,
                                        true, false, false,
                                        false, true, false)) {
                    void* goTo = ExtTaskNew(0x38);
                    ExtGoToPointAndStandStillCtor(
                        goTo, 6, point, goToTargetRadius,
                        goToSlowDownDistance, false, false);
                    task = static_cast<CTask*>(goTo);
                } else if (ExtLineOfSightClear(
                               targetPos, other, true, true,
                               false, false, false, true,
                               false)) {
                    void* goTo = ExtTaskNew(0x38);
                    ExtGoToPointAndStandStillCtor(
                        goTo, 6, other, goToTargetRadius,
                        goToSlowDownDistance, false, false);
                    task = static_cast<CTask*>(goTo);
                } else {
                    task = MakeSeekEntity(m_pTargetPed, 1.0f,
                                          true);
                }
            }
        }
        return SeekSpeechTail(task, this, ped);
    }
    case 1020: {
        CTask* task;
        if (WeaponInfoFlag19(info)) {
            // Inline throw-control subtask (TERAMATI).
            void* throwTask = ExtTaskNew(0x30);
            ExtTaskSimpleCtor(throwTask);
            At<void*>(throwTask, 0) = vtThrowControl + 0x10;
            At<uint16>(throwTask, 0x10) = 0;
            At<void*>(throwTask, 0x18) = m_pTargetPed;
            At<uint64>(throwTask, 0x20) = 0;
            At<int32>(throwTask, 0x28) = 0;
            if (m_pTargetPed)
                ExtRegisterReference(
                    m_pTargetPed,
                    reinterpret_cast<void**>(
                        static_cast<uint8*>(throwTask) + 0x18));
            task = static_cast<CTask*>(throwTask);
        } else {
            const uint8 mode =
                LineOfSightClearForAttack(ped) ? 3 : 0;
            task = MakeGunControl(this, mode);
            const uint32 now = timeInMilliseconds;
            m_nShootTimer =
                now + static_cast<uint32>(RandScaled(4000.0f)) +
                4000;
            if (ExtGetPedsGroup(ped))
                ExtSay(ped, 0xCF, 0, 1.0f, 0, 0, 0);
        }
        m_nLosBlockedTime = 0;
        m_nLastAttackTime = timeInMilliseconds;
        return task;
    }
    default:
        return nullptr;
    }
}

namespace {

// CreateNextSubTask tails (TERAMATI). DuckFinish: coin flip +
// competence + ped/cover bytes may set the duck secondary;
// always clears m_iNeedToMoveInCloserTime.
CTask* DuckFinish(Self* self, CPed* ped, CTask* task) {
    if ((std::rand() & 1) && self->m_nCompetence >= 1 &&
        !(At<uint8>(ped, 0x587) & 1)) {
        void* cover = At<void*>(ped, 0x968);
        const bool coverBlocks =
            cover && static_cast<uint32>(
                         At<uint8>(cover, 0x01) - 1) < 3;
        if (!coverBlocks)
            ExtSetTaskDuckSecondary(Intelligence(ped), 6000);
    }
    self->m_iNeedToMoveInCloserTime = 0;
    return task;
}
// Pause tail: stamps m_nLastAttackTime, then DuckFinish.
CTask* PauseFinish(Self* self, CPed* ped) {
    CTask* task = MakePause(ped);
    self->m_nLastAttackTime = timeInMilliseconds;
    return DuckFinish(self, ped, task);
}
// Pause without the duck check; stamps the move-in-closer
// time when it was zero (TERAMATI).
CTask* PauseStampNeed(Self* self, CPed* ped) {
    CTask* task = MakePause(ped);
    if (self->m_iNeedToMoveInCloserTime == 0)
        self->m_iNeedToMoveInCloserTime =
            static_cast<int32>(timeInMilliseconds);
    return task;
}

} // namespace

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetPed)
        return nullptr;
    const bool targetMelee = CurrentWeaponIsMelee(m_pTargetPed);
    void* info = WeaponInfo(ped);
    const float range = WeaponRange(info);
    float pedPos[3], targetPos[3];
    GetPos(m_pTargetPed, targetPos);
    GetPos(ped, pedPos);
    // No null check on the subtask (TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();

    if (type >= 202 && type <= 204) {
        if ((At<uint8>(ped, 0x586) & 0x60) == 0) {
            ExtSay(ped, 0x90, 0, 1.0f, 0, 0, 0);
            CTask* task = CreateSubTask(907, ped);
            if (m_iNeedToMoveInCloserTime != 0)
                return task; // need time kept (TERAMATI)
            m_iNeedToMoveInCloserTime =
                static_cast<int32>(timeInMilliseconds);
            return task;
        }
        // Weapon info recomputed for its range (TERAMATI).
        void* info2 = WeaponInfo(ped);
        float pedPos2[3], targetPos2[3];
        GetPos(m_pTargetPed, targetPos2);
        GetPos(ped, pedPos2);
        const float range2 = WeaponRange(info2);
        int32 next = 202;
        if (DistSq(targetPos2, pedPos2) < range2 * range2 &&
            LineOfSightClearForAttack(ped))
            next = 1020;
        CTask* task = CreateSubTask(next, ped);
        m_iNeedToMoveInCloserTime = 0;
        return task;
    }
    if (type == 415) {
        CTask* task = CreateSubTask(
            LineOfSightClearForAttack(ped) ? 1020 : 202, ped);
        At<uint64>(ped, 0x584) &= ~uint64(0x4000000);
        m_iNeedToMoveInCloserTime = 0;
        return task;
    }
    if (type == 900 || type == 903 || type == 907) {
        if (LineOfSightClearForAttack(ped)) {
            CTask* task = CreateSubTask(1020, ped);
            m_iNeedToMoveInCloserTime = 0;
            return task;
        }
        // Weapon info recomputed and discarded (quirk).
        (void)WeaponInfo(ped);
        return PauseStampNeed(this, ped);
    }
    if (!(type == 901 || (type >= 1020 && type <= 1022))) {
        m_iNeedToMoveInCloserTime = 0;
        return nullptr;
    }

    // 901 / 1020..1022 main path.
    if (At<uint64>(ped, 0x584) & (uint64(1) << 21))
        return PauseFinish(this, ped);
    const float dist = Dist(targetPos, pedPos);
    if (dist < 3.0f) {
        CTask* task = CreateSubTask(1020, ped);
        return task ? DuckFinish(this, ped, task)
                    : PauseFinish(this, ped);
    }
    if (dist > std::fmin(range * 0.8f, 23.0f)) {
        if (At<uint64>(ped, 0x584) & (uint64(1) << 22))
            return PauseFinish(this, ped);
        CTask* task = MakeSeekEntity(
            m_pTargetPed, std::fmin(range * 0.6f, 20.0f), false);
        return task ? DuckFinish(this, ped, task)
                    : PauseFinish(this, ped);
    }
    // In weapon range.
    if (m_pSubTask->GetTaskType() == 1020 &&
        At<uint8>(m_pSubTask, 0x49) != 0 &&
        (At<uint8>(ped, 0x586) & 0x60) != 0) {
        ExtSay(ped, 0x90, 0, 1.0f, 0, 0, 0);
        CTask* task = MakeSeekEntity(m_pTargetPed, 2.0f, true);
        if (task)
            return DuckFinish(this, ped, task);
        // Null allocation falls into the cover decision.
    } else if (!targetMelee) {
        void* cover = At<void*>(ped, 0x968);
        if (cover && ExtDoesCoverPointStillProvideCover(
                         cover, targetPos[0], targetPos[1],
                         targetPos[2])) {
            float coverPos[3];
            if (ExtFindCoordinatesCoverPoint(cover, ped,
                                             targetPos,
                                             coverPos)) {
                const float dx = pedPos[0] - coverPos[0];
                const float dy = pedPos[1] - coverPos[1];
                if (std::sqrt(dx * dx + dy * dy) < 0.75f) {
                    if (At<uint8>(cover, 0x01) != 0) {
                        if ((std::rand() & 1) ||
                            WeaponInfoFlag19(info)) {
                            ExtReleaseCoverPoint(ped);
                        } else {
                            CTask* task =
                                MakeGunControl(this, 3);
                            m_StrafeDirection = 1;
                            m_bStrafeBack = true;
                            const uint32 now =
                                timeInMilliseconds;
                            m_nShootTimer = now + 5000;
                            m_nLastAttackTime = now;
                            m_nStrafeTimer = now + 2500;
                            if (At<uint8>(cover, 0x01) == 1)
                                m_StrafeDirection = 0;
                            ExtClearTaskDuckSecondary(
                                Intelligence(ped));
                            if (task)
                                return DuckFinish(this, ped,
                                                  task);
                            // Null falls into the decision.
                        }
                    } else if (dist < 12.0f &&
                               !(At<uint8>(ped, 0x587) & 1) &&
                               (std::rand() & 3) == 0 &&
                               !ExtGetTaskSecondary(
                                   static_cast<uint8*>(
                                       Intelligence(ped)) +
                                       8,
                                   1)) {
                        ExtSay(ped, 0x55, 0, 1.0f, 0, 0, 0);
                        void* duck = ExtTaskNew(0x38);
                        ExtDuckCtor(duck, 0, 2500, -1);
                        if (duck)
                            return DuckFinish(
                                this, ped,
                                static_cast<CTask*>(duck));
                        ExtReleaseCoverPoint(ped);
                    } else {
                        ExtReleaseCoverPoint(ped);
                    }
                } else {
                    ExtReleaseCoverPoint(ped);
                }
            }
            // FindCoordinates failure: no release (quirk).
        }
        if (!(targetMelee || dist <= 6.0f ||
              m_nCompetence < 1) &&
            (std::rand() & 1)) {
            ExtReleaseCoverPoint(ped);
            void* newCover = ExtFindAndReserveCoverPoint(
                ped, targetPos, m_nCompetence == 2);
            At<void*>(ped, 0x968) = newCover;
            if (newCover) {
                float coverPos[3];
                const bool found =
                    ExtFindCoordinatesCoverPoint(
                        newCover, ped, targetPos, coverPos);
                coverPos[2] += 1.0f;
                const float dx = coverPos[0] - targetPos[0];
                const float dy = coverPos[1] - targetPos[1];
                if (found &&
                    std::sqrt(dx * dx + dy * dy) <
                        range * 0.75f &&
                    ExtLineOfSightClear(coverPos, pedPos, true,
                                        true, false, false,
                                        false, false, false)) {
                    if (ExtGetPedsGroup(ped))
                        ExtSay(ped, 0x41, 0, 1.0f, 0, 0, 0);
                    ExtSetTaskDuckSecondary(Intelligence(ped),
                                            6000);
                    void* task = ExtTaskNew(0x38);
                    ExtGoToPointCtor(task, 6, coverPos, 0.5f,
                                     true, false);
                    if (task)
                        return DuckFinish(
                            this, ped,
                            static_cast<CTask*>(task));
                } else {
                    ExtReleaseCoverPoint(ped);
                }
            }
        }
    }

    // Strafe / seek decision.
    CTask* task = nullptr;
    if (dist > 10.0f) {
        const int32 roll = std::rand() & 3;
        if (roll == 0 &&
            !(At<uint8>(ped, 0x586) & 0x40)) {
            ExtSay(ped, 0x90, 0, 1.0f, 0, 0, 0);
            task = MakeSeekEntity(m_pTargetPed, dist - 4.0f,
                                  false);
        } else if (roll == 1 &&
                   !(At<uint8>(ped, 0x586) & 0x40)) {
            m_StrafeDirection = 2;
            m_bStrafeBack = false;
            m_nStrafeTimer = timeInMilliseconds + 2000;
        }
    }
    if (dist > 5.0f && (std::rand() & 3) == 0) {
        m_StrafeDirection = 0;
        if (std::rand() & 1)
            m_StrafeDirection = 1;
        // Matrix first column scaled by 2.5; no null check on
        // the matrix ptr (TERAMATI).
        const float* matrix =
            At<const float*>(ped, 0x18);
        const float offset[3] = {matrix[0] * 2.5f,
                                 matrix[1] * 2.5f,
                                 matrix[2] * 2.5f};
        float point[3];
        if (m_StrafeDirection) {
            point[0] = pedPos[0] + offset[0];
            point[1] = pedPos[1] + offset[1];
            point[2] = pedPos[2] + offset[2];
            if (!ExtLineOfSightClear(pedPos, point, true, true,
                                     false, true, false, false,
                                     false))
                m_StrafeDirection = 0;
        } else {
            point[0] = pedPos[0] - offset[0];
            point[1] = pedPos[1] - offset[1];
            point[2] = pedPos[2] - offset[2];
            if (!ExtLineOfSightClear(pedPos, point, true, true,
                                     false, true, false, false,
                                     false))
                m_StrafeDirection = 1;
        }
        m_bStrafeBack = false;
        m_nStrafeTimer = timeInMilliseconds + 2000;
    }
    if (task)
        return DuckFinish(this, ped, task);
    if (LineOfSightClearForAttack(ped)) {
        task = CreateSubTask(1020, ped);
        return task ? DuckFinish(this, ped, task)
                    : PauseFinish(this, ped);
    }
    if ((std::rand() & 3) == 0) {
        m_StrafeDirection =
            static_cast<uint8>(std::rand() & 1);
        m_bStrafeBack = false;
        m_nStrafeTimer = timeInMilliseconds + 2000;
    }
    return PauseFinish(this, ped);
}

bool Self::IsPedInLeaderFiringLine(CPed* ped) const {
    void* group = ExtGetPedsGroup(ped);
    if (!group)
        return false;
    void* leader = ExtGetLeader(static_cast<uint8*>(group) +
                                0x10);
    if (!leader || !ExtIsPlayer(leader))
        return false;
    void* leaderTarget = At<void*>(leader, 0x8E0);
    if (!leaderTarget || CurrentWeaponIsMelee(leader))
        return false;
    float leaderPos[3], targetPos[3], pedPos[3];
    GetPos(leader, leaderPos);
    GetPos(leaderTarget, targetPos);
    GetPos(ped, pedPos);
    float dir[3] = {targetPos[0] - leaderPos[0],
                    targetPos[1] - leaderPos[1], 0.0f};
    ExtNormalise(dir);
    const float rel[3] = {pedPos[0] - leaderPos[0],
                          pedPos[1] - leaderPos[1],
                          pedPos[2] - leaderPos[2]};
    const float along = rel[0] * dir[0] + rel[1] * dir[1];
    const float closest[2] = {leaderPos[0] + dir[0] * along,
                              leaderPos[1] + dir[1] * along};
    const float dx = closest[0] - pedPos[0];
    const float dy = closest[1] - pedPos[1];
    if (dx * dx + dy * dy >= 4.0f)
        return false;
    const float dot = (targetPos[0] - leaderPos[0]) * rel[0] +
                      (targetPos[1] - leaderPos[1]) * rel[1] +
                      (targetPos[2] - leaderPos[2]) * rel[2];
    if (dot <= 0.0f)
        return false;
    return DistSq(pedPos, leaderPos) < 100.0f;
}

CTask* Self::ControlSubTask(CPed* ped) {
    void* info = WeaponInfo(ped);
    CTask* subTask = m_pSubTask;
    if (m_bNewTarget)
        return CreateFirstSubTask(ped);
    if (!m_pTargetPed || At<float>(m_pTargetPed, 0x6AC) <= 0.0f)
        return nullptr;
    if (m_nDuckingConditions & 4) {
        if (timeInMilliseconds >
                m_nDuckTimer + m_nTimeToDuck + 2000 &&
            !(At<uint8>(ped, 0x587) & 0x04)) {
            float pedPos[3], targetPos[3];
            GetPos(m_pTargetPed, targetPos);
            GetPos(ped, pedPos);
            if (DistSq(targetPos, pedPos) < 400.0f &&
                m_nPercentageDuckChance >
                    static_cast<uint32>(RandScaled(100.0f)))
                ExtSetTaskDuckSecondary(
                    Intelligence(ped),
                    static_cast<uint16>(m_nTimeToDuck));
            m_nDuckTimer = timeInMilliseconds;
        }
    } else if ((m_nDuckingConditions & 1) &&
               m_bShotFiredByPlayerFlag &&
               m_nPercentageDuckChance >
                   static_cast<uint32>(RandScaled(100.0f))) {
        if (ExtGetTaskDuck(Intelligence(ped), true))
            ExtSetDuckTimer(
                ExtGetTaskDuck(Intelligence(ped), true),
                static_cast<uint16>(m_nTimeToDuck));
        else
            ExtSetTaskDuckSecondary(
                Intelligence(ped),
                static_cast<uint16>(m_nTimeToDuck));
    }
    void* duckTask = ExtGetTaskDuck(Intelligence(ped), true);
    if (duckTask)
        At<uint8>(duckTask, 0x2B) = 1;
    if (m_pSubTask != subTask)
        return subTask;
    const int32 type = subTask->GetTaskType();
    if (type == 907) {
        bool flag = false;
        if (!(At<uint8>(ped, 0x586) & 0x20)) {
            float pedPos[3], targetPos[3];
            GetPos(m_pTargetPed, targetPos);
            GetPos(ped, pedPos);
            if (Dist(targetPos, pedPos) <
                WeaponRange(info) * 0.5f) {
                // Target velocity dot ped matrix column +0x10
                // (no null check on the matrix, TERAMATI).
                const float* velocity =
                    reinterpret_cast<const float*>(
                        static_cast<const uint8*>(
                            static_cast<const void*>(
                                m_pTargetPed)) +
                        0x68);
                const float* column =
                    At<const float*>(ped, 0x18) + 4;
                const float dot = velocity[0] * column[0] +
                                  velocity[1] * column[1] +
                                  velocity[2] * column[2];
                if (dot < 0.0f)
                    flag = true;
                else
                    flag = timeInMilliseconds -
                               m_nLastAttackTime >
                           2000;
            }
        }
        if (IsPedInLeaderFiringLine(ped))
            return CreateSubTask(1020, ped);
        if ((flag || (At<uint8>(ped, 0x586) & 0x20)) &&
            LineOfSightClearForAttack(ped))
            return CreateSubTask(1020, ped);
        if ((At<uint8>(m_pTargetPed, 0x65) & 1) &&
            LineOfSightClearForAttack(ped))
            return CreateSubTask(1020, ped);
        if (ExtGetPedsGroup(ped))
            ExtSay(ped, 0x41, 0, 1.0f, 0, 0, 0);
        return subTask;
    }
    if (type != 1020)
        return subTask;

    // Gun control.
    float pedPos[3], targetPos[3];
    GetPos(m_pTargetPed, targetPos);
    GetPos(ped, pedPos);
    const float dist = Dist(targetPos, pedPos);
    const float range = WeaponRange(info);
    bool abortGun = dist > range;
    if (!abortGun && dist > range * 0.5f &&
        !(At<uint8>(ped, 0x586) & 0x20) &&
        timeInMilliseconds > m_nLastAttackTime + 2500)
        abortGun = true;
    if (!abortGun && dist > 4.0f &&
        !(At<uint8>(ped, 0x586) & 0x20) &&
        timeInMilliseconds > m_nShootTimer)
        abortGun = true;
    if (!abortGun && !LineOfSightClearForAttack(ped))
        abortGun = true;
    if (abortGun && At<uint8>(m_pSubTask, 0x3E) != 6) {
        At<uint8>(m_pSubTask, 0x3E) = 6;
        At<int32>(m_pSubTask, 0x44) = 0;
    }
    void* useGun = ExtGetTaskUseGun(Intelligence(ped));
    if (!useGun)
        return subTask;
    if (ExtGetPedsGroup(ped))
        ExtSay(ped, 0xCF, 0, 1.0f, 0, 0, 0);

    float moveX = 0.0f, moveY = 0.0f;
    if (!(At<uint8>(m_pTargetPed, 0x65) & 1)) {
        if (timeInMilliseconds < m_nStrafeTimer &&
            !(At<uint8>(ped, 0x586) & 0x20)) {
            if (m_StrafeDirection < 4) {
                // Tables at 0x75EF20 / 0x75EF30 (TERAMATI).
                static const float kMoveX[4] = {-1.0f, 1.0f,
                                                0.0f, 0.0f};
                static const float kMoveY[4] = {0.0f, 0.0f,
                                                -1.0f, 1.0f};
                moveX = kMoveX[m_StrafeDirection];
                moveY = kMoveY[m_StrafeDirection];
            }
        } else if (dist < 4.0f &&
                   !(At<uint8>(ped, 0x586) & 0x20)) {
            moveY = 1.0f;
        } else if (m_bStrafeBack) {
            if (m_StrafeDirection <= 3) {
                // 0->1, 1->0, 2->3, 3->2 (TERAMATI).
                static const uint8 kFlip[4] = {1, 0, 3, 2};
                m_StrafeDirection = kFlip[m_StrafeDirection];
            }
            m_bStrafeBack = false;
            m_nStrafeTimer = timeInMilliseconds + 2500;
        }
    }
    if (duckTask) {
        if (m_StrafeDirection > 1) {
            ExtControlDuckMove(duckTask, 0.0f, 0.0f);
        } else if (timeInMilliseconds >
                   m_nTimeOfLastRoll + 3000) {
            ExtControlDuckMove(duckTask, moveX, moveY);
            m_nTimeOfLastRoll = timeInMilliseconds;
        } else {
            ExtControlDuckMove(duckTask, 0.0f, 0.0f);
        }
        return subTask;
    }
    // Ease the use-gun offsets toward the move vector by
    // ms_fTimeStep * 0.07 (constant 0x710AE8, TERAMATI).
    const float step = timeStep * 0.07f;
    auto ease = [step](float current, float wanted) {
        if (wanted - current > step)
            return current + step;
        if (wanted - current < -step)
            return current - step;
        return wanted;
    };
    At<float>(useGun, 0x20) =
        ease(At<float>(useGun, 0x20), moveY);
    At<float>(useGun, 0x1C) =
        ease(At<float>(useGun, 0x1C), moveX);
    At<uint8>(useGun, 0x12) = 1;
    return subTask;
}
