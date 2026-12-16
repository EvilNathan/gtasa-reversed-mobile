// Host tests for RpPipeWorld (bapipew.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwGeometry.cpp geometry set, RwMatList.cpp
// _rpMaterialListCopy, P2Core.cpp _rxPipelineGlobalsOffset,
// RwTexture.cpp RwEngineInstance) get weak stubs so the
// strong definitions win when linked together. The platform
// pipeline set (wrldpipe.cpp) is not reversed yet, so its
// recording stubs are strong. No libc/libm/std::/new/delete
// stubs (qsort/memcpy run for real).

#undef NDEBUG
#include "../source/game/Renderer/RpPipeWorld.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- engine memory (malloc/free slots) ----------------------
alignas(16) static unsigned char g_engine[0x400];
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = g_engine;
__attribute__((weak)) int32 stub_rxPipelineGlobalsOffset
    asm("_rxPipelineGlobalsOffset") = 0x100;

static void* g_allocPtrs[64];
static uint64 g_allocSizes[64];
static int g_allocCalls;
static int g_failAllocCall; // 1-based, 0 = never
static void* g_freePtrs[64];
static int g_freeCalls;

static void* FakeEngineMalloc(uint64 size) {
    int call = ++g_allocCalls;
    g_allocSizes[call - 1] = size;
    if (call == g_failAllocCall) {
        g_allocPtrs[call - 1] = nullptr;
        return nullptr;
    }
    void* ptr = std::malloc(size ? size : 1);
    g_allocPtrs[call - 1] = ptr;
    return ptr;
}
static void FakeEngineFree(void* ptr) {
    g_freePtrs[g_freeCalls++] = ptr;
    std::free(ptr);
}
static bool WasFreed(const void* ptr) {
    for (int i = 0; i < g_freeCalls; i++)
        if (g_freePtrs[i] == ptr)
            return true;
    return false;
}
static void ResetEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    *reinterpret_cast<void**>(g_engine + 0x248) =
        reinterpret_cast<void*>(&FakeEngineMalloc);
    *reinterpret_cast<void**>(g_engine + 0x250) =
        reinterpret_cast<void*>(&FakeEngineFree);
    g_allocCalls = 0;
    g_freeCalls = 0;
    g_failAllocCall = 0;
}

// ---- weak stubs: RwGeometry set -----------------------------
static int g_createCalls, g_lockCalls, g_unlockCalls;
static int g_destroyCalls, g_addMorphCalls, g_sphereCalls;
static int32 g_createNumVerts, g_createNumTris;
static uint32 g_createFormat, g_lockMode;
static RpGeometry* g_created;
static RpGeometry* g_lockArg;
static bool g_createFails, g_lockReturnsNull, g_addMorphWorks;
static RpGeometry* g_unlockResult; // nullptr = return arg
static bool g_unlockFails;
static void* g_firstRegEntry;

__attribute__((weak)) RpGeometry* RpGeometryCreate(
    int32 numVertices, int32 numTriangles, uint32 format) {
    g_createCalls++;
    g_createNumVerts = numVertices;
    g_createNumTris = numTriangles;
    g_createFormat = format;
    if (g_createFails)
        return nullptr;
    RpGeometry* geom =
        static_cast<RpGeometry*>(std::calloc(1, sizeof(RpGeometry)));
    geom->flags = format & 0xFFFF;
    geom->numVertices = numVertices;
    geom->numTriangles = numTriangles;
    geom->numMorphTargets = 1;
    geom->numTexCoordSets = (format >> 16) & 0xFF;
    geom->triangles = static_cast<RpTriangle*>(
        std::calloc(numTriangles ? numTriangles : 1,
                    sizeof(RpTriangle)));
    geom->morphTarget = static_cast<RpMorphTarget*>(
        std::calloc(4, sizeof(RpMorphTarget)));
    int32 cap = numVertices ? numVertices : 1;
    geom->morphTarget[0].verts =
        static_cast<RwV3d*>(std::calloc(cap, sizeof(RwV3d)));
    geom->morphTarget[0].normals =
        static_cast<RwV3d*>(std::calloc(cap, sizeof(RwV3d)));
    geom->preLitLum =
        static_cast<RwRGBA*>(std::calloc(cap, sizeof(RwRGBA)));
    for (int32 i = 0; i < geom->numTexCoordSets; i++)
        geom->texCoords[i] = static_cast<RwTexCoords*>(
            std::calloc(cap, sizeof(RwTexCoords)));
    g_created = geom;
    return geom;
}
__attribute__((weak)) RpGeometry* RpGeometryLock(
    RpGeometry* geometry, int32 lockMode) {
    g_lockCalls++;
    g_lockArg = geometry;
    g_lockMode = lockMode;
    return g_lockReturnsNull ? nullptr : geometry;
}
__attribute__((weak)) RpGeometry* RpGeometryUnlock(
    RpGeometry* geometry) {
    g_unlockCalls++;
    if (g_unlockFails)
        return nullptr;
    return g_unlockResult ? g_unlockResult : geometry;
}
__attribute__((weak)) RwBool RpGeometryDestroy(
    RpGeometry* geometry) {
    g_destroyCalls++;
    if (!geometry)
        return 0;
    for (int32 i = 0; i < geometry->numMorphTargets; i++) {
        std::free(geometry->morphTarget[i].verts);
        std::free(geometry->morphTarget[i].normals);
    }
    for (int32 i = 0; i < geometry->numTexCoordSets; i++)
        std::free(geometry->texCoords[i]);
    std::free(geometry->morphTarget);
    std::free(geometry->triangles);
    std::free(geometry->preLitLum);
    std::free(geometry);
    return 1;
}
__attribute__((weak)) int32 RpGeometryAddMorphTarget(
    RpGeometry* geometry) {
    g_addMorphCalls++;
    if (!g_addMorphWorks)
        return -1;
    int32 cap = geometry->numVertices ? geometry->numVertices : 1;
    RpMorphTarget& target =
        geometry->morphTarget[geometry->numMorphTargets];
    target.verts =
        static_cast<RwV3d*>(std::calloc(cap, sizeof(RwV3d)));
    target.normals =
        static_cast<RwV3d*>(std::calloc(cap, sizeof(RwV3d)));
    return geometry->numMorphTargets++;
}
__attribute__((weak)) const RpMorphTarget*
RpMorphTargetCalcBoundingSphere(const RpMorphTarget* morphTarget,
                                RwSphere* boundingSphere) {
    g_sphereCalls++;
    boundingSphere->center = {7.0f, 8.0f, 9.0f};
    boundingSphere->radius = 10.0f;
    return morphTarget;
}
__attribute__((weak)) void* _rpGeometryGetTKListFirstRegEntry() {
    return g_firstRegEntry;
}

// ---- weak stub: _rpMaterialListCopy -------------------------
static int g_matListCopyCalls;
static const void* g_matListDst;
static const void* g_matListSrc;
static bool g_matListCopyFails;
__attribute__((weak)) RpMaterialList* _rpMaterialListCopy(
    RpMaterialList* dstMatList,
    const RpMaterialList* srcMatList) {
    g_matListCopyCalls++;
    g_matListDst = dstMatList;
    g_matListSrc = srcMatList;
    return g_matListCopyFails ? nullptr : dstMatList;
}

// ---- strong stubs: platform pipelines (not yet reversed) ----
static char g_pipeLog[64];
static int g_pipeLogLen;
static RwBool g_createMatOk = 1, g_createAtomicOk = 1,
              g_createWorldOk = 1;
static void LogPipe(char c) { g_pipeLog[g_pipeLogLen++] = c; }
RwBool _rpCreatePlatformMaterialPipelines() {
    LogPipe('M');
    return g_createMatOk;
}
RwBool _rpCreatePlatformAtomicPipelines() {
    LogPipe('A');
    return g_createAtomicOk;
}
RwBool _rpCreatePlatformWorldSectorPipelines() {
    LogPipe('W');
    return g_createWorldOk;
}
void _rpDestroyPlatformMaterialPipelines() { LogPipe('m'); }
void _rpDestroyPlatformAtomicPipelines() { LogPipe('a'); }
void _rpDestroyPlatformWorldSectorPipelines() { LogPipe('w'); }
static bool PipeLogIs(const char* expected) {
    int len = static_cast<int>(std::strlen(expected));
    return g_pipeLogLen == len &&
           std::memcmp(g_pipeLog, expected, len) == 0;
}

// ---- source geometry builder --------------------------------
struct SourceGeom {
    RpGeometry geom;
    RpTriangle triangles[4];
    RpMorphTarget morph[2];
    RwV3d verts[2][8];
    RwV3d normals[2][8];
    RwRGBA preLit[8];
    RwTexCoords uv[8];
    void Init(uint32 flags, int32 numVerts, int32 numTris,
              int32 numMorph, int32 numMats, int32 numUvSets) {
        std::memset(this, 0, sizeof(*this));
        geom.flags = flags;
        geom.numVertices = numVerts;
        geom.numTriangles = numTris;
        geom.numMorphTargets = numMorph;
        geom.numMaterials = numMats;
        geom.numTexCoordSets = numUvSets;
        geom.triangles = triangles;
        geom.morphTarget = morph;
        geom.preLitLum = preLit;
        geom.texCoords[0] = uv;
        for (int32 m = 0; m < numMorph; m++) {
            morph[m].verts = verts[m];
            morph[m].normals = normals[m];
            for (int32 i = 0; i < numVerts; i++) {
                verts[m][i] = {static_cast<float>(i + m * 100),
                               0.0f, 0.0f};
                normals[m][i] = {static_cast<float>(i + 50), 0.0f,
                                 0.0f};
            }
        }
        for (int32 i = 0; i < numVerts; i++) {
            preLit[i].r = static_cast<uint8>(i + 10);
            uv[i].u = static_cast<float>(i);
        }
    }
    void Tri(int32 idx, uint16 a, uint16 b, uint16 c, int16 mat) {
        triangles[idx].vertIndex[0] = a;
        triangles[idx].vertIndex[1] = b;
        triangles[idx].vertIndex[2] = c;
        triangles[idx].matIndex = mat;
    }
};

static void ResetSort() {
    ResetEngine();
    g_createCalls = g_lockCalls = g_unlockCalls = 0;
    g_destroyCalls = g_addMorphCalls = g_sphereCalls = 0;
    g_matListCopyCalls = 0;
    g_created = nullptr;
    g_lockArg = nullptr;
    g_createFails = g_lockReturnsNull = g_unlockFails = false;
    g_addMorphWorks = true;
    g_unlockResult = nullptr;
    g_matListCopyFails = false;
    g_firstRegEntry = nullptr;
}

// Callback recorder.
static int g_cbCalls;
static const RpGeometry* g_cbSource;
static RpGeometry* g_cbNewGeom;
static uint16 g_cbMap[16];
static uint16 g_cbNum;
static void RecordCallback(const RpGeometry* source,
                           RpGeometry* newGeom, uint16* vertexMap,
                           uint16 numNewVerts) {
    g_cbCalls++;
    g_cbSource = source;
    g_cbNewGeom = newGeom;
    g_cbNum = numNewVerts;
    std::memcpy(g_cbMap, vertexMap, numNewVerts * sizeof(uint16));
}

int main() {
    // ---- RpGeometryIsCorrectlySorted ----
    {
        SourceGeom src;
        src.Init(rpGEOMETRYNATIVE, 4, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetEngine();
        RwBool result = -1;
        CHECK(RpGeometryIsCorrectlySorted(&src.geom, &result) ==
              &src.geom);
        CHECK(result == 1); // native: always sorted (quirk)
        CHECK(g_allocCalls == 0);
    }
    {
        SourceGeom src;
        src.Init(0, 6, 2, 1, 2, 0);
        src.Tri(0, 0, 1, 2, 0);
        src.Tri(1, 3, 4, 5, 1);
        ResetEngine();
        RwBool result = -1;
        CHECK(RpGeometryIsCorrectlySorted(&src.geom, &result) ==
              &src.geom);
        CHECK(result == 1); // ranges 3+3 <= 6
        CHECK(g_allocCalls == 1 && g_allocSizes[0] == 8);
        CHECK(g_freeCalls == 1);
        src.Tri(0, 0, 1, 5, 0);
        src.Tri(1, 2, 3, 4, 1);
        CHECK(RpGeometryIsCorrectlySorted(&src.geom, &result) ==
              &src.geom);
        CHECK(result == 0); // ranges 6+3 > 6
    }
    {
        // Unused material contributes -65534 (quirk).
        SourceGeom src;
        src.Init(0, 3, 1, 1, 2, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetEngine();
        RwBool result = -1;
        CHECK(RpGeometryIsCorrectlySorted(&src.geom, &result) ==
              &src.geom);
        CHECK(result == 1);
    }
    {
        SourceGeom src;
        src.Init(0, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetEngine();
        g_failAllocCall = 1;
        RwBool result = 0x1234;
        CHECK(RpGeometryIsCorrectlySorted(&src.geom, &result) ==
              nullptr);
        CHECK(result == 0x1234); // untouched on failure (quirk)
    }

    // ---- RpGeometrySortByMaterial: full success ----
    {
        SourceGeom src;
        src.Init(rpGEOMETRYNORMALS | rpGEOMETRYPRELIT |
                     rpGEOMETRYTEXTURED,
                 4, 2, 1, 2, 1);
        src.Tri(0, 2, 0, 1, 1);
        src.Tri(1, 1, 2, 3, 0);
        src.geom.repEntry = reinterpret_cast<void*>(0xBEEF);
        // Plugin entry chain: copy repEntry slot (0x98, 8
        // bytes), then a size-0 entry that must be skipped.
        alignas(8) unsigned char entry1[0x70] = {};
        alignas(8) unsigned char entry2[0x70] = {};
        *reinterpret_cast<int32*>(entry1) = 0x98;
        *reinterpret_cast<int32*>(entry1 + 4) = 8;
        *reinterpret_cast<void**>(entry1 + 0x58) = entry2;
        *reinterpret_cast<int32*>(entry2) = 0x98;
        *reinterpret_cast<int32*>(entry2 + 4) = 0;
        ResetSort();
        g_cbCalls = 0;
        g_firstRegEntry = entry1;
        RpGeometry* newGeom =
            RpGeometrySortByMaterial(&src.geom, &RecordCallback);
        CHECK(newGeom != nullptr);
        CHECK(newGeom == g_created);
        CHECK(g_createNumVerts == 6 && g_createNumTris == 2);
        CHECK(g_createFormat ==
              (rpGEOMETRYNORMALS | rpGEOMETRYPRELIT |
               rpGEOMETRYTEXTURED | (1u << 16)));
        CHECK(g_lockCalls == 1 && g_lockMode == 0xFFF);
        CHECK(g_unlockCalls == 1 && g_destroyCalls == 0);
        CHECK(g_sphereCalls == 1);
        CHECK(newGeom->morphTarget[0].boundingSphere.radius ==
              10.0f);
        CHECK(g_matListCopyCalls == 1);
        CHECK(g_matListDst ==
              reinterpret_cast<const void*>(&newGeom->materials));
        CHECK(g_matListSrc ==
              reinterpret_cast<const void*>(&src.geom.materials));
        CHECK(newGeom->repEntry ==
              reinterpret_cast<void*>(0xBEEF)); // plugin memcpy
        // Sorted by (mat, orig): map 1,2,3,0,1,2.
        const uint16 expectedMap[6] = {1, 2, 3, 0, 1, 2};
        CHECK(g_cbCalls == 1 && g_cbSource == &src.geom);
        CHECK(g_cbNewGeom == newGeom && g_cbNum == 6);
        CHECK(std::memcmp(g_cbMap, expectedMap,
                          sizeof(expectedMap)) == 0);
        CHECK(newGeom->triangles[0].vertIndex[0] == 5);
        CHECK(newGeom->triangles[0].vertIndex[1] == 3);
        CHECK(newGeom->triangles[0].vertIndex[2] == 4);
        CHECK(newGeom->triangles[0].matIndex == 1);
        CHECK(newGeom->triangles[1].vertIndex[0] == 0);
        CHECK(newGeom->triangles[1].vertIndex[1] == 1);
        CHECK(newGeom->triangles[1].vertIndex[2] == 2);
        CHECK(newGeom->triangles[1].matIndex == 0);
        for (int i = 0; i < 6; i++) {
            CHECK(newGeom->morphTarget[0].verts[i].x ==
                  static_cast<float>(expectedMap[i]));
            CHECK(newGeom->morphTarget[0].normals[i].x ==
                  static_cast<float>(expectedMap[i] + 50));
            CHECK(newGeom->preLitLum[i].r == expectedMap[i] + 10);
            CHECK(newGeom->texCoords[0][i].u ==
                  static_cast<float>(expectedMap[i]));
        }
        // Alloc sizes: 4 morph arrays, sortVerts, vertexMap.
        CHECK(g_allocCalls == 6);
        CHECK(g_allocSizes[0] == 8 && g_allocSizes[4] == 48);
        CHECK(g_allocSizes[5] == 12);
        for (int i = 0; i < 6; i++)
            CHECK(WasFreed(g_allocPtrs[i]));
        RpGeometryDestroy(newGeom);
    }

    // Shared-vertex dedupe within one material.
    {
        SourceGeom src;
        src.Init(0, 3, 2, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        src.Tri(1, 2, 1, 0, 0);
        ResetSort();
        g_cbCalls = 0;
        RpGeometry* newGeom =
            RpGeometrySortByMaterial(&src.geom, &RecordCallback);
        CHECK(newGeom != nullptr && g_createNumVerts == 3);
        const uint16 expectedMap[3] = {0, 1, 2};
        CHECK(std::memcmp(g_cbMap, expectedMap,
                          sizeof(expectedMap)) == 0);
        CHECK(newGeom->triangles[1].vertIndex[0] == 2);
        CHECK(newGeom->triangles[1].vertIndex[2] == 0);
        RpGeometryDestroy(newGeom);
    }

    // No NORMALS: a failed normals alloc is tolerated and
    // free(nullptr) still runs on success (quirk).
    {
        SourceGeom src;
        src.Init(0, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_failAllocCall = 1; // normalsSrc
        RpGeometry* newGeom =
            RpGeometrySortByMaterial(&src.geom, nullptr);
        CHECK(newGeom != nullptr);
        CHECK(WasFreed(nullptr));
        RpGeometryDestroy(newGeom);
    }
    // With NORMALS: same failure aborts before Create, all
    // other scratch arrays freed.
    {
        SourceGeom src;
        src.Init(rpGEOMETRYNORMALS, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_failAllocCall = 2; // normalsDest
        CHECK(RpGeometrySortByMaterial(&src.geom, nullptr) ==
              nullptr);
        CHECK(g_createCalls == 0);
        for (int i = 0; i < 5; i++)
            if (g_allocPtrs[i])
                CHECK(WasFreed(g_allocPtrs[i]));
    }
    // vertexMap failure: created geometry destroyed, normals
    // arrays leaked (quirk).
    {
        SourceGeom src;
        src.Init(rpGEOMETRYNORMALS, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_failAllocCall = 6; // vertexMap
        CHECK(RpGeometrySortByMaterial(&src.geom, nullptr) ==
              nullptr);
        CHECK(g_createCalls == 1 && g_destroyCalls == 1);
        CHECK(!WasFreed(g_allocPtrs[0])); // normalsSrc leaked
        CHECK(!WasFreed(g_allocPtrs[1])); // normalsDest leaked
        std::free(g_allocPtrs[0]);
        std::free(g_allocPtrs[1]);
    }
    // Create failure: Lock still called with nullptr (quirk).
    {
        SourceGeom src;
        src.Init(0, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_createFails = true;
        CHECK(RpGeometrySortByMaterial(&src.geom, nullptr) ==
              nullptr);
        CHECK(g_lockCalls == 1 && g_lockArg == nullptr);
        CHECK(g_destroyCalls == 0);
        std::free(g_allocPtrs[0]);
        std::free(g_allocPtrs[1]);
    }
    // Lock failure: created geometry leaked, not destroyed.
    {
        SourceGeom src;
        src.Init(0, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_lockReturnsNull = true;
        CHECK(RpGeometrySortByMaterial(&src.geom, nullptr) ==
              nullptr);
        CHECK(g_destroyCalls == 0);
        RpGeometryDestroy(g_created);
        std::free(g_allocPtrs[0]);
        std::free(g_allocPtrs[1]);
    }
    // Multi-morph success copies every morph target.
    {
        SourceGeom src;
        src.Init(rpGEOMETRYNORMALS, 3, 1, 2, 1, 0);
        src.Tri(0, 2, 1, 0, 0);
        ResetSort();
        RpGeometry* newGeom =
            RpGeometrySortByMaterial(&src.geom, nullptr);
        CHECK(newGeom != nullptr && g_addMorphCalls == 1);
        CHECK(newGeom->numMorphTargets == 2);
        CHECK(g_sphereCalls == 2);
        CHECK(newGeom->morphTarget[1].verts[0].x == 100.0f);
        CHECK(newGeom->morphTarget[1].verts[2].x == 102.0f);
        RpGeometryDestroy(newGeom);
    }
    // Morph-count mismatch: destroy + normals leak (quirk).
    {
        SourceGeom src;
        src.Init(rpGEOMETRYNORMALS, 3, 1, 2, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_addMorphWorks = false;
        CHECK(RpGeometrySortByMaterial(&src.geom, nullptr) ==
              nullptr);
        CHECK(g_destroyCalls == 1);
        CHECK(!WasFreed(g_allocPtrs[0]));
        CHECK(!WasFreed(g_allocPtrs[1]));
        std::free(g_allocPtrs[0]);
        std::free(g_allocPtrs[1]);
    }
    // Material-list copy failure.
    {
        SourceGeom src;
        src.Init(0, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_cbCalls = 0;
        g_matListCopyFails = true;
        CHECK(RpGeometrySortByMaterial(&src.geom,
                                       &RecordCallback) ==
              nullptr);
        CHECK(g_destroyCalls == 1 && g_cbCalls == 0);
        CHECK(WasFreed(g_allocPtrs[5])); // vertexMap
    }
    // Unlock failure destroys after the callback; a non-null
    // Unlock result is ignored, pre-Unlock pointer returned.
    {
        SourceGeom src;
        src.Init(0, 3, 1, 1, 1, 0);
        src.Tri(0, 0, 1, 2, 0);
        ResetSort();
        g_cbCalls = 0;
        g_unlockFails = true;
        CHECK(RpGeometrySortByMaterial(&src.geom,
                                       &RecordCallback) ==
              nullptr);
        CHECK(g_cbCalls == 1 && g_destroyCalls == 1);

        ResetSort();
        RpGeometry sentinel;
        g_unlockResult = &sentinel;
        RpGeometry* newGeom =
            RpGeometrySortByMaterial(&src.geom, nullptr);
        CHECK(newGeom == g_created);
        CHECK(newGeom != &sentinel);
        RpGeometryDestroy(newGeom);
    }
    // Empty geometry.
    {
        SourceGeom src;
        src.Init(0, 0, 0, 1, 0, 0);
        ResetSort();
        RpGeometry* newGeom =
            RpGeometrySortByMaterial(&src.geom, nullptr);
        CHECK(newGeom != nullptr);
        CHECK(g_createNumVerts == 0 && g_createNumTris == 0);
        RpGeometryDestroy(newGeom);
    }

    // ---- SetDefaultPipeline trio ----
    {
        ResetEngine();
        unsigned char* globals = g_engine + 0x100;
        auto slot = [&](int32 off) {
            return reinterpret_cast<RxPipeline**>(globals + off);
        };
        RxPipeline *platAtomic = reinterpret_cast<RxPipeline*>(0xA0),
                   *platWorld = reinterpret_cast<RxPipeline*>(0xB0),
                   *platMat = reinterpret_cast<RxPipeline*>(0xC0),
                   *custom = reinterpret_cast<RxPipeline*>(0xD0);
        *slot(0x80) = platAtomic;
        *slot(0x88) = platWorld;
        *slot(0x90) = platMat;
        CHECK(RpAtomicSetDefaultPipeline(nullptr) == platAtomic);
        CHECK(*slot(0x50) == platAtomic);
        CHECK(RpWorldSetDefaultSectorPipeline(nullptr) ==
              platWorld);
        CHECK(*slot(0x58) == platWorld);
        CHECK(RpMaterialSetDefaultPipeline(nullptr) == platMat);
        CHECK(*slot(0x60) == platMat);
        CHECK(RpAtomicSetDefaultPipeline(custom) == custom);
        CHECK(*slot(0x50) == custom);
        CHECK(RpWorldSetDefaultSectorPipeline(custom) == custom);
        CHECK(*slot(0x58) == custom);
        CHECK(RpMaterialSetDefaultPipeline(custom) == custom);
        CHECK(*slot(0x60) == custom);
    }

    // ---- Open / Close / Attach ----
    {
        g_createMatOk = g_createAtomicOk = g_createWorldOk = 1;
        g_pipeLogLen = 0;
        CHECK(_rpWorldPipelineOpen() == 1);
        CHECK(PipeLogIs("MAW"));
        g_pipeLogLen = 0;
        _rpWorldPipelineClose();
        CHECK(PipeLogIs("wam"));
        CHECK(_rpWorldPipeAttach() == 1);

        g_createMatOk = 0;
        g_pipeLogLen = 0;
        CHECK(_rpWorldPipelineOpen() == 0);
        CHECK(PipeLogIs("Mwam")); // short-circuit + all destroys
        g_createMatOk = 1;
        g_createAtomicOk = 0;
        g_pipeLogLen = 0;
        CHECK(_rpWorldPipelineOpen() == 0);
        CHECK(PipeLogIs("MAwam"));
        g_createAtomicOk = 1;
        g_createWorldOk = 0;
        g_pipeLogLen = 0;
        CHECK(_rpWorldPipelineOpen() == 0);
        CHECK(PipeLogIs("MAWwam"));
        g_createWorldOk = 1;
    }

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all RpPipeWorld tests passed\n");
    return 0;
}
