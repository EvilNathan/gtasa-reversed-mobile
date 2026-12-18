#include "BaIntoGl.h"

#include <atomic>
#include <cstring>

// BaIntoGl.cpp — see BaIntoGl.h. Addresses in comments are
// the locked target's; behaviour including quirks follows
// the disassembly exactly where observable.

// Externals (not yet reversed / other TUs; mangling TERAMATI
// from the PLT relocations of the locked build).
struct RwFrame;     // baframe.h, size 0xC8
struct RwMatrixTag; // bamatrix.h, size 0x40
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);      // 0x26FE10
// RwRasterLock / RwRasterUnlock: declared in RwRaster.h.
int32 _rwerror(int32 code, ...);                 // variadic
void RwErrorSet(RwError* error);
enum RwRenderState : int32; // canonical defs conflict; only
                            // the values below are used
RwBool _rwOpenGLGetRenderState(RwRenderState state, void* value);
RwBool _rwOpenGLSetRenderState(RwRenderState state, void* value);
int32 _rwOpenGLDetermineMaxMipLevel(int32 width, int32 height);
RwBool _rwOpenGLDescribeMipLevel(int32 level, int32 width,
                                 int32 height, int32 bytesPerPixel,
                                 int32* outWidth, int32* outHeight,
                                 int32* outStride);
int32 _rwOpenGLGetEngineWindowHeight();
int32 _rwOpenGLGetEngineZBufferDepth();
void OS_MutexObtain(void* mutex);
void OS_MutexRelease(void* mutex);
void emu_glMatrixMode(uint32 mode);
void emu_glLoadIdentity();
void emu_glMultMatrixf(const float* m);
void emu_glFrustum(double left, double right, double bottom,
                   double top, double nearPlane, double farPlane);
void emu_glOrtho(double left, double right, double bottom,
                 double top, double nearPlane, double farPlane);
void emu_glEnable(uint32 cap);
void emu_glDisable(uint32 cap);
void emu_glReadPixels(int32 x, int32 y, int32 width, int32 height,
                      uint32 format, uint32 type, void* pixels);
// emu_glViewport / emu_glClear / emu_glClearColor /
// emu_glScissor are declared in EmuRenderTarget.h, pulled in
// via RQRenderTarget.h? No — declared here to keep the
// include set minimal (same mangling, TERAMATI).
void emu_glViewport(int32 x, int32 y, int32 width, int32 height);
void emu_glClear(uint32 mask);
void emu_glClearColor(float r, float g, float b, float a);
void emu_glScissor(int32 x, int32 y, int32 width, int32 height);

RwRwDeviceGlobals dgGGlobals;    // 0x8900F8
int32 RasterExtOffset;           // 0x890108
RQRenderTarget* oldTarget;       // 0x890110
bool keepingCPU;                 // 0x890118

namespace {

// File-static RwDevice at 0x852068 (.data TERAMATI:
// gammaCorrection = 1, zBufferFar = 1, the rest zero until
// the device open fills the function pointers).
RwDevice device = [] {
    RwDevice d{};
    d.gammaCorrection = 1.0f;
    d.zBufferFar = 1.0f;
    return d;
}();

// File-static parallel-projection matrix at 0x8520D0 (.data
// TERAMATI: all zero except [15] = 1; only 6 entries are
// written per CameraBeginUpdate call, quirk).
float parallelMatrix[16] = {0, 0, 0, 0, 0, 0, 0, 0,
                            0, 0, 0, 0, 0, 0, 0, 1};

// RwRaster fields past Sprite2d.h's pad (DWARF offsets).
int16& NOffsetX(RwRaster* r) { return *(int16*)((uint8*)r + 0x28); }
int16& NOffsetY(RwRaster* r) { return *(int16*)((uint8*)r + 0x2A); }
uint8& CType(RwRaster* r) { return *((uint8*)r + 0x2C); }
uint8& CFlags(RwRaster* r) { return *((uint8*)r + 0x2D); }
uint8& CFormat(RwRaster* r) { return *((uint8*)r + 0x2E); }
int32& OriginalWidth(RwRaster* r) {
    return *(int32*)((uint8*)r + 0x30);
}
int32& OriginalHeight(RwRaster* r) {
    return *(int32*)((uint8*)r + 0x34);
}
uint16& PrivateFlags(RwRaster* r) {
    return *(uint16*)((uint8*)r + 0x40);
}

_rwGlRasterExt* Ext(RwRaster* r) {
    return (_rwGlRasterExt*)((uint8*)r + RasterExtOffset);
}

// Parent walk to the root raster (no cycle/null guard,
// quirk TERAMATI in every caller).
RwRaster* RootRaster(RwRaster* r) {
    while (r->parent != r)
        r = r->parent;
    return r;
}

// RwCamera fields by offset (see header note).
RwFrame* CameraFrame(RwCamera* c) {
    return *(RwFrame**)((uint8*)c + 0x08);
}
int32 CameraProjectionType(RwCamera* c) {
    return *(int32*)((uint8*)c + 0x28);
}
RwRaster* CameraFrameBuffer(RwCamera* c) {
    return *(RwRaster**)((uint8*)c + 0x80);
}
float CameraFloat(RwCamera* c, int32 offset) {
    return *(float*)((uint8*)c + offset);
}

// _rwerror + RwErrorSet pair, TERAMATI at every error site:
// errorCode is the _rwerror return, pluginID zeroed.
void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}
void SetError(int32 code, int32 arg) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code, arg);
    RwErrorSet(&error);
}

// Inline RenderQueue enqueue of one uint32 argument
// (TERAMATI in CameraClear; same pattern as other rq TUs).
void QueueCommandU32(RQCommand command, uint32 arg) {
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = command;
    *(uint32*)queue->mainWorkPointer = (uint32)command;
    queue->mainWorkPointer += 4;
    *(uint32*)queue->mainWorkPointer = arg;
    queue->mainWorkPointer += 4;
    if (queue->useMutex)
        OS_MutexObtain(queue->commandMutex);
    std::atomic<char*>* mainPointer =
        (std::atomic<char*>*)&queue->mainPointer;
    mainPointer->fetch_add(queue->mainWorkPointer -
                           queue->mainPointer);
    if (queue->useMutex)
        OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

// Lock-mode bits -> privateFlags (bit 1 -> 2, bit 0 -> 4;
// the swap is TERAMATI).
void ApplyLockFlags(RwRaster* raster, int32 mode) {
    if (mode & 2)
        PrivateFlags(raster) |= 2;
    if (mode & 1)
        PrivateFlags(raster) |= 4;
}

} // namespace

// 0x23ED58. Table at 0x70BE40 TERAMATI (.rodata).
RQTextureFormat GetRQFormatForRaster(RwRaster* raster) {
    static const RQTextureFormat table[6] = {
        TF_RGBA_5551, TF_RGB_565, TF_RGBA_4444,
        TF_RGBA_8888, TF_RGBA_8888, TF_RGB_888,
    };
    uint32 index = (CFormat(raster) & 0xF) - 1;
    if (index > 5)
        return TF_RGBA_8888;
    return table[index];
}

// 0x23ED8C.
RwDevice* _rwDeviceGetHandle() { return &device; }

// 0x23ED98. in = RwCamera*.
RwBool _rwOpenGLCameraBeginUpdate(void* /*out*/, void* in,
                                  int32 /*numIn*/) {
    RwCamera* camera = (RwCamera*)in;
    RwRaster* frameBuffer = CameraFrameBuffer(camera);
    const float* ltm =
        (const float*)RwFrameGetLTM(CameraFrame(camera));
    float nearPlane = CameraFloat(camera, 0xA8);
    float farPlane = CameraFloat(camera, 0xAC);
    oldTarget = RQRenderTarget::GetSelectedTarget();

    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                   0, 0, 1, 0, 0, 0, 0, 1};
    if (dgGGlobals.curCamera != camera) {
        RQRenderTarget* rt = Ext(frameBuffer)->rt;
        if (rt) {
            RQRenderTarget::Select(rt, false);
            RQRenderTarget::Viewport(0, 0, frameBuffer->width,
                                     frameBuffer->height);
        }
        dgGGlobals.curCamera = camera;
    }
    // Root walk whose result is discarded (quirk).
    (void)RootRaster(frameBuffer);

    emu_glMatrixMode(0x1701); // GL_PROJECTION
    emu_glLoadIdentity();
    if (CameraProjectionType(camera) == 2) { // parallel
        float vwX = CameraFloat(camera, 0x90);
        float vwY = CameraFloat(camera, 0x94);
        float voX = CameraFloat(camera, 0xA0);
        float voY = CameraFloat(camera, 0xA4);
        parallelMatrix[10] = -2.0f / (farPlane - nearPlane);
        parallelMatrix[0] = 1.0f / vwX;
        parallelMatrix[5] = 1.0f / vwY;
        parallelMatrix[12] = -(1.0f / vwX) * voX;
        parallelMatrix[13] = -(1.0f / vwY) * voY;
        parallelMatrix[14] =
            -(nearPlane + farPlane) / (farPlane - nearPlane);
        emu_glMultMatrixf(parallelMatrix);
    } else { // perspective (any other value, quirk)
        float vwX = CameraFloat(camera, 0x90);
        float vwY = CameraFloat(camera, 0x94);
        float voX = CameraFloat(camera, 0xA0);
        float voY = CameraFloat(camera, 0xA4);
        emu_glFrustum(-nearPlane * voX - nearPlane * vwX,
                      nearPlane * vwX - nearPlane * voX,
                      -nearPlane * voY - nearPlane * vwY,
                      nearPlane * vwY - nearPlane * voY,
                      nearPlane, farPlane);
    }

    emu_glMatrixMode(0x1703); // texture matrix in this emu
    emu_glLoadIdentity();
    // Inverse view matrix from the frame LTM (right/up/at/pos
    // rows); signs TERAMATI.
    m[0] = -ltm[0];
    m[4] = -ltm[1];
    m[8] = -ltm[2];
    m[1] = ltm[4];
    m[5] = ltm[5];
    m[9] = ltm[6];
    m[2] = -ltm[8];
    m[6] = -ltm[9];
    m[10] = -ltm[10];
    m[12] = ltm[0] * ltm[12] + ltm[1] * ltm[13] +
            ltm[2] * ltm[14];
    m[13] = -(ltm[4] * ltm[12] + ltm[5] * ltm[13] +
              ltm[6] * ltm[14]);
    m[14] = ltm[8] * ltm[12] + ltm[9] * ltm[13] +
            ltm[10] * ltm[14];
    emu_glMultMatrixf(m);

    emu_glMatrixMode(0x1700); // GL_MODELVIEW
    emu_glLoadIdentity();
    return 1;
}

// 0x23F008. Arguments ignored.
RwBool _rwOpenGLCameraEndUpdate(void* /*out*/, void* /*in*/,
                                int32 /*numIn*/) {
    // Original order (disasm ab39a4ce): curCamera is
    // cleared before Select(oldTarget, false).
    dgGGlobals.curCamera = nullptr;
    RQRenderTarget::Select(oldTarget, false);
    return 1;
}

// 0x23F03C. in = RwCamera*, out = RwRGBA*, numIn = mode.
RwBool _rwOpenGLCameraClear(void* in, void* out, int32 numIn) {
    RwCamera* camera = (RwCamera*)in;
    const uint8* color = (const uint8*)out;
    RwRaster* frameBuffer = CameraFrameBuffer(camera);
    RQRenderTarget* selected =
        RQRenderTarget::GetSelectedTarget();
    RwCamera* oldCamera = dgGGlobals.curCamera;

    if (oldCamera != camera) {
        RQRenderTarget* rt = Ext(frameBuffer)->rt;
        if (rt)
            RQRenderTarget::Select(rt, false);
        dgGGlobals.curCamera = camera;
    }
    if (numIn & 1) {
        const float scale = 1.0f / 255.0f; // 0x70BD90
        emu_glClearColor(color[0] * scale, color[1] * scale,
                         color[2] * scale, color[3] * scale);
    }
    uint32 mask = ((numIn & 1) << 14) | ((numIn & 2) << 7) |
                  ((numIn & 4) << 8);
    RwRaster* root = RootRaster(frameBuffer);
    bool scissor = false;
    if (root->width != frameBuffer->width ||
        root->height != frameBuffer->height ||
        NOffsetX(root) != NOffsetX(frameBuffer) ||
        NOffsetY(root) != NOffsetY(frameBuffer)) {
        emu_glEnable(0xC11); // GL_SCISSOR_TEST
        emu_glScissor(NOffsetX(frameBuffer),
                      _rwOpenGLGetEngineWindowHeight() -
                          NOffsetY(frameBuffer) -
                          frameBuffer->height,
                      frameBuffer->width, frameBuffer->height);
        scissor = true;
    }
    int32 state21 = 0;
    int32 state8 = 0;
    _rwOpenGLGetRenderState((RwRenderState)21, &state21);
    _rwOpenGLGetRenderState((RwRenderState)8, &state8);
    if ((numIn & 4) && state21)
        emu_glDisable(0xB90); // GL_STENCIL_TEST off for clear
    if ((numIn & 2) && !state8) {
        QueueCommandU32(rqEnableDepthWrite, 1);
        emu_glClear(mask);
        QueueCommandU32(rqEnableDepthWrite, 0);
    } else {
        emu_glClear(mask);
    }
    if ((numIn & 4) && state21)
        emu_glEnable(0xB90); // back on after the clear
    if (scissor)
        emu_glDisable(0xC11);
    RQRenderTarget::Select(selected, false);
    dgGGlobals.curCamera = oldCamera;
    return 1;
}

// 0x23F3A0. out = uint8**, in = RwRaster*, numIn = mode.
RwBool _rwOpenGLRasterLock(void* out, void* in, int32 numIn) {
    RwRaster* raster = (RwRaster*)in;
    RwRaster* root = RootRaster(raster);
    uint32 type = CType(raster) & 7;
    if (type == 4 || type == 5 || type == 0) {
        // Normal raster.
        if (raster->parent != raster) {
            if (!raster->cpPixels)
                return 1; // *out untouched (quirk)
        } else if (!raster->cpPixels) {
            // Allocate the CPU buffer for this mip level.
            int32 bytesPerPixel;
            if (CFormat(raster) & 0x60) {
                bytesPerPixel = 1;
            } else {
                // Table at 0x70BE20; index 3 is rejected by
                // the 0x37 bitmask (TERAMATI).
                static const int32 table[6] = {2, 2, 2, 4, 4, 3};
                uint32 index = (CFormat(raster) & 0xF) - 1;
                if (index >= 6 || !(0x37u >> index & 1)) {
                    SetError((int32)0x8000000D);
                    return 0;
                }
                bytesPerPixel = table[index];
            }
            OriginalWidth(raster) = raster->width;
            OriginalHeight(raster) = raster->height;
            if (!_rwOpenGLDescribeMipLevel(
                    (numIn >> 8) & 0xFF, raster->width,
                    raster->height, bytesPerPixel, &raster->width,
                    &raster->height, &raster->stride)) {
                SetError((int32)0x8000000F);
                return 0;
            }
            if (!raster->cpPixels) {
                size_t size;
                if (type == 0) {
                    // 4 * np2(width) * np2(height), computed
                    // with the original bit smearing.
                    uint32 w = (uint32)raster->width - 1;
                    uint32 h = (uint32)raster->height - 1;
                    w |= w >> 16; w |= w >> 8; w |= w >> 4;
                    w |= w >> 2; w |= w >> 1;
                    h |= h >> 16; h |= h >> 8; h |= h >> 4;
                    h |= h >> 2; h |= h >> 1;
                    size = (size_t)((w << 2) + 4) * (h + 1);
                } else {
                    size = (size_t)((int64)raster->height *
                                    raster->stride);
                }
                raster->cpPixels =
                    (uint8*)dgGGlobals.memFuncs->rwmalloc(size);
                if (!raster->cpPixels) {
                    SetError((int32)0x80000013,
                             raster->height * raster->stride);
                    raster->width = OriginalWidth(raster);
                    raster->height = OriginalHeight(raster);
                    return 0;
                }
            }
        }
        OriginalWidth(raster) = raster->width;
        OriginalHeight(raster) = raster->height;
        ApplyLockFlags(raster, numIn);
        *(uint8**)out = raster->cpPixels;
        return 1;
    }
    if (type != 2)
        return 0;
    // Camera raster: read back the framebuffer.
    if (((numIn >> 8) & 0xFF) != 0 || raster->cpPixels)
        return 0;
    _rwGlRasterExt* ext = Ext(root);
    if (!root->cpPixels) {
        uint8* pixels = (uint8*)dgGGlobals.memFuncs->rwmalloc(
            (size_t)((int64)root->height * root->stride));
        root->cpPixels = pixels;
        // Rows bottom-up into the buffer (flip).
        for (int32 y = root->height - 1; y >= 0; --y) {
            emu_glReadPixels(0, y, root->width, 1, 0x1908,
                             0x1401, pixels);
            pixels += root->stride;
        }
    }
    ext->lockRefCount++;
    ApplyLockFlags(raster, numIn);
    uint8* pixels = root->cpPixels +
                    (int64)root->stride * NOffsetY(raster) +
                    (int64)(raster->depth / 8) * NOffsetX(raster);
    raster->cpPixels = pixels;
    *(uint8**)out = pixels;
    return 1;
}

// 0x23F6C8. in = RwRaster*; out/numIn ignored.
RwBool _rwOpenGLRasterUnlock(void* /*out*/, void* in,
                             int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)in;
    RwRaster* root = RootRaster(raster);
    uint32 type = CType(raster) & 7;
    if (type == 4 || type == 5 || type == 0) {
        // Normal raster: upload on write-unlock.
        if (raster->parent == raster && raster->cpPixels &&
            (PrivateFlags(raster) & 4)) {
            RQTextureFormat format = GetRQFormatForRaster(raster);
            bool hasMips = format < TF_RGB_565 &&
                           (CFormat(raster) & 0x10);
            _rwGlRasterExt* ext = Ext(raster);
            if (!ext->tex || ext->tex->GetFormat() != format) {
                ext->tex = RQTexture::Create(
                    format, raster->width, raster->height, hasMips);
                ext->tex->SetWrap(WM_Repeat, WM_Repeat);
            }
            ext->tex->UploadMip(0, raster->cpPixels);
            if (hasMips && raster->width + raster->height >= 3) {
                // Generate mips in place over the CPU buffer
                // (2x2 box filter, TERAMATI) and upload each.
                int32 width = raster->width;
                int32 height = raster->height;
                uint32 level = 0;
                do {
                    int32 prevWidth = width;
                    width /= 2;
                    if (!width)
                        width = 1;
                    height /= 2;
                    if (!height)
                        height = 1;
                    ++level;
                    uint8* pixels = raster->cpPixels;
                    if (ext->tex->GetNumComponents() == 4) {
                        for (int32 y = 0; y < height; ++y)
                            for (int32 x = 0; x < width; ++x) {
                                const uint8* s =
                                    pixels +
                                    ((y * 2) * prevWidth + x * 2) * 4;
                                uint8* d =
                                    pixels + (y * width + x) * 4;
                                for (int32 c = 0; c < 4; ++c)
                                    d[c] = (s[c] + s[4 + c] +
                                            s[prevWidth * 4 + c] +
                                            s[prevWidth * 4 + 4 + c]) >>
                                           2;
                            }
                    } else {
                        for (int32 y = 0; y < height; ++y)
                            for (int32 x = 0; x < width; ++x) {
                                const uint8* s =
                                    pixels +
                                    ((y * 2) * prevWidth + x * 2) * 3;
                                uint8* d =
                                    pixels + (y * width + x) * 3;
                                for (int32 c = 0; c < 3; ++c)
                                    d[c] = (s[c] + s[3 + c] +
                                            s[prevWidth * 3 + c] +
                                            s[prevWidth * 3 + 3 + c]) >>
                                           2;
                            }
                    }
                    ext->tex->UploadMip(level, raster->cpPixels);
                } while (width + height > 2);
            }
            if (raster->cpPixels &&
                !(PrivateFlags(raster) & 0x100)) {
                dgGGlobals.memFuncs->rwfree(raster->cpPixels);
                raster->cpPixels = nullptr;
            }
        }
        PrivateFlags(raster) &= ~6;
        raster->width = OriginalWidth(raster);
        raster->height = OriginalHeight(raster);
        return 1;
    }
    if (type != 2)
        return 0;
    // Camera raster.
    if (!root->cpPixels || !raster->cpPixels)
        return 1;
    (void)_rwOpenGLGetEngineWindowHeight(); // result discarded
    emu_glViewport(0, 0, root->width, root->height);
    emu_glMatrixMode(0x1701);
    emu_glLoadIdentity();
    emu_glOrtho(0, root->width, 0, root->height, -1, 1);
    emu_glMatrixMode(0x1703);
    emu_glLoadIdentity();
    emu_glMatrixMode(0x1700);
    emu_glLoadIdentity();
    if (raster != root)
        raster->cpPixels = nullptr;
    _rwGlRasterExt* ext = Ext(root);
    if (--ext->lockRefCount == 0) {
        dgGGlobals.memFuncs->rwfree(root->cpPixels);
        root->cpPixels = nullptr;
    }
    PrivateFlags(raster) &= ~6;
    return 1;
}

// 0x23FB90 / 0x23FB98.
RwBool _rwOpenGLRasterLockPalette(void*, void*, int32) {
    return 0;
}
RwBool _rwOpenGLRasterUnlockPalette(void*, void*, int32) {
    return 1;
}

// 0x23FBA0.
RwBool _rwOpenGLRasterGetMipLevels(void* out, void* in,
                                   int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)in;
    *(int32*)out = _rwOpenGLDetermineMaxMipLevel(raster->width,
                                                 raster->height);
    return 1;
}

// 0x23FBD4. in = RwRaster*, numIn = create flags.
RwBool _rwOpenGLGetRasterFormat(void* /*out*/, void* in,
                                int32 numIn) {
    RwRaster* raster = (RwRaster*)in;
    uint32 type = numIn & 7;
    int32 format = numIn & 0xFF00;
    // Written before validation (quirk).
    CType(raster) = (uint8)type;
    CFlags(raster) = (uint8)(numIn & 0xF8);
    int32 depth = raster->depth;
    switch (type) {
    case 0:
    case 2:
    case 5:
        if (format != 0 && format != 0x500) {
            SetError((int32)0x8000000D);
            return 0;
        }
        depth = 32;
        format = 0x500;
        break;
    case 1: { // z-buffer
        depth = _rwOpenGLGetEngineZBufferDepth();
        if (format != 0) {
            if (format != 0x700 || depth != 16) {
                SetError((int32)0x8000000D);
                return 0;
            }
            depth = 16;
        } else if (depth == 16) {
            format = 0x700;
        } else if (depth == 32) {
            format = 0x900;
        } else if (depth == 24) {
            format = 0x800;
        } else {
            SetError((int32)0x8000000D);
            return 0;
        }
        break;
    }
    case 4: // texture
        if (!(numIn & 0xF00)) {
            format |= 0x500;
            depth = 32;
        } else if (!(numIn & 0x600)) {
            if (!(numIn & 0x500)) {
                SetError((int32)0x8000000D);
                return 0;
            }
            depth = 32;
        } else {
            depth = 24;
        }
        break;
    default: // 3 and >5: depth untouched
        break;
    }
    if (type <= 5 && type != 3)
        raster->depth = depth;
    CFormat(raster) = (uint8)(format >> 8);
    return 1;
}

// 0x23FD00.
uint32 _rwOpenGLNextPowerOf2(uint32 value) {
    uint32 v = value - 1;
    v |= v >> 16;
    v |= v >> 8;
    v |= v >> 4;
    v |= v >> 2;
    v |= v >> 1;
    return v + 1;
}

// 0x23FD20.
void RwRasterSetKeepCPU(bool keep) { keepingCPU = keep; }

// 0x23FD34. in = RwRaster*, numIn = create flags.
RwBool _rwOpenGLRasterCreate(void* out, void* in, int32 numIn) {
    RwRaster* raster = (RwRaster*)in;
    if (!_rwOpenGLGetRasterFormat(out, in, numIn))
        return 0;
    _rwGlRasterExt* ext = Ext(raster);
    uint8 cFormat = CFormat(raster);
    ext->rt = nullptr;
    raster->cpPixels = nullptr;
    ext->dxtFormat = 0;
    ext->cube = 0;
    ext->alpha = 0;
    ext->addressModeU = 0;
    ext->addressModeV = 0;
    ext->filterMode = 0;
    ext->lockRefCount = 0;
    ext->tex = nullptr;

    if (raster->width == 0 || raster->height == 0) {
        CFlags(raster) = 0x80;
        raster->stride = raster->width * 4;
        if (raster->depth == 0)
            raster->depth = 32;
    } else {
        switch (CType(raster)) {
        case 2:
            raster->depth = 32;
            raster->stride = raster->width * 4;
            break;
        case 5:
            ext->rt = RQRenderTarget::Create(
                raster->width, raster->height, TCT_RGB_565,
                TDT_LowAcc);
            ext->tex = ext->rt->GetTexture();
            [[fallthrough]];
        case 0:
        case 4: {
            // Depth/stride from cFormat; a bad format errors
            // out with the render target leaked (quirk).
            switch ((cFormat & 0xF) - 1) {
            case 0:
            case 1:
            case 2:
                raster->depth = 16;
                raster->stride = raster->width * 2;
                break;
            case 4:
                raster->depth = 32;
                raster->stride =
                    (cFormat & 0x60) ? raster->width * 4
                                     : raster->width;
                break;
            case 5:
                raster->depth = 24;
                raster->stride =
                    (cFormat & 0x60) ? raster->width * 3
                                     : raster->width;
                break;
            default:
                SetError((int32)0x8000000D);
                return 0;
            }
            break;
        }
        default: // 1, 3, >5: depth/stride untouched
            break;
        }
    }
    if (keepingCPU)
        PrivateFlags(raster) |= 0x100;
    return 1;
}

// 0x23FEB4. in = RwRaster*.
RwBool _rwOpenGLRasterDestroy(void* /*out*/, void* in,
                              int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)in;
    _rwGlRasterExt* ext = Ext(raster);
    void* current = nullptr;
    _rwOpenGLGetRenderState((RwRenderState)1, &current);
    if (current == raster)
        _rwOpenGLSetRenderState((RwRenderState)1, nullptr);
    if (CType(raster) == 5) {
        if (ext->rt)
            RQRenderTarget::Delete(ext->rt); // not nulled
    } else if (ext->tex) {
        RQTexture::Delete(ext->tex);
        ext->tex = nullptr;
    }
    if (raster->parent == raster) {
        if (raster->cpPixels)
            dgGGlobals.memFuncs->rwfree(raster->cpPixels);
        if (raster->palette)
            dgGGlobals.memFuncs->rwfree(raster->palette);
        // Neither pointer is nulled (quirk).
    }
    return 1;
}

// 0x23FF80.
RwBool _rwOpenGLTextureSetRaster(void* out, void* in,
                                 int32 /*numIn*/) {
    *(void**)out = in;
    return 1;
}

// 0x23FF90. out = sub-raster, in = parent raster.
RwBool _rwOpenGLRasterSubRaster(void* out, void* in,
                                int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)out;
    RwRaster* parent = (RwRaster*)in;
    raster->stride = parent->stride;
    raster->depth = parent->depth;
    CType(raster) = CType(parent);
    CFormat(raster) = CFormat(parent);
    if ((CType(parent) | 4) == 4) { // cType == 0
        RwRasterLock(raster, 0, 1);
        RwRasterUnlock(raster);
    }
    return 1;
}

// 0x23FFF4 / 0x23FFFC.
RwBool _rwOpenGLOpen() { return 1; }
void _rwOpenGLClose() {}
