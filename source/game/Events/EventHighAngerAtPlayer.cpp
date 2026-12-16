// CEventHighAngerAtPlayer reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x449FD8, 0x5BF308 and 0x5BF69C..0x5BF708. Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Behaviour (TERAMATI):
// - No own members; size 0x18 equals CEventEditableResponse.
// - Ctor (inline-only in the original, no ledger symbol)
//   runs only the CEventEditableResponse ctor.
// - D1/D2 are the shared empty base body 0x44C380; D0
//   (0x5BF69C) calls that body then tail-calls
//   CEvent::operator delete (pool free).
// - AffectsPed (0x449FD8) is `mov x0, x1; b CPed::IsAlive`:
//   ped is never null-checked, `this` is never read, and
//   IsAlive's w0 is returned unnormalised (quirks). The
//   bit-0 test below preserves the observable bool result,
//   like sibling events; upper bits of IsAlive's return are
//   BELUM TERBUKTI to ever be non-zero.
// - CloneEditable (0x5BF6D0) allocates 0x18 via
//   CEvent::operator new and plain-constructs, so
//   accumulated time, persistence and editable fields reset
//   (quirk); a full pool returns nullptr from operator new
//   and the inlined ctor then writes through it.

#include "EventHighAngerAtPlayer.h"

#include <cstdint>

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (Peds/Ped.cpp); CPed stays opaque in
// this TU. Bool result declared void* so the original
// unnormalised return is tested by bit 0, never normalised
// first.
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

namespace {

bool bit0(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 1) != 0;
}

} // namespace

CEventHighAngerAtPlayer::CEventHighAngerAtPlayer() = default;

CEventHighAngerAtPlayer::~CEventHighAngerAtPlayer() = default;

// 0x5BF6C0
int32 CEventHighAngerAtPlayer::GetEventType() const { return 51; }

// 0x5BF308
int32 CEventHighAngerAtPlayer::GetEventPriority() const { return 34; }

// 0x5BF6C8
int32 CEventHighAngerAtPlayer::GetLifeTime() const { return 0; }

// 0x449FD8 — no null check on ped (quirk TERAMATI).
bool CEventHighAngerAtPlayer::AffectsPed(CPed* ped) const {
    return bit0(ext::CPed__IsAlive(ped));
}

// 0x5BF6D0 — plain re-construction, see quirk note above.
CEvent* CEventHighAngerAtPlayer::CloneEditable() const {
    return new CEventHighAngerAtPlayer();
}
