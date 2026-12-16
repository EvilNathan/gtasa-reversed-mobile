// Host tests for SharedGPUResource (reversed, not
// device-verified). Link with SharedGPUResource.cpp only.
// RQIndexBuffer/RQVertexBuffer Create+Update are already
// reversed, so their recording stubs here are weak (the
// real out-of-line definitions win when linked); the
// unreversed curPreallocSource global is defined strong.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs,
// no vptr asserts.

#undef NDEBUG

#include "../source/game/Renderer/SharedGPUResource.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- unreversed global (strong) -----------------------------------
PreallocatedBuffers* curPreallocSource asm("curPreallocSource");

// ---- reversed RQ buffer symbols (weak recording stubs) ------------
static int g_createOrder[64]; // 1 = index, 2 = vertex
static int g_createCalls;
static int g_indexCreates, g_vertexCreates;
static bool g_createArgsOk = true;

template <typename T> static T* Sentinel(uintptr_t v) {
    return reinterpret_cast<T*>(v);
}

__attribute__((weak)) RQIndexBuffer* StubIndexCreate(
    int32 format, const void* data, uint32 size)
    asm("_ZN13RQIndexBuffer6CreateE19RQIndexBufferFormatPKvj");
__attribute__((weak)) RQIndexBuffer* StubIndexCreate(
    int32 format, const void* data, uint32 size) {
    if (g_createCalls < 64)
        g_createOrder[g_createCalls] = 1;
    g_createCalls++;
    g_createArgsOk &=
        format == 0 && data == nullptr && size == 0;
    return Sentinel<RQIndexBuffer>(0x10000 +
                                   g_indexCreates++ * 0x10);
}
__attribute__((weak)) RQVertexBuffer* StubVertexCreate(
    const void* data, uint32 size)
    asm("_ZN14RQVertexBuffer6CreateEPKvj");
__attribute__((weak)) RQVertexBuffer* StubVertexCreate(
    const void* data, uint32 size) {
    if (g_createCalls < 64)
        g_createOrder[g_createCalls] = 2;
    g_createCalls++;
    g_createArgsOk &= data == nullptr && size == 0;
    return Sentinel<RQVertexBuffer>(0x20000 +
                                    g_vertexCreates++ * 0x10);
}

struct UpdateCall {
    int kind; // 1 = index, 2 = vertex
    const void* self;
    uint32 size;
    uint8 data[256];
};
static UpdateCall g_updates[8];
static int g_updateCalls;
static void RecordUpdate(int kind, const void* self,
                         const void* data, uint32 size) {
    if (g_updateCalls >= 8)
        return;
    UpdateCall& call = g_updates[g_updateCalls++];
    call.kind = kind;
    call.self = self;
    call.size = size;
    std::memset(call.data, 0xEE, sizeof(call.data));
    if (size != 0)
        std::memcpy(call.data, data,
                    size < sizeof(call.data)
                        ? size
                        : sizeof(call.data));
}
__attribute__((weak)) void StubIndexUpdate(
    RQIndexBuffer* self, const void* data, uint32 size)
    asm("_ZN13RQIndexBuffer6UpdateEPKvj");
__attribute__((weak)) void StubIndexUpdate(
    RQIndexBuffer* self, const void* data, uint32 size) {
    RecordUpdate(1, self, data, size);
}
__attribute__((weak)) void StubVertexUpdate(
    RQVertexBuffer* self, const void* data, uint32 size)
    asm("_ZN14RQVertexBuffer6UpdateEPKvj");
__attribute__((weak)) void StubVertexUpdate(
    RQVertexBuffer* self, const void* data, uint32 size) {
    RecordUpdate(2, self, data, size);
}

// Raw zeroed ArrayState storage; the reversed dtor is
// deliberately never run (nodes are leaked).
static ArrayState* MakeNode() {
    void* mem = ::operator new(sizeof(ArrayState));
    std::memset(mem, 0, sizeof(ArrayState));
    return static_cast<ArrayState*>(mem);
}
static void* DupBytes(const void* src, size_t size) {
    void* copy = std::malloc(size);
    std::memcpy(copy, src, size);
    return copy;
}
// Resource with manually set fields (ctor not run).
static SharedGPUResource* MakeResource() {
    void* mem = ::operator new(sizeof(SharedGPUResource));
    std::memset(mem, 0, sizeof(SharedGPUResource));
    SharedGPUResource* res =
        static_cast<SharedGPUResource*>(mem);
    res->vertexGPU = Sentinel<RQVertexBuffer>(0x30000);
    res->indexGPU = Sentinel<RQIndexBuffer>(0x40000);
    return res;
}

int main() {
    // ---- ctor: fresh pool --------------------------------------
    curPreallocSource = nullptr;
    alignas(SharedGPUResource) uint8 poison
        [sizeof(SharedGPUResource)];
    std::memset(poison, 0xA5, sizeof(poison));
    SharedGPUResource* res =
        new (poison) SharedGPUResource;
    CHECK(g_indexCreates == 16 && g_vertexCreates == 16);
    CHECK(g_createCalls == 32 && g_createArgsOk);
    bool interleaved = true;
    for (int i = 0; i < 32; i++)
        interleaved &= g_createOrder[i] == (i % 2 == 0 ? 1 : 2);
    CHECK(interleaved);
    PreallocatedBuffers* pool = res->bufferSource;
    CHECK(pool != nullptr && curPreallocSource == pool);
    for (int i = 0; i < 16; i++) {
        CHECK(pool->indexBuffers[i] ==
              Sentinel<RQIndexBuffer>(0x10000 + i * 0x10));
        CHECK(pool->vertexBuffers[i] ==
              Sentinel<RQVertexBuffer>(0x20000 + i * 0x10));
    }
    CHECK(pool->vertexBuffersUsed == 1);
    CHECK(pool->indexBuffersUsed == 1);
    CHECK(pool->numDeallocated == 0);
    CHECK(res->vertexGPU == pool->vertexBuffers[0]);
    CHECK(res->indexGPU == pool->indexBuffers[0]);
    // Quirk: referenceCount/firstArray left uninitialised.
    CHECK(res->referenceCount == (int32)0xA5A5A5A5);
    CHECK(res->firstArray ==
          Sentinel<ArrayState>((uintptr_t)0xA5A5A5A5A5A5A5A5ull));

    // ---- ctor: reuse, then retire at 16 -------------------------
    SharedGPUResource res2;
    CHECK(g_createCalls == 32); // no new pool
    CHECK(res2.bufferSource == pool);
    CHECK(res2.vertexGPU == pool->vertexBuffers[1]);
    CHECK(res2.indexGPU == pool->indexBuffers[1]);
    CHECK(pool->vertexBuffersUsed == 2 &&
          pool->indexBuffersUsed == 2);
    CHECK(curPreallocSource == pool);

    pool->vertexBuffersUsed = 15;
    pool->indexBuffersUsed = 15;
    SharedGPUResource res3;
    CHECK(res3.vertexGPU == pool->vertexBuffers[15]);
    CHECK(res3.indexGPU == pool->indexBuffers[15]);
    CHECK(pool->vertexBuffersUsed == 16 &&
          pool->indexBuffersUsed == 16);
    CHECK(curPreallocSource == nullptr); // retired

    // Either counter hitting 16 retires the pool.
    SharedGPUResource res4; // fresh pool
    CHECK(g_createCalls == 64);
    PreallocatedBuffers* pool2 = res4.bufferSource;
    CHECK(pool2 != pool && curPreallocSource == pool2);
    pool2->vertexBuffersUsed = 15;
    pool2->indexBuffersUsed = 3;
    SharedGPUResource res5;
    CHECK(res5.vertexGPU == pool2->vertexBuffers[15]);
    CHECK(res5.indexGPU == pool2->indexBuffers[3]);
    CHECK(pool2->vertexBuffersUsed == 16 &&
          pool2->indexBuffersUsed == 4);
    CHECK(curPreallocSource == nullptr);

    // ---- GetCurrentSize ------------------------------------------
    SharedGPUResource* sized = MakeResource();
    CHECK(sized->GetCurrentSize() == 0); // empty list
    ArrayState* a = MakeNode();
    ArrayState* b = MakeNode();
    ArrayState* c = MakeNode();
    a->vertexBuffSize = 17; // aligned 32
    a->indexCount = 3;
    a->vertexCount = 0; // still counted (quirk)
    b->vertexBuffSize = 16; // aligned 16
    b->indexCount = 4;
    c->vertexBuffSize = 0;
    c->indexCount = 0;
    sized->firstArray = a;
    a->nextGPUArray = b;
    b->nextGPUArray = c;
    CHECK(sized->GetCurrentSize() == 48 + 2 * 7);

    // ---- Construct: back-to-front packing ------------------------
    SharedGPUResource* packed = MakeResource();
    ArrayState* n1 = MakeNode(); // first: highest offsets
    ArrayState* n2 = MakeNode(); // last: offset 0
    uint8 v1[20], v2[5];
    for (int i = 0; i < 20; i++)
        v1[i] = (uint8)(0x10 + i);
    for (int i = 0; i < 5; i++)
        v2[i] = (uint8)(0x80 + i);
    const uint16 i1[3] = {11, 12, 13};
    const uint16 i2[2] = {21, 22};
    n1->vertexBuffSize = 20; // aligned 32
    n1->vertexCount = 2;
    n1->vertexPtr = DupBytes(v1, sizeof(v1));
    n1->indexCount = 3;
    n1->indexPtr = DupBytes(i1, sizeof(i1));
    n1->isCopy = 1;
    n1->vertexStride = 10;
    n2->vertexBuffSize = 5; // aligned 16
    n2->vertexCount = 1;
    n2->vertexPtr = DupBytes(v2, sizeof(v2));
    n2->indexCount = 2;
    n2->indexPtr = DupBytes(i2, sizeof(i2));
    n2->isCopy = 0;
    n2->vertexStride = 7;
    for (int i = 0; i < VAT_MAX; i++) {
        n1->desc.attributes[i].offset = 100 + i;
        n1->desc.attributes[i].stride = 0;
        n2->desc.attributes[i].offset = 200 + i;
        n2->desc.attributes[i].stride = i == 0 ? 50 : 0;
    }
    packed->firstArray = n1;
    n1->nextGPUArray = n2;
    g_updateCalls = 0;
    packed->Construct();
    // Index Update first (unrounded size), then vertex.
    CHECK(g_updateCalls == 2);
    CHECK(g_updates[0].kind == 1 &&
          g_updates[0].self == packed->indexGPU &&
          g_updates[0].size == 10);
    CHECK(g_updates[1].kind == 2 &&
          g_updates[1].self == packed->vertexGPU &&
          g_updates[1].size == 48);
    // Index data: n2 at 0, n1 at byte 4.
    CHECK(std::memcmp(g_updates[0].data, i2, 4) == 0);
    CHECK(std::memcmp(g_updates[0].data + 4, i1, 6) == 0);
    // Vertex data: n2 at 0, n1 at 16.
    CHECK(std::memcmp(g_updates[1].data, v2, 5) == 0);
    CHECK(std::memcmp(g_updates[1].data + 16, v1, 20) == 0);
    CHECK(n1->indexGPUOffset == 4 && n2->indexGPUOffset == 0);
    for (int i = 0; i < VAT_MAX; i++) {
        CHECK(n1->desc.attributes[i].offset ==
              (uint32)(116 + i));
        CHECK(n1->desc.attributes[i].stride == 10);
        CHECK(n2->desc.attributes[i].offset ==
              (uint32)(200 + i));
        // attr0 stride nonzero: no stride is overwritten.
        CHECK(n2->desc.attributes[i].stride ==
              (uint32)(i == 0 ? 50 : 0));
    }
    CHECK(n1->GPUresource == packed &&
          n2->GPUresource == packed);
    // isCopy node: both CPU buffers freed and nulled.
    CHECK(n1->indexPtr == nullptr && n1->vertexPtr == nullptr);
    CHECK(n2->indexPtr != nullptr && n2->vertexPtr != nullptr);
    CHECK(packed->firstArray == nullptr);

    // ---- Construct quirks: vertexCount 0 / null indexPtr ---------
    SharedGPUResource* quirks = MakeResource();
    ArrayState* q1 = MakeNode();
    ArrayState* q2 = MakeNode();
    q1->vertexBuffSize = 20; // aligned 32, reserved
    q1->vertexCount = 0;     // ...but never copied/rebased
    q1->vertexPtr = DupBytes(v1, sizeof(v1));
    q1->indexCount = 3;      // reserved despite null ptr
    q1->indexPtr = nullptr;
    q1->indexGPUOffset = 0x1234; // must stay untouched
    q1->isCopy = 1;
    q1->vertexStride = 9;
    q2->vertexBuffSize = 5;
    q2->vertexCount = 1;
    q2->vertexPtr = DupBytes(v2, sizeof(v2));
    q2->indexCount = 2;
    q2->indexPtr = DupBytes(i2, sizeof(i2));
    q2->isCopy = 0;
    q2->vertexStride = 7;
    for (int i = 0; i < VAT_MAX; i++) {
        q1->desc.attributes[i].offset = 300 + i;
        q2->desc.attributes[i].offset = 400 + i;
    }
    quirks->firstArray = q1;
    q1->nextGPUArray = q2;
    g_updateCalls = 0;
    quirks->Construct();
    CHECK(g_updateCalls == 2);
    CHECK(g_updates[0].size == 10 && g_updates[1].size == 48);
    // q2 index lands after q1's reserved 3 indices... in
    // back-to-front order q1 reserves the tail, q2 at 0.
    CHECK(std::memcmp(g_updates[0].data, i2, 4) == 0);
    CHECK(q2->indexGPUOffset == 0);
    CHECK(q1->indexGPUOffset == 0x1234);
    // q1's aligned size is counted in the total but its
    // offset is never subtracted, so q2 lands at 32 (not
    // 0), q1's bytes appear nowhere, and the first 32
    // bytes are an unwritten gap (quirk).
    CHECK(std::memcmp(g_updates[1].data + 32, v2, 5) == 0);
    CHECK(std::memcmp(g_updates[1].data + 16, v1, 20) != 0);
    for (int i = 0; i < VAT_MAX; i++)
        CHECK(q2->desc.attributes[i].offset ==
              (uint32)(432 + i));
    for (int i = 0; i < VAT_MAX; i++) {
        CHECK(q1->desc.attributes[i].offset ==
              (uint32)(300 + i)); // not rebased
        CHECK(q1->desc.attributes[i].stride == 9);
    }
    // isCopy still frees vertexPtr even though unused.
    CHECK(q1->vertexPtr == nullptr);
    CHECK(q1->GPUresource == quirks);
    CHECK(quirks->firstArray == nullptr);

    // ---- Construct: empty list still Updates ---------------------
    SharedGPUResource* empty = MakeResource();
    g_updateCalls = 0;
    empty->Construct();
    CHECK(g_updateCalls == 2);
    CHECK(g_updates[0].kind == 1 && g_updates[0].size == 0);
    CHECK(g_updates[1].kind == 2 && g_updates[1].size == 0);
    CHECK(empty->firstArray == nullptr);

    if (failures == 0)
        std::printf("test_shared_gpu_resource: all checks "
                    "passed\n");
    return failures != 0;
}
