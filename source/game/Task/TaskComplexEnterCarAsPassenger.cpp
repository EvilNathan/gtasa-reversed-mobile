#include "TaskComplexEnterCarAsPassenger.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. The base
// ctor/dtor and CTask::operator new/delete come from
// CTaskComplexEnterCar/CTask (TaskAttack.h via
// TaskComplexFollowNodeRoute.h); the remaining externals
// are reached via asm labels with the original mangled
// names.

namespace {

extern "C" {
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
} // extern "C"

// The int saves go through a malloc'd copy in the
// original; the trailing carry byte is saved from the
// stack instead (TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
void SaveByte(uint8 value) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&value, 1);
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

using Self = CTaskComplexEnterCarAsPassenger;

} // namespace

// 0x600898 (C1/C2): base ctor inlined in the original,
// then the seat is stored over the base default 0.
Self::CTaskComplexEnterCarAsPassenger(
    CVehicle* vehicle, int32 targetSeat,
    bool carryOnAfterFallingOff)
    : CTaskComplexEnterCar(vehicle, false, false, false,
                           carryOnAfterFallingOff) {
    m_iTargetSeat = targetSeat;
}

// 0x5FD860 (D1/D2, folded with the base dtor) /
// D0 0x600940. No members of its own to clean up.
Self::~CTaskComplexEnterCarAsPassenger() {}

// 0x609E84: fresh ctor with vehicle/seat/carry, then the
// move state is copied over (TERAMATI).
CTask* Self::Clone() const {
    Self* clone = new Self(m_pTargetVehicle, m_iTargetSeat,
                           m_bCarryOnAfterFallingOff);
    clone->m_iMoveState = m_iMoveState;
    return clone;
}

// 0x609F50
int32 Self::GetTaskType() const { return 700; }

// 0x609F58: type, vehicle ref (-1 when null), seat,
// carry byte. GetTaskType is called virtually again for
// the check (and a third time on the error path), so a
// mismatched override saves only its type (quirk,
// TERAMATI).
void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 700) {
        ExtClassSerializeError(700, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iTargetSeat);
    SaveByte(m_bCarryOnAfterFallingOff ? 1 : 0);
}

// 0x586E60: vehicle ref, seat, carry byte (any nonzero
// byte is true, TERAMATI).
CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 targetSeat = LoadValue<int32>();
    const uint8 carry = LoadValue<uint8>();
    return new Self(static_cast<CVehicle*>(vehicle), targetSeat,
                    carry != 0);
}
