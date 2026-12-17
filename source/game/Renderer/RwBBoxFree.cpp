// RwBBoxFree — RWMBR/SDK/src/babbox.cpp, see RwBBoxFree.h for
// layout and quirks. Status: reversed, NOT verified on device.
#include "RwBBoxFree.h"

// 0x26B2C8. verts[0] is read unconditionally; the loop is the
// original countdown (w9 = 1 - numVerts, ++w9 until wrap), so
// numVerts <= 0 keeps adding out-of-bounds points instead of
// returning. The uint32 counter reproduces the wrap exactly
// ((numVerts - 1) mod 2^32 iterations) without signed-overflow
// UB. AddPoint is inlined in the original loop; calling it
// here is the same sequence of loads/stores.
RwBBox* RwBBoxCalculate(RwBBox* bbox, const RwV3d* verts,
                        int32 numVerts) {
    RwBBoxInitialize(bbox, verts);
    uint32 remaining = static_cast<uint32>(numVerts);
    while (--remaining != 0) {
        ++verts;
        RwBBoxAddPoint(bbox, verts);
    }
    return bbox;
}

// 0x26B38C. inf is stored before sup in the original; the
// order only matters if point aliases bbox, and this order
// matches it there too.
RwBBox* RwBBoxInitialize(RwBBox* bbox, const RwV3d* point) {
    bbox->inf = *point;
    bbox->sup = *point;
    return bbox;
}

// 0x26B3B0. Branch conditions TERAMATI: inf moves only on an
// ordered inf > point (fcmp + b.le skips, NaN included), sup
// moves whenever !(sup >= point) (fcmp + b.ge skips, NaN does
// not skip) — hence the NaN asymmetry in the header. Do not
// "simplify" !(sup >= point) to sup < point: they differ on
// NaN, and the host tests pin that.
RwBBox* RwBBoxAddPoint(RwBBox* bbox, const RwV3d* point) {
    if (bbox->inf.x > point->x)
        bbox->inf.x = point->x;
    if (bbox->inf.y > point->y)
        bbox->inf.y = point->y;
    if (bbox->inf.z > point->z)
        bbox->inf.z = point->z;
    if (!(bbox->sup.x >= point->x))
        bbox->sup.x = point->x;
    if (!(bbox->sup.y >= point->y))
        bbox->sup.y = point->y;
    if (!(bbox->sup.z >= point->z))
        bbox->sup.z = point->z;
    return bbox;
}

// 0x26B42C. Same condition asymmetry: the inf checks reject
// only on an ordered inf > point (NaN passes), the sup checks
// reject on !(sup >= point) (NaN rejects), and the final axis
// is cset ge. Inclusive on every face.
RwBool RwBBoxContainsPoint(const RwBBox* bbox,
                           const RwV3d* point) {
    if (bbox->inf.x > point->x)
        return 0;
    if (bbox->inf.y > point->y)
        return 0;
    if (bbox->inf.z > point->z)
        return 0;
    if (!(bbox->sup.x >= point->x))
        return 0;
    if (!(bbox->sup.y >= point->y))
        return 0;
    return bbox->sup.z >= point->z ? 1 : 0;
}
