#include "TaskComplexEnterCarAsPassengerWait.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x585 flag byte (bit 0 = in vehicle, INFERENSI from
// the other task classes), +0x538 task-manager holder ptr
// (FindActiveTaskByType is called on holder+8), +0x708
// current vehicle ptr (name INFERENSI); vehicle +0x8
// position fallback, +0x18 matrix ptr (position at
// matrix+0x30), +0x32 model index (int16). The 903 subtask
// fields retargeted by ControlSubTask: target +0x1C,
// radius +0x28, slow-down +0x2C, flag byte +0x30 (bit 2 =
// new target; layout cross-checked against
// TaskComplexGoToPointAndStandStill.h). Virtual slot
// called raw: subtask GetTaskType 5 (0x28). Bool results
// are tested as bit 0 only (TERAMATI), hence the uint8
// return types below. Subtask/ped/vehicle pointers are
// dereferenced without null checks in CreateNextSubTask,
// CreateFirstSubTask and ControlSubTask (quirk, TERAMATI).
// Inline subtask layouts (size / fields written; the rest
// stays uninitialised, quirk TERAMATI):
// - 712 CTaskComplexEnterCarAsPassengerTimed 0x40: vehicle
//   +0x18, time int +0x20 = -1, seat int +0x24 = door from
//   ComputeTargetDoorToEnterAsPassenger(vehicle, 0) when
//   m_bForceFrontSeat else -1, carry byte +0x28 = 1, move
//   state int +0x2C = 6 then overwritten with m_iMoveState,
//   timer qword +0x30 = 0, halfword +0x38 = 0; bytes
//   +0x29..0x2B and +0x3A..0x3F untouched.
// - 719 CTaskSimpleCarDriveTimed 0x88: the
//   CTaskSimpleCarDrive inline ctor (vehicle +0x10,
//   zeroes +0x18/+0x20/+0x28, halfword +0x30 = 0, int
//   +0x34 = -1, qword +0x50 = 0, int +0x58 = 0, zeroes
//   +0x60..0x6D, flag byte +0x70 keeps bits 6-7, sets
//   bit 3, clears the rest), then the Timed vtable and
//   zeroes +0x74..0x81; +0x38..0x4F, +0x5C..0x5F,
//   +0x6E..0x73 and +0x82..0x87 untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int32 ExtComputeTargetDoor(const void* vehicle, int32 seat)
    asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassenger"
        "ERK8CVehiclei");
uint8 ExtComputeClosestSurfacePoint(const void* ped,
                                    const void* vehicle,
                                    float* out)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePoint"
        "ERK4CPedR7CEntityR7CVector");
void ExtWaitUntilCtor(void* self, void* ped)
    asm("_ZN30CTaskSimpleWaitUntilPedIsInCarC1EP4CPed");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float a,
                       float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtGoToAndStandCtor(void* self, int32 moveState,
                         const float* target, float radius,
                         float slowDown, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
uint8 ExtIsPassenger(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
uint8 ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindActiveTaskByType(const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void ExtSay(void* ped, uint16 event, uint32 a, float volume,
            uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern float ms_fSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE");
extern float ms_fHeadingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float ms_fHeadingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern void* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from
// TaskComplexScreamInCarThenLeave.cpp).
extern char vtSimpleCarDrive[] asm("_ZTV19CTaskSimpleCarDrive")
    __attribute__((weak));
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed") __attribute__((weak));
extern char vtEnterCarAsPassengerTimed[]
    asm("_ZTV36CTaskComplexEnterCarAsPassengerTimed")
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

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

using Self = CTaskComplexEnterCarAsPassengerWait;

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

int32 SubTaskType(const CTask* subTask) { // slot 5, no null check
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(subTask, 0);
    return reinterpret_cast<TypeFn>(vtable[5])(subTask);
}

// Vehicle position: matrix+0x30, or vehicle+0x8 without a
// matrix (TERAMATI).
const float* VehiclePos(const void* vehicle) {
    const void* matrix = At<const void*>(vehicle, 0x18);
    return matrix ? reinterpret_cast<const float*>(
                        static_cast<const uint8*>(matrix) + 0x30)
                  : reinterpret_cast<const float*>(
                        static_cast<const uint8*>(vehicle) + 0x8);
}

// Model radius term of the 903 fallback target:
// ms_modelInfoPtrs[modelIndex]->+0x30 -> float +0x24
// (TERAMATI; the field names are BELUM TERBUKTI).
float ModelRadius(const void* vehicle) {
    const int16 modelIndex = At<int16>(vehicle, 0x32);
    const void* info = ms_modelInfoPtrs[modelIndex];
    const void* col = At<const void*>(info, 0x30);
    return At<float>(col, 0x24);
}

// Type 712, inline CTaskComplexEnterCarAsPassengerTimed
// (vehicle, seat, -1, true) with the move state copied
// over. The door is computed before the allocation when
// forcing the front seat (TERAMATI).
CTask* MakeEnterCarTimed(const Self* self) {
    const int32 seat = self->m_bForceFrontSeat
        ? ExtComputeTargetDoor(self->m_pTargetVehicle, 0)
        : -1;
    void* task = ExtTaskNew(0x40);
    void* vehicle = self->m_pTargetVehicle;
    ExtTaskComplexCtor(task);
    SetVTable(task, vtEnterCarAsPassengerTimed);
    At<void*>(task, 0x18) = vehicle;
    At<int32>(task, 0x20) = -1;
    At<int32>(task, 0x24) = seat;
    At<uint8>(task, 0x28) = 1;
    At<int32>(task, 0x2C) = 6;
    At<uint16>(task, 0x38) = 0;
    At<uint64>(task, 0x30) = 0;
    if (vehicle)
        ExtRegisterReference(vehicle, &At<void*>(task, 0x18));
    At<int32>(task, 0x2C) = self->m_iMoveState;
    return static_cast<CTask*>(task);
}

// Type 719, inline CTaskSimpleCarDriveTimed ctor (the
// drive-any-car flag clear is INFERENSI from the flag
// byte; the writes themselves are TERAMATI).
CTask* MakeCarDriveTimed(const Self* self) {
    void* task = ExtTaskNew(0x88);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtSimpleCarDrive);
    void* vehicle = self->m_pTargetVehicle;
    At<void*>(task, 0x10) = vehicle;
    uint8 flags = At<uint8>(task, 0x70);
    At<void*>(task, 0x20) = nullptr;
    At<void*>(task, 0x28) = nullptr;
    At<uint16>(task, 0x30) = 0;
    At<void*>(task, 0x18) = nullptr;
    flags = static_cast<uint8>((flags & 0xC3) | 0x8);
    std::memset(static_cast<uint8*>(task) + 0x60, 0, 0xE);
    At<uint8>(task, 0x70) = flags;
    if (vehicle) {
        ExtRegisterReference(vehicle, &At<void*>(task, 0x10));
        flags = At<uint8>(task, 0x70); // reloaded, TERAMATI
    }
    At<uint8>(task, 0x70) = static_cast<uint8>(flags & 0xFC);
    At<int32>(task, 0x58) = 0;
    At<int32>(task, 0x34) = -1;
    At<uint64>(task, 0x50) = 0;
    SetVTable(task, vtCarDriveTimed);
    std::memset(static_cast<uint8*>(task) + 0x74, 0, 0xE);
    return static_cast<CTask*>(task);
}

// Type 903: go to the closest surface point of the vehicle
// (radius 1.5), or to the vehicle position with radius
// model radius + 1.5 when there is no surface point.
CTask* MakeGoToPoint(const Self* self, CPed* ped) {
    float surface[3];
    void* vehicle = self->m_pTargetVehicle;
    if (ExtComputeClosestSurfacePoint(ped, vehicle, surface) & 1) {
        void* task = ExtTaskNew(0x38);
        ExtGoToAndStandCtor(task, self->m_iMoveState, surface,
                            1.5f, ms_fSlowDownDistance, false,
                            false);
        return static_cast<CTask*>(task);
    }
    const float radius = ModelRadius(vehicle) + 1.5f;
    void* task = ExtTaskNew(0x38);
    ExtGoToAndStandCtor(task, self->m_iMoveState,
                        VehiclePos(vehicle), radius,
                        ms_fSlowDownDistance, false, false);
    return static_cast<CTask*>(task);
}

// Type 244: sequence of turn-to-face the vehicle, then
// stand still 1000 ms (TERAMATI).
CTask* MakeFaceAndStand(const Self* self) {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    void* turn = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(turn, self->m_pTargetVehicle,
                      ms_fHeadingChangeRateFrac,
                      ms_fHeadingTolerance);
    ExtSequenceAddTask(sequence, turn);
    void* stand = ExtTaskNew(0x28);
    ExtStandStillCtor(stand, 1000, false, false, 8.0f);
    ExtSequenceAddTask(sequence, stand);
    return static_cast<CTask*>(sequence);
}

} // namespace

Self::CTaskComplexEnterCarAsPassengerWait(CVehicle* vehicle,
                                          CPed* waitForPed,
                                          bool forceFrontSeat,
                                          int32 moveState)
    : m_pTargetVehicle(vehicle), m_pWaitForPed(waitForPed),
      m_iEnterCarFails(0), m_bForceFrontSeat(forceFrontSeat),
      m_iMoveState(moveState), m_bPlayedSample(false) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pWaitForPed)
        ExtRegisterReference(
            m_pWaitForPed,
            reinterpret_cast<void**>(&m_pWaitForPed));
}

Self::~CTaskComplexEnterCarAsPassengerWait() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pWaitForPed)
        ExtCleanUpOldReference(
            m_pWaitForPed,
            reinterpret_cast<void**>(&m_pWaitForPed));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_pWaitForPed,
                    m_bForceFrontSeat, m_iMoveState);
}

int32 Self::GetTaskType() const { return 718; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return CreateSubTask(1302, ped);
    switch (SubTaskType(m_pSubTask)) {
    case 719:
        return CreateSubTask(1302, ped);
    case 833:
    case 244:
        return CreateSubTask(m_pTargetVehicle ? 712 : 1302, ped);
    case 903:
        return CreateSubTask(m_pWaitForPed ? 833 : 1302, ped);
    case 712: {
        if (At<uint8>(ped, 0x585) & 1)
            return CreateSubTask(1302, ped);
        // The count is incremented and stored even on the
        // giving-up path; the comparison uses the old value
        // (quirk, TERAMATI).
        const int32 fails = m_iEnterCarFails;
        m_iEnterCarFails = fails + 1;
        if (fails > 14)
            return CreateSubTask(1302, ped);
        return CreateSubTask(m_pTargetVehicle ? 244 : 1302, ped);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 244:
        return MakeFaceAndStand(this);
    case 712:
        return MakeEnterCarTimed(this);
    case 719:
        return MakeCarDriveTimed(this);
    case 833: {
        void* task = ExtTaskNew(0x20);
        ExtWaitUntilCtor(task, m_pWaitForPed);
        return static_cast<CTask*>(task);
    }
    case 903:
        return MakeGoToPoint(this, ped);
    default: // includes 1302 (finished)
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Already a passenger of the target vehicle: sit in it.
    // ped+0x708 is dereferenced only when the in-vehicle
    // bit is set (TERAMATI).
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708) &&
        At<void*>(ped, 0x708) == m_pTargetVehicle &&
        (ExtIsPassenger(m_pTargetVehicle, ped) & 1))
        return CreateSubTask(719, ped);
    if (m_pWaitForPed)
        return CreateSubTask(m_pTargetVehicle ? 903 : 1302, ped);
    return CreateSubTask(m_pTargetVehicle ? 712 : 1302, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_bPlayedSample) {
        // One-shot sample once the player this ped waits
        // for (directly, or as group leader) has an active
        // 807 task. The group path is only taken when
        // m_pWaitForPed is null (TERAMATI); ped+0x538 is
        // dereferenced without a null check (quirk).
        const void* player = nullptr;
        uint16 sample = 0;
        if (m_pWaitForPed) {
            if (ExtIsPlayer(m_pWaitForPed) & 1) {
                player = m_pWaitForPed;
                sample = 35;
            }
        } else if (void* group = ExtGetPedsGroup(ped)) {
            void* leader =
                ExtGetLeader(static_cast<uint8*>(group) + 0x10);
            if (leader && (ExtIsPlayer(leader) & 1)) {
                player = leader;
                sample = 40;
            }
        }
        if (player) {
            const void* holder = At<const void*>(ped, 0x538);
            if (ExtFindActiveTaskByType(
                    static_cast<const uint8*>(holder) + 8, 807)) {
                m_bPlayedSample = true;
                ExtSay(ped, sample, 0, 1.0f, 0, 0, 0);
            }
        }
    }
    if (m_pTargetVehicle && SubTaskType(m_pSubTask) == 903) {
        // Retarget the go-to subtask at the vehicle's
        // closest surface point (radius 0.75), or at the
        // vehicle position (radius model radius + 1.5)
        // without one, but only once it has moved more
        // than 0.025 squared units from the current target
        // (constant at 0x73ABF0, TERAMATI). The radius is
        // not compared, only the target and the slow-down
        // distance (quirk, TERAMATI). What the surface
        // point holds when the computation fails is BELUM
        // TERBUKTI; the distance is still measured to it.
        float surface[3];
        const uint8 hasSurface = ExtComputeClosestSurfacePoint(
            ped, m_pTargetVehicle, surface);
        void* subTask = m_pSubTask;
        float* target =
            reinterpret_cast<float*>(static_cast<uint8*>(subTask) +
                                     0x1C);
        const float dx = surface[0] - target[0];
        const float dy = surface[1] - target[1];
        const float dz = surface[2] - target[2];
        if (dx * dx + dy * dy + dz * dz > 0.025f) {
            const float* point;
            float radius;
            if (hasSurface & 1) {
                point = surface;
                radius = 0.75f;
            } else {
                point = VehiclePos(m_pTargetVehicle);
                radius = ModelRadius(m_pTargetVehicle) + 1.5f;
            }
            if (target[0] != point[0] || target[1] != point[1] ||
                target[2] != point[2] ||
                At<float>(subTask, 0x2C) != ms_fSlowDownDistance) {
                target[0] = point[0];
                target[1] = point[1];
                target[2] = point[2];
                At<float>(subTask, 0x28) = radius;
                At<float>(subTask, 0x2C) = ms_fSlowDownDistance;
                At<uint8>(subTask, 0x30) |= 4;
            }
        }
    }
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 718) {
        ExtClassSerializeError(718, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_pWaitForPed ? ExtGetPedRef(m_pWaitForPed)
                                   : -1);
    SaveValue<bool>(m_bForceFrontSeat);
    SaveValue<int32>(m_iMoveState);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 pedRef = LoadValue<int32>();
    void* waitForPed = pedRef == -1 ? nullptr : ExtGetPed(pedRef);
    const bool forceFrontSeat = LoadValue<bool>();
    const int32 moveState = LoadValue<int32>();
    return new Self(static_cast<CVehicle*>(vehicle),
                    static_cast<CPed*>(waitForPed), forceFrontSeat,
                    moveState);
}
