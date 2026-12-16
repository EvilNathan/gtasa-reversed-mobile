// CEventScriptedAttractor reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5BF7FC..0x5BF870. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - CloneEditable re-constructs through the inline ctor
//    CEventScriptedAttractor(m_pEffect, m_pEntity), which
//    hard-wires the base forceUse argument to 0: a
//    m_forceUse mutated to 1 after construction is lost
//    in the clone, unlike CEventAttractor::CloneEditable
//    which copies it. The editable-response fields,
//    accumulated time and persistence reset as well.
//  - GetEventType is 48 while the inherited
//    CEventAttractor::AffectsPed gates on type 27, so
//    those gates never fire for this event (see header).
//  - D0 (0x5BF7FC) is CEventAttractor D2 plus a tail call
//    to CEvent::operator delete; here the implicit
//    destructor emits that same D0 (no own D1/D2 symbol
//    in the locked build, vtable slot 0 is the base D2).
//  - A full event pool makes CEvent::operator new return
//    nullptr and the inlined ctor then writes through it.
//
// No external functions are called from this TU beyond
// the inherited CEvent::operator new/delete and the
// CEventAttractor ctor/dtor (PLT relocations TERAMATI:
// _ZN6CEventnwEm, _ZN6CEventdlEPv,
// _ZN15CEventAttractorC2EP9C2dEffectP7CEntityh,
// _ZN15CEventAttractorD2Ev).

#include "EventScriptedAttractor.h"

// 0x5BF820
int32 CEventScriptedAttractor::GetEventType() const {
    return 48;
}

// 0x5BF828 — plain re-construction, see quirk note above.
CEvent* CEventScriptedAttractor::CloneEditable() const {
    return new CEventScriptedAttractor(m_pEffect, m_pEntity);
}
