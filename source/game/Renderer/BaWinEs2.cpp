#include "BaWinEs2.h"

#include "EmuRenderTarget.h" // emu_IsAltRenderTarget /
                             // emu_SwapAltRenderTarget /
                             // emu_BindAltRenderTarget
#include "RwRaster.h"        // RwRasterRegisterPlugin
#include "RwRenderState.h"   // _rwOpenGLRenderStateClose /
                             // _rwOpenGLSetInitialRenderState

#include <atomic>
#include <cstdint>
#include <cstring>

// BaWinEs2 bodies, reversed from the arm64 disassembly of
// the locked target (0x242F2C..0x2431E0). Status: reversed,
// NOT yet verified on device. See BaWinEs2.h for the
// request table and quirks.
//
// PLT targets TERAMATI via .rela.plt GOT slots:
// RwRasterRegisterPlugin 0x272C08, _rwOpenGLOpen 0x23FFF4,
// _rwOpenGLClose 0x23FFFC, _rwSetES2TextureType 0x240094,
// _rwOpenGLSetInitialRenderState 0x240F98,
// _rwOpenGLRenderStateClose 0x2403E4, _rwDeviceGetHandle
// 0x23ED8C, memcpy@LIBC, _rwOpenGLIm2DOpen 0x23EB7C,
// _rwOpenGLSetStandards 0x242CCC,
// _rwOpenGLGetMaxSupportedTextureSize 0x242D7C,
// OS_ScreenGetWidth 0x31E0B8, OS_ScreenGetHeight 0x31E0C8,
// emu_IsAltRenderTarget 0x24EA90, emu_SwapAltRenderTarget
// 0x24FD48, RenderQueue::Finish 0x267944, OS_MutexObtain
// 0x31B5A0, OS_MutexRelease 0x31B5B4, RenderQueue::Process
// 0x2677D4, RenderQueue::Flush 0x267878,
// emu_ArraysProcessQueue 0x250000, emu_BindAltRenderTarget
// 0x24F544, RQRenderTarget::Select 0x266024. GOT globals:
// RasterExtOffset 0x890108, RQCaps 0x896130 (bool[16]),
// dgGGlobals 0x8900F8, renderQueue 0x89A238, skipFrame
// 0xBC287C (int32).
//
// Local declarations below are for externals whose
// canonical headers cannot be included next to BaIntoGl.h
// (MultiTexEffect.h redefines RwImage/RwRGBA/RwLLLink/
// RwRaster/...; ImplArrays.h pulls ES2Shader.h's minimal
// RenderQueue) or that have no canonical header yet.
// Manglings are exact; _rwSetES2TextureType /
// _rwOpenGLSetStandards / _rwOpenGLIm2DOpen return void
// (DWARF: no DW_AT_type). OS_ScreenGetWidth/Height are
// spelled int32 as in Core/MainFree.h (Sprite.cpp /
// Draw.cpp spell them uint32; same mangling, BELUM
// TERBUKTI which spelling is original).

enum RwPlatformID : int32; // canonical: MultiTexEffect.h
                           // (rwID_ES2_DXT 10, rwID_ES2_PVR
                           // 11, rwID_ES2_ATC 12)
void _rwSetES2TextureType(RwPlatformID platformID); // 0x240094
void _rwOpenGLIm2DOpen(RwDevice* device);           // 0x23EB7C
void _rwOpenGLSetStandards(
    int32 (**standards)(void*, void*, int32),
    int32 numStandards);                            // 0x242CCC
int32 _rwOpenGLGetMaxSupportedTextureSize();        // 0x242D7C
int32 OS_ScreenGetWidth();                          // 0x31E0B8
int32 OS_ScreenGetHeight();                         // 0x31E0C8
void emu_ArraysProcessQueue(uint8 arg); // 0x250000, GLboolean
void OS_MutexObtain(void* mutex);       // 0x31B5A0
void OS_MutexRelease(void* mutex);      // 0x31B5B4

extern bool RQCaps[16];    // 0x896130
extern int32 skipFrame;    // 0xBC287C

// 0x242F70 (bawines2.cpp:77). Bare ret in the target:
// returns the object, initialises nothing.
void* _rwGLRasterContextCtor(void* object, int32, int32) {
    return object;
}

// 0x242F2C (bawines2.cpp:130). Plugin id 0x40C (its
// symbolic name is BELUM TERBUKTI), extension size
// sizeof(_rwGlRasterExt) = 0x28, no dtor/copy. The offset
// is stored even when negative; success is offset >= 0.
RwBool _rwDeviceRegisterPlugin() {
    RasterExtOffset = RwRasterRegisterPlugin(
        static_cast<int32>(sizeof(_rwGlRasterExt)), 0x40C,
        _rwGLRasterContextCtor, nullptr, nullptr);
    return RasterExtOffset >= 0;
}

// 0x242F74 (bawines2.cpp:169). See BaWinEs2.h for the
// request table. The target presets the return value to 1
// before the jump table, so every handled case returns 1
// except case 0 (open result) and the explicit 0 cases.
RwBool _rwOpenGLSystem(int32 request, void* out, void* in,
                       int32 numIn) {
    switch (request) {
    case 0:
        return _rwOpenGLOpen() != 0;
    case 1:
        _rwOpenGLClose();
        return 1;
    case 2:
        // Checked in this order; last matching cap wins.
        if (RQCaps[5])
            _rwSetES2TextureType(
                static_cast<RwPlatformID>(11)); // ES2_PVR
        if (RQCaps[4])
            _rwSetES2TextureType(
                static_cast<RwPlatformID>(12)); // ES2_ATC
        if (RQCaps[3])
            _rwSetES2TextureType(
                static_cast<RwPlatformID>(10)); // ES2_DXT
        _rwOpenGLSetInitialRenderState();
        return 1;
    case 3:
        _rwOpenGLRenderStateClose();
        return 1;
    case 4:
        std::memcpy(out, _rwDeviceGetHandle(),
                    sizeof(RwDevice)); // 0x68
        _rwOpenGLIm2DOpen(static_cast<RwDevice*>(out));
        dgGGlobals.memFuncs =
            static_cast<RwMemoryFunctions*>(in);
        return 1;
    case 5:
        *static_cast<int32*>(out) = 1;
        return 1;
    case 6: {
        if (numIn != 0)
            return 0;
        int32* mode = static_cast<int32*>(out);
        mode[0] = OS_ScreenGetWidth();
        mode[1] = OS_ScreenGetHeight();
        // One 8-byte store in the target: {32, 1}
        // (depth / refresh, INFERENSI).
        mode[2] = 32;
        mode[3] = 1;
        return 1;
    }
    case 7:
    case 8:
    case 9:
    case 18:
        return 1;
    case 10:
    case 15:
        *static_cast<int32*>(out) = 0;
        return 1;
    case 11:
        _rwOpenGLSetStandards(
            static_cast<int32 (**)(void*, void*, int32)>(out),
            numIn);
        return 1;
    case 19:
        *static_cast<int32*>(out) =
            _rwOpenGLGetMaxSupportedTextureSize();
        return 1;
    case 22:
        *static_cast<uint16*>(out) = 2;
        return 1;
    default: // 12, 13, 14, 16, 17, 20, 21, <0, >22
        return 0;
    }
}

// 0x2430B0 (bawines2.cpp:367). All arguments ignored.
RwBool _rwOpenGLRasterShowRaster(void*, void*, int32) {
    if (emu_IsAltRenderTarget())
        emu_SwapAltRenderTarget();
    renderQueue->Finish();
    if (skipFrame != 0) {
        --skipFrame;
    } else {
        // Inlined queue of rqSwapBuffers (46): opcode at the
        // producer cursor, curQueueingCommand set, cursor
        // advanced by 4. No bounds check, and this happens
        // before the mutex is obtained (quirk).
        renderQueue->curQueueingCommand = rqSwapBuffers;
        *reinterpret_cast<int32*>(renderQueue->mainWorkPointer) =
            rqSwapBuffers;
        renderQueue->mainWorkPointer += 4;
        if (renderQueue->useMutex)
            OS_MutexObtain(renderQueue->commandMutex);
        // Atomic commit: mainPointer += snapshot delta
        // (ldaxr/stlxr loop in the target), so a concurrent
        // advance of mainPointer is preserved.
        std::ptrdiff_t delta = renderQueue->mainWorkPointer -
                               renderQueue->mainPointer;
        reinterpret_cast<std::atomic<char*>*>(
            &renderQueue->mainPointer)
            ->fetch_add(delta);
        if (renderQueue->useMutex)
            OS_MutexRelease(renderQueue->commandMutex);
        if (!renderQueue->multiThread)
            renderQueue->Process();
        if (reinterpret_cast<std::uintptr_t>(
                renderQueue->mainPointer) +
                0x400 >
            reinterpret_cast<std::uintptr_t>(
                renderQueue->queueEnd))
            renderQueue->Flush();
    }
    emu_ArraysProcessQueue(0);
    if (emu_IsAltRenderTarget())
        emu_BindAltRenderTarget();
    else
        RQRenderTarget::Select(nullptr, true);
    return 1;
}

// 0x2431B8 (bawines2.cpp:418). Tail call in the target.
int32 _rwOpenGLGetEngineWindowHeight() {
    return OS_ScreenGetHeight();
}

// 0x2431BC (bawines2.cpp:432). Hard-coded.
int32 _rwOpenGLGetEngineZBufferDepth() {
    return 16;
}

// 0x2431C4 (bawines2.cpp:448). Argument ignored, always
// succeeds.
RwBool _rwOpenGLSelectStencilBufferDepth(uint8) {
    return 1;
}

// 0x2431CC (bawines2.cpp:471). Always reports 8; only the
// one byte is written.
RwBool _rwOpenGLGetStencilBufferDepth(uint8* depth) {
    *depth = 8;
    return 1;
}
