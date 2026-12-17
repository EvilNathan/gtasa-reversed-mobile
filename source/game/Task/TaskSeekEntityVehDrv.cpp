#include "TaskSeekEntityVehDrv.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <new>

// See header. VehicleId addresses / Driving addresses
// (identical bodies, calculator offsets aside, TERAMATI by
// diffing the two disassemblies): CreateTask 0x5896EC /
// 0x5898A0, D2 0x5906F4 / 0x5919B4, D0 0x590734 / 0x5919F4,
// Clone 0x59077C / 0x591A3C, GetTaskType 0x590884 /
// 0x591B54, MakeAbortable 0x59088C / 0x591B5C, Serialize
// 0x5908FC / 0x591BCC, CreateNextSubTask 0x590C68 /
// 0x591F38, CreateFirstSubTask 0x590E6C / 0x59213C,
// ControlSubTask 0x590FBC / 0x59228C, CreateSubTask
// 0x591708 / 0x5929D8.
//
// Raw field offsets (TERAMATI): entity/ped +0x18 matrix ptr
// (position at matrix+0x30, or entity+0x08 when null),
// entity +0x5A type in low 3 bits (2 vehicle, 3 ped,
// 4 object); ped +0x30 uint16 (frame-counter phase),
// ped +0x150 attached-to entity (INFERENSI name; the
// Dettach/Attach calls pin the meaning), ped +0x550 int32
// (compared against 5..7), ped +0x585 flag byte bit0 (in
// vehicle, INFERENSI), ped +0x6D8 / +0x6F8 vehicle pointers
// (INFERENSI which is which), ped +0x708 vehicle,
// ped +0x734 int32 on a vehicle (compared against 5),
// ped +0x8DC int8 weapon-slot index (stride 0x20, weapon
// type int32 at slot+0x730); player ped +0x540 pointer to a
// struct whose +0x4C int32 is the ped-group index (group
// stride 0x4A0, membership at +0x10). Subtask fields:
// go-to task target CVector +0x1C, target radius +0x28,
// slow-down +0x2C, flag byte +0x30 (bit2 target changed,
// bit3 tracking, bit4 checked before retargeting);
// car-drive-timed +0x74 time, +0x78 pointer, +0x80 uint16.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a,
                     int32 b, bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool a)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtility"
        "LineUpPedWithCarb");
void ExtGoToCtor(void* self, int32 moveState,
                 const CVector& target, float targetRadius,
                 float slowDownDistance, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
void ExtTurnCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntity"
        "ff");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtSetMoveState(void* ped, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
bool ExtAreInSameGroup(const void* ped, const void* other)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void ExtDettachPedFromEntity(void* ped)
    asm("_ZN4CPed20DettachPedFromEntityEv");
void ExtAttachPedToEntity(void* ped, void* entity,
                          CVector offset, uint16 lookDirn,
                          float angle, int32 weaponType)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
bool ExtFindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void ExtInvertMatrix(const void* matrix, void* out)
    asm("_Z6InvertRK7CMatrixRS_");
void ExtFromMultiply3X3(void* out, const void* matrix,
                        const CVector& vec)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtMatrixDtor(void* matrix) asm("_ZN7CMatrixD1Ev");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
bool ExtIsGroupMember(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
void ExtSay(void* ped, uint16 event, float volume, uint8 a,
            uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
int32 ExtGetPedRef(void* ped) asm("_ZN6CPools9GetPedRefEP4CPed");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_ZN6CPools13GetVehicleRefEP8CVehicle");
int32 ExtGetObjectRef(void* object)
    asm("_ZN6CPools12GetObjectRefEP7CObject");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");

extern uint8 useDataFence asm("UseDataFence");
extern uint16 dataFence asm("DataFence");
extern int32 currentSaveFenceCount asm("currentSaveFenceCount");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern char pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChange"
        "RateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration;
// host tests link with it null instead of stubbing the
// vtable, so the timed car-drive vptr reads as 0x10 there.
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

const float* EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x08;
    return reinterpret_cast<const float*>(base);
}

// 2D squared distance, z ignored, +0.0f kept (TERAMATI).
float DistSq2D(const float* a, const CVector& b) {
    const float dx = a[0] - b.x;
    const float dy = a[1] - b.y;
    return dx * dx + dy * dy + 0.0f;
}

// Timer (re)start: m_bIsStopped is deliberately not cleared
// (quirk, TERAMATI at every call site below).
void StartTimer(CTaskTimer& timer, int32 duration) {
    timer.m_iStartTime = timeInMilliseconds;
    timer.m_iDuration = duration;
    timer.m_bIsActive = 1;
}
// Out-of-time check with the stopped-timer restart quirk:
// a stopped timer is unstopped and its start reset to now
// before the unsigned comparison (TERAMATI).
bool TimerExpired(CTaskTimer& timer) {
    int32 start = timer.m_iStartTime;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        start = timeInMilliseconds;
        timer.m_iStartTime = start;
    }
    return static_cast<uint32>(start + timer.m_iDuration) <=
           static_cast<uint32>(timeInMilliseconds);
}

CTask* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return static_cast<CTask*>(task);
}
CTask* MakeTired() {
    void* task = ExtTaskNew(0x28);
    ExtTiredCtor(task, 1000);
    return static_cast<CTask*>(task);
}
CTask* MakeLeaveCar(CPed* ped) {
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                    false);
    return static_cast<CTask*>(task);
}
// CTaskSimpleCarDriveTimed has no ctor of its own here: the
// base car-drive ctor runs, then the vptr is overwritten
// and the timed fields set (TERAMATI).
CTask* MakeCarDriveTimed(CPed* ped) {
    void* task = ExtTaskNew(0x88);
    ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr,
                    false);
    At<void*>(task, 0) = vtCarDriveTimed + 0x10;
    At<int32>(task, 0x74) = 2000;
    At<void*>(task, 0x78) = nullptr;
    At<uint16>(task, 0x80) = 0;
    return static_cast<CTask*>(task);
}
CTask* MakeTurnToFace(CEntity* entity) {
    void* task = ExtTaskNew(0x38);
    ExtTurnCtor(task, entity, headingChangeRateFrac,
                headingTolerance);
    return static_cast<CTask*>(task);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence) {
        // Inlined AddDataFence (TERAMATI): UseDataFence is
        // suppressed around the fence write, else
        // _SaveDataToWorkBuffer adds a second fence (r8
        // Serialize stream was 8 bytes long per 4 saves).
        const uint8 use = useDataFence;
        const uint16 fence = static_cast<uint16>(
            currentSaveFenceCount + dataFence);
        currentSaveFenceCount += 1;
        useDataFence = 0;
        void* buf = std::malloc(2);
        *static_cast<uint16*>(buf) = fence;
        ExtSaveData(buf, 2);
        std::free(buf);
        useDataFence = use;
    }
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

template <typename T>
CTask* CTaskComplexSeekEntity<T>::Clone() const {
    // Face-entity is forced on; achieved is cleared by the
    // ctor; tracking, calculator, go-to distance and (twice,
    // quirk) move state are copied after construction.
    auto* task = new CTaskComplexSeekEntity<T>(
        m_pEntity, m_iMaxSeekTime, m_iPeriod, m_fTargetRadius,
        m_fSlowDownDistance,
        m_fFollowNodeThresholdHeightChange, m_bPlayTiredAnim,
        1);
    task->SetEntitySeekPosCalculator(m_entitySeekPosCalculator);
    task->SetMoveState(m_iMoveState);
    task->SetTrackingEntity(m_bTrackingEntity);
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
        StartTimer(m_seekTimer, -1);
    }
    // No null check on the subtask (quirk).
    const bool result =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (result)
        StartTimer(m_scanTimer, 0);
    return result;
}

template <typename T>
void CTaskComplexSeekEntity<T>::Serialize() {
    SaveValue<int32>(seek_entity_detail::Traits<T>::kSeekType);
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 907) {
        char buffer[128];
        std::sprintf(buffer,
                     "ERROR - class %d is not type %d serialize "
                     "is not this class expected",
                     GetTaskType(), 907);
        return;
    }
    if (!m_pEntity) {
        SaveValue<int32>(0);
        return;
    }
    const int32 entityType = At<uint8>(m_pEntity, 0x5A) & 7;
    SaveValue<int32>(entityType);
    // Types other than 2/3/4 save no pool reference (quirk).
    // The null ternaries are dead here but present in the
    // original (TERAMATI).
    if (entityType == 2)
        SaveValue<int32>(m_pEntity
                             ? ExtGetVehicleRef(m_pEntity)
                             : -1);
    else if (entityType == 4)
        SaveValue<int32>(m_pEntity
                             ? ExtGetObjectRef(m_pEntity)
                             : -1);
    else if (entityType == 3)
        SaveValue<int32>(m_pEntity ? ExtGetPedRef(m_pEntity)
                                   : -1);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateTask() {
    const int32 entityType = LoadValue<int32>();
    void* entity = nullptr;
    if (entityType == 2 || entityType == 4 || entityType == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            if (entityType == 2)
                entity = ExtPoolsGetVehicle(ref);
            else if (entityType == 4)
                entity = ExtPoolsGetObject(ref);
            else
                entity = ExtPoolsGetPed(ref);
        }
    }
    return new CTaskComplexSeekEntity<T>(
        static_cast<CEntity*>(entity), 50000, 1000, 1.0f, 2.0f,
        2.0f, 1, 1);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateFirstSubTask(
    CPed* ped) {
    StartTimer(m_scanTimer, m_iPeriod);
    if (m_iMaxSeekTime != -1)
        StartTimer(m_seekTimer, m_iMaxSeekTime);
    if (!m_pEntity)
        return MakeTired();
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
        distSq <= m_fGoToPointDistance * m_fGoToPointDistance)
        type = 903;
    return CreateSubTask(type, ped);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateNextSubTask(CPed* ped) {
    if (!m_pEntity)
        return nullptr;
    // No null check on the subtask (quirk).
    switch (m_pSubTask->GetTaskType()) {
    case 704: // leave car done
        if (At<uint8>(ped, 0x585) & 1)
            return nullptr;
        return MakeCarDriveTimed(ped);
    case 203: // stand still done
        if (At<void*>(ped, 0x150))
            return MakeStandStill(2000);
        return CreateFirstSubTask(ped);
    case 219: { // tired done: run a stack stand-still once
        alignas(8) char storage[0x28];
        ExtStandStillCtor(storage, -1, false, false, 8.0f);
        ExtStandStillProcessPed(storage, ped);
        ExtStandStillDtor(storage);
        return nullptr;
    }
    case 719: // car drive timed done
        return CreateFirstSubTask(ped);
    case 903:
    case 906: {
        const CVector seekPos = ComputeSeekPos(ped);
        const float distSq = DistSq2D(EntityPos(ped), seekPos);
        if (distSq <= m_fTargetRadius * m_fTargetRadius) {
            m_bAchievedSeekEntity = 1;
            return CreateSubTask(m_bFaceEntityWhenDone ? 920
                                                       : 1302,
                                 ped);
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
CTask* CTaskComplexSeekEntity<T>::CreateSubTask(
    int32 type, CPed* ped) const {
    switch (type) {
    case 203:
        return MakeStandStill(2000);
    case 219:
        return MakeTired();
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
        ExtGoToCtor(task, m_iMoveState, seekPos,
                    m_fTargetRadius, m_fSlowDownDistance,
                    false, false);
        uint8& flags = At<uint8>(task, 0x30);
        flags = static_cast<uint8>(
            (flags & ~0x08) | (m_bTrackingEntity ? 0x08 : 0));
        return static_cast<CTask*>(task);
    }
    case 906: {
        // Allocation precedes the seek computation in the
        // original (TERAMATI), hence placement new.
        void* storage = ExtTaskNew(0x78);
        const CVector seekPos = ComputeSeekPos(ped);
        return ::new (storage) CTaskComplexFollowNodeRoute(
            m_iMoveState, seekPos, m_fTargetRadius,
            m_fSlowDownDistance,
            m_fFollowNodeThresholdHeightChange, false, -1,
            true);
    }
    case 920:
        return MakeTurnToFace(m_pEntity);
    default: // including 1302
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::ControlSubTask(CPed* ped) {
    CTask* result = m_pSubTask;

    // Group/vehicle attach phase: only when seeking a ped
    // in the same group.
    if (m_pEntity && (At<uint8>(m_pEntity, 0x5A) & 7) == 3 &&
        ExtAreInSameGroup(ped, m_pEntity)) {
        void* vehicle = nullptr;
        if (!(At<uint8>(m_pEntity, 0x65) & 1)) {
            for (std::size_t off : {0x6D8, 0x6F8}) {
                void* candidate = At<void*>(m_pEntity, off);
                if (candidate &&
                    (At<uint8>(candidate, 0x5A) & 7) == 2 &&
                    (At<void*>(ped, 0x6D8) == candidate ||
                     At<void*>(ped, 0x6F8) == candidate)) {
                    if (At<int32>(candidate, 0x734) == 5)
                        vehicle = candidate;
                    break;
                }
            }
        }
        if (!vehicle && At<void*>(ped, 0x150)) {
            ExtDettachPedFromEntity(ped);
        } else if (vehicle && !At<void*>(ped, 0x150) &&
                   m_pSubTask->GetTaskType() != 203 &&
                   m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            const float* vehiclePos = EntityPos(vehicle);
            const float* pedPos = EntityPos(ped);
            CVector diff(vehiclePos[0] - pedPos[0],
                         vehiclePos[1] - pedPos[1],
                         vehiclePos[2] - pedPos[2]);
            CVector direction = diff;
            direction.Normalise();
            CVector offset(diff.x - direction.x * 0.25f,
                           diff.y - direction.y * 0.25f,
                           diff.z - direction.z * 0.25f);
            CVector attachPos(vehiclePos[0] - offset.x,
                              vehiclePos[1] - offset.y,
                              vehiclePos[2] - offset.z);
            CVector groundPos = attachPos;
            if (ExtFindZCoorForPed(&groundPos))
                attachPos = groundPos;
            CVector local(attachPos.x - vehiclePos[0],
                          attachPos.y - vehiclePos[1],
                          attachPos.z - vehiclePos[2]);
            alignas(16) char matrix[0x48];
            ExtInvertMatrix(At<void*>(vehicle, 0x18), matrix);
            CVector rotated;
            ExtFromMultiply3X3(&rotated, matrix, local);
            const float angle = ExtLimitRadianAngle(
                ExtGetRadianAngleBetweenPoints(direction.x,
                                               direction.y,
                                               0.0f, 0.0f));
            const int8 slot = At<int8>(ped, 0x8DC);
            const int32 weaponType = At<int32>(
                static_cast<uint8*>(static_cast<void*>(ped)) +
                    slot * 0x20,
                0x730);
            ExtAttachPedToEntity(ped, vehicle, rotated,
                                 static_cast<uint16>(
                                     static_cast<int32>(angle)),
                                 0.2f, weaponType);
            result = MakeStandStill(2000);
            ExtMatrixDtor(matrix);
            return result;
        }
    }

    const int32 subType = m_pSubTask->GetTaskType();
    if (subType == 906 || subType == 903) {
        if (!m_pEntity) {
            if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
                result = nullptr;
        } else if (m_seekTimer.m_bIsActive &&
                   TimerExpired(m_seekTimer)) {
            if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
                result = m_bPlayTiredAnim ? MakeTired()
                                          : nullptr;
            } else {
                result = m_pSubTask;
            }
        } else if (m_scanTimer.m_bIsActive &&
                   TimerExpired(m_scanTimer)) {
            StartTimer(m_scanTimer, m_iPeriod);
            const CVector seekPos = ComputeSeekPos(ped);
            const float distSq =
                DistSq2D(EntityPos(ped), seekPos);
            if (m_pSubTask->GetTaskType() == 906) {
                if (m_fGoToPointDistance != 0.0f &&
                    distSq <
                        (m_fGoToPointDistance - 1.0f) *
                            (m_fGoToPointDistance - 1.0f)) {
                    if (!m_pSubTask->MakeAbortable(ped, 1,
                                                   nullptr)) {
                        result = m_pSubTask;
                    } else {
                        result = CreateSubTask(903, ped);
                        return result;
                    }
                } else {
                    static_cast<CTaskComplexFollowNodeRoute*>(
                        m_pSubTask)
                        ->SetTarget(
                            ped, seekPos, m_fTargetRadius,
                            m_fSlowDownDistance,
                            m_fFollowNodeThresholdHeightChange,
                            false);
                    result = m_pSubTask;
                }
            } else {
                // Any non-906 subtask is treated as the
                // go-to task here (quirk).
                void* sub = m_pSubTask;
                if (At<uint8>(sub, 0x30) & 0x10) {
                    result = m_pSubTask;
                } else if (m_fGoToPointDistance != 0.0f &&
                           distSq >
                               (m_fGoToPointDistance + 1.0f) *
                                   (m_fGoToPointDistance +
                                    1.0f)) {
                    if (!m_pSubTask->MakeAbortable(ped, 1,
                                                   nullptr)) {
                        result = m_pSubTask;
                    } else {
                        result = CreateSubTask(906, ped);
                        return result;
                    }
                } else {
                    if (At<float>(sub, 0x1C) != seekPos.x ||
                        At<float>(sub, 0x20) != seekPos.y ||
                        At<float>(sub, 0x24) != seekPos.z ||
                        At<float>(sub, 0x2C) !=
                            m_fSlowDownDistance) {
                        At<float>(sub, 0x1C) = seekPos.x;
                        At<float>(sub, 0x20) = seekPos.y;
                        At<float>(sub, 0x24) = seekPos.z;
                        At<float>(sub, 0x28) = m_fTargetRadius;
                        At<float>(sub, 0x2C) =
                            m_fSlowDownDistance;
                        At<uint8>(sub, 0x30) |= 0x04;
                    }
                    result = m_pSubTask;
                }
            }
        } else {
            result = m_pSubTask;
        }
    } else {
        result = m_pSubTask;
    }

    // Tired-say phase, reached on most paths (the attach and
    // subtask-swap paths return earlier, TERAMATI).
    if (m_pEntity && (At<uint8>(m_pEntity, 0x5A) & 7) == 3 &&
        ExtIsPlayer(m_pEntity)) {
        void* player = ExtFindPlayerPed(-1);
        const int32 groupIndex =
            At<int32>(At<void*>(player, 0x540), 0x4C);
        const void* membership =
            pedGroups + groupIndex * 0x4A0 + 0x10;
        if (ExtIsGroupMember(membership, ped)) {
            const uint32 state =
                static_cast<uint32>(At<int32>(ped, 0x550) - 5);
            if (state <= 2 &&
                ((frameCounter + At<uint16>(ped, 0x30)) &
                 0x3FFF) == 0)
                ExtSay(ped, 0x5B, 1.0f, 0, 0, 0, 0);
        }
    }
    return result;
}

// Explicit instantiation of exactly the ledger members (the
// ctor/accessors stay inline-only, as in the original).
#define SEEK_ENTITY_INSTANTIATE(T)                               \
    template CTask* CTaskComplexSeekEntity<T>::Clone() const;    \
    template int32 CTaskComplexSeekEntity<T>::GetTaskType()      \
        const;                                                   \
    template bool CTaskComplexSeekEntity<T>::MakeAbortable(      \
        CPed*, int32, const CEvent*);                            \
    template void CTaskComplexSeekEntity<T>::Serialize();        \
    template CTask* CTaskComplexSeekEntity<T>::CreateTask();     \
    template CTask* CTaskComplexSeekEntity<T>::                  \
        CreateFirstSubTask(CPed*);                               \
    template CTask* CTaskComplexSeekEntity<T>::                  \
        CreateNextSubTask(CPed*);                                \
    template CTask* CTaskComplexSeekEntity<T>::CreateSubTask(    \
        int32, CPed*) const;                                     \
    template CTask* CTaskComplexSeekEntity<T>::ControlSubTask(   \
        CPed*);                                                  \
    template CTaskComplexSeekEntity<T>::~CTaskComplexSeekEntity()

SEEK_ENTITY_INSTANTIATE(CEntitySeekPosCalculatorVehicleId);
SEEK_ENTITY_INSTANTIATE(CEntitySeekPosCalculatorDriving);
