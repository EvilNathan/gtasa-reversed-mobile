// Host tests for RwTexDbTemplate (reversed, not
// device-verified): TDBArray<RQCompiledShader>::~TDBArray
// layout/dtor only. No external symbols to stub: the TU
// only needs libc free/malloc for real. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
// textureCompare faults on the folded-null staticOffsets
// exactly as shipped (batch5 fix: file-static const null,
// no assignable extern deviation); that fault path is
// A/B-tested on device (test_batch5_renderware.cpp), not
// exercised on host, and the comparator return logic is
// dead code in both bodies.

#undef NDEBUG
#include "../source/game/Renderer/RwTexDbTemplate.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

int main() {
    // Layout (also VALIDATE_* in the header).
    CHECK(sizeof(TDBArray<RQCompiledShader>) == 0x10);
    CHECK(offsetof(TDBArray<RQCompiledShader>, numAlloced) == 0x0);
    CHECK(offsetof(TDBArray<RQCompiledShader>, numEntries) == 0x4);
    CHECK(offsetof(TDBArray<RQCompiledShader>, dataPtr) == 0x8);
    CHECK(sizeof(RQCompiledShader) == 0x8);

    // ---- ~TDBArray<RQCompiledShader> ------------------------
    // The dtor body is exactly Dealloc() (canonical header +
    // disassembly), so the field zeroing is checked through
    // Dealloc() on a live object — inspecting members after
    // an explicit dtor call is UB the optimiser folds away
    // at -O3. The dtor itself is exercised on heap storage
    // below (free exactly once, no double free).
    {
        TDBArray<RQCompiledShader> cache;
        cache.numAlloced = 4;
        cache.numEntries = 2;
        cache.dataPtr = (RQCompiledShader*)std::malloc(
            sizeof(RQCompiledShader) * 4);
        CHECK(cache.dataPtr != nullptr);
        cache.dataPtr[0] = {111, 7};
        cache.dataPtr[1] = {222, 8};
        cache.Dealloc();
        CHECK(cache.numAlloced == 0);
        CHECK(cache.numEntries == 0);
        CHECK(cache.dataPtr == nullptr);
        // Again on the empty array: no-op, no double free.
        cache.Dealloc();
        CHECK(cache.numAlloced == 0 && cache.dataPtr == nullptr);
    }
    {
        // Null dataPtr: counts still zeroed, no free.
        TDBArray<RQCompiledShader> empty;
        empty.numAlloced = 7;
        empty.numEntries = 3;
        empty.dataPtr = nullptr;
        empty.Dealloc();
        CHECK(empty.numAlloced == 0);
        CHECK(empty.numEntries == 0);
        CHECK(empty.dataPtr == nullptr);
    }
    {
        // Scope exit runs the dtor: frees the malloc'd block
        // exactly once (elements not destructed).
        TDBArray<RQCompiledShader> scoped;
        scoped.numAlloced = scoped.numEntries = 1;
        scoped.dataPtr = (RQCompiledShader*)std::malloc(
            sizeof(RQCompiledShader));
        CHECK(scoped.dataPtr != nullptr);
        scoped.dataPtr[0] = {333, 9};
    }
    {
        // Default-constructed empty array destroys cleanly.
        TDBArray<RQCompiledShader> fresh;
        CHECK(fresh.numAlloced == 0 && fresh.numEntries == 0 &&
              fresh.dataPtr == nullptr);
    }

    if (failures == 0)
        std::printf("test_rw_tex_db_template: all checks passed\n");
    return failures ? 1 : 0;
}
