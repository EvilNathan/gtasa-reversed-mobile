// RwImmediate — RWMBR/SDK/src/plcore/baimmedi.cpp, 8 functions.
// See RwImmediate.h for status, the hash caveat, and quirks.
// Every body is the disassembly at its ledger address: load
// RwEngineInstance (GOT 0x84F318 -> 0x89A358), reach
// dOpenDevice at RwGlobals+0x18, read/call the slot. The
// fp* slots are void* in the canonical RwDevice.h, so the
// casts happen here (RwIm2D*Function typedefs from
// BaIm2dGl.h, DWARF badevice.h).
#include "RwImmediate.h"

// baerr.cpp, not yet reversed (ledger unmapped); declared
// here like RwTexture.cpp/RwClump.cpp do. Mangling TERAMATI:
// _Z8_rwerroriz / _Z10RwErrorSetP7RwError (PLT 0x22C620 /
// 0x21C910 in RwRenderStateSet's error path).
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

namespace {
RwGlobals* Engine() {
    return static_cast<RwGlobals*>(RwEngineInstance);
}
} // namespace

// 0x27D640: ldr s0, [globals, #0x28] (dOpenDevice.
// zBufferNear); ret. No checks.
float RwIm2DGetNearScreenZ() {
    return Engine()->dOpenDevice.zBufferNear;
}

// 0x27D654: ldr s0, [globals, #0x2C] (zBufferFar); ret.
float RwIm2DGetFarScreenZ() {
    return Engine()->dOpenDevice.zBufferFar;
}

// 0x27D668: cbz curCamera -> error path; else
// br [globals, #0x30] (fpRenderStateSet) with w0/x1
// untouched. Error path stores pluginID=0 first, then
// errorCode=_rwerror(0x10) (no varargs), RwErrorSet, ret 0.
RwBool RwRenderStateSet(RwRenderState state, void* value) {
    RwGlobals* globals = Engine();
    if (globals->curCamera == nullptr) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(0x10);
        RwErrorSet(&error);
        return 0;
    }
    using Fn = RwBool (*)(RwRenderState, void*);
    return reinterpret_cast<Fn>(
        globals->dOpenDevice.fpRenderStateSet)(state, value);
}

// 0x27D6B8: br [globals, #0x38] (fpRenderStateGet). Unlike
// Set, no curCamera check (quirk).
RwBool RwRenderStateGet(RwRenderState state, void* value) {
    using Fn = RwBool (*)(RwRenderState, void*);
    return reinterpret_cast<Fn>(
        Engine()->dOpenDevice.fpRenderStateGet)(state, value);
}

// 0x27D6CC: br [globals, #0x40] (fpIm2DRenderLine), args
// x0/w1/w2/w3 forwarded unchanged.
RwBool RwIm2DRenderLine(RwOpenGLVertex* verts, int32 numVerts,
                        int32 vert1, int32 vert2) {
    return reinterpret_cast<RwIm2DRenderLineFunction>(
        Engine()->dOpenDevice.fpIm2DRenderLine)(verts, numVerts,
                                                vert1, vert2);
}

// 0x27D6E0: br [globals, #0x48] (fpIm2DRenderTriangle).
RwBool RwIm2DRenderTriangle(RwOpenGLVertex* verts, int32 numVerts,
                            int32 vert1, int32 vert2, int32 vert3) {
    return reinterpret_cast<RwIm2DRenderTriangleFunction>(
        Engine()->dOpenDevice.fpIm2DRenderTriangle)(
        verts, numVerts, vert1, vert2, vert3);
}

// 0x27D6F4: br [globals, #0x50] (fpIm2DRenderPrimitive).
RwBool RwIm2DRenderPrimitive(RwPrimitiveType primType,
                             RwOpenGLVertex* vertices,
                             int32 numVertices) {
    return reinterpret_cast<RwIm2DRenderPrimitiveFunction>(
        Engine()->dOpenDevice.fpIm2DRenderPrimitive)(
        primType, vertices, numVertices);
}

// 0x27D708: br [globals, #0x58]
// (fpIm2DRenderIndexedPrimitive).
RwBool RwIm2DRenderIndexedPrimitive(RwPrimitiveType primType,
                                    RwOpenGLVertex* vertices,
                                    int32 numVertices,
                                    uint16* indices,
                                    int32 numIndices) {
    return reinterpret_cast<RwIm2DRenderIndexedPrimitiveFunction>(
        Engine()->dOpenDevice.fpIm2DRenderIndexedPrimitive)(
        primType, vertices, numVertices, indices, numIndices);
}
