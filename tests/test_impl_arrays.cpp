// Host tests for ImplArrays free functions (reversed, not
// device-verified).
// Build: g++ -std=c++17 -O2 tests/test_impl_arrays.cpp
//            source/game/Renderer/ImplArrays.cpp
// Every external ImplArrays.cpp calls is already reversed
// (ArrayState copy ctor/dtor/Draw/DrawWithIndex,
// SharedGPUResource ctor/Construct/GetCurrentSize,
// GLTypeToRQ), so their recording fakes here are weak: the
// real out-of-line definitions win when linked. There are
// no unreversed externals. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/ImplArrays.h"

#include <cstdio>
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

// ---- weak fakes for reversed externals ---------------------
static int g_copyCtors, g_dtors, g_draws, g_drawWithIndex;
static const ArrayState* g_copySrc;
static GLboolean g_copySkip, g_copyShare;
static ArrayState* g_dtorThis;
static ArrayState* g_drawThis;
static GLenum g_drawMode;
static ArrayState* g_dwiThis;
static ArrayState* g_dwiOther;
static GLenum g_dwiMode;
static GLuint g_dwiStart, g_dwiCount;

__attribute__((weak)) ArrayState::ArrayState(
    const ArrayState& src, GLboolean skipGPU,
    GLboolean shareVertex) {
    g_copyCtors++;
    g_copySrc = &src;
    g_copySkip = skipGPU;
    g_copyShare = shareVertex;
    __builtin_memcpy(this, &src, sizeof(*this));
    isCopy = 1;
}
__attribute__((weak)) ArrayState::~ArrayState() {
    g_dtors++;
    g_dtorThis = this;
}
__attribute__((weak)) void ArrayState::Draw(GLenum mode) {
    g_draws++;
    g_drawThis = this;
    g_drawMode = mode;
}
__attribute__((weak)) void ArrayState::DrawWithIndex(
    ArrayState* other, GLenum mode, GLuint startIndex,
    GLuint count) {
    g_drawWithIndex++;
    g_dwiThis = this;
    g_dwiOther = other;
    g_dwiMode = mode;
    g_dwiStart = startIndex;
    g_dwiCount = count;
}

static int g_constructs;
static SharedGPUResource* g_constructThis;
static int32 g_currentSize;
__attribute__((weak)) SharedGPUResource::SharedGPUResource() {
    std::memset(this, 0, sizeof(*this));
}
__attribute__((weak)) void SharedGPUResource::Construct() {
    g_constructs++;
    g_constructThis = this;
}
__attribute__((weak)) int32
SharedGPUResource::GetCurrentSize() {
    return g_currentSize;
}

static int g_glTypeCalls;
static GLenum g_glTypeArg;
__attribute__((weak)) RQVertexAttributeFormat
GLTypeToRQ(GLenum type) {
    g_glTypeCalls++;
    g_glTypeArg = type;
    return type == 0x1406 ? VAF_Float : VAF_UByte;
}

// ---- helpers ------------------------------------------------
static void ResetAll() {
    emu_ArraysReset();
    sharingGPUResource = 0;
    useGPUForArrays = 0;
    curGPUResource = nullptr;
    curPreallocSource = nullptr;
    g_copyCtors = g_dtors = g_draws = g_drawWithIndex = 0;
    g_constructs = 0;
    g_currentSize = 0;
    g_glTypeCalls = 0;
}

int main() {
    // Global initial values (_GLOBAL__sub_I replication):
    // staticState memset to zero, byte/pointer globals null.
    CHECK(staticState.indexPtr == nullptr);
    CHECK(staticState.vertexPtr == nullptr);
    CHECK(staticState.indexCount == 0);
    CHECK(staticState.isCopy == 0);
    CHECK(staticState.GPUresource == nullptr);
    CHECK(staticState.state == nullptr);
    CHECK(curGPUResource == nullptr);
    CHECK(curPreallocSource == nullptr);
    CHECK(useGPUForArrays == 0);
    CHECK(emu_ArraysGetShareResource() == 0);

    // GLDrawModeToRQ table + out-of-range quirk.
    CHECK(GLDrawModeToRQ(0) == RDM_Tris);
    CHECK(GLDrawModeToRQ(1) == RDM_Lines);     // GL_LINES
    CHECK(GLDrawModeToRQ(2) == RDM_Tris);      // GL_LINE_LOOP
    CHECK(GLDrawModeToRQ(3) == RDM_LineStrip); // GL_LINE_STRIP
    CHECK(GLDrawModeToRQ(4) == RDM_Tris);      // GL_TRIANGLES
    CHECK(GLDrawModeToRQ(5) == RDM_TriStrip);
    CHECK(GLDrawModeToRQ(6) == RDM_TriFan);
    CHECK(GLDrawModeToRQ(7) == RDM_Quads); // GL_QUADS
    CHECK(GLDrawModeToRQ(8) == RDM_Tris);
    CHECK(GLDrawModeToRQ(0xFFFFFFFFu) == RDM_Tris);

    // ProcessQueue is empty: state untouched.
    ResetAll();
    staticState.indexCount = 42;
    emu_ArraysProcessQueue(1);
    emu_ArraysProcessQueue(0);
    CHECK(staticState.indexCount == 42);

    // Reset memsets the whole object.
    staticState.vertexPtr = (void*)0x1234;
    staticState.desc.attributes[3].enabled = true;
    emu_ArraysReset();
    CHECK(staticState.indexCount == 0);
    CHECK(staticState.vertexPtr == nullptr);
    CHECK(!staticState.desc.attributes[3].enabled);

    // Indices: size per type, unknown type keeps old size.
    ResetAll();
    int indices[4] = {0};
    emu_ArraysIndices(indices, 0x1401, 10); // UBYTE
    CHECK(staticState.indexPtr == indices);
    CHECK(staticState.indexType == 0x1401);
    CHECK(staticState.indexCount == 10);
    CHECK(staticState.indexSize == 10);
    emu_ArraysIndices(indices, 0x1403, 10); // USHORT
    CHECK(staticState.indexSize == 20);
    emu_ArraysIndices(indices, 0x1405, 10); // UINT
    CHECK(staticState.indexSize == 40);
    emu_ArraysIndices(indices, 0x1406, 7); // unknown: quirk
    CHECK(staticState.indexType == 0x1406);
    CHECK(staticState.indexCount == 7);
    CHECK(staticState.indexSize == 40);
    emu_ArraysIndices(indices, 0x1405, 0x40000001u); // wraps
    CHECK(staticState.indexSize == 4);

    // Vertex: store path, then isCopy memcpy path.
    ResetAll();
    uint8 verts[16] = {0};
    emu_ArraysVertex(verts, 16, 4, 4);
    CHECK(staticState.vertexPtr == verts);
    CHECK(staticState.vertexBuffSize == 16);
    CHECK(staticState.vertexCount == 4);
    CHECK(staticState.vertexStride == 4);
    uint8 src[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    staticState.isCopy = 1;
    emu_ArraysVertex(src, 8, 99, 99); // memcpy only: quirk
    CHECK(std::memcmp(verts, src, 8) == 0);
    CHECK(staticState.vertexPtr == verts);
    CHECK(staticState.vertexBuffSize == 16);
    CHECK(staticState.vertexCount == 4);
    CHECK(staticState.vertexStride == 4);

    // VertexAttrib: fields, format via GLTypeToRQ, stride
    // cleared, normalized strict boolean, signed size bits.
    ResetAll();
    staticState.desc.attributes[2].stride = 32;
    emu_ArraysVertexAttrib(2, 3, 0x1406, 0, 12);
    const RQVertexAttributeDescription& attr =
        staticState.desc.attributes[2];
    CHECK(g_glTypeCalls == 1 && g_glTypeArg == 0x1406);
    CHECK(attr.enabled);
    CHECK(!attr.normalized);
    CHECK(attr.count == 3);
    CHECK(attr.stride == 0);
    CHECK(attr.offset == 12);
    CHECK(attr.format == VAF_Float);
    emu_ArraysVertexAttrib(6, -1, 0x1401, 0x80, -4);
    const RQVertexAttributeDescription& attr6 =
        staticState.desc.attributes[6];
    CHECK(attr6.normalized);
    CHECK(attr6.count == 0xFFFFFFFFu);
    CHECK(attr6.offset == 0xFFFFFFFCu);
    CHECK(attr6.format == VAF_UByte);

    // Store forwards flags + staticState to the copy ctor.
    ResetAll();
    staticState.vertexCount = 5;
    unsigned long long stored = emu_ArraysStore(1, 0);
    CHECK(stored != 0);
    CHECK(g_copyCtors == 1);
    CHECK(g_copySrc == &staticState);
    CHECK(g_copySkip == 1 && g_copyShare == 0);
    ArrayState* storedPtr = (ArrayState*)(uintptr_t)stored;
    CHECK(storedPtr->vertexCount == 5);
    CHECK(storedPtr->isCopy == 1);

    // Lock copies stored over staticState, returns
    // vertexPtr; Unlock copies back.
    storedPtr->vertexPtr = verts;
    storedPtr->vertexCount = 9;
    emu_ArraysReset();
    CHECK(emu_ArraysLock(stored) == verts);
    CHECK(staticState.vertexCount == 9);
    staticState.vertexCount = 11;
    emu_ArraysUnlock(stored);
    CHECK(storedPtr->vertexCount == 11);

    // GetID returns GPUresource as a handle.
    SharedGPUResource resource;
    storedPtr->GPUresource = &resource;
    CHECK(emu_ArraysGetID(stored) ==
          (unsigned long long)(uintptr_t)&resource);
    storedPtr->GPUresource = nullptr;
    CHECK(emu_ArraysGetID(stored) == 0);

    // DrawStored / Separate (swapped) / Current.
    ResetAll();
    ArrayState other;
    emu_ArraysDrawStored(stored, 4);
    CHECK(g_draws == 1 && g_drawThis == storedPtr);
    CHECK(g_drawMode == 4);
    emu_ArraysDrawStoredSeparate(
        (unsigned long long)(uintptr_t)&other, stored, 5, 3,
        17);
    CHECK(g_drawWithIndex == 1);
    CHECK(g_dwiThis == storedPtr); // second handle = object
    CHECK(g_dwiOther == &other);   // first handle = other
    CHECK(g_dwiMode == 5 && g_dwiStart == 3 && g_dwiCount == 17);
    emu_ArraysDrawCurrent(6);
    CHECK(g_draws == 2 && g_drawThis == &staticState);
    CHECK(g_drawMode == 6);

    // Delete: null no-op, stored runs dtor once.
    emu_ArraysDelete(0);
    CHECK(g_dtors == 0);
    emu_ArraysDelete(stored);
    CHECK(g_dtors == 1 && g_dtorThis == storedPtr);

    // SetUseGPU / share flag round-trip.
    ResetAll();
    emu_ArraysSetUseGPU(1);
    CHECK(useGPUForArrays == 1);
    emu_ArraysSetUseGPU(0);
    CHECK(useGPUForArrays == 0);

    // ShareResource: turning sharing on never constructs.
    ArrayState node;
    resource.firstArray = &node;
    curGPUResource = &resource;
    g_currentSize = 0x10000;
    emu_ArraysShareResource(1);
    CHECK(emu_ArraysGetShareResource() == 1);
    CHECK(g_constructs == 0);
    CHECK(curGPUResource == &resource);
    // Off at/below 0x4000: left in place, unconstructed.
    g_currentSize = 0x4000;
    emu_ArraysShareResource(0);
    CHECK(emu_ArraysGetShareResource() == 0);
    CHECK(g_constructs == 0);
    CHECK(curGPUResource == &resource);
    // Negative (wrapped) size also skips: signed test.
    g_currentSize = -1;
    emu_ArraysShareResource(0);
    CHECK(g_constructs == 0);
    CHECK(curGPUResource == &resource);
    // Empty firstArray list skips even when size is big.
    resource.firstArray = nullptr;
    g_currentSize = 0x10000;
    emu_ArraysShareResource(0);
    CHECK(g_constructs == 0);
    CHECK(curGPUResource == &resource);
    // Above 0x4000: Construct + clear.
    resource.firstArray = &node;
    g_currentSize = 0x4001;
    emu_ArraysShareResource(0);
    CHECK(g_constructs == 1 && g_constructThis == &resource);
    CHECK(curGPUResource == nullptr);
    // No current resource: no crash, flag still stored.
    emu_ArraysShareResource(1);
    emu_ArraysShareResource(0);
    CHECK(g_constructs == 1);
    CHECK(emu_ArraysGetShareResource() == 0);

    if (failures == 0)
        std::printf("test_impl_arrays: all checks passed\n");
    return failures ? 1 : 0;
}
