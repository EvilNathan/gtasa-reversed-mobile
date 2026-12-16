// Host tests for TextureListingContainer (reversed, not
// device-verified). Stubs for already-reversed symbols
// (TextureListing, RQTexture) are weak and come first, so
// the real definitions win if linked; the not-yet-reversed
// RwRasterCreate / RasterExtOffset get strong stubs
// (overriding the weak inert ones in collision_stubs.cpp).
// No libc/libm/std::/new/delete/vtable/typeinfo stubs, and
// no vptr assertions (the container has no vtable).

#undef NDEBUG
#include "../source/game/Renderer/TextureListingContainer.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- recording state ---------------------------------------------
static std::string g_log;
static RQTextureFormat g_rqFormat;
static uint32 g_mipCount;
static uint32 g_mipSizes[8]; // by level, last repeats
static int g_mipSizeCalls;
static RQTexture* g_nextTex;
static RQTextureFormat g_createFormat;
static uint32 g_createW, g_createH;
static bool g_createMips;
static uint8* g_convertDst;
static uint8* g_convertSrc;
static uint32 g_convertW, g_convertH;
static RQTextureFormat g_convertFormat;
static RwRaster* g_nextRaster;
static int32 g_rasterArgs[4];

int32 RasterExtOffset = 0x48; // right after RwRaster (0x48)

// ---- fake RQTexture (ext->tex) ------------------------------------
static const uint8* g_uploadBase;
static uint32 g_uploadLevels[8];
static long g_uploadOffsets[8];
static int g_uploads;
static RQWrapMode g_wrapX, g_wrapY;
static RQMipMode g_mipMode;

class FakeRQTexture : public RQTexture {
public:
    FakeRQTexture()
        : RQTexture(TF_RGBA_8888, 0, 0, false) {}
    void SetWrap(RQWrapMode x, RQWrapMode y) override {
        g_log += "wrap;";
        g_wrapX = x;
        g_wrapY = y;
    }
    void SetMipMode(RQMipMode mode) override {
        g_log += "mipMode;";
        g_mipMode = mode;
    }
    void UploadMip(uint32 level, const void* data) override {
        g_log += "upload;";
        g_uploadLevels[g_uploads] = level;
        g_uploadOffsets[g_uploads] =
            (const uint8*)data - g_uploadBase;
        g_uploads++;
    }
    void Select(uint32) override {}
};

// ---- weak stubs: already reversed ---------------------------------
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode,
                                              RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}

__attribute__((weak)) RQTexture* RQTexture::Create(
    RQTextureFormat format, uint32 width, uint32 height,
    bool hasMips) {
    g_log += "texCreate;";
    g_createFormat = format;
    g_createW = width;
    g_createH = height;
    g_createMips = hasMips;
    return g_nextTex;
}

__attribute__((weak)) void RQTexture::ConvertToRaw32(
    uint8* dst, uint8* src, uint32 width, uint32 height,
    RQTextureFormat format) {
    g_log += "convert;";
    g_convertDst = dst;
    g_convertSrc = src;
    g_convertW = width;
    g_convertH = height;
    g_convertFormat = format;
}

__attribute__((weak)) RQTextureFormat TextureListing_GetRQFormat(
    const TextureListing* self)
    asm("_ZNK14TextureListing11GetRQFormatEv");
__attribute__((weak)) RQTextureFormat TextureListing_GetRQFormat(
    const TextureListing*) {
    g_log += "rqFormat;";
    return g_rqFormat;
}

__attribute__((weak)) uint32 TextureListing_GetMipCount(
    const TextureListing* self)
    asm("_ZNK14TextureListing11GetMipCountEv");
__attribute__((weak)) uint32 TextureListing_GetMipCount(
    const TextureListing*) {
    g_log += "mipCount;";
    return g_mipCount;
}

__attribute__((weak)) uint32 TextureListing_GetMipSize(
    const TextureListing* self, uint32 level)
    asm("_ZNK14TextureListing10GetMipSizeEj");
__attribute__((weak)) uint32 TextureListing_GetMipSize(
    const TextureListing*, uint32 level) {
    g_mipSizeCalls++;
    return g_mipSizes[level < 8 ? level : 7];
}

// ---- strong stubs: not yet reversed -------------------------------
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags) {
    g_log += "rasterCreate;";
    g_rasterArgs[0] = width;
    g_rasterArgs[1] = height;
    g_rasterArgs[2] = depth;
    g_rasterArgs[3] = flags;
    return g_nextRaster;
}

// ---- fixtures ------------------------------------------------------
static uint8 g_rasterBuf[0x48 + 0x28];
static FakeRQTexture g_fakeTex;
static uint8 g_data[4096];

static void Reset() {
    g_log.clear();
    std::memset(g_rasterBuf, 0xA5, sizeof(g_rasterBuf));
    g_nextRaster = (RwRaster*)g_rasterBuf;
    g_nextTex = &g_fakeTex;
    g_rqFormat = TF_DXT1;
    g_mipCount = 1;
    std::memset(g_mipSizes, 0, sizeof(g_mipSizes));
    g_mipSizeCalls = 0;
    g_uploads = 0;
    g_uploadBase = g_data;
    g_convertDst = g_convertSrc = nullptr;
}

static TextureListingContainer MakeContainer(uint16 w, uint16 h) {
    TextureListingContainer c{};
    c.listing.nameHash = 0x1234;
    c.listing.format = 0x83F0;
    c.listing.width = w;
    c.listing.height = h;
    c.listing.hasMipChain = 1;
    c.data = g_data;
    c.dataSize = sizeof(g_data);
    c.ownsData = false;
    return c;
}

static TextureDatabaseEntry MakeEntry(uint16 format,
                                      uint16 alphaFormat,
                                      uint16 flags, uint16 w,
                                      uint16 h) {
    TextureDatabaseEntry e{};
    e.format = format;
    e.alphaFormat = alphaFormat;
    e.flags = flags;
    e.width = w;
    e.height = h;
    return e;
}

static uint8* Ext() { return g_rasterBuf + RasterExtOffset; }

int main() {
    // ---- layout ------------------------------------------------
    CHECK(sizeof(TextureListingContainer) == 0x15);

    // ---- dtor: ownsData frees, fields nulled, quirk kept -------
    // Raw storage + placement new: inspecting / re-destroying
    // after an explicit dtor call would otherwise be UB.
    {
        alignas(8) uint8 buf[sizeof(TextureListingContainer)];
        TextureListingContainer* c =
            new (buf) TextureListingContainer{};
        c->data = std::malloc(16);
        c->dataSize = 16;
        c->ownsData = true;
        c->listing.width = 64;
        c->~TextureListingContainer();
        void* data;
        uint32 dataSize;
        std::memcpy(&data, buf + 8, sizeof(data));
        std::memcpy(&dataSize, buf + 0x10, sizeof(dataSize));
        CHECK(data == nullptr);
        CHECK(dataSize == 0);
        CHECK(buf[0x14] == 1); // ownsData NOT cleared (quirk)
        uint16 width;
        std::memcpy(&width, buf + 4, sizeof(width));
        CHECK(width == 64); // listing untouched
        // The state the quirk leaves behind is safe to destroy
        // again: ownsData set but data null -> free(nullptr).
        c = new (buf) TextureListingContainer{};
        c->ownsData = true;
        c->~TextureListingContainer();
    }
    {
        // Not owned: pointer dropped without freeing.
        alignas(8) uint8 buf[sizeof(TextureListingContainer)];
        TextureListingContainer* c =
            new (buf) TextureListingContainer{};
        c->data = g_data;
        c->dataSize = 5;
        c->ownsData = false;
        c->~TextureListingContainer();
        void* data;
        std::memcpy(&data, buf + 8, sizeof(data));
        CHECK(data == nullptr);
        CHECK(buf[0x14] == 0);
    }

    // ---- CreateRaster: plain, no alpha, 1 mip, POT -------------
    {
        Reset();
        g_mipSizes[0] = 100;
        g_mipSizes[1] = 25;
        TextureListingContainer c = MakeContainer(64, 32);
        // Entry size deliberately differs from listing size.
        TextureDatabaseEntry e = MakeEntry(1, 0, 0, 128, 16);
        RwRaster* r =
            TextureListingContainer_CreateRaster(&c, e);
        CHECK(r == g_nextRaster);
        CHECK(g_rasterArgs[0] == 128 && g_rasterArgs[1] == 16);
        CHECK(g_rasterArgs[2] == 0x20);
        CHECK(g_rasterArgs[3] == 0x604);
        CHECK(Ext()[0x18] == 1); // dxtFormat, no alpha
        CHECK(Ext()[0x19] == 0); // cube
        CHECK(Ext()[0x1A] == 0); // alpha
        CHECK(*(RQTexture**)Ext() == &g_fakeTex);
        CHECK(g_createFormat == TF_DXT1);
        CHECK(g_createW == 64 && g_createH == 32);
        CHECK(!g_createMips);
        CHECK(g_wrapX == WM_Repeat && g_wrapY == WM_Repeat);
        CHECK(g_uploads == 1);
        CHECK(g_uploadLevels[0] == 0);
        CHECK(g_uploadOffsets[0] == 0);
        CHECK(g_mipMode == MM_None);
        CHECK(*(TextureDatabaseEntry**)(g_rasterBuf + 0x38) ==
              &e);
        // cpPixels untouched (0xA5 fill) outside format 7.
        CHECK(g_nextRaster->cpPixels ==
              (uint8*)(uintptr_t)0xA5A5A5A5A5A5A5A5ULL);
        CHECK(g_log ==
              "rasterCreate;rqFormat;mipCount;texCreate;wrap;"
              "upload;mipMode;");
    }

    // ---- alpha: flags 0x504, dxtFormat 5, alpha byte 1 ---------
    {
        Reset();
        TextureListingContainer c = MakeContainer(64, 64);
        TextureDatabaseEntry e = MakeEntry(1, 3, 0, 64, 64);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_rasterArgs[3] == 0x504);
        CHECK(Ext()[0x18] == 5);
        CHECK(Ext()[0x1A] == 1);
    }

    // ---- entry.flags bit 0 -> raster flags bit 15 --------------
    {
        Reset();
        TextureListingContainer c = MakeContainer(64, 64);
        TextureDatabaseEntry e = MakeEntry(1, 0, 0xFFFF, 64, 64);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_rasterArgs[3] == (0x604 | 0x8000));
        e = MakeEntry(1, 0, 0xFFFE, 64, 64);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_rasterArgs[3] == 0x604);
    }

    // ---- non-POT clamps; 0 counts as POT (quirk) ---------------
    {
        Reset();
        TextureListingContainer c = MakeContainer(48, 32);
        TextureDatabaseEntry e = MakeEntry(1, 0, 0, 48, 32);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_wrapX == WM_Clamp && g_wrapY == WM_Clamp);
        c = MakeContainer(64, 48);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_wrapX == WM_Clamp);
        c = MakeContainer(0, 0);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_wrapX == WM_Repeat && g_wrapY == WM_Repeat);
    }

    // ---- mip chain: pointer advances only on shrink ------------
    {
        Reset();
        g_mipCount = 4;
        // Sizes: 100, 100 (equal: no advance), 50, 10, then 10.
        g_mipSizes[0] = 100;
        g_mipSizes[1] = 100;
        g_mipSizes[2] = 50;
        g_mipSizes[3] = 10;
        g_mipSizes[4] = 10;
        TextureListingContainer c = MakeContainer(64, 64);
        TextureDatabaseEntry e = MakeEntry(1, 0, 0, 64, 64);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_createMips);
        CHECK(g_uploads == 4);
        CHECK(g_uploadOffsets[0] == 0);
        CHECK(g_uploadOffsets[1] == 0);   // 100 !> 100
        CHECK(g_uploadOffsets[2] == 100); // 100 > 50
        CHECK(g_uploadOffsets[3] == 150); // 50 > 10
        CHECK(g_mipMode == MM_LinearLinear);
        // Per level: size + next, plus a recompute on advance.
        CHECK(g_mipSizeCalls == 4 * 2 + 2);
    }

    // ---- format 7: cpPixels malloc + convert, mips from data ---
    {
        Reset();
        g_mipCount = 2;
        g_mipSizes[0] = 64;
        g_mipSizes[1] = 16;
        g_mipSizes[2] = 4;
        // Pre-existing privateFlags bits are kept (OR only).
        *(uint16*)(g_rasterBuf + 0x40) = 0x0002;
        TextureListingContainer c = MakeContainer(8, 4);
        TextureDatabaseEntry e = MakeEntry(7, 0, 0, 8, 4);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(g_rasterArgs[3] == 0x504); // format 7, no alpha
        CHECK(Ext()[0x18] == 1);
        CHECK(g_nextRaster->cpPixels != nullptr);
        CHECK(g_convertDst == g_nextRaster->cpPixels);
        CHECK(g_convertSrc == g_data);
        CHECK(g_convertW == 8 && g_convertH == 4);
        CHECK(g_convertFormat == TF_DXT1);
        CHECK(*(uint16*)(g_rasterBuf + 0x40) == 0x0102);
        CHECK(g_uploadOffsets[0] == 0);
        CHECK(g_uploadOffsets[1] == 64);
        std::free(g_nextRaster->cpPixels);
        CHECK(g_log ==
              "rasterCreate;rqFormat;mipCount;texCreate;wrap;"
              "convert;upload;upload;mipMode;");
    }

    // ---- mipCount 0: no uploads, LinearLinear (quirk) ----------
    {
        Reset();
        g_mipCount = 0;
        TextureListingContainer c = MakeContainer(64, 64);
        TextureDatabaseEntry e = MakeEntry(1, 0, 0, 64, 64);
        TextureListingContainer_CreateRaster(&c, e);
        CHECK(!g_createMips); // 0 > 1 is false
        CHECK(g_uploads == 0);
        CHECK(g_mipMode == MM_LinearLinear);
    }

    if (failures == 0)
        std::printf(
            "test_texture_listing_container: all checks passed\n");
    return failures ? 1 : 0;
}
