#pragma once

#include <cstddef>

#include "ColPrimitives.h"

// CColModel + CCollisionData + CColTrianglePlane — originals in
// Collision/ColModel.cpp and Collision/ColTriangle.cpp (DWARF decl
// files ColModel.h:84/171, ColTriangle.h:30/78). Layouts below are
// DWARF byte_size/member offsets from the locked target build;
// bodies reimplemented in ColModel.cpp from the arm64 disassembly
// at 0x3A3DDC..0x3A4CA8 and 0x3A6674. Status: reversed, NOT yet
// verified on device (see ledger).
//
// Collision/CompressedFloat.h:152-153 in this build: the "compressed"
// collision types are plain aliases (TERAMATI in DWARF), so triangle
// vertices and plane normals are stored as full CVector/float.
using CollisionVector = CVector;
using CollisionFloat = float;

// External dependencies, not yet reversed in this repo; declared here
// only so these classes link. Move to their own headers when those
// classes are reversed (dedupe against AnimBlendSequence.h's copy).
//   CMemoryMgr::Malloc _ZN10CMemoryMgr6MallocEm @ 0x6F7A68
//   CMemoryMgr::Free   _ZN10CMemoryMgr4FreeEPv  @ 0x6F7A64
//   CCollision::RemoveTrianglePlanes(CCollisionData*)
//     _ZN10CCollision20RemoveTrianglePlanesEP14CCollisionData @ 0x39C5D8
//   CrossProduct _Z12CrossProductRK7CVectorS1_ @ 0x538EC4
//     TERAMATI: returns b x a (sign-flipped vs the usual a x b).
class CMemoryMgr {
public:
    static void* Malloc(unsigned long size);
    static void Free(void* ptr);
};

class CCollisionData;
class CCollision {
public:
    static void RemoveTrianglePlanes(CCollisionData* data);
};

CVector CrossProduct(const CVector& a, const CVector& b);

// CLink<T> is only ever handled as an opaque pointer here (stored in
// the spare slot after the triangle-plane array, see SetLinkPtr).
template <typename T>
class CLink;

// CColTriangle (ColTriangle.h:30, size 0x10). Layout only: its own
// Set/CalculateLighting are a separate ledger class, not implemented
// in this batch. Bytes 0x0E..0x0F are tail padding.
class CColTriangle {
public:
    int32 m_nIndex1;       // 0x00
    int32 m_nIndex2;       // 0x04
    int32 m_nIndex3;       // 0x08
    uint8 m_nSurfaceType;  // 0x0C
    uint8 m_nLighting;     // 0x0D
};

VALIDATE_SIZE(CColTriangle, 0x10);
VALIDATE_OFFSET(CColTriangle, m_nIndex1, 0x0);
VALIDATE_OFFSET(CColTriangle, m_nIndex2, 0x4);
VALIDATE_OFFSET(CColTriangle, m_nIndex3, 0x8);
VALIDATE_OFFSET(CColTriangle, m_nSurfaceType, 0xC);
VALIDATE_OFFSET(CColTriangle, m_nLighting, 0xD);

// CColTrianglePlane (ColTriangle.h:78, size 0x14). Set 0x3A6674.
// The Get* accessors have no symbol in the binary (inlined in the
// original); the inline bodies below are INFERENSI from the DWARF
// declarations (ColTriangle.h:92-98) and the member layout.
class CColTrianglePlane {
public:
    CollisionVector m_compressedNormal;       // 0x00
    CollisionFloat m_compressedNormalOffset;  // 0x0C
    uint8 m_nPrincipalAxis;                   // 0x10

    // normal = CrossProduct(v3-v1, v2-v1) normalised (i.e. the
    // standard (v2-v1) x (v3-v1) given CrossProduct's flipped sign),
    // offset = dot(v1, normal), principal axis 0..5 = dominant axis
    // (+x,-x,+y,-y,+z,-z; ties go to the later axis, TERAMATI).
    void Set(const CVector* vertices, CColTriangle& triangle);

    void GetNormal(CVector& out) const { out = m_compressedNormal; }
    float GetNormalX() const { return m_compressedNormal.x; }
    float GetNormalY() const { return m_compressedNormal.y; }
    float GetNormalZ() const { return m_compressedNormal.z; }
    float GetNormalOffset() const { return m_compressedNormalOffset; }
};

VALIDATE_SIZE(CColTrianglePlane, 0x14);
VALIDATE_OFFSET(CColTrianglePlane, m_compressedNormal, 0x0);
VALIDATE_OFFSET(CColTrianglePlane, m_compressedNormalOffset, 0xC);
VALIDATE_OFFSET(CColTrianglePlane, m_nPrincipalAxis, 0x10);

// CCollisionData (ColModel.h:84, size 0x58). All 14 ledger symbols
// (ctor C1/C2 alias included) reimplemented in ColModel.cpp. The
// GetNoOf*/Get* accessors have no symbol (inlined in the original);
// inline bodies are INFERENSI from DWARF decl ColModel.h:94-109.
// GetNoOfColModelSections/GetColModelSection (ColModel.h:121-122)
// are NOT implemented: m_modelSec is int32* in DWARF yet the getter
// returns const CColModelSection&, and the section layout/count
// convention is BELUM TERBUKTI from this batch's disassembly.
class CCollisionData {
public:
    int16 m_nNoOfSpheres;    // 0x00
    int16 m_nNoOfBoxes;      // 0x02
    int16 m_nNoOfTriangles;  // 0x04
    union {                  // 0x06
        int8 m_nNoOfLines;
        int8 m_nNoOfDisks;
    };
    uint8 m_useDisksNotLines : 1;     // 0x07 bit 0
    uint8 m_useColModelSections : 1;  // 0x07 bit 1
    uint8 m_hasShadowTris : 1;        // 0x07 bit 2
    CColSphere* m_pSphereArray;       // 0x08
    CColBox* m_pBoxArray;             // 0x10
    union {                           // 0x18
        CColLine* m_pLineArray;
        CColDisk* m_pDiskArray;
    };
    CollisionVector* m_pTriCompressedVectorArray;      // 0x20
    CColTriangle* m_pTriangleArray;                    // 0x28
    CColTrianglePlane* m_pTrianglePlaneArray;          // 0x30
    int32 m_nNoOfShadTriangles;                        // 0x38
    int32 m_nNoOfShadTriangleVerts;                    // 0x3C
    CollisionVector* m_pTriCompressedShadVectorArray;  // 0x40
    CColTriangle* m_pShadTriangleArray;                // 0x48
    int32* m_modelSec;                                 // 0x50

    CCollisionData();  // 0x3A3DDC

    // Deep-copies every array (reallocating only when a count, or
    // lines-vs-disks, changes). Quirks TERAMATI: the vertex arrays
    // are always freed+reallocated, sized (maxIndex+1) & 0xFFFF;
    // m_pTrianglePlaneArray and m_modelSec are neither copied nor
    // freed; m_useColModelSections is preserved, the other two flag
    // bits come from the source. Returns *this.
    CCollisionData& Copy(const CCollisionData& other);  // 0x3A3EB8

    // Frees all volume arrays via CMemoryMgr::Free, then calls
    // CCollision::RemoveTrianglePlanes(this). Counts and most
    // pointers are zeroed, but m_pTrianglePlaneArray, the shadow
    // counts, m_modelSec and the flag byte are left as-is
    // (TERAMATI 0x3A3E84..0x3A3EA8).
    void RemoveCollisionVolumes();  // 0x3A3E14

    int32 GetNoOfLines() { return m_nNoOfLines; }
    CColLine& GetLine(int32 i) { return m_pLineArray[i]; }
    int32 GetNoOfDisks() { return m_nNoOfDisks; }
    CColDisk& GetDisk(int32 i) { return m_pDiskArray[i]; }
    int32 GetNoOfSpheres() { return m_nNoOfSpheres; }
    CColSphere& GetSphere(int32 i) { return m_pSphereArray[i]; }

    void GetTrianglePoint(CVector& out, int32 i) const;       // 0x3A44B8
    void GetShadTrianglePoint(CVector& out, int32 i) const;   // 0x3A44F8

    // Allocates (nTriangles+1) planes — the spare slot holds the
    // link pointer — without freeing any previous array (leak in
    // the original, TERAMATI), then Set()s each plane.
    void CalculateTrianglePlanes();   // 0x3A4424
    void RemoveTrianglePlanes();      // 0x3A4538

    // The link pointer lives at align8(planeArray + nTriangles*0x14);
    // neither function null-checks the plane array (TERAMATI).
    void SetLinkPtr(CLink<CCollisionData*>* link);  // 0x3A4564
    CLink<CCollisionData*>* GetLinkPtr();           // 0x3A4584

    // max triangle index + 1 (signed compare), or 1 when there are
    // no triangles (TERAMATI; Copy's sizing compare differs).
    int32 GetNoVectors() const;      // 0x3A4BF8
    int32 GetNoShadVectors() const;  // 0x3A4C50
};

VALIDATE_SIZE(CCollisionData, 0x58);
VALIDATE_OFFSET(CCollisionData, m_nNoOfSpheres, 0x0);
VALIDATE_OFFSET(CCollisionData, m_nNoOfBoxes, 0x2);
VALIDATE_OFFSET(CCollisionData, m_nNoOfTriangles, 0x4);
VALIDATE_OFFSET(CCollisionData, m_nNoOfLines, 0x6);
VALIDATE_OFFSET(CCollisionData, m_pSphereArray, 0x8);
VALIDATE_OFFSET(CCollisionData, m_pBoxArray, 0x10);
VALIDATE_OFFSET(CCollisionData, m_pLineArray, 0x18);
VALIDATE_OFFSET(CCollisionData, m_pTriCompressedVectorArray, 0x20);
VALIDATE_OFFSET(CCollisionData, m_pTriangleArray, 0x28);
VALIDATE_OFFSET(CCollisionData, m_pTrianglePlaneArray, 0x30);
VALIDATE_OFFSET(CCollisionData, m_nNoOfShadTriangles, 0x38);
VALIDATE_OFFSET(CCollisionData, m_nNoOfShadTriangleVerts, 0x3C);
VALIDATE_OFFSET(CCollisionData, m_pTriCompressedShadVectorArray, 0x40);
VALIDATE_OFFSET(CCollisionData, m_pShadTriangleArray, 0x48);
VALIDATE_OFFSET(CCollisionData, m_modelSec, 0x50);

class CColModel;

// CColModelPool = CPool<CColModel> (Core/Pools.h:122 in DWARF);
// only the fields operator new/delete touch are pinned here
// (TERAMATI 0x3A4748/0x3A47CC): objects, flag bytes (bit 7 = free,
// low 7 bits = generation counter), pool size, scan start index
// (name INFERENSI). CPools::ms_pColModelPool @ 0xBC3BE0.
struct CColModelPool {
    CColModel* m_pObjects;  // 0x00
    int8* m_byteMap;        // 0x08
    int32 m_nSize;          // 0x10
    int32 m_nFirstFree;     // 0x14
};

VALIDATE_OFFSET(CColModelPool, m_pObjects, 0x0);
VALIDATE_OFFSET(CColModelPool, m_byteMap, 0x8);
VALIDATE_OFFSET(CColModelPool, m_nSize, 0x10);
VALIDATE_OFFSET(CColModelPool, m_nFirstFree, 0x14);

class CPools {
public:
    static CColModelPool* ms_pColModelPool;
};

// CColModel (ColModel.h:171, size 0x38): CBoundingBox base plus
// level/flags/data pointer. All 17 ledger symbols (C1/C2 and D1/D2
// aliases included) reimplemented in ColModel.cpp. GetCollisionData
// /SetLevel/GetLevel have no symbol (inlined); inline bodies are
// INFERENSI from DWARF decl ColModel.h:203-210.
class CColModel : public CBoundingBox {
public:
    uint8 m_level;                    // 0x28
    uint8 m_hasCollisionVolumes : 1;  // 0x29 bit 0
    uint8 m_useSingleAlloc : 1;       // 0x29 bit 1
    uint8 m_deleteUncompressed : 1;   // 0x29 bit 2
    CCollisionData* m_pColData;       // 0x30

    CColModel();   // 0x3A45A4
    ~CColModel();  // 0x3A45D4; does not null m_pColData

    // Pool allocation from CPools::ms_pColModelPool; the size
    // argument is ignored and a full pool returns nullptr
    // (TERAMATI). operator delete only marks the slot free.
    static void* operator new(std::size_t size) noexcept;   // 0x3A4748
    static void operator delete(void* ptr);        // 0x3A47CC

    // Copies the bounding box, then m_pColData->Copy(other's) when
    // this model has data (other's data is dereferenced unchecked).
    // m_level and the flag bits are NOT copied (TERAMATI).
    CColModel& operator=(const CColModel& other);  // 0x3A481C

    // Each AllocateData leaks any previous m_pColData (TERAMATI).
    // (): operator new + memset 0x50 bytes (m_modelSec left
    // uninitialised), multiple-alloc mode.
    void AllocateData();  // 0x3A4864
    // Single block via CMemoryMgr::Malloc holding header + arrays;
    // only the fields named in ColModel.cpp are initialised — the
    // shadow fields, m_modelSec and flag bits 1-2 of the data keep
    // whatever the allocation contained (TERAMATI).
    void AllocateData(int32 nSpheres, int32 nBoxes, int32 nLinesDisks,
                      int32 nTriVerts, int32 nTriangles,
                      bool useDisks);  // 0x3A48AC
    // Raw single block of `size` bytes, nothing initialised.
    void AllocateData(int32 size);     // 0x3A4A44

    // Like the destructor's cleanup, then m_pColData = nullptr.
    void RemoveCollisionVolumes();   // 0x3A4A80
    void CalculateTrianglePlanes();  // 0x3A4B30, no-op without data
    void RemoveTrianglePlanes();     // 0x3A4BC8, no-op without data

    // Converts a single-alloc model to a fresh multiple-alloc copy
    // (no-op unless m_useSingleAlloc). The new header is operator
    // new + memset 0x50, then Copy()d; see ColModel.cpp.
    void MakeMultipleAlloc();  // 0x3A468C

    CCollisionData* GetCollisionData() { return m_pColData; }
    const CCollisionData* GetCollisionData() const { return m_pColData; }
    void SetLevel(uint8 level) { m_level = level; }
    uint8 GetLevel() { return m_level; }
};

VALIDATE_SIZE(CColModel, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CColModel, m_level, 0x28);
VALIDATE_OFFSET(CColModel, m_pColData, 0x30);
#pragma GCC diagnostic pop
