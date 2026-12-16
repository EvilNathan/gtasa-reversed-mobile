// CEventEscalator reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44BFB0..0x44C070, 0x5BF2D0 and 0x5BF788..0x5BF7FC.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - TakesPriorityOver compares event TYPES, not
//    priorities: it wins over every event of a different
//    type and loses to every same-type event, whatever
//    the priorities are. The other event's GetEventType()
//    is called first, then this one's, both virtually.
//  - AffectsPed rejects players outright and only accepts
//    a ped standing on an escalator-step model
//    (MI_ESCALATORSTEP / MI_ESCALATORSTEP8). IsAlive and
//    IsPlayer results are tested by bit 0 only (tbz/tbnz).
//  - The standing-on entity's model index is loaded
//    sign-extended (ldrsh at +0x32, CEntity::m_nModelIndex)
//    while the MI_* globals are loaded zero-extended
//    (ldrh, uint16 globals of size 2): a model index with
//    bit 15 set can therefore never match. The int16 vs
//    uint16 comparison below reproduces exactly that.
//  - Clone goes through the ctor: accumulated time and
//    persistence reset. The original zeroes the 0x10
//    bytes before calling CEvent::CEvent (stp xzr, xzr);
//    a full event pool makes CEvent::operator new return
//    nullptr and the inlined ctor then writes through it.
//  - D0 (0x5BF788) is the inlined CEvent::operator delete
//    pool free after the base CEvent D2 call, with no
//    null/bounds check; here the compiler emits the call
//    to that same operator delete. D1/D2 have no own
//    symbol (vtable slot 0 is CEvent::~CEvent, 0x44C380).
//
// CPed stays opaque; the one field read is ped+0x6F8
// m_pEntityStandingOn (name from Peds/Ped.h, offset
// TERAMATI). CPed::IsAlive / IsPlayer are called through
// asm-labelled externals (both already reversed elsewhere
// in this repo, Peds/Ped.cpp).

#include "EventEscalator.h"

#include <cstdint>

// Model-index globals, uint16 (size 2 in the locked
// build): MI_ESCALATORSTEP @ 0x886290, MI_ESCALATORSTEP8
// @ 0x886292 (TERAMATI addresses/sizes; the escalator-step
// meaning is INFERENSI from the names).
extern uint16 MI_ESCALATORSTEP;
extern uint16 MI_ESCALATORSTEP8;

namespace ext {

// Bool results are declared void* so the original bit-0
// test (tbz/tbnz) is preserved, never normalised first.
void* CPed__IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CPed__IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv"); // 0x595400

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 1) != 0;
}

} // namespace

int32 CEventEscalator::GetEventType() const {
    return 74;
}

int32 CEventEscalator::GetEventPriority() const {
    return 56;
}

int32 CEventEscalator::GetLifeTime() const {
    return 0;
}

CEvent* CEventEscalator::Clone() const {
    return new CEventEscalator();
}

bool CEventEscalator::AffectsPed(CPed* ped) const {
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    if (bit0(ext::CPed__IsPlayer(ped)))
        return false;
    const void* standingOn = field<const void*>(ped, 0x6F8);
    if (!standingOn)
        return false;
    // Sign-extended int16 model index vs zero-extended
    // uint16 globals (quirk TERAMATI, see header note).
    const int16 modelIndex = field<int16>(standingOn, 0x32);
    if (modelIndex == MI_ESCALATORSTEP)
        return true;
    return modelIndex == MI_ESCALATORSTEP8;
}

bool CEventEscalator::TakesPriorityOver(
    const CEvent& other) const {
    // Other first, then this (order TERAMATI); types are
    // compared, never priorities (quirk TERAMATI).
    const int32 otherType = other.GetEventType();
    return otherType != GetEventType();
}
