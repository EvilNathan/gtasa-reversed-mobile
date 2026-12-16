// CEventLowAngerAtPlayer reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x449FD0, 0x5BF318 and 0x5BF62C..0x5BF698.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed is a bare tail call to CPed::IsAlive(ped)
//    (0x59AFC8): the event itself is never consulted, so any
//    alive ped is "affected" and a dead ped never is; ped is
//    not null-checked.
//  - GetLifeTime is 0, yet IsValid stays the inherited
//    CEvent body (persistent or accumulated <= 0).
//  - GetSourceEntity is NOT overridden (vtable slot 11 is
//    CEvent::GetSourceEntity), so it returns nullptr; there
//    is no source entity and no member to expose.
//  - CloneEditable goes through the plain (inlined) ctor, so
//    the editable-response fields reset (task 200, facial
//    -1, witnessed-first-hand true, accumulated time 0)
//    instead of being copied; a full event pool makes
//    CEvent::operator new return nullptr and the inlined
//    ctor then writes through it. The inherited
//    CEventEditableResponse::Clone() copies the editable
//    fields over the CloneEditable result, as usual.
//  - D0 calls CEventEditableResponse::~CEventEditableResponse
//    (D2, shared empty body 0x44C380) and then tail-calls
//    CEvent::operator delete (0x4413A8); the compiler-emitted
//    deleting destructor over the inherited operator delete
//    reproduces that.

#include "EventLowAngerAtPlayer.h"

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
bool CPed__IsAlive(const CPed*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8, tail-called as-is

} // namespace ext

// D1/D2 0x44C380 is the shared empty base body; D0 0x5BF62C
// additionally frees through CEvent::operator delete.
CEventLowAngerAtPlayer::~CEventLowAngerAtPlayer() = default;

// 0x5BF650
int32 CEventLowAngerAtPlayer::GetEventType() const { return 50; }

// 0x5BF318
int32 CEventLowAngerAtPlayer::GetEventPriority() const {
    return 33;
}

// 0x5BF658
int32 CEventLowAngerAtPlayer::GetLifeTime() const { return 0; }

// 0x5BF660 — plain re-construction, see quirk note above.
// Allocation is the inherited CEvent::operator new with size
// 0x18 (TERAMATI `orr w0, wzr, #0x18`).
CEvent* CEventLowAngerAtPlayer::CloneEditable() const {
    return new CEventLowAngerAtPlayer();
}

// 0x449FD0 — tail call, `this` unused (quirk TERAMATI).
bool CEventLowAngerAtPlayer::AffectsPed(CPed* ped) const {
    return ext::CPed__IsAlive(ped);
}
