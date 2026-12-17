// FurnitureManagerFree -- reimplemented from the arm64
// disassembly of the locked target (0x236448, 0x236490).
// Reversed, NOT verified on device. See
// FurnitureManagerFree.h for layouts, quirks and the
// _GLOBAL__sub_I_FurnitureManager.cpp registration order.

#include "FurnitureManagerFree.h"

// 0x236448, size 72, decl FurnitureManager.cpp:37.
// TERAMATI: x19 starts at g_subGroupStore+0x1BE0
// (&[127].m_furnitureList), x20 counts -0x1C00 up by 0x38
// to 0; each step calls List_c::~List_c D1 (PLT 0x222310,
// GOT 0x842238 -> 0x43D7D0) on x19, then ListItem_c::
// ~ListItem_c D2 (PLT 0x2281D0, GOT 0x845198 -> 0x43D7C0)
// on x19-0x18, then x19 -= 0x38. The implicit
// FurnitureSubGroup_c destructor is exactly that pair, in
// that order.
extern "C" void FurnitureManagerFreeGlobalArrayDtor() {
    for (int32 i = 127; i >= 0; --i)
        g_subGroupStore[i].~FurnitureSubGroup_c();
}

// 0x236490, size 56, decl FurnitureManager.cpp:40.
// TERAMATI: offset starts at 0x1FE0 and steps down by 0x20
// until it passes 0 (cmn #0x20 / b.ne); each step calls
// ListItem_c::~ListItem_c D2 (PLT 0x2281D0, GOT 0x845198
// -> 0x43D7C0) on g_furnitureStore+offset. The implicit
// Furniture_c destructor is exactly that call.
extern "C" void FurnitureManagerFreeGlobalArrayDtor3() {
    for (int32 i = 255; i >= 0; --i)
        g_furnitureStore[i].~Furniture_c();
}
