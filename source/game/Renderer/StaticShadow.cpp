// CStaticShadow — reimplemented from the arm64 disassembly of
// the locked target (Free 0x6DD96C, 48 bytes). Reversed, NOT
// verified. All offsets TERAMATI unless marked otherwise.
//
// Disassembly (TERAMATI):
//   ldr x8, [x0, #0x8]          ; pFirstBunch
//   cbz x8, .clear
//   adrp/ldr x10, GOT slot for _ZN8CShadows15pEmptyBunchListE
//                               ; (0xCF6AA8, R_AARCH64_GLOB_DAT)
//   ldr x9, [x10]               ; old empty-list head
//   str x8, [x10]               ; head = pFirstBunch (before walk)
// .walk:
//   mov x10, x8
//   ldr x8, [x10, #0x58]        ; CPolyBunch::pNext
//   cbnz x8, .walk
//   str x9, [x10, #0x58]        ; tail->pNext = old head
// .clear:
//   stp xzr, xzr, [x0]          ; ID = 0, pFirstBunch = nullptr
//   ret
// No calls, no other field is read or written.

#include "StaticShadow.h"

void CStaticShadow::Free() {
    if (pFirstBunch) {
        CPolyBunch* const oldHead = CShadows::pEmptyBunchList;
        // Head stored before the tail walk (TERAMATI order).
        CShadows::pEmptyBunchList = pFirstBunch;
        CPolyBunch* tail = pFirstBunch;
        while (tail->pNext)
            tail = tail->pNext;
        tail->pNext = oldHead;
    }
    // Unconditional, and nothing else is cleared (quirk: all
    // other fields keep their stale values).
    ID = 0;
    pFirstBunch = nullptr;
}
