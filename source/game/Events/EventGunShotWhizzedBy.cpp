#include "EventGunShotWhizzedBy.h"

#include <cstdint>

// CEventGunShotWhizzedBy reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x4428A4..0x4428CC, 0x44B534..0x44B754 and
// 0x44EC70..0x44ED8C. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed never looks at the firing entity or the silent
//    flag (unlike CEventGunShot::AffectsPed): a null firing
//    entity and a silent shot still affect the ped. It also
//    does not check that the ped is the firing ped, same group,
//    or in a vehicle.
//  - AffectsPed measures the distance to the infinite shot
//    line, not the segment: the projection parameter t is only
//    required to be > 0, with no upper bound at the target, so
//    a ped far past the target but beside the line extension
//    is affected. A ped behind (or exactly at) the origin is
//    not.
//  - The distance is 2D (x/y) only: the closest point's z is
//    computed and stored but never used, and a literal 0.0f is
//    added for the z term, so height difference is ignored.
//  - The comparisons use integer-style conditions (fcmp/b.le
//    and fcmp/cset lt), so NaN behaves as in the original:
//    NaN t returns false, NaN distance/threshold returns true.
//    Written as !(t > 0) and !(distSq >= threshold^2) to match.
//  - IsPlayer/IsAlive results are tested by bit 0 only
//    (tbnz/tbz w0, #0).
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; a full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//
// CPed stays opaque; fields are reached by offset and functions
// called through asm-labelled externals, like the other
// reversed classes. CVector::Normalise is called directly (its
// canonical declaration comes via EventGunShot.h), including
// its zero-length quirk: a zero-length shot direction
// normalises to (1, untouched y, untouched z) = (1, 0, 0) here.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CPlaceable position: matrix translation at m_pMat+0x30 when a
// matrix is allocated, else the simple transform at +0x08.
const CVector& EntityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return field<CVector>(entity, 0x08);
    return field<CVector>(matrix, 0x30);
}

bool bit0(void* p) {
    return (reinterpret_cast<uintptr_t>(p) & 1) != 0;
}

} // namespace

// 0x85F94C
float CEventGunShotWhizzedBy::ms_fThresholdDist = 2.0f;

// 0x44B534 — the CEventGunShot base constructor is inlined
// there (base fields: accumulated time 0, not persistent,
// witnessed first hand, task 200, facial -1; firing entity
// registered when non-null), then the vtable is switched to
// CEventGunShotWhizzedBy's.
CEventGunShotWhizzedBy::CEventGunShotWhizzedBy(
    CEntity* pFiringEntity, const CVector& vShotOrigin,
    const CVector& vShotTarget, const bool bIsSilent)
    : CEventGunShot(pFiringEntity, vShotOrigin, vShotTarget,
                    bIsSilent) {}

// D1/D2 0x4428A4 (folded with CEventGunShot's destructor: set
// the CEventGunShot vtable, clean up the firing-entity
// reference when non-null); D0 0x44B5C0 additionally runs the
// inlined CEvent::operator delete pool free, which the
// compiler-emitted deleting destructor does through the
// inherited operator delete.
CEventGunShotWhizzedBy::~CEventGunShotWhizzedBy() = default;

// 0x44EC70
int32 CEventGunShotWhizzedBy::GetEventType() const { return 49; }

// 0x44EC78
int32 CEventGunShotWhizzedBy::GetEventPriority() const {
    return 36;
}

// 0x44EC80
int32 CEventGunShotWhizzedBy::GetLifeTime() const { return 0; }

// 0x44EC88
bool CEventGunShotWhizzedBy::CanBeInterruptedBySameEvent() const {
    return true;
}

// 0x44EC90 — plain re-construction, see quirk note above.
CEvent* CEventGunShotWhizzedBy::CloneEditable() const {
    return new CEventGunShotWhizzedBy(m_pFiringEntity,
                                      m_vShotOrigin,
                                      m_vShotTarget, m_bSilent);
}

// 0x44B648
bool CEventGunShotWhizzedBy::AffectsPed(CPed* ped) const {
    if (bit0(ext::CPed__IsPlayer(ped)))
        return false;
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;

    CVector dir(m_vShotTarget.x - m_vShotOrigin.x,
                m_vShotTarget.y - m_vShotOrigin.y,
                m_vShotTarget.z - m_vShotOrigin.z);
    dir.Normalise(); // 0x5390C8, return value unused there too

    const CVector& pedPos = EntityPos(ped);
    const float t =
        ((pedPos.x - m_vShotOrigin.x) * dir.x +
         (pedPos.y - m_vShotOrigin.y) * dir.y) +
        (pedPos.z - m_vShotOrigin.z) * dir.z;
    if (!(t > 0.0f))
        return false;

    const float dx = pedPos.x - (m_vShotOrigin.x + dir.x * t);
    const float dy = pedPos.y - (m_vShotOrigin.y + dir.y * t);
    // The z term is a literal 0.0f in the original (quirk).
    const float distSq = dx * dx + dy * dy + 0.0f;
    return !(distSq >= ms_fThresholdDist * ms_fThresholdDist);
}
