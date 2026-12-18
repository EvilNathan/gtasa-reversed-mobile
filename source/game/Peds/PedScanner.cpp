#include "PedScanner.h"

// CPedScanner bodies; see PedScanner.h. CPed is only
// forward-declared, so IsAlive is reached through an
// asm-labelled external (original mangled name, TERAMATI
// via the PLT/GOT relocation at 0x844258 in the locked
// build; the function itself is already reversed in
// Ped.cpp).
bool ext_PedIsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");

// 0x5B6608. The original tests bit 0 of the IsAlive result
// (tbz w0, #0) and tail-calls the base scan directly
// (b 0x5B5DD4, no vtable dispatch); the qualified call
// below preserves the non-virtual dispatch (quirk
// TERAMATI). PED_SCAN == 1 is the literal loaded into w1.
void CPedScanner::ScanForPedsInRange(const CPed& ped) {
    if (ext_PedIsAlive(&ped))
        CEntityScanner::ScanForEntitiesInRange(PED_SCAN, ped);
}

// 0x5B664C. ldr x0, [x0, #0x90]; ret.
CPed* CPedScanner::GetClosestPedInRange() const {
    return reinterpret_cast<CPed*>(m_pClosestEntity);
}

// CPedScanner has no key function (no virtual override,
// implicit ctor/dtor), so its vtable is weak and only
// emitted where the class is instantiated -- and no TU
// instantiates it (opaque block inside CPedIntelligence,
// vptr stamped from an asm external). This never-called
// anchor forces the weak vtable emission here, matching
// the original weak _ZTV11CPedScanner (0x8330D0, 24 bytes,
// single inherited ScanForEntitiesInRange slot).
namespace {
__attribute__((used)) CPedScanner* EmitPedScannerVTable() {
    return new CPedScanner;
}
} // namespace
