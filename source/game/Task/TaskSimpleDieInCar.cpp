// CTaskSimpleDieInCar — see TaskSimpleDieInCar.h. Bodies
// reimplemented from the arm64 disassembly at 0x584B80
// (CreateTask), 0x5EFEAC..0x5F0288 (dtor/ctor/ProcessPed)
// and 0x5FA868..0x5FA9E0 (Clone/GetTaskType/Serialize) of
// the locked target build. Reversed, NOT verified on device.
//
// The original ctor/Clone inline the CTaskSimpleDie ctor
// (blendDelta 4.0f, animSpeed 0.0f, flags 0, hierarchy and
// m_pAnim null, 0x2C byte &= 0xFC, TERAMATI); here they call
// the reversed base ctor with those constants, same stores.
// Externals are reached via asm labels with the original
// mangled names.

#include "TaskSimpleDieInCar.h"

#include <cstdlib>

namespace {

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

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

CTaskSimpleDieInCar::CTaskSimpleDieInCar(AssocGroupId animGroup,
                                         AnimationId animID)
    : CTaskSimpleDie(animGroup, animID, 4.0f, 0.0f) {}

CTaskSimpleDieInCar::~CTaskSimpleDieInCar() {}

CTask* CTaskSimpleDieInCar::Clone() const {
    // Only group/anim carry over (quirk, TERAMATI).
    return new CTaskSimpleDieInCar(m_animGroup, m_animID);
}

int32 CTaskSimpleDieInCar::GetTaskType() const { return 214; }

bool CTaskSimpleDieInCar::ProcessPed(CPed* ped) {
    // Result discarded in the original (TERAMATI).
    CTaskSimpleDie::ProcessPed(ped);
    return false;
}

void CTaskSimpleDieInCar::Serialize() {
    SaveValue(GetTaskType());
    if (GetTaskType() != 214) {
        ExtClassSerializeError(214, GetTaskType());
        return;
    }
    SaveValue(m_animGroup);
    SaveValue(m_animID);
}

CTask* CTaskSimpleDieInCar::CreateTask() {
    const AssocGroupId animGroup = LoadValue<AssocGroupId>();
    const AnimationId animID = LoadValue<AnimationId>();
    return new CTaskSimpleDieInCar(animGroup, animID);
}
