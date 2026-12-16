// Host tests for ArrayState (reversed, not device-verified).
// Unreversed externals are stubbed strong here; the already
// reversed EmuShader symbols are stubbed weak so the real
// out-of-line definitions win when linked. The flag globals
// are strong (they have weak inert stubs in
// collision_stubs.cpp). No libc/libm/std::/new/delete/
// vtable/typeinfo/gl* stubs.

#include "../source/game/Renderer/ArrayState.h"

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

// ---- globals (strong) ---------------------------------------------
uint8 sharingGPUResource asm("sharingGPUResource");
SharedGPUResource* curGPUResource asm("curGPUResource");
PreallocatedBuffers* curPreallocSource asm("curPreallocSource");
uint32 curShaderStateFlags asm("curShaderStateFlags");
uint32 curEmulatorStateFlags asm("curEmulatorStateFlags");

// ---- reversed EmuShader symbols (weak stubs) ----------------------
__attribute__((weak)) RQShader* EmuShader::curSelectedShader;
static int g_assignCalls;
static bool g_assignArg;
__attribute__((weak)) void EmuShader::AssignShader(bool force) {
    g_assignCalls++;
    g_assignArg = force;
}

// ---- unreversed externals (strong recording stubs) ----------------
static int g_resourceCtors, g_constructCalls;
static SharedGPUResource* g_constructThis[4];
SharedGPUResource::SharedGPUResource() {
    g_resourceCtors++;
    referenceCount = 0;
    bufferSource = nullptr;
    vertexGPU = nullptr;
    indexGPU = nullptr;
    firstArray = nullptr;
}
void SharedGPUResource::Construct() {
    if (g_constructCalls < 4)
        g_constructThis[g_constructCalls] = this;
    g_constructCalls++;
}

static int g_vbSet, g_vbCpu, g_ibSet, g_ibCpu, g_setDesc;
static RQVertexBuffer* g_vbSetArg;
static const void* g_vbCpuData;
static uint32 g_vbCpuSize;
static void (*g_vbCpuCallback)();
static RQIndexBuffer* g_ibSetArg;
static const void* g_ibCpuData;
static uint32 g_ibCpuSize;
static const RQVertexBufferDescription* g_descArg;
void StubVBSet(RQVertexBuffer* b)
    asm("_ZN14RQVertexBuffer3SetEPS_");
void StubVBSet(RQVertexBuffer* b) { g_vbSet++; g_vbSetArg = b; }
void StubVBCpu(const void* d, uint32 s, void (*cb)())
    asm("_ZN14RQVertexBuffer3SetEPKvjPFvvE");
void StubVBCpu(const void* d, uint32 s, void (*cb)()) {
    g_vbCpu++; g_vbCpuData = d; g_vbCpuSize = s;
    g_vbCpuCallback = cb;
}
void StubIBSet(RQIndexBuffer* b)
    asm("_ZN13RQIndexBuffer3SetEPS_");
void StubIBSet(RQIndexBuffer* b) { g_ibSet++; g_ibSetArg = b; }
void StubIBCpu(const void* d, uint32 s)
    asm("_ZN13RQIndexBuffer3SetEPKvj");
void StubIBCpu(const void* d, uint32 s) {
    g_ibCpu++; g_ibCpuData = d; g_ibCpuSize = s;
}
void StubSetDesc(const RQVertexBufferDescription& d)
    asm("_Z16RQSetDescriptionRK25RQVertexBufferDescription");
void StubSetDesc(const RQVertexBufferDescription& d) {
    g_setDesc++; g_descArg = &d;
}

static int g_drawIndexed, g_drawNonIndexed, g_deleteState;
static RQShader* g_drawShader;
static RQDrawMode g_drawMode;
static uint32 g_drawFirst, g_drawCount;
static void* g_drawOffset;
static RQVertexState* g_deleteArg;
void StubDrawIndexed(RQShader* s, RQDrawMode m, uint32 c,
                     void* o)
    asm("_Z13RQDrawIndexedP8RQShader10RQDrawModejPv");
void StubDrawIndexed(RQShader* s, RQDrawMode m, uint32 c,
                     void* o) {
    g_drawIndexed++; g_drawShader = s; g_drawMode = m;
    g_drawCount = c; g_drawOffset = o;
}
void StubDrawNonIndexed(RQShader* s, RQDrawMode m, uint32 f,
                        uint32 c)
    asm("_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj");
void StubDrawNonIndexed(RQShader* s, RQDrawMode m, uint32 f,
                        uint32 c) {
    g_drawNonIndexed++; g_drawShader = s; g_drawMode = m;
    g_drawFirst = f; g_drawCount = c;
}
void StubDeleteState(RQVertexState* s)
    asm("_ZN13RQVertexState6DeleteEPS_");
void StubDeleteState(RQVertexState* s) {
    g_deleteState++; g_deleteArg = s;
}

static int g_forceDealloc;
static PreallocatedBuffers* g_forceSelf;
static RQIndexBuffer* g_forceIndex;
static RQVertexBuffer* g_forceVertex;
static bool g_forceResult;
bool StubForceDealloc(PreallocatedBuffers* self,
                      RQIndexBuffer* i, RQVertexBuffer* v)
    asm("_ZN19PreallocatedBuffers15ForceDeallocateEP13RQIndexBufferP14RQVertexBuffer");
bool StubForceDealloc(PreallocatedBuffers* self,
                      RQIndexBuffer* i, RQVertexBuffer* v) {
    g_forceDealloc++; g_forceSelf = self; g_forceIndex = i;
    g_forceVertex = v;
    return g_forceResult;
}

template <typename T> static T* Sentinel(uintptr_t v) {
    return reinterpret_cast<T*>(v);
}

static void ResetGlobals() {
    sharingGPUResource = 0;
    curGPUResource = nullptr;
    curPreallocSource = nullptr;
    curShaderStateFlags = 0;
    curEmulatorStateFlags = 0;
    EmuShader::curSelectedShader = Sentinel<RQShader>(0x2222);
}

int main() {
    ResetGlobals();

    // Default ctor / Reset: whole object zeroed.
    {
        ArrayState a;
        const uint8* bytes = (const uint8*)&a;
        bool allZero = true;
        for (size_t i = 0; i < sizeof(a); i++)
            allZero &= bytes[i] == 0;
        CHECK(allZero);
        a.indexCount = 7;
        a.isCopy = 1;
        a.Reset();
        CHECK(a.indexCount == 0 && a.isCopy == 0);
    }

    // Copy ctor, skipGPU, plain index/vertex copies.
    {
        ArrayState src;
        uint16 indices[3] = {1, 2, 3};
        uint8 verts[8] = {9, 8, 7, 6, 5, 4, 3, 2};
        src.indexPtr = indices;
        src.indexType = 0x1403;
        src.indexCount = 3;
        src.indexSize = 6;
        src.vertexPtr = verts;
        src.vertexBuffSize = 8;
        src.vertexCount = 2;
        src.vertexStride = 4;
        src.indexGPUOffset = 0x1234;
        src.desc.attributes[VAT_Position].enabled = true;
        src.desc.attributes[VAT_Position].count = 3;
        src.state = Sentinel<RQVertexState>(0x3333);
        int ctors = g_resourceCtors;
        ArrayState* copy = new ArrayState(src, 1, 0);
        CHECK(copy->isCopy == 1);
        CHECK(copy->state == nullptr);
        CHECK(copy->GPUresource == nullptr);
        CHECK(copy->nextGPUArray == nullptr);
        CHECK(copy->indexPtr != indices);
        CHECK(std::memcmp(copy->indexPtr, indices, 6) == 0);
        CHECK(copy->vertexPtr != verts);
        CHECK(std::memcmp(copy->vertexPtr, verts, 8) == 0);
        CHECK(copy->indexGPUOffset == 0x1234);
        CHECK(copy->desc.attributes[VAT_Position].enabled);
        CHECK(copy->desc.attributes[VAT_Position].count == 3);
        CHECK(g_resourceCtors == ctors); // skipGPU
        delete copy; // frees its copies
    }

    // Copy ctor: GL_UNSIGNED_INT indices narrow to 16-bit,
    // indexType left unchanged (quirk); shareVertex shares.
    {
        ArrayState src;
        uint32 indices[3] = {0x10001, 0x20002, 5};
        uint8 verts[4] = {1, 2, 3, 4};
        src.indexPtr = indices;
        src.indexType = 0x1405;
        src.indexCount = 3;
        src.indexSize = 12;
        src.vertexPtr = verts;
        src.vertexBuffSize = 4;
        ArrayState* copy = new ArrayState(src, 1, 1);
        const uint16* narrowed = (const uint16*)copy->indexPtr;
        CHECK(narrowed[0] == 1 && narrowed[1] == 2 &&
              narrowed[2] == 5);
        CHECK(copy->indexSize == 6);
        CHECK(copy->indexType == 0x1405); // quirk
        CHECK(copy->vertexPtr == verts);  // shared
        copy->vertexPtr = nullptr;        // do not free src's
        delete copy;
    }

    // Copy ctor sharing: link into curGPUResource, no
    // Construct, GPUresource stays null (quirk).
    {
        ResetGlobals();
        sharingGPUResource = 1;
        ArrayState src;
        int constructs = g_constructCalls;
        ArrayState* a = new ArrayState(src, 0, 0);
        CHECK(curGPUResource != nullptr);
        CHECK(curGPUResource->firstArray == a);
        CHECK(curGPUResource->referenceCount == 1);
        CHECK(a->GPUresource == nullptr); // quirk
        CHECK(g_constructCalls == constructs);
        ArrayState* b = new ArrayState(src, 0, 0);
        CHECK(curGPUResource->firstArray == b);
        CHECK(b->nextGPUArray == a);
        CHECK(curGPUResource->referenceCount == 2);
        delete b; // unlinks itself
        CHECK(curGPUResource->firstArray == a);
        delete a;
        CHECK(curGPUResource->firstArray == nullptr);
        ::operator delete(curGPUResource);
        ResetGlobals();
    }

    // Copy ctor non-sharing: Construct + cur cleared; a
    // pre-existing curGPUResource is Constructed first.
    {
        ResetGlobals();
        ArrayState src;
        int constructs = g_constructCalls;
        ArrayState* a = new ArrayState(src, 0, 0);
        CHECK(curGPUResource == nullptr);
        CHECK(g_constructCalls == constructs + 1);
        SharedGPUResource* made = g_constructThis[constructs];
        CHECK(made->firstArray == a);
        CHECK(made->referenceCount == 1);
        delete a; // cur is null: no unlink, no crash
        ::operator delete(made);

        SharedGPUResource* prior = new SharedGPUResource;
        curGPUResource = prior;
        constructs = g_constructCalls;
        ArrayState* b = new ArrayState(src, 0, 0);
        CHECK(g_constructCalls == constructs + 2);
        CHECK(g_constructThis[constructs] == prior);
        CHECK(g_constructThis[constructs + 1] != prior);
        CHECK(curGPUResource == nullptr);
        delete b;
        ::operator delete(prior);
        ::operator delete(g_constructThis[constructs + 1]);
        ResetGlobals();
    }

    // Dtor: non-copy owns nothing, not even unlinked.
    {
        ResetGlobals();
        ArrayState a;
        a.indexPtr = Sentinel<void>(0x4444);
        a.state = Sentinel<RQVertexState>(0x3333);
        int deletes = g_deleteState;
        a.~ArrayState();
        CHECK(g_deleteState == deletes);
        CHECK(a.indexPtr == Sentinel<void>(0x4444));
        a.indexPtr = nullptr;
        a.state = nullptr;
    }

    // Dtor: GPUresource refcount / ForceDeallocate paths.
    {
        ResetGlobals();
        ArrayState a;
        a.isCopy = 1;
        SharedGPUResource* res = new SharedGPUResource;
        res->referenceCount = 2;
        a.GPUresource = res;
        int force = g_forceDealloc;
        a.~ArrayState();
        CHECK(res->referenceCount == 1);
        CHECK(g_forceDealloc == force);
        CHECK(a.GPUresource == nullptr);

        // Refcount hits zero, ForceDeallocate true: source
        // deleted and curPreallocSource cleared.
        a.isCopy = 1;
        res->referenceCount = 1;
        res->bufferSource =
            (PreallocatedBuffers*)::operator new(16);
        res->indexGPU = Sentinel<RQIndexBuffer>(0x5555);
        res->vertexGPU = Sentinel<RQVertexBuffer>(0x6666);
        curPreallocSource = res->bufferSource;
        g_forceResult = true;
        a.GPUresource = res;
        a.state = Sentinel<RQVertexState>(0x3333);
        a.~ArrayState();
        CHECK(g_forceSelf != nullptr);
        CHECK(g_forceIndex == Sentinel<RQIndexBuffer>(0x5555));
        CHECK(g_forceVertex ==
              Sentinel<RQVertexBuffer>(0x6666));
        CHECK(curPreallocSource == nullptr);
        CHECK(g_deleteArg == Sentinel<RQVertexState>(0x3333));
        a.state = nullptr;
        a.isCopy = 0;

        // ForceDeallocate false: source kept.
        ArrayState b;
        b.isCopy = 1;
        SharedGPUResource* res2 = new SharedGPUResource;
        res2->referenceCount = 1;
        res2->bufferSource =
            (PreallocatedBuffers*)::operator new(16);
        curPreallocSource = res2->bufferSource;
        PreallocatedBuffers* kept = res2->bufferSource;
        g_forceResult = false;
        b.GPUresource = res2;
        b.~ArrayState(); // deletes res2, keeps the source
        CHECK(curPreallocSource == kept);
        ::operator delete(kept);
        b.isCopy = 0;
        ResetGlobals();
    }

    // Dtor: unlink from the middle of the list.
    {
        ResetGlobals();
        SharedGPUResource* res = new SharedGPUResource;
        ArrayState a, b, c;
        res->firstArray = &a;
        a.nextGPUArray = &b;
        b.nextGPUArray = &c;
        curGPUResource = res;
        b.isCopy = 1;
        b.~ArrayState();
        CHECK(res->firstArray == &a);
        CHECK(a.nextGPUArray == &c);
        b.isCopy = 0;
        a.nextGPUArray = nullptr;
        ::operator delete(res);
        ResetGlobals();
    }

    // SetupVertexState: CPU path + stride fix-up.
    {
        ResetGlobals();
        ArrayState a;
        uint8 verts[16] = {};
        uint16 indices[2] = {0, 1};
        a.vertexPtr = verts;
        a.vertexCount = 4;
        a.vertexStride = 4;
        a.indexPtr = indices;
        a.indexCount = 2;
        int vbCpu = g_vbCpu, ibCpu = g_ibCpu, desc = g_setDesc;
        CHECK(a.SetupVertexState(&a, false) == false);
        for (int i = 0; i < VAT_MAX; i++)
            CHECK(a.desc.attributes[i].stride == 4);
        CHECK(g_vbCpu == vbCpu + 1 && g_vbCpuData == verts &&
              g_vbCpuSize == 16 && g_vbCpuCallback == nullptr);
        CHECK(g_ibCpu == ibCpu + 1 && g_ibCpuData == indices &&
              g_ibCpuSize == 4);
        CHECK(g_setDesc == desc + 1 && g_descArg == &a.desc);
        // Non-zero attribute-0 stride: no fix-up.
        a.desc.attributes[1].stride = 99;
        a.SetupVertexState(nullptr, true); // other null: no IB
        CHECK(a.desc.attributes[1].stride == 99);
        CHECK(g_ibCpu == ibCpu + 1);
    }

    // SetupVertexState: GPU paths, index from other.
    {
        ResetGlobals();
        SharedGPUResource resA, resB;
        resA.vertexGPU = Sentinel<RQVertexBuffer>(0x1111);
        resA.indexGPU = Sentinel<RQIndexBuffer>(0x2222);
        resB.indexGPU = Sentinel<RQIndexBuffer>(0x3333);
        ArrayState a, b;
        a.GPUresource = &resA;
        a.desc.attributes[0].stride = 4;
        b.GPUresource = &resB;
        int vb = g_vbSet, ib = g_ibSet;
        a.SetupVertexState(&b, true);
        CHECK(g_vbSet == vb + 1 &&
              g_vbSetArg == Sentinel<RQVertexBuffer>(0x1111));
        CHECK(g_ibSet == ib + 1 &&
              g_ibSetArg == Sentinel<RQIndexBuffer>(0x3333));
        // Index from this (GPU), then other on CPU.
        a.indexPtr = Sentinel<void>(0x4444);
        a.SetupVertexState(&b, false);
        CHECK(g_ibSetArg == Sentinel<RQIndexBuffer>(0x2222));
        b.GPUresource = nullptr;
        uint16 indices[3] = {};
        b.indexPtr = indices;
        b.indexCount = 3;
        int ibCpu = g_ibCpu;
        a.SetupVertexState(&b, true);
        CHECK(g_ibCpu == ibCpu + 1 && g_ibCpuData == indices &&
              g_ibCpuSize == 6);
        a.GPUresource = nullptr;
        b.GPUresource = nullptr;
    }

    // SetupDrawState flag bits.
    {
        ResetGlobals();
        ArrayState a;
        a.desc.attributes[VAT_TexCoord].enabled = true;
        a.desc.attributes[VAT_TexCoord].count = 4;
        a.desc.attributes[VAT_TexCoord].format = VAF_Short;
        a.desc.attributes[VAT_Normal].enabled = true;
        a.desc.attributes[VAT_Normal].format = VAF_UByte;
        a.desc.attributes[VAT_Color].enabled = true;
        a.desc.attributes[VAT_BoneWeight].enabled = true;
        a.desc.attributes[VAT_BoneWeight].count = 4;
        a.desc.attributes[VAT_BoneIndices].enabled = true;
        curShaderStateFlags = 0x180; // cleared by the call
        int assigns = g_assignCalls;
        a.SetupDrawState();
        CHECK(curShaderStateFlags ==
              (0x40000u | 0x20000u | 0x400000u | 0x100u));
        CHECK(curEmulatorStateFlags == 0x800000u);
        CHECK(g_assignCalls == assigns + 1 && g_assignArg);

        ArrayState b;
        b.desc.attributes[VAT_BoneWeight].enabled = true;
        b.desc.attributes[VAT_BoneWeight].count = 3;
        b.desc.attributes[VAT_BoneIndices].enabled = true;
        curShaderStateFlags = 0xFFFFFFFFu;
        curEmulatorStateFlags = 0xFFFFFFFFu;
        b.SetupDrawState();
        CHECK((curShaderStateFlags & 0x40000u) == 0);
        CHECK((curShaderStateFlags & 0x20000u) == 0);
        CHECK((curShaderStateFlags & 0x400000u) == 0);
        CHECK((curShaderStateFlags & 0x200000u) != 0);
        CHECK((curShaderStateFlags & 0x180u) == 0x80u);
        CHECK((curEmulatorStateFlags & 0x800000u) == 0);
        CHECK(!g_assignArg);
    }

    // Draw: sharing suppresses; mode mapping; offsets.
    {
        ResetGlobals();
        ArrayState a;
        a.indexCount = 9;
        a.vertexCount = 5;
        a.vertexStride = 4;
        a.desc.attributes[0].stride = 4;
        sharingGPUResource = 1;
        int indexed = g_drawIndexed, non = g_drawNonIndexed;
        a.Draw(4);
        CHECK(g_drawIndexed == indexed &&
              g_drawNonIndexed == non);
        sharingGPUResource = 0;
        static const RQDrawMode expect[9] = {
            RDM_Tris, RDM_Lines, RDM_Tris, RDM_LineStrip,
            RDM_Tris, RDM_TriStrip, RDM_TriFan, RDM_Quads,
            RDM_Tris};
        for (uint32 mode = 0; mode < 9; mode++) {
            a.Draw(mode);
            CHECK(g_drawMode == expect[mode]);
            CHECK(g_drawCount == 9);
            CHECK(g_drawOffset == nullptr); // no GPU resource
            CHECK(g_drawShader == Sentinel<RQShader>(0x2222));
        }
        SharedGPUResource res;
        a.GPUresource = &res;
        a.indexGPUOffset = 0x40;
        a.Draw(4);
        CHECK(g_drawOffset == (void*)(uintptr_t)0x40);
        a.GPUresource = nullptr;
        a.indexCount = 0;
        a.Draw(5);
        CHECK(g_drawMode == RDM_TriStrip);
        CHECK(g_drawFirst == 0 && g_drawCount == 5);
    }

    // DrawWithIndex: other GPU/CPU offsets, null other.
    {
        ResetGlobals();
        ArrayState a, b;
        a.vertexCount = 7;
        a.vertexStride = 4;
        a.desc.attributes[0].stride = 4;
        SharedGPUResource res;
        b.GPUresource = &res;
        b.indexGPUOffset = 0x100;
        a.DrawWithIndex(&b, 4, 3, 11);
        CHECK(g_drawCount == 11);
        CHECK(g_drawOffset == (void*)(uintptr_t)0x106);
        b.GPUresource = nullptr;
        a.DrawWithIndex(&b, 4, 3, 11);
        CHECK(g_drawOffset == (void*)(uintptr_t)6);
        int non = g_drawNonIndexed;
        a.DrawWithIndex(nullptr, 4, 3, 11);
        CHECK(g_drawNonIndexed == non + 1);
        CHECK(g_drawCount == 7); // count ignored (quirk)
    }

    if (failures == 0)
        std::printf("test_array_state: all checks passed\n");
    return failures != 0;
}
