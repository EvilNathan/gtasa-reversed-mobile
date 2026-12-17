#include "RQMathFree.h"

#include <cstring>

// Bodies for RQMathFree.h; see there for addresses/quirks.
// 0x40 = the 16 floats only; dirty/pad never read.

bool operator==(const RQMatrix& a, const RQMatrix& b) { // 0x268F9C
    return std::memcmp(&a, &b, sizeof(a.arr)) == 0;
}

bool operator!=(const RQMatrix& a, const RQMatrix& b) { // 0x268FBC
    return std::memcmp(&a, &b, sizeof(a.arr)) != 0;
}
