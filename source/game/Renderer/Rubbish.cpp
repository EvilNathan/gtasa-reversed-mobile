// CRubbish — reimplemented from the arm64 disassembly of the
// locked target (0x6DD16C). Reversed, NOT verified.
//
// The rubbish.cpp compile unit in the target contains only
// this one 4-byte function (DWARF low/high PC
// 0x6DD16C..0x6DD170, decl rubbish.cpp:752); the statics and
// other functions declared in Rubbish.h have no symbols, so
// nothing else is defined here.

#include "Rubbish.h"

// 0x6DD16C: single `ret` (TERAMATI). Quirk preserved: the
// bool is ignored and bRubbishInvisible is never written,
// despite the name.
void CRubbish::SetVisibility(bool) {}
