// CDefaultAnimCallback::DefaultAnimCB — reimplemented from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified.
//
// 0x466664, 4 bytes, the whole body (TERAMATI):
//   ret
// The default animation finish/delete callback deliberately
// does nothing: neither the association nor the user data
// pointer is dereferenced, so passing nullptr for either is
// safe (TERAMATI from the empty body).

#include "DefaultAnimCallback.h"

void CDefaultAnimCallback::DefaultAnimCB(
    CAnimBlendAssociation* /*association*/, void* /*data*/) {}
