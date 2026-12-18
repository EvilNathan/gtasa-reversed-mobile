#include "TaskGangHassleVehicle.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

#include "../Core/General.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexLeaveCar.h"
#include "TaskComplexPlayHandSignalAnim.h"
#include "TaskComplexSmartFleeEntity.h"
#include "TaskComplexTrackEntity.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/vehicle field
// offsets: entity +0x14 heading float (when no matrix), +0x18
// matrix ptr (right +0x00, forward +0x10, position +0x30),
// +0x20 clump, +0x32 int16 model index, vehicle +0x68 velocity,
// +0xB0 float scaled by 0.02 for the turn force (name BELUM
// TERBUKTI), +0x198 audio entity, +0x5A0 driver ptr, +0x634
// float compared against 250 and saved/restored around
// FightHitCar (health, INFERENSI); ped +0x538 intelligence ptr
// (task manager +0x08), +0x550 int <= 5 gate (name BELUM
// TERBUKTI), +0x584 flag qword bit8, +0x585 byte bit0, +0x6C8
// target-heading float store, +0x708 vehicle ptr. Model info
// +0x30 col-model ptr whose +0x00/+0x0C are the bound min/max
// vectors (INFERENSI). CAnimBlock stride 0x20, byte +0x10 == 1
// means loaded (INFERENSI). CWorld::Players stride 0x1D8, ped
// ptr +0x00. Anim association floats +0x38/+0x40 gate the
// FightHitCar path (names BELUM TERBUKTI). Track-entity subtask
// float +0x60 is its distance-to-target squared (from its
// reversed header).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");

void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsVisible(void* entity) asm("_ZN7CEntity9IsVisibleEv");
void* ExtGetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
int32 ExtGetSpareHasslePosId(void* vehicle)
    asm("_ZN8CVehicle19GetSpareHasslePosIdEv");
void ExtSetHasslePosId(void* vehicle, int32 id, bool flag)
    asm("_ZN8CVehicle14SetHasslePosIdEib");
void ExtDropHeldEntity(void* ped, uint8 flag)
    asm("_ZN4CPed30DropEntityThatThisPedIsHoldingEh");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
uint8 ExtIsPlayingHandSignal(void* ped)
    asm("_ZN4CPed19IsPlayingHandSignalEv");

int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
bool ExtStreamingIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

uint8 ExtIkIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtIkLookAt(void* ik, const char* name, void* ped, void* entity,
                 int32 duration, int32 priority, void* offset,
                 uint16 flag, float blend, int32 a, int32 b,
                 uint8 c)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");

void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtShakeFistCtor(void* self) asm("_ZN20CTaskSimpleShakeFistC1Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim, float blend,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");

void ExtApplyTurnForce(void* physical, CVector force, CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
void ExtFightCtor(void* self, void* target, int32 command,
                  uint32 idlePeriod)
    asm("_ZN16CTaskSimpleFightC1EP7CEntityij");
void ExtFightDtor(void* self) asm("_ZN16CTaskSimpleFightD1Ev");
void ExtFightSetUpCol(void* self, float radius)
    asm("_ZN16CTaskSimpleFight13FightSetUpColEf");
void ExtFightHitCar(void* self, void* ped, void* vehicle, void* pos,
                    void* hitPos, int16 piece, uint8 surface)
    asm("_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh");
void ExtMatrixCopyCtor(void* self, const void* other)
    asm("_ZN7CMatrixC1ERKS_");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");
int32 ExtProcessColModels(const void* matrixA, void* modelA,
                          const void* matrixB, void* modelB,
                          void* colPoints, void* colPoints2,
                          float* a, bool b)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
void ExtAddAudioEvent(void* audioEntity, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char tempColPts[] asm("_ZN6CWorld13m_aTempColPtsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ikChainMan[] asm("g_ikChainMan");
extern char strikeColModel[]
    asm("_ZN16CTaskSimpleFight17m_sStrikeColModelE");
extern int32 fleeTime
    asm("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE");
extern int32 fleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
extern float fleeChangeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtHasslePed[] asm("_ZTV18CTaskGangHasslePed")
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

// (rand() & 0xFFFF) * 2^-16, TERAMATI at every call site.
float Rand01() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           (1.0f / 65536.0f);
}

void* TaskManager(const void* ped) {
    return static_cast<uint8*>(At<void*>(ped, 0x538)) + 0x8;
}

float PedHeading(const void* ped) {
    void* matrix = At<void*>(ped, 0x18);
    if (matrix)
        return std::atan2(-At<float>(matrix, 0x10),
                          At<float>(matrix, 0x14));
    return At<float>(ped, 0x14);
}

void Say(void* ped, uint16 phrase) {
    ExtPedSay(ped, phrase, 0, 1.0f, 0, 0, 0);
}

// Inline CTaskGangHasslePed construction (size 0x40, ctor
// (CPed*, int, int, int) at 0x62D1E0 inlined here): +0x18 ped
// (registered when non-null), +0x20 int, +0x24 12000, +0x28
// 20000, +0x2C byte 0, timer +0x30 zeroed. Field names BELUM
// TERBUKTI.
CTask* MakeHasslePed(void* driver, int32 a) {
    void* task = ExtTaskNew(0x40);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtHasslePed + 0x10;
    At<int64>(task, 0x30) = 0;
    At<int16>(task, 0x38) = 0;
    At<void*>(task, 0x18) = driver;
    At<int32>(task, 0x20) = a;
    At<int32>(task, 0x24) = 12000;
    At<int32>(task, 0x28) = 20000;
    At<uint8>(task, 0x2C) = 0;
    if (driver)
        ExtRegisterReference(driver, &At<void*>(task, 0x18));
    return static_cast<CTask*>(task);
}

} // namespace

CTaskGangHassleVehicle::CTaskGangHassleVehicle(CVehicle* vehicle,
                                               int32 /*posId*/,
                                               uint8 beAggressive,
                                               float targetRadius,
                                               float bbOffset) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_pDriver = nullptr;
    m_pVehicle = vehicle;
    m_posId = -1;
    m_beAggressive = beAggressive;
    m_targetRadius = targetRadius;
    m_bbOffset = bbOffset;
    m_animsReferenced = 0;
    if (m_pVehicle)
        ExtRegisterReference(m_pVehicle,
                             reinterpret_cast<void**>(&m_pVehicle));
}

CTaskGangHassleVehicle::~CTaskGangHassleVehicle() {
    if (m_pVehicle) {
        if (m_posId >= 0) {
            ExtSetHasslePosId(m_pVehicle, m_posId, false);
            // m_pVehicle is reloaded after the call; cleanup is
            // skipped if the call cleared it (TERAMATI).
            if (m_pVehicle)
                ExtCleanUpOldReference(
                    m_pVehicle,
                    reinterpret_cast<void**>(&m_pVehicle));
        } else {
            ExtCleanUpOldReference(
                m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
        }
    }
    if (m_pDriver)
        ExtCleanUpOldReference(m_pDriver,
                               reinterpret_cast<void**>(&m_pDriver));
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
}

CTask* CTaskGangHassleVehicle::Clone() const {
    return new CTaskGangHassleVehicle(m_pVehicle, m_posId,
                                      m_beAggressive, m_targetRadius,
                                      m_bbOffset);
}

int32 CTaskGangHassleVehicle::GetTaskType() const { return 1205; }

CTask* CTaskGangHassleVehicle::CreateNextSubTask(CPed* /*ped*/) {
    if (!m_pVehicle)
        return nullptr;
    if (m_pSubTask && m_pSubTask->GetTaskType() == 911)
        return nullptr;
    if (!(At<float>(m_pVehicle, 0x634) >= 250.0f))
        return new CTaskComplexSmartFleeEntity(
            reinterpret_cast<CEntity*>(m_pVehicle), false, 30.0f,
            fleeTime, fleeCheckPeriod, fleeChangeThreshold);
    if (m_pSubTask) {
        if (m_pSubTask->GetTaskType() == 1212)
            return nullptr;
        if (m_pSubTask && m_pSubTask->GetTaskType() == 925)
            return nullptr;
    }
    return new CTaskComplexTrackEntity(
        reinterpret_cast<CEntity*>(m_pVehicle), m_entityOffset, 1,
        -1, 10.0f, 40.0f, 1);
}

void CTaskGangHassleVehicle::CalcTargetOffset() {
    m_entityOffset.x = 0.0f;
    m_entityOffset.y = 0.0f;
    m_entityOffset.z = 0.0f;
    if (static_cast<uint32>(m_posId) > 5)
        return;
    void* modelInfo =
        modelInfoPtrs[At<int16>(m_pVehicle, 0x32)];
    void* bound = At<void*>(modelInfo, 0x30);
    const float minX = At<float>(bound, 0x0);
    const float minY = At<float>(bound, 0x4);
    const float maxX = At<float>(bound, 0xC);
    const float maxY = At<float>(bound, 0x10);
    // The +0.0f additions are in the original (TERAMATI).
    switch (m_posId) {
    case 0:
        m_entityOffset.x = (minX - m_bbOffset) + 0.0f;
        m_entityOffset.y = maxY * 0.5f + 0.0f;
        break;
    case 1:
        m_entityOffset.x = (maxX + m_bbOffset) + 0.0f;
        m_entityOffset.y = maxY * 0.5f + 0.0f;
        break;
    case 2:
        m_entityOffset.x = (minX - m_bbOffset) + 0.0f;
        m_entityOffset.y = minY * 0.5f + 0.0f;
        break;
    case 3:
        m_entityOffset.x = (maxX + m_bbOffset) + 0.0f;
        m_entityOffset.y = minY * 0.5f + 0.0f;
        break;
    case 4:
        m_entityOffset.y = (minY - m_bbOffset) + 0.0f;
        break;
    case 5:
        m_entityOffset.y = (maxY + m_bbOffset) + 0.0f;
        break;
    }
}

CTask* CTaskGangHassleVehicle::CreateFirstSubTask(CPed* ped) {
    if (!m_pVehicle)
        return nullptr;
    // Previous driver reference is overwritten without cleanup
    // (quirk, TERAMATI).
    m_pDriver = At<CPed*>(m_pVehicle, 0x5A0);
    if (m_pDriver)
        ExtRegisterReference(m_pDriver,
                             reinterpret_cast<void**>(&m_pDriver));
    void* modelInfo =
        modelInfoPtrs[At<int16>(m_pVehicle, 0x32)];
    void* bound = At<void*>(modelInfo, 0x30);
    if (At<float>(bound, 0xC) - At<float>(bound, 0x0) > 4.0f)
        return nullptr;
    if (At<float>(bound, 0x10) - At<float>(bound, 0x4) > 8.0f)
        return nullptr;
    m_posId = ExtGetSpareHasslePosId(m_pVehicle);
    if (m_posId == -1)
        return nullptr;
    ExtSetHasslePosId(m_pVehicle, m_posId, true);
    CalcTargetOffset();
    m_state = 0;
    ExtDropHeldEntity(ped, 1);
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration =
        static_cast<int32>(Rand01() * 100000.0f) + 150000;
    m_timer.m_bIsActive = 1;
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708))
        return new CTaskComplexLeaveCar(
            At<CVehicle*>(ped, 0x708), 0, 0, true, false);
    return CreateNextSubTask(ped);
}

float CTaskGangHassleVehicle::GetTargetHeading(CPed* /*ped*/) {
    void* matrix = At<void*>(m_pVehicle, 0x18);
    float x = At<float>(matrix, 0x0);
    float y = At<float>(matrix, 0x4);
    switch (m_posId) {
    case 1:
    case 3:
        x = -x;
        y = -y;
        break;
    case 4:
        x = At<float>(matrix, 0x10);
        y = At<float>(matrix, 0x14);
        break;
    case 5:
        x = -At<float>(matrix, 0x10);
        y = -At<float>(matrix, 0x14);
        break;
    default:
        break;
    }
    return CGeneral::LimitRadianAngle(
        CGeneral::GetRadianAngleBetweenPoints(x, y, 0.0f, 0.0f));
}

CTask* CTaskGangHassleVehicle::ControlSubTask(CPed* ped) {
    if (m_pSubTask && m_pSubTask->GetTaskType() != 1000 &&
        !m_pVehicle) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return nullptr;
        return m_pSubTask;
    }

    // "gangs" anim block referencing (ShouldLoadGangAnims
    // inlined, TERAMATI).
    bool shouldLoad;
    void* playerPed = At<void*>(worldPlayers, playerInFocus * 0x1D8);
    void* playerVehicle = At<void*>(playerPed, 0x708);
    if (playerVehicle && (At<uint64>(playerPed, 0x584) & 0x100)) {
        const float* vel = reinterpret_cast<const float*>(
            static_cast<const uint8*>(playerVehicle) + 0x68);
        float speedSq = vel[1] * vel[1];
        speedSq = vel[0] * vel[0] + speedSq;
        speedSq = vel[2] * vel[2] + speedSq;
        shouldLoad =
            speedSq <= 0.04f ? !ExtStreamingIsVeryBusy() : false;
    } else {
        shouldLoad = !ExtStreamingIsVeryBusy();
    }
    if (m_animsReferenced) {
        if (!shouldLoad) {
            ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
            m_animsReferenced = 0;
        }
    } else if (shouldLoad) {
        int32 block = ExtGetAnimBlockIndex("gangs");
        if (At<uint8>(animBlocks, block * 0x20 + 0x10) != 1) {
            ExtRequestModel(block + 25575, 8);
        } else {
            ExtAddAnimBlockRef(block);
            m_animsReferenced = 1;
        }
    }

    // Timer out + aggressive: attack the driver. The subtask
    // dereference has no null check (quirk, TERAMATI).
    if (m_timer.m_bIsActive) {
        int32 start = m_timer.m_iStartTime;
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            start = timeInMilliseconds;
            m_timer.m_iStartTime = start;
        }
        if (static_cast<uint32>(m_timer.m_iDuration + start) <=
                static_cast<uint32>(timeInMilliseconds) &&
            m_beAggressive) {
            if (m_pSubTask->GetTaskType() == 1000)
                return m_pSubTask;
            return new CTaskComplexKillPedOnFoot(m_pDriver, -1, 0, 0,
                                                 0, 1);
        }
    }

    // Driver gone but remembered: hassle the driver instead.
    if (m_pVehicle && !At<void*>(m_pVehicle, 0x5A0) && m_pDriver &&
        m_pSubTask->GetTaskType() != 1212 &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
        m_state = 3;
        return MakeHasslePed(m_pDriver, m_beAggressive ? 2 : 1);
    }

    float distSq;
    if (m_pSubTask->GetTaskType() != 925) {
        ExtIsVisible(ped);
        distSq = 100.0f;
    } else {
        distSq = At<float>(m_pSubTask, 0x60);
        if (ExtIsVisible(ped) && !(distSq >= 4.0f) &&
            !(ExtIkIsLooking(ikChainMan, ped) & 0xFF) &&
            static_cast<int32>(Rand01() * 100.0f) >= 61) {
            int32 duration = static_cast<int32>(static_cast<float>(
                static_cast<int32>(Rand01() * 2000.0f) + 1000));
            void* driver = At<void*>(m_pVehicle, 0x5A0);
            if (driver)
                ExtIkLookAt(ikChainMan, "TaskHassleVehicle", ped,
                            driver, duration, 5, nullptr, 1, 0.15f,
                            500, 3, 0);
        }
    }
    if (!m_pSubTask)
        return m_pSubTask;
    if (m_pSubTask->GetTaskType() != 925 &&
        m_pSubTask->GetTaskType() != 906)
        return m_pSubTask;

    if (!(At<float>(m_pVehicle, 0x634) >= 250.0f) &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return CreateNextSubTask(ped);

    const float radiusSq = m_targetRadius * m_targetRadius;
    switch (m_state) {
    case 0: { // HVS_TRACKING_VEHICLE
        if (!ExtGetTaskSecondary(TaskManager(ped), 4) &&
            static_cast<int32>(Rand01() * 100.0f) >= 61) {
            void* task = ExtTaskNew(0x20);
            ExtShakeFistCtor(task);
            ExtSetTaskSecondary(TaskManager(ped), task, 4);
        }
        if (!(distSq > radiusSq))
            m_state = 1;
        Say(ped, 257);
        return m_pSubTask;
    }
    case 1: { // HVS_ALIGNING_TO_VEHICLE
        float targetHeading = GetTargetHeading(ped);
        At<float>(ped, 0x6C8) = targetHeading;
        float heading = PedHeading(ped);
        if (m_pSubTask->GetTaskType() != 925)
            return m_pSubTask;
        if (!(distSq <= radiusSq)) {
            m_state = 0;
            return m_pSubTask;
        }
        if (!(std::fabs(heading - targetHeading) >= 0.05f))
            m_state = 2;
        return m_pSubTask;
    }
    case 2: { // HVS_HASSLING_VEHICLE
        if (m_pSubTask->GetTaskType() == 925 &&
            !(distSq <= radiusSq + 0.05f))
            m_state = 0;
        float targetHeading = GetTargetHeading(ped);
        if (!(std::fabs(PedHeading(ped) - targetHeading) < 0.1f))
            m_state = 1;
        switch (static_cast<int32>(Rand01() * 3.0f)) {
        case 0:
            Say(ped, 254);
            break;
        case 1:
            Say(ped, 255);
            break;
        case 2:
            Say(ped, 256);
            break;
        default:
            break;
        }
        if (!m_animsReferenced)
            return m_pSubTask;
        if (At<int32>(ped, 0x550) > 5)
            return m_pSubTask;
        if (!ExtGetTaskSecondary(TaskManager(ped), 4)) {
            int32 roll = static_cast<int32>(Rand01() * 200.0f);
            void* task = nullptr;
            if (roll >= 101) {
                int32 anim = roll >= 167 ? 296 : roll >= 134 ? 297
                                                             : 298;
                task = ExtTaskNew(0x30);
                ExtRunAnimCtor(task, 52, anim, 4.0f, false);
            } else if (roll >= 71) {
                // fcvtzs with 3 fraction bits: trunc(rand01 * 8).
                int32 anim =
                    static_cast<int32>(Rand01() * 8.0f) + 279;
                task = ExtTaskNew(0x30);
                ExtRunAnimCtor(task, 52, anim, 4.0f, false);
            } else if (roll >= 61) {
                if (ExtIsPlayingHandSignal(ped) & 0xFF)
                    return m_pSubTask;
                task = new CTaskComplexPlayHandSignalAnim(
                    static_cast<AnimationId>(-1), 4.0f);
            } else if (roll >= 41) {
                m_state = 0;
                return m_pSubTask;
            } else {
                return m_pSubTask;
            }
            ExtSetTaskSecondary(TaskManager(ped), task, 4);
            return m_pSubTask;
        }
        if (!(distSq <= radiusSq))
            m_pSubTask->MakeAbortable(ped, 1, nullptr);
        void* assoc = ExtGetAssociation(At<void*>(ped, 0x20), 296);
        float threshold = 0.5f;
        if (!assoc) {
            assoc = ExtGetAssociation(At<void*>(ped, 0x20), 297);
            if (assoc) {
                threshold = 0.7f;
            } else {
                assoc = ExtGetAssociation(At<void*>(ped, 0x20), 298);
                if (!assoc)
                    return m_pSubTask;
            }
        }
        if (At<float>(assoc, 0x38) <= threshold)
            return m_pSubTask;
        if (At<float>(assoc, 0x38) - At<float>(assoc, 0x40) >
            threshold)
            return m_pSubTask;

        // Hit the vehicle: turn force along the hassle
        // direction, then a stack fight task for the collision.
        void* vehicleMatrix = At<void*>(m_pVehicle, 0x18);
        float dirX = 0.0f, dirY = 0.0f, dirZ = 0.0f; // original leaves unset for posId > 5 (unreachable quirk)
        switch (m_posId) {
        case 0:
        case 2:
            dirX = -At<float>(vehicleMatrix, 0x0);
            dirY = -At<float>(vehicleMatrix, 0x4);
            dirZ = -At<float>(vehicleMatrix, 0x8);
            break;
        case 1:
        case 3:
            dirX = At<float>(vehicleMatrix, 0x0);
            dirY = At<float>(vehicleMatrix, 0x4);
            dirZ = At<float>(vehicleMatrix, 0x8);
            break;
        case 4:
            dirX = -At<float>(vehicleMatrix, 0x10);
            dirY = -At<float>(vehicleMatrix, 0x14);
            dirZ = -At<float>(vehicleMatrix, 0x18);
            break;
        case 5:
            dirX = At<float>(vehicleMatrix, 0x10);
            dirY = At<float>(vehicleMatrix, 0x14);
            dirZ = At<float>(vehicleMatrix, 0x18);
            break;
        default:
            break;
        }
        ExtApplyTurnForce(
            m_pVehicle,
            CVector(0.0f, 0.0f, At<float>(m_pVehicle, 0xB0) * 0.02f),
            CVector(dirX, dirY, dirZ));
        alignas(8) char fight[0x40];
        alignas(8) char matrix[0x50];
        int32 savedHealth = At<int32>(m_pVehicle, 0x634);
        ExtFightCtor(fight, m_pVehicle, 11, 20000);
        void* pedMatrix = At<void*>(ped, 0x18);
        ExtMatrixCopyCtor(matrix, pedMatrix);
        At<float>(matrix, 0x30) += At<float>(pedMatrix, 0x10);
        At<float>(matrix, 0x34) += At<float>(pedMatrix, 0x14);
        At<float>(matrix, 0x38) += At<float>(pedMatrix, 0x18);
        ExtFightSetUpCol(fight, 0.5f);
        At<int16>(fight, 0x38) = 0x104;
        At<uint8>(fight, 0x3B) = 11;
        void* colModel = ExtGetColModel(m_pVehicle);
        if (ExtProcessColModels(matrix, strikeColModel,
                                vehicleMatrix, colModel, tempColPts,
                                nullptr, nullptr, false) >= 1)
            ExtFightHitCar(fight, ped, m_pVehicle, tempColPts,
                           tempColPts + 0x10,
                           static_cast<int16>(
                               At<uint8>(tempColPts, 0x24)),
                           At<uint8>(tempColPts, 0x23));
        At<int32>(m_pVehicle, 0x634) = savedHealth;
        ExtAddAudioEvent(reinterpret_cast<uint8*>(m_pVehicle) + 0x198,
                         108, 0.0f);
        ExtMatrixDtor(matrix);
        ExtFightDtor(fight);
        return m_pSubTask;
    }
    default:
        return m_pSubTask;
    }
}
