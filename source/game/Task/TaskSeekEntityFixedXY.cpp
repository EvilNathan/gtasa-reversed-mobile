#include "TaskSeekEntityFixedXY.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The FixedPos and
// XYOffset instantiations are instruction-identical except
// for the calculator vtable/ComputeEntitySeekPos callee, the
// Serialize seek type (7 vs 3) and the CreateSubTask callee
// (TERAMATI by diffing the two bodies), so one template body
// serves both.
//
// Raw field offsets: entity/ped +0x08 position (when no
// matrix), +0x18 matrix ptr (position at matrix+0x30), +0x30
// RandomSeed (uint16, ped), +0x5A CEntityInfo byte (nType
// low 3 bits: 2 vehicle, 3 ped, 4 object), entity +0x65
// flag byte bit0 (name BELUM TERBUKTI; set skips the shared-
// vehicle attach path in ControlSubTask), ped +0x150
// m_pAttachToEntity, ped +0x540 m_pPlayerData (m_PlayerGroup
// at +0x4C), ped +0x550 m_eMoveState, ped +0x585 ped-flags
// byte bit0 (bInVehicle, INFERENSI), ped +0x6D8
// m_pGroundPhysical, ped +0x6F8 m_pEntityStandingOn, ped
// +0x708 m_pMyVehicle, ped +0x730 weapon slots (0x20 stride,
// weapon type int32 at slot start), ped +0x8DC
// m_nCurrentWeapon (int8), vehicle +0x734 m_baseVehicleType
// (5 = boat, INFERENSI). Subtask fields: 903 go-to target
// vector +0x1C, radius +0x28, slow-down +0x2C, flags byte
// +0x30 (bit2 set on target update, bit3 = tracking, bit4
// blocks the 903->906 switch); 719 m_iTime +0x74, timer
// +0x78; 922's drive-to-point target vector +0x34
// (INFERENSI from the writes); LeaveAnyCar m_iDelayTime
// +0x18, sensible-leave halfword +0x1C.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void ExtTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* utility,
                     bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtGoToPointAndStandStillCtor(void* self, int32 moveState,
                                   const CVector& point,
                                   float radius, float slowDown,
                                   bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
void ExtFollowNodeRouteCtor(void* self, int32 moveState,
                            const CVector& target, float radius,
                            float slowDown, float threshold,
                            bool keepNodes, int32 time,
                            bool useBlending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
void ExtFollowNodeRouteSetTarget(void* self, const void* ped,
                                 const CVector& target,
                                 float radius, float slowDown,
                                 float threshold, bool force)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPed"
        "RK7CVectorfffb");
void ExtDriveToPointCtor(void* self, void* vehicle,
                         const CVector& point, float a, int32 b,
                         int32 c, float radius, int32 d)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVector"
        "fiifi");
void ExtSetMoveState(void* ped, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
bool ExtAreInSameGroup(const void* ped, const void* other)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void ExtDettachPedFromEntity(void* ped)
    asm("_ZN4CPed20DettachPedFromEntityEv");
bool ExtFindZCoorForPed(CVector* point)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void ExtInvertMatrix(const void* matrix, void* out)
    asm("_Z6InvertRK7CMatrixRS_");
void ExtMatrixDtor(void* matrix) asm("_ZN7CMatrixD1Ev");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtAttachPedToEntity(void* ped, void* entity, CVector offset,
                          uint16 angle, float distance,
                          int32 weaponType)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
bool ExtGroupIsMember(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
void ExtPedSay(void* ped, uint16 event, uint32 delay, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtPoolsGetPedRef(void* ped) asm("_ZN6CPools9GetPedRefEP4CPed");
int32 ExtPoolsGetVehicleRef(void* vehicle)
    asm("_ZN6CPools13GetVehicleRefEP8CVehicle");
int32 ExtPoolsGetObjectRef(void* object)
    asm("_ZN6CPools12GetObjectRefEP7CObject");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern char pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed")
    __attribute__((weak));
extern char vtLeaveAnyCar[] asm("_ZTV23CTaskComplexLeaveAnyCar")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

int32 EntityType(const void* entity) {
    return At<uint8>(entity, 0x5A) & 0x7;
}

// 2D squared distance, ped minus seek pos (z ignored,
// TERAMATI); original fmadd order with a trailing + 0.0.
float DistSq2D(const CVector& pedPos, const CVector& seekPos) {
    const float dx = pedPos.x - seekPos.x;
    const float dy = pedPos.y - seekPos.y;
    return std::fma(dx, dx, dy * dy) + 0.0f;
}

// Inlined CTaskTimer::Start (TERAMATI): m_bIsStopped is not
// cleared (quirk), so a stopped timer resumes on the next
// out-of-time check with its full duration.
void TimerStart(CTaskTimer& timer, int32 duration) {
    timer.m_bIsActive = 1;
    timer.m_iStartTime = timerMs;
    timer.m_iDuration = duration;
}

// Inlined CTaskTimer::IsOutOfTime (TERAMATI): a stopped
// timer resumes from now; the deadline compare is unsigned.
bool TimerOutOfTime(CTaskTimer& timer) {
    if (!timer.m_bIsActive)
        return false;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = timerMs;
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <=
           static_cast<uint32>(timerMs);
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

CTask* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return static_cast<CTask*>(task);
}
CTask* MakeTired(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtTiredCtor(task, time);
    return static_cast<CTask*>(task);
}
CTask* MakeLeaveCar(CPed* ped) {
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                    false);
    return static_cast<CTask*>(task);
}
// Inline CTaskSimpleCarDriveTimed construction (size 0x88,
// TERAMATI): base C2 ctor with (vehicle, nullptr, false),
// then vtable, m_iTime and a zeroed timer (pad bytes
// untouched, quirk).
CTask* MakeCarDriveTimed(CPed* ped) {
    void* task = ExtTaskNew(0x88);
    ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr, false);
    At<void*>(task, 0) = vtCarDriveTimed + 0x10;
    At<int32>(task, 0x74) = 2000;
    At<uint64>(task, 0x78) = 0;
    At<uint16>(task, 0x80) = 0;
    return static_cast<CTask*>(task);
}
// Inline CTaskComplexLeaveAnyCar construction (size 0x20,
// TERAMATI): delay 0, sensible-leave halfword 1 (bytes
// 0x1E..0x1F stay garbage, quirk).
CTask* MakeLeaveAnyCar() {
    void* task = ExtTaskNew(0x20);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtLeaveAnyCar + 0x10;
    At<int32>(task, 0x18) = 0;
    At<int16>(task, 0x1C) = 1;
    return static_cast<CTask*>(task);
}
CTask* MakeTurnToFace(void* entity) {
    void* task = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(task, entity, headingChangeRateFrac,
                      headingTolerance);
    return static_cast<CTask*>(task);
}

} // namespace

template <typename T>
CTaskComplexSeekEntity<T>::~CTaskComplexSeekEntity() {
    if (m_pEntity)
        seek_entity_fixed_xy_detail::CleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::Clone() const {
    // Face-entity is forced on, achieved is cleared by the
    // ctor, and m_iMoveState is written twice (quirks,
    // TERAMATI store order).
    auto* task = new CTaskComplexSeekEntity<T>(
        m_pEntity, m_iMaxSeekTime, m_iPeriod, m_fTargetRadius,
        m_fSlowDownDistance, m_fFollowNodeThresholdHeightChange,
        m_bPlayTiredAnim, 1);
    task->SetEntitySeekPosCalculator(m_entitySeekPosCalculator);
    task->SetMoveState(m_iMoveState);
    task->SetTrackingEntity(m_bTrackingEntity != 0);
    task->SetGoToPointDistance(m_fGoToPointDistance);
    task->SetMaximumMoveState(m_iMoveState);
    return task;
}

template <typename T>
int32 CTaskComplexSeekEntity<T>::GetTaskType() const {
    return 907;
}

template <typename T>
bool CTaskComplexSeekEntity<T>::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (priority == 0) {
        m_iMaxSeekTime = -1;
        TimerStart(m_seekTimer, -1);
    }
    // No null check on m_pSubTask (quirk, TERAMATI).
    const bool result =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (result)
        TimerStart(m_scanTimer, 0);
    return result;
}

template <typename T>
void CTaskComplexSeekEntity<T>::Serialize() {
    SaveValue<int32>(
        seek_entity_fixed_xy_detail::Traits<T>::kSeekType);
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 907) {
        // ClassSerializeError inlined: the third GetTaskType
        // call feeds a sprintf whose result is discarded
        // (quirk, TERAMATI; format string at 0x75C9F0).
        char error[128];
        std::sprintf(error,
                     "ERROR - class %d is not type %d serialize "
                     "is not this class expected",
                     GetTaskType(), 907);
        return;
    }
    if (!m_pEntity) {
        SaveValue<int32>(0);
        return;
    }
    const int32 entityType = EntityType(m_pEntity);
    SaveValue<int32>(entityType);
    // The original re-reads the type byte for the switch and
    // keeps a (here unreachable) null check before each pool
    // ref call; types other than 2/3/4 save no reference
    // (quirks, TERAMATI).
    switch (EntityType(m_pEntity)) {
    case 2: // vehicle
        SaveValue<int32>(m_pEntity
                             ? ExtPoolsGetVehicleRef(m_pEntity)
                             : -1);
        break;
    case 3: // ped
        SaveValue<int32>(
            m_pEntity ? ExtPoolsGetPedRef(m_pEntity) : -1);
        break;
    case 4: // object
        SaveValue<int32>(
            m_pEntity ? ExtPoolsGetObjectRef(m_pEntity) : -1);
        break;
    default:
        break;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateTask() {
    // The seek type was already consumed by the dispatching
    // caller; only the entity type/reference are in the
    // stream (TERAMATI). A type other than 2/3/4 loads no
    // reference and leaves the entity null (quirk).
    const int32 entityType = LoadValue<int32>();
    CEntity* entity = nullptr;
    if (entityType == 2 || entityType == 3 || entityType == 4) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            if (entityType == 2)
                entity = static_cast<CEntity*>(
                    ExtPoolsGetVehicle(ref));
            else if (entityType == 3)
                entity =
                    static_cast<CEntity*>(ExtPoolsGetPed(ref));
            else
                entity = static_cast<CEntity*>(
                    ExtPoolsGetObject(ref));
        }
    }
    // All other state rebuilds with the defaults (quirk).
    return new CTaskComplexSeekEntity<T>(entity);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateNextSubTask(CPed* ped) {
    if (!m_pEntity)
        return nullptr;
    switch (m_pSubTask->GetTaskType()) {
    case 203: // stand still
        if (At<void*>(ped, 0x150))
            return MakeStandStill(2000);
        return CreateFirstSubTask(ped);
    case 219: { // tired: run a stack stand-still, then finish
        alignas(8) char storage[0x28];
        ExtStandStillCtor(storage, -1, false, false, 8.0f);
        ExtStandStillProcessPed(storage, ped);
        ExtStandStillDtor(storage);
        return nullptr;
    }
    case 704: // leave car
        if (At<uint8>(ped, 0x585) & 1)
            return nullptr;
        return MakeCarDriveTimed(ped);
    case 719: // car drive timed
        return CreateFirstSubTask(ped);
    case 903: // go to point and stand still
    case 906: { // follow node route
        const CVector seekPos = ComputeSeekPos(ped);
        const float distSq = DistSq2D(EntityPos(ped), seekPos);
        if (distSq <= m_fTargetRadius * m_fTargetRadius) {
            m_bAchievedSeekEntity = 1;
            return CreateSubTask(
                m_bFaceEntityWhenDone ? 920 : 1302, ped);
        }
        if (m_fGoToPointDistance != 0.0f &&
            distSq <=
                m_fGoToPointDistance * m_fGoToPointDistance)
            return CreateSubTask(903, ped);
        return CreateSubTask(906, ped);
    }
    default:
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateFirstSubTask(CPed* ped) {
    TimerStart(m_scanTimer, m_iPeriod);
    if (m_iMaxSeekTime != -1)
        TimerStart(m_seekTimer, m_iMaxSeekTime);
    if (!m_pEntity)
        return MakeTired(1000);
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708))
        return MakeLeaveCar(ped);
    const CVector seekPos = ComputeSeekPos(ped);
    const float distSq = DistSq2D(EntityPos(ped), seekPos);
    if (distSq < m_fTargetRadius * m_fTargetRadius) {
        m_bAchievedSeekEntity = 1;
        ExtSetMoveState(ped, 1);
        return CreateSubTask(244, ped);
    }
    int32 type = 906;
    if (m_fGoToPointDistance != 0.0f &&
        !(distSq >
          m_fGoToPointDistance * m_fGoToPointDistance))
        type = 903;
    return CreateSubTask(type, ped);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateSubTask(int32 type,
                                                CPed* ped) const {
    switch (type) {
    case 203:
        return MakeStandStill(2000);
    case 219:
        return MakeTired(1000);
    case 244: { // sequence: [turn to face] + stand still
        void* sequence = ExtTaskNew(0x70);
        ExtSequenceCtor(sequence);
        if (m_bFaceEntityWhenDone)
            ExtSequenceAddTask(sequence,
                               MakeTurnToFace(m_pEntity));
        ExtSequenceAddTask(sequence, MakeStandStill(100));
        return static_cast<CTask*>(sequence);
    }
    case 704:
        return MakeLeaveCar(ped);
    case 719:
        return MakeCarDriveTimed(ped);
    case 903: {
        void* task = ExtTaskNew(0x38);
        const CVector seekPos = ComputeSeekPos(ped);
        ExtGoToPointAndStandStillCtor(
            task, m_iMoveState, seekPos, m_fTargetRadius,
            m_fSlowDownDistance, false, false);
        uint8& flags = At<uint8>(task, 0x30);
        flags = static_cast<uint8>((flags & ~0x8) |
                                   (m_bTrackingEntity << 3));
        return static_cast<CTask*>(task);
    }
    case 906: {
        void* task = ExtTaskNew(0x78);
        const CVector seekPos = ComputeSeekPos(ped);
        ExtFollowNodeRouteCtor(
            task, m_iMoveState, seekPos, m_fTargetRadius,
            m_fSlowDownDistance,
            m_fFollowNodeThresholdHeightChange, false, -1, true);
        return static_cast<CTask*>(task);
    }
    case 920:
        return MakeTurnToFace(m_pEntity);
    default: // including 1302 (finished)
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::ControlSubTask(CPed* ped) {
    CTask* result = m_pSubTask;

    // Same-group ped target: detach from / attach to the
    // shared vehicle instead of seeking (TERAMATI).
    if (m_pEntity && EntityType(m_pEntity) == 3 &&
        ExtAreInSameGroup(ped, m_pEntity)) {
        void* vehicle = nullptr;
        if (!(At<uint8>(m_pEntity, 0x65) & 1)) {
            // The vehicle both peds stand on / are grounded
            // on, ground physical first (TERAMATI order).
            const std::size_t offs[2] = {0x6D8, 0x6F8};
            for (std::size_t off : offs) {
                void* candidate = At<void*>(m_pEntity, off);
                if (candidate && EntityType(candidate) == 2 &&
                    (At<void*>(ped, 0x6D8) == candidate ||
                     At<void*>(ped, 0x6F8) == candidate)) {
                    vehicle = candidate;
                    break;
                }
            }
        }
        if (vehicle && At<int32>(vehicle, 0x734) != 5)
            vehicle = nullptr;
        if (!vehicle) {
            if (At<void*>(ped, 0x150))
                ExtDettachPedFromEntity(ped);
        } else if (!At<void*>(ped, 0x150) &&
                   m_pSubTask->GetTaskType() != 203 &&
                   m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            const CVector entityPos = EntityPos(m_pEntity);
            const CVector pedPos = EntityPos(ped);
            const CVector delta(entityPos.x - pedPos.x,
                                entityPos.y - pedPos.y,
                                entityPos.z - pedPos.z);
            CVector normalised = delta;
            normalised.Normalise();
            const CVector offset(
                std::fma(-normalised.x, 0.25f, delta.x),
                std::fma(-normalised.y, 0.25f, delta.y),
                std::fma(-normalised.z, 0.25f, delta.z));
            const CVector& entityPos2 = EntityPos(m_pEntity);
            CVector target(entityPos2.x - offset.x,
                           entityPos2.y - offset.y,
                           entityPos2.z - offset.z);
            CVector zTarget = target;
            if (ExtFindZCoorForPed(&zTarget))
                target = zTarget;
            const CVector& entityPos3 = EntityPos(m_pEntity);
            const CVector attachOffset(target.x - entityPos3.x,
                                       target.y - entityPos3.y,
                                       target.z - entityPos3.z);
            alignas(8) char matrixStorage[0x50];
            std::memset(matrixStorage + 0x40, 0, 12);
            ExtInvertMatrix(At<void*>(m_pEntity, 0x18),
                            matrixStorage);
            CVector localOffset;
            localOffset.FromMultiply3X3(
                *reinterpret_cast<const CMatrix*>(matrixStorage),
                attachOffset);
            const float angle = ExtLimitRadianAngle(
                ExtGetRadianAngleBetweenPoints(delta.x, delta.y,
                                               0.0f, 0.0f));
            const int32 weaponType = At<int32>(
                ped, 0x730 + At<int8>(ped, 0x8DC) * 0x20);
            ExtAttachPedToEntity(
                ped, m_pEntity, localOffset,
                static_cast<uint16>(static_cast<int32>(angle)),
                0.2f, weaponType);
            result = MakeStandStill(2000);
            ExtMatrixDtor(matrixStorage);
            return result;
        }
    }

    int32 type = m_pSubTask->GetTaskType();
    if (type != 906) {
        type = m_pSubTask->GetTaskType();
        if (type != 903)
            goto keepAndSay;
    }
    if (!m_pEntity) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            result = nullptr;
        return result;
    }
    if (TimerOutOfTime(m_seekTimer)) {
        if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
            goto keepAndSay;
        result = m_bPlayTiredAnim ? MakeTired(1000) : nullptr;
        goto sayCheck;
    }
    if (!TimerOutOfTime(m_scanTimer))
        goto keepAndSay;
    TimerStart(m_scanTimer, m_iPeriod);
    {
        const CVector seekPos = ComputeSeekPos(ped);
        const float distSq = DistSq2D(EntityPos(ped), seekPos);
        if (m_pSubTask->GetTaskType() == 906) {
            const float goTo = m_fGoToPointDistance;
            if (goTo == 0.0f ||
                distSq >= (goTo - 1.0f) * (goTo - 1.0f)) {
                ExtFollowNodeRouteSetTarget(
                    m_pSubTask, ped, seekPos, m_fTargetRadius,
                    m_fSlowDownDistance,
                    m_fFollowNodeThresholdHeightChange, false);
                goto keepAndSay;
            }
            if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
                goto keepAndSay;
            void* task = ExtTaskNew(0x38);
            const CVector seekPos2 = ComputeSeekPos(ped);
            ExtGoToPointAndStandStillCtor(
                task, m_iMoveState, seekPos2, m_fTargetRadius,
                m_fSlowDownDistance, false, false);
            uint8& flags = At<uint8>(task, 0x30);
            flags = static_cast<uint8>(
                (flags & ~0x8) | (m_bTrackingEntity << 3));
            return static_cast<CTask*>(task);
        }
        // Any non-906 subtask is treated as 903 here (quirk,
        // TERAMATI: the type is not rechecked).
        if (At<uint8>(m_pSubTask, 0x30) & 0x10)
            goto keepAndSay;
        const float goTo = m_fGoToPointDistance;
        if (goTo != 0.0f &&
            distSq > (goTo + 1.0f) * (goTo + 1.0f)) {
            if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
                goto keepAndSay;
            void* task = ExtTaskNew(0x78);
            const CVector seekPos2 = ComputeSeekPos(ped);
            ExtFollowNodeRouteCtor(
                task, m_iMoveState, seekPos2, m_fTargetRadius,
                m_fSlowDownDistance,
                m_fFollowNodeThresholdHeightChange, false, -1,
                true);
            return static_cast<CTask*>(task);
        }
        // Retarget the 903 in place when anything changed
        // (exact float compares; NaN counts as changed).
        if (At<float>(m_pSubTask, 0x1C) != seekPos.x ||
            At<float>(m_pSubTask, 0x20) != seekPos.y ||
            At<float>(m_pSubTask, 0x24) != seekPos.z ||
            At<float>(m_pSubTask, 0x2C) != m_fSlowDownDistance) {
            At<float>(m_pSubTask, 0x1C) = seekPos.x;
            At<float>(m_pSubTask, 0x20) = seekPos.y;
            At<float>(m_pSubTask, 0x24) = seekPos.z;
            At<float>(m_pSubTask, 0x28) = m_fTargetRadius;
            At<float>(m_pSubTask, 0x2C) = m_fSlowDownDistance;
            At<uint8>(m_pSubTask, 0x30) |= 0x4;
        }
    }

keepAndSay:
    result = m_pSubTask;
sayCheck:
    // Occasional speech when seeking the player as a group
    // member (TERAMATI conditions).
    if (m_pEntity && EntityType(m_pEntity) == 3 &&
        ExtIsPlayer(m_pEntity)) {
        void* player = ExtFindPlayerPed(-1);
        const int32 group =
            At<int32>(At<void*>(player, 0x540), 0x4C);
        const void* membership =
            pedGroups + group * 0x4A0 + 0x10;
        if (ExtGroupIsMember(membership, ped) &&
            static_cast<uint32>(At<int32>(ped, 0x550) - 5) <= 2 &&
            ((frameCounter + At<uint16>(ped, 0x30)) & 0x3FFF) ==
                0)
            ExtPedSay(ped, 91, 0, 1.0f, 0, 0, 0);
    }
    return result;
}

template <typename T>
CTaskComplexSeekEntityAnyMeans<T>::
    ~CTaskComplexSeekEntityAnyMeans() {
    if (m_pEntity)
        seek_entity_fixed_xy_detail::CleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

template <typename T>
CTask* CTaskComplexSeekEntityAnyMeans<T>::Clone() const {
    // Period and radius reset to the defaults instead of
    // being copied (quirk, TERAMATI).
    auto* task = new CTaskComplexSeekEntityAnyMeans<T>(m_pEntity);
    task->SetEntitySeekPosCalculator(m_entitySeekPosCalculator);
    return task;
}

template <typename T>
int32 CTaskComplexSeekEntityAnyMeans<T>::GetTaskType() const {
    return 922;
}

template <typename T>
CTask* CTaskComplexSeekEntityAnyMeans<T>::CreateNextSubTask(
    CPed* /*ped*/) {
    return nullptr;
}

template <typename T>
CTask* CTaskComplexSeekEntityAnyMeans<T>::CreateFirstSubTask(
    CPed* ped) {
    // No null check on m_pEntity (quirk, TERAMATI).
    CVector seekPos;
    ComputeSeekPos(ped, seekPos);
    TimerStart(m_scanTimer, m_iPeriod);
    void* task = ExtTaskNew(0x50);
    ExtDriveToPointCtor(task, nullptr, seekPos, 30.0f, 0, -1,
                        m_fTargetRadius, 0);
    return static_cast<CTask*>(task);
}

template <typename T>
CTask* CTaskComplexSeekEntityAnyMeans<T>::ControlSubTask(
    CPed* ped) {
    if (!m_pEntity)
        return MakeLeaveAnyCar();
    if (!TimerOutOfTime(m_scanTimer))
        return m_pSubTask;
    TimerStart(m_scanTimer, m_iPeriod);
    CVector seekPos;
    ComputeSeekPos(ped, seekPos);
    // No null check on m_pSubTask (quirk, TERAMATI).
    At<float>(m_pSubTask, 0x34) = seekPos.x;
    At<float>(m_pSubTask, 0x38) = seekPos.y;
    At<float>(m_pSubTask, 0x3C) = seekPos.z;
    return m_pSubTask;
}

// Explicit instantiation of exactly the 29 ledger members
// (member-wise, so the inline ctors/accessors emit no extra
// symbol).
#define INSTANTIATE_SEEK_ENTITY(CALC)                              \
    template CTaskComplexSeekEntity<CALC>::                        \
        ~CTaskComplexSeekEntity();                                 \
    template CTask* CTaskComplexSeekEntity<CALC>::Clone() const;   \
    template int32 CTaskComplexSeekEntity<CALC>::GetTaskType()     \
        const;                                                     \
    template bool CTaskComplexSeekEntity<CALC>::MakeAbortable(     \
        CPed*, int32, const CEvent*);                              \
    template void CTaskComplexSeekEntity<CALC>::Serialize();       \
    template CTask* CTaskComplexSeekEntity<CALC>::CreateTask();    \
    template CTask* CTaskComplexSeekEntity<CALC>::                 \
        CreateNextSubTask(CPed*);                                  \
    template CTask* CTaskComplexSeekEntity<CALC>::                 \
        CreateFirstSubTask(CPed*);                                 \
    template CTask* CTaskComplexSeekEntity<CALC>::ControlSubTask(  \
        CPed*);                                                    \
    template CTask* CTaskComplexSeekEntity<CALC>::CreateSubTask(   \
        int32, CPed*) const

INSTANTIATE_SEEK_ENTITY(CEntitySeekPosCalculatorFixedPos);
INSTANTIATE_SEEK_ENTITY(CEntitySeekPosCalculatorXYOffset);
#undef INSTANTIATE_SEEK_ENTITY

template CTaskComplexSeekEntityAnyMeans<
    CEntitySeekPosCalculatorXYOffset>::
    ~CTaskComplexSeekEntityAnyMeans();
template CTask* CTaskComplexSeekEntityAnyMeans<
    CEntitySeekPosCalculatorXYOffset>::Clone() const;
template int32 CTaskComplexSeekEntityAnyMeans<
    CEntitySeekPosCalculatorXYOffset>::GetTaskType() const;
template CTask* CTaskComplexSeekEntityAnyMeans<
    CEntitySeekPosCalculatorXYOffset>::CreateNextSubTask(CPed*);
template CTask* CTaskComplexSeekEntityAnyMeans<
    CEntitySeekPosCalculatorXYOffset>::CreateFirstSubTask(CPed*);
template CTask* CTaskComplexSeekEntityAnyMeans<
    CEntitySeekPosCalculatorXYOffset>::ControlSubTask(CPed*);
