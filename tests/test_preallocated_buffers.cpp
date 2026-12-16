// Host tests for PreallocatedBuffers::ForceDeallocate
// (reversed, NOT verified on device). The two externals it
// uses, RQIndexBuffer::Delete (0x26897C) and
// RQVertexBuffer::Delete (0x268328), are stubbed weak here
// so the real definitions win when linked. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; fake
// buffer pointers are never dereferenced.

#undef NDEBUG
#include "../source/game/Renderer/PreallocatedBuffers.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

// ---- weak stubs for the externals ---------------------------

struct DeleteCall {
    char kind; // 'I' or 'V'
    const void* ptr;
};
static DeleteCall g_calls[64];
static int g_numCalls;

__attribute__((weak)) void RQIndexBufferDeleteStub(
    RQIndexBuffer* buffer)
    asm("_ZN13RQIndexBuffer6DeleteEPS_");
__attribute__((weak)) void RQIndexBufferDeleteStub(
    RQIndexBuffer* buffer) {
    g_calls[g_numCalls++] = {'I', buffer};
}

__attribute__((weak)) void RQVertexBufferDeleteStub(
    RQVertexBuffer* buffer)
    asm("_ZN14RQVertexBuffer6DeleteEPS_");
__attribute__((weak)) void RQVertexBufferDeleteStub(
    RQVertexBuffer* buffer) {
    g_calls[g_numCalls++] = {'V', buffer};
}

// ---- helpers --------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static RQIndexBuffer* IB(uintptr_t n) {
    return reinterpret_cast<RQIndexBuffer*>(n);
}
static RQVertexBuffer* VB(uintptr_t n) {
    return reinterpret_cast<RQVertexBuffer*>(n);
}

static PreallocatedBuffers Fresh(int32 curV, int32 curI,
                                int32 numDealloc) {
    PreallocatedBuffers p;
    std::memset(&p, 0, sizeof(p));
    p.vertexBuffersUsed = curV; // DWARF curVHandout
    p.indexBuffersUsed = curI;  // DWARF curIHandout
    p.numDeallocated = numDealloc;
    g_numCalls = 0;
    return p;
}

static bool AllNull(const PreallocatedBuffers& p) {
    for (int i = 0; i < 16; i++)
        if (p.indexBuffers[i] || p.vertexBuffers[i])
            return false;
    return true;
}

int main() {
    // Non-purge: only matching slots deleted+nulled, a
    // duplicated pointer is deleted once per match (quirk),
    // interleaved per slot.
    {
        PreallocatedBuffers p = Fresh(3, 3, 0);
        p.indexBuffers[2] = IB(0x1000);
        p.indexBuffers[5] = IB(0x1000); // duplicate
        p.indexBuffers[7] = IB(0x2000);
        p.vertexBuffers[1] = VB(0x3000);
        p.vertexBuffers[2] = VB(0x4000);
        CHECK(!p.ForceDeallocate(IB(0x1000), VB(0x3000)));
        CHECK(p.numDeallocated == 1);
        CHECK(g_numCalls == 3);
        CHECK(g_calls[0].kind == 'V' &&
              g_calls[0].ptr == VB(0x3000));
        CHECK(g_calls[1].kind == 'I' &&
              g_calls[1].ptr == IB(0x1000));
        CHECK(g_calls[2].kind == 'I' &&
              g_calls[2].ptr == IB(0x1000));
        CHECK(!p.indexBuffers[2] && !p.indexBuffers[5]);
        CHECK(p.indexBuffers[7] == IB(0x2000));
        CHECK(!p.vertexBuffers[1]);
        CHECK(p.vertexBuffers[2] == VB(0x4000));
    }

    // Non-purge with null arguments: Delete(nullptr) once
    // per null slot, non-null slots untouched (quirk).
    {
        PreallocatedBuffers p = Fresh(5, 5, 0);
        p.indexBuffers[0] = IB(0x1000);
        p.vertexBuffers[15] = VB(0x3000);
        CHECK(!p.ForceDeallocate(nullptr, nullptr));
        CHECK(g_numCalls == 30); // 15 + 15 null slots
        for (int i = 0; i < g_numCalls; i++)
            CHECK(g_calls[i].ptr == nullptr);
        CHECK(p.indexBuffers[0] == IB(0x1000));
        CHECK(p.vertexBuffers[15] == VB(0x3000));
    }

    // Purge: ++numDeallocated == curVHandout deletes every
    // non-null slot (arguments ignored, null slots
    // skipped), returns true, counter not reset.
    {
        PreallocatedBuffers p = Fresh(2, 9, 1);
        p.indexBuffers[0] = IB(0x1000);
        p.vertexBuffers[0] = VB(0x3000);
        p.vertexBuffers[3] = VB(0x4000);
        p.indexBuffers[15] = IB(0x2000);
        CHECK(p.ForceDeallocate(IB(0x9999), VB(0x8888)));
        CHECK(p.numDeallocated == 2);
        CHECK(g_numCalls == 4);
        CHECK(g_calls[0].kind == 'I' &&
              g_calls[0].ptr == IB(0x1000));
        CHECK(g_calls[1].kind == 'V' &&
              g_calls[1].ptr == VB(0x3000));
        CHECK(g_calls[2].kind == 'V' &&
              g_calls[2].ptr == VB(0x4000));
        CHECK(g_calls[3].kind == 'I' &&
              g_calls[3].ptr == IB(0x2000));
        CHECK(AllNull(p));

        // Next call counts past curVHandout: no second
        // purge (quirk), even with fresh slots present.
        p.indexBuffers[0] = IB(0x1000);
        g_numCalls = 0;
        CHECK(!p.ForceDeallocate(IB(0x7777), VB(0x6666)));
        CHECK(p.numDeallocated == 3);
        CHECK(g_numCalls == 0);
        CHECK(p.indexBuffers[0] == IB(0x1000));
    }

    // curIHandout is never compared: reaching it alone
    // does not purge (quirk/asymmetry).
    {
        PreallocatedBuffers p = Fresh(10, 1, 0);
        p.indexBuffers[0] = IB(0x1000);
        CHECK(!p.ForceDeallocate(IB(0x7777), VB(0x6666)));
        CHECK(p.numDeallocated == 1);
        CHECK(g_numCalls == 0);
        CHECK(p.indexBuffers[0] == IB(0x1000));
    }

    // Purge at zero: numDeallocated -1 -> 0 == curVHandout.
    {
        PreallocatedBuffers p = Fresh(0, 0, -1);
        p.vertexBuffers[0] = VB(0x3000);
        CHECK(p.ForceDeallocate(nullptr, nullptr));
        CHECK(g_numCalls == 1);
        CHECK(AllNull(p));
    }

    // 32-bit wrap: INT32_MAX -> INT32_MIN == curVHandout.
    {
        PreallocatedBuffers p =
            Fresh(INT32_MIN, 0, INT32_MAX);
        p.indexBuffers[0] = IB(0x1000);
        CHECK(p.ForceDeallocate(nullptr, nullptr));
        CHECK(p.numDeallocated == INT32_MIN);
        CHECK(g_numCalls == 1);
        CHECK(AllNull(p));
    }

    if (failures == 0)
        std::printf("test_preallocated_buffers: OK\n");
    return failures ? 1 : 0;
}
