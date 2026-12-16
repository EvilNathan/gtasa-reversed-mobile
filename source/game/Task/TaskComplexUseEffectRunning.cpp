#include "TaskComplexUseEffectRunning.h"

// See header. All three bodies are weak in the locked
// build (header-defined in the original), so they are
// defined weak out-of-line here.

using Self = CTaskComplexUseEffectRunning;

// D0 0x5FD5B0 (weak): base D2 inlined (vtable reset to
// CTaskComplexUseEffect's, deregister when m_pPed and
// m_pAttractor are both set, entity reference cleanup,
// CTaskComplex D2), then CTask::operator delete.
__attribute__((weak)) Self::~CTaskComplexUseEffectRunning() =
    default;

// 0x5FD614 (weak): allocates 0x40 via CTask::operator
// new and inline-constructs Self(m_pEffect, m_pEntity);
// nothing else of the source is read (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pEffect, m_pEntity);
}

// 0x5FD6A0 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 259;
}
