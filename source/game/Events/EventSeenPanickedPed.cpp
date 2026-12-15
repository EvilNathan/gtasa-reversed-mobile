#include "EventSeenPanickedPed.h"

#include <cstddef>
#include <cstdint>

// CEventSeenPanickedPed reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44B944..0x44BAFC and 0x44ED8C..0x44EE7C. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// AffectsPed gate order (TERAMATI):
//   1. ped IsPlayer (bit 0 only) -> false. ped itself is
//      never null-checked, and neither ped's aliveness is
//      ever checked (quirk: a dead non-player can be
//      affected).
//   2. m_pPanickedPed null or == ped -> false.
//   3. The panicked ped's current event (event-handler
//      history at intelligence+0x70, intelligence at
//      panicked+0x538, both dereferenced unchecked) must
//      exist and its GetSourceEntity() (vtable slot 11,
//      +0x58) must be non-null. The source entity is NOT
//      compared against anything and the current event's
//      type is NOT checked (quirk).
//   4. Squared distance between the two ped positions
//      (matrix at ped+0x18, position at matrix+0x30, or
//      ped+0x08 when the matrix is null; field names
//      INFERENSI) must be strictly < 100.0f (constant at
//      0x738F6C); exactly 100 and NaN both give false.
// CloneEditable goes through the plain ctor (editable fields
// reset); a full event pool makes CEvent::operator new return
// nullptr and the inlined ctor then writes through it (same
// pattern as CEventSexyPed).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// Result tested by bit 0 only (tbz w0, #0, TERAMATI).
void* CPed__IsPlayer(const CPed*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CEventHandlerHistory__GetCurrentEvent(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv"); // 0x450504

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(void* p) {
    return (reinterpret_cast<uintptr_t>(p) & 1) != 0;
}

// CEvent::GetSourceEntity, vtable slot 11 (+0x58).
void* SourceEntityOf(void* event) {
    using Fn = void* (*)(void*);
    const void* const* vtable = field<const void* const*>(event, 0);
    return reinterpret_cast<Fn>(
        reinterpret_cast<uintptr_t>(vtable[11]))(event);
}

// Position: matrix (+0x18) + 0x30, or ped + 0x08 if no matrix.
const float* PositionOf(const CPed* ped) {
    const char* matrix = field<const char*>(ped, 0x18);
    const char* base = static_cast<const char*>(
        static_cast<const void*>(ped));
    return reinterpret_cast<const float*>(matrix ? matrix + 0x30
                                                 : base + 0x08);
}

} // namespace

CEventSeenPanickedPed::CEventSeenPanickedPed(CPed* pPanickedPed)
    : m_pPanickedPed(pPanickedPed) {
    if (m_pPanickedPed)
        ext::CEntity__RegisterReference(m_pPanickedPed,
                                        &m_pPanickedPed);
}

CEventSeenPanickedPed::~CEventSeenPanickedPed() {
    if (m_pPanickedPed)
        ext::CEntity__CleanUpOldReference(m_pPanickedPed,
                                          &m_pPanickedPed);
}

int32 CEventSeenPanickedPed::GetEventType() const { return 65; }

int32 CEventSeenPanickedPed::GetEventPriority() const { return 13; }

int32 CEventSeenPanickedPed::GetLifeTime() const { return 0; }

CEvent* CEventSeenPanickedPed::CloneEditable() const {
    return new CEventSeenPanickedPed(m_pPanickedPed);
}

CEntity* CEventSeenPanickedPed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pPanickedPed);
}

bool CEventSeenPanickedPed::AffectsPed(CPed* ped) const {
    if (bit0(ext::CPed__IsPlayer(ped)))
        return false;
    if (!m_pPanickedPed || m_pPanickedPed == ped)
        return false;

    const char* intelligence =
        field<const char*>(m_pPanickedPed, 0x538);
    void* currentEvent =
        ext::CEventHandlerHistory__GetCurrentEvent(intelligence +
                                                   0x70);
    if (!currentEvent)
        return false;
    if (!SourceEntityOf(currentEvent))
        return false; // non-null only; never compared (quirk)

    const float* pedPos = PositionOf(ped);
    const float* panickedPos = PositionOf(m_pPanickedPed);
    const float dx = pedPos[0] - panickedPos[0];
    const float dy = pedPos[1] - panickedPos[1];
    const float dz = pedPos[2] - panickedPos[2];
    return dx * dx + dy * dy + dz * dz < 100.0f;
}
