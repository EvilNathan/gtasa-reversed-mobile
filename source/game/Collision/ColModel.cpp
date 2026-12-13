#include "ColModel.h"
#include "Collision.h"  // CCollision::RemoveTrianglePlanes

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

// Bodies from the arm64 disassembly of the locked target build;
// addresses per function in ColModel.h. Allocation goes through
// CMemoryMgr::Malloc/Free (0x6F7A68/0x6F7A64), libc free, or global
// operator new/delete exactly where the original does — the three
// are mixed freely in the original and that is preserved.

namespace {

void FreeIf(void* ptr) {
    if (ptr)
        CMemoryMgr::Free(ptr);
}

// Counted-array copy shared by spheres/boxes/triangles/shadow
// triangles (TERAMATI pattern in Copy 0x3A3EB8): a zero source count
// frees and nulls the destination; a changed count reallocates;
// an equal count reuses the existing allocation. The element loop
// bound is the sign-extended count compared unsigned, as in the
// original (a negative count therefore runs off the end there too).
template <typename T, typename Count, typename CopyOne>
void CopyArray(T*& dst, Count& dstCount, const T* src, Count srcCount,
               CopyOne copyOne) {
    if (srcCount == 0) {
        FreeIf(dst);
        dstCount = 0;
        dst = nullptr;
        return;
    }
    if (dstCount != srcCount) {
        dstCount = srcCount;
        FreeIf(dst);
        dst = static_cast<T*>(CMemoryMgr::Malloc(
            sizeof(T) * static_cast<unsigned long>(
                            static_cast<int64>(dstCount))));
    }
    const uint32 n = static_cast<uint32>(static_cast<int32>(dstCount));
    for (uint32 i = 0; i < n; ++i)
        copyOne(dst[i], src[i]);
}

// Vertex-array copy (TERAMATI 0x3A4148/0x3A426C): the destination is
// always freed and reallocated with (maxIndex + 1) & 0xFFFF vectors,
// where the running maximum is compared against its own low 16 bits
// (uxth in the original) — an index of 0x10000 therefore yields a
// 1-vector allocation. If that count wraps to 0 the destination
// pointer is left dangling at the freed block.
void CopyVectors(CollisionVector*& dst, const CollisionVector* src,
                 const CColTriangle* triangles, int32 nTriangles) {
    int32 maxIndex = 0;
    const uint32 n = static_cast<uint32>(nTriangles);
    for (uint32 i = 0; i < n; ++i) {
        const int32 indices[3] = {triangles[i].m_nIndex1,
                                  triangles[i].m_nIndex2,
                                  triangles[i].m_nIndex3};
        for (int32 index : indices) {
            if (index > static_cast<int32>(static_cast<uint16>(maxIndex)))
                maxIndex = index;
        }
    }
    const uint32 nVectors = static_cast<uint32>(maxIndex + 1) & 0xFFFF;
    FreeIf(dst);
    if (nVectors != 0) {
        dst = static_cast<CollisionVector*>(
            CMemoryMgr::Malloc(nVectors * sizeof(CollisionVector)));
        std::memcpy(dst, src, nVectors * sizeof(CollisionVector));
    }
}

int32 NoVectors(const CColTriangle* triangles, int32 nTriangles) {
    if (nTriangles < 1)
        return 1;
    int32 maxIndex = 0;
    for (int32 i = 0; i < nTriangles; ++i) {
        const int32 indices[3] = {triangles[i].m_nIndex1,
                                  triangles[i].m_nIndex2,
                                  triangles[i].m_nIndex3};
        for (int32 index : indices) {
            if (index > maxIndex)
                maxIndex = index;
        }
    }
    return maxIndex + 1;
}

// libc-free of the four "uncompressed" arrays (TERAMATI in
// ~CColModel/MakeMultipleAlloc/RemoveCollisionVolumes).
void FreeUncompressed(CCollisionData* data) {
    if (data->m_pTriCompressedVectorArray)
        std::free(data->m_pTriCompressedVectorArray);
    if (data->m_pTriangleArray)
        std::free(data->m_pTriangleArray);
    if (data->m_pTriCompressedShadVectorArray)
        std::free(data->m_pTriCompressedShadVectorArray);
    if (data->m_pShadTriangleArray)
        std::free(data->m_pShadTriangleArray);
}

// Shared tail of ~CColModel (0x3A45D4) and
// CColModel::RemoveCollisionVolumes (0x3A4A80); the latter also
// nulls m_pColData afterwards, the destructor does not.
void FreeColData(CColModel& model) {
    CCollisionData* data = model.m_pColData;
    if (!data)
        return;
    if (model.m_deleteUncompressed) {
        FreeUncompressed(data);
        model.m_deleteUncompressed = 0;
    }
    if (model.m_useSingleAlloc) {
        CCollision::RemoveTrianglePlanes(data);
        CMemoryMgr::Free(data);
    } else {
        data->RemoveCollisionVolumes();
        ::operator delete(data);
    }
}

}  // namespace

// 0x3A6674. CrossProduct(edge2, edge1), operand order TERAMATI
// (x0 = &edge2, x1 = &edge1 at 0x3A66D8).
void CColTrianglePlane::Set(const CVector* vertices,
                            CColTriangle& triangle) {
    const CVector& v1 = vertices[triangle.m_nIndex1];
    const CVector& v2 = vertices[triangle.m_nIndex2];
    const CVector& v3 = vertices[triangle.m_nIndex3];
    const CVector edge1(v2.x - v1.x, v2.y - v1.y, v2.z - v1.z);
    const CVector edge2(v3.x - v1.x, v3.y - v1.y, v3.z - v1.z);
    CVector normal = CrossProduct(edge2, edge1);
    normal.Normalise();
    m_compressedNormal = normal;
    // fmadd order in the original: y term first, then x, then z.
    m_compressedNormalOffset =
        v1.y * normal.y + v1.x * normal.x + v1.z * normal.z;
    const float ax = std::fabs(normal.x);
    const float ay = std::fabs(normal.y);
    const float az = std::fabs(normal.z);
    if (ax > ay && ax > az)
        m_nPrincipalAxis = !(normal.x > 0.0f) ? 1 : 0;
    else if (ay > az)
        m_nPrincipalAxis = normal.y > 0.0f ? 2 : 3;
    else
        m_nPrincipalAxis = normal.z > 0.0f ? 4 : 5;
}

// 0x3A3DDC. Counts zeroed, flag bits cleared (the rest of the flag
// byte is preserved: and #0xf8), everything from m_pSphereArray on
// memset to 0 (0x48 bytes).
CCollisionData::CCollisionData()
    : m_nNoOfSpheres(0),
      m_nNoOfBoxes(0),
      m_nNoOfTriangles(0),
      m_nNoOfLines(0),
      m_useDisksNotLines(0),
      m_useColModelSections(0),
      m_hasShadowTris(0),
      m_pSphereArray(nullptr),
      m_pBoxArray(nullptr),
      m_pLineArray(nullptr),
      m_pTriCompressedVectorArray(nullptr),
      m_pTriangleArray(nullptr),
      m_pTrianglePlaneArray(nullptr),
      m_nNoOfShadTriangles(0),
      m_nNoOfShadTriangleVerts(0),
      m_pTriCompressedShadVectorArray(nullptr),
      m_pShadTriangleArray(nullptr),
      m_modelSec(nullptr) {}

// 0x3A3E14.
void CCollisionData::RemoveCollisionVolumes() {
    FreeIf(m_pSphereArray);
    FreeIf(m_pLineArray);
    FreeIf(m_pBoxArray);
    FreeIf(m_pTriCompressedVectorArray);
    FreeIf(m_pTriangleArray);
    FreeIf(m_pShadTriangleArray);
    FreeIf(m_pTriCompressedShadVectorArray);
    CCollision::RemoveTrianglePlanes(this);
    m_nNoOfSpheres = 0;
    m_nNoOfBoxes = 0;
    m_nNoOfTriangles = 0;
    m_nNoOfLines = 0;
    m_pSphereArray = nullptr;
    m_pBoxArray = nullptr;
    m_pLineArray = nullptr;
    m_pTriCompressedVectorArray = nullptr;
    m_pTriangleArray = nullptr;
    m_pTriCompressedShadVectorArray = nullptr;
    m_pShadTriangleArray = nullptr;
    // m_pTrianglePlaneArray, shadow counts, m_modelSec and the flag
    // byte are deliberately left untouched (TERAMATI).
}

// 0x3A3EB8.
CCollisionData& CCollisionData::Copy(const CCollisionData& other) {
    // Spheres: 0x13 of each 0x14-byte element is copied; the tail
    // padding byte keeps its old value (TERAMATI).
    CopyArray(m_pSphereArray, m_nNoOfSpheres, other.m_pSphereArray,
              other.m_nNoOfSpheres, [](CColSphere& dst,
                                        const CColSphere& src) {
                  std::memcpy(static_cast<void*>(&dst), &src, 0x13);
              });

    // Lines/disks share one slot; realloc also on a kind change.
    if (other.m_nNoOfLines == 0) {
        FreeIf(m_pLineArray);
        m_nNoOfLines = 0;
        m_pLineArray = nullptr;
    } else {
        const std::size_t elemSize =
            other.m_useDisksNotLines ? sizeof(CColDisk) : sizeof(CColLine);
        if (m_nNoOfLines != other.m_nNoOfLines ||
            m_useDisksNotLines != other.m_useDisksNotLines) {
            m_nNoOfLines = other.m_nNoOfLines;
            FreeIf(m_pLineArray);
            m_pLineArray = static_cast<CColLine*>(CMemoryMgr::Malloc(
                elemSize * static_cast<unsigned long>(
                               static_cast<int64>(m_nNoOfLines))));
        }
        std::memcpy(m_pLineArray, other.m_pLineArray,
                    elemSize * static_cast<uint32>(
                                   static_cast<int32>(m_nNoOfLines)));
    }
    m_useDisksNotLines = other.m_useDisksNotLines;
    m_hasShadowTris = other.m_hasShadowTris;
    // m_useColModelSections is preserved (TERAMATI).

    CopyArray(m_pBoxArray, m_nNoOfBoxes, other.m_pBoxArray,
              other.m_nNoOfBoxes,
              [](CColBox& dst, const CColBox& src) { dst = src; });

    if (other.m_nNoOfTriangles == 0) {
        FreeIf(m_pTriangleArray);
        m_nNoOfTriangles = 0;
        m_pTriangleArray = nullptr;
        FreeIf(m_pTriCompressedVectorArray);
        m_pTriCompressedVectorArray = nullptr;
    } else {
        CopyVectors(m_pTriCompressedVectorArray,
                    other.m_pTriCompressedVectorArray,
                    other.m_pTriangleArray, other.m_nNoOfTriangles);
        CopyArray(m_pTriangleArray, m_nNoOfTriangles,
                  other.m_pTriangleArray, other.m_nNoOfTriangles,
                  [](CColTriangle& dst, const CColTriangle& src) {
                      dst = src;
                  });
    }

    if (other.m_nNoOfShadTriangles != 0 && other.m_hasShadowTris) {
        CopyVectors(m_pTriCompressedShadVectorArray,
                    other.m_pTriCompressedShadVectorArray,
                    other.m_pShadTriangleArray,
                    other.m_nNoOfShadTriangles);
        CopyArray(m_pShadTriangleArray, m_nNoOfShadTriangles,
                  other.m_pShadTriangleArray,
                  other.m_nNoOfShadTriangles,
                  [](CColTriangle& dst, const CColTriangle& src) {
                      dst = src;
                  });
        m_nNoOfShadTriangleVerts = other.m_nNoOfShadTriangleVerts;
    } else {
        FreeIf(m_pShadTriangleArray);
        m_nNoOfShadTriangles = 0;
        m_pShadTriangleArray = nullptr;
        FreeIf(m_pTriCompressedShadVectorArray);
        m_pTriCompressedShadVectorArray = nullptr;
        // m_nNoOfShadTriangleVerts keeps its old value (TERAMATI).
    }
    return *this;
}

// 0x3A4424.
void CCollisionData::CalculateTrianglePlanes() {
    m_pTrianglePlaneArray = static_cast<CColTrianglePlane*>(
        CMemoryMgr::Malloc(static_cast<unsigned long>(
            static_cast<int64>(m_nNoOfTriangles) *
                static_cast<int64>(sizeof(CColTrianglePlane)) +
            static_cast<int64>(sizeof(CColTrianglePlane)))));
    for (int32 i = 0; i < m_nNoOfTriangles; ++i)
        m_pTrianglePlaneArray[i].Set(m_pTriCompressedVectorArray,
                                     m_pTriangleArray[i]);
}

// 0x3A44B8 / 0x3A44F8.
void CCollisionData::GetTrianglePoint(CVector& out, int32 i) const {
    out = m_pTriCompressedVectorArray[i];
}

void CCollisionData::GetShadTrianglePoint(CVector& out, int32 i) const {
    out = m_pTriCompressedShadVectorArray[i];
}

// 0x3A4538.
void CCollisionData::RemoveTrianglePlanes() {
    FreeIf(m_pTrianglePlaneArray);
    m_pTrianglePlaneArray = nullptr;
}

// 0x3A4564 / 0x3A4584.
void CCollisionData::SetLinkPtr(CLink<CCollisionData*>* link) {
    const int64 offset =
        (static_cast<int64>(m_nNoOfTriangles) *
             static_cast<int64>(sizeof(CColTrianglePlane)) +
         7) &
        ~int64(7);
    *reinterpret_cast<CLink<CCollisionData*>**>(
        reinterpret_cast<char*>(m_pTrianglePlaneArray) + offset) = link;
}

CLink<CCollisionData*>* CCollisionData::GetLinkPtr() {
    const int64 offset =
        (static_cast<int64>(m_nNoOfTriangles) *
             static_cast<int64>(sizeof(CColTrianglePlane)) +
         7) &
        ~int64(7);
    return *reinterpret_cast<CLink<CCollisionData*>**>(
        reinterpret_cast<char*>(m_pTrianglePlaneArray) + offset);
}

// 0x3A4BF8 / 0x3A4C50.
int32 CCollisionData::GetNoVectors() const {
    return NoVectors(m_pTriangleArray, m_nNoOfTriangles);
}

int32 CCollisionData::GetNoShadVectors() const {
    return NoVectors(m_pShadTriangleArray, m_nNoOfShadTriangles);
}

// 0x3A45A4. Inverted bounding box via the CBoundingBox base ctor;
// level 0, flag bits cleared (rest of the byte preserved), no data.
CColModel::CColModel()
    : m_level(0),
      m_hasCollisionVolumes(0),
      m_useSingleAlloc(0),
      m_deleteUncompressed(0),
      m_pColData(nullptr) {}

// 0x3A45D4.
CColModel::~CColModel() { FreeColData(*this); }

// 0x3A4748. Linear scan of the pool flag bytes starting after
// m_nFirstFree, wrapping once; a full pool returns nullptr. The
// found slot's generation counter (low 7 bits) is incremented.
void* CColModel::operator new(std::size_t /*size*/) noexcept {
    CColModelPool* pool = CPools::ms_pColModelPool;
    int32 index = pool->m_nFirstFree;
    bool wrapped = false;
    for (;;) {
        ++index;
        if (index == pool->m_nSize) {
            pool->m_nFirstFree = 0;
            if (wrapped)
                return nullptr;
            wrapped = true;
            index = 0;
        } else {
            pool->m_nFirstFree = index;
        }
        if (pool->m_byteMap[index] & static_cast<int8>(0x80))
            break;
    }
    int8& flag = pool->m_byteMap[index];
    flag = static_cast<int8>(flag & 0x7F);
    flag = static_cast<int8>((flag & 0x80) | ((flag + 1) & 0x7F));
    return &pool->m_pObjects[index];
}

// 0x3A47CC.
void CColModel::operator delete(void* ptr) {
    CColModelPool* pool = CPools::ms_pColModelPool;
    const int32 index = static_cast<int32>(
        (static_cast<CColModel*>(ptr) - pool->m_pObjects));
    pool->m_byteMap[index] =
        static_cast<int8>(pool->m_byteMap[index] | 0x80);
    if (pool->m_nFirstFree > index)
        pool->m_nFirstFree = index;
}

// 0x3A481C.
CColModel& CColModel::operator=(const CColModel& other) {
    m_boxBound = other.m_boxBound;
    m_sphereBound = other.m_sphereBound;
    if (m_pColData)
        m_pColData->Copy(*other.m_pColData);
    return *this;
}

// 0x3A4864.
void CColModel::AllocateData() {
    m_useSingleAlloc = 0;
    m_deleteUncompressed = 0;
    void* mem = ::operator new(sizeof(CCollisionData));
    std::memset(mem, 0, 0x50);
    m_pColData = static_cast<CCollisionData*>(mem);
}

// 0x3A48AC. One CMemoryMgr block: header, then spheres, lines/disks,
// boxes, triangle vertices (triangle array 4-aligned after them),
// triangles. Array pointers for zero counts are nullptr, except the
// sphere array, which always points into the block (TERAMATI). All
// size/offset arithmetic is 32-bit in the original.
void CColModel::AllocateData(int32 nSpheres, int32 nBoxes,
                             int32 nLinesDisks, int32 nTriVerts,
                             int32 nTriangles, bool useDisks) {
    m_useSingleAlloc = 1;
    m_deleteUncompressed = 0;
    const int32 sphereBytes =
        static_cast<int32>(static_cast<uint32>(nSpheres) *
                           sizeof(CColSphere));
    const int32 lineDiskBytes = static_cast<int32>(
        static_cast<uint32>(nLinesDisks) *
        (useDisks ? sizeof(CColDisk) : sizeof(CColLine)));
    const int32 boxBytes =
        static_cast<int32>(static_cast<uint32>(nBoxes) * sizeof(CColBox));
    const int32 vecBytes = static_cast<int32>(
        static_cast<uint32>(nTriVerts) * sizeof(CollisionVector));
    const int32 triBytes = static_cast<int32>(
        static_cast<uint32>(nTriangles) * sizeof(CColTriangle));
    const int32 total = static_cast<int32>(
        static_cast<uint32>(sizeof(CCollisionData)) +
        static_cast<uint32>(sphereBytes) +
        static_cast<uint32>(lineDiskBytes) +
        static_cast<uint32>(boxBytes) + static_cast<uint32>(vecBytes) +
        static_cast<uint32>(triBytes));
    char* base = static_cast<char*>(
        CMemoryMgr::Malloc(static_cast<unsigned long>(
            static_cast<int64>(total))));
    m_pColData = reinterpret_cast<CCollisionData*>(base);
    CCollisionData* data = m_pColData;
    data->m_nNoOfSpheres = static_cast<int16>(nSpheres);
    data->m_nNoOfBoxes = static_cast<int16>(nBoxes);
    data->m_nNoOfTriangles = static_cast<int16>(nTriangles);
    data->m_nNoOfLines = static_cast<int8>(nLinesDisks);

    int32 offset = static_cast<int32>(sizeof(CCollisionData));
    data->m_pSphereArray =
        reinterpret_cast<CColSphere*>(base + offset);
    offset = static_cast<int32>(static_cast<uint32>(offset) +
                                static_cast<uint32>(sphereBytes));
    if (nLinesDisks != 0) {
        data->m_pLineArray = reinterpret_cast<CColLine*>(base + offset);
        offset = static_cast<int32>(static_cast<uint32>(offset) +
                                    static_cast<uint32>(lineDiskBytes));
    } else {
        data->m_pLineArray = nullptr;
    }
    if (nBoxes != 0) {
        data->m_pBoxArray = reinterpret_cast<CColBox*>(base + offset);
        offset = static_cast<int32>(static_cast<uint32>(offset) +
                                    static_cast<uint32>(boxBytes));
    } else {
        data->m_pBoxArray = nullptr;
    }
    if (nTriVerts != 0) {
        data->m_pTriCompressedVectorArray =
            reinterpret_cast<CollisionVector*>(base + offset);
        offset = static_cast<int32>(
            (static_cast<uint32>(offset) + static_cast<uint32>(vecBytes) +
             3) &
            ~uint32(3));
    } else {
        data->m_pTriCompressedVectorArray = nullptr;
    }
    data->m_pTriangleArray =
        nTriangles != 0
            ? reinterpret_cast<CColTriangle*>(base + offset)
            : nullptr;
    data->m_pTrianglePlaneArray = nullptr;
    data->m_useDisksNotLines = useDisks ? 1 : 0;
}

// 0x3A4A44.
void CColModel::AllocateData(int32 size) {
    m_useSingleAlloc = 1;
    m_deleteUncompressed = 0;
    m_pColData = static_cast<CCollisionData*>(CMemoryMgr::Malloc(
        static_cast<unsigned long>(static_cast<int64>(size))));
}

// 0x3A4A80.
void CColModel::RemoveCollisionVolumes() {
    if (m_pColData) {
        FreeColData(*this);
        m_pColData = nullptr;
    }
}

// 0x3A4B30 / 0x3A4BC8: the CCollisionData bodies inlined behind a
// null check in the original.
void CColModel::CalculateTrianglePlanes() {
    if (m_pColData)
        m_pColData->CalculateTrianglePlanes();
}

void CColModel::RemoveTrianglePlanes() {
    if (m_pColData)
        m_pColData->RemoveTrianglePlanes();
}

// 0x3A468C.
void CColModel::MakeMultipleAlloc() {
    if (!m_useSingleAlloc)
        return;
    void* mem = ::operator new(sizeof(CCollisionData));
    std::memset(mem, 0, 0x50);
    CCollisionData* newData = static_cast<CCollisionData*>(mem);
    newData->Copy(*m_pColData);
    if (m_deleteUncompressed) {
        FreeUncompressed(m_pColData);
        m_deleteUncompressed = 0;
    }
    CMemoryMgr::Free(m_pColData);
    m_pColData = newData;
    m_useSingleAlloc = 0;
    m_deleteUncompressed = 0;
}
