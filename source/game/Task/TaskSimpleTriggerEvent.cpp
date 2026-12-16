// CTaskSimpleTriggerEvent — see TaskSimpleTriggerEvent.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x5F6A9C (ProcessPed) and 0x5F9EF8..0x5F9FF8
// (D2/D0/Clone/GetTaskType/MakeAbortable) of the locked
// target build. Reversed, NOT verified on device.
//
// Externals reached (TERAMATI from PLT relocations):
// CTask::operator new/delete, CTaskSimple C2/D2, and
// CEventGroup::Add(CEvent&, bool) via the canonical
// Events/EventGroup.h declaration; the owned event is
// reached only through its CEvent vtable (slot 1 deleting
// dtor, slot 5 Clone).

#include "TaskSimpleTriggerEvent.h"

#include "../Events/EventGroup.h" // CEventGroup::Add

using Self = CTaskSimpleTriggerEvent;

// D2 0x5F9EF8 / D0 0x5F9F3C: delete the owned event when
// present (cbz null check TERAMATI), then the CTaskSimple
// base dtor; the deleting D0 additionally runs
// CTask::operator delete. m_pEvent is not nulled (quirk
// TERAMATI: no store back to 0x10).
Self::~CTaskSimpleTriggerEvent() { delete m_pEvent; }

CTask* Self::Clone() const {
    // Original order (TERAMATI): operator new(0x18),
    // m_pEvent->Clone(), CTaskSimple C2, store cloned event.
    // Argument evaluation gives the same order here: the
    // allocation and the event Clone run before the ctor
    // (and its base ctor). Neither result is null-checked
    // and m_pParent is not copied (quirks, TERAMATI).
    return new Self(m_pEvent->Clone());
}

int32 Self::GetTaskType() const { return 252; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    // w0 = 0; ret — never abortable, all args ignored.
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    // ped+0x538 = CPed::m_pPedIntelligence, +0xC8 inside it
    // = CEventGroup m_eventGroup (offsets TERAMATI; CPed is
    // only forward-declared here, so reach it by raw
    // offset). Add's return is ignored, m_pEvent keeps its
    // ownership (not nulled), and true is returned even
    // when Add rejects the event (quirks, TERAMATI).
    // Nothing is null-checked.
    char* intelligence = *reinterpret_cast<char* const*>(
        reinterpret_cast<const char*>(ped) + 0x538);
    auto* eventGroup =
        reinterpret_cast<CEventGroup*>(intelligence + 0xC8);
    eventGroup->Add(*m_pEvent, false);
    return true;
}
