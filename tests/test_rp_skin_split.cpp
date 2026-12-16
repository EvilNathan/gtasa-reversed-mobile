// Host tests for RpSkinSplit (bsplit.cpp). No device, no game
// process. The RenderWare stream externals and the engine
// malloc/free slots are recording fakes with the original
// mangled names. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs.
#undef NDEBUG
#include "../source/game/Renderer/RpSkinSplit.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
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

// ---- fakes ----
struct RwStream {
    std::vector<uint8> data;
    size_t pos = 0;
    int intCalls = 0;   // ReadInt32/WriteInt32 calls
    int failIntAt = 0;  // 1-based call to fail, 0 = never
    bool failData = false;
};

static bool g_failMalloc;
static void* g_lastAlloc;
static uint32 g_lastAllocSize;
static std::vector<void*> g_freed;

static void* FakeMalloc(uint32 size) {
    g_lastAllocSize = size;
    if (g_failMalloc)
        return g_lastAlloc = nullptr;
    return g_lastAlloc = std::malloc(size ? size : 1);
}
static void FakeFree(void* mem) {
    g_freed.push_back(mem);
    if (mem == g_lastAlloc) {
        std::free(mem);
        g_lastAlloc = nullptr;
    }
    // Interior pointers (the StreamRead quirk) are only
    // recorded, never actually freed.
}

alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;

uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    if (stream->failData ||
        stream->pos + length > stream->data.size())
        return 0;
    std::memcpy(buffer, stream->data.data() + stream->pos, length);
    stream->pos += length;
    return length;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    if (stream->failData)
        return nullptr;
    const uint8* bytes = static_cast<const uint8*>(buffer);
    stream->data.insert(stream->data.end(), bytes, bytes + length);
    return stream;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes) {
    if (++stream->intCalls == stream->failIntAt ||
        stream->pos + numBytes > stream->data.size())
        return nullptr;
    std::memcpy(ints, stream->data.data() + stream->pos, numBytes);
    stream->pos += numBytes;
    return stream;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes) {
    if (++stream->intCalls == stream->failIntAt)
        return nullptr;
    const uint8* bytes = reinterpret_cast<const uint8*>(ints);
    stream->data.insert(stream->data.end(), bytes, bytes + numBytes);
    return stream;
}

static void PutInt32(RwStream& stream, int32 value) {
    const uint8* bytes = reinterpret_cast<const uint8*>(&value);
    stream.data.insert(stream.data.end(), bytes, bytes + 4);
}

int main() {
    *reinterpret_cast<void**>(g_engine + 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    *reinterpret_cast<void**>(g_engine + 0x250) =
        reinterpret_cast<void*>(&FakeFree);

    RpSkin skin{};
    skin.boneData.numBones = 5;

    // Getters on a zeroed skin.
    CHECK(_rpSkinGetMeshBoneRemapIndices(&skin) == nullptr);
    CHECK(_rpSkinGetMeshBoneRLECount(&skin) == nullptr);
    CHECK(_rpSkinGetMeshBoneRLE(&skin) == nullptr);
    CHECK(_rpSkinSplitDataStreamGetSize(&skin) == 12);

    // Create: one zeroed allocation, three slices.
    CHECK(_rpSkinSplitDataCreate(&skin, 64, 5, 3, 4) == &skin);
    CHECK(g_lastAllocSize == 5 + 2 * 3 + 2 * 4);
    uint8* base = _rpSkinGetMeshBoneRemapIndices(&skin);
    CHECK(base != nullptr);
    CHECK(_rpSkinGetMeshBoneRLECount(&skin) == base + 5);
    CHECK(_rpSkinGetMeshBoneRLE(&skin) == base + 5 + 2 * 3);
    for (uint32 i = 0; i < g_lastAllocSize; i++)
        CHECK(base[i] == 0);
    CHECK(skin.skinSplitData.boneLimit == 64);
    CHECK(skin.skinSplitData.numMeshes == 3);
    CHECK(skin.skinSplitData.numRLE == 4);
    CHECK(_rpSkinSplitDataStreamGetSize(&skin) ==
          12 + 5 + 2 * (3 + 4));

    // Write: 3 int32 header + payload.
    for (uint32 i = 0; i < g_lastAllocSize; i++)
        base[i] = static_cast<uint8>(0xA0 + i);
    RwStream out;
    CHECK(_rpSkinSplitDataStreamWrite(&out, &skin) == &out);
    CHECK(out.data.size() == 12 + 5 + 2 * (3 + 4));
    int32 header[3];
    std::memcpy(header, out.data.data(), 12);
    CHECK(header[0] == 64 && header[1] == 3 && header[2] == 4);
    CHECK(std::memcmp(out.data.data() + 12, base,
                      g_lastAllocSize) == 0);

    // Read round-trip into a fresh skin (numBones drives the
    // remap slice length).
    RpSkin skin2{};
    skin2.boneData.numBones = 5;
    RwStream in = out;
    CHECK(_rpSkinSplitDataStreamRead(&in, &skin2) == &in);
    CHECK(skin2.skinSplitData.boneLimit == 64);
    CHECK(skin2.skinSplitData.numMeshes == 3);
    CHECK(skin2.skinSplitData.numRLE == 4);
    CHECK(std::memcmp(_rpSkinGetMeshBoneRemapIndices(&skin2), base,
                      g_lastAllocSize) == 0);
    CHECK(_rpSkinGetMeshBoneRLECount(&skin2) ==
          _rpSkinGetMeshBoneRemapIndices(&skin2) + 5);
    CHECK(_rpSkinSplitDataDestroy(&skin2) == 1);
    CHECK(skin2.skinSplitData.matrixRemapIndices == nullptr);
    CHECK(skin2.skinSplitData.numMeshes == 0);
    // Destroy is idempotent and still returns true.
    CHECK(_rpSkinSplitDataDestroy(&skin2) == 1);

    // Re-create frees the previous allocation first.
    void* oldBase = base;
    g_freed.clear();
    CHECK(_rpSkinSplitDataCreate(&skin, 32, 5, 1, 1) == &skin);
    CHECK(g_freed.size() == 1 && g_freed[0] == oldBase);
    CHECK(skin.skinSplitData.boneLimit == 32);

    // Alloc failure: nullptr, split data left zeroed.
    g_failMalloc = true;
    CHECK(_rpSkinSplitDataCreate(&skin, 32, 5, 1, 1) == nullptr);
    g_failMalloc = false;
    CHECK(skin.skinSplitData.matrixRemapIndices == nullptr);
    CHECK(skin.skinSplitData.numMeshes == 0);
    CHECK(skin.skinSplitData.boneLimit == 0);

    // Write with numMeshes == 0: header only.
    RwStream out0;
    CHECK(_rpSkinSplitDataStreamWrite(&out0, &skin) == &out0);
    CHECK(out0.data.size() == 12);

    // Write failures: each header int and the payload.
    CHECK(_rpSkinSplitDataCreate(&skin, 64, 5, 3, 4) == &skin);
    for (int failAt = 1; failAt <= 3; failAt++) {
        RwStream bad;
        bad.failIntAt = failAt;
        CHECK(_rpSkinSplitDataStreamWrite(&bad, &skin) == nullptr);
    }
    RwStream badData;
    badData.failData = true;
    CHECK(_rpSkinSplitDataStreamWrite(&badData, &skin) == nullptr);

    // Read with numMeshes < 1: stream back, skin untouched.
    for (int32 meshes : {0, -2}) {
        RpSkin untouched{};
        untouched.boneData.numBones = 5;
        untouched.skinSplitData.boneLimit = 99;
        RwStream s;
        PutInt32(s, 64);
        PutInt32(s, meshes);
        PutInt32(s, 4);
        CHECK(_rpSkinSplitDataStreamRead(&s, &untouched) == &s);
        CHECK(untouched.skinSplitData.boneLimit == 99);
        CHECK(untouched.skinSplitData.matrixRemapIndices ==
              nullptr);
    }

    // Read header failures.
    for (int failAt = 1; failAt <= 3; failAt++) {
        RwStream s;
        PutInt32(s, 64);
        PutInt32(s, 3);
        PutInt32(s, 4);
        s.failIntAt = failAt;
        CHECK(_rpSkinSplitDataStreamRead(&s, &skin) == nullptr);
    }

    // Read alloc failure.
    {
        RwStream s;
        PutInt32(s, 64);
        PutInt32(s, 3);
        PutInt32(s, 4);
        g_failMalloc = true;
        CHECK(_rpSkinSplitDataStreamRead(&s, &skin) == nullptr);
        g_failMalloc = false;
        CHECK(skin.skinSplitData.numMeshes == 0);
    }

    // Read payload failure: quirk — engine free receives
    // &skin->skinSplitData, fields already filled.
    {
        RwStream s;
        PutInt32(s, 64);
        PutInt32(s, 3);
        PutInt32(s, 4); // no payload bytes follow
        g_freed.clear();
        CHECK(_rpSkinSplitDataStreamRead(&s, &skin) == nullptr);
        CHECK(g_freed.size() == 1 &&
              g_freed[0] == &skin.skinSplitData);
        CHECK(skin.skinSplitData.numMeshes == 3);
        CHECK(skin.skinSplitData.matrixRemapIndices != nullptr);
    }
    CHECK(_rpSkinSplitDataDestroy(&skin) == 1);

    if (failures == 0)
        std::printf("test_rp_skin_split: all checks passed\n");
    return failures ? 1 : 0;
}
