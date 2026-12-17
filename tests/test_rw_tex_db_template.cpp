// Host tests for RwTexDbTemplate (reversed, not
// device-verified): TDBArray<RQCompiledShader>::~TDBArray
// and textureCompare. No external symbols to stub: the TU
// only needs libc free/malloc/qsort for real. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs. The
// shipped textureCompare would fault on the folded-null
// staticOffsets; that path is documented in the header and
// deliberately not exercised — the tests assign
// staticOffsets (the documented extern deviation) instead.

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

    // ---- textureCompare -------------------------------------
    // Original state: never assigned.
    CHECK(staticOffsets == nullptr);

    TDBArray<uint32> offsets;
    uint32 values[] = {10, 20, 20, 0xFFFFFFFFu, 0};
    offsets.numAlloced = offsets.numEntries = 5;
    offsets.dataPtr = values;
    staticOffsets = &offsets;

    uint32 i0 = 0, i1 = 1, i2 = 2, i3 = 3, i4 = 4;
    CHECK(textureCompare(&i0, &i1) == -1); // 10 < 20
    CHECK(textureCompare(&i1, &i0) == 1);  // 20 >= 10
    // Never 0: equal values (and even the same index) -> 1.
    CHECK(textureCompare(&i1, &i2) == 1);
    CHECK(textureCompare(&i2, &i1) == 1);
    CHECK(textureCompare(&i0, &i0) == 1);
    // Unsigned comparison: 0xFFFFFFFF is the largest, not -1.
    CHECK(textureCompare(&i3, &i0) == 1);
    CHECK(textureCompare(&i0, &i3) == -1);
    CHECK(textureCompare(&i3, &i4) == 1);
    CHECK(textureCompare(&i4, &i3) == -1);
    CHECK(textureCompare(&i4, &i0) == -1);

    // As a qsort comparator over distinct values it orders
    // indices ascending by offset value.
    uint32 order[] = {1, 4, 0, 3};
    std::qsort(order, 4, sizeof(uint32), textureCompare);
    CHECK(order[0] == 4 && order[1] == 0 && order[2] == 1 &&
          order[3] == 3);

    staticOffsets = nullptr;
    offsets.dataPtr = nullptr; // stack storage, do not free
    offsets.numAlloced = offsets.numEntries = 0;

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
