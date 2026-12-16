#include "BaSpriteGl.h"

#include <atomic>
#include <cmath>
#include <cstring>
#include <initializer_list>

// BaSpriteGl.cpp — see BaSpriteGl.h. Addresses in comments
// are the locked target's; behaviour including quirks
// follows the disassembly exactly where observable.

// Externals (other TUs; mangling TERAMATI from the PLT
// relocations of the locked build). RwRasterLock /
// RwRasterUnlock / RwRasterLockPalette /
// RwRasterUnlockPalette are declared in RwRaster.h,
// _rwOpenGLNextPowerOf2 in BaIntoGl.h, renderQueue /
// RenderQueue::Process / Flush in RenderQueue.h.
void emu_glMatrixMode(uint32 mode);
void emu_glLoadIdentity();
void emu_glEnable(uint32 cap);
void emu_glDisable(uint32 cap);
void emu_glViewport(int32 x, int32 y, int32 width, int32 height);
void emu_glScissor(int32 x, int32 y, int32 width, int32 height);
void emu_glClear(uint32 mask);
void emu_glClearColor(float r, float g, float b, float a);
void emu_glGetFloatv(uint32 pname, float* params);
void emu_glBegin(uint32 mode);
void emu_glEnd();
void emu_glColor4f(float r, float g, float b, float a);
void emu_glTexCoord2f(float u, float v);
void emu_glVertex2f(float x, float y);
int32 _rwOpenGLGetEngineWindowHeight();
void OS_MutexObtain(void* mutex);
void OS_MutexRelease(void* mutex);

namespace {

// basprigl.cpp:53, 0x8901B8. No null check anywhere
// (quirk TERAMATI).
RwRaster* CurrRasterTarget = nullptr;

// RwRaster fields past Sprite2d.h's pad (DWARF offsets).
int16 NOffsetX(RwRaster* r) { return *(int16*)((uint8*)r + 0x28); }
int16 NOffsetY(RwRaster* r) { return *(int16*)((uint8*)r + 0x2A); }
uint8 CType(RwRaster* r) { return *((uint8*)r + 0x2C); }
uint8 CFormat(RwRaster* r) { return *((uint8*)r + 0x2E); }
uint16 PrivateFlags(RwRaster* r) {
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

// Inline RenderQueue enqueue of one command word plus its
// uint32 arguments (TERAMATI at every site below; same
// pattern as BaIntoGl.cpp). The original interleaves float
// math between the mutex obtain and the atomic commit in
// the quad path; that ordering is unobservable here.
void QueueCommand(RQCommand command,
                  std::initializer_list<uint32> args) {
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = command;
    *(uint32*)queue->mainWorkPointer = (uint32)command;
    queue->mainWorkPointer += 4;
    for (uint32 arg : args) {
        *(uint32*)queue->mainWorkPointer = arg;
        queue->mainWorkPointer += 4;
    }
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

// 0x242AA0, basprigl.cpp:84. rect/scaled/opaque are passed
// by the caller but never read (TERAMATI: the registers are
// untouched); the copy geometry comes from the raster
// itself. Format key = (cFormat << 8) & 0x6F00 compared
// between the raster and CurrRasterTarget (not their roots,
// quirk); copy formats are 0x500 (32bpp) and 0x600 (24bpp)
// under (cFormat << 8) & 0x7FFF, with identical copy loops
// for both in the original.
RwBool OpenGLLockAndCopyRasters(RwRaster* raster, RwRect* /*rect*/,
                                int32 /*scaled*/,
                                int32 /*opaque*/) {
    RwRaster* dstRoot = RootRaster(CurrRasterTarget);
    RwRaster* srcRoot = RootRaster(raster);
    uint32 dstFormat = (uint32)CFormat(CurrRasterTarget) << 8;
    uint32 srcFormat = ((uint32)CFormat(raster) << 8) & 0x6F00;
    if (srcFormat != (dstFormat & 0x6F00))
        return 0;

    // Already-locked roots (privateFlags bits 2 dst / 1
    // src) are not locked again and their pixel pointer
    // stays nullptr (quirk: the copy then writes through
    // the nOffset from a null base, and the failure paths
    // below still unlock both roots).
    uint8* dstPixels = nullptr;
    if (!(PrivateFlags(dstRoot) & 4)) {
        dstPixels = RwRasterLock(dstRoot, 0, 1);
        if (!dstPixels)
            return 0;
    }
    uint8* srcPixels = nullptr;
    if (!(PrivateFlags(srcRoot) & 2)) {
        srcPixels = RwRasterLock(srcRoot, 0, 2);
        if (!srcPixels) {
            RwRasterUnlock(dstRoot);
            return 0;
        }
    }

    bool palette = (dstFormat & 0x6000) != 0;
    if (palette) {
        if (!RwRasterLockPalette(dstRoot, 1)) {
            RwRasterUnlock(dstRoot);
            RwRasterUnlock(srcRoot);
            return 0;
        }
        if (!RwRasterLockPalette(srcRoot, 2)) {
            RwRasterUnlockPalette(dstRoot);
            RwRasterUnlock(dstRoot);
            RwRasterUnlock(srcRoot);
            return 0;
        }
    }

    RwBool result = 0;
    // Palette bits survive this mask (quirk TERAMATI), so
    // paletted formats never reach the copy.
    uint32 formatKey = srcFormat & 0x7FFF;
    if (formatKey == 0x500 || formatKey == 0x600) {
        result = 1;
        if (raster->height != 0) {
            // dstRoot->stride / dstRoot->width is the
            // bytes-per-pixel (signed division, TERAMATI);
            // the row count compare is unsigned.
            uint8* dst = dstPixels +
                         (int64)dstRoot->stride * NOffsetY(raster) +
                         (int64)(dstRoot->stride / dstRoot->width) *
                             NOffsetX(raster);
            uint8* src = srcPixels;
            for (uint32 i = 0; i < (uint32)raster->height; i++) {
                std::memcpy(dst, src, (size_t)raster->stride);
                src += srcRoot->stride;
                dst += dstRoot->stride;
            }
        }
    }

    if (palette) {
        RwRasterUnlockPalette(srcRoot);
        RwRasterUnlockPalette(dstRoot);
    }
    RwRasterUnlock(srcRoot);
    RwRasterUnlock(dstRoot);
    return result;
}

// 0x241E10, basprigl.cpp:477. The quad drawing is an
// inlined helper in the original (lines 401..470 TERAMATI
// from the DWARF line table); it is folded in here.
RwBool OpenGLRasterRenderFunc(RwRaster* raster, RwRect* rect,
                              int32 scaled, int32 opaque) {
    RwRaster* curr = CurrRasterTarget;
    RwRaster* currRoot = RootRaster(curr);
    // Unsigned compares of the root against curr itself
    // (ldrh for the offsets, TERAMATI).
    bool resetViewport =
        currRoot->width != curr->width ||
        currRoot->height != curr->height ||
        (uint16)NOffsetX(currRoot) != (uint16)NOffsetX(curr) ||
        (uint16)NOffsetY(currRoot) != (uint16)NOffsetY(curr);

    RwBool result = 0;
    uint8 currType = CType(curr);
    bool cpuCopy = currType == 0 || currType == 4 || currType == 5;
    bool quad = false;
    if (currType == 2) {
        uint8 rasterType = CType(raster);
        if (rasterType == 2)
            cpuCopy = true;
        else if (rasterType == 0 || rasterType == 4 ||
                 rasterType == 5)
            quad = true;
    }

    if (cpuCopy) {
        result = OpenGLLockAndCopyRasters(raster, rect, scaled,
                                          opaque);
    } else if (quad) {
        RwRaster* root = RootRaster(raster);
        float texWidth =
            (float)_rwOpenGLNextPowerOf2((uint32)root->width);
        float texHeight =
            (float)_rwOpenGLNextPowerOf2((uint32)root->height);
        float currWidth = (float)CurrRasterTarget->width;
        float currHeight = (float)CurrRasterTarget->height;
        int32 dstWidth = scaled ? rect->w : raster->width;
        int32 dstHeight = scaled ? rect->h : raster->height;

        float u0 = (float)NOffsetX(raster) / texWidth;
        float v0 = (float)NOffsetY(raster) / texHeight;
        float u1 = u0 + (float)raster->width / texWidth;
        float v1 = v0 + (float)raster->height / texHeight;
        // FMA shapes TERAMATI (fmadd/fnmadd): x0/y0 are the
        // rect origin in NDC, dx/dy the signed extents.
        float x0 = std::fmaf((float)rect->x / currWidth, 2.0f,
                             -1.0f);
        float y0 = -std::fmaf((float)rect->y / currHeight, 2.0f,
                              -1.0f);
        float x1 = x0 + (float)(2 * dstWidth) / currWidth;
        float y1 = (float)(-2 * dstHeight) / currHeight -
                   std::fmaf((float)rect->y / currHeight, 2.0f,
                             -1.0f);

        emu_glMatrixMode(0x1701); // GL_PROJECTION
        emu_glLoadIdentity();
        emu_glMatrixMode(0x1703); // GL_TEXTURE
        emu_glLoadIdentity();
        emu_glMatrixMode(0x1700); // GL_MODELVIEW
        emu_glLoadIdentity();
        emu_glEnable(0xDE1); // GL_TEXTURE_2D
        Ext(root)->tex->Select(0);
        QueueCommand(rqEnableDepthWrite, {0});
        emu_glDisable(0xB71); // GL_DEPTH_TEST
        QueueCommand(rqEnableBlend, {(uint32)(opaque ? 0 : 1)});
        if (!opaque)
            QueueCommand(rqBlendFunc, {4, 5}); // SRC_ALPHA,
                                               // ONE_MINUS_SRC_ALPHA
        emu_glBegin(7); // GL_QUADS
        emu_glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        emu_glTexCoord2f(u0, v0);
        emu_glVertex2f(x0, y0);
        emu_glTexCoord2f(u0, v1);
        emu_glVertex2f(x0, y1);
        emu_glTexCoord2f(u1, v1);
        emu_glVertex2f(x1, y1);
        emu_glTexCoord2f(u1, v0);
        emu_glVertex2f(x1, y0);
        emu_glEnd();
        result = 1;
    }
    // Any other cType combination: result stays 0 with no
    // drawing at all (TERAMATI).

    if (resetViewport) {
        emu_glViewport(0, 0, 0, 0);
        emu_glDisable(0xC11); // GL_SCISSOR_TEST
    }
    return result;
}

} // namespace

// 0x241DF8, basprigl.cpp:598.
RwBool _rwOpenGLRasterRenderScaled(void* out, void* in,
                                   int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)out;
    return OpenGLRasterRenderFunc(
        raster, (RwRect*)in, 1, (CFormat(raster) & 0xF) == 6);
}

// 0x2423C4, basprigl.cpp:620.
RwBool _rwOpenGLRasterRender(void* out, void* in,
                             int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)out;
    return OpenGLRasterRenderFunc(
        raster, (RwRect*)in, 0, (CFormat(raster) & 0xF) == 6);
}

// 0x2423DC, basprigl.cpp:644.
RwBool _rwOpenGLRasterRenderFast(void* out, void* in,
                                 int32 /*numIn*/) {
    return OpenGLRasterRenderFunc((RwRaster*)out, (RwRect*)in, 0,
                                  1);
}

// 0x2423E8, basprigl.cpp:665.
RwBool _rwOpenGLRasterClearRect(void* /*out*/, void* in,
                                int32 colour) {
    RwRaster* curr = CurrRasterTarget;
    uint8 type = CType(curr);
    if (type > 5)
        return 0;
    RwRect* rect = (RwRect*)in;
    uint32 format = (uint32)CFormat(curr) << 8;

    if (type == 0 || type == 4 || type == 5) {
        // CPU fill. Palette formats are refused before
        // locking (TERAMATI).
        if (format & 0x6000)
            return 0;
        uint8* pixels = RwRasterLock(curr, 0, 1);
        if (!pixels)
            return 0;
        uint32 formatKey = format & 0xFFF;
        if (formatKey != 0x500 && formatKey != 0x600) {
            RwRasterUnlock(curr);
            return 0;
        }
        int32 bytesPerPixel = formatKey == 0x600 ? 3 : 4;
        if (rect->h >= 1) {
            uint8 bytes[4] = {(uint8)(colour >> 24),
                              (uint8)(colour >> 16),
                              (uint8)(colour >> 8),
                              (uint8)colour};
            // Row base uses a 32-bit stride*rect->y product
            // zero-extended (TERAMATI); no clipping.
            uint8* row = pixels + (uint32)(curr->stride * rect->y);
            for (int32 y = 0; y < rect->h; y++) {
                for (int32 x = rect->x; x < rect->x + rect->w;
                     x++) {
                    uint8* p = row + (int64)x * bytesPerPixel;
                    p[0] = bytes[0];
                    p[1] = bytes[1];
                    p[2] = bytes[2];
                    if (bytesPerPixel == 4)
                        p[3] = bytes[3];
                }
                row += (uint32)curr->stride;
            }
        }
        RwRasterUnlock(curr);
        return 1;
    }

    if (type == 3)
        return 0;
    // GL path, types 1 (depth) and 2 (colour).
    if (curr->cpPixels)
        return 0;
    emu_glEnable(0xC11); // GL_SCISSOR_TEST
    emu_glScissor(rect->x,
                  _rwOpenGLGetEngineWindowHeight() -
                      (rect->h + rect->y),
                  rect->w, rect->h);
    if (type == 2) {
        float saved[4];
        emu_glGetFloatv(0xC22, saved); // GL_COLOR_CLEAR_VALUE
        // 1/255 constant TERAMATI (.rodata 0x70BD90).
        const float scale = 1.0f / 255.0f;
        emu_glClearColor((float)((colour >> 24) & 0xFF) * scale,
                         (float)((colour >> 16) & 0xFF) * scale,
                         (float)((colour >> 8) & 0xFF) * scale,
                         (float)(colour & 0xFF) * scale);
        emu_glClear(0x4000); // GL_COLOR_BUFFER_BIT
        emu_glClearColor(saved[0], saved[1], saved[2], saved[3]);
    } else {
        QueueCommand(rqEnableDepthWrite, {1});
        emu_glClear(0x100); // GL_DEPTH_BUFFER_BIT
    }
    emu_glDisable(0xC11); // GL_SCISSOR_TEST
    return 1;
}

// 0x242A5C, basprigl.cpp:797.
RwBool _rwOpenGLRasterClear(void* out, void* /*in*/,
                            int32 colour) {
    RwRect rect = {0, 0, CurrRasterTarget->width,
                   CurrRasterTarget->height};
    return _rwOpenGLRasterClearRect(out, &rect, colour);
}

// 0x242A90, basprigl.cpp:838.
RwBool _rwOpenGLSetRasterContext(void* /*out*/, void* in,
                                 int32 /*numIn*/) {
    CurrRasterTarget = (RwRaster*)in;
    return 1;
}
