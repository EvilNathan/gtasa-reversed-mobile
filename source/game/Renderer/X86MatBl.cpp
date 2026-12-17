// X86MatBl.cpp — see X86MatBl.h. Bodies from the arm64
// disassembly of RWMBR/SDK/plugin/skin2/mbr/x86matbl.cpp in
// the locked target (0x25CAF8..0x25D3D8). Status: reversed,
// NOT verified.

#include "X86MatBl.h"

#include <cstring>

// --- externals (exact original mangling) ---
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2); // 0x27E230
RwMatrixTag* RwMatrixInvert(RwMatrixTag* matrixOut,
                            const RwMatrixTag* matrixIn);
                                                         // 0x27E7C8
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);              // 0x26FE10
// RpSkinGetSkinToBoneMatrices (0x25E264, extern "C") and
// _rpSkinGlobals (0x894798) come from RpSkin.h.

namespace {

// RwMatrixTag is incomplete here (see header); matrices are
// 0x40 bytes and reached by offset.
RwMatrixTag* MatAt(RwMatrixTag* base, int32 i) {
    return reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<char*>(base) + i * 0x40);
}
RwMatrixTag* HierarchyMatrices(RpHAnimHierarchy* hierarchy) {
    return static_cast<RwMatrixTag*>(hierarchy->pMatrixArray);
}

} // namespace

RwMatrixTag* _rpSkinPrepareAtomicMatrix(
    RpAtomic* atomic, RpSkin* skin,
    RpHAnimHierarchy* hierarchy) { // 0x25CAF8
    if (!hierarchy)
        return nullptr;
    RwMatrixTag* aligned = _rpSkinGlobals.matrixCache.aligned;
    RwMatrixTag* invBone = RpSkinGetSkinToBoneMatrices(skin);
    alignas(16) unsigned char tmpBuf[0x40];
    alignas(16) unsigned char invAtomicBuf[0x40];
    RwMatrixTag* tmp = reinterpret_cast<RwMatrixTag*>(tmpBuf);
    RwMatrixTag* invAtomic =
        reinterpret_cast<RwMatrixTag*>(invAtomicBuf);

    if (hierarchy->flags & 0x2) { // NOMATRICES
        RwMatrixInvert(invAtomic, RwFrameGetLTM(atomic->frame));
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            RwMatrixMultiply(
                tmp, MatAt(invBone, i),
                RwFrameGetLTM(hierarchy->pNodeInfo[i].pFrame));
            RwMatrixMultiply(MatAt(aligned, i), tmp, invAtomic);
        }
    } else if (hierarchy->flags & 0x4000) { // LOCALSPACE
        for (int32 i = 0; i < hierarchy->numNodes; i++)
            RwMatrixMultiply(MatAt(aligned, i), MatAt(invBone, i),
                             MatAt(HierarchyMatrices(hierarchy),
                                   i));
    } else {
        RwMatrixInvert(invAtomic, RwFrameGetLTM(atomic->frame));
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            RwMatrixMultiply(tmp, MatAt(invBone, i),
                             MatAt(HierarchyMatrices(hierarchy),
                                   i));
            RwMatrixMultiply(MatAt(aligned, i), tmp, invAtomic);
        }
    }
    return aligned;
}

RwMatrixTag* _rpSkinPrepareAtomicMatrixWorldSpace(
    RpAtomic* atomic, RpSkin* skin,
    RpHAnimHierarchy* hierarchy) { // 0x25CC7C
    if (!hierarchy)
        return nullptr;
    RwMatrixTag* aligned = _rpSkinGlobals.matrixCache.aligned;
    RwMatrixTag* invBone = RpSkinGetSkinToBoneMatrices(skin);
    alignas(16) unsigned char tmpBuf[0x40];
    RwMatrixTag* tmp = reinterpret_cast<RwMatrixTag*>(tmpBuf);

    if (hierarchy->flags & 0x2) { // NOMATRICES
        for (int32 i = 0; i < hierarchy->numNodes; i++)
            RwMatrixMultiply(
                MatAt(aligned, i), MatAt(invBone, i),
                RwFrameGetLTM(hierarchy->pNodeInfo[i].pFrame));
    } else if (hierarchy->flags & 0x4000) { // LOCALSPACE
        RwMatrixTag* atomicLTM = RwFrameGetLTM(atomic->frame);
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            RwMatrixMultiply(tmp, MatAt(invBone, i),
                             MatAt(HierarchyMatrices(hierarchy),
                                   i));
            RwMatrixMultiply(MatAt(aligned, i), tmp, atomicLTM);
        }
    } else {
        for (int32 i = 0; i < hierarchy->numNodes; i++)
            RwMatrixMultiply(MatAt(aligned, i), MatAt(invBone, i),
                             MatAt(HierarchyMatrices(hierarchy),
                                   i));
    }
    return aligned;
}

void _rpSkinGenericMatrixBlend(int32 numVertices,
                               const RwMatrixWeights* weights,
                               const uint32* indices,
                               const RwMatrixTag* matrices,
                               uint8* dst, const RwV3d* verts,
                               uint8* dstNormals,
                               const RwV3d* normals,
                               uint32 stride) { // 0x25CDD0
    const float* mats = reinterpret_cast<const float*>(matrices);
    for (int32 v = 0; v < numVertices; v++) {
        float* out = reinterpret_cast<float*>(dst);
        float* outNormal = reinterpret_cast<float*>(dstNormals);
        const float* w = &weights->w0;
        const uint8* indexBytes =
            reinterpret_cast<const uint8*>(indices);
        for (int32 k = 0; k < 4; k++) {
            int32 bits;
            std::memcpy(&bits, &w[k], sizeof(bits));
            if (bits < 1)
                break; // drops this and all later influences
            // right 0x00, up 0x10, at 0x20, pos 0x30 (floats
            // 0/4/8/12); out.c = right.c*x + up.c*y + at.c*z
            // (+ pos.c for positions).
            const float* m = mats + indexBytes[k] * 16;
            for (int32 c = 0; c < 3; c++) {
                const float pos =
                    m[c] * verts->x + m[4 + c] * verts->y +
                    m[8 + c] * verts->z + m[12 + c];
                if (k == 0)
                    out[c] = w[k] * pos;
                else
                    out[c] += w[k] * pos;
            }
            if (normals) {
                for (int32 c = 0; c < 3; c++) {
                    const float n = m[c] * normals->x +
                                    m[4 + c] * normals->y +
                                    m[8 + c] * normals->z;
                    if (k == 0)
                        outNormal[c] = w[k] * n;
                    else
                        outNormal[c] += w[k] * n;
                }
            }
        }
        weights++;
        indices++;
        verts++;
        if (normals)
            normals++;
        dst += stride;
        if (dstNormals)
            dstNormals += stride;
    }
}
