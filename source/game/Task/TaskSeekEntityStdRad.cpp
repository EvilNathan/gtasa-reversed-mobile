#include "TaskSeekEntityStdRad.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly of the two instantiations (Standard at
// 0x3FDEB4..0x3FEFC4 + CreateTask 0x589028; RadiusAngleOffset
// at 0x42BB78..0x42CC80 + CreateTask 0x5891D8) unless marked
// otherwise. The two bodies are instruction-identical apart
// from the calculator (seek position, Clone copy, Serialize
// seek type) and the tail offsets, so one template definition
// serves both, as in the original.
//
// Raw field offsets: entity/ped +0x18 matrix ptr (position at
// matrix+0x30, else the inline vector at +0x08), entity +0x5A
// type in low 3 bits (2 vehicle, 3 ped, 4 object); ped +0x150
// attached-entity ptr (INFERENSI name), +0x585 bit0 in-vehicle,
// +0x708 vehicle ptr, +0x6D8/+0x6F8 entity ptrs compared
// against the target ped's (names BELUM TERBUKTI), +0x8DC int8
// index into 0x20-byte records at +0x730 (weapon type int,
// INFERENSI), +0x30 uint16, +0x550 int (both only read for the
// Say gate); target ped +0x65 bit0 (name BELUM TERBUKTI);
// vehicle +0x734 int compared against 5 (name BELUM TERBUKTI);
// GoToPointAndStandStill subtask +0x1C target vector, +0x28
// target radius, +0x2C slow-down distance, +0x30 flag byte
// (bit3 tracking, bit4 tested in ControlSubTask).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool a)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtility"
        "LineUpPedWithCarb");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float targetRadius,
                      float slowDownDistance, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
void ExtFollowNodeRouteCtor(void* self, int32 moveState,
                            const CVector& target,
                            float targetRadius,
                            float slowDownDistance,
                            float followNodeThreshold, bool keepNodes,
                            int32 time, bool useBlending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
void ExtFollowNodeRouteSetTarget(void* self, const void* ped,
                                 const CVector& target,
                                 float targetRadius,
                                 float slowDownDistance,
                                 float followNodeThreshold,
                                 bool force)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7"
        "CVectorfffb");
void ExtTurnToFaceCtor(void* self, void* entity, float frac,
                       float tolerance)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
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
void ExtAttachPedToEntity(void* ped, void* entity, CVector offset,
                          uint16 angle, float a, int32 weaponType)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
bool ExtFindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void ExtInvertMatrix(const void* matrix, void* out)
    asm("_Z6InvertRK7CMatrixRS_");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
bool ExtIsMember(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
void ExtSay(void* ped, uint16 phrase, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern uint8 pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable, so
// the inline subtask's vtable pointer reads as 0x10 there.
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Entity/ped position source: matrix translation when a matrix
// is allocated, else the inline vector (TERAMATI everywhere).
const float* PosOf(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x08;
    return reinterpret_cast<const float*>(base);
}
int32 EntityType(const void* entity) {
    return At<uint8>(entity, 0x5A) & 7;
}
// 2D squared distance; z is ignored and a literal +0.0f is
// added (quirks, TERAMATI).
float Dist2DSquared(const void* ped, const CVector& pos) {
    const float* pedPos = PosOf(ped);
    const float dx = pedPos[0] - pos.x;
    const float dy = pedPos[1] - pos.y;
    return dx * dx + dy * dy + 0.0f;
}

// CTaskTimer start: isStopped is left untouched (quirk).
void StartTimer(CTaskTimer& timer, int32 duration) {
    timer.m_iStartTime = timerMs;
    timer.m_iDuration = duration;
    timer.m_bIsActive = 1;
}
// Out-of-time test as inlined in ControlSubTask: a stopped
// timer restarts its start time (and clears isStopped) before
// the unsigned comparison (TERAMATI).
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
// Inline CTaskSimpleCarDriveTimed construction (size 0x88):
// CarDrive base ctor, then vtable, +0x74 time 2000, +0x78
// pointer null, +0x80 int16 zero (TERAMATI).
CTask* MakeCarDriveTimed(CPed* ped) {
    void* task = ExtTaskNew(0x88);
    ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr, false);
    At<void*>(task, 0) = vtCarDriveTimed + 0x10;
    At<int32>(task, 0x74) = 2000;
    At<void*>(task, 0x78) = nullptr;
    At<int16>(task, 0x80) = 0;
    return static_cast<CTask*>(task);
}
CTask* MakeTurnToFace(CEntity* entity) {
    void* task = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(task, entity, headingChangeRateFrac,
                      headingTolerance);
    return static_cast<CTask*>(task);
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

// Serialize seek type per calculator (TERAMATI values; that
// they spell T::GetSeekType() is INFERENSI).
int32 SeekTypeOf(const CEntitySeekPosCalculatorStandard*) {
    return 1;
}
int32 SeekTypeOf(
    const CEntitySeekPosCalculatorRadiusAngleOffset*) {
    return 2;
}

} // namespace

template <typename T>
CTaskComplexSeekEntity<T>::~CTaskComplexSeekEntity() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::Clone() const {
    // Ctor with playTiredAnim copied but faceEntityWhenDone
    // forced true (quirk); achieved is reset by the ctor and
    // never restored, tracking/goToPointDistance/moveState are
    // copied afterwards, moveState twice (quirks, TERAMATI).
    // The calculator assignment copies radius/angle for
    // RadiusAngleOffset and only the vptr for Standard.
    void* mem = ExtTaskNew(sizeof(CTaskComplexSeekEntity<T>));
    CTaskComplexSeekEntity<T>* clone =
        ::new (mem) CTaskComplexSeekEntity<T>(
            m_pEntity, m_iMaxSeekTime, m_iPeriod, m_fTargetRadius,
            m_fSlowDownDistance,
            m_fFollowNodeThresholdHeightChange,
            m_bPlayTiredAnim ? uint8(1) : uint8(0), uint8(1));
    clone->m_entitySeekPosCalculator = m_entitySeekPosCalculator;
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
        StartTimer(m_seekTimer, -1);
    }
    // No null check on the subtask (quirk, TERAMATI).
    const bool aborted =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (aborted)
        StartTimer(m_scanTimer, 0);
    return aborted;
}

template <typename T>
void CTaskComplexSeekEntity<T>::Serialize() {
    SaveValue<int32>(SeekTypeOf(&m_entitySeekPosCalculator));
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 907) {
        ExtClassSerializeError(907, GetTaskType());
        return;
    }
    if (!m_pEntity) {
        SaveValue<int32>(0);
        return;
    }
    const int32 entityType = EntityType(m_pEntity);
    SaveValue<int32>(entityType);
    // Types other than 2/3/4 save no pool reference (quirk).
    if (entityType == 2)
        SaveValue<int32>(ExtGettPoolVehicleRef(m_pEntity));
    else if (entityType == 4)
        SaveValue<int32>(ExtGettPoolObjRef(m_pEntity));
    else if (entityType == 3)
        SaveValue<int32>(ExtGettPoolPedRef(m_pEntity));
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateTask() {
    // The seek type was consumed by the caller (see header).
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
    void* mem = ExtTaskNew(sizeof(CTaskComplexSeekEntity<T>));
    return ::new (mem) CTaskComplexSeekEntity<T>(
        static_cast<CEntity*>(entity));
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateNextSubTask(CPed* ped) {
    if (!m_pEntity)
        return nullptr;
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 203: // stand still done
        if (At<void*>(ped, 0x150))
            return MakeStandStill(2000);
        return CreateFirstSubTask(ped);
    case 219: { // tired done: process a stack stand-still once
        alignas(8) uint8 stackTask[0x28];
        ExtStandStillCtor(stackTask, -1, false, false, 8.0f);
        ExtStandStillProcessPed(stackTask, ped);
        ExtStandStillDtor(stackTask);
        return nullptr;
    }
    case 704: // leave car done: drive timed, unless in vehicle
        if (At<uint8>(ped, 0x585) & 1)
            return nullptr;
        return MakeCarDriveTimed(ped);
    case 719: // car drive timed done
        return CreateFirstSubTask(ped);
    case 903: // go to point and stand still
    case 906: { // follow node route
        const float dist2 =
            Dist2DSquared(ped, ComputeSeekPos(ped));
        if (dist2 <= m_fTargetRadius * m_fTargetRadius) {
            m_bAchievedSeekEntity = 1;
            return CreateSubTask(
                m_bFaceEntityWhenDone ? 920 : 1302, ped);
        }
        if (m_fGoToPointDistance != 0.0f &&
            dist2 <= m_fGoToPointDistance * m_fGoToPointDistance)
            return CreateSubTask(903, ped);
        return CreateSubTask(906, ped);
    }
    default:
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateFirstSubTask(CPed* ped) {
    StartTimer(m_scanTimer, m_iPeriod);
    if (m_iMaxSeekTime != -1)
        StartTimer(m_seekTimer, m_iMaxSeekTime);
    if (!m_pEntity)
        return MakeTired();
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708))
        return MakeLeaveCar(ped);
    const float dist2 = Dist2DSquared(ped, ComputeSeekPos(ped));
    if (dist2 < m_fTargetRadius * m_fTargetRadius) {
        m_bAchievedSeekEntity = 1;
        ExtSetMoveState(ped, 1);
        return CreateSubTask(244, ped);
    }
    if (m_fGoToPointDistance != 0.0f &&
        dist2 <= m_fGoToPointDistance * m_fGoToPointDistance)
        return CreateSubTask(903, ped);
    return CreateSubTask(906, ped);
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::CreateSubTask(int32 type,
                                                CPed* ped) const {
    switch (type) {
    case 203:
        return MakeStandStill(2000);
    case 219:
        return MakeTired();
    case 244: { // sequence: [turn to face], stand still 100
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
        ExtGoToPointCtor(task, m_iMoveState, seekPos,
                         m_fTargetRadius, m_fSlowDownDistance,
                         false, false);
        // Tracking flag copied into subtask byte +0x30 bit3.
        uint8& flags = At<uint8>(task, 0x30);
        flags = static_cast<uint8>(
            (flags & ~0x8) | (m_bTrackingEntity ? 0x8 : 0));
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
    default: // including 1302: task ends
        return nullptr;
    }
}

template <typename T>
CTask* CTaskComplexSeekEntity<T>::ControlSubTask(CPed* ped) {
    CTask* const subTask = m_pSubTask;
    CEntity* const entity = m_pEntity;

    // Group vehicle attach: when seeking a ped in the same
    // group who shares a vehicle (via the +0x6D8/+0x6F8 ptrs)
    // whose +0x734 int is 5, attach to that vehicle instead of
    // seeking; when no such vehicle, detach first. Field names
    // are BELUM TERBUKTI (see file header); the control flow
    // and offsets are TERAMATI.
    if (entity && EntityType(entity) == 3 &&
        ExtAreInSameGroup(ped, entity)) {
        void* vehicle = nullptr;
        if (!(At<uint8>(entity, 0x65) & 1)) {
            for (std::size_t off : {std::size_t(0x6D8),
                                    std::size_t(0x6F8)}) {
                void* candidate = At<void*>(entity, off);
                if (candidate && EntityType(candidate) == 2 &&
                    (At<void*>(ped, 0x6D8) == candidate ||
                     At<void*>(ped, 0x6F8) == candidate)) {
                    if (At<int32>(candidate, 0x734) == 5)
                        vehicle = candidate;
                    break;
                }
            }
        }
        if (vehicle) {
            if (!At<void*>(ped, 0x150) &&
                subTask->GetTaskType() != 203 &&
                subTask->MakeAbortable(ped, 1, nullptr)) {
                const float* vehPos = PosOf(vehicle);
                const float* pedPos = PosOf(ped);
                CVector diff(vehPos[0] - pedPos[0],
                             vehPos[1] - pedPos[1],
                             vehPos[2] - pedPos[2]);
                CVector normal = diff;
                normal.Normalise();
                // point = vehPos - (diff - normal * 0.25),
                // fused as in the original (fmsub).
                CVector point(
                    vehPos[0] - std::fma(-normal.x, 0.25f, diff.x),
                    vehPos[1] - std::fma(-normal.y, 0.25f, diff.y),
                    vehPos[2] - std::fma(-normal.z, 0.25f, diff.z));
                CVector zPoint = point;
                if (ExtFindZCoorForPed(&zPoint))
                    point = zPoint;
                CVector rel(point.x - vehPos[0],
                            point.y - vehPos[1],
                            point.z - vehPos[2]);
                // Uninitialised stack CMatrix (0x50 bytes): the
                // original calls Invert into it without a ctor
                // and the dtor afterwards (quirk, TERAMATI).
                // The vehicle matrix ptr is passed through even
                // when null.
                alignas(8) uint8 invMatrix[0x50];
                ExtInvertMatrix(At<void*>(vehicle, 0x18),
                                invMatrix);
                CVector local;
                local.FromMultiply3X3(
                    *reinterpret_cast<const CMatrix*>(invMatrix),
                    rel);
                const float angle = ExtLimitRadianAngle(
                    ExtGetRadianAngleBetweenPoints(normal.x,
                                                   normal.y,
                                                   0.0f, 0.0f));
                const int8 recordIndex = At<int8>(ped, 0x8DC);
                const int32 weaponType = At<int32>(
                    static_cast<uint8*>(static_cast<void*>(ped)) +
                        recordIndex * 0x20,
                    0x730);
                ExtAttachPedToEntity(
                    ped, vehicle, local,
                    static_cast<uint16>(
                        static_cast<int32>(angle)),
                    0.2f, weaponType);
                CTask* result = MakeStandStill(2000);
                ExtMatrixDtor(invMatrix);
                return result; // Say gate skipped (TERAMATI)
            }
        } else if (At<void*>(ped, 0x150)) {
            ExtDettachPedFromEntity(ped);
        }
    }

    CTask* result = subTask;
    const int32 subType = subTask->GetTaskType();
    if (subType == 906 || subType == 903) {
        if (!m_pEntity) {
            if (subTask->MakeAbortable(ped, 1, nullptr))
                result = nullptr;
            if (!m_pEntity)
                return result;
        } else if (TimerOutOfTime(m_seekTimer)) {
            if (subTask->MakeAbortable(ped, 1, nullptr))
                result = m_bPlayTiredAnim ? MakeTired() : nullptr;
            if (!m_pEntity)
                return result;
        } else if (m_scanTimer.m_bIsActive &&
                   TimerOutOfTime(m_scanTimer)) {
            StartTimer(m_scanTimer, m_iPeriod);
            const CVector seekPos = ComputeSeekPos(ped);
            const float dist2 = Dist2DSquared(ped, seekPos);
            // Subtask type is re-read, and anything that is not
            // 906 takes the 903 branch (quirk, TERAMATI).
            if (subTask->GetTaskType() == 906) {
                const float goTo = m_fGoToPointDistance;
                if (goTo != 0.0f &&
                    dist2 < (goTo - 1.0f) * (goTo - 1.0f)) {
                    if (!subTask->MakeAbortable(ped, 1, nullptr))
                        goto sayGate;
                    void* task = ExtTaskNew(0x38);
                    const CVector newSeekPos =
                        ComputeSeekPos(ped);
                    ExtGoToPointCtor(task, m_iMoveState,
                                     newSeekPos, m_fTargetRadius,
                                     m_fSlowDownDistance, false,
                                     false);
                    uint8& flags = At<uint8>(task, 0x30);
                    flags = static_cast<uint8>(
                        (flags & ~0x8) |
                        (m_bTrackingEntity ? 0x8 : 0));
                    return static_cast<CTask*>(task);
                }
                ExtFollowNodeRouteSetTarget(
                    subTask, ped, seekPos, m_fTargetRadius,
                    m_fSlowDownDistance,
                    m_fFollowNodeThresholdHeightChange, false);
            } else {
                uint8& subFlags = At<uint8>(subTask, 0x30);
                if (subFlags & 0x10)
                    goto sayGate;
                const float goTo = m_fGoToPointDistance;
                if (goTo != 0.0f &&
                    dist2 > (goTo + 1.0f) * (goTo + 1.0f)) {
                    if (!subTask->MakeAbortable(ped, 1, nullptr))
                        goto sayGate;
                    void* task = ExtTaskNew(0x78);
                    const CVector newSeekPos =
                        ComputeSeekPos(ped);
                    ExtFollowNodeRouteCtor(
                        task, m_iMoveState, newSeekPos,
                        m_fTargetRadius, m_fSlowDownDistance,
                        m_fFollowNodeThresholdHeightChange, false,
                        -1, true);
                    return static_cast<CTask*>(task);
                }
                // Retarget in place only when something changed;
                // the stored target radius at +0x28 is written
                // but never compared (quirk, TERAMATI).
                if (At<float>(subTask, 0x1C) != seekPos.x ||
                    At<float>(subTask, 0x20) != seekPos.y ||
                    At<float>(subTask, 0x24) != seekPos.z ||
                    At<float>(subTask, 0x2C) !=
                        m_fSlowDownDistance) {
                    At<CVector>(subTask, 0x1C) = seekPos;
                    At<float>(subTask, 0x28) = m_fTargetRadius;
                    At<float>(subTask, 0x2C) =
                        m_fSlowDownDistance;
                    subFlags =
                        static_cast<uint8>(subFlags | 0x4);
                }
            }
        }
    }

sayGate:
    // Occasional phrase when seeking the player from inside
    // the player's group (offsets TERAMATI, names INFERENSI).
    if (m_pEntity && EntityType(m_pEntity) == 3 &&
        ExtIsPlayer(m_pEntity)) {
        void* player = ExtFindPlayerPed(-1);
        const int32 groupId =
            At<int32>(At<void*>(player, 0x540), 0x4C);
        const void* membership =
            pedGroups + groupId * 0x4A0 + 0x10;
        if (ExtIsMember(membership, ped) &&
            static_cast<uint32>(At<int32>(ped, 0x550) - 5) <= 2 &&
            ((frameCounter + At<uint16>(ped, 0x30)) & 0x3FFF) ==
                0) {
            ExtSay(ped, 91, 0, 1.0f, 0, 0, 0);
        }
    }
    return result;
}

// Layout pins (DWARF TERAMATI; see header).
using SeekStandard =
    CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>;
using SeekRadius = CTaskComplexSeekEntity<
    CEntitySeekPosCalculatorRadiusAngleOffset>;
VALIDATE_SIZE(SeekStandard, 0x60);
VALIDATE_SIZE(SeekRadius, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(SeekStandard, m_pEntity, 0x18);
VALIDATE_OFFSET(SeekStandard, m_iMaxSeekTime, 0x20);
VALIDATE_OFFSET(SeekStandard, m_iPeriod, 0x24);
VALIDATE_OFFSET(SeekStandard, m_fTargetRadius, 0x28);
VALIDATE_OFFSET(SeekStandard, m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(SeekStandard, m_fGoToPointDistance, 0x30);
VALIDATE_OFFSET(SeekStandard, m_fFollowNodeThresholdHeightChange,
                0x34);
VALIDATE_OFFSET(SeekStandard, m_scanTimer, 0x38);
VALIDATE_OFFSET(SeekStandard, m_seekTimer, 0x44);
VALIDATE_OFFSET(SeekStandard, m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(SeekStandard, m_iMoveState, 0x58);
VALIDATE_OFFSET(SeekRadius, m_pEntity, 0x18);
VALIDATE_OFFSET(SeekRadius, m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(SeekRadius, m_iMoveState, 0x60);
#pragma GCC diagnostic pop

// Explicit instantiation of exactly the ledger members (the
// ctor/accessors stay inline-only, as in the original).
template CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::~CTaskComplexSeekEntity();
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::Clone() const;
template int32 CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::GetTaskType() const;
template bool CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::MakeAbortable(CPed*, int32, const CEvent*);
template void CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::Serialize();
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateNextSubTask(CPed*);
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateFirstSubTask(CPed*);
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::ControlSubTask(CPed*);
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateSubTask(int32, CPed*) const;
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateTask();
template CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::~CTaskComplexSeekEntity();
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::Clone() const;
template int32 CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::GetTaskType() const;
template bool CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::MakeAbortable(CPed*, int32, const CEvent*);
template void CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::Serialize();
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateNextSubTask(CPed*);
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateFirstSubTask(CPed*);
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::ControlSubTask(CPed*);
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateSubTask(int32, CPed*) const;
template CTask* CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateTask();
