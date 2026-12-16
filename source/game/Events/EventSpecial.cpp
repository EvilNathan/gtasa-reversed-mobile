#include "EventSpecial.h"

// CEventSpecial reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44AFB0..0x44B024,
// 0x44C380 and 0x44E7FC..0x44E8C0. Status: reversed, NOT yet
// verified on device. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed ignores its ped argument entirely and always
//    returns true, nullptr included.
//  - CloneEditable goes through the plain ctor: accumulated
//    time, persistence and the editable fields reset. A full
//    event pool makes CEvent::operator new return nullptr and
//    the inlined ctor then writes through it.
//  - D0 (0x44AFD4) is the inlined CEvent::operator delete pool
//    free with no null/bounds check; here the compiler emits
//    the call to that same operator delete.
// No externals are referenced by this TU beyond the canonical
// base classes (CEvent / CEventEditableResponse).

CEventSpecial::CEventSpecial() = default;

CEventSpecial::~CEventSpecial() = default;

int32 CEventSpecial::GetEventType() const {
    return 42;
}

int32 CEventSpecial::GetEventPriority() const {
    return 52;
}

int32 CEventSpecial::GetLifeTime() const {
    return 0;
}

CEvent* CEventSpecial::CloneEditable() const {
    return new CEventSpecial();
}

bool CEventSpecial::AffectsPed(CPed* ped) const {
    (void)ped;
    return true;
}
