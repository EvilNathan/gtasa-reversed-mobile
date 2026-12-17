// Host tests for RtTileRd (rttilerd.cpp). No device, no game
// process. All externals used by RtTileRd.cpp are faked here
// with strong definitions; no libc/libm/std::/new/delete
// stubs (the fakes themselves may use them).
#undef NDEBUG
#include "../source/game/Renderer/RtTileRd.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fakes --------------------------------------------------------
struct RwStream {
    std::vector<uint8> out;
    int closes = 0;
};
struct RwMatrixTag {
    float m[16];
};
struct RwMatrixTolerance {
    float v[4];
};

static std::vector<std::string> g_log;
static RwCamera* g_tileCamera = nullptr;
static RwFrame* g_frame = nullptr;
static RwStream* g_stream = nullptr;
static float g_ltm[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                          0, 0, 1, 0, 10, 20, 30, 0};
static int g_cameraCreates = 0, g_cameraDestroys = 0;
static int g_frameCreates = 0, g_frameDestroys = 0;
static int g_rasterCreates = 0, g_rasterDestroys = 0;
static int g_imageCreates = 0, g_imageDestroys = 0;
static int g_mallocs = 0, g_frees = 0;
static size_t g_mallocSize = 0;
static bool g_failSubFrame = false, g_failImage = false;
static bool g_failAllocPixels = false, g_failFrame = false;
static bool g_failStream = false;
static int g_lastRenderX = -1, g_lastRenderY = -1;
static float g_near = 0, g_far = 0;
static int32 g_projection = -1;
static RwV2d g_tileViewWindow{0, 0};

static void* FakeMalloc(int64 size) {
    ++g_mallocs;
    g_mallocSize = static_cast<size_t>(size);
    return std::malloc(static_cast<size_t>(size));
}
static void FakeFree(void* p) {
    ++g_frees;
    std::free(p);
}
static void* g_engineTable[0x260 / 8] = {};
extern "C" {
void* RwEngineInstance = g_engineTable;
}

RwCamera* RwCameraCreate() {
    ++g_cameraCreates;
    g_tileCamera = new RwCamera{};
    return g_tileCamera;
}
RwBool RwCameraDestroy(RwCamera* camera) {
    ++g_cameraDestroys;
    delete camera;
    return 1;
}
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float v) {
    g_near = v;
    camera->nearPlane = v;
    return camera;
}
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float v) {
    g_far = v;
    camera->farPlane = v;
    return camera;
}
RwCamera* RwCameraSetProjection(RwCamera* camera,
                                RwCameraProjection p) {
    g_projection = p;
    camera->projectionType = p;
    return camera;
}
RwCamera* RwCameraSetViewWindow(RwCamera* camera,
                                const RwV2d* vw) {
    g_tileViewWindow = *vw;
    camera->viewWindow[0] = vw->x;
    camera->viewWindow[1] = vw->y;
    return camera;
}
RwCamera* RwCameraSetViewOffset(RwCamera* camera,
                                const RwV2d* vo) {
    camera->viewOffset[0] = vo->x;
    camera->viewOffset[1] = vo->y;
    return camera;
}
RwRaster* RwRasterCreate(int32 w, int32 h, int32, int32 flags) {
    ++g_rasterCreates;
    g_log.push_back("rasterCreate flags=" +
                    std::to_string(flags));
    if (g_failSubFrame && flags == 2)
        return nullptr;
    RwRaster* r = new RwRaster{};
    r->width = w;
    r->height = h;
    return r;
}
RwRaster* RwRasterSubRaster(RwRaster* raster, RwRaster* parent,
                            RwRect* rect) {
    g_log.push_back("subRaster");
    raster->parent = parent;
    raster->width = rect->w;
    raster->height = rect->h;
    return raster;
}
int32 RwRasterDestroy(RwRaster* raster) {
    ++g_rasterDestroys;
    delete raster;
    return 1;
}
RwImage* RwImageCreate(int32 w, int32 h, int32 depth) {
    ++g_imageCreates;
    if (g_failImage)
        return nullptr;
    RwImage* im = new RwImage{};
    im->width = w;
    im->height = h;
    im->depth = depth;
    return im;
}
RwImage* RwImageAllocatePixels(RwImage* image) {
    if (g_failAllocPixels)
        return nullptr;
    image->stride = image->width * 4;
    image->cpPixels =
        new uint8[image->stride * image->height]();
    return image;
}
int32 RwImageDestroy(RwImage* image) {
    ++g_imageDestroys;
    delete[] image->cpPixels;
    delete image;
    return 1;
}
RwImage* RwImageSetFromRaster(RwImage* image, RwRaster*) {
    // Pixel (col,row) = RGBA(col, row, last rendered tile, 255);
    // a skipped tile therefore re-archives the previous tile.
    for (int32 row = 0; row < image->height; ++row)
        for (int32 col = 0; col < image->width; ++col) {
            uint8* p = image->cpPixels + row * image->stride +
                       col * 4;
            p[0] = static_cast<uint8>(col);
            p[1] = static_cast<uint8>(row);
            p[2] = static_cast<uint8>(g_lastRenderX +
                                      g_lastRenderY * 16);
            p[3] = 255;
        }
    return image;
}
RwFrame* RwFrameCreate() {
    ++g_frameCreates;
    if (g_failFrame)
        return nullptr;
    return new RwFrame{};
}
int32 RwFrameDestroy(RwFrame* frame) {
    ++g_frameDestroys;
    delete frame;
    return 1;
}
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(g_ltm);
}
RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    g_log.push_back("updateObjects");
    return frame;
}
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m,
                              const RwMatrixTolerance*) {
    g_log.push_back("optimize");
    return m;
}
void _rwObjectHasFrameSetFrame(void*, RwFrame* frame) {
    g_frame = frame;
}
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType access,
                       const void* data) {
    g_log.push_back("streamOpen " + std::to_string(type) + "/" +
                    std::to_string(access) + " " +
                    static_cast<const char*>(data));
    if (g_failStream)
        return nullptr;
    g_stream = new RwStream{};
    return g_stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    const uint8* p = static_cast<const uint8*>(buffer);
    stream->out.insert(stream->out.end(), p, p + length);
    return stream;
}
int32 RwStreamClose(RwStream* stream, void*) {
    ++stream->closes;
    return 1;
}

// ---- callbacks under test -----------------------------------------
struct TileSeen {
    int32 x, y;
    float viewOffsetX, viewOffsetY;
    float posX, posY, posZ;
    void* data;
};
static std::vector<TileSeen> g_renders, g_archives;
static int g_renderFailAt = -1, g_archiveFailAt = -1;

static RwCamera* RenderCB(RwCamera* camera, int32 x, int32 y,
                          void* data) {
    g_lastRenderX = x;
    g_lastRenderY = y;
    const float* pos = reinterpret_cast<const float*>(
        reinterpret_cast<const char*>(g_frame) + 0x50);
    g_renders.push_back({x, y, camera->viewOffset[0],
                         camera->viewOffset[1], pos[0], pos[1],
                         pos[2], data});
    if (static_cast<int>(g_renders.size()) - 1 == g_renderFailAt)
        return nullptr;
    return camera;
}
static RwImage* ArchiveCB(RwImage* image, int32 x, int32 y,
                          void* data) {
    g_archives.push_back({x, y, 0, 0, 0, 0, 0, data});
    if (static_cast<int>(g_archives.size()) - 1 ==
        g_archiveFailAt)
        return nullptr;
    return image;
}

static void Reset() {
    g_log.clear();
    g_renders.clear();
    g_archives.clear();
    g_tileCamera = nullptr;
    g_frame = nullptr;
    if (g_stream) {
        delete g_stream;
        g_stream = nullptr;
    }
    g_cameraCreates = g_cameraDestroys = 0;
    g_frameCreates = g_frameDestroys = 0;
    g_rasterCreates = g_rasterDestroys = 0;
    g_imageCreates = g_imageDestroys = 0;
    g_mallocs = g_frees = 0;
    g_mallocSize = 0;
    g_failSubFrame = g_failImage = g_failAllocPixels = false;
    g_failFrame = g_failStream = false;
    g_lastRenderX = g_lastRenderY = -1;
    g_renderFailAt = g_archiveFailAt = -1;
    g_engineTable[0x248 / 8] =
        reinterpret_cast<void*>(&FakeMalloc);
    g_engineTable[0x250 / 8] =
        reinterpret_cast<void*>(&FakeFree);
}

static RwCamera MakeCamera(RwRaster* fb, RwRaster* zb,
                           RwFrame* parent) {
    RwCamera cam{};
    cam.projectionType = 1;
    cam.frameBuffer = fb;
    cam.zBuffer = zb;
    cam.viewWindow[0] = 2.0f;
    cam.viewWindow[1] = 1.0f;
    cam.viewOffset[0] = 0.5f;
    cam.viewOffset[1] = -0.5f;
    cam.nearPlane = 0.25f;
    cam.farPlane = 100.0f;
    cam.object.object.parent = parent;
    return cam;
}

int main() {
    RwRaster fb{}, zb{};
    fb.width = 4;
    fb.height = 2;
    RwFrame parent{};
    int sentinel = 0;

    // Validation: nothing allocated.
    Reset();
    RwCamera cam = MakeCamera(&fb, &zb, &parent);
    CHECK(RtTileRender(&cam, 2, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr); // width<tileW
    CHECK(RtTileRender(&cam, 0, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(RtTileRender(&cam, 8, 0, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(RtTileRender(&cam, 8, 4, 0, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(RtTileRender(&cam, 8, 4, 4, 0, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(RtTileRender(nullptr, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(RtTileRender(&cam, 8, 2, 4, 4, RenderCB, ArchiveCB,
                       &sentinel) == nullptr); // height<tileH
    CHECK(RtTileRender(&cam, 9, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr); // width%tileW
    CHECK(RtTileRender(&cam, 8, 5, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr); // height%tileH
    CHECK(g_cameraCreates == 0);

    // Happy path, custom archive, 2x2 tiles.
    Reset();
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == &cam);
    CHECK(g_renders.size() == 4 && g_archives.size() == 4);
    const int32 expectXY[4][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}};
    for (int i = 0; i < 4; ++i) {
        CHECK(g_renders[i].x == expectXY[i][0] &&
              g_renders[i].y == expectXY[i][1]);
        CHECK(g_archives[i].x == expectXY[i][0] &&
              g_archives[i].y == expectXY[i][1]);
        CHECK(g_renders[i].data == &sentinel &&
              g_archives[i].data == &sentinel);
    }
    CHECK(g_near == 0.25f && g_far == 100.0f &&
          g_projection == 1);
    CHECK(g_tileViewWindow.x == 1.0f &&
          g_tileViewWindow.y == 0.5f);
    // offsetX = 1, -1; offsetY = 0.5, 1.5 (TERAMATI stepping).
    CHECK(g_renders[0].posX == 11.0f &&
          g_renders[0].posY == 19.5f &&
          g_renders[0].posZ == 30.0f);
    CHECK(g_renders[1].posX == 9.0f &&
          g_renders[3].posY == 18.5f);
    CHECK(g_renders[0].viewOffsetX == 1.5f &&
          g_renders[0].viewOffsetY == 0.0f);
    CHECK(g_renders[3].viewOffsetX == -0.5f &&
          g_renders[3].viewOffsetY == 1.0f);
    CHECK(g_cameraDestroys == 1 && g_frameDestroys == 1 &&
          g_rasterDestroys == 2 && g_imageDestroys == 1);
    CHECK(g_mallocs == 0 && g_stream == nullptr);

    // Aspect skip: second tile archived but not rendered.
    Reset();
    cam.viewWindow[0] = 1.0f;
    cam.viewWindow[1] = 1.0f;
    CHECK(RtTileRender(&cam, 8, 2, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == &cam);
    CHECK(g_renders.size() == 1 && g_archives.size() == 2);
    cam.viewWindow[0] = 2.0f;
    cam.viewWindow[1] = 1.0f;

    // Render/archive failure tears everything down.
    Reset();
    g_renderFailAt = 1;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_renders.size() == 2 && g_archives.size() == 1);
    CHECK(g_cameraDestroys == 1 && g_frameDestroys == 1 &&
          g_rasterDestroys == 2 && g_imageDestroys == 1);
    Reset();
    g_archiveFailAt = 0;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_renders.size() == 1 && g_archives.size() == 1);
    CHECK(g_cameraDestroys == 1 && g_imageDestroys == 1);

    // Frame buffer smaller than a tile: only tile camera dies.
    Reset();
    fb.width = 3;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_cameraDestroys == 1 && g_rasterCreates == 0);
    fb.width = 4;

    // Sub-frame create failure still creates+destroys z raster.
    Reset();
    g_failSubFrame = true;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_rasterCreates == 2 && g_rasterDestroys == 1 &&
          g_cameraDestroys == 1 && g_imageCreates == 0);

    // Image / pixels / frame failures.
    Reset();
    g_failImage = true;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_rasterDestroys == 2 && g_imageDestroys == 0 &&
          g_cameraDestroys == 1);
    Reset();
    g_failAllocPixels = true;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_imageDestroys == 1 && g_frameCreates == 0);
    Reset();
    g_failFrame = true;
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB, ArchiveCB,
                       &sentinel) == nullptr);
    CHECK(g_imageDestroys == 1 && g_frameDestroys == 0 &&
          g_rasterDestroys == 2);

    // Default archive end to end: 4x2, tiles 2x2.
    Reset();
    cam.projectionType = 2;
    fb.width = 2;
    CHECK(RtTileRender(&cam, 4, 2, 2, 2, RenderCB,
                       RtTileDefaultArchive,
                       const_cast<char*>("out.ras")) == &cam);
    bool sawOpen = false;
    for (const auto& s : g_log)
        if (s == "streamOpen 2/2 out.ras")
            sawOpen = true;
    CHECK(sawOpen);
    CHECK(g_mallocs == 1 && g_frees == 1 && g_mallocSize == 24);
    CHECK(g_stream && g_stream->closes == 1);
    CHECK(g_stream && g_stream->out.size() == 32 + 24);
    if (g_stream && g_stream->out.size() == 56) {
        const uint8* h = g_stream->out.data();
        CHECK(h[0] == 0x59 && h[1] == 0xA6 && h[2] == 0x6A &&
              h[3] == 0x95);
        CHECK(h[7] == 4 && h[11] == 2 && h[15] == 24);
        CHECK(h[19] == 24 && h[23] == 1 && h[27] == 1 &&
              h[31] == 0);
        // Band: BGR, tile0 (B=0) then tile1 (B=1) per row.
        const uint8* band = h + 32;
        CHECK(band[0] == 0 && band[1] == 0 && band[2] == 0);
        CHECK(band[3] == 0 && band[4] == 0 && band[5] == 1);
        CHECK(band[6] == 1 && band[7] == 0 && band[8] == 0);
        CHECK(band[12] == 0 && band[13] == 1 && band[14] == 0);
        CHECK(band[18] == 1 && band[19] == 1 && band[20] == 0);
        CHECK(band[21] == 1 && band[22] == 1 && band[23] == 1);
    }
    cam.projectionType = 1;
    fb.width = 4;

    // Default archive with null data: no stream, still renders.
    Reset();
    CHECK(RtTileRender(&cam, 8, 4, 4, 2, RenderCB,
                       RtTileDefaultArchive, nullptr) == &cam);
    CHECK(g_stream == nullptr && g_renders.size() == 4);

    // Odd width: header length pads rows, band does not.
    Reset();
    fb.width = 3;
    CHECK(RtTileRender(&cam, 3, 2, 3, 2, RenderCB,
                       RtTileDefaultArchive,
                       const_cast<char*>("odd.ras")) == &cam);
    CHECK(g_stream && g_stream->out.size() == 32 + 18);
    if (g_stream && g_stream->out.size() == 50)
        CHECK(g_stream->out[19] == 20); // ((3*3+1)&~1)*2
    fb.width = 4;

    // RtTileDefaultArchive direct: null data, crop, flush.
    Reset();
    RwImage image{};
    image.width = 2;
    image.height = 2;
    image.stride = 8;
    uint8 pixels[16] = {10, 11, 12, 255, 20, 21, 22, 255,
                        30, 31, 32, 255, 40, 41, 42, 255};
    image.cpPixels = pixels;
    CHECK(RtTileDefaultArchive(&image, 0, 0, nullptr) == &image);

    RwStream stream{};
    uint8 band[24] = {};
    RtTileArchiveData archive{};
    archive.aspectCrop = 1;
    archive.stream = &stream;
    archive.width = 4;
    archive.height = 2;
    archive.tileWidth = 2;
    archive.tileHeight = 2;
    archive.tilesX = 2;
    archive.tilesY = 1;
    archive.bufferSize = 24;
    archive.aspectWidth = 2;  // x=1: col0 kept, col1 copied+stop
    archive.aspectHeight = 0; // y=1: stops after first row
    archive.buffer = band;
    CHECK(RtTileDefaultArchive(&image, 0, 0, &archive) ==
          &image);
    CHECK(stream.out.empty()); // not last column yet
    CHECK(band[0] == 12 && band[1] == 11 && band[2] == 10);
    CHECK(band[12] == 32 && band[13] == 31 && band[14] == 30);
    CHECK(RtTileDefaultArchive(&image, 1, 1, &archive) ==
          &image);
    CHECK(stream.out.size() == 24); // flushed on last column
    if (stream.out.size() == 24) {
        CHECK(stream.out[6] == 12 && stream.out[9] == 22);
        // Second band row untouched by the y=1 crop stop:
        // only tile (0,0)'s second row is there.
        CHECK(stream.out[18] == 0 && stream.out[21] == 0);
    }
    bool zeroed = true;
    for (uint8 b : band)
        zeroed = zeroed && b == 0;
    CHECK(zeroed);

    if (failures == 0)
        std::printf("test_rt_tile_rd: all checks passed\n");
    return failures ? 1 : 0;
}
