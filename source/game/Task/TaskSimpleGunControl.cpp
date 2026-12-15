// CTaskSimpleGunControl — see TaskSimpleGunControl.h. Bodies
// reimplemented from the arm64 disassembly at 0x58ACB8
// (CreateTask), 0x5E0228..0x5E0E48 (ctor/dtor/MakeAbortable/
// ProcessPed/ChangeFiringTask) and 0x5EE168..0x5EE428
// (Clone/GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position, +0x18
//     matrix* (pos at matrix+0x30), +0x20 clump, +0x5A type
//     byte (& 7; 2 vehicle, 3 ped), +0x538 ped
//     intelligence*, +0x550 int32 (== 1 gate for model 6),
//     flag words at +0x584 (bit26) and +0x58C (bits 16/18),
//     +0x586 flag byte (bit5), +0x587 flag byte (bit2 =
//     ducking), +0x591 flag byte (bit1), +0x6A4 int32
//     (move-state mirror), +0x6C8 desired heading (float),
//     +0x720 model index (int32), weapon slots at
//     +0x730 + slot*0x20 (type int32 at slot base, state
//     int32 at +4; slot int8 at +0x8DC), +0x8DD accuracy
//     byte (INFERENSI name; scales burst and attack period).
//   CPedIntelligence: task manager at +0x8.
//   CWeaponInfo: +0x00 type (int32; 2 doubles the period),
//     +0x08 range (float), +0x18/+0x19 flag bytes (bits
//     1/5 and 4), +0x20 burst length (int16).
//   CAnimBlendAssociation: +0x30/+0x34 floats (blend amount/
//     delta, INFERENSI names).

#include "TaskSimpleGunControl.h"

#include "../Events/Event.h" // CEvent virtuals

#include <cmath>
#include <cstddef>
#include <cstdlib>

uint32 CTaskSimpleGunControl::DEFAULT_GUN_ATTACK_PERIOD = 2000;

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

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
int8 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
void* ExtGetTaskUseGun(const void* intelligence)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void* ExtGetTaskDuck(const void* intelligence, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void ExtForceStopMove(void* duck)
    asm("_ZN15CTaskSimpleDuck13ForceStopMoveEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");

extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
} // extern "C"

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

void* Intelligence(CPed* ped) { return At<void*>(ped, 0x538); }
void* TaskManager(CPed* ped) {
    return static_cast<char*>(Intelligence(ped)) + 8;
}
CTaskSimpleUseGun* TaskUseGun(CPed* ped) {
    return static_cast<CTaskSimpleUseGun*>(
        ExtGetTaskUseGun(Intelligence(ped)));
}

// Duck cleanup shared by MakeAbortable and the finished
// ProcessPed paths: GetTaskDuck is called twice and the
// second result is force-stopped (quirk, TERAMATI).
void StopDuck(CPed* ped) {
    if (!(At<uint8>(ped, 0x587) & 0x4))
        return;
    if (ExtGetTaskDuck(Intelligence(ped), true))
        ExtForceStopMove(ExtGetTaskDuck(Intelligence(ped), true));
}

// Retarget the UseGun task, then AbortIK + clear the IK flags
// only when the target actually changed (TERAMATI order;
// m_bIsInControl is raised before the comparison).
void RetargetUseGun(CTaskSimpleUseGun* useGun, CPed* ped,
                    CEntity* target) {
    useGun->m_bIsInControl = true;
    if (useGun->m_pTargetEntity == target)
        return;
    if (useGun->m_pTargetEntity)
        ExtCleanUpOldReference(
            useGun->m_pTargetEntity,
            reinterpret_cast<void**>(&useGun->m_pTargetEntity));
    useGun->m_pTargetEntity = target;
    if (target)
        ExtRegisterReference(
            target,
            reinterpret_cast<void**>(&useGun->m_pTargetEntity));
    useGun->AbortIK(ped);
    useGun->m_armIkInUse = 0;
    useGun->m_lookIkInUse = 0;
}

} // namespace

using Self = CTaskSimpleGunControl;

Self::CTaskSimpleGunControl(CEntity* target,
                            const CVector* targetPos,
                            const CVector* moveTarget,
                            int8 firingTask, int16 burstLength,
                            int32 duration)
    : m_bIsFinished(false), m_pTargetEntity(target) {
    // m_vecTargetPos/m_vecMoveTarget are zeroed by their
    // default member initializers; pads and m_bAimImmediate
    // stay untouched (quirk, TERAMATI).
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
    if (targetPos)
        m_vecTargetPos = *targetPos;
    if (moveTarget)
        m_vecMoveTarget = *moveTarget;
    m_nFiringTask = firingTask;
    m_nBurstLength = burstLength;
    m_nDuration = duration;
    m_fAttackFreq = 1.0f;
    m_nNextAttackTime = 0;
    m_bFirstTime = true;
    m_bBlockedLOS = false;
}

Self::~CTaskSimpleGunControl() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_pTargetEntity, &m_vecTargetPos,
                           &m_vecMoveTarget, m_nFiringTask,
                           m_nBurstLength, m_nDuration);
    // The ctor leaves m_bAimImmediate unwritten, so Clone
    // copies it explicitly (TERAMATI).
    clone->m_bAimImmediate = m_bAimImmediate;
    return clone;
}

int32 Self::GetTaskType() const { return 1020; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 1 && event) {
        // GetEventPriority (slot 3) then GetEventType
        // (slot 2, called twice — quirk, TERAMATI).
        if (event->GetEventPriority() < 22)
            return false;
        if (event->GetEventType() >= 1 &&
            event->GetEventType() < 7)
            return false;
    }
    if (TaskUseGun(ped)) {
        // Secondary slot 0 is written unchecked; it is the
        // UseGun task in practice (TERAMATI offsets +0x54
        // countdown, +0x13 fired flag).
        void* secondary = ExtGetTaskSecondary(TaskManager(ped), 0);
        At<uint8>(secondary, 0x54) =
            static_cast<uint8>(priority == 1 ? 2 : 10);
        At<uint8>(secondary, 0x13) = 0;
    }
    StopDuck(ped);
    return true;
}

void Self::ChangeFiringTask(int8 firingTask, CEntity* entity,
                            CVector* targetPos,
                            CVector* moveTarget) {
    if (m_nFiringTask != firingTask) {
        m_nFiringTask = firingTask;
        m_nNextAttackTime = 0;
    }
    if (entity) {
        if (m_pTargetEntity && m_pTargetEntity != entity)
            ExtCleanUpOldReference(
                m_pTargetEntity,
                reinterpret_cast<void**>(&m_pTargetEntity));
        m_pTargetEntity = entity;
        ExtRegisterReference(
            entity,
            reinterpret_cast<void**>(&m_pTargetEntity));
    }
    if (targetPos)
        m_vecTargetPos = *targetPos;
    if (moveTarget)
        m_vecMoveTarget = *moveTarget;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        if (CTaskSimpleUseGun* useGun = TaskUseGun(ped)) {
            useGun->m_bFiredGun = false;
            if (useGun->m_nCountDownFrames >= 4)
                useGun->m_nCountDownFrames = 4;
        }
        StopDuck(ped);
        return true;
    }

    ExtSetMoveState(ped, 1);

    if (m_nFiringTask < 6) {
        void* secondary = ExtGetTaskSecondary(TaskManager(ped), 0);
        if (secondary) {
            // GetTaskSecondary(0) is fetched again for the
            // type check and a third time below (TERAMATI).
            void* again = ExtGetTaskSecondary(TaskManager(ped), 0);
            if (static_cast<CTask*>(again)->GetTaskType() !=
                1017) {
                void* third =
                    ExtGetTaskSecondary(TaskManager(ped), 0);
                static_cast<CTask*>(third)->MakeAbortable(
                    ped, 1, nullptr);
                return false;
            }
            if (m_bFirstTime) {
                m_nNextAttackTime = 0;
                m_bFirstTime = false;
                // Inlined CTaskSimpleUseGun::Reset (command
                // argument unused there; order TERAMATI).
                CTaskSimpleUseGun* useGun =
                    static_cast<CTaskSimpleUseGun*>(
                        ExtGetTaskSecondary(TaskManager(ped), 0));
                useGun->m_nBurstShots = 0;
                useGun->m_nCountDownFrames = 0xFF;
                useGun->m_vecCoords = m_vecTargetPos;
                useGun->m_nBurstLength = m_nBurstLength;
                useGun->m_bBlockedLOS = false;
                useGun->AbortIK(ped);
                useGun->m_armIkInUse = 0;
                useGun->m_lookIkInUse = 0;
                if (useGun->m_pTargetEntity != m_pTargetEntity) {
                    if (useGun->m_pTargetEntity)
                        ExtCleanUpOldReference(
                            useGun->m_pTargetEntity,
                            reinterpret_cast<void**>(
                                &useGun->m_pTargetEntity));
                    useGun->m_pTargetEntity = m_pTargetEntity;
                    if (m_pTargetEntity)
                        ExtRegisterReference(
                            m_pTargetEntity,
                            reinterpret_cast<void**>(
                                &useGun->m_pTargetEntity));
                }
            }
        } else {
            // Inlined CTaskSimpleUseGun ctor with command 1.
            CTaskSimpleUseGun* useGun = new CTaskSimpleUseGun(
                m_pTargetEntity, m_vecTargetPos, 1,
                m_nBurstLength, m_bAimImmediate);
            ExtSetTaskSecondary(TaskManager(ped), useGun, 0);
            m_nNextAttackTime = 0;
            m_bFirstTime = false;
            m_bAimImmediate = 0;
        }
    }

    CTaskSimpleUseGun* useGun = TaskUseGun(ped);
    const bool hasUseGun = useGun != nullptr;

    // Anim 190 stance blend for models 7..15, and for model
    // 6 under the +0x550/+0x6A4/weapon-flag gates (TERAMATI).
    const int32 model = At<int32>(ped, 0x720);
    bool blendStance = false;
    if (model > 6 && model < 16) {
        blendStance = true;
    } else if (model == 6 && At<int32>(ped, 0x550) == 1 &&
               useGun && At<int32>(ped, 0x6A4) == 1) {
        void* weaponInfo = useGun->m_pWeaponInfo;
        blendStance = weaponInfo &&
                      (At<uint8>(weaponInfo, 0x18) & 0x2) != 0;
    }
    if (blendStance) {
        void* assoc = ExtGetAssociation(At<void*>(ped, 0x20), 190);
        if (!(assoc && (At<float>(assoc, 0x30) >= 1.0f ||
                        At<float>(assoc, 0x34) > 0.0f)))
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 190, 4.0f);
    }

    void* weaponInfo = nullptr;
    if (useGun) {
        m_bBlockedLOS = useGun->m_bBlockedLOS;
        weaponInfo = useGun->m_pWeaponInfo;
    }
    if (!weaponInfo) {
        const int32 slot = At<int8>(ped, 0x8DC);
        weaponInfo = ExtGetWeaponInfo(
            At<int32>(ped, slot * 0x20 + 0x730),
            ExtGetWeaponSkill(ped));
    }

    int32 command;
    bool finish;
    const int32 slot = At<int8>(ped, 0x8DC);
    const int32 weaponState = At<int32>(ped, slot * 0x20 + 0x734);
    if (weaponState == 2 && (At<uint8>(weaponInfo, 0x19) & 0x10)) {
        // Reloading overrides the firing-task switch.
        command = 4;
        finish = false;
    } else {
        switch (m_nFiringTask) {
        case 0:
            command = 1;
            finish = false;
            break;
        case 1:
        case 2:
            command = m_nNextAttackTime == 0 ? 4 : 1;
            finish = m_nFiringTask == 1 &&
                     m_nNextAttackTime != 0;
            break;
        case 3:
            finish = false;
            if (timerMs >= m_nNextAttackTime) {
                m_nNextAttackTime = 0xFFFFFFFFu;
                int16 burst = At<int16>(weaponInfo, 0x20);
                m_nBurstLength = burst;
                const uint8 accuracy = At<uint8>(ped, 0x8DD);
                if (burst >= 2 && accuracy <= 99) {
                    // min(burst, 2*accuracy/15); the divide
                    // is the umull sequence at 0x5E0CAC,
                    // exact for accuracy 0..99 (TERAMATI).
                    const int32 scaled = (2 * accuracy) / 15;
                    const int32 capped =
                        scaled > burst ? burst : scaled;
                    m_nBurstLength = static_cast<int16>(capped);
                    const int32 roll = static_cast<int32>(
                        2.0f * (static_cast<float>(
                                    std::rand() & 0xFFFF) *
                                1.52587890625e-05f));
                    if (capped > roll) {
                        const int32 roll2 = static_cast<int32>(
                            2.0f *
                            (static_cast<float>(
                                 std::rand() & 0xFFFF) *
                             1.52587890625e-05f));
                        burst = static_cast<int16>(
                            m_nBurstLength - roll2);
                    } else {
                        burst = 1;
                    }
                    m_nBurstLength = burst;
                }
                if (hasUseGun)
                    useGun->m_nBurstLength = burst;
                command = 3;
            } else {
                if (hasUseGun && m_nNextAttackTime == 0xFFFFFFFFu &&
                    useGun->m_nLastCommand != 3)
                    m_nNextAttackTime = 0;
                command = 1;
            }
            break;
        case 4:
            if (hasUseGun && useGun->m_nLastCommand == 4) {
                command = 6;
                m_nFiringTask = 6;
            } else {
                command = 3;
            }
            finish = false;
            break;
        case 5:
            command = 3;
            finish = false;
            break;
        case 6:
            command = 6;
            finish = true;
            break;
        default:
            command = 0;
            finish = false;
            break;
        }
    }

    if (m_nDuration >= 0) {
        const uint32 delta = static_cast<uint32>(
            timerTimeStep / 50.0f * 1000.0f);
        m_nDuration -= static_cast<int32>(delta);
        if (m_nDuration < 0)
            m_nDuration = 0;
    }
    finish = finish || m_nDuration == 0;

    if (finish) {
        if (!useGun) {
            m_bIsFinished = true;
            StopDuck(ped);
            return true;
        }
        if (m_nFiringTask == 6 && useGun->m_bIsFinished) {
            m_bIsFinished = true;
            StopDuck(ped);
            return true;
        }
        if (useGun->m_bFiredGun &&
            (useGun->m_nLastCommand & ~1) != 2) {
            useGun->m_nCountDownFrames = 2;
            useGun->m_bFiredGun = false;
            m_bIsFinished = true;
            StopDuck(ped);
            return true;
        }
        if (m_bIsFinished) {
            StopDuck(ped);
            return true;
        }
        if (hasUseGun && m_nDuration == 0) {
            m_nFiringTask = 6;
            RetargetUseGun(useGun, ped, m_pTargetEntity);
            if (useGun->m_nNextCommand <= 5)
                useGun->m_nNextCommand = 6;
        }
    }

    if (m_nNextAttackTime == 0) {
        m_nNextAttackTime = DEFAULT_GUN_ATTACK_PERIOD;
        if (At<int32>(weaponInfo, 0) == 2)
            m_nNextAttackTime <<= 1;
        const float period =
            static_cast<float>(m_nNextAttackTime);
        const float roll = static_cast<float>(std::rand()) *
                           4.656612873077393e-10f;
        const float scaled =
            (roll * 0.5f + 0.75f) * period /
            (m_fAttackFreq *
             static_cast<float>(At<uint8>(ped, 0x8DD)) / 25.0f);
        m_nNextAttackTime =
            timerMs + static_cast<uint32>(scaled);
    }

    bool moveControl;
    if (command == 3 &&
        CTaskSimpleUseGun::RequirePistolWhip(ped,
                                             m_pTargetEntity)) {
        command = 5;
        moveControl = false;
    } else {
        // Flag-word gates (TERAMATI bits): both set, or
        // +0x584 bit26 clear with +0x58C bit16 set, force
        // command 1 with move control.
        const uint32 flagsA = At<uint32>(ped, 0x584);
        const uint32 flagsB = At<uint32>(ped, 0x58C);
        if (((~flagsA & 0x4000000u) | (~flagsB & 0x40000u)) ==
                0 ||
            ((flagsA & 0x4000000u) | (~flagsB & 0x10000u)) == 0) {
            command = 1;
            moveControl = true;
        } else {
            moveControl = false;
        }
    }

    if (hasUseGun) {
        RetargetUseGun(useGun, ped, m_pTargetEntity);
        if (useGun->m_nNextCommand < command)
            useGun->m_nNextCommand = static_cast<int8>(command);
    }

    const CVector* targetPos;
    if (m_pTargetEntity) {
        targetPos = &EntityPos(m_pTargetEntity);
    } else if (m_vecTargetPos.x == 0.0f &&
               m_vecTargetPos.y == 0.0f) {
        return false; // z is ignored (quirk, TERAMATI)
    } else {
        targetPos = &m_vecTargetPos;
    }
    const CVector& pedPos = EntityPos(ped);
    const float dx = targetPos->x - pedPos.x;
    const float dy = targetPos->y - pedPos.y;
    const float dz = targetPos->z - pedPos.z;
    At<float>(ped, 0x6C8) = std::atan2(-dx, dy);
    const float distSq = dy * dy + dx * dx + dz * dz;

    bool feedMove = false;
    if (hasUseGun) {
        if (distSq >= 6.0f) {
            feedMove = moveControl;
        } else if (useGun->m_nLastCommand == 3) {
            feedMove = moveControl ||
                       (At<uint8>(weaponInfo, 0x18) & 0x20) != 0;
        } else {
            feedMove = true;
        }
    }
    if (feedMove && !(At<uint8>(ped, 0x586) & 0x20)) {
        // Move command eases toward (0, 1) by
        // ms_fTimeStep * 0.07 per frame (TERAMATI).
        const float step = timerTimeStep * 0.07f;
        float& moveY = useGun->m_vecMoveCommand.y;
        const float diffY = 1.0f - moveY;
        if (diffY > step)
            moveY += step;
        else if (diffY < -step)
            moveY -= step;
        else
            moveY = 1.0f;
        float& moveX = useGun->m_vecMoveCommand.x;
        const float diffX = 0.0f - moveX;
        if (diffX > step)
            moveX += step;
        else if (diffX < -step)
            moveX -= step;
        else
            moveX = 0.0f;
        useGun->m_bMoveControl = true;
        return false;
    }

    if (!m_pTargetEntity)
        return false;
    if (At<uint8>(ped, 0x591) & 0x2)
        return false;
    const float range = At<float>(weaponInfo, 0x8);
    if (distSq <= range * range)
        return false;
    m_nDuration = 0;
    return false;
}

void Self::Serialize() {
    // GetTaskType goes through the vtable and is re-checked
    // against 1020 (TERAMATI).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1020) {
        ExtClassSerializeError(1020, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
    } else {
        const int32 type = At<uint8>(m_pTargetEntity, 0x5A) & 7;
        SaveValue<int32>(type);
        if (type == 2)
            SaveValue<int32>(ExtGetPoolVehicleRef(m_pTargetEntity));
        else if (type == 3)
            SaveValue<int32>(ExtGetPoolPedRef(m_pTargetEntity));
        // Other types save no ref (quirk, TERAMATI).
    }
    SaveValue<CVector>(m_vecTargetPos);
    SaveValue<CVector>(m_vecMoveTarget);
}

CTask* Self::CreateTask() {
    const int32 type = LoadValue<int32>();
    CEntity* entity = nullptr;
    if (type == 2) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = static_cast<CEntity*>(ExtPoolsGetVehicle(ref));
    } else if (type == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = static_cast<CEntity*>(ExtPoolsGetPed(ref));
    }
    const CVector targetPos = LoadValue<CVector>();
    const CVector moveTarget = LoadValue<CVector>();
    return new Self(entity, &targetPos, &moveTarget, 1, 1, -1);
}
