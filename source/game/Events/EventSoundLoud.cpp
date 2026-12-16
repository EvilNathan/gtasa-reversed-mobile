// CEventSoundLoud reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11, verified), disassembly
// 0x44B8C0..0x44B944 — the class's only ledger function.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Gate order is IsPlayer, then IsAlive, then the virtual
//    GetSourceEntity (vtable slot 11, +0x58): a player ped is
//    rejected without asking IsAlive, a dead ped without
//    asking for the source.
//  - A null source entity returns false — the opposite of
//    CEventSoundQuiet::AffectsPed, where a null source
//    affects any live non-player ped. Here the cbz lands on
//    the epilogue with w0 still 0.
//  - The ped pointer is never null-checked; IsPlayer is
//    called on it unconditionally.
//  - The threshold is >= 70.0f (rodata 0x739180) via
//    fcmp/cset ge, so a NaN sound level yields false.
//  - GetSoundLevel is called with a null entity argument, so
//    its same-source early-out can never fire from here.
//
// CPed stays opaque; its position is reached by offset and
// the ped queries are called through asm-labelled externals,
// like the other reversed classes. Field-name comments are
// INFERENSI unless they are DWARF members of CEventSoundLoud
// itself.

#include "EventSoundLoud.h"

#include "../Core/Vector.h"

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CPed__IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CPlaceable position: matrix translation at m_pMat+0x30 when
// a matrix is allocated, else the simple transform at +0x08
// (INFERENSI field names, offsets TERAMATI).
const CVector& EntityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return field<CVector>(entity, 0x08);
    return field<CVector>(matrix, 0x30);
}

} // namespace

// 0x44B8C0
bool CEventSoundLoud::AffectsPed(CPed* ped) const {
    if (ext::CPed__IsPlayer(ped))
        return false;
    if (!ext::CPed__IsAlive(ped))
        return false;
    if (!GetSourceEntity())
        return false;
    return GetSoundLevel(nullptr, EntityPos(ped)) >= 70.0f;
}
