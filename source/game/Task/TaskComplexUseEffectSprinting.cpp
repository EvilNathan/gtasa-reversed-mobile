#include "TaskComplexUseEffectSprinting.h"

// See header. All 3 ledger symbols are weak in the target
// (TERAMATI), so they are defined weak out-of-line here.
// D0 (0x5FD6A8, 100 bytes) inlines the base dtor body --
// vptr reset to CTaskComplexUseEffect, DeRegisterPed via
// GetPedAttractorManager when m_pPed and m_pAttractor are
// both set, CleanUpOldReference when m_pEntity is set --
// then CTaskComplex D2 and a tail jump to
// CTask::operator delete; the defaulted dtor below
// reproduces exactly that chain. Clone (0x5FD70C, 140
// bytes) is CTask::operator new(0x40) plus the inline ctor
// on (m_pEffect, m_pEntity) only (quirk, TERAMATI).

using Self = CTaskComplexUseEffectSprinting;

// D0 0x5FD6A8 (weak).
__attribute__((weak)) Self::
    ~CTaskComplexUseEffectSprinting() = default;

// 0x5FD70C (weak).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pEffect, m_pEntity);
}

// 0x5FD798 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 260;
}
