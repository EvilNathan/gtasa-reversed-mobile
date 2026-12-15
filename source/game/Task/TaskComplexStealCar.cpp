#include "TaskComplexStealCar.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x28 qword flag bits (bit 0 set by the 1302 path,
// meaning INFERENSI), +0x585 byte (bit 0 = in vehicle,
// INFERENSI), +0x58C qword flag bits (bit 43 set when
// ped+0x720 == 20 after fleeing, meaning BELUM TERBUKTI),
// +0x708 vehicle ptr, +0x720 int32 (compared == 20, meaning
// BELUM TERBUKTI); vehicle +0x4EA byte (set 1), +0x500 byte
// (set 10), +0x568 qword flag bits (bit 51 set), +0x5A0
// driver ped ptr (INFERENSI, captured as m_pOriginalDriver).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetPedAsAutoDriverCtor(void* self, void* vehicle)
    asm("_ZN29CTaskSimpleSetPedAsAutoDriverC1EP8CVehicle");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSay(void* ped, uint16 speech, uint32 delay, float volume,
            uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// Weak vtable references for the inline-constructed subtasks,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexDestroyCar.cpp).
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtEnterCar[] asm("_ZTV20CTaskComplexEnterCar")
    __attribute__((weak));
extern char vtEnterCarAsDriver[]
    asm("_ZTV28CTaskComplexEnterCarAsDriver")
    __attribute__((weak));
extern char vtCarDrive[] asm("_ZTV20CTaskComplexCarDrive")
    __attribute__((weak));
extern char vtCarDriveMissionFleeScene[]
    asm("_ZTV36CTaskComplexCarDriveMissionFleeScene")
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

using Self = CTaskComplexStealCar;

// 202: CTaskSimplePause inline ctor (TERAMATI). Bytes
// 0x1A..0x1B stay uninitialised (quirk).
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<void*>(task, 0x10) = nullptr;
    At<int32>(task, 0x1C) = 0;
    SetVTable(task, vtPause);
    return static_cast<CTask*>(task);
}

// 726: CTaskComplexCarDriveMissionFleeScene inline ctor
// (TERAMATI): built as CTaskComplexCarDrive first (vtable
// swapped at the end, after RegisterReference), cruise speed
// 40.0f at 0x20, 0 at 0x24, 2 at 0x28, byte 1 at 0x2C, byte
// 0 at 0x30, 0 at 0x38, 1 at 0x40. Bytes 0x2D..0x2F,
// 0x31..0x37 and 0x44..0x47 stay uninitialised (quirk).
CTask* MakeFleeScene(CVehicle* targetVehicle) {
    void* task = ExtTaskNew(0x48);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtCarDrive);
    At<void*>(task, 0x18) = targetVehicle;
    At<float>(task, 0x20) = 40.0f;
    At<int32>(task, 0x24) = 0;
    At<int32>(task, 0x28) = 2;
    At<uint8>(task, 0x2C) = 1;
    At<uint8>(task, 0x30) = 0;
    if (targetVehicle)
        ExtRegisterReference(
            targetVehicle,
            reinterpret_cast<void**>(
                static_cast<uint8*>(task) + 0x18));
    At<void*>(task, 0x38) = nullptr;
    At<int32>(task, 0x40) = 1;
    SetVTable(task, vtCarDriveMissionFleeScene);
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

} // namespace

Self::CTaskComplexStealCar(CVehicle* targetVehicle)
    : m_pTargetVehicle(targetVehicle), m_pOriginalDriver(nullptr) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    // m_timer pad bytes 0x2A..0x2F deliberately untouched.
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexStealCar() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pOriginalDriver)
        ExtCleanUpOldReference(
            m_pOriginalDriver,
            reinterpret_cast<void**>(&m_pOriginalDriver));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 702; }

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 1302: // Finished: returns nullptr, but sets bit 0 of
               // ped+0x28 when the ped is not in a vehicle
               // (quirk, TERAMATI).
        if (ped && !(At<uint8>(ped, 0x585) & 1))
            At<uint64>(ped, 0x28) |= 1;
        return nullptr;
    case 827: { // CTaskSimpleSetPedAsAutoDriver, external ctor.
        void* task = ExtTaskNew(0x18);
        ExtSetPedAsAutoDriverCtor(task, m_pTargetVehicle);
        return static_cast<CTask*>(task);
    }
    case 726:
        return MakeFleeScene(m_pTargetVehicle);
    case 701: { // CTaskComplexEnterCarAsDriver, inline ctor
                // (TERAMATI). Built as CTaskComplexEnterCar
                // first (vtable swapped at the end, after
                // RegisterReference). Byte 0x20 keeps its high
                // nibble and gains bit 0; 6 at 0x34, -1.0f at
                // 0x64. Bytes 0x21..0x23, 0x3A..0x47,
                // 0x51..0x57, 0x61..0x63 and 0x68..0x6F stay
                // uninitialised (quirk).
        if (m_pOriginalDriver)
            ExtCleanUpOldReference(
                m_pOriginalDriver,
                reinterpret_cast<void**>(&m_pOriginalDriver));
        if (m_pTargetVehicle) {
            void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
            if (driver) {
                m_pOriginalDriver = static_cast<CPed*>(driver);
                ExtRegisterReference(
                    driver,
                    reinterpret_cast<void**>(&m_pOriginalDriver));
            }
        }
        void* task = ExtTaskNew(0x70);
        ExtTaskComplexCtor(task);
        SetVTable(task, vtEnterCar);
        At<void*>(task, 0x18) = m_pTargetVehicle;
        At<uint8>(task, 0x20) =
            static_cast<uint8>((At<uint8>(task, 0x20) & 0xF0) | 1);
        std::memset(static_cast<uint8*>(task) + 0x24, 0, 0x10);
        At<int32>(task, 0x34) = 6;
        At<uint16>(task, 0x38) = 0;
        At<void*>(task, 0x48) = nullptr;
        At<uint8>(task, 0x50) = 0;
        At<void*>(task, 0x58) = nullptr;
        At<uint8>(task, 0x60) = 0;
        At<float>(task, 0x64) = -1.0f;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x18));
        SetVTable(task, vtEnterCarAsDriver);
        return static_cast<CTask*>(task);
    }
    case 202:
        return MakePause();
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 827) {
        CTask* task = MakeFleeScene(m_pTargetVehicle);
        if (At<int32>(ped, 0x720) == 20) {
            // No null check on the ped's vehicle (TERAMATI).
            void* vehicle = At<void*>(ped, 0x708);
            At<uint64>(vehicle, 0x568) |= uint64(1) << 51;
            At<uint64>(ped, 0x58C) |= uint64(1) << 43;
        }
        return task;
    }
    if (type == 726) {
        if (At<uint8>(ped, 0x585) & 1) {
            void* vehicle = At<void*>(ped, 0x708);
            At<uint8>(vehicle, 0x4EA) = 1;
            At<uint8>(At<void*>(ped, 0x708), 0x500) = 10;
        }
        return nullptr;
    }
    if (type == 701) {
        if (!At<void*>(ped, 0x708) ||
            !(At<uint8>(ped, 0x585) & 1))
            return nullptr;
        void* task = ExtTaskNew(0x18);
        ExtSetPedAsAutoDriverCtor(task, m_pTargetVehicle);
        if (At<int32>(ped, 0x720) == 20)
            ExtSay(ped, 146, 0, 1.0f, 0, 0, 0);
        if (m_pOriginalDriver && !ExtIsPlayer(m_pOriginalDriver))
            ExtSay(m_pOriginalDriver, 145, 0, 1.0f, 0, 0, 0);
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    if (!m_pTargetVehicle)
        return CreateSubTask(202, nullptr);
    m_timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    m_timer.m_iDuration = 10000;
    m_timer.m_bIsActive = 1;
    // m_bIsStopped deliberately not cleared (quirk, TERAMATI).
    // Null ped, not the argument (quirk, TERAMATI).
    return CreateSubTask(701, nullptr);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    if (subTask->GetTaskType() != 701)
        return subTask;
    if (!m_timer.m_bIsActive)
        return subTask;
    uint32 start;
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        start = timeInMilliseconds;
        m_timer.m_iStartTime = static_cast<int32>(start);
    } else {
        start = static_cast<uint32>(m_timer.m_iStartTime);
    }
    // Unsigned comparison: not yet expired (incl. wrap) keeps
    // the subtask (quirk, TERAMATI).
    if (static_cast<uint32>(m_timer.m_iDuration) + start >
        timeInMilliseconds)
        return subTask;
    if (subTask->MakeAbortable(ped, 1, nullptr))
        return MakePause();
    return subTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 702) {
        ExtClassSerializeError(702, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
}
