// CTaskSimpleDrown — see TaskSimpleDrown.h. Bodies
// reimplemented from the arm64 disassembly at 0x5EFEAC
// (D1/D2, folded onto CTaskSimpleDie), 0x5F0800..0x5F0920
// (ctor/D0/ProcessPed) and 0x5FAB30..0x5FAC48
// (Clone/GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// The original ctor/Clone inline the CTaskSimpleDie ctor
// (group 0, anim 140, blendDelta 4.0f, animSpeed 0.0f,
// flags 0, hierarchy and m_pAnim null, 0x2C byte &= 0xFC,
// TERAMATI); here they call the reversed base ctor with
// those constants, same stores. CPed fields are reached by
// raw offset (each noted); other externals via asm labels
// with the original mangled names.

#include "TaskSimpleDrown.h"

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
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

} // namespace

CTaskSimpleDrown::CTaskSimpleDrown()
    : CTaskSimpleDie(static_cast<AssocGroupId>(0),
                     static_cast<AnimationId>(140), 4.0f, 0.0f),
      m_bFirstTime(true) {}

CTaskSimpleDrown::~CTaskSimpleDrown() = default;

CTask* CTaskSimpleDrown::Clone() const {
    // Fresh task: nothing carries over (quirk, TERAMATI).
    return new CTaskSimpleDrown();
}

int32 CTaskSimpleDrown::GetTaskType() const { return 213; }

bool CTaskSimpleDrown::ProcessPed(CPed* ped) {
    if (m_bFirstTime) {
        ExtSetPedState(ped, 54);
        // Ped flag qword at +0x584: clear bit 9 only
        // (TERAMATI; bit name BELUM TERBUKTI).
        At<uint64>(ped, 0x584) &= ~uint64(0x200);
        if (ExtFindPlayerPed(-1) == ped)
            ExtIncrementStat(170, 1.0f);
        m_bFirstTime = false;
    }
    // Result discarded in the original (TERAMATI).
    CTaskSimpleDie::ProcessPed(ped);
    return false;
}

void CTaskSimpleDrown::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(type));
    std::memcpy(buf, &type, sizeof(type));
    ExtSaveData(buf, static_cast<int32>(sizeof(type)));
    std::free(buf);
    if (GetTaskType() != 213)
        ExtClassSerializeError(213, GetTaskType());
}
