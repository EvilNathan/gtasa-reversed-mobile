// Host tests for PalQuant (palquant.cpp). No device, no game
// process. RwEngineInstance / RwFreeListCreate /
// RwFreeListDestroy (already reversed in RwTexture.cpp /
// RwMemory.cpp) are stubbed weak so this TU links standalone;
// the engine function table inside the fake RwGlobals block is
// filled with libc-backed fakes at the TERAMATI offsets
// (+0x250 rwfree, +0x260 rwcalloc, +0x268 free-list alloc,
// +0x270 free-list free). Free-list entries are plain calloc
// blocks tracked for leak/double-free checks.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "../source/game/Renderer/PalQuant.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

struct FakeFreeList {
    int32 entrySize;
    int32 entriesPerBlock;
    int32 alignment;
};
static std::set<void*> g_liveEntries;
static int g_badFree = 0;

__attribute__((weak)) RwFreeList* RwFreeListCreate(
    int32 entrySize, int32 entriesPerBlock, int32 alignment) {
    Log("freeListCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment));
    FakeFreeList* fl = static_cast<FakeFreeList*>(
        std::calloc(1, sizeof(FakeFreeList)));
    *fl = {entrySize, entriesPerBlock, alignment};
    return reinterpret_cast<RwFreeList*>(fl);
}
__attribute__((weak)) RwBool RwFreeListDestroy(RwFreeList* freeList) {
    Log("freeListDestroy");
    std::free(freeList);
    return 1;
}

static void FakeFree(void* ptr) {
    Log("rwfree");
    std::free(ptr);
}
static void* FakeCalloc(uint64 numObj, uint64 sizeObj) {
    Log("rwcalloc:" + std::to_string(numObj) + ":" +
        std::to_string(sizeObj));
    return std::calloc(static_cast<size_t>(numObj),
                       static_cast<size_t>(sizeObj));
}
static void* FakeAlloc(RwFreeList* freeList) {
    FakeFreeList* fl = reinterpret_cast<FakeFreeList*>(freeList);
    void* entry = std::calloc(1, static_cast<size_t>(fl->entrySize));
    // Poison like a recycled free-list block: branch nodes must
    // be memset by the TU, leaves only partially initialized.
    std::memset(entry, 0xA5, static_cast<size_t>(fl->entrySize));
    g_liveEntries.insert(entry);
    return entry;
}
static void FakeListFree(RwFreeList*, void* entry) {
    if (g_liveEntries.erase(entry) != 1)
        ++g_badFree;
    std::free(entry);
}

alignas(16) static uint8 g_engine[0x288];
static void InstallEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    auto put = [](int32 offset, void* fn) {
        std::memcpy(g_engine + offset, &fn, sizeof(fn));
    };
    put(0x250, reinterpret_cast<void*>(&FakeFree));
    put(0x260, reinterpret_cast<void*>(&FakeCalloc));
    put(0x268, reinterpret_cast<void*>(&FakeAlloc));
    put(0x270, reinterpret_cast<void*>(&FakeListFree));
}

// rwPalQuant field access through the documented layout.
static void*& Field(rwPalQuant& pq, int32 offset) {
    return *reinterpret_cast<void**>(
        reinterpret_cast<uint8*>(&pq) + offset);
}

static RwImage MakeImage(int32 width, int32 height, int32 depth,
                         int32 stride, uint8* pixels,
                         RwRGBA* palette = nullptr) {
    RwImage img{};
    img.width = width;
    img.height = height;
    img.depth = depth;
    img.stride = stride;
    img.cpPixels = pixels;
    img.palette = palette;
    return img;
}

static bool NearColor(const RwRGBA& c, int r, int g, int b, int a,
                      int tol = 9) {
    return std::abs(c.r - r) <= tol && std::abs(c.g - g) <= tol &&
           std::abs(c.b - b) <= tol && std::abs(c.a - a) <= tol;
}

int main() {
    InstallEngine();

    // ---- Init / Term bookkeeping --------------------------------
    {
        rwPalQuant pq{};
        CHECK(_rwPalQuantInit(&pq) == 1);
        CHECK(Field(pq, 0x00) != nullptr); // Mcube
        CHECK(Field(pq, 0x08) != nullptr); // Mvv
        CHECK(Field(pq, 0x10) != nullptr); // root
        CHECK(Field(pq, 0x18) != nullptr); // cubefreelist
        CHECK(LogCount("rwcalloc:8:256") == 1);
        CHECK(LogCount("rwcalloc:4:256") == 1);
        CHECK(LogCount("freeListCreate:128:64:4") == 1);
        // Root branch node fully zeroed despite poisoned block.
        OctNode* root = static_cast<OctNode*>(Field(pq, 0x10));
        for (int i = 0; i < 16; ++i)
            CHECK(root->Branch.dir[i] == nullptr);
        _rwPalQuantTerm(&pq);
        CHECK(Field(pq, 0x10) == nullptr); // only root nulled
        CHECK(Field(pq, 0x00) != nullptr); // dangling, quirk
        CHECK(LogCount("freeListDestroy") == 1);
        CHECK(LogCount("rwfree") == 2);
        CHECK(g_liveEntries.empty());
        CHECK(g_badFree == 0);
    }

    // ---- Add 32bpp, resolve exact, match byte + packed ----------
    {
        rwPalQuant pq{};
        _rwPalQuantInit(&pq);
        // 4x2: red, green / blue, white (stride padded).
        RwRGBA px[8] = {{255, 0, 0, 255}, {0, 255, 0, 255},
                        {0, 0, 255, 255}, {255, 255, 255, 255},
                        {255, 0, 0, 255}, {0, 255, 0, 255},
                        {0, 0, 255, 255}, {255, 255, 255, 255}};
        RwImage img = MakeImage(4, 2, 32, 16,
                                reinterpret_cast<uint8*>(px));
        _rwPalQuantAddImage(&pq, &img, 1.0f);
        RwRGBA palette[16];
        std::memset(palette, 0xEE, sizeof(palette));
        const int32 n = _rwPalQuantResolvePalette(palette, 16, &pq);
        CHECK(n == 4);
        bool seen[4] = {};
        const int expect[4][4] = {{255, 0, 0, 255},
                                  {0, 255, 0, 255},
                                  {0, 0, 255, 255},
                                  {255, 255, 255, 255}};
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                if (NearColor(palette[i], expect[j][0], expect[j][1],
                              expect[j][2], expect[j][3]))
                    seen[j] = true;
        for (int j = 0; j < 4; ++j)
            CHECK(seen[j]);
        // Remainder zeroed.
        for (int i = 4; i < 16; ++i)
            CHECK(palette[i].r == 0 && palette[i].a == 0);

        uint8 dst[8] = {};
        _rwPalQuantMatchImage(dst, 4, 8, 0, &pq, &img);
        for (int row = 0; row < 2; ++row) {
            CHECK(dst[row * 4 + 0] == dst[0]);
            std::set<int> idx(dst + row * 4, dst + row * 4 + 4);
            CHECK(idx.size() == 4);
            for (int v : idx)
                CHECK(v < 4);
            // Index points at the matching palette colour.
            CHECK(NearColor(palette[dst[row * 4 + 0]], 255, 0, 0,
                            255));
            CHECK(NearColor(palette[dst[row * 4 + 3]], 255, 255,
                            255, 255));
        }
        // Packed 4bpp destination: low nibble first.
        uint8 packed[4] = {0xEE, 0xEE, 0xEE, 0xEE};
        _rwPalQuantMatchImage(packed, 2, 4, 1, &pq, &img);
        CHECK((packed[0] & 0xF) == dst[0]);
        CHECK((packed[0] >> 4) == dst[1]);
        CHECK((packed[1] & 0xF) == dst[2]);
        CHECK((packed[1] >> 4) == dst[3]);
        CHECK((packed[2] & 0xF) == dst[4]);
        _rwPalQuantTerm(&pq);
        CHECK(g_liveEntries.empty());
    }

    // ---- Palette source (depth 8 and depth 4 as bytes) ----------
    {
        rwPalQuant pq{};
        _rwPalQuantInit(&pq);
        RwRGBA srcPal[4] = {{10, 20, 30, 255},
                            {200, 100, 50, 255},
                            {0, 0, 0, 0},
                            {255, 255, 0, 128}};
        uint8 px[4] = {0, 1, 2, 3};
        RwImage img = MakeImage(4, 1, 8, 4, px, srcPal);
        _rwPalQuantAddImage(&pq, &img, 2.0f);
        RwRGBA palette[8];
        CHECK(_rwPalQuantResolvePalette(palette, 8, &pq) == 4);
        uint8 dst[4] = {};
        _rwPalQuantMatchImage(dst, 4, 8, 0, &pq, &img);
        std::set<int> idx(dst, dst + 4);
        CHECK(idx.size() == 4);
        for (int i = 0; i < 4; ++i)
            CHECK(NearColor(palette[dst[i]], srcPal[i].r, srcPal[i].g,
                            srcPal[i].b, srcPal[i].a));
        // Depth-4 source is read as bytes too (quirk): same result.
        RwImage img4 = MakeImage(4, 1, 4, 4, px, srcPal);
        uint8 dst4[4] = {};
        _rwPalQuantMatchImage(dst4, 4, 8, 0, &pq, &img4);
        CHECK(std::memcmp(dst, dst4, 4) == 0);
        // Unsupported depths are no-ops.
        RwImage bad = MakeImage(4, 1, 16, 4, px, srcPal);
        _rwPalQuantAddImage(&pq, &bad, 1.0f);
        uint8 dstBad[4] = {9, 9, 9, 9};
        _rwPalQuantMatchImage(dstBad, 4, 8, 0, &pq, &bad);
        CHECK(dstBad[0] == 9 && dstBad[3] == 9);
        CHECK(_rwPalQuantResolvePalette(palette, 8, &pq) == 4);
        _rwPalQuantTerm(&pq);
        CHECK(g_liveEntries.empty());
    }

    // ---- Split path: many colours, few palette slots ------------
    {
        rwPalQuant pq{};
        _rwPalQuantInit(&pq);
        std::vector<RwRGBA> px;
        for (int i = 0; i < 64; ++i)
            px.push_back(RwRGBA{static_cast<uint8>(i * 4),
                                static_cast<uint8>(255 - i * 4),
                                static_cast<uint8>((i * 37) & 0xFF),
                                255});
        RwImage img = MakeImage(64, 1, 32, 64 * 4,
                                reinterpret_cast<uint8*>(px.data()));
        _rwPalQuantAddImage(&pq, &img, 1.0f);
        RwRGBA palette[4];
        std::memset(palette, 0xEE, sizeof(palette));
        CHECK(_rwPalQuantResolvePalette(palette, 4, &pq) == 4);
        for (int i = 0; i < 4; ++i)
            CHECK(palette[i].a > 200); // real colours, not filler
        uint8 dst[64] = {};
        _rwPalQuantMatchImage(dst, 64, 8, 0, &pq, &img);
        std::set<int> idx(dst, dst + 64);
        CHECK(idx.size() >= 2);
        for (int v : idx)
            CHECK(v < 4);
        // maxcols 1: single averaged entry.
        RwRGBA one[1];
        CHECK(_rwPalQuantResolvePalette(one, 1, &pq) == 1);
        CHECK(one[0].a > 200);
        _rwPalQuantTerm(&pq);
        CHECK(g_liveEntries.empty());
        CHECK(g_badFree == 0);
    }

    // ---- Empty image / empty tree --------------------------------
    {
        rwPalQuant pq{};
        _rwPalQuantInit(&pq);
        RwRGBA palette[4];
        std::memset(palette, 0xEE, sizeof(palette));
        CHECK(_rwPalQuantResolvePalette(palette, 4, &pq) == 0);
        CHECK(palette[0].r == 0 && palette[3].a == 0);
        uint8 px[4] = {};
        RwImage img = MakeImage(0, 0, 32, 0, px);
        _rwPalQuantAddImage(&pq, &img, 1.0f); // no-op, no crash
        _rwPalQuantTerm(&pq);
        CHECK(g_liveEntries.empty());
    }

    if (failures == 0)
        std::printf("test_pal_quant: all checks passed\n");
    return failures ? 1 : 0;
}
