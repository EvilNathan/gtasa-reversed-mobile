#include "EventAcquaintancePedHateBadlyLit.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

// CEventAcquaintancePedHateBadlyLit reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x448398 (AffectsPed), 0x5BF2E0, 0x5BF470..0x5BF54C and the
// inline ctor sites. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// AffectsPed gate order (TERAMATI):
// - null m_pAcquaintancePed -> false (ped is not touched);
//   ped->m_pFire (+0x900) non-null -> false; ped not alive ->
//   false; acquaintance not alive -> false; same group ->
//   false. ped itself is never null-checked, and the
//   IsAlive/AreInSameGroup results are tested by bit 0 only.
//   (Same opening gates as the base AffectsPed, duplicated
//   here rather than called.)
// - current = ped->m_pPedIntelligence (+0x538, unchecked) ->
//   event history (+0x70, INFERENSI name) GetCurrentEvent().
//   No current event -> true; current type != 63 -> true;
//   current source entity != this source entity -> true (the
//   current event's GetSourceEntity is asked first, quirk).
// - this->m_iTimeSpotted - current->m_iTimeSpotted (read at
//   current+0x20 whatever its real class, quirk) < 2000 ->
//   false. Signed compare on the wrapped 32-bit difference.
// - squared distance between the spot positions (current's
//   read at +0x24, quirk) < 1.0f -> false, else true. The
//   sum is fma(dx,dx,dy*dy) + dz*dz (fmadd TERAMATI), and a
//   NaN distance makes the < test false, so it affects
//   (quirk TERAMATI).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
// Results tested by bit 0 only (TERAMATI).
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CPedGroups__AreInSameGroup(const CPed*, const CPed*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_"); // 0x5B2BD4
CEvent* CEventHandlerHistory__GetCurrentEvent(const void*)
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

} // namespace

CEventAcquaintancePedHateBadlyLit::
    ~CEventAcquaintancePedHateBadlyLit() = default;

int32 CEventAcquaintancePedHateBadlyLit::GetEventType() const {
    return 63;
}

int32 CEventAcquaintancePedHateBadlyLit::GetEventPriority() const {
    return 25;
}

bool CEventAcquaintancePedHateBadlyLit::
    CanBeInterruptedBySameEvent() const {
    return true;
}

CEvent* CEventAcquaintancePedHateBadlyLit::CloneEditable() const {
    return new CEventAcquaintancePedHateBadlyLit(
        m_pAcquaintancePed, m_iTimeSpotted,
        m_vTargetPosAtSpotTime);
}

bool CEventAcquaintancePedHateBadlyLit::AffectsPed(CPed* ped) const {
    if (!m_pAcquaintancePed)
        return false;
    if (field<const void*>(ped, 0x900)) // ped->m_pFire
        return false;
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    if (!bit0(ext::CPed__IsAlive(m_pAcquaintancePed)))
        return false;
    if (bit0(ext::CPedGroups__AreInSameGroup(ped,
                                             m_pAcquaintancePed)))
        return false;
    const char* intelligence = field<const char*>(ped, 0x538);
    const CEvent* current =
        ext::CEventHandlerHistory__GetCurrentEvent(intelligence +
                                                   0x70);
    if (!current)
        return true;
    if (current->GetEventType() != 63)
        return true;
    // Current event's source asked before this one's (quirk).
    if (current->GetSourceEntity() != GetSourceEntity())
        return true;
    // Read at current+0x20/+0x24 whatever its real class is
    // (quirk); the subtraction wraps like the original sub.
    const int32 currentTime = field<int32>(current, 0x20);
    const int32 elapsed = static_cast<int32>(
        static_cast<uint32>(m_iTimeSpotted) -
        static_cast<uint32>(currentTime));
    if (elapsed < 2000)
        return false;
    const CVector& currentPos = field<CVector>(current, 0x24);
    const float dx = m_vTargetPosAtSpotTime.x - currentPos.x;
    const float dy = m_vTargetPosAtSpotTime.y - currentPos.y;
    const float dz = m_vTargetPosAtSpotTime.z - currentPos.z;
    const float distSq = std::fma(dx, dx, dy * dy) + dz * dz;
    return !(distSq < 1.0f);
}
