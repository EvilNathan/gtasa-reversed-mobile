// CEventHealthLow reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x449FC0, 0x5BF310
// and 0x5BF54C..0x5BF5BC. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed is a bare tail call to CPed::IsAlive(ped):
//    no health threshold is checked here, and ped is
//    dereferenced unchecked inside IsAlive.
//  - CloneEditable goes through the plain constructor, so
//    the accumulated time, persistence and editable-response
//    fields reset instead of being copied (the inherited
//    Clone() copies the editable fields back over). A full
//    event pool makes CEvent::operator new return nullptr
//    and the inlined constructor then writes through it.
//  - D0 (0x5BF54C) runs the shared empty
//    CEventEditableResponse destructor body, then the
//    inlined CEvent::operator delete pool free; here the
//    compiler emits the call to that same operator delete.
//    D1/D2 (0x44C380) are a bare ret, shared with the bases.
//
// CPed stays opaque; IsAlive is called through an
// asm-labelled external (already reversed in Peds/Ped.cpp).
// Its result is declared void* so the original bit-0 test
// is preserved, never normalised first.

#include "EventHealthLow.h"

#include <cstdint>

namespace ext {

void* CPed__IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8, tail-called as-is

} // namespace ext

namespace {

bool bit0(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 1) != 0;
}

} // namespace

CEventHealthLow::~CEventHealthLow() = default;

// 0x5BF570
int32 CEventHealthLow::GetEventType() const { return 53; }

// 0x5BF310
int32 CEventHealthLow::GetEventPriority() const { return 68; }

// 0x5BF578
int32 CEventHealthLow::GetLifeTime() const { return 0; }

// 0x5BF580 — plain re-construction, see quirk note above.
CEvent* CEventHealthLow::CloneEditable() const {
    return new CEventHealthLow();
}

// 0x449FC0
bool CEventHealthLow::AffectsPed(CPed* ped) const {
    return bit0(ext::CPed__IsAlive(ped));
}
