#include "BaStdOGl.h"

#include "BaConvGl.h"      // ImageSetRaster / RasterSetImage /
                           // RGBToPixel / PixelToRGB /
                           // ImageFindRasterFormat (canonical)
#include "BaNativeTexGl.h" // NativeTextureGetSize/Write/Read
                           // (canonical)
#include "BaSpriteGl.h"    // RasterRender{,Scaled,Fast} /
                           // RasterClear{,Rect} /
                           // SetRasterContext (canonical)
#include "BaWinEs2.h"      // RasterShowRaster + BaIntoGl.h
                           // (CameraBegin/EndUpdate, CameraClear,
                           // Raster{Create,Destroy,Lock,Unlock,
                           // LockPalette,UnlockPalette,SubRaster,
                           // GetMipLevels}, TextureSetRaster)

// bastdogl.cpp — see BaStdOGl.h. Table contents, call order
// and bounds TERAMATI from the disassembly/DWARF/relocations
// of the locked target. Status: reversed, NOT yet verified
// on device.

// :23, 0x821F20 (0x1B0 bytes). Order and indices exactly as
// stored; fpStandard targets TERAMATI via R_AARCH64_ABS64
// relocations at 0x821F28..0x8220C8 (step 0x10).
static RwStandard StandardFuncs[27] = {
    {1, _rwOpenGLCameraBeginUpdate},     // 0x23ED98
    {10, _rwOpenGLCameraEndUpdate},      // 0x23F008
    {21, _rwOpenGLCameraClear},          // 0x23F03C
    {20, _rwOpenGLRasterShowRaster},     // 0x2430B0
    {2, _rwOpenGLRGBToPixel},            // 0x23E684
    {3, _rwOpenGLPixelToRGB},            // 0x23E708
    {7, _rwOpenGLRasterSetImage},        // 0x23E0AC
    {6, _rwOpenGLImageSetRaster},        // 0x23D72C
    {5, _rwOpenGLRasterDestroy},         // 0x23FEB4
    {4, _rwOpenGLRasterCreate},          // 0x23FD34
    {9, _rwOpenGLImageFindRasterFormat}, // 0x23E7A0
    {8, _rwOpenGLTextureSetRaster},      // 0x23FF80
    {15, _rwOpenGLRasterLock},           // 0x23F3A0
    {16, _rwOpenGLRasterUnlock},         // 0x23F6C8
    {23, _rwOpenGLRasterLockPalette},    // 0x23FB90
    {24, _rwOpenGLRasterUnlockPalette},  // 0x23FB98
    {14, _rwOpenGLRasterClear},          // 0x242A5C
    {13, _rwOpenGLRasterClearRect},      // 0x2423E8
    {17, _rwOpenGLRasterRender},         // 0x2423C4
    {18, _rwOpenGLRasterRenderScaled},   // 0x241DF8
    {19, _rwOpenGLRasterRenderFast},     // 0x2423DC
    {11, _rwOpenGLSetRasterContext},     // 0x242A90
    {12, _rwOpenGLRasterSubRaster},      // 0x23FF90
    {25, _rwOpenGLNativeTextureGetSize}, // 0x240000
    {27, _rwOpenGLNativeTextureWrite},   // 0x2400D4
    {26, _rwOpenGLNativeTextureRead},    // 0x24022C
    {28, _rwOpenGLRasterGetMipLevels},   // 0x23FBA0
};

// :86, 0x242D74. Bare mov w0, wzr / ret in the target.
RwBool OpenGLNullStandard(void*, void*, int32) {
    return 0;
}

// :109, 0x242CCC. The target vectorises the fill (stp q0,q0
// of the duplicated OpenGLNullStandard address) and then
// walks StandardFuncs with a signed bound check
// (cmp w10, w1 / b.ge) plus a sign test (tbnz w10, #31);
// both comparisons are kept verbatim below. numStandards
// <= 0 therefore stores nothing, and there is no upper
// clamp. Slots 0 and 22 have no table entry and keep
// OpenGLNullStandard.
void _rwOpenGLSetStandards(RwStandardFunc* standards,
                           int32 numStandards) {
    for (int32 i = 0; i < numStandards; ++i)
        standards[i] = OpenGLNullStandard;
    for (const RwStandard& entry : StandardFuncs) {
        if (entry.nStandard < numStandards &&
            entry.nStandard >= 0)
            standards[entry.nStandard] = entry.fpStandard;
    }
}
