#include "SerializedColTrianglePlane.h"

#include <cstdlib>

// 0x4D2780. External: malloc via PLT 0x224150 (TERAMATI).
// Scale constant at 0x73E77C is 0.000244140625f = 1/4096
// (TERAMATI in .rodata). The offset field is converted with
// scvtf only, no fmul (TERAMATI) — see header.
CColTrianglePlane* CSerializedColTrianglePlane::Fixup(
    CSerializedColTrianglePlane* planes, int count) {
    auto* out = static_cast<CColTrianglePlane*>(std::malloc(
        static_cast<std::size_t>(static_cast<int64>(count) * 0x14)));
    for (int i = 0; i < count; ++i) {
        out[i].m_compressedNormal.x =
            static_cast<float>(planes[i].m_compressedNormal.x) *
            0.000244140625f;
        out[i].m_compressedNormal.y =
            static_cast<float>(planes[i].m_compressedNormal.y) *
            0.000244140625f;
        out[i].m_compressedNormal.z =
            static_cast<float>(planes[i].m_compressedNormal.z) *
            0.000244140625f;
        out[i].m_compressedNormalOffset =
            static_cast<float>(planes[i].m_compressedNormalOffset);
        out[i].m_nPrincipalAxis = planes[i].m_nPrincipalAxis;
    }
    return out;
}
