#include "EventSeenCop.h"

#include <cstddef>
#include <cstdint>

// CEventSeenCop reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11, verified), disassembly
// 0x4484A8 (AffectsPed) and 0x44C3C8..0x44C540 (D0,
// GetEventType, GetEventPriority, CloneEditable). Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed duplicates the CEventAcquaintancePed gates
//    instead of calling the base: null m_pAcquaintancePed
//    -> false (ped is not touched; the original reuses the
//    null pointer's low bit as the false result);
//    ped->m_pFire (+0x900) non-null -> false; ped not alive
//    -> false; acquaintance not alive -> false; else
//    !CPedGroups::AreInSameGroup(ped, acquaintance). ped
//    itself is never null-checked, the IsAlive /
//    AreInSameGroup results are tested by bit 0 only, and
//    the acquaintance ped is never checked to actually be
//    a cop.
//  - CloneEditable goes through the plain constructor, so
//    the accumulated time, persistence and
//    editable-response fields reset instead of being copied
//    (the inherited Clone() copies the editable fields back
//    over). A full event pool makes CEvent::operator new
//    return nullptr and the inlined constructor then writes
//    through it.
//  - D0 (0x44C3C8) resets the vptr to the acquaintance
//    base, runs its reference cleanup, then the inlined
//    CEvent::operator delete pool free; here the compiler
//    emits that same sequence. D1/D2 are folded with the
//    base's at 0x44C2E0.
//  - IsCriminalEvent / ReportCriminalEvent /
//    GetLocalSoundLevel / DoInformVehicleOccupants /
//    IsValid are the inherited CEvent bodies; see the
//    header vtable note.
//
// CPed stays opaque; its m_pFire field is reached by DWARF
// offset (+0x900, INFERENSI name from the base class work).

namespace ext {

// Asm-labelled externals, original mangled names. All
// already reversed elsewhere (ledger). Results tested by
// bit 0 only (TERAMATI).
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CPedGroups__AreInSameGroup(const CPed*, const CPed*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_"); // 0x5B2BD4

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

} // namespace

CEventSeenCop::~CEventSeenCop() = default;

// 0x44C450
int32 CEventSeenCop::GetEventType() const { return 72; }

// 0x44C458
int32 CEventSeenCop::GetEventPriority() const { return 21; }

// 0x44C460 — plain re-construction, see quirk note above.
CEvent* CEventSeenCop::CloneEditable() const {
    return new CEventSeenCop(m_pAcquaintancePed);
}

// 0x4484A8 — base gates duplicated, see quirk note above.
bool CEventSeenCop::AffectsPed(CPed* ped) const {
    if (!m_pAcquaintancePed)
        return false;
    if (field<const void*>(ped, 0x900)) // ped->m_pFire
        return false;
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    if (!bit0(ext::CPed__IsAlive(m_pAcquaintancePed)))
        return false;
    return !bit0(
        ext::CPedGroups__AreInSameGroup(ped, m_pAcquaintancePed));
}
