#include "ListItem.h"

// ListItem_c bodies, Effects/fxList.cpp in the original. Addresses
// are the locked arm64 build; see ListItem.h for quirks. No
// external calls (TERAMATI): the ctor is `stp xzr, xzr, [x0]; ret`
// and the dtor is a bare `ret`.

ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {} // 0x43D7B8 (C1/C2)

ListItem_c::~ListItem_c() {} // 0x43D7C0 (D1/D2): empty, links untouched
