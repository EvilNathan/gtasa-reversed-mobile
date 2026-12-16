// CTaskSimpleDrownInCar — see TaskSimpleDrownInCar.h. Bodies
// reimplemented from the arm64 disassembly at 0x5F0920..
// 0x5F0A24 (ctor/dtor/ProcessPed) and 0x5FAC48..0x5FAD3C
// (Clone/GetTaskType/MakeAbortable/Serialize) of the locked
// target build. Reversed, NOT verified on device.
//
// CPed/CVehicle fields are reached by raw offset (each noted);
// other externals via asm labels with the original mangled
// names.

#include "TaskSimpleDrownInCar.h"

#include <cstdlib>
#include <cstring>

namespace {

template <typename T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void ExtIncrementStat(uint16 stat, float value)
    asm("_ZN6CStats13IncrementStatEtf");
void ExtEventDeathCtor(void* self, bool hasDrowned)
    asm("_ZN11CEventDeathC1Eb");
void ExtEventDeathDtor(void* self) asm("_ZN11CEventDeathD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

} // namespace

CTaskSimpleDrownInCar::CTaskSimpleDrownInCar() = default;

CTaskSimpleDrownInCar::~CTaskSimpleDrownInCar() = default;

CTask* CTaskSimpleDrownInCar::Clone() const {
    return new CTaskSimpleDrownInCar();
}

int32 CTaskSimpleDrownInCar::GetTaskType() const { return 216; }

bool CTaskSimpleDrownInCar::MakeAbortable(CPed* /*ped*/,
                                          int32 /*priority*/,
                                          const CEvent* /*event*/) {
    return false;
}

bool CTaskSimpleDrownInCar::ProcessPed(CPed* ped) {
    ExtSetPedState(ped, 54);
    // Ped flag qword at +0x584: clear bit 9 only (TERAMATI;
    // bit name BELUM TERBUKTI).
    At<uint64>(ped, 0x584) &= ~uint64(0x200);
    if (ExtFindPlayerPed(-1) == ped)
        ExtIncrementStat(170, 1.0f);
    // Second FindPlayerPed(-1) call in the original (quirk).
    if (ExtFindPlayerPed(-1) == ped) {
        // Vehicle ptr at ped+0x708, dereferenced unchecked;
        // byte at +0x5A (m_info INFERENSI) becomes
        // 0x48 | (old & 7) (TERAMATI bfxil).
        void* vehicle = At<void*>(ped, 0x708);
        uint8& info = At<uint8>(vehicle, 0x5A);
        info = static_cast<uint8>(0x48 | (info & 7));
    }
    // Stack CEventDeath(true), size 0x18 (DWARF), added to the
    // event group at intelligence+0xC8 (intelligence ptr at
    // ped+0x538, unchecked), persistent=false.
    alignas(8) char event[0x18];
    ExtEventDeathCtor(event, true);
    void* intelligence = At<void*>(ped, 0x538);
    ExtEventGroupAdd(static_cast<char*>(intelligence) + 0xC8,
                     event, false);
    ExtEventDeathDtor(event);
    return true;
}

void CTaskSimpleDrownInCar::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(type));
    std::memcpy(buf, &type, sizeof(type));
    ExtSaveData(buf, static_cast<int32>(sizeof(type)));
    std::free(buf);
    if (GetTaskType() != 216)
        ExtClassSerializeError(216, GetTaskType());
}
