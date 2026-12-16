// Host tests for BaIm2dGl (baim2dgl.cpp). No device, no game
// process. Already-reversed externals (emu_Arrays*,
// emu_gl*, dgGGlobals) get weak recording stubs up front so
// this TU links standalone; the strong definitions in their
// own TUs win when linked into the library.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/BaIm2dGl.h"
#include "../source/game/Renderer/EmuMatrices.h"
#include "../source/game/Renderer/ImplArrays.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int IndexOf(const std::string& s) {
    for (size_t i = 0; i < g_log.size(); ++i)
        if (g_log[i] == s)
            return (int)i;
    return -1;
}

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) void* dgGGlobals = nullptr;
__attribute__((weak)) void emu_ArraysReset() { Log("Reset"); }
__attribute__((weak)) void emu_ArraysVertex(void* v, GLuint size,
                                             GLuint count,
                                             GLuint stride) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Vertex %p %u %u %u", v, size,
                  count, stride);
    Log(buf);
}
__attribute__((weak)) void emu_ArraysIndices(void* idx, GLenum type,
                                              GLuint count) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Indices %p %x %u", idx, type,
                  count);
    Log(buf);
    // Record index values for the line/triangle checks.
    uint16* p = (uint16*)idx;
    for (GLuint i = 0; i < count; ++i) {
        std::snprintf(buf, sizeof(buf), "Idx %u", p[i]);
        Log(buf);
    }
}
__attribute__((weak)) void emu_ArraysVertexAttrib(GLuint index,
                                                   int32 size,
                                                   GLenum type,
                                                   GLboolean norm,
                                                   int32 offset) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Attrib %u %d %x %d %d", index,
                  size, type, (int)norm, offset);
    Log(buf);
}
__attribute__((weak)) void emu_ArraysDrawCurrent(GLenum mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Draw %u", mode);
    Log(buf);
}
__attribute__((weak)) void emu_glMatrixMode(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Mode %x", mode);
    Log(buf);
}
__attribute__((weak)) void emu_glPushMatrix() { Log("Push"); }
__attribute__((weak)) void emu_glPopMatrix() { Log("Pop"); }
__attribute__((weak)) void emu_glLoadIdentity() { Log("Identity"); }
__attribute__((weak)) void emu_glScalef(float x, float y, float z) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Scalef %g %g %g", x, y, z);
    Log(buf);
}
__attribute__((weak)) void emu_glScaled(double x, double y,
                                         double z) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Scaled %.17g %.17g %.17g", x, y,
                  z);
    Log(buf);
}
__attribute__((weak)) void emu_glTranslated(double x, double y,
                                             double z) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Translated %.17g %.17g %.17g",
                  x, y, z);
    Log(buf);
}

int main() {
    RwDevice device;
    std::memset(&device, 0, sizeof(device));
    RwOpenGLVertex verts[4];
    std::memset(verts, 0, sizeof(verts));

    // Empty functions: no log, no crash.
    _rwOpenGLIm2DSetVertexFuncs(1, 1, 1);
    _rwOpenGLIm2DClose();
    CHECK(g_log.empty());

    // Open installs all four slots.
    _rwOpenGLIm2DOpen(&device);
    CHECK(device.fpIm2DRenderLine != nullptr);
    CHECK(device.fpIm2DRenderTriangle != nullptr);
    CHECK(device.fpIm2DRenderPrimitive != nullptr);
    CHECK(device.fpIm2DRenderIndexedPrimitive != nullptr);

    // SetSubmitFuncs reinstalls the two submit slots (same
    // pointers Open installed).
    void* prim = device.fpIm2DRenderPrimitive;
    void* indexed = device.fpIm2DRenderIndexedPrimitive;
    device.fpIm2DRenderPrimitive = nullptr;
    device.fpIm2DRenderIndexedPrimitive = nullptr;
    _rwOpenGLIm2DSetSubmitFuncs();
    CHECK(device.fpIm2DRenderPrimitive == prim);
    CHECK(device.fpIm2DRenderIndexedPrimitive == indexed);

    // RenderPrimitive, no current camera: projection/texture/
    // modelview push+identity, attribs 0/3/1, PrimLookup[3]=4,
    // then pops in 1701/1703/1700 order.
    g_log.clear();
    auto renderPrim = (RwIm2DRenderPrimitiveFunction)
        device.fpIm2DRenderPrimitive;
    CHECK(renderPrim((RwPrimitiveType)3, verts, 4) == 1);
    CHECK(IndexOf("Mode 1701") == 0);
    CHECK(IndexOf("Push") == 1);
    CHECK(IndexOf("Identity") == 2);
    CHECK(IndexOf("Mode 1703") == 3);
    CHECK(IndexOf("Mode 1700") == 6);
    CHECK(IndexOf("Reset") == 9);
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Vertex %p 112 4 28",
                  (void*)verts);
    CHECK(IndexOf(buf) == 10);
    CHECK(IndexOf("Attrib 0 3 1406 0 0") == 11);
    CHECK(IndexOf("Attrib 3 4 1401 1 16") == 12);
    CHECK(IndexOf("Attrib 1 2 1406 0 20") == 13);
    CHECK(IndexOf("Draw 4") == 14);
    CHECK(IndexOf("Mode 1701") >= 0 &&
          g_log[15] == "Mode 1701" && g_log[16] == "Pop" &&
          g_log[17] == "Mode 1703" && g_log[18] == "Pop" &&
          g_log[19] == "Mode 1700" && g_log[20] == "Pop");
    CHECK(g_log.size() == 21);

    // PrimLookup for every RwPrimitiveType.
    const unsigned expect[7] = {0, 1, 3, 4, 5, 6, 0};
    for (int i = 0; i < 7; ++i) {
        g_log.clear();
        CHECK(renderPrim((RwPrimitiveType)i, verts, 1) == 1);
        std::snprintf(buf, sizeof(buf), "Draw %u", expect[i]);
        CHECK(IndexOf(buf) >= 0);
    }

    // RenderIndexedPrimitive: indices first (GL_UNSIGNED_SHORT),
    // then vertices/attribs, draw mode from PrimLookup[4]=5.
    g_log.clear();
    RwImVertexIndex idx[3] = {2, 0, 1};
    auto renderIndexed = (RwIm2DRenderIndexedPrimitiveFunction)
        device.fpIm2DRenderIndexedPrimitive;
    CHECK(renderIndexed((RwPrimitiveType)4, verts, 4, idx, 3) == 1);
    std::snprintf(buf, sizeof(buf), "Indices %p 1403 3", (void*)idx);
    CHECK(IndexOf(buf) == 10);
    CHECK(IndexOf("Draw 5") > IndexOf("Attrib 1 2 1406 0 20"));

    // RenderLine: prim 1 (draw 1), indices truncated to uint16,
    // always returns 1.
    g_log.clear();
    auto renderLine = (RwIm2DRenderLineFunction)
        device.fpIm2DRenderLine;
    CHECK(renderLine(verts, 4, 0x10002, 3) == 1);
    CHECK(IndexOf("Idx 2") >= 0);
    CHECK(IndexOf("Idx 3") >= 0);
    CHECK(IndexOf("Draw 1") >= 0);

    // RenderTriangle: prim 3 (draw 4), three indices.
    g_log.clear();
    auto renderTri = (RwIm2DRenderTriangleFunction)
        device.fpIm2DRenderTriangle;
    CHECK(renderTri(verts, 4, 0, 1, 0x1FFFF) == 1);
    CHECK(IndexOf("Idx 65535") >= 0);
    CHECK(IndexOf("Draw 4") >= 0);

    // SetupScreenSpaceProjection with a current camera whose
    // frameBuffer is a sub-raster (parent = self-parented
    // root): dimensions/cType come from frameBuffer itself.
    alignas(16) static uint8 camStorage[0x1B0];
    std::memset(camStorage, 0, sizeof(camStorage));
    RwRaster root;
    RwRaster fb;
    std::memset(&root, 0, sizeof(root));
    std::memset(&fb, 0, sizeof(fb));
    root.parent = &root;
    root.width = 999;
    root.height = 888;
    fb.parent = &root;
    fb.width = 320;
    fb.height = 240;
    ((uint8*)&fb)[0x2C] = 5; // cType
    *(RwRaster**)(camStorage + 0x80) = &fb;
    dgGGlobals = camStorage;

    g_log.clear();
    SetupScreenSpaceProjection();
    CHECK(IndexOf("Scalef 1 -1 1") == 3);
    std::snprintf(buf, sizeof(buf), "Scaled %.17g %.17g %.17g",
                  2.0 / 320.0, -2.0 / 240.0, 1.0);
    CHECK(IndexOf(buf) == 4);
    std::snprintf(buf, sizeof(buf), "Translated %.17g %.17g %.17g",
                  -160.0, -120.0, 0.0);
    CHECK(IndexOf(buf) == 5);
    CHECK(g_log[6] == "Mode 1703");
    CHECK(g_log[9] == "Mode 1700");

    // cType != 5: no Scalef.
    ((uint8*)&fb)[0x2C] = 4;
    g_log.clear();
    SetupScreenSpaceProjection();
    CHECK(IndexOf("Scalef 1 -1 1") == -1);
    CHECK(g_log.size() == 11);

    dgGGlobals = nullptr;
    if (failures == 0)
        std::printf("test_ba_im2d_gl: all checks passed\n");
    return failures ? 1 : 0;
}
