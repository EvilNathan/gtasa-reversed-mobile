#include "TaskComplexGoToPointAiming.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Ped: +0x18
// matrix pointer (position at matrix + 0x30, right vector
// at matrix + 0x00, forward at matrix + 0x10; inline
// position at ped + 0x08 when no matrix), +0x538
// intelligence pointer (its + 0x08 is the task manager
// passed to Get/SetTaskSecondary — INFERENSI), +0x8DC
// int8 weapon-slot index into 0x20-byte slots whose
// weapon type int32 sits at ped + 0x730 + slot * 0x20
// (names INFERENSI). Weapon info: +0x00 int32, +0x18
// flags int32 (bit0/bit1 tested). Entity: +0x5A type byte
// (low 3 bits). Go-to-point-and-stand-still subtask:
// +0x18 move state, +0x1C target, +0x28 radius, +0x2C
// slow-down distance, +0x30 flag byte (bit2 = new target).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtGunControlCtor(void* self, void* aimEntity,
                       const CVector* aimPos,
                       const CVector* unknown, int32 command,
                       int32 burstLength, int32 time)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_"
        "asi");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
int32 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
void* ExtGetWeaponInfo(int32 weaponType, int32 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* ExtGetTaskUseGun(const void* intelligence)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");

extern uint8 useDataFence asm("UseDataFence");

// Weak vtable reference for the inline-constructed 903
// subtask, so host tests link with it null instead of
// stubbing the vtable (pattern from the other task
// classes).
extern char vtGoToPointAndStandStill[]
    asm("_ZTV34CTaskComplexGoToPointAndStandStill")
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

// Raw virtual call by vtable slot (GetTaskType 5,
// MakeAbortable 7, CreateFirstSubTask 11).
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self = CTaskComplexGoToPointAiming;

// Weapon info for the ped's current weapon (TERAMATI
// arithmetic; field names INFERENSI).
void* WeaponInfo(CPed* ped) {
    const int8 slot = At<int8>(ped, 0x8DC);
    const int32 weaponType =
        At<int32>(static_cast<uint8*>(static_cast<void*>(ped)) +
                      slot * 0x20,
                  0x730);
    return ExtGetWeaponInfo(weaponType, ExtGetWeaponSkill(ped));
}

void* Intelligence(CPed* ped) { return At<void*>(ped, 0x538); }
void* TaskManager(CPed* ped) {
    return static_cast<uint8*>(Intelligence(ped)) + 8;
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
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

const float Self::ms_fTargetRadius = 0.5f;
const float Self::ms_fSlowDownDistance = 4.0f;

Self::CTaskComplexGoToPointAiming(int32 moveState,
                                  const CVector& movePos,
                                  CEntity* aimEntity,
                                  CVector aimPos,
                                  float moveTargetRadius,
                                  float slowDownDistance)
    : m_iMoveState(moveState), m_pAimEntity(aimEntity),
      m_vecAimPos(aimPos) {
    if (m_pAimEntity)
        ExtRegisterReference(
            m_pAimEntity,
            reinterpret_cast<void**>(&m_pAimEntity));
    // Inlined SetTarget against the uninitialised
    // move-target members (quirk, TERAMATI); the other
    // flag bits keep whatever the allocation contained.
    SetTarget(movePos, moveTargetRadius, slowDownDistance,
              false);
}

Self::~CTaskComplexGoToPointAiming() {
    if (m_pAimEntity)
        ExtCleanUpOldReference(
            m_pAimEntity,
            reinterpret_cast<void**>(&m_pAimEntity));
}

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vecMovePos, m_pAimEntity,
                    m_vecAimPos, m_fMoveTargetRadius,
                    m_fSlowDownDistance);
}

int32 Self::GetTaskType() const { return 924; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // The subtask is dereferenced even when null and the
    // result thrown away (quirk, TERAMATI).
    CallSlot<int32>(m_pSubTask, 5);
    return nullptr;
}

CTask* Self::CreateSubTask(int32 type) const {
    if (type == 1020) {
        // Command 3 only when GetTaskType() is 901, which
        // this class never returns (quirk, TERAMATI).
        const int32 command = GetTaskType() == 901 ? 3 : 0;
        void* task = ExtTaskNew(0x50);
        ExtGunControlCtor(task, m_pAimEntity, &m_vecAimPos,
                          nullptr, command, 1, 600000);
        return static_cast<CTask*>(task);
    }
    if (type == 903) {
        // Inline CTaskComplexGoToPointAndStandStill ctor
        // (moveState, movePos, radius, slowDown, false,
        // false): flag bits 0/1/3/4 are cleared, bit2 and
        // the upper bits keep the allocation bytes, and
        // its SetTarget compares target + slow-down but
        // NOT radius against uninitialised members
        // (TERAMATI).
        void* task = ExtTaskNew(0x38);
        ExtTaskComplexCtor(task);
        At<int32>(task, 0x18) = m_iMoveState;
        At<void*>(task, 0) =
            vtGoToPointAndStandStill
                ? static_cast<void*>(vtGoToPointAndStandStill +
                                     0x10)
                : nullptr;
        uint8 flags = At<uint8>(task, 0x30) & ~0x1B;
        At<uint8>(task, 0x30) = flags;
        const CVector& target = At<CVector>(task, 0x1C);
        if (target.x != m_vecMovePos.x ||
            target.y != m_vecMovePos.y ||
            target.z != m_vecMovePos.z ||
            At<float>(task, 0x2C) != m_fSlowDownDistance) {
            At<CVector>(task, 0x1C) = m_vecMovePos;
            At<float>(task, 0x28) = m_fMoveTargetRadius;
            At<float>(task, 0x2C) = m_fSlowDownDistance;
            At<uint8>(task, 0x30) = flags | 0x04;
        }
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_bNewTarget = false;
    void* info = WeaponInfo(ped);
    const int32 infoFlags = At<int32>(info, 0x18);
    if (infoFlags & 0x2) {
        if (ExtGetTaskSecondary(TaskManager(ped), 0)) {
            // Fetched a second time before aborting
            // (quirk, TERAMATI).
            void* secondary =
                ExtGetTaskSecondary(TaskManager(ped), 0);
            CallSlot<bool>(secondary, 7, ped, int32(1),
                           static_cast<const void*>(nullptr));
        } else {
            void* intelligence = Intelligence(ped);
            // Command/burst 3 only for task type 901
            // (quirk, TERAMATI).
            const int32 command =
                GetTaskType() == 901 ? 3 : 1;
            CTask* task = new CTaskSimpleUseGun(
                m_pAimEntity, m_vecAimPos,
                static_cast<int8>(command),
                static_cast<int16>(command), 0);
            ExtSetTaskSecondary(
                static_cast<uint8*>(intelligence) + 8, task,
                0);
        }
        return CreateSubTask(903);
    }
    if (!(infoFlags & 0x1))
        return CreateSubTask(903);
    // First weapon-info int32 must be 1 or 3 (TERAMATI
    // (value | 2) == 3 test; meaning INFERENSI).
    if ((At<int32>(info, 0) | 2) != 3)
        return CreateSubTask(903);
    return CreateSubTask(1020);
}

CTask* Self::ControlSubTask(CPed* ped) {
    // Captured up front and returned on every path, even
    // if a call below replaces m_pSubTask (TERAMATI).
    CTask* subTask = m_pSubTask;
    void* info = WeaponInfo(ped);
    if (m_bNewTarget)
        return CallSlot<CTask*>(this, 11, ped); // virtual

    const int32 subType = CallSlot<int32>(m_pSubTask, 5);
    if (subType == 1020) {
        if (!ExtGetTaskUseGun(Intelligence(ped)))
            return subTask;
        // Move command in ped space: (right, -forward)
        // dot products with (movePos - pedPos), normalised
        // when farther than the move radius, else zero.
        // The matrix basis is dereferenced even when the
        // matrix is null (quirk, TERAMATI); NaN distance
        // takes the normalise path (TERAMATI branch).
        void* matrix = At<void*>(ped, 0x18);
        const CVector& pos =
            matrix ? At<CVector>(matrix, 0x30)
                   : At<CVector>(ped, 0x8);
        const float dx = m_vecMovePos.x - pos.x;
        const float dy = m_vecMovePos.y - pos.y;
        const float dz = m_vecMovePos.z - pos.z;
        const CVector& right = At<CVector>(matrix, 0x0);
        const CVector& forward = At<CVector>(matrix, 0x10);
        const float dotRight =
            std::fma(dx, right.x, dy * right.y) +
            dz * right.z;
        const float dotForward =
            std::fma(dx, forward.x, dy * forward.y) +
            dz * forward.z;
        CVector2D move(dotRight, -dotForward);
        const float distSq =
            std::fma(dotRight, dotRight,
                     dotForward * dotForward);
        const float radiusSq =
            m_fMoveTargetRadius * m_fMoveTargetRadius;
        if (!(distSq <= radiusSq)) {
            const float inv = 1.0f / std::sqrt(distSq);
            move.x = dotRight * inv;
            move.y = -dotForward * inv;
        } else {
            move.x = 0.0f;
            move.y = 0.0f;
        }
        void* secondary =
            ExtGetTaskSecondary(TaskManager(ped), 0);
        static_cast<CTaskSimpleUseGun*>(secondary)
            ->ControlGunMove(&move);
        return subTask;
    }
    if (subType != 903)
        return subTask;

    // Retarget the 903 subtask with hardcoded radius 0.5 /
    // slow-down 2.0, not this task's values; radius is not
    // compared and no flag bit but new-target is touched
    // (quirk, TERAMATI).
    void* goTo = m_pSubTask;
    const CVector& target = At<CVector>(goTo, 0x1C);
    if (target.x != m_vecMovePos.x ||
        target.y != m_vecMovePos.y ||
        target.z != m_vecMovePos.z ||
        At<float>(goTo, 0x2C) != 2.0f) {
        At<CVector>(goTo, 0x1C) = m_vecMovePos;
        At<float>(goTo, 0x28) = 0.5f;
        At<float>(goTo, 0x2C) = 2.0f;
        At<uint8>(goTo, 0x30) |= 0x04;
    }

    if (!(At<uint8>(info, 0x18) & 0x2))
        return subTask;
    void* intelligence = Intelligence(ped);
    if (!ExtGetTaskSecondary(
            static_cast<uint8*>(intelligence) + 8, 0)) {
        CTask* task = new CTaskSimpleUseGun(
            m_pAimEntity, m_vecAimPos, int8(1), int16(1), 0);
        ExtSetTaskSecondary(
            static_cast<uint8*>(intelligence) + 8, task, 0);
        return subTask;
    }
    if (!ExtGetTaskUseGun(intelligence)) {
        void* secondary =
            ExtGetTaskSecondary(TaskManager(ped), 0);
        CallSlot<bool>(secondary, 7, ped, int32(1),
                       static_cast<const void*>(nullptr));
        return subTask;
    }
    // Command 2 on a 1-in-64 rand() roll, but only for
    // task type 901 (quirk, TERAMATI).
    int32 command = 1;
    if (GetTaskType() == 901 && (std::rand() & 0x3F) == 0)
        command = 2;
    void* secondary = ExtGetTaskSecondary(TaskManager(ped), 0);
    static_cast<CTaskSimpleUseGun*>(secondary)->ControlGun(
        ped, m_pAimEntity, static_cast<int8>(command));
    return subTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 924) {
        ExtClassSerializeError(924, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    if (m_pAimEntity) {
        const int32 type = At<uint8>(m_pAimEntity, 0x5A) & 7;
        SaveValue<int32>(type);
        // Types other than 2/3/4 save no pool reference
        // (quirk, TERAMATI); radius/slow-down are not
        // saved at all.
        if (type == 2)
            SaveValue<int32>(
                ExtGettPoolVehicleRef(m_pAimEntity));
        else if (type == 4)
            SaveValue<int32>(ExtGettPoolObjRef(m_pAimEntity));
        else if (type == 3)
            SaveValue<int32>(ExtGettPoolPedRef(m_pAimEntity));
        else
            goto saveVectors;
    } else {
        SaveValue<int32>(0);
    }
saveVectors:
    SaveValue<CVector>(m_vecAimPos);
    SaveValue<CVector>(m_vecMovePos);
}

CTask* Self::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const int32 entityType = LoadValue<int32>();
    CEntity* aimEntity = nullptr;
    if (entityType == 2 || entityType == 4 ||
        entityType == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            void* entity = entityType == 2
                               ? ExtGetVehicle(ref)
                           : entityType == 4
                               ? ExtGetObject(ref)
                               : ExtGetPed(ref);
            aimEntity = static_cast<CEntity*>(entity);
        }
    }
    const CVector aimPos = LoadValue<CVector>();
    const CVector movePos = LoadValue<CVector>();
    // Radius/slow-down come from the class statics, not
    // the save stream (TERAMATI).
    return new Self(moveState, movePos, aimEntity, aimPos,
                    ms_fTargetRadius, ms_fSlowDownDistance);
}
