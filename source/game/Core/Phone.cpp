// CPhone reimplementation from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Both bodies are a single bare `ret` (4 bytes each):
//   CPhone()  0x3E3734 (C1/C2, one body, two symbols)
//   ~CPhone() 0x3E3738 (D1/D2, one body, two symbols)
// No external calls, no globals, no vtable. Quirk kept: the
// ctor initialises nothing — vecPosition, apMessages,
// TimeStuffHappened, pEntity, nState and bNearBy all keep
// whatever bytes were already in the storage (the anonymous
// union in Phone.h stops CVector's member initialisers from
// zeroing vecPosition). The dtor likewise releases nothing;
// apMessages/pEntity ownership stays with CPhoneInfo.

#include "Phone.h"

CPhone::CPhone() {}

CPhone::~CPhone() {}
