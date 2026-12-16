// Host tests for ES2TextureContainer (reversed, not
// device-verified). Link with ES2TextureContainer.cpp +
// ES2ResourceContainer.cpp (the reversed base provides the
// ctor/dtor and Get/Put/Cleanup; no weak stubs for reversed
// externals are needed ahead of their out-of-line
// definitions). The one unreversed external,
// glDeleteTextures (GLES), is stubbed strong with call
// recording; it wins over the weak collision_stubs.cpp
// stub when the full gtarev library is linked. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs, no
// vptr asserts.

#undef NDEBUG

#include "../source/game/Renderer/ES2TextureContainer.h"

#include <cstdio>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong stub for the unreversed external --------------------
static std::vector<int32> g_deleteN;
static std::vector<uint32> g_deleteIDs;
static bool g_deletePtrNull;
extern "C" void glDeleteTextures(int32 n,
                                 const uint32* textures) {
    g_deleteN.push_back(n);
    g_deletePtrNull = textures == nullptr;
    g_deleteIDs.push_back(textures ? textures[0] : 0);
}

namespace {

// Exposes the protected members/DeleteResource for checks;
// adds no override, so dispatch still lands in
// ES2TextureContainer::DeleteResource.
struct TestContainer : ES2TextureContainer {
    using ES2TextureContainer::DeleteResource;
    uint32 Count() const { return availableResources.numEntries; }
    int32 CurSize() const { return curSize; }
    int32 MaxUnusedSize() const { return maxUnusedSize; }
};

void ResetGL() {
    g_deleteN.clear();
    g_deleteIDs.clear();
    g_deletePtrNull = false;
}

} // namespace

int main() {
    CHECK(sizeof(ES2TextureContainer) == 0x20);

    // Ctor (inline, base maxSize = 0): empty pool, budget 0.
    {
        TestContainer pool;
        CHECK(pool.Count() == 0);
        CHECK(pool.CurSize() == 0);
        CHECK(pool.MaxUnusedSize() == 0);
        CHECK(pool.GetResource(100) == 0);
        pool.Cleanup(); // empty: no GL call
        CHECK(g_deleteIDs.empty());
    }

    // Direct DeleteResource: exactly one glDeleteTextures
    // (1, &id) per call, id passed through unchecked --
    // including 0 and 0xFFFFFFFF (quirk).
    {
        ResetGL();
        TestContainer pool;
        pool.DeleteResource(42);
        pool.DeleteResource(0);
        pool.DeleteResource(0xFFFFFFFFu);
        CHECK(g_deleteIDs.size() == 3);
        CHECK(g_deleteN[0] == 1 && g_deleteN[1] == 1 &&
              g_deleteN[2] == 1);
        CHECK(g_deleteIDs[0] == 42);
        CHECK(g_deleteIDs[1] == 0);
        CHECK(g_deleteIDs[2] == 0xFFFFFFFFu);
        CHECK(!g_deletePtrNull);
        // Pool state untouched by DeleteResource itself.
        CHECK(pool.Count() == 0);
        CHECK(pool.CurSize() == 0);
    }

    // PutResource on a fresh container: maxUnusedSize == 0
    // makes the threshold 0, so every id -- any size,
    // including 0 -- is deleted immediately via the virtual
    // DeleteResource and nothing is pooled (quirk of the
    // ctor argument). Also exercised through a base pointer
    // to prove the vtable slot dispatches here.
    {
        ResetGL();
        TestContainer pool;
        pool.PutResource(77, 100);
        pool.PutResource(78, 0);
        ES2ResourceContainer* base = &pool;
        base->PutResource(79, 4096);
        CHECK(g_deleteIDs.size() == 3);
        CHECK(g_deleteIDs[0] == 77);
        CHECK(g_deleteIDs[1] == 78);
        CHECK(g_deleteIDs[2] == 79);
        CHECK(pool.Count() == 0);
        CHECK(pool.CurSize() == 0);
        CHECK(pool.GetResource(100) == 0);
        base->Cleanup();
        CHECK(g_deleteIDs.size() == 3);
    }

    if (failures == 0)
        std::printf("test_es2_texture_container: all passed\n");
    return failures ? 1 : 0;
}
