#include "SerializedColTriangle.h"

#include <cstdlib>

// 0x4D1EF4, 112 bytes. Reimplemented from the arm64 disassembly
// of the locked target; claims are TERAMATI unless noted.
//
// Quirks kept as-is:
//  - Allocates with plain libc malloc (PLT malloc@LIBC), not
//    CMemoryMgr::Malloc or operator new[].
//  - The allocation happens unconditionally, sized
//    sign-extended(num) * 0x10 (sbfiz x0, w1, #4, #32): num < 1
//    still calls malloc (0, or a huge size for negative num) and
//    returns its result untouched, loop skipped (cmp w20, #1 /
//    b.lt). Neither fromArray nor the malloc result is
//    null-checked, so a failed malloc with num >= 1 is written
//    through as a null pointer.
//  - Indices are zero-extended uint16 -> int32 (ldrh + stur w),
//    never sign-extended.
//  - CColTriangle tail padding (0x0E..0x0F) is never written and
//    keeps whatever malloc returned.
//  - No endianness swap here (that is the separate
//    SwapEndianness<CSerializedColTriangle> at 0x4D1EE4, not in
//    this batch).
CColTriangle* CSerializedColTriangle::Fixup(
    CSerializedColTriangle* fromArray, int num) {
    CColTriangle* ret = static_cast<CColTriangle*>(
        std::malloc(static_cast<std::size_t>(num) *
                    sizeof(CColTriangle)));
    for (int i = 0; i < num; i++) {
        ret[i].m_nIndex1 = fromArray[i].m_nIndex1;
        ret[i].m_nIndex2 = fromArray[i].m_nIndex2;
        ret[i].m_nIndex3 = fromArray[i].m_nIndex3;
        ret[i].m_nSurfaceType = fromArray[i].m_nSurfaceType;
        ret[i].m_nLighting = fromArray[i].m_nLighting;
    }
    return ret;
}
