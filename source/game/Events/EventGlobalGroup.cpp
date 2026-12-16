// CEventGlobalGroup — Event/EventGroup.cpp, 0x4407BC (shared
// D1/D2) and 0x441028..0x441304 in the locked arm64 build.
// Reversed, NOT verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.

#include "EventGlobalGroup.h"

#include "../Peds/PedGroupIntelligence.h" // AddEvent, reversed

namespace {
// CPed::m_pPedIntelligence at +0x538 (DWARF, cf. Peds/Ped.h)
// and the CEventGroup inside CPedIntelligence at +0xC8
// (cf. Peds/PedIntelligence.h); CPedGroup::m_intelligence at
// +0x60 (cf. Peds/PedGroup.h). Raw offsets keep this TU free
// of those layouts, as in EventGroup.cpp.
CEventGroup* PedEventGroup(CPed* ped) {
    char* intelligence = *reinterpret_cast<char**>(
        reinterpret_cast<char*>(ped) + 0x538);
    return reinterpret_cast<CEventGroup*>(intelligence + 0xC8);
}
CPedGroupIntelligence* GroupIntelligence(CPedGroup* group) {
    return reinterpret_cast<CPedGroupIntelligence*>(
        reinterpret_cast<char*>(group) + 0x60);
}
} // namespace

// Base ctor inlined in the original with a null ped: m_pPed
// and m_iNoOfEvents zeroed, m_events memset 0x80 bytes, then
// the CEventGlobalGroup vptr stored.
CEventGlobalGroup::CEventGlobalGroup() : CEventGroup(nullptr) {}

// The original D1/D2 is the shared CEventGroup destructor
// body (delete every non-null event, count reset to 0); D0
// is that body plus operator delete. The empty derived body
// here reproduces both through the base destructor.
CEventGlobalGroup::~CEventGlobalGroup() {}

CEventGlobalGroup* GetEventGlobalGroup() {
    // Original: plain .bss pointer (0xA06498), operator new
    // 0x98 bytes, inlined ctor, never deleted, no thread
    // guard. It also stores the pointer before the vptr
    // (quirk TERAMATI); only observable to a racing thread
    // or a re-entrant ctor, neither of which the ctor does.
    static CEventGlobalGroup* pEventGlobalGroup = nullptr;
    if (!pEventGlobalGroup)
        pEventGlobalGroup = new CEventGlobalGroup();
    return pEventGlobalGroup;
}

void CEventGlobalGroup::AddEventsToPed(CPed* ped) {
    if (m_iNoOfEvents < 1)
        return; // ped not dereferenced (quirk TERAMATI)
    CEventGroup* pedGroup = PedEventGroup(ped);
    // Count re-read every iteration (TERAMATI); no null check
    // on m_events[i] or on the clone (quirk TERAMATI). Add()
    // clones again for the ped, so this clone is deleted
    // unconditionally; Add's return value is ignored.
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        CEvent* clone = m_events[i]->Clone();
        pedGroup->Add(*clone, false);
        delete clone;
    }
}

void CEventGlobalGroup::AddEventsToGroup(CPedGroup* group) {
    if (m_iNoOfEvents < 1)
        return; // group not dereferenced (quirk TERAMATI)
    CPedGroupIntelligence* intelligence = GroupIntelligence(group);
    // Same quirks as AddEventsToPed; AddEvent's bool result
    // is ignored and the clone is always deleted.
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        CEvent* clone = m_events[i]->Clone();
        intelligence->AddEvent(*clone);
        delete clone;
    }
}

float CEventGlobalGroup::GetSoundLevel(CEntity* entity,
                                       CVector& pos) {
    float soundLevel = 0.0f;
    // Count re-read every iteration and m_events[i] reloaded
    // for the second call (TERAMATI); no null check on the
    // event (quirk TERAMATI). A null entity matches every
    // source, including a null source.
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        CEntity* source = m_events[i]->GetSourceEntity();
        if (entity && source != entity)
            continue;
        float level = m_events[i]->GetSoundLevel(entity, pos);
        // NaN level fails the > 0 test, as in the original
        // fcmp/b.le (TERAMATI). CalcSoundLevelIncrement
        // returns a delta that is added on top (TERAMATI).
        if (level > 0.0f)
            soundLevel += CEvent::CalcSoundLevelIncrement(
                soundLevel, level);
    }
    return soundLevel;
}
