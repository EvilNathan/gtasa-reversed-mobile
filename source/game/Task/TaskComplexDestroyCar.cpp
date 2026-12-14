#include "TaskComplexDestroyCar.h"

#include <cstdlib>
#include <cstring>

#include "TaskComplexLeaveCar.h" // already reversed (704)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x585 byte (bit 0 = in vehicle, INFERENSI), +0x708
// vehicle ptr, +0x730 weapon records (0x20 stride, ammo int
// at +0x0C), +0x8DC signed byte current weapon slot index;
// vehicle +0x634 float health (INFERENSI, same offset other
// reversed tasks compare against 0).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
// The int overload, not eWeaponType (TERAMATI from the PLT
// relocation); the argument is a weapon slot index here.
void ExtSetCurrentWeapon(void* ped, int32 slot)
    asm("_ZN4CPed16SetCurrentWeaponEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");

// Weak vtable references for the inline-constructed subtasks,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexFollowNodeRoute.cpp).
extern char vtDestroyCarMelee[]
    asm("_ZTV27CTaskComplexDestroyCarMelee")
    __attribute__((weak));
extern char vtDestroyCarArmed[]
    asm("_ZTV27CTaskComplexDestroyCarArmed")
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

using Self = CTaskComplexDestroyCar;

// ped+0x730 + slot*0x20, slot is the signed byte at +0x8DC.
const void* CurrentWeapon(const CPed* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return static_cast<const uint8*>(static_cast<const void*>(ped)) +
           0x730 + slot * 0x20;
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

} // namespace

Self::CTaskComplexDestroyCar(CVehicle* targetVehicle,
                             uint32 duckingConditions,
                             uint32 timeToDuck,
                             uint32 percentageDuckChance)
    : m_pTargetVehicle(targetVehicle),
      m_nDuckingConditions(duckingConditions),
      m_nTimeToDuck(timeToDuck),
      m_nPercentageDuckChance(percentageDuckChance) {
    // m_bNewTarget deliberately left uninitialised (quirk).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexDestroyCar() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_nDuckingConditions,
                    m_nTimeToDuck, m_nPercentageDuckChance);
}

int32 Self::GetTaskType() const { return 1003; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 1 || priority == 2)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 1005: { // CTaskComplexDestroyCarArmed, inline ctor
                 // (TERAMATI). Bytes 0x18..0x1F and 0x65..0x67
                 // stay uninitialised (quirk).
        void* task = ExtTaskNew(0x78);
        ExtTaskComplexCtor(task);
        SetVTable(task, vtDestroyCarArmed);
        At<void*>(task, 0x20) = m_pTargetVehicle;
        std::memset(static_cast<uint8*>(task) + 0x28, 0, 0x3D);
        At<int32>(task, 0x68) = -1;
        At<uint32>(task, 0x6C) = m_nDuckingConditions;
        At<uint32>(task, 0x70) = m_nTimeToDuck;
        At<uint32>(task, 0x74) = m_nPercentageDuckChance;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x20));
        return static_cast<CTask*>(task);
    }
    case 1004: { // CTaskComplexDestroyCarMelee, inline ctor
                 // (TERAMATI). Bytes 0x1A..0x1F and 0x38..0x3B
                 // stay uninitialised (quirk).
        void* task = ExtTaskNew(0x48);
        ExtTaskComplexCtor(task);
        SetVTable(task, vtDestroyCarMelee);
        At<uint16>(task, 0x18) = 0;
        At<void*>(task, 0x20) = m_pTargetVehicle;
        std::memset(static_cast<uint8*>(task) + 0x28, 0, 0x10);
        At<int32>(task, 0x3C) = 0;
        At<int32>(task, 0x40) = 0;
        At<int32>(task, 0x44) = -1;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x20));
        return static_cast<CTask*>(task);
    }
    case 704: // Leave the ped's current vehicle, not the
              // target vehicle (TERAMATI).
        return new CTaskComplexLeaveCar(
            At<CVehicle*>(ped, 0x708), 0, 0, true, false);
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 type = m_pSubTask->GetTaskType();
    int32 next;
    if (type == 208 || type == 1004 || type == 1005 ||
        type == 1008)
        next = 1302;
    else if (type == 703 || type == 704)
        next = ExtIsTypeMelee(CurrentWeapon(ped)) ? 1004 : 1005;
    else
        return nullptr;
    // Null ped, not the argument (quirk, TERAMATI).
    return CreateSubTask(next, nullptr);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_bNewTarget = false;
    if (!m_pTargetVehicle)
        return nullptr;
    void* pedVehicle = At<void*>(ped, 0x708);
    if (pedVehicle && (At<uint8>(ped, 0x585) & 1))
        return CreateSubTask(704, ped);
    // The original duplicates the 1004/1005 inline ctors here
    // instead of calling CreateSubTask; same result, neither
    // uses the ped (TERAMATI).
    return CreateSubTask(
        ExtIsTypeMelee(CurrentWeapon(ped)) ? 1004 : 1005, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetVehicle ||
        At<float>(m_pTargetVehicle, 0x634) <= 0.0f)
        return nullptr;
    if (m_bNewTarget)
        return CreateFirstSubTask(ped); // virtual, slot 11
    const int32 type = m_pSubTask->GetTaskType();
    int32 next;
    if (type == 1004) {
        if (ExtIsTypeMelee(CurrentWeapon(ped)))
            return m_pSubTask;
        next = 1005;
    } else if (type == 1005) {
        const int32 slot = At<int8>(ped, 0x8DC);
        if (At<int32>(ped, 0x73C + slot * 0x20) != 0)
            return m_pSubTask;
        if (ExtIsPlayer(ped))
            return m_pSubTask;
        // Switch to the first slot (of 13) that still has
        // ammo; the current slot is rescanned too (TERAMATI).
        for (int32 i = 0; i < 13; ++i) {
            if (At<int32>(ped, 0x73C + i * 0x20) > 0) {
                ExtSetCurrentWeapon(ped, i);
                return m_pSubTask;
            }
        }
        ExtSetCurrentWeapon(ped, 0);
        next = 1004;
    } else {
        return m_pSubTask;
    }
    if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return CreateSubTask(next, ped);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1003) {
        ExtClassSerializeError(1003, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<uint32>(m_nDuckingConditions);
    SaveValue<uint32>(m_nTimeToDuck);
    SaveValue<uint32>(m_nPercentageDuckChance);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const uint32 duckingConditions = LoadValue<uint32>();
    const uint32 timeToDuck = LoadValue<uint32>();
    const uint32 percentageDuckChance = LoadValue<uint32>();
    return new Self(static_cast<CVehicle*>(vehicle),
                    duckingConditions, timeToDuck,
                    percentageDuckChance);
}
