#include "TaskComplexDestroyCarArmed.h"

#include <algorithm>
#include <cmath>

#include "TaskComplexGoToPointAndStandStill.h" // reversed (903)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 inline position (matrix ptr at +0x18,
// position at matrix+0x30), vehicle +0x634 float health
// (INFERENSI, same offset DestroyCar compares against 0);
// ped +0x586 byte bit5 (set = pause/stay instead of
// seeking, name BELUM TERBUKTI), +0x6C8 float heading
// (INFERENSI), +0x730 weapon slots (0x20 stride, type int
// at +0x00), +0x8DC current weapon slot int8; weapon info
// +0x04 float range, +0x08 float (half of it scales the
// attack/arrive ranges), +0x19 byte bit0 = throw weapon
// (names INFERENSI). The original inlines
// CalculateSearchPositionAndRanges and the 202/907
// constructions at the CreateNext sites; the shared
// helpers below are behaviourally identical (same reads,
// writes and external calls).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
int32 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");

// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing
// vtables.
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

using Self = CTaskComplexDestroyCarArmed;

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

// Position via matrix ptr at +0x18 (matrix+0x30), else the
// inline vector at +0x08 (TERAMATI at every call site).
const float* PosPtr(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x08);
    return reinterpret_cast<const float*>(base);
}

void* WeaponInfo(CPed* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return ExtGetWeaponInfo(
        At<int32>(ped, 0x730 + slot * 0x20),
        static_cast<int8>(ExtGetWeaponSkill(ped)));
}
bool PedFlag586Bit5(const CPed* ped) {
    return At<uint8>(ped, 0x586) & 0x20;
}

// 202: pause with duration 100, built inline (TERAMATI).
// No stand-still processing here (unlike the melee task).
// Bytes +0x1A..0x1B stay allocation garbage (quirk).
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtPause);
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) = 100;
    return static_cast<CTask*>(task);
}

// 907: seek entity, built inline (TERAMATI). The high
// nibble of byte +0x5C and bytes +0x4E..0x4F keep whatever
// the allocation contained (quirk).
CTask* MakeSeekEntity(Self* self) {
    void* task = ExtTaskNew(0x60);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtSeekEntity);
    At<void*>(task, 0x18) = self->m_pTargetVehicle;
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
    SetVTable(static_cast<uint8*>(task) + 0x50,
              vtSeekCalculator);
    At<int32>(task, 0x58) = 6;
    At<uint8>(task, 0x5C) =
        static_cast<uint8>((At<uint8>(task, 0x5C) & 0xF0) | 3);
    if (self->m_pTargetVehicle)
        ExtRegisterReference(self->m_pTargetVehicle,
                             At<void**>(task, 0x18));
    return static_cast<CTask*>(task);
}

// 1020 gun control, built inline (TERAMATI). Bytes
// +0x11..0x17, +0x3F and +0x4A..0x4F stay allocation
// garbage (quirk).
CTask* MakeGunControl(Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtGunControl);
    At<uint8>(task, 0x10) = 0;
    At<void*>(task, 0x18) = self->m_pTargetVehicle;
    At<uint64>(task, 0x20) = 0;
    At<uint64>(task, 0x28) = 0;
    At<uint64>(task, 0x30) = 0;
    if (self->m_pTargetVehicle)
        ExtRegisterReference(self->m_pTargetVehicle,
                             At<void**>(task, 0x18));
    At<int32>(task, 0x38) = 5000;
    At<uint16>(task, 0x3C) = 5;
    At<uint8>(task, 0x3E) = 3;
    At<float>(task, 0x40) = 1.0f;
    At<float>(task, 0x44) = 0.0f;
    At<uint8>(task, 0x48) = 1;
    At<uint8>(task, 0x49) = 0;
    return static_cast<CTask*>(task);
}

// 1020 throw control, built inline (TERAMATI). Bytes
// +0x12..0x17 and +0x2C..0x2F stay allocation garbage
// (quirk).
CTask* MakeThrowControl(Self* self) {
    void* task = ExtTaskNew(0x30);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtThrowControl);
    At<uint16>(task, 0x10) = 0;
    At<void*>(task, 0x18) = self->m_pTargetVehicle;
    At<void*>(task, 0x20) = nullptr;
    At<int32>(task, 0x28) = 0;
    if (self->m_pTargetVehicle)
        ExtRegisterReference(self->m_pTargetVehicle,
                             At<void**>(task, 0x18));
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexDestroyCarArmed(CVehicle* targetVehicle,
                                  uint32 duckingConditions,
                                  uint32 timeToDuck,
                                  uint32 percentageDuckChance)
    : // m_bNewTarget deliberately left uninitialised (quirk).
      m_pTargetVehicle(targetVehicle),
      m_vecAttackerPos(0.0f, 0.0f, 0.0f),
      m_vecTargetPos(0.0f, 0.0f, 0.0f),
      m_vecToTarget(0.0f, 0.0f, 0.0f),
      m_fAttackRange(0.0f),
      m_nShootTimer(0),
      m_fArriveRange(0.0f),
      m_nLastAttackTime(0),
      m_fDistanceToTarget(0.0f),
      m_fDistanceToAttackPoint(0.0f),
      m_bUsingAttackPoint(false),
      m_nAttackPointIndex(-1),
      m_nDuckingConditions(duckingConditions),
      m_nTimeToDuck(timeToDuck),
      m_nPercentageDuckChance(percentageDuckChance) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexDestroyCarArmed() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_nDuckingConditions,
                    m_nTimeToDuck, m_nPercentageDuckChance);
}

int32 Self::GetTaskType() const { return 1005; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 1 || priority == 2)
        // No null check on m_pSubTask (quirk, TERAMATI).
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

void Self::CalculateSearchPositionAndRanges(CPed* ped) {
    const float* pedPos = PosPtr(ped);
    m_vecAttackerPos.x = pedPos[0];
    m_vecAttackerPos.y = pedPos[1];
    m_vecAttackerPos.z = pedPos[2];
    // No null check on the vehicle (quirk, TERAMATI).
    const float* vehPos = PosPtr(m_pTargetVehicle);
    m_vecTargetPos.x = vehPos[0];
    m_vecTargetPos.y = vehPos[1];
    m_vecTargetPos.z = vehPos[2];
    m_vecToTarget.x = m_vecTargetPos.x - m_vecAttackerPos.x;
    m_vecToTarget.y = m_vecTargetPos.y - m_vecAttackerPos.y;
    m_vecToTarget.z = m_vecTargetPos.z - m_vecAttackerPos.z;
    // fmadd order of the original (TERAMATI).
    m_fDistanceToTarget = std::sqrt(std::fma(
        m_vecToTarget.z, m_vecToTarget.z,
        std::fma(m_vecToTarget.x, m_vecToTarget.x,
                 m_vecToTarget.y * m_vecToTarget.y)));
    const float half =
        At<float>(WeaponInfo(ped), 0x08) * 0.5f;
    // fmaxnm in the original; std::max matches except for
    // NaN inputs (BELUM TERBUKTI to occur).
    m_fArriveRange = std::max(half * 0.9f, 0.8f);
    m_fAttackRange = half * 1.1f;
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 202:
        return MakePause();
    case 903:
        return new CTaskComplexGoToPointAndStandStill(
            6, m_vecTargetPos,
            CTaskComplexGoToPointAndStandStill::
                ms_fTargetRadius,
            CTaskComplexGoToPointAndStandStill::
                ms_fSlowDownDistance,
            false, false);
    case 907:
        return MakeSeekEntity(this);
    case 1020:
        return At<uint8>(WeaponInfo(ped), 0x19) & 1
                   ? MakeThrowControl(this)
                   : MakeGunControl(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        // m_bNewTarget not cleared on this path (quirk).
        return nullptr;
    m_bNewTarget = false;
    // Weapon info computed and discarded (quirk, TERAMATI);
    // CalculateSearchPositionAndRanges recomputes it.
    WeaponInfo(ped);
    CalculateSearchPositionAndRanges(ped);
    if (m_fDistanceToTarget <= m_fArriveRange) {
        At<float>(ped, 0x6C8) = ExtGetRadianAngleBetweenPoints(
            m_vecTargetPos.x, m_vecTargetPos.y,
            m_vecAttackerPos.x, m_vecAttackerPos.y);
        return CreateSubTask(1020, ped);
    }
    if (PedFlag586Bit5(ped))
        return CreateSubTask(202, ped);
    return CreateSubTask(m_bUsingAttackPoint ? 903 : 907, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    // No null check on m_pSubTask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 202:
        if (!PedFlag586Bit5(ped)) {
            // Seek unconditionally, no distance test
            // (quirk, TERAMATI).
            CalculateSearchPositionAndRanges(ped);
            return MakeSeekEntity(this);
        }
        // Strictly inside the weapon-info +0x04 range
        // re-enters gun control, else pause again. The
        // positions are re-read here, not taken from the
        // cached vectors (TERAMATI).
        {
            const float range =
                At<float>(WeaponInfo(ped), 0x04);
            const float* pedPos = PosPtr(ped);
            const float* vehPos = PosPtr(m_pTargetVehicle);
            const float dx = vehPos[0] - pedPos[0];
            const float dy = vehPos[1] - pedPos[1];
            const float dz = vehPos[2] - pedPos[2];
            const float distSq =
                std::fma(dx, dx, dy * dy) + dz * dz;
            return CreateSubTask(distSq < range * range ? 1020
                                                        : 202,
                                 ped);
        }
    case 903:
    case 907:
        return CreateSubTask(1020, ped);
    case 1020:
    case 1021:
        if (PedFlag586Bit5(ped))
            return MakePause();
        CalculateSearchPositionAndRanges(ped);
        return MakeSeekEntity(this);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    if (m_bNewTarget)
        return CreateFirstSubTask(ped); // virtual, slot 11
    if (At<float>(m_pTargetVehicle, 0x634) <= 0.0f)
        return nullptr;
    CTask* subTask = m_pSubTask;
    switch (subTask->GetTaskType()) {
    case 903:
        CalculateSearchPositionAndRanges(ped);
        if (m_fDistanceToTarget < m_fAttackRange ||
            m_fDistanceToTarget < m_fDistanceToAttackPoint ||
            PedFlag586Bit5(ped))
            break;
        return subTask;
    case 907:
        CalculateSearchPositionAndRanges(ped);
        if (m_fDistanceToTarget < m_fAttackRange ||
            PedFlag586Bit5(ped))
            break;
        return subTask;
    default:
        return subTask;
    }
    // No MakeAbortable check before switching (TERAMATI).
    ExtSetMoveState(ped, 1);
    return CreateSubTask(1020, ped);
}
