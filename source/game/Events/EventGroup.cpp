// CEventGroup — Event/EventGroup.cpp, 0x44078C..0x441028 in the
// locked arm64 build. Reversed, NOT verified on device.
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

#include "EventGroup.h"

#include <cstring>

class CPed;

// Externals not yet reversed (ledger unmapped), asm-labelled with
// the original mangled names. The event is really a
// CEventEditableResponse when HasEditableResponse() is true
// (INFERENSI from the call sites); passed as void* here.
bool Editable_ComputeResponseTaskOfType(const void* event, CPed* ped,
                                        int32 taskType)
    asm("_ZNK22CEventEditableResponse25ComputeResponseTaskOfTypeEP4CPedi");
void Editable_ComputeResponseTaskType(void* event, CPed* ped, bool b)
    asm("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP4CPedb");
bool Editable_WillRespond(const void* event)
    asm("_ZNK22CEventEditableResponse11WillRespondEv");
void Editable_InformGroup(const void* event, CPed* ped)
    asm("_ZNK22CEventEditableResponse11InformGroupEP4CPed");
void Editable_InformRespectedFriends(const void* event, CPed* ped)
    asm("_ZNK22CEventEditableResponse22InformRespectedFriendsEP4CPed");
void Editable_TriggerLookAt(const void* event, CPed* ped)
    asm("_ZNK22CEventEditableResponse13TriggerLookAtEP4CPed");
void Editable_InformVehicleOccupants(const void* event, CPed* ped)
    asm("_ZNK22CEventEditableResponse22InformVehicleOccupantsEP4CPed");
// Already reversed (Peds/PedIntelligence.cpp); asm label keeps
// this TU free of the CPedIntelligence layout.
void PedIntelligence_RecordEventForScript(void* intelligence,
                                          int32 type, int32 priority)
    asm("_ZN16CPedIntelligence20RecordEventForScriptEii");

namespace {
// CPed::m_pPedIntelligence at +0x538 (DWARF, cf. Peds/Ped.h).
void* PedIntelligenceOf(CPed* ped) {
    return *reinterpret_cast<void**>(reinterpret_cast<char*>(ped) +
                                     0x538);
}
// Script-command event's task pointer at +0x18 and CTask
// GetTaskType at vtable slot 5 (+0x28); both TERAMATI offsets,
// class identity INFERENSI.
void* ScriptCommandTask(const CEvent* event) {
    return *reinterpret_cast<void* const*>(
        reinterpret_cast<const char*>(event) + 0x18);
}
int32 TaskTypeOf(void* task) {
    using Fn = int32 (*)(void*);
    void** vtable = *reinterpret_cast<void***>(task);
    return reinterpret_cast<Fn>(vtable[5])(task);
}
uint8 ByteAt(const CEvent& event, int32 offset) {
    return reinterpret_cast<const uint8*>(&event)[offset];
}

constexpr int32 kEventDamage = 9;        // INFERENSI name
constexpr int32 kEventScriptCommand = 32; // INFERENSI name
constexpr int32 kTaskTypeKeptByFlush = 243;
} // namespace

CEventGroup::CEventGroup(CPed* pPed) : m_pPed(pPed), m_iNoOfEvents(0) {
    std::memset(m_events, 0, sizeof(m_events));
}

CEventGroup::~CEventGroup() {
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i]) {
            delete m_events[i];
            m_events[i] = nullptr;
        }
    }
    m_iNoOfEvents = 0;
}

void CEventGroup::Flush(const bool bKeepScriptCommand) {
    CEvent* kept = nullptr;
    if (bKeepScriptCommand) {
        if (m_iNoOfEvents < 1) {
            m_iNoOfEvents = 0;
            return;
        }
        // Quirk TERAMATI: no null check on m_events[i] in this
        // scan (the delete loop below does check).
        for (int32 i = 0; i < m_iNoOfEvents; ++i) {
            CEvent* event = m_events[i];
            if (event->GetEventType() == kEventScriptCommand) {
                void* task = ScriptCommandTask(event);
                if (task && TaskTypeOf(task) == kTaskTypeKeptByFlush) {
                    kept = event;
                    m_events[i] = nullptr;
                    break;
                }
            }
        }
    }
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i]) {
            delete m_events[i];
            m_events[i] = nullptr;
        }
    }
    m_iNoOfEvents = 0;
    if (kept) {
        m_events[0] = kept;
        m_iNoOfEvents = 1;
    }
}

CEvent* CEventGroup::Add(CEvent& event, const bool bPersistent) {
    if (m_pPed) {
        bool informGroup = false;
        bool informFriends = false;
        bool triggerLookAt = false;
        bool accepted;
        if (event.HasEditableResponse()) {
            informGroup = Editable_ComputeResponseTaskOfType(
                &event, m_pPed, 1200);
            informFriends = Editable_ComputeResponseTaskOfType(
                &event, m_pPed, 1700);
            triggerLookAt = Editable_ComputeResponseTaskOfType(
                &event, m_pPed, 300);
            Editable_ComputeResponseTaskType(&event, m_pPed, false);
            // Byte +0x0D is CEventEditableResponse::
            // m_bWitnessedFirstHand (DWARF); a damage event
            // witnessed first hand is accepted even when
            // WillRespond() is false (INFERENSI reading).
            accepted = Editable_WillRespond(&event) ||
                       (event.GetEventType() == kEventDamage &&
                        ByteAt(event, 0x0D) != 0);
        } else {
            accepted = true;
        }
        const bool affectsPed = event.AffectsPed(m_pPed);
        accepted = accepted && affectsPed;
        if (affectsPed) {
            if (event.HasEditableResponse()) {
                if (informGroup)
                    Editable_InformGroup(&event, m_pPed);
                // Byte +0x2D bit 4: damage-event flag byte
                // (cf. EventDamage.h); set suppresses
                // InformRespectedFriends for damage events.
                if (informFriends &&
                    !(event.GetEventType() == kEventDamage &&
                      (ByteAt(event, 0x2D) & 0x10) != 0))
                    Editable_InformRespectedFriends(&event, m_pPed);
                if (triggerLookAt)
                    Editable_TriggerLookAt(&event, m_pPed);
                Editable_InformVehicleOccupants(&event, m_pPed);
            }
            void* intelligence = PedIntelligenceOf(m_pPed);
            const int32 type = event.GetEventType();
            const int32 priority = event.GetEventPriority();
            PedIntelligence_RecordEventForScript(intelligence, type,
                                                 priority);
        }
        if (!accepted)
            return nullptr;
    }
    if (m_iNoOfEvents > MAX_NUM_EVENTS - 1)
        return nullptr;
    CEvent* clone = event.Clone();
    clone->m_bIsPersistent = bPersistent;
    if (m_pPed)
        clone->ReportCriminalEvent(m_pPed);
    m_events[m_iNoOfEvents++] = clone;
    return clone;
}

void CEventGroup::Remove(CEvent* event) {
    if (!event)
        return;
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i] == event) {
            // Quirk TERAMATI: slot nulled and event deleted, but
            // m_iNoOfEvents is not decremented and the queue is
            // not reorganised.
            m_events[i] = nullptr;
            delete event;
            return;
        }
    }
}

bool CEventGroup::HasEventOfType(const CEvent* event) const {
    // Quirk TERAMATI: a null argument returns true.
    if (!event)
        return true;
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        // No null check on m_events[i] (quirk TERAMATI); the
        // argument's type is re-read every iteration.
        if (m_events[i]->GetEventType() == event->GetEventType())
            return true;
    }
    return false;
}

CEvent* CEventGroup::GetEventOfType(const int type) const {
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i]->GetEventType() == type) // no null check
            return m_events[i];
    }
    return nullptr;
}

bool CEventGroup::HasEvent(const CEvent* event) const {
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i] == event)
            return true;
    }
    return false;
}

void CEventGroup::TickEvents() {
    for (int32 i = 0; i < m_iNoOfEvents; ++i)
        ++m_events[i]->m_iAccumulatedTime; // no null check
}

void CEventGroup::Reorganise() {
    if (m_iNoOfEvents < 1) {
        m_iNoOfEvents = 0; // negative counts clamped (TERAMATI)
        return;
    }
    CEvent* kept[MAX_NUM_EVENTS];
    int32 numKept = 0;
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i]) {
            kept[numKept++] = m_events[i];
            m_events[i] = nullptr;
        }
    }
    m_iNoOfEvents = numKept;
    for (int32 i = 0; i < m_iNoOfEvents; ++i)
        m_events[i] = kept[i];
}

void CEventGroup::RemoveInvalidEvents(bool bKeepScriptCommandOnly) {
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        CEvent* event = m_events[i];
        if (!event)
            continue;
        // Delete when invalid; when the flag is set, also delete
        // valid events that are not script commands. Count is
        // not decremented (quirk TERAMATI, cf. Remove).
        const bool keep =
            event->IsValid(m_pPed) &&
            (!bKeepScriptCommandOnly ||
             event->GetEventType() == kEventScriptCommand);
        if (!keep) {
            delete event;
            m_events[i] = nullptr;
        }
    }
}

CEvent* CEventGroup::GetHighestPriorityEvent() const {
    CEvent* best = nullptr;
    int32 bestPriority = -1;
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        CEvent* event = m_events[i]; // no null check
        const int32 priority = event->GetEventPriority();
        // Quirk TERAMATI: script commands must strictly beat the
        // best priority, other events win ties (>=), so a later
        // non-script event displaces an equal-priority script
        // command but not vice versa.
        const bool candidate =
            event->GetEventType() == kEventScriptCommand
                ? priority > bestPriority
                : priority >= bestPriority;
        if (candidate && event->AffectsPed(m_pPed)) {
            bestPriority = priority;
            best = event;
        }
    }
    return best;
}

bool CEventGroup::HasScriptCommandOfTaskType(const int taskType) const {
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        CEvent* event = m_events[i];
        if (!event || event->GetEventType() != kEventScriptCommand)
            continue;
        void* task = ScriptCommandTask(event);
        if (task && TaskTypeOf(task) == taskType)
            return true;
    }
    return false;
}
