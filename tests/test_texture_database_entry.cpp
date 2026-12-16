// Host tests for TextureDatabaseEntry (reversed, not
// device-verified). External symbols are stubbed here only:
// the unreversed RenderWare / TextureListingContainer symbols
// get strong stubs (overriding the weak inert ones in
// collision_stubs.cpp), while the already-reversed RQTexture
// base virtuals get weak stubs so the real RQTexture.cpp
// wins when linked into the full test suite. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions (the entry struct has no vtable).

#undef NDEBUG
#include "../source/game/Renderer/TextureDatabaseEntry.h"
#include "../source/game/Renderer/RQTexture.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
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
static RwRaster* g_nextRaster;
static RwTexture* g_nextTexture;
static const TextureListingContainer* g_createContainer;
static const TextureDatabaseEntry* g_createEntry;
static RwRaster* g_destroyedRaster;
static RwTexture* g_setRasterTexture;
static RwRaster* g_setRasterRaster;
static RwRaster* g_rasterFieldAtSetRaster;
static const char* g_setNameName;
static const char* g_pngFilename;
static void* g_fakeImage;
static int32 g_findType;
static int32 g_rasterCreateArgs[4];
static RwRaster* g_setFromImageRaster;
static void* g_setFromImageImage;
static void* g_destroyedImage;
static RwTexture* g_annihilated;
static int32 g_refCountAtAnnihilate;
static int g_anisoCalls;
static RQAnisoMode g_anisoMode;

int32 RasterExtOffset = 0x48; // right after RwRaster (0x48)

// ---- fake RQTexture (ext->tex) ------------------------------------
class FakeRQTexture : public RQTexture {
public:
    FakeRQTexture(uint32 w, uint32 h)
        : RQTexture(TF_RGBA_8888, w, h, false) {}
    void SetAniso(RQAnisoMode mode) override {
        g_anisoCalls++;
        g_anisoMode = mode;
        g_log += "aniso;";
    }
    void UploadMip(uint32, const void*) override {}
    void Select(uint32) override {}
};

// Weak stubs for the reversed RQTexture base (see header note).
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode,
                                              RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}

// ---- strong stubs for unreversed externals -------------------------
struct RwImage;

RwRaster* TextureListingContainer_CreateRaster(
    const TextureListingContainer* container,
    const TextureDatabaseEntry& entry)
    asm("_ZNK23TextureListingContainer12CreateRasterERK20"
        "TextureDatabaseEntry");
RwRaster* TextureListingContainer_CreateRaster(
    const TextureListingContainer* container,
    const TextureDatabaseEntry& entry) {
    g_log += "createRaster;";
    g_createContainer = container;
    g_createEntry = &entry;
    return g_nextRaster;
}

TextureListingContainer::~TextureListingContainer() {}

int32 RwRasterDestroy(RwRaster* raster) {
    g_log += "rasterDestroy;";
    g_destroyedRaster = raster;
    return 1;
}
RwTexture* RwTextureCreate(RwRaster* raster) {
    g_log += "textureCreate;";
    g_nextTexture->raster = raster;
    return g_nextTexture;
}
RwTexture* RwTextureSetName(RwTexture* texture, const char* name) {
    g_log += "setName;";
    g_setNameName = name;
    return texture;
}
RwTexture* RwTextureSetRaster(RwTexture* texture,
                              RwRaster* raster) {
    g_log += "setRaster;";
    g_setRasterTexture = texture;
    g_setRasterRaster = raster;
    g_rasterFieldAtSetRaster = texture->raster; // quirk: nulled first
    texture->raster = raster;
    return texture;
}
RwImage* RtPNGImageRead(const char* filename) {
    g_log += "pngRead;";
    g_pngFilename = filename;
    return (RwImage*)g_fakeImage;
}
int32 RwImageFindRasterFormat(RwImage*, int32 type, int32* width,
                              int32* height, int32* depth,
                              int32* flags) {
    g_log += "findFormat;";
    g_findType = type;
    *width = 64;
    *height = 32;
    *depth = 32;
    *flags = 0x1504;
    return 1;
}
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags) {
    g_log += "rasterCreate;";
    g_rasterCreateArgs[0] = width;
    g_rasterCreateArgs[1] = height;
    g_rasterCreateArgs[2] = depth;
    g_rasterCreateArgs[3] = flags;
    return g_nextRaster;
}
RwRaster* RwRasterSetFromImage(RwRaster* raster, RwImage* image) {
    g_log += "setFromImage;";
    g_setFromImageRaster = raster;
    g_setFromImageImage = image;
    return raster;
}
void RwImageDestroy(RwImage* image) {
    g_log += "imageDestroy;";
    g_destroyedImage = image;
}
void TextureAnnihilate(RwTexture* texture) {
    g_log += "annihilate;";
    g_annihilated = texture;
    g_refCountAtAnnihilate = texture->refCount; // quirk: already 0
}

// ---- helpers --------------------------------------------------------
static RwRaster* MakeRaster(uint16 privateFlags, RQTexture* tex) {
    uint8* raster = (uint8*)std::calloc(1, 0x48 + 16);
    *(uint16*)(raster + 0x40) = privateFlags;
    *(RQTexture**)(raster + RasterExtOffset) = tex;
    return (RwRaster*)raster;
}
static uint16 PrivateFlags(RwRaster* raster) {
    return *(uint16*)((uint8*)raster + 0x40);
}
static RwTexture* MakeTexture(RwRaster* raster, int32 refCount) {
    RwTexture* texture =
        (RwTexture*)std::calloc(1, sizeof(RwTexture));
    texture->raster = raster;
    texture->refCount = refCount;
    return texture;
}
static TextureDatabaseEntry MakeEntry() {
    TextureDatabaseEntry entry{};
    entry.name = "wheel";
    entry.nameHash = 0x12345678;
    entry.format = 3;
    entry.alphaFormat = 1;
    entry.streamMode = 2;
    entry.status = 0;
    entry.flags = 0;
    entry.category = 5;
    entry.detailTexture = 0;
    entry.detailTiling = 0;
    entry.width = 128;
    entry.height = 64;
    entry.instance = nullptr;
    return entry;
}
static void ResetLog() {
    g_log.clear();
    g_anisoCalls = 0;
}

int main() {
    // ---- layout --------------------------------------------------
    CHECK(sizeof(TextureDatabaseEntry) == 0x1F);

    // ---- operator== ----------------------------------------------
    {
        TextureDatabaseEntry a = MakeEntry();
        TextureDatabaseEntry b = MakeEntry();
        CHECK(TextureDatabaseEntry_Equal(&a, b));
        // Quirks: status, nameHash, category, detail fields and
        // the instance pointer are not compared.
        b.status = 5;
        b.nameHash = 0xDEADBEEF;
        b.category = 9;
        b.detailTexture = 3;
        b.detailTiling = 7;
        b.instance = (RwTexture*)(uintptr_t)0x1000;
        CHECK(TextureDatabaseEntry_Equal(&a, b));
        // Compared fields.
        b = MakeEntry();
        b.name = "wheel2";
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        b = MakeEntry();
        b.format = 4;
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        b = MakeEntry();
        b.alphaFormat = 2;
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        b = MakeEntry();
        b.streamMode = 1;
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        b = MakeEntry();
        b.flags = 0x40;
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        b = MakeEntry();
        b.width = 129;
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        b = MakeEntry();
        b.height = 63;
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
        // Affiliate: matchingName compared instead of instance.
        a.flags = 4;
        a.matchingName = "shared";
        b = MakeEntry();
        b.flags = 4;
        b.matchingName = "shared";
        CHECK(TextureDatabaseEntry_Equal(&a, b));
        b.matchingName = "other";
        CHECK(!TextureDatabaseEntry_Equal(&a, b));
    }

    // ---- LoadInstance: fresh instance, all flag mappings ---------
    {
        FakeRQTexture tex(128, 64);
        RwRaster* raster = MakeRaster(0x0001, &tex); // preset bit
        RwTexture* texture = MakeTexture(nullptr, 1);
        g_nextRaster = raster;
        g_nextTexture = texture;
        TextureDatabaseEntry entry = MakeEntry();
        entry.flags = 0x008 | 0x020 | 0x040 | 0x080 | 0x100 | 0x200;
        entry.detailTexture = 2;
        TextureListingContainer container{};
        ResetLog();
        RwTexture* result = entry.LoadInstance(container);
        CHECK(result == texture);
        CHECK(entry.instance == texture);
        CHECK(texture->raster == raster);
        CHECK(g_createContainer == &container);
        CHECK(g_createEntry == &entry);
        CHECK(g_setNameName == entry.name);
        // OR-only mapping, preset 0x0001 survives (quirk).
        CHECK(PrivateFlags(raster) ==
              (0x0001 | 0x80 | 0x40 | 0x20 | 0x10 | 0x200 | 0x400));
        CHECK(g_anisoCalls == 1);
        CHECK(g_anisoMode == AM_High);
        CHECK(g_log == "createRaster;textureCreate;setName;aniso;");
        std::free(raster);
        std::free(texture);
    }

    // ---- LoadInstance: detail bit needs detailTexture ------------
    {
        FakeRQTexture tex(8, 8);
        RwRaster* raster = MakeRaster(0, &tex);
        RwTexture* texture = MakeTexture(nullptr, 1);
        g_nextRaster = raster;
        g_nextTexture = texture;
        TextureDatabaseEntry entry = MakeEntry();
        entry.flags = 0x020;
        entry.detailTexture = 0;
        entry.detailTiling = 3; // tiling alone does not count
        TextureListingContainer container{};
        ResetLog();
        entry.LoadInstance(container);
        CHECK(PrivateFlags(raster) == 0);
        CHECK(g_anisoCalls == 0);
        std::free(raster);
        std::free(texture);
    }

    // ---- LoadInstance: reuse existing instance -------------------
    {
        FakeRQTexture tex(16, 16);
        RwRaster* oldRaster = MakeRaster(0, &tex);
        RwRaster* newRaster = MakeRaster(0, &tex);
        RwTexture* texture = MakeTexture(oldRaster, 4);
        g_nextRaster = newRaster;
        TextureDatabaseEntry entry = MakeEntry();
        entry.instance = texture;
        TextureListingContainer container{};
        ResetLog();
        RwTexture* result = entry.LoadInstance(container);
        CHECK(result == texture);
        CHECK(g_destroyedRaster == oldRaster);
        CHECK(g_setRasterTexture == texture);
        CHECK(g_setRasterRaster == newRaster);
        CHECK(g_rasterFieldAtSetRaster == nullptr); // nulled first
        CHECK(texture->raster == newRaster);
        // CreateRaster runs before the old raster is destroyed;
        // no textureCreate/setName on the reuse path.
        CHECK(g_log == "createRaster;rasterDestroy;setRaster;");
        std::free(oldRaster);
        std::free(newRaster);
        std::free(texture);
    }

    // ---- LoadPNG: fresh instance ---------------------------------
    {
        FakeRQTexture tex(64, 32);
        RwRaster* raster = MakeRaster(0xFFFF, &tex);
        RwTexture* texture = MakeTexture(nullptr, 1);
        g_nextRaster = raster;
        g_nextTexture = texture;
        g_fakeImage = std::calloc(1, 16);
        TextureDatabaseEntry entry = MakeEntry();
        entry.flags = 0x008 | 0x040; // must NOT map in LoadPNG
        ResetLog();
        RwTexture* result = entry.LoadPNG("tex/wheel.png");
        CHECK(result == texture);
        CHECK(entry.instance == texture);
        CHECK(std::strcmp(g_pngFilename, "tex/wheel.png") == 0);
        CHECK(g_findType == 4);
        CHECK(g_rasterCreateArgs[0] == 64);
        CHECK(g_rasterCreateArgs[1] == 32);
        CHECK(g_rasterCreateArgs[2] == 32);
        CHECK(g_rasterCreateArgs[3] == 0x1504);
        CHECK(g_setFromImageRaster == raster);
        CHECK(g_setFromImageImage == g_fakeImage);
        // Entry back-link at raster +0x38.
        CHECK(*(TextureDatabaseEntry**)((uint8*)raster + 0x38) ==
              &entry);
        CHECK(g_setNameName == entry.name);
        CHECK(g_destroyedImage == g_fakeImage);
        CHECK(PrivateFlags(raster) == 0xFFFF); // untouched (quirk)
        CHECK(g_anisoCalls == 0);
        CHECK(g_log == "pngRead;findFormat;rasterCreate;"
                       "setFromImage;textureCreate;setName;"
                       "imageDestroy;");
        std::free(raster);
        std::free(texture);
        std::free(g_fakeImage);
    }

    // ---- LoadPNG: reuse existing instance ------------------------
    {
        FakeRQTexture tex(64, 32);
        RwRaster* oldRaster = MakeRaster(0, &tex);
        RwRaster* newRaster = MakeRaster(0, &tex);
        RwTexture* texture = MakeTexture(oldRaster, 2);
        g_nextRaster = newRaster;
        g_fakeImage = std::calloc(1, 16);
        TextureDatabaseEntry entry = MakeEntry();
        entry.instance = texture;
        ResetLog();
        RwTexture* result = entry.LoadPNG("a.png");
        CHECK(result == texture);
        CHECK(g_destroyedRaster == oldRaster);
        CHECK(g_rasterFieldAtSetRaster == nullptr);
        CHECK(texture->raster == newRaster);
        CHECK(g_log == "pngRead;findFormat;rasterCreate;"
                       "setFromImage;rasterDestroy;setRaster;"
                       "imageDestroy;");
        std::free(oldRaster);
        std::free(newRaster);
        std::free(texture);
        std::free(g_fakeImage);
    }

    // ---- Delete ----------------------------------------------------
    {
        FakeRQTexture tex(128, 64);
        RwRaster* raster = MakeRaster(0, &tex);
        RwTexture* texture = MakeTexture(raster, 1);
        TextureDatabaseEntry entry = MakeEntry();
        entry.instance = texture;
        ResetLog();
        uint32 amt = TextureDatabaseEntry_Delete(&entry);
        CHECK(amt == 128u * 64u);
        CHECK(g_annihilated == texture);
        CHECK(g_refCountAtAnnihilate == 0); // zeroed first (quirk)
        CHECK(entry.instance == nullptr);
        std::free(raster);
        std::free(texture);
    }
    {
        // refCount != 1: returns 0, instance left in place.
        FakeRQTexture tex(10, 10);
        RwRaster* raster = MakeRaster(0, &tex);
        for (int32 refCount : {0, 2, -1}) {
            RwTexture* texture = MakeTexture(raster, refCount);
            TextureDatabaseEntry entry = MakeEntry();
            entry.instance = texture;
            ResetLog();
            g_annihilated = nullptr;
            CHECK(TextureDatabaseEntry_Delete(&entry) == 0);
            CHECK(entry.instance == texture);
            CHECK(g_annihilated == nullptr);
            CHECK(texture->refCount == refCount);
            std::free(texture);
        }
        std::free(raster);
    }

    if (failures == 0)
        std::printf("test_texture_database_entry: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
