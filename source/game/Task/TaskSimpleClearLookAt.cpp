// CTaskSimpleClearLookAt — see TaskSimpleClearLookAt.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x5F8020..0x5F80C8 (ctor/dtor/MakeAbortable/ProcessPed) and
// 0x5FCC4C..0x5FCD38 (Clone/GetTaskType/Serialize) of the
// locked target build. Reversed, NOT verified on device.

#include "TaskSimpleClearLookAt.h"

#include <cstdlib>

namespace {

// --- externals (asm labels, original mangled names) ------------
extern "C" {
// bool8 IKChainManager_c::IsLooking(CPed*) — 0x5D3808;
// the original masks the result to a byte (TERAMATI).
uint8 ExtIsLooking(void* manager, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
// void IKChainManager_c::AbortLookAt(CPed*, int) — 0x5D383C
void ExtAbortLookAt(void* manager, void* ped, int32 blendTime)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern char gIkChainMan[] asm("g_ikChainMan");
} // extern "C"

} // namespace

CTaskSimpleClearLookAt::CTaskSimpleClearLookAt() = default;

CTaskSimpleClearLookAt::~CTaskSimpleClearLookAt() = default;

CTask* CTaskSimpleClearLookAt::Clone() const {
    // Original: CTask::operator new(0x10), base ctor, vptr —
    // exactly a default-constructed copy (TERAMATI).
    return new CTaskSimpleClearLookAt();
}

int32 CTaskSimpleClearLookAt::GetTaskType() const {
    return 270;
}

bool CTaskSimpleClearLookAt::MakeAbortable(CPed*, int32,
                                           const CEvent*) {
    return true;
}

bool CTaskSimpleClearLookAt::ProcessPed(CPed* ped) {
    if (ExtIsLooking(gIkChainMan, ped))
        ExtAbortLookAt(gIkChainMan, ped, 500);
    return true;
}

void CTaskSimpleClearLookAt::Serialize() {
    // Value copied through a malloc'd buffer (TERAMATI, same
    // shape as the other TaskBasic Serialize bodies). The
    // virtual GetTaskType() is called again for the check,
    // and a third time on the error path (TERAMATI).
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 270)
        ExtClassSerializeError(270, GetTaskType());
}
