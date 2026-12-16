#include "TaskComplexOpenDriverDoor.h"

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
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

// The int saves go through a malloc'd copy in the
// original (TERAMATI).
void SaveInt(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

using Self = CTaskComplexOpenDriverDoor;

} // namespace

// 0x600964 (C1/C2): base ctor inlined in the original
// with flags 0x3, then the seat is stored over the base
// default 0.
Self::CTaskComplexOpenDriverDoor(CVehicle* vehicle)
    : CTaskComplexEnterCar(vehicle, true, true, false,
                           false) {
    m_iTargetSeat = 10;
}

// 0x5FD860 (D1/D2, folded with the base dtor) /
// D0 0x600A00. No members of its own to clean up.
Self::~CTaskComplexOpenDriverDoor() {}

// 0x60A0CC: fresh ctor with the vehicle, then the move
// state is copied over (TERAMATI); everything else
// resets to ctor defaults.
CTask* Self::Clone() const {
    Self* clone = new Self(m_pTargetVehicle);
    clone->m_iMoveState = m_iMoveState;
    return clone;
}

// 0x60A188
int32 Self::GetTaskType() const { return 722; }

// 0x60A190: type, then vehicle ref (-1 when null).
// GetTaskType is called virtually again for the check
// (and a third time on the error path), so a mismatched
// override saves only its type (quirk, TERAMATI).
void Self::Serialize() {
    SaveInt(GetTaskType());
    if (GetTaskType() != 722) {
        ExtClassSerializeError(722, GetTaskType());
        return;
    }
    SaveInt(m_pTargetVehicle
                ? ExtGetVehicleRef(m_pTargetVehicle)
                : -1);
}
