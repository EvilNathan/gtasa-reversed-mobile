// CEventHealthReallyLow reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x449FC8, 0x5BF300 and 0x5BF5BC..0x5BF62C. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked INFERENSI
// / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed is a bare tail call to CPed::IsAlive(ped): no
//    health threshold is tested here, ped is not null-checked,
//    and the raw result word is passed through (a bool caller
//    observes bit 0).
//  - CloneEditable goes through the plain constructor
//    (CEvent::operator new(0x18) + CEventEditableResponse ctor
//    + vtable install), so editable-response fields and
//    accumulated time/persistence reset instead of being
//    copied. A full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//  - D0 (0x5BF5BC) runs the shared empty
//    CEventEditableResponse destructor body (0x44C380), then
//    the inlined CEvent::operator delete pool free; here the
//    compiler emits the call to that same operator delete.
//    D1/D2 are that shared bare ret.

#include "EventHealthReallyLow.h"

#include <cstdint>

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (Peds/Ped.cpp); CPed stays opaque here.
// The result is declared void* so the original raw-word
// passthrough (bit 0 observed by bool callers) is preserved,
// never normalised first.
void* CPed__IsAlive(const CPed*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8, tail-called as-is

} // namespace ext

CEventHealthReallyLow::~CEventHealthReallyLow() = default;

// 0x5BF5E0
int32 CEventHealthReallyLow::GetEventType() const { return 52; }

// 0x5BF300
int32 CEventHealthReallyLow::GetEventPriority() const { return 69; }

// 0x5BF5E8
int32 CEventHealthReallyLow::GetLifeTime() const { return 0; }

// 0x5BF5F0 — plain re-construction, see quirk note above.
CEvent* CEventHealthReallyLow::CloneEditable() const {
    return new CEventHealthReallyLow();
}

// 0x449FC8 — bare tail call, see quirk note above.
bool CEventHealthReallyLow::AffectsPed(CPed* ped) const {
    return (reinterpret_cast<uintptr_t>(ext::CPed__IsAlive(ped)) &
            1) != 0;
}
