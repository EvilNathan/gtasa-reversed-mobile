#include "TaskSeekEntityBaseSurf.h"

#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include <type_traits>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity/ped +0x18 matrix ptr (position at matrix+0x30, or
// entity+0x08 when null), entity +0x5A type in low 3 bits
// (2 vehicle, 3 ped, 4 object), physical +0x65 bit0
// bIsInWater, ped +0x150 m_pAttachToEntity, ped +0x30
// RandomSeed (uint16), ped +0x540 player data (group id at
// +0x4C), ped +0x550 m_eMoveState, ped +0x585 bit0
// bInVehicle, ped +0x6D8 m_pGroundPhysical, ped +0x6F8
// m_pEntityStandingOn, ped +0x708 m_pMyVehicle, ped +0x730
// weapon slots (stride 0x20, weapon type first), ped +0x8DC
// m_nCurrentWeapon (int8), vehicle +0x734
// m_baseVehicleType, go-to subtask +0x1C target vector,
// +0x28 target radius, +0x2C slow-down distance, +0x30
// flags byte (bit2 set on retarget, bit3 tracking, bit4
// blocks retarget), car-drive-timed +0x74/+0x78/+0x80.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool a)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtility"
        "LineUpPedWithCarb");
void ExtGoToCtor(void* self, int32 moveState,
                 const CVector& target, float targetRadius,
                 float slowDownDistance, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
void ExtFollowCtor(void* self, int32 moveState,
                   const CVector& target, float targetRadius,
                   float slowDownDistance,
                   float followNodeThresholdHeightChange,
                   bool keepNodesHeadingAwayFromTarget,
                   int32 time, bool useBlending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
void ExtFollowSetTarget(void* self, const void* ped,
                        const CVector& target,
                        float targetRadius,
                        float slowDownDistance,
                        float followNodeThresholdHeightChange,
                        bool force)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPed"
        "RK7CVectorfffb");
void ExtTurnCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntity"
        "ff");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtSetMoveState(void* ped, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
bool ExtAreInSameGroup(const void* a, const void* b)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void ExtDettachPedFromEntity(void* ped)
    asm("_ZN4CPed20DettachPedFromEntityEv");
void ExtAttachPedToEntity(void* ped, void* entity,
                          CVector offset, uint16 angle,
                          float radius, int32 weaponType)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
void ExtSay(void* ped, uint16 id, uint32 a, float volume,
            uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
bool ExtIsMember(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
void ExtNormalise(void* vec) asm("_ZN7CVector9NormaliseEv");
void ExtFromMultiply3X3(void* out, const void* matrix,
                        const CVector& vec)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
void ExtInvert(const void* matrix, void* out)
    asm("_Z6InvertRK7CMatrixRS_");
bool ExtFindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtMatrixDtor(void* matrix) asm("_ZN7CMatrixD1Ev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
int32 ExtPoolsGetPedRef(void* ped)
    asm("_ZN6CPools9GetPedRefEP4CPed");
int32 ExtPoolsGetVehicleRef(void* vehicle)
    asm("_ZN6CPools13GetVehicleRefEP8CVehicle");
int32 ExtPoolsGetObjectRef(void* object)
    asm("_ZN6CPools12GetObjectRefEP7CObject");

extern uint8 useDataFence asm("UseDataFence"); // 0xC88608
extern int32 currentSaveFenceCount
    asm("currentSaveFenceCount");               // 0xC88610
extern uint16 dataFence asm("DataFence");      // 0x88BDBE
extern int32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern char pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern const float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChange"
        "RateFracE"); // 0.5f
extern const float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeading"
        "ToleranceE"); // 0.2f
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable, so the inline timed task's vptr reads as 0x10.
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const float* PosPtr(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x08;
    return reinterpret_cast<const float*>(base);
}
CVector Pos(const void* entity) {
    const float* p = PosPtr(entity);
    return CVector(p[0], p[1], p[2]);
}
int32 EntityType(const void* entity) {
    return At<uint8>(entity, 0x5A) & 7;
}

// Inlined CTaskTimer start (TERAMATI): the stopped byte is
// left untouched.
void TimerStart(CTaskTimer& timer, int32 duration) {
    timer.m_iStartTime = timerMs;
    timer.m_iDuration = duration;
    timer.m_bIsActive = 1;
}
// Inlined CTaskTimer::IsOutOfTime for an active timer
// (TERAMATI): a stopped timer resumes from now; the
// deadline compare is unsigned.
bool TimerOutOfTime(CTaskTimer& timer) {
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = timerMs;
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <=
           static_cast<uint32>(timerMs);
}

// One fenced int32 save through a malloc'd buffer, exactly
// as inlined in the original (TERAMATI): when UseDataFence
// is nonzero the inlined AddDataFence first writes
// (uint16)(currentSaveFenceCount + DataFence) as 2 bytes,
// counter incremented before the write, UseDataFence
// suppressed during it and restored after. Buffers are not
// null-checked.
void SaveValue(int32 value) {
    const uint8 useFence = useDataFence;
    if (useFence) {
        const int32 count = currentSaveFenceCount;
        useDataFence = 0;
        currentSaveFenceCount = count + 1;
        const uint16 fence =
            static_cast<uint16>(count + dataFence);
        void* buf = std::malloc(sizeof(uint16));
        *static_cast<uint16*>(buf) = fence;
        ExtSaveData(buf, static_cast<int32>(sizeof(uint16)));
        std::free(buf);
        useDataFence = useFence;
    }
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}
int32 LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    int32 value;
    ExtLoadData(&value, static_cast<int32>(sizeof(int32)));
    return value;
}

CTask* MakeLeaveCar(void* vehicle) {
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, vehicle, 0, 0, true, false);
    return static_cast<CTask*>(task);
}
CTask* MakeTired() {
    void* task = ExtTaskNew(0x28);
    ExtTiredCtor(task, 1000);
    return static_cast<CTask*>(task);
}
CTask* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return static_cast<CTask*>(task);
}
// Inline CTaskSimpleCarDriveTimed construction (size 0x88):
// CarDrive ctor, then the timed vptr and the three fields
// at 0x74/0x78/0x80 (TERAMATI).
CTask* MakeCarDriveTimed(void* vehicle) {
    void* task = ExtTaskNew(0x88);
    ExtCarDriveCtor(task, vehicle, nullptr, false);
    At<void*>(task, 0) = vtCarDriveTimed + 0x10;
    At<int32>(task, 0x74) = 2000;
    At<int32>(task, 0x78) = 0;
    At<uint16>(task, 0x80) = 0;
    return static_cast<CTask*>(task);
}

} // namespace

template <typename T>
CTaskComplexSeekEntity<T>::CTaskComplexSeekEntity(
    CEntity* entity, int32 maxSeekTime, int32 period,
    float targetRadius, float slowDownDistance,
    float followNodeThresholdHeightChange,
    uint8 playTiredAnim, uint8 faceEntityWhenDone)
    : m_pEntity(entity), m_iMaxSeekTime(maxSeekTime),
      m_iPeriod(period), m_fTargetRadius(targetRadius),
      m_fSlowDownDistance(slowDownDistance),
      m_fGoToPointDistance(ms_fGoToPointDistance),
      m_fFollowNodeThresholdHeightChange(
          followNodeThresholdHeightChange),
      m_scanTimer{0, 0, 0, 0, {0, 0}},
      m_seekTimer{0, 0, 0, 0, {0, 0}},
      m_entitySeekPosCalculator(), m_iMoveState(6) {
    // Low nibble only: the high nibble of the flag byte
    // stays as whatever the allocation held (quirk,
    // TERAMATI in Clone/CreateTask).
    uint8& flags = At<uint8>(this, 0x5C);
    flags = static_cast<uint8>(
        (flags & 0xF0) | (playTiredAnim ? 1 : 0) |
        (faceEntityWhenDone ? 2 : 0));
    if (m_pEntity)
        ExtRegisterReference(
            m_pEntity,
            reinterpret_cast<void**>(&m_pEntity));
}

template <typename T>
CTaskComplexSeekEntity<T>::~CTaskComplexSeekEntity() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity,
            reinterpret_cast<void**>(&m_pEntity));
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::Clone() const {
    // Face-entity is forced back to true and achieved is
    // cleared by the fresh ctor (quirks, TERAMATI); move
    // state, tracking and go-to distance are then copied.
    auto* clone = new CTaskComplexSeekEntity<T>(
        m_pEntity, m_iMaxSeekTime, m_iPeriod, m_fTargetRadius,
        m_fSlowDownDistance,
        m_fFollowNodeThresholdHeightChange,
        static_cast<uint8>(m_bPlayTiredAnim), true);
    clone->m_iMoveState = m_iMoveState;
    clone->m_bTrackingEntity = m_bTrackingEntity;
    clone->m_fGoToPointDistance = m_fGoToPointDistance;
    clone->m_iMoveState = m_iMoveState;
    return clone;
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
CVector CTaskComplexSeekEntity<T>::ComputeSeekPos(
    const CPed* ped) const {
    // The original leaves the out vector uninitialized; the
    // base calculator never writes it and the locked binary
    // optimizes the seek position to the ped position
    // (TERAMATI). Seeding with the ped position reproduces
    // that and is overwritten by the surface calculator.
    CVector seekPos = Pos(ped);
    m_entitySeekPosCalculator.ComputeEntitySeekPos(
        *ped, *m_pEntity, seekPos);
    return seekPos;
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateSubTask(
    int32 type, CPed* ped) const {
    switch (type) {
    case 203:
        return MakeStandStill(2000);
    case 219:
        return MakeTired();
    case 244: {
        void* sequence = ExtTaskNew(0x70);
        ExtSequenceCtor(sequence);
        if (m_bFaceEntityWhenDone) {
            void* turn = ExtTaskNew(0x38);
            ExtTurnCtor(turn, m_pEntity,
                        headingChangeRateFrac,
                        headingTolerance);
            ExtSequenceAddTask(sequence, turn);
        }
        ExtSequenceAddTask(sequence, MakeStandStill(100));
        return static_cast<CTask*>(sequence);
    }
    case 704:
        return MakeLeaveCar(At<void*>(ped, 0x708));
    case 719:
        return MakeCarDriveTimed(At<void*>(ped, 0x708));
    case 903: {
        void* task = ExtTaskNew(0x38);
        const CVector seekPos = ComputeSeekPos(ped);
        ExtGoToCtor(task, m_iMoveState, seekPos,
                    m_fTargetRadius, m_fSlowDownDistance,
                    false, false);
        uint8& flags = At<uint8>(task, 0x30);
        flags = static_cast<uint8>(
            (flags & 0xF7) | (m_bTrackingEntity ? 8 : 0));
        return static_cast<CTask*>(task);
    }
    case 906: {
        void* task = ExtTaskNew(0x78);
        const CVector seekPos = ComputeSeekPos(ped);
        ExtFollowCtor(task, m_iMoveState, seekPos,
                      m_fTargetRadius, m_fSlowDownDistance,
                      m_fFollowNodeThresholdHeightChange,
                      false, -1, true);
        return static_cast<CTask*>(task);
    }
    case 920: {
        void* task = ExtTaskNew(0x38);
        ExtTurnCtor(task, m_pEntity, headingChangeRateFrac,
                    headingTolerance);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateFirstSubTask(
    CPed* ped) {
    TimerStart(m_scanTimer, m_iPeriod);
    if (m_iMaxSeekTime != -1)
        TimerStart(m_seekTimer, m_iMaxSeekTime);
    if (!m_pEntity)
        return MakeTired();
    if ((At<uint8>(ped, 0x585) & 1) &&
        At<void*>(ped, 0x708))
        return MakeLeaveCar(At<void*>(ped, 0x708));
    const CVector seekPos = ComputeSeekPos(ped);
    const float* pedPos = PosPtr(ped);
    const float dx = pedPos[0] - seekPos.x;
    const float dy = pedPos[1] - seekPos.y;
    const float distSq = dx * dx + dy * dy + 0.0f;
    if (distSq < m_fTargetRadius * m_fTargetRadius) {
        m_bAchievedSeekEntity = 1;
        ExtSetMoveState(ped, 1);
        return CreateSubTask(244, ped);
    }
    int32 type = 906;
    if (m_fGoToPointDistance != 0.0f &&
        distSq > m_fGoToPointDistance * m_fGoToPointDistance)
        type = 903;
    return CreateSubTask(type, ped);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateNextSubTask(
    CPed* ped) {
    if (!m_pEntity)
        return nullptr;
    // No null check on m_pSubTask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 203:
        if (At<void*>(ped, 0x150))
            return MakeStandStill(2000);
        return CreateFirstSubTask(ped);
    case 219: {
        alignas(8) char standStill[0x28];
        ExtStandStillCtor(standStill, -1, false, false, 8.0f);
        ExtStandStillProcessPed(standStill, ped);
        ExtStandStillDtor(standStill);
        return nullptr;
    }
    case 244:
        if (At<uint8>(ped, 0x585) & 1)
            return nullptr;
        return MakeCarDriveTimed(At<void*>(ped, 0x708));
    case 719:
        return CreateFirstSubTask(ped);
    case 903:
    case 906: {
        const CVector seekPos = ComputeSeekPos(ped);
        const float* pedPos = PosPtr(ped);
        const float dx = pedPos[0] - seekPos.x;
        const float dy = pedPos[1] - seekPos.y;
        const float distSq = dx * dx + dy * dy + 0.0f;
        if (distSq <= m_fTargetRadius * m_fTargetRadius) {
            m_bAchievedSeekEntity = 1;
            return CreateSubTask(
                m_bFaceEntityWhenDone ? 1302 : 920, ped);
        }
        if (m_fGoToPointDistance == 0.0f ||
            distSq >
                m_fGoToPointDistance * m_fGoToPointDistance)
            return CreateSubTask(906, ped);
        return CreateSubTask(903, ped);
    }
    default:
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::ControlSubTask(CPed* ped) {
    CTask* result = m_pSubTask;

    // Attach/detach prelude: only when the target is a ped
    // in the same group as this ped (TERAMATI).
    if (m_pEntity && EntityType(m_pEntity) == 3 &&
        ExtAreInSameGroup(ped, m_pEntity)) {
        void* vehicle = nullptr;
        if (!(At<uint8>(m_pEntity, 0x65) & 1)) {
            for (std::size_t off : {0x6D8u, 0x6F8u}) {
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
            const CVector vehiclePos = Pos(vehicle);
            const CVector pedPos = Pos(ped);
            CVector diff(vehiclePos.x - pedPos.x,
                         vehiclePos.y - pedPos.y,
                         vehiclePos.z - pedPos.z);
            CVector normal = diff;
            ExtNormalise(&normal);
            CVector point(
                vehiclePos.x - (diff.x - 0.25f * normal.x),
                vehiclePos.y - (diff.y - 0.25f * normal.y),
                vehiclePos.z - (diff.z - 0.25f * normal.z));
            CVector grounded = point;
            if (ExtFindZCoorForPed(&grounded))
                point = grounded;
            const CVector local(point.x - vehiclePos.x,
                                point.y - vehiclePos.y,
                                point.z - vehiclePos.z);
            alignas(16) char inverted[0x40];
            ExtInvert(At<void*>(vehicle, 0x18), inverted);
            CVector offset;
            ExtFromMultiply3X3(&offset, inverted, local);
            const float angle = ExtLimitRadianAngle(
                ExtGetRadianAngleBetweenPoints(offset.x,
                                               offset.y,
                                               0.0f, 0.0f));
            const int8 weaponSlot = At<int8>(ped, 0x8DC);
            const int32 weaponType = At<int32>(
                static_cast<uint8*>(static_cast<void*>(ped)) +
                    0x730 + weaponSlot * 0x20,
                0);
            ExtAttachPedToEntity(
                ped, vehicle, offset,
                static_cast<uint16>(
                    static_cast<int32>(angle)),
                0.2f, weaponType);
            result = MakeStandStill(2000);
            ExtMatrixDtor(inverted);
            return result;
        }
    }

    // Main seek control. GetTaskType is called twice when
    // the subtask is not 906 (TERAMATI).
    if (m_pSubTask->GetTaskType() == 906 ||
        m_pSubTask->GetTaskType() == 903) {
        if (!m_pEntity) {
            if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
                result = nullptr;
            goto say_and_return;
        }
        if (m_seekTimer.m_bIsActive &&
            TimerOutOfTime(m_seekTimer)) {
            if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
                goto say_and_return;
            result = m_bPlayTiredAnim ? MakeTired() : nullptr;
            goto say_and_return;
        }
        if (!m_scanTimer.m_bIsActive ||
            !TimerOutOfTime(m_scanTimer))
            goto say_and_return;
        TimerStart(m_scanTimer, m_iPeriod);
        {
            const CVector seekPos = ComputeSeekPos(ped);
            const float* pedPos = PosPtr(ped);
            const float dx = pedPos[0] - seekPos.x;
            const float dy = pedPos[1] - seekPos.y;
            const float distSq = dx * dx + dy * dy + 0.0f;
            if (m_pSubTask->GetTaskType() == 906) {
                const float goTo = m_fGoToPointDistance;
                if (goTo != 0.0f &&
                    distSq < (goTo - 1.0f) * (goTo - 1.0f)) {
                    if (!m_pSubTask->MakeAbortable(ped, 1,
                                                   nullptr))
                        goto say_and_return;
                    void* task = ExtTaskNew(0x38);
                    const CVector newSeekPos =
                        ComputeSeekPos(ped);
                    ExtGoToCtor(task, m_iMoveState, newSeekPos,
                                m_fTargetRadius,
                                m_fSlowDownDistance, false,
                                false);
                    uint8& flags = At<uint8>(task, 0x30);
                    flags = static_cast<uint8>(
                        (flags & 0xF7) |
                        (m_bTrackingEntity ? 8 : 0));
                    return static_cast<CTask*>(task);
                }
                ExtFollowSetTarget(
                    m_pSubTask, ped, seekPos, m_fTargetRadius,
                    m_fSlowDownDistance,
                    m_fFollowNodeThresholdHeightChange, false);
                goto say_and_return;
            }
            // 903 (any non-906 type reaching here, TERAMATI).
            if (At<uint8>(m_pSubTask, 0x30) & 0x10)
                goto say_and_return;
            const float goTo = m_fGoToPointDistance;
            if (goTo != 0.0f &&
                distSq > (goTo + 1.0f) * (goTo + 1.0f)) {
                if (!m_pSubTask->MakeAbortable(ped, 1,
                                               nullptr))
                    goto say_and_return;
                void* task = ExtTaskNew(0x78);
                const CVector newSeekPos = ComputeSeekPos(ped);
                ExtFollowCtor(
                    task, m_iMoveState, newSeekPos,
                    m_fTargetRadius, m_fSlowDownDistance,
                    m_fFollowNodeThresholdHeightChange, false,
                    -1, true);
                return static_cast<CTask*>(task);
            }
            At<CVector>(m_pSubTask, 0x1C) = seekPos;
            At<float>(m_pSubTask, 0x28) = m_fTargetRadius;
            At<float>(m_pSubTask, 0x2C) = m_fSlowDownDistance;
            At<uint8>(m_pSubTask, 0x30) = static_cast<uint8>(
                At<uint8>(m_pSubTask, 0x30) | 4);
            goto say_and_return;
        }
    }

say_and_return:
    // Group-member speech check (TERAMATI): target is the
    // player, this ped is in the player's group, move state
    // 5..7, and the frame/seed gate hits exactly.
    if (m_pEntity && EntityType(m_pEntity) == 3 &&
        ExtIsPlayer(m_pEntity)) {
        void* player = ExtFindPlayerPed(-1);
        void* playerData = At<void*>(player, 0x540);
        const int32 groupId = At<int32>(playerData, 0x4C);
        const void* membership =
            pedGroups + groupId * 0x4A0 + 0x10;
        if (ExtIsMember(membership, ped) &&
            static_cast<uint32>(At<int32>(ped, 0x550) - 5) <=
                2 &&
            ((frameCounter + At<uint16>(ped, 0x30)) &
             0x3FFF) == 0)
            ExtSay(ped, 0x5B, 0, 1.0f, 0, 0, 0);
    }
    return result;
}

template <typename T>
void CTaskComplexSeekEntity<T>::Serialize() {
    // Seek type first: 0 base, 4 entity surface (the
    // calculator GetSeekType() inlined, TERAMATI).
    SaveValue(std::is_same<T, CEntitySeekPosCalculator>::
                      value
                  ? 0
                  : 4);
    SaveValue(GetTaskType());
    if (GetTaskType() != 907) {
        // Inlined ClassSerializeError: sprintf result
        // discarded (quirk, TERAMATI; format at 0x75C9F0).
        char error[128];
        std::sprintf(error,
                     "ERROR - class %d is not type %d "
                     "serialize is not this class expected",
                     GetTaskType(), 907);
        return;
    }
    if (!m_pEntity) {
        SaveValue(0);
        return;
    }
    const int32 entityType = EntityType(m_pEntity);
    SaveValue(entityType);
    // Types other than 2/3/4 save no pool reference
    // (quirk, TERAMATI).
    if (entityType == 2)
        SaveValue(ExtPoolsGetVehicleRef(m_pEntity));
    else if (entityType == 4)
        SaveValue(ExtPoolsGetObjectRef(m_pEntity));
    else if (entityType == 3)
        SaveValue(ExtPoolsGetPedRef(m_pEntity));
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateTask() {
    const int32 entityType = LoadValue();
    void* entity = nullptr;
    if (entityType == 2 || entityType == 4 ||
        entityType == 3) {
        const int32 ref = LoadValue();
        if (ref != -1) {
            if (entityType == 2)
                entity = ExtPoolsGetVehicle(ref);
            else if (entityType == 4)
                entity = ExtPoolsGetObject(ref);
            else
                entity = ExtPoolsGetPed(ref);
        }
    }
    // Everything else resets to the ctor defaults
    // (TERAMATI).
    return new CTaskComplexSeekEntity<T>(
        static_cast<CEntity*>(entity));
}

template class CTaskComplexSeekEntity<CEntitySeekPosCalculator>;
template class CTaskComplexSeekEntity<
    CEntitySeekPosCalculatorEntitySurface>;
