#include "EventSoundQuiet.h"

// CEventSoundQuiet reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11, verified), disassembly
// 0x44B754..0x44B8C0 and 0x59F6B8..0x59F838. Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - The ctor is inline-only (no ledger symbol); with time
//    -1 it stamps the timer and re-reads the position from
//    the entity, dereferencing a null entity unchecked.
//  - CloneEditable goes through that ctor, so the editable
//    fields reset and a stored -1 time is re-stamped.
//  - AffectsPed: a null source entity affects any live
//    non-player ped, whatever the volume; the ped and its
//    intelligence pointer are never null-checked; the
//    current event is assumed to be a CEventSoundQuiet from
//    its type (62) alone and read at +0x24/+0x28 unchecked;
//    the time difference wraps as int32 arithmetic.
//  - NaN handling follows the original fcmp branches: a NaN
//    sound level fails the >= 30 gate, a NaN squared
//    distance does not take the >= 1.0 escape, and a NaN
//    loudness difference is not < 3.0, so it affects.
//
// CPed/CEntity stay opaque; fields are reached by offset and
// functions called through asm-labelled externals, like the
// other reversed classes. Field-name comments are INFERENSI
// unless they are DWARF members of CEventSoundQuiet itself.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
// CEventHandlerHistory::GetCurrentEvent() const; the history
// object is reached at intelligence+0x70 (INFERENSI:
// m_pPedIntelligence at ped+0x538, its CEventHandler at
// +0x68 with m_history at handler+0x08).
void* CEventHandlerHistory__GetCurrentEvent(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv"); // 0x450504

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CPlaceable position: matrix translation at m_pMat+0x30 when
// a matrix is allocated, else the simple transform at +0x08.
const CVector& EntityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return field<CVector>(entity, 0x08);
    return field<CVector>(matrix, 0x30);
}

} // namespace

// D1/D2 0x59F6C0; D0 0x59F700 additionally runs the inlined
// CEvent::operator delete pool free, which the
// compiler-emitted deleting destructor does through the
// inherited operator delete.
CEventSoundQuiet::~CEventSoundQuiet() {
    if (m_pEntityMakingSound)
        ext::CEntity__CleanUpOldReference(
            m_pEntityMakingSound, &m_pEntityMakingSound);
}

// 0x59F748
int32 CEventSoundQuiet::GetEventType() const { return 62; }

// 0x59F6B8
int32 CEventSoundQuiet::GetEventPriority() const { return 8; }

// 0x59F750
int32 CEventSoundQuiet::GetLifeTime() const { return 0; }

// 0x59F770 — plain re-construction, see quirk notes above.
CEvent* CEventSoundQuiet::CloneEditable() const {
    return new CEventSoundQuiet(m_pEntityMakingSound, m_Volume,
                                m_iTimeHeard,
                                m_vTargetPosAtHeardTime);
}

// 0x44B754
bool CEventSoundQuiet::AffectsPed(CPed* ped) const {
    if (ext::CPed__IsPlayer(ped))
        return false;
    if (!ext::CPed__IsAlive(ped))
        return false;
    if (!GetSourceEntity())
        return true;

    const CVector& pedPos = EntityPos(ped);
    const float soundLevel = GetSoundLevel(nullptr, pedPos);
    if (!(soundLevel >= 30.0f))
        return false;

    const void* intelligence = field<const void*>(ped, 0x538);
    const void* history =
        static_cast<const char*>(intelligence) + 0x70;
    const CEvent* current = static_cast<const CEvent*>(
        ext::CEventHandlerHistory__GetCurrentEvent(history));
    if (!current)
        return true;
    if (current->GetEventType() != 62)
        return true;
    if (current->GetSourceEntity() != GetSourceEntity())
        return true;

    // The current event is read as a CEventSoundQuiet from
    // here on, on the strength of the type check alone.
    const CEventSoundQuiet& currentQuiet =
        static_cast<const CEventSoundQuiet&>(*current);
    // int32 wraparound, as in the original sub/cmp.
    const int32 timeDiff = static_cast<int32>(
        static_cast<uint32>(m_iTimeHeard) -
        static_cast<uint32>(currentQuiet.m_iTimeHeard));
    if (timeDiff >= 2000) {
        const float dx = m_vTargetPosAtHeardTime.x -
                         currentQuiet.m_vTargetPosAtHeardTime.x;
        const float dy = m_vTargetPosAtHeardTime.y -
                         currentQuiet.m_vTargetPosAtHeardTime.y;
        const float dz = m_vTargetPosAtHeardTime.z -
                         currentQuiet.m_vTargetPosAtHeardTime.z;
        const float distSq = (dx * dx + dy * dy) + dz * dz;
        if (distSq >= 1.0f)
            return true;
    }
    const float currentSoundLevel =
        current->GetSoundLevel(nullptr, pedPos);
    return !(soundLevel - currentSoundLevel < 3.0f);
}

// 0x59F758
CEntity* CEventSoundQuiet::GetSourceEntity() const {
    return m_pEntityMakingSound;
}

// 0x59F760
float CEventSoundQuiet::GetLocalSoundLevel() const {
    return m_Volume;
}

// 0x59F768
bool CEventSoundQuiet::CanBeInterruptedBySameEvent() const {
    return true;
}
