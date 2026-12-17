// Host tests for BaStdOGl (bastdogl.cpp). No device, no
// game process. The 27 already-reversed standard functions
// get weak stubs up front so this TU links standalone; the
// strong definitions in their own TUs win when linked into
// the library. Stub bodies return distinct constants so
// -O2/-O3 identical-code folding cannot merge their
// addresses; the checks compare function pointers only and
// never call a stub.
#include <cstdio>

#include "../source/game/Renderer/BaStdOGl.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) RwBool _rwOpenGLCameraBeginUpdate(void*, void*, int32) { return 100; }
__attribute__((weak)) RwBool _rwOpenGLCameraEndUpdate(void*, void*, int32) { return 101; }
__attribute__((weak)) RwBool _rwOpenGLCameraClear(void*, void*, int32) { return 102; }
__attribute__((weak)) RwBool _rwOpenGLRasterShowRaster(void*, void*, int32) { return 103; }
__attribute__((weak)) RwBool _rwOpenGLRGBToPixel(void*, void*, int32) { return 104; }
__attribute__((weak)) RwBool _rwOpenGLPixelToRGB(void*, void*, int32) { return 105; }
__attribute__((weak)) RwBool _rwOpenGLRasterSetImage(void*, void*, int32) { return 106; }
__attribute__((weak)) RwBool _rwOpenGLImageSetRaster(void*, void*, int32) { return 107; }
__attribute__((weak)) RwBool _rwOpenGLRasterDestroy(void*, void*, int32) { return 108; }
__attribute__((weak)) RwBool _rwOpenGLRasterCreate(void*, void*, int32) { return 109; }
__attribute__((weak)) RwBool _rwOpenGLImageFindRasterFormat(void*, void*, int32) { return 110; }
__attribute__((weak)) RwBool _rwOpenGLTextureSetRaster(void*, void*, int32) { return 111; }
__attribute__((weak)) RwBool _rwOpenGLRasterLock(void*, void*, int32) { return 112; }
__attribute__((weak)) RwBool _rwOpenGLRasterUnlock(void*, void*, int32) { return 113; }
__attribute__((weak)) RwBool _rwOpenGLRasterLockPalette(void*, void*, int32) { return 114; }
__attribute__((weak)) RwBool _rwOpenGLRasterUnlockPalette(void*, void*, int32) { return 115; }
__attribute__((weak)) RwBool _rwOpenGLRasterClear(void*, void*, int32) { return 116; }
__attribute__((weak)) RwBool _rwOpenGLRasterClearRect(void*, void*, int32) { return 117; }
__attribute__((weak)) RwBool _rwOpenGLRasterRender(void*, void*, int32) { return 118; }
__attribute__((weak)) RwBool _rwOpenGLRasterRenderScaled(void*, void*, int32) { return 119; }
__attribute__((weak)) RwBool _rwOpenGLRasterRenderFast(void*, void*, int32) { return 120; }
__attribute__((weak)) RwBool _rwOpenGLSetRasterContext(void*, void*, int32) { return 121; }
__attribute__((weak)) RwBool _rwOpenGLRasterSubRaster(void*, void*, int32) { return 122; }
__attribute__((weak)) RwBool _rwOpenGLNativeTextureGetSize(void*, void*, int32) { return 123; }
__attribute__((weak)) RwBool _rwOpenGLNativeTextureWrite(void*, void*, int32) { return 124; }
__attribute__((weak)) RwBool _rwOpenGLNativeTextureRead(void*, void*, int32) { return 125; }
__attribute__((weak)) RwBool _rwOpenGLRasterGetMipLevels(void*, void*, int32) { return 126; }

static RwBool Sentinel(void*, void*, int32) { return -1; }

int main() {
    // Layout pinned by VALIDATE_* in the header; restated so
    // a silent header edit fails here too.
    CHECK(sizeof(RwStandard) == 0x10);

    // OpenGLNullStandard ignores everything, returns 0.
    int dummy = 0;
    CHECK(OpenGLNullStandard(nullptr, nullptr, 0) == 0);
    CHECK(OpenGLNullStandard(&dummy, &dummy, -7) == 0);
    CHECK(OpenGLNullStandard(&dummy, nullptr, 29) == 0);

    // Full install, numStandards = 29 (RwGlobals::stdFunc).
    // Prefilled with a sentinel: every slot must be written.
    RwStandardFunc stds[32];
    for (auto& f : stds)
        f = Sentinel;
    _rwOpenGLSetStandards(stds, 29);
    const RwStandardFunc want[29] = {
        OpenGLNullStandard,              // 0: no table entry
        _rwOpenGLCameraBeginUpdate,      // 1
        _rwOpenGLRGBToPixel,             // 2
        _rwOpenGLPixelToRGB,             // 3
        _rwOpenGLRasterCreate,           // 4
        _rwOpenGLRasterDestroy,          // 5
        _rwOpenGLImageSetRaster,         // 6
        _rwOpenGLRasterSetImage,         // 7
        _rwOpenGLTextureSetRaster,       // 8
        _rwOpenGLImageFindRasterFormat,  // 9
        _rwOpenGLCameraEndUpdate,        // 10
        _rwOpenGLSetRasterContext,       // 11
        _rwOpenGLRasterSubRaster,        // 12
        _rwOpenGLRasterClearRect,        // 13
        _rwOpenGLRasterClear,            // 14
        _rwOpenGLRasterLock,             // 15
        _rwOpenGLRasterUnlock,           // 16
        _rwOpenGLRasterRender,           // 17
        _rwOpenGLRasterRenderScaled,     // 18
        _rwOpenGLRasterRenderFast,       // 19
        _rwOpenGLRasterShowRaster,       // 20
        _rwOpenGLCameraClear,            // 21
        OpenGLNullStandard,              // 22: no table entry
        _rwOpenGLRasterLockPalette,      // 23
        _rwOpenGLRasterUnlockPalette,    // 24
        _rwOpenGLNativeTextureGetSize,   // 25
        _rwOpenGLNativeTextureRead,      // 26
        _rwOpenGLNativeTextureWrite,     // 27
        _rwOpenGLRasterGetMipLevels,     // 28
    };
    for (int i = 0; i < 29; ++i)
        CHECK(stds[i] == want[i]);
    // Nothing past numStandards is touched.
    CHECK(stds[29] == Sentinel && stds[30] == Sentinel &&
          stds[31] == Sentinel);
    // The two uninstalled slots really are the null standard.
    CHECK(stds[0](&dummy, &dummy, 1) == 0);
    CHECK(stds[22](nullptr, nullptr, 0) == 0);

    // Re-running overwrites a customised slot (fill first).
    stds[1] = Sentinel;
    stds[0] = Sentinel;
    _rwOpenGLSetStandards(stds, 29);
    CHECK(stds[1] == _rwOpenGLCameraBeginUpdate);
    CHECK(stds[0] == OpenGLNullStandard);

    // Truncated install: only indices < numStandards land,
    // the rest of the buffer keeps its previous contents.
    for (auto& f : stds)
        f = Sentinel;
    _rwOpenGLSetStandards(stds, 5);
    CHECK(stds[0] == OpenGLNullStandard);
    CHECK(stds[1] == _rwOpenGLCameraBeginUpdate);
    CHECK(stds[2] == _rwOpenGLRGBToPixel);
    CHECK(stds[3] == _rwOpenGLPixelToRGB);
    CHECK(stds[4] == _rwOpenGLRasterCreate);
    for (int i = 5; i < 32; ++i)
        CHECK(stds[i] == Sentinel);

    // numStandards = 1: slot 0 alone, still the null fill
    // (no table entry has index 0).
    for (auto& f : stds)
        f = Sentinel;
    _rwOpenGLSetStandards(stds, 1);
    CHECK(stds[0] == OpenGLNullStandard);
    CHECK(stds[1] == Sentinel);

    // numStandards <= 0 writes nothing at all, and a null
    // standards pointer is safe (no store is reached).
    for (auto& f : stds)
        f = Sentinel;
    _rwOpenGLSetStandards(stds, 0);
    _rwOpenGLSetStandards(stds, -7);
    for (auto& f : stds)
        CHECK(f == Sentinel);
    _rwOpenGLSetStandards(nullptr, 0);
    _rwOpenGLSetStandards(nullptr, -7);

    // No upper clamp: slots past 28 keep the null fill.
    for (auto& f : stds)
        f = Sentinel;
    _rwOpenGLSetStandards(stds, 32);
    for (int i = 0; i < 29; ++i)
        CHECK(stds[i] == want[i]);
    CHECK(stds[29] == OpenGLNullStandard);
    CHECK(stds[30] == OpenGLNullStandard);
    CHECK(stds[31] == OpenGLNullStandard);

    if (failures == 0)
        std::printf("test_ba_std_ogl: all checks passed\n");
    return failures ? 1 : 0;
}
