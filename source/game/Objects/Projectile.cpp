// CProjectile — reimplemented from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on device.
// See Projectile.h for layout/integration notes.

#include "Projectile.h"

// 0x54093C (C1/C2). Store/call order TERAMATI from disassembly:
// CObject default ctor, then the physics constants and the
// bTunnelTransition OR, then CObject::SetIsStatic(false) as a
// direct (non-virtual) call, then the bIgnoresExplosions OR,
// then the virtual SetModelIndex slot-6 call, and finally
// ObjectCreatedBy = 5.
CProjectile::CProjectile(int32 nModelIndex) {
    // Quirk TERAMATI: bits 0x3A51B718, one ulp above 0.0008f
    // (0x3A51B717); the literal below rounds to the exact bits.
    // What source expression produced it is BELUM TERBUKTI.
    m_fBuoyancyConstant = 0.00080000004f; // 0xC4
    m_fMass = 1.0f;                       // 0xB0
    m_fTurnMass = 1.0f;                   // 0xB4
    m_fAirResistance = 0.99999f;          // 0xBC, bits 0x3F7FFF58
    m_fElasticity = 0.75f;                // 0xC0

    // Original ORs the whole 64 bits at +0x28 with 0x80000000
    // (bit 31 = bTunnelTransition, bdummy carried through).
    // Why a projectile sets this flag is BELUM TERBUKTI; the
    // behaviour is preserved as-is.
    m_nFlags.bTunnelTransition = 1;

    CObject::SetIsStatic(false);

    // Bit 23 of m_nPhysicalFlags (0x64), ORed in after
    // SetIsStatic returns, before SetModelIndex.
    m_nPhysicalFlags.bIgnoresExplosions = 1;

    // Virtual slot 6 in the original (indirect through the
    // vtable); resolves to CEntity::SetModelIndex(uint32).
    SetModelIndex(static_cast<uint32>(nModelIndex));

    ObjectCreatedBy = 5; // 0x1A0
}

// 0x5409D4 (D1/D2) tail-calls CObject::~CObject; 0x5409D8 (D0)
// calls it and then CObject::operator delete (inherited, pool
// stride quirk). No members of its own to destroy.
CProjectile::~CProjectile() = default;
