// CTaskComplexDieInCar — see TaskComplexDieInCar.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x5F0288..0x5F0800 and 0x5FA9E0..0x5FAB30 of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names from the repo
// headers Ped.h/Vehicle.h/Entity.h where they match):
//   CPed: +0x538 intelligence* (event history at +0x70,
//     event group at +0xC8 inside it), +0x548 CharCreatedBy,
//     +0x585 flag byte (bit0 bInVehicle), +0x590 flag byte
//     (bit7 bForceDieInCar), +0x708 vehicle*.
//   CVehicle: +0x5A m_info byte ((b & 0xF8) == 0x10 tested,
//     status name BELUM TERBUKTI), +0x4EA AutoPilot
//     Mission/TempAction u16, +0x4EC TempActionFinish,
//     +0x500 AutoPilot CruiseSpeed, +0x5A0 pDriver,
//     +0x5A8 pPassengers[], +0x5EC m_nMaxPassengers,
//     +0x738 m_vehicleType.
// Virtual slots called raw: event GetEventType 2, Clone 5,
// deleting dtor 1; vehicle CanPedStepOutCar 58 (0x1D0, name
// TERAMATI from TaskComplexScreamInCarThenLeave), bool
// result tested as low bit only (TERAMATI).
// Inline subtask layouts (ctors inlined here, TERAMATI):
//   705 CTaskComplexLeaveCarAndDie 0x50: LeaveCar ctor
//     (vehicle, 0, 0, false, true), byte +0x2A = 1, vtable
//     overwritten.
//   709 CTaskSimpleCarDrive 0x78: ctor (vehicle, nullptr,
//     false) only.
//   214 CTaskSimpleDieInCar 0x38: +0x10 = 0, anim +0x14 =
//     187 if IsDriver else 188 (names BELUM TERBUKTI),
//     +0x18 qword 0, +0x20 = 0, +0x24 = 4.0f with +0x28 = 0
//     (one qword store), byte +0x2C &= 0xFC, +0x30 = nullptr.

#include "TaskComplexDieInCar.h"

#include <cstdlib>

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void* ExtGetCurrentEvent(const void* history)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtSwitchToRealPhysics(void* vehicle)
    asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle");
int32 ExtGetVehicleAppearance(const void* vehicle)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 door,
                     int32 delay, bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool arg)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtLeaveCarAndDie[]
    asm("_ZTV26CTaskComplexLeaveCarAndDie")
    __attribute__((weak));
extern char vtSimpleDieInCar[] asm("_ZTV19CTaskSimpleDieInCar")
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

using Self = CTaskComplexDieInCar;

// Vehicle slot 58, CanPedStepOutCar; only bit0 is tested.
bool CanPedStepOutCar(void* vehicle) {
    using Fn = uint8 (*)(void*, bool);
    Fn fn = reinterpret_cast<Fn>(At<void*>(At<void*>(vehicle, 0),
                                           0x1D0));
    return fn(vehicle, false) & 1;
}

// Shared by PreparePedVehicleForPedDeath and the inlined
// copy in CreateFirstSubTask (TERAMATI duplicate); returns
// the timer value read so the caller can reuse the exact
// same reading for m_nStartTime.
uint32 PrepareVehicle(void* vehicle) {
    if ((At<uint8>(vehicle, 0x5A) & 0xF8) == 0x10)
        ExtSwitchToRealPhysics(vehicle);
    At<uint8>(vehicle, 0x500) = 0;    // CruiseSpeed
    At<uint16>(vehicle, 0x4EA) = 0x600; // Mission 0, TempAction 6
    const uint32 now = timerNow;
    At<uint32>(vehicle, 0x4EC) = now + 2000; // TempActionFinish
    return now;
}

// 705, inlined identically in CreateSubTask/ControlSubTask.
CTask* MakeLeaveCarAndDie(void* ped) {
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, false,
                    true);
    At<uint8>(task, 0x2A) = 1; // m_bDie
    At<void*>(task, 0) = vtLeaveCarAndDie + 0x10;
    return static_cast<CTask*>(task);
}

// 214, inlined identically in CreateSubTask/ControlSubTask.
CTask* MakeSimpleDieInCar(void* ped) {
    const bool isDriver =
        ExtIsDriver(At<void*>(ped, 0x708), ped);
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<int32>(task, 0x10) = 0;
    At<int32>(task, 0x14) = isDriver ? 187 : 188;
    At<uint64>(task, 0x18) = 0;
    At<int32>(task, 0x20) = 0;
    At<uint64>(task, 0x24) = 0x40800000; // 4.0f, +0x28 = 0
    At<uint8>(task, 0x2C) &= 0xFC;
    At<void*>(task, 0x30) = nullptr;
    At<void*>(task, 0) = vtSimpleDieInCar + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexDieInCar(eWeaponType meansOfDeath)
    : m_eMeansOfDeath(meansOfDeath) {
    m_nStartTime = 0;
    m_nDuration = 0;
    m_bTimerArmed = 0;
    m_bRestartTimer = 0;
    // Bytes 0x26/0x27 stay untouched (quirk, TERAMATI).
}

Self::~CTaskComplexDieInCar() {}

CTask* Self::Clone() const {
    // Timer/flags are not copied; they restart zeroed.
    return new Self(m_eMeansOfDeath);
}

int32 Self::GetTaskType() const { return 215; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Priorities 1 and 2 delegate (no subtask null check);
    // anything else refuses outright (TERAMATI).
    if (static_cast<uint32>(priority - 1) <= 1)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

void Self::PreparePedVehicleForPedDeath(CVehicle* vehicle) const {
    PrepareVehicle(vehicle);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 214:
        return MakeSimpleDieInCar(ped);
    case 705:
        return MakeLeaveCarAndDie(ped);
    case 709: {
        void* task = ExtTaskNew(0x78);
        ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr,
                        false);
        return static_cast<CTask*>(task);
    }
    default: // 1302 included
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    ExtSetPedState(ped, 54);
    void* intelligence = At<void*>(ped, 0x538);
    void* event = ExtGetCurrentEvent(
        static_cast<uint8*>(intelligence) + 0x70);
    if (event) {
        using TypeFn = int32 (*)(const void*);
        TypeFn getType = reinterpret_cast<TypeFn>(
            At<void*>(At<void*>(event, 0), 0x10));
        if (getType(event) == 9) {
            // Forward a clone to every other occupant. The
            // vehicle pointer is dereferenced unchecked and
            // reloaded from the ped each round (TERAMATI).
            auto forward = [event](void* occupant) {
                using CloneFn = void* (*)(const void*);
                CloneFn clone = reinterpret_cast<CloneFn>(
                    At<void*>(At<void*>(event, 0), 0x28));
                void* copy = clone(event);
                At<uint8>(copy, 0xD) = 0;
                ExtEventGroupAdd(
                    static_cast<uint8*>(At<void*>(occupant,
                                                  0x538)) +
                        0xC8,
                    copy, false);
                using DtorFn = void (*)(void*);
                DtorFn dtor = reinterpret_cast<DtorFn>(
                    At<void*>(At<void*>(copy, 0), 0x8));
                dtor(copy);
            };
            void* vehicle = At<void*>(ped, 0x708);
            void* driver = At<void*>(vehicle, 0x5A0);
            if (driver && driver != ped) {
                forward(driver);
                vehicle = At<void*>(ped, 0x708);
            }
            if (At<uint8>(vehicle, 0x5EC) != 0) {
                for (int64 i = 0;; ++i) {
                    void* passenger =
                        At<void*>(vehicle, 0x5A8 + i * 8);
                    if (passenger && passenger != ped) {
                        forward(passenger);
                        vehicle = At<void*>(ped, 0x708);
                    }
                    if (i + 1 >= At<uint8>(vehicle, 0x5EC))
                        break;
                }
            }
        }
    }
    if ((At<uint8>(ped, 0x590) & 0x80) || m_eMeansOfDeath == 51)
        return CreateSubTask(214, ped);
    void* vehicle = At<void*>(ped, 0x708);
    if (static_cast<uint32>(At<int32>(vehicle, 0x738) - 3) < 2)
        return CreateSubTask(214, ped);
    if (CanPedStepOutCar(vehicle))
        return CreateSubTask(705, ped);
    if (ExtGetVehicleAppearance(vehicle) == 1 &&
        At<void*>(vehicle, 0x5A0) == ped) {
        // PreparePedVehicleForPedDeath inlined here, plus
        // the timer arming (TERAMATI).
        m_nStartTime = static_cast<int32>(PrepareVehicle(vehicle));
        m_nDuration = 2000;
        m_bTimerArmed = 1;
        return CreateSubTask(709, ped);
    }
    return CreateSubTask(214, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_pSubTask->GetTaskType() != 709 || !m_bTimerArmed)
        return m_pSubTask;
    uint32 start = static_cast<uint32>(m_nStartTime);
    if (m_bRestartTimer) {
        m_bRestartTimer = 0;
        start = timerNow;
        m_nStartTime = static_cast<int32>(start);
    }
    // Unsigned deadline compare (wrap quirk, TERAMATI).
    if (start + static_cast<uint32>(m_nDuration) > timerNow)
        return m_pSubTask;
    if (At<uint8>(ped, 0x548) == 2 ||
        CanPedStepOutCar(At<void*>(ped, 0x708)))
        return MakeLeaveCarAndDie(ped);
    return MakeSimpleDieInCar(ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 214)
        return CreateSubTask(1302, ped);
    if (type != 705)
        return nullptr;
    if (!At<void*>(ped, 0x708))
        return CreateSubTask(1302, ped);
    // Still in the vehicle: die in car; out: finished.
    return CreateSubTask((At<uint8>(ped, 0x585) & 1) ? 214 : 1302,
                         ped);
}

void Self::Serialize() {
    auto save = [](int32 value) {
        if (useDataFence)
            ExtAddDataFence();
        void* buf = std::malloc(sizeof(int32));
        *static_cast<int32*>(buf) = value;
        ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
        std::free(buf);
    };
    save(GetTaskType());
    if (GetTaskType() != 215) {
        ExtClassSerializeError(215, GetTaskType());
        return;
    }
    save(m_eMeansOfDeath);
}
