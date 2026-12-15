#include "TaskSimpleCarSetTempAction.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x708 vehicle*; vehicle+0x4EB autopilot TempAction
// (byte), +0x4EC TempActionFinish (int32; names from
// Vehicles/Vehicle.h, INFERENSI for this TU). The original
// ctor/dtor/Clone inline the base CTaskSimpleCarDrive
// ctor/dtor bodies; calling the base here is the same
// behaviour (base already reversed in TaskSimpleCarDrive.cpp).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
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
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// m_iAction at 0x74 (base tail padding; see header).
int32& ActionOf(CTaskSimpleCarSetTempAction* task) {
    return At<int32>(task, 0x74);
}
int32 ActionOf(const CTaskSimpleCarSetTempAction* task) {
    return *reinterpret_cast<const int32*>(
        reinterpret_cast<const uint8*>(task) + 0x74);
}

void ClearTempAction(CVehicle* vehicle) {
    At<uint8>(vehicle, 0x4EB) = 0;
    // Stamped with now, not now+m_iTime (quirk, TERAMATI).
    At<int32>(vehicle, 0x4EC) =
        static_cast<int32>(timeInMilliseconds);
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

CTaskSimpleCarSetTempAction::CTaskSimpleCarSetTempAction(
    CVehicle* vehicle, int32 action, int32 time)
    : CTaskSimpleCarDrive(vehicle, nullptr, false),
      m_iTime(time) {
    ActionOf(this) = action;
}

CTaskSimpleCarSetTempAction::~CTaskSimpleCarSetTempAction() =
    default;

CTask* CTaskSimpleCarSetTempAction::Clone() const {
    // Base drive/bop state is not copied (quirk, TERAMATI).
    return new CTaskSimpleCarSetTempAction(m_pTargetVehicle,
                                           ActionOf(this),
                                           m_iTime);
}

int32 CTaskSimpleCarSetTempAction::GetTaskType() const {
    return 723;
}

bool CTaskSimpleCarSetTempAction::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    const bool aborted =
        CTaskSimpleCarDrive::MakeAbortable(ped, priority, event);
    if (aborted && m_pTargetVehicle)
        ClearTempAction(m_pTargetVehicle);
    // m_iAction is not cleared here (quirk, TERAMATI).
    return aborted;
}

bool CTaskSimpleCarSetTempAction::ProcessPed(CPed* ped) {
    if (!m_pTargetVehicle) {
        m_pTargetVehicle = At<CVehicle*>(ped, 0x708);
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(&m_pTargetVehicle));
    }
    const bool finished = CTaskSimpleCarDrive::ProcessPed(ped);
    CVehicle* vehicle = m_pTargetVehicle;
    if (finished) {
        if (!vehicle)
            return false;
        ClearTempAction(vehicle);
        return true;
    }
    if (!vehicle)
        return false;
    if (ActionOf(this) != 0) {
        // Truncated to the TempAction byte (quirk, TERAMATI);
        // m_iTime is kept after firing (quirk, TERAMATI).
        At<uint8>(vehicle, 0x4EB) =
            static_cast<uint8>(ActionOf(this));
        At<int32>(vehicle, 0x4EC) =
            m_iTime + static_cast<int32>(timeInMilliseconds);
        ActionOf(this) = 0;
        return false;
    }
    return At<uint8>(vehicle, 0x4EB) == 0;
}

void CTaskSimpleCarSetTempAction::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 723) {
        ExtClassSerializeError(723, GetTaskType());
        return;
    }
    // No null check / -1 substitution (quirk, TERAMATI).
    SaveValue<int32>(ExtGetVehicleRef(m_pTargetVehicle));
    SaveValue<int32>(ActionOf(this));
    SaveValue<int32>(m_iTime);
}

CTask* CTaskSimpleCarSetTempAction::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const int32 action = LoadValue<int32>();
    const int32 time = LoadValue<int32>();
    return new CTaskSimpleCarSetTempAction(vehicle, action, time);
}
