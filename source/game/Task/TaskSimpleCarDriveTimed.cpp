#include "TaskSimpleCarDriveTimed.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The original
// Clone/CreateTask inline the ctor (base CTaskSimpleCarDrive
// C2 with utility=nullptr, driveAnyCar=false — bool is `b`
// in the mangling, TERAMATI — then m_iTime, timer zeroes,
// vtable); constructing through the inline ctor here is the
// same behaviour. ProcessPed tail-calls the base
// CTaskSimpleCarDrive::ProcessPed (0x604DD0) when the timer
// has not expired.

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
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// m_iTime at 0x74 (base tail padding; see header).
int32 TimeOf(const CTaskSimpleCarDriveTimed* task) {
    return *reinterpret_cast<const int32*>(
        reinterpret_cast<const uint8*>(task) + 0x74);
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

using Self = CTaskSimpleCarDriveTimed;

} // namespace

// 0x3FEFE8 (weak in the locked build): operator new(0x88),
// inline ctor with the stored vehicle/m_iTime. Base drive/
// bop state and the timer are not copied (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, TimeOf(this));
}

// 0x3FF044 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 719;
}

// 0x3FF04C (weak). The type is re-checked against the
// hard-coded 719 (GetTaskType called twice on the match
// path, three times on the mismatch path, quirk TERAMATI);
// a null vehicle saves -1 instead of calling
// GettPoolVehicleRef (TERAMATI).
__attribute__((weak)) void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 719) {
        ExtClassSerializeError(719, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(TimeOf(this));
}

// 0x3FF18C (weak). Timer arithmetic inlined in the original
// (TERAMATI): Start(m_iTime) when inactive — without
// clearing m_bIsStopped, so the stopped check right after
// also resumes a just-started timer (start=now again, full
// duration kept, quirk); a stopped active timer resumes the
// same way. Out of time is the unsigned comparison
// start+duration <= now; the resume path compares against
// the same clock read that reset the start, the other paths
// read the clock again for the comparison. Expired returns
// true without calling the base; otherwise the base
// ProcessPed result is returned as-is.
__attribute__((weak)) bool Self::ProcessPed(CPed* ped) {
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
        m_timer.m_iDuration = TimeOf(this);
    }
    uint32 now;
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        now = timeInMilliseconds;
        m_timer.m_iStartTime = static_cast<int32>(now);
    } else {
        now = timeInMilliseconds;
    }
    if (static_cast<uint32>(m_timer.m_iStartTime) +
            static_cast<uint32>(m_timer.m_iDuration) <=
        now)
        return true;
    return CTaskSimpleCarDrive::ProcessPed(ped);
}

// 0x587B60 (weak). Loads the vehicle pool ref (-1 = null,
// no GetVehicle call) and then m_iTime, in that order
// (TERAMATI); the timer starts zeroed via the ctor.
__attribute__((weak)) CTask* Self::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const int32 time = LoadValue<int32>();
    return new Self(vehicle, time);
}
