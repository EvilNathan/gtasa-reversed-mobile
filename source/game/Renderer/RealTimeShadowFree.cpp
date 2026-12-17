// RealTimeShadowFree — reimplemented from the arm64
// disassembly of the locked target (0x6DB66C, 0x6DB6B0,
// 0x6DBE74). Reversed, NOT verified. All offsets/constants
// TERAMATI unless marked otherwise.
//
// Raw layouts used (TERAMATI): RpAtomic flags byte +0x02,
// renderCallBack +0x70; RwOpenGLVertex stride 0x1C.

#include "RealTimeShadowFree.h"

#include <cstdint>

// ---- externals (asm-label = original mangled name) -----------------
// 0x2B9B08, via PLT 0x226CE0 in both callbacks.
RpAtomic* ext_atomicDefaultRender(RpAtomic* atomic)
    asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
// 0x6FA1E8; address only (GOT 0x84F068), never called here.
extern char ext_renderVehicleLowDetailCB[]
    asm("_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
// 0x6F5DCC, via PLT 0x21AD10; result ignored by the caller.
struct RwOpenGLVertex;
int32 ext_im2dRenderPrimitive(int32 primType,
                              RwOpenGLVertex* vertices,
                              int32 numVertices)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");

// RwOpenGLVertex (drvmodel.h, DWARF size 0x1C; also defined in
// Renderer/PostEffects.h and Renderer/Mirrors.h — dedupe at
// integration, hence TU-local here).
struct RwOpenGLVertex {
    float x, y, z, rhw; // 0x00..0x0C
    uint32 colour;      // 0x10
    float s, t;         // 0x14, 0x18
};
VALIDATE_SIZE(RwOpenGLVertex, 0x1C);
VALIDATE_OFFSET(RwOpenGLVertex, rhw, 0xC);
VALIDATE_OFFSET(RwOpenGLVertex, colour, 0x10);
VALIDATE_OFFSET(RwOpenGLVertex, s, 0x14);
VALIDATE_OFFSET(RwOpenGLVertex, t, 0x18);

namespace {
template <typename T>
T& at(RpAtomic* atomic, std::size_t off) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<char*>(atomic) + off);
}
} // namespace

// 0x6DB6B0. `used`: in the original TU CShadowCamera::Update
// references this; here nothing does yet (see header note).
__attribute__((used)) static RpAtomic*
ShCamStdClumpRenderCB(RpAtomic* atomic, void*) {
    void* old = at<void*>(atomic, 0x70);
    at<void*>(atomic, 0x70) =
        reinterpret_cast<void*>(&ext_atomicDefaultRender);
    ext_atomicDefaultRender(atomic);
    // Quirk: a null old callback comes back as the default.
    at<void*>(atomic, 0x70) =
        old ? old
            : reinterpret_cast<void*>(&ext_atomicDefaultRender);
    return atomic;
}

// 0x6DB66C.
__attribute__((used)) static RpAtomic*
ShCamStdClumpRenderVehicleCB(RpAtomic* atomic, void*) {
    if ((at<uint8>(atomic, 0x2) & 4) &&
        at<void*>(atomic, 0x70) !=
            reinterpret_cast<void*>(ext_renderVehicleLowDetailCB))
        ext_atomicDefaultRender(atomic);
    return atomic;
}

// 0x6DBE74. Vertex order is a tristrip: (x1,y1), (x1,y2),
// (x2,y1), (x2,y2); UVs (uv,uv), (uv,uv+1), (uv+1,uv),
// (uv+1,uv+1). Colour is 0xFFFFFFFF on all four (the -1
// stored at +0x10 of each vertex). The primitive call's
// result is dropped and 1 is returned unconditionally.
int32 Im2DRenderQuad(float x1, float y1, float x2, float y2,
                     float z, float rhw, float uv) {
    const float uv1 = uv + 1.0f;
    RwOpenGLVertex vertices[4] = {
        {x1, y1, z, rhw, 0xFFFFFFFFu, uv, uv},
        {x1, y2, z, rhw, 0xFFFFFFFFu, uv, uv1},
        {x2, y1, z, rhw, 0xFFFFFFFFu, uv1, uv},
        {x2, y2, z, rhw, 0xFFFFFFFFu, uv1, uv1},
    };
    ext_im2dRenderPrimitive(4, vertices, 4);
    return 1;
}
