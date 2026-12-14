#include "EventDeadPed.h"

#include <cstddef>

// CEventDeadPed reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x4463E0..0x446604
// and 0x44CEB0..0x44CFBC. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// CPed fields are reached by DWARF offset (cf. Peds/Ped.h) so
// this TU stays free of that layout:
//   +0x08 simple-transform position, +0x18 matrix* (forward
//   vector at matrix+0x10, position at matrix+0x30),
//   +0x65 entity flag byte (bit 0 = bIsInWater),
//   +0x58D ped-flag byte (bit 0 = bKilledByStealth, i.e.
//   m_nPedFlags word +0x8 bit 8).
//
// AffectsPed gate order (TERAMATI):
//   1. m_pDeadPed null, or equal to ped -> false (ped itself is
//      never null-checked; a null ped reaches IsAlive unchecked).
//   2. ped not alive (IsAlive bit 0 clear) -> false.
//   3. If g_ikChainMan.IsLooking(ped) (low byte only) and
//      GetLookAtEntity(ped) == m_pDeadPed -> false.
//   4. Dead ped in water (+0x65 bit 0) -> false. This runs
//      after the look-at check, and m_bHasDrowned is ignored.
//   5. Squared distance dead-ped. If the dead ped was killed by
//      stealth: distSq > 64 (8^2) -> false, and the dot of
//      (dead - ped) with the ped matrix forward vector
//      (matrix+0x10, dereferenced unchecked — a matrix-less ped
//      crashes here, quirk TERAMATI) < 0 -> false.
//   6. Return distSq < 400 (20^2), strict; the stealth path
//      re-checks this too (redundant, quirk TERAMATI).
// NaN distances fall through the > and < gates and end false,
// matching the original fcmp branches.
//
// CloneEditable goes through the plain ctor (editable fields
// reset); a full event pool makes CEvent::operator new return
// nullptr and the inlined ctor then writes through it (same
// pattern as CEventGunShot).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
extern char g_ikChainMan[] asm("g_ikChainMan"); // 0xC98340
// Return masked to the low byte by the caller (TERAMATI).
uint8 IKChainManager__IsLooking(void*, CPed*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed"); // 0x5D3808
CEntity* IKChainManager__GetLookAtEntity(void*, CPed*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed"); // 0x5D3B04

} // namespace ext

namespace {

template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        const_cast<char*>(static_cast<const char*>(base)) + offset);
}

struct Vec3 {
    float x, y, z;
};

// CEntity::GetPosition inlined: matrix ? matrix+0x30 : +0x08.
Vec3 PosOf(const void* entity) {
    const char* matrix = At<const char*>(entity, 0x18);
    const char* pos = matrix ? matrix + 0x30
                             : static_cast<const char*>(entity) + 0x8;
    return *reinterpret_cast<const Vec3*>(pos);
}

} // namespace

const float CEventDeadPed::ms_fNoticeDeadPedRange = 20.0f;
const float CEventDeadPed::ms_fNoticeStealthDeadPedRange = 8.0f;

CEventDeadPed::CEventDeadPed(CPed* pDeadPed, const bool bHasDrowned,
                             const int32 iTimeOfDeath)
    : m_pDeadPed(pDeadPed), m_bHasDrowned(bHasDrowned),
      m_iTimeOfDeath(iTimeOfDeath) {
    if (m_pDeadPed)
        ext::CEntity__RegisterReference(m_pDeadPed, &m_pDeadPed);
}

CEventDeadPed::~CEventDeadPed() {
    if (m_pDeadPed)
        ext::CEntity__CleanUpOldReference(m_pDeadPed, &m_pDeadPed);
}

int32 CEventDeadPed::GetEventType() const {
    return 11;
}

int32 CEventDeadPed::GetEventPriority() const {
    return 15;
}

int32 CEventDeadPed::GetLifeTime() const {
    return 0;
}

CEvent* CEventDeadPed::CloneEditable() const {
    return new CEventDeadPed(m_pDeadPed, m_bHasDrowned,
                             m_iTimeOfDeath);
}

bool CEventDeadPed::AffectsPed(CPed* ped) const {
    if (!m_pDeadPed || m_pDeadPed == ped)
        return false;
    if (!ext::CPed__IsAlive(ped))
        return false;
    if (ext::IKChainManager__IsLooking(ext::g_ikChainMan, ped) &&
        ext::IKChainManager__GetLookAtEntity(ext::g_ikChainMan,
                                             ped) ==
            reinterpret_cast<CEntity*>(m_pDeadPed))
        return false;
    if (At<uint8>(m_pDeadPed, 0x65) & 0x1) // bIsInWater
        return false;

    const Vec3 deadPos = PosOf(m_pDeadPed);
    const Vec3 pedPos = PosOf(ped);
    const float dx = deadPos.x - pedPos.x;
    const float dy = deadPos.y - pedPos.y;
    const float dz = deadPos.z - pedPos.z;
    const float distSq = dx * dx + dy * dy + dz * dz;

    if (At<uint8>(m_pDeadPed, 0x58D) & 0x1) { // bKilledByStealth
        if (distSq > ms_fNoticeStealthDeadPedRange *
                         ms_fNoticeStealthDeadPedRange)
            return false;
        // Ped matrix forward, dereferenced unchecked (quirk).
        const Vec3& forward =
            At<Vec3>(At<const char*>(ped, 0x18), 0x10);
        if (dx * forward.x + dy * forward.y + dz * forward.z < 0.0f)
            return false;
    }
    return distSq <
           ms_fNoticeDeadPedRange * ms_fNoticeDeadPedRange;
}

CEntity* CEventDeadPed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pDeadPed);
}

float CEventDeadPed::GetLocalSoundLevel() const {
    return 60.0f;
}
