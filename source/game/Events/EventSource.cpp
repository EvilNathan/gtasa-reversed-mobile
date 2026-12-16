// CEventSource::ComputeEventSourceType reversed from the
// locked arm64 libGTASA.so (SHA-256 12527bfd...c6af11,
// verified), disassembly 0x450048..0x4500D0 — the class's
// only ledger function. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Threat is tested before friend, and player last: a
//    friendly (or threatening) player source yields 2 (or
//    3), never 1; IsPlayer runs only when both intelligence
//    queries fail, and its result is returned masked to
//    bit 0 (and w0, w0, #1), so the fall-through value is
//    exactly 0 or 1.
//  - Both intelligence results are tested with tbz bit 0
//    only, not as whole bools; the externals below are
//    therefore read as int32 and masked, even though the
//    canonical declarations return bool.
//  - A null source returns 0 (cbz lands on the epilogue
//    with w0 still 0), as does a non-ped source; in both
//    cases ped is never touched — m_pPedIntelligence is
//    loaded only after the ped-type check passes.
//  - The entity type is the low 3 bits of the byte at
//    +0x5A (CEntity::m_info.nType, cf. Core/Entity.h);
//    the status bits above are ignored, 3 = ped.
//  - Neither ped nor its m_pPedIntelligence (+0x538, cf.
//    Peds/Ped.h) is null-checked before the intelligence
//    calls.
//
// CPed/CEntity stay opaque (canonical Event.h forward
// declarations); fields are reached by DWARF offset and the
// already-reversed callees through asm-labelled externals,
// like the other reversed classes.

#include "EventSource.h"

#include <cstddef>

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
// All three are already reversed elsewhere (ledger status
// reversed); read as int32 to preserve the bit-0 tests.
int32 CPedIntelligence__IsThreatenedBy(const void*, const CPed&)
    asm("_ZNK16CPedIntelligence14IsThreatenedByERK4CPed"); // 0x5BDF04
int32 CPedIntelligence__IsFriendlyWith(const void*, const CPed&)
    asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed"); // 0x5BDE74
int32 CPed__IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv"); // 0x595400

template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace ext

int32 CEventSource::ComputeEventSourceType(const CEvent& event,
                                           const CPed& ped) {
    // Virtual slot 11 (+0x58), TERAMATI.
    CEntity* source = event.GetSourceEntity();
    if (!source)
        return 0;
    if ((ext::At<uint8>(source, 0x5A) & 0x7) != 3)
        return 0;

    const auto& sourcePed = *reinterpret_cast<const CPed*>(source);
    const void* intelligence = ext::At<void* const>(&ped, 0x538);
    if (ext::CPedIntelligence__IsThreatenedBy(intelligence,
                                              sourcePed) &
        1)
        return 3;
    if (ext::CPedIntelligence__IsFriendlyWith(intelligence,
                                              sourcePed) &
        1)
        return 2;
    return ext::CPed__IsPlayer(source) & 1;
}
