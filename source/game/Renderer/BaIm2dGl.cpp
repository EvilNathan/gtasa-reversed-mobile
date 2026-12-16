#include "BaIm2dGl.h"

#include "EmuMatrices.h" // emu_glMatrixMode/Push/Pop/LoadIdentity/
                         // Scalef/Scaled/Translated (canonical)
#include "ImplArrays.h"  // emu_ArraysReset/Vertex/Indices/
                         // VertexAttrib/DrawCurrent + GLenum
                         // (canonical)

// baim2dgl.cpp — see BaIm2dGl.h. All constants, call order
// and offsets TERAMATI from the disassembly/DWARF.

// dgGGlobals.curCamera (+0x00 of RwRwDeviceGlobals at
// 0x8900F8, defined in BaIntoGl.cpp); see header note.
extern void* dgGGlobalsCurCamera asm("dgGGlobals");

static RwDevice* GlobalDevice;   // 0x8900D0, :51
static GLenum PrimLookup[7];     // 0x8900D8, :45

// :130, external inline in the original (no symbol). Pops
// projection (0x1701), texture (0x1703), modelview (0x1700)
// in that order.
__attribute__((always_inline)) inline void
CleanUpScreenSpaceProjection() {
    emu_glMatrixMode(0x1701);
    emu_glPopMatrix();
    emu_glMatrixMode(0x1703);
    emu_glPopMatrix();
    emu_glMatrixMode(0x1700);
    emu_glPopMatrix();
}

// Shared attribute setup of the two submit functions
// (TERAMATI identical in both; factored here only — the
// original has no such helper, INFERENSI from the repeated
// sequence). GL_FLOAT 0x1406, GL_UNSIGNED_BYTE 0x1401.
static void SetupIm2DAttribs(RwOpenGLVertex* vertices,
                             int32 numVertices) {
    emu_ArraysVertex(vertices,
                     (GLuint)(numVertices * (int32)sizeof(RwOpenGLVertex)),
                     (GLuint)numVertices,
                     (GLuint)sizeof(RwOpenGLVertex));
    emu_ArraysVertexAttrib(0, 3, 0x1406, 0, 0);
    emu_ArraysVertexAttrib(3, 4, 0x1401, 1, 0x10);
    emu_ArraysVertexAttrib(1, 2, 0x1406, 0, 0x14);
}

// :191, 0x23E9C0 (static).
static RwBool OpenGLIm2DRenderPrimitive(RwPrimitiveType primType,
                                        RwOpenGLVertex* vertices,
                                        int32 numVertices) {
    SetupScreenSpaceProjection();
    emu_ArraysReset();
    SetupIm2DAttribs(vertices, numVertices);
    emu_ArraysDrawCurrent(PrimLookup[(int32)primType]);
    CleanUpScreenSpaceProjection();
    return 1;
}

// :228, 0x23EA8C (static). GL_UNSIGNED_SHORT 0x1403.
static RwBool OpenGLIm2DRenderIndexedPrimitive(
    RwPrimitiveType primType, RwOpenGLVertex* vertices,
    int32 numVertices, RwImVertexIndex* indices,
    int32 numIndices) {
    SetupScreenSpaceProjection();
    emu_ArraysReset();
    emu_ArraysIndices(indices, 0x1403, (GLuint)numIndices);
    SetupIm2DAttribs(vertices, numVertices);
    emu_ArraysDrawCurrent(PrimLookup[(int32)primType]);
    CleanUpScreenSpaceProjection();
    return 1;
}

// :62, 0x23EBD4 (static). rwPRIMTYPELINELIST = 1.
static RwBool OpenGLIm2DRenderLine(RwOpenGLVertex* verts,
                                   int32 numVerts, int32 vert1,
                                   int32 vert2) {
    RwImVertexIndex indices[2] = {(RwImVertexIndex)vert1,
                                  (RwImVertexIndex)vert2};
    ((RwIm2DRenderIndexedPrimitiveFunction)
         GlobalDevice->fpIm2DRenderIndexedPrimitive)(
        (RwPrimitiveType)1, verts, numVerts, indices, 2);
    return 1;
}

// :79, 0x23EC24 (static). rwPRIMTYPETRILIST = 3.
static RwBool OpenGLIm2DRenderTriangle(RwOpenGLVertex* verts,
                                       int32 numVerts, int32 vert1,
                                       int32 vert2, int32 vert3) {
    RwImVertexIndex indices[3] = {(RwImVertexIndex)vert1,
                                  (RwImVertexIndex)vert2,
                                  (RwImVertexIndex)vert3};
    ((RwIm2DRenderIndexedPrimitiveFunction)
         GlobalDevice->fpIm2DRenderIndexedPrimitive)(
        (RwPrimitiveType)3, verts, numVerts, indices, 3);
    return 1;
}

// :259, 0x23E9A0.
void _rwOpenGLIm2DSetSubmitFuncs() {
    GlobalDevice->fpIm2DRenderPrimitive =
        (void*)&OpenGLIm2DRenderPrimitive;
    GlobalDevice->fpIm2DRenderIndexedPrimitive =
        (void*)&OpenGLIm2DRenderIndexedPrimitive;
}

// :280, 0x23EB78. Empty (single ret).
void _rwOpenGLIm2DSetVertexFuncs(RwBool, RwBool, RwBool) {}

// :298, 0x23EB7C.
void _rwOpenGLIm2DOpen(RwDevice* device) {
    GlobalDevice = device;
    PrimLookup[0] = 0; // rwPRIMTYPENAPRIMTYPE -> GL_POINTS
    PrimLookup[1] = 1; // LINELIST -> GL_LINES
    PrimLookup[2] = 3; // POLYLINE -> GL_LINE_STRIP
    PrimLookup[3] = 4; // TRILIST -> GL_TRIANGLES
    PrimLookup[4] = 5; // TRISTRIP -> GL_TRIANGLE_STRIP
    PrimLookup[5] = 6; // TRIFAN -> GL_TRIANGLE_FAN
    PrimLookup[6] = 0; // POINTLIST -> GL_POINTS
    device->fpIm2DRenderLine = (void*)&OpenGLIm2DRenderLine;
    device->fpIm2DRenderTriangle =
        (void*)&OpenGLIm2DRenderTriangle;
    device->fpIm2DRenderPrimitive =
        (void*)&OpenGLIm2DRenderPrimitive;
    device->fpIm2DRenderIndexedPrimitive =
        (void*)&OpenGLIm2DRenderIndexedPrimitive;
}

// :333, 0x23EC78. Empty (single ret).
void _rwOpenGLIm2DClose() {}

// :96, 0x23EC7C.
void SetupScreenSpaceProjection() {
    emu_glMatrixMode(0x1701); // GL_PROJECTION
    emu_glPushMatrix();
    emu_glLoadIdentity();
    if (dgGGlobalsCurCamera) {
        // RwCamera::frameBuffer +0x80.
        RwRaster* frameBuffer = *(RwRaster**)((uint8*)
                                                  dgGGlobalsCurCamera +
                                              0x80);
        RwRaster* rasterParent = frameBuffer;
        while (rasterParent->parent != rasterParent)
            rasterParent = rasterParent->parent;
        (void)rasterParent; // walked, then discarded (quirk)
        // RwRaster::cType +0x2C.
        if (((uint8*)frameBuffer)[0x2C] == 5)
            emu_glScalef(1.0f, -1.0f, 1.0f);
        emu_glScaled(2.0 / (double)frameBuffer->width,
                     -2.0 / (double)frameBuffer->height, 1.0);
        emu_glTranslated((double)frameBuffer->width * -0.5,
                         (double)frameBuffer->height * -0.5, 0.0);
    }
    emu_glMatrixMode(0x1703); // view stack (nonstandard mode)
    emu_glPushMatrix();
    emu_glLoadIdentity();
    emu_glMatrixMode(0x1700); // GL_MODELVIEW
    emu_glPushMatrix();
    emu_glLoadIdentity();
}
