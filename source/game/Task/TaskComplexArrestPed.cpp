#include "TaskComplexArrestPed.h"

#include <cmath>
#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw field
// offsets used below (semantic names INFERENSI):
//   entity+0x18 matrix ptr, position at matrix+0x30 or
//     entity+0x08 (inlined GetPosition)
//   ped+0x538 intelligence ptr; task manager at +0x08
//   ped+0x540 player-data ptr ptr (byte at *ptr+0x18)
//   ped+0x584 flag qword (bit8 tested), +0x585 bit0 =
//     in vehicle, +0x58C bit6 = surrendering (also the
//     seek-radius selector: set -> 4.0f, clear -> 3.0f)
//   ped+0x6AC health float, +0x708 vehicle ptr,
//     +0x720 int (compared to 6), +0x730 weapon slots
//     (0x20 stride, current slot int8 at +0x8DC)
//   vehicle+0x5A byte (low 3 bits kept, 0x48 set),
//     +0x568 flag qword (bit5 set), +0x734 / +0x738
//     ints (compared to 9/5 and 2/3/4)
//   wanted+0x18 byte (compared to 1)
//   subtask+0x20 byte (bits 1/2, door/drag tasks),
//     subtask+0x5C byte (bit2, seek task)
// External bool results are tested exactly as the
// original does (bit0, or low byte where noted), so
// they are declared returning uint32 here. Neither ped
// nor subtask is null-checked where the original does
// not check it (quirk).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
void ExtDragPedFromCarCtor(void* self, void* target,
                           int32 time)
    asm("_ZN26CTaskComplexDragPedFromCarC1EP4CPedi");
void ExtOpenDriverDoorCtor(void* self, void* vehicle)
    asm("_ZN26CTaskComplexOpenDriverDoorC1EP8CVehicle");
void ExtOpenPassengerDoorCtor(void* self, void* vehicle,
                              int32 door)
    asm("_ZN29CTaskComplexOpenPassengerDoorC1EP8CVehiclei");
void ExtWaitUntilOutCarCtor(void* self, void* target,
                            const float* offset)
    asm("_ZN31CTaskSimpleWaitUntilPedIsOutCarC1EP4CPed"
        "RK7CVector");
void ExtKillPedOnFootCtor(void* self, void* target,
                          int32 a, uint32 b, uint32 c,
                          uint32 d, int32 e)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
void ExtDestroyCarCtor(void* self, void* vehicle,
                       uint32 a, uint32 b, uint32 c)
    asm("_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj");
void* ExtFindActiveTaskByType(const void* taskManager,
                              int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
uint32 ExtIsFalling(const void* task)
    asm("_ZNK24CTaskComplexFallAndGetUp9IsFallingEv");
void ExtSetDownTime(void* task, int32 time)
    asm("_ZN24CTaskComplexFallAndGetUp11SetDownTimeEi");
uint32 ExtIsAlive(const void* ped)
    asm("_ZNK4CPed7IsAliveEv");
uint32 ExtIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
uint32 ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
uint32 ExtCanPedOpenLocks(const void* vehicle,
                          const void* ped)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
uint32 ExtIsUpsideDown(const void* vehicle)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
uint32 ExtIsOnItsSide(const void* vehicle)
    asm("_ZNK8CVehicle11IsOnItsSideEv");
uint32 ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
uint32 ExtDoWeHaveWeaponAvailable(void* ped, int32 type)
    asm("_ZN4CPed23DoWeHaveWeaponAvailableE11eWeaponType");
void ExtSetCurrentWeapon(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
int32 ExtGiveWeapon(void* ped, int32 type, uint32 ammo,
                    bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
int16 ExtPedSay(void* ped, uint16 event, uint32 arg,
                float volume, uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtFindPlayerWanted(int32 player)
    asm("_Z16FindPlayerWantedi");
uint32 ExtIsClosestCop(const void* wanted, void* ped,
                       int32 num)
    asm("_ZNK7CWanted12IsClosestCopEP4CPedi");
uint32 ExtIsRoomForPedToLeaveCar(const void* vehicle,
                                 int32 door, void* pos)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCar"
        "ERK8CVehicleiP7CVector");

// Weak: resolved from the original binary at
// integration; host tests link with these null instead
// of stubbing the vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPos"
        "CalculatorStandardE") __attribute__((weak));
extern char vtSeekCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
    __attribute__((weak));
extern char vtSimpleArrestPed[]
    asm("_ZTV20CTaskSimpleArrestPed")
    __attribute__((weak));
} // extern "C"

template <typename T>
T At(const void* base, std::size_t off) {
    T value;
    std::memcpy(&value,
                static_cast<const uint8*>(base) + off,
                sizeof(T));
    return value;
}
template <typename T>
void Put(void* base, std::size_t off, T value) {
    std::memcpy(static_cast<uint8*>(base) + off, &value,
                sizeof(T));
}

const float* EntityPos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x8;
    return reinterpret_cast<const float*>(base);
}

void* TargetVehicle(const void* target) {
    return At<void*>(target, 0x708);
}
bool TargetInVehicle(const void* target) {
    return (At<uint8>(target, 0x585) & 0x1) != 0;
}
bool TargetSurrendering(const void* target) {
    return (At<uint8>(target, 0x58C) & 0x40) != 0;
}

void* FindActive(const void* target, int32 type) {
    const uint8* intelligence =
        At<const uint8*>(target, 0x538);
    return ExtFindActiveTaskByType(intelligence + 0x8,
                                   type);
}

// Inline CTaskComplexSeekEntity<
// CEntitySeekPosCalculatorStandard> (907), duplicated
// in CreateSubTask and CreateNextSubTask in the
// original (TERAMATI). The flags byte at +0x5C is
// read-modify-written over uninitialised memory
// (quirk); bytes +0x48..+0x4B are untouched.
CTask* MakeSeekEntity(void* target) {
    const float radius =
        TargetSurrendering(target) ? 4.0f : 3.0f;
    void* task = ExtTaskNew(0x60);
    ExtTaskComplexCtor(task);
    Put<void*>(task, 0x0, vtSeekEntity + 0x10);
    Put<void*>(task, 0x18, target);
    Put<int32>(task, 0x20, 50000);
    Put<int32>(task, 0x24, 1000);
    Put<float>(task, 0x28, radius);
    Put<float>(task, 0x2C, 2.0f);
    Put<float>(task, 0x34, 2.0f);
    Put<void*>(task, 0x38, nullptr);
    Put<int16>(task, 0x40, 0);
    Put<int32>(task, 0x44, 0);
    Put<int16>(task, 0x4C, 0);
    Put<void*>(task, 0x50, vtSeekCalculator + 0x10);
    Put<int32>(task, 0x58, 6);
    Put<uint8>(task, 0x5C,
               static_cast<uint8>(
                   (At<uint8>(task, 0x5C) & 0xF0) | 0x3));
    if (target)
        ExtRegisterReference(
            target,
            reinterpret_cast<void**>(
                static_cast<uint8*>(task) + 0x18));
    return static_cast<CTask*>(task);
}

CTask* MakeKillPedOnFoot(void* target) {
    void* task = ExtTaskNew(0x50);
    ExtKillPedOnFootCtor(task, target, -1, 0, 0, 0, 1);
    return static_cast<CTask*>(task);
}

const void* CurrentWeapon(const void* ped) {
    const int8 slot = At<int8>(ped, 0x8DC);
    return static_cast<const uint8*>(ped) + 0x730 +
           slot * 0x20;
}

// Shared by CreateFirstSubTask (with GiveWeapon) and
// ControlSubTask (without); see call sites.
bool CurrentWeaponIsMelee(const void* ped) {
    return (ExtIsTypeMelee(CurrentWeapon(ped)) & 0x1) !=
           0;
}

// Fallen-target distance gate shared by CreateNextSubTask
// (703/907/1000) and ControlSubTask (1000): within
// |dz| <= 2 and 2D distance squared <= 9 the fall task
// is pinned down and the arrest proceeds (1100);
// otherwise farType is created/kept. dz sign differs
// between callers in the original; fabs makes it moot.
bool PinFallenTarget(void* fallTask, const void* target,
                     const void* ped) {
    const float* tp = EntityPos(target);
    const float* pp = EntityPos(ped);
    if (std::fabs(tp[2] - pp[2]) > 2.0f)
        return false;
    const float dx = tp[0] - pp[0];
    const float dy = tp[1] - pp[1];
    if (dx * dx + dy * dy + 0.0f > 9.0f)
        return false;
    ExtSetDownTime(fallTask, 100000);
    return true;
}

using Self = CTaskComplexArrestPed;

} // namespace

Self::CTaskComplexArrestPed(CPed* targetPed)
    : m_pTargetPed(targetPed),
      m_pVehicleAttemptedWithLockedDoor(nullptr) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskComplexArrestPed() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    // Inline ctor in the original: the clone registers
    // the same target again, vehicle-attempted reset.
    return new Self(m_pTargetPed);
}

int32 Self::GetTaskType() const { return 1101; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    return m_pSubTask->MakeAbortable(ped, priority,
                                     event);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    void* target = m_pTargetPed;
    switch (type) {
    case 703: {
        void* task = ExtTaskNew(0x78);
        ExtDragPedFromCarCtor(task, target, 100000);
        return static_cast<CTask*>(task);
    }
    case 722: {
        void* task = ExtTaskNew(0x70);
        ExtOpenDriverDoorCtor(task,
                              TargetVehicle(target));
        return static_cast<CTask*>(task);
    }
    case 728: {
        void* task = ExtTaskNew(0x70);
        ExtOpenPassengerDoorCtor(task,
                                 TargetVehicle(target),
                                 8);
        return static_cast<CTask*>(task);
    }
    case 829: {
        // Offset computed before the allocation.
        const float* tp = EntityPos(target);
        const float* pp = EntityPos(ped);
        const float offset[3] = {tp[0] - pp[0],
                                 tp[1] - pp[1],
                                 tp[2] - pp[2]};
        void* task = ExtTaskNew(0x28);
        ExtWaitUntilOutCarCtor(task, target, offset);
        return static_cast<CTask*>(task);
    }
    case 907:
        return MakeSeekEntity(target);
    case 1000:
        return MakeKillPedOnFoot(target);
    case 1003: {
        void* task = ExtTaskNew(0x38);
        ExtDestroyCarCtor(task, TargetVehicle(target), 0,
                          0, 0);
        return static_cast<CTask*>(task);
    }
    case 1100: {
        void* vehicle = TargetVehicle(target);
        if (vehicle &&
            (ExtIsDriver(vehicle, target) & 0x1)) {
            Put<uint64>(vehicle, 0x568,
                        At<uint64>(vehicle, 0x568) |
                            0x20);
            Put<uint8>(vehicle, 0x5A,
                       static_cast<uint8>(
                           (At<uint8>(vehicle, 0x5A) &
                            0x7) |
                           0x48));
        }
        void* task = ExtTaskNew(0x28);
        ExtTaskSimpleCtor(task);
        Put<void*>(task, 0x0, vtSimpleArrestPed + 0x10);
        Put<void*>(task, 0x10, target);
        Put<uint8>(task, 0x18, 0);
        Put<void*>(task, 0x20, nullptr);
        if (target)
            ExtRegisterReference(
                target,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x10));
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    void* target = m_pTargetPed;
    if (!target)
        return nullptr;
    m_bNewTarget = false;
    if (!TargetInVehicle(target))
        return CreateSubTask(1000, ped);
    void* vehicle = TargetVehicle(target);
    if (At<int32>(vehicle, 0x734) == 9 ||
        At<int32>(vehicle, 0x738) == 2)
        return CreateSubTask(703, ped);
    if (At<int32>(vehicle, 0x738) != 5) {
        if ((ExtIsUpsideDown(vehicle) & 0xFF) != 0)
            return CreateSubTask(1003, ped);
        return CreateSubTask(
            (ExtIsOnItsSide(vehicle) & 0xFF) != 0
                ? 1003
                : 722,
            ped);
    }
    if (CurrentWeaponIsMelee(ped)) {
        if (ExtDoWeHaveWeaponAvailable(ped, 25) & 0x1)
            ExtSetCurrentWeapon(ped, 25);
        else if (ExtDoWeHaveWeaponAvailable(ped, 22) &
                 0x1)
            ExtSetCurrentWeapon(ped, 22);
        else {
            ExtGiveWeapon(ped, 22, 10, false);
            ExtSetCurrentWeapon(ped, 22);
        }
    }
    return CreateSubTask(1003, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    void* target = m_pTargetPed;
    if (!target)
        return nullptr;
    if (TargetSurrendering(target) &&
        m_pSubTask->GetTaskType() != 1100) {
        // GetTaskType is called again here (quirk).
        if (m_pSubTask->GetTaskType() == 907 &&
            (At<uint8>(m_pSubTask, 0x5C) & 0x4))
            return CreateSubTask(1100, ped);
        return MakeSeekEntity(target);
    }
    const int32 type = m_pSubTask->GetTaskType();
    switch (type) {
    case 703: {
        void* fall = FindActive(target, 208);
        if (!fall || !(ExtIsFalling(fall) & 0x1))
            return MakeKillPedOnFoot(target);
        if (At<uint8>(m_pSubTask, 0x20) & 0x4)
            return MakeKillPedOnFoot(target);
        return CreateSubTask(
            PinFallenTarget(fall, target, ped) ? 1100
                                               : 1000,
            ped);
    }
    case 722:
    case 728: {
        if (At<uint8>(m_pSubTask, 0x20) & 0x2) {
            void* vehicle = TargetVehicle(target);
            if (vehicle &&
                (ExtCanPedOpenLocks(vehicle, ped) &
                 0xFF) == 0)
                m_pVehicleAttemptedWithLockedDoor =
                    static_cast<const CVehicle*>(vehicle);
        }
        if (!(ExtIsAlive(target) & 0x1))
            return CreateSubTask(1100, ped);
        if (!TargetInVehicle(target))
            return MakeKillPedOnFoot(target);
        if (At<uint8>(m_pSubTask, 0x20) & 0x2)
            return MakeKillPedOnFoot(target);
        if (FindActive(target, 704))
            return MakeKillPedOnFoot(target);
        return CreateSubTask(1100, ped);
    }
    case 829:
        return MakeKillPedOnFoot(target);
    case 907: {
        void* fall = FindActive(target, 208);
        if (!fall || !(ExtIsFalling(fall) & 0x1))
            return MakeKillPedOnFoot(target);
        if (!(At<uint8>(m_pSubTask, 0x5C) & 0x4))
            return MakeKillPedOnFoot(target);
        return CreateSubTask(
            PinFallenTarget(fall, target, ped) ? 1100
                                               : 1000,
            ped);
    }
    case 1000: {
        if (!(At<float>(target, 0x6AC) > 0.0f)) // NaN too
            return CreateSubTask(1100, ped);
        void* fall = FindActive(target, 208);
        if (fall && (ExtIsFalling(fall) & 0x1))
            return CreateSubTask(
                PinFallenTarget(fall, target, ped)
                    ? 1100
                    : 907,
                ped);
        if (At<int32>(ped, 0x720) == 6)
            return MakeKillPedOnFoot(target);
        if (!(ExtIsPlayer(target) & 0x1))
            return MakeKillPedOnFoot(target);
        const void* playerData =
            At<const void*>(target, 0x540);
        if (At<uint8>(At<const void*>(playerData, 0),
                      0x18) == 0)
            return MakeKillPedOnFoot(target);
        return nullptr;
    }
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    void* target = m_pTargetPed;
    CTask* result = m_pSubTask;
    int32 newType = 200; // keep current subtask
    if (!target) {
        // Skips the Say block below (TERAMATI).
        newType = 1302;
        goto replace;
    }
    if (!(At<float>(target, 0x6AC) > 0.0f)) { // NaN too
        newType = 1302;
    } else if (m_bNewTarget) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            result = CreateFirstSubTask(ped);
    } else if (TargetSurrendering(target) &&
               m_pSubTask->GetTaskType() != 1100 &&
               m_pSubTask->GetTaskType() != 907) {
        newType = 907;
    } else {
        const int32 type = m_pSubTask->GetTaskType();
        void* vehicle = TargetVehicle(target);
        if (type == 703 || type == 1003) {
            newType = TargetInVehicle(target) ? 200
                                              : 1000;
        } else if (type == 722 || type == 728) {
            void* leave = FindActive(target, 704);
            bool waitOut = false;
            if (leave) {
                const float* tp = EntityPos(target);
                const float* pp = EntityPos(ped);
                const float dx = tp[0] - pp[0];
                const float dy = tp[1] - pp[1];
                const float dz = tp[2] - pp[2];
                waitOut =
                    !(dx * dx + dy * dy + dz * dz >= 25.0f) &&
                    (At<uint64>(target, 0x584) & 0x100) !=
                        0;
            }
            if (waitOut) {
                newType = 829;
            } else if (!TargetInVehicle(target)) {
                newType = 1000;
            } else if (type == 722) {
                if ((ExtIsRoomForPedToLeaveCar(vehicle,
                                               10,
                                               nullptr) &
                     0x1) == 0)
                    newType =
                        (ExtIsRoomForPedToLeaveCar(
                             vehicle, 8, nullptr) &
                         0x1)
                            ? 728
                            : 200;
            } else {
                if ((ExtIsRoomForPedToLeaveCar(vehicle,
                                               8,
                                               nullptr) &
                     0x1) == 0) {
                    if (ExtIsRoomForPedToLeaveCar(
                            vehicle, 10, nullptr) &
                        0x1) {
                        newType = 722;
                    } else {
                        if (CurrentWeaponIsMelee(ped)) {
                            if (ExtDoWeHaveWeaponAvailable(
                                    ped, 25) &
                                0x1)
                                ExtSetCurrentWeapon(ped,
                                                    25);
                            else
                                ExtSetCurrentWeapon(ped,
                                                    22);
                        }
                        newType = 1003;
                    }
                }
            }
        } else if (type == 1000) {
            void* fall = FindActive(target, 208);
            if (fall && (ExtIsFalling(fall) & 0x1)) {
                newType =
                    PinFallenTarget(fall, target, ped)
                        ? 1100
                        : 907;
            } else if (TargetInVehicle(target) &&
                       vehicle) {
                if (At<int32>(vehicle, 0x734) == 5 ||
                    static_cast<uint32>(
                        At<int32>(vehicle, 0x738) - 3) <=
                        1) {
                    if (CurrentWeaponIsMelee(ped)) {
                        if (ExtDoWeHaveWeaponAvailable(
                                ped, 25) &
                            0x1)
                            ExtSetCurrentWeapon(ped,
                                                25);
                        else
                            ExtSetCurrentWeapon(ped,
                                                22);
                    }
                    newType = 1003;
                } else if (CurrentWeaponIsMelee(ped) ||
                           (ExtIsClosestCop(
                                ExtFindPlayerWanted(-1),
                                ped, 2) &
                            0x1)) {
                    if (m_pVehicleAttemptedWithLockedDoor !=
                        vehicle) {
                        if (!FindActive(target, 704)) {
                            if (At<int32>(vehicle,
                                          0x734) == 9 ||
                                At<int32>(vehicle,
                                          0x738) == 2)
                                newType = 703;
                            else if ((ExtIsUpsideDown(
                                          vehicle) &
                                      0xFF) != 0)
                                newType = 1003;
                            else
                                newType =
                                    (ExtIsOnItsSide(
                                         vehicle) &
                                     0xFF) != 0
                                        ? 1003
                                        : 722;
                        }
                    }
                } else {
                    newType = 1003;
                }
            }
        }
        // Any other subtask type: keep (200).
    }
    if (target && (ExtIsPlayer(target) & 0x1)) {
        void* wanted = ExtFindPlayerWanted(-1);
        if (At<uint8>(wanted, 0x18) == 1)
            ExtPedSay(ped, 199, 0, 1.0f, 0, 0, 0);
        else
            ExtFindPlayerWanted(-1); // discarded (quirk)
    }
    if (newType == 200)
        return result;
replace:
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return result;
    return CreateSubTask(newType, ped);
}
