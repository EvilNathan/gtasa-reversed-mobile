// Host tests for EmuImmRendering (reversed, not
// device-verified). Unreversed externals are stubbed
// strong here. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#include "../source/game/Renderer/EmuImmRendering.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong stubs for unreversed externals -----------------
uint32 curEmulatorStateFlags asm("curEmulatorStateFlags");
alignas(16) static char g_queue[0x440];
alignas(16) static char g_stream[0x1000];
void* renderQueuePtr asm("renderQueue");
RQShader* EmuShader::curSelectedShader;

static int g_flush, g_setDesc, g_draw;
static const void* g_setPtr;
static uint32 g_setSize;
static void (*g_setCb)();
static RQVertexBufferDescription g_desc;
static RQShader* g_drawShader;
static int g_drawMode;
static uint32 g_drawFirst, g_drawCount;
static GLenum g_modeArg;

void StubFlush() asm("_ZN11RenderQueue5FlushEv");
void StubFlush() { g_flush++; }
void StubSet(const void*, uint32, void (*)())
    asm("_ZN14RQVertexBuffer3SetEPKvjPFvvE");
void StubSet(const void* p, uint32 n, void (*cb)()) {
    g_setPtr = p;
    g_setSize = n;
    g_setCb = cb;
}
void StubSetDesc(const RQVertexBufferDescription&)
    asm("_Z16RQSetDescriptionRK25RQVertexBufferDescription");
void StubSetDesc(const RQVertexBufferDescription& d) {
    g_setDesc++;
    g_desc = d;
}
RQDrawMode StubMode(GLenum) asm("_Z14GLDrawModeToRQj");
RQDrawMode StubMode(GLenum m) {
    g_modeArg = m;
    return RDM_TriStrip;
}
void StubDraw(RQShader*, RQDrawMode, uint32, uint32)
    asm("_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj");
void StubDraw(RQShader* s, RQDrawMode m, uint32 f, uint32 c) {
    g_draw++;
    g_drawShader = s;
    g_drawMode = m;
    g_drawFirst = f;
    g_drawCount = c;
}

template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}
static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_stream, 0, sizeof(g_stream));
    QField<char*>(0x400) = g_stream + sizeof(g_stream);
    QField<char*>(0x418) = g_stream;
    QField<char*>(0x420) = g_stream;
    renderQueuePtr = g_queue;
    g_flush = g_setDesc = g_draw = 0;
}
static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-6f;
}

int main() {
    ResetQueue();
    // Getters point at distinct arrays / globals.
    CHECK(GetImmediateVertexArray() !=
          GetImmediateColorArray());
    CHECK(GetImmediateTexCoordArray() !=
          GetImmediateNormalArray());
    CHECK(GetGlobalColor() != nullptr);
    CHECK(*GetGlobalColorDirty()); // starts true

    // Color4 outside Begin: global path, dirty only on
    // change; 32677 divisor quirk for short.
    *GetGlobalColorDirty() = false;
    emu_glColor4s(32677, 0, -32677, 16338);
    CHECK(Near(GetGlobalColor()[0], 1.0f));
    CHECK(Near(GetGlobalColor()[2], -1.0f));
    CHECK(*GetGlobalColorDirty());
    *GetGlobalColorDirty() = false;
    emu_glColor4s(32677, 0, -32677, 16338); // unchanged
    CHECK(!*GetGlobalColorDirty());
    const uint8 ub[4] = {255, 0, 128, 255};
    emu_glColor4ubv(ub);
    CHECK(Near(GetGlobalColor()[0], 1.0f));
    CHECK(Near(GetGlobalColor()[2], 128.0f / 255.0f));
    emu_glColor4b(127, -127, 0, 127);
    CHECK(Near(GetGlobalColor()[1], -1.0f));
    const double dv[4] = {0.5, 0.25, 0.125, 1.0};
    emu_glColor4dv(dv);
    CHECK(Near(GetGlobalColor()[0], 0.5f));
    emu_glColor4us(65535, 0, 0, 65535);
    CHECK(Near(GetGlobalColor()[0], 1.0f));
    // Color3 outside Begin still appends (quirk).
    emu_glColor3ub(1, 2, 3);
    CHECK(GetImmediateColorArray()->used == 4);
    CHECK(GetImmediateColorArray()->count == 4);
    CHECK(GetImmediateColorArray()->format == VAF_UByte);
    const uint8* cdata =
        (const uint8*)GetImmediateColorArray()->data;
    CHECK(cdata[0] == 1 && cdata[3] == 0xFF); // alpha max

    // Begin resets used/stride/format, sets flag + mode.
    emu_glBegin(0x0004); // GL_TRIANGLES
    CHECK(curEmulatorStateFlags & 0x40000000u);
    CHECK(GetImmediateColorArray()->used == 0);
    CHECK(GetImmediateColorArray()->stride == 0);

    emu_glVertex3f(1, 2, 3);
    const float v2[2] = {4, 5};
    emu_glVertex2fv(v2); // stale stride 12, writes 2 floats
    CHECK(GetImmediateVertexArray()->used == 24);
    CHECK(GetImmediateVertexArray()->count == 3);
    const float* vdata =
        (const float*)GetImmediateVertexArray()->data;
    CHECK(vdata[0] == 1 && vdata[2] == 3 && vdata[3] == 4);
    emu_glTexCoord2f(0.5f, 0.25f);
    emu_glNormal3b(1, -1, 0);
    CHECK(GetImmediateNormalArray()->stride == 3);
    CHECK(GetImmediateNormalArray()->format == VAF_Byte);
    emu_glColor4f(1, 0, 0, 1);
    emu_glColor4f(0, 1, 0, 1);
    CHECK(GetImmediateColorArray()->used == 32);
    // Global untouched inside Begin.
    CHECK(Near(GetGlobalColor()[0], 1.0f));

    // EndInternal: desc, Set(nullptr,total,QueueImmCPUData),
    // draw count = vertex used/stride.
    emu_glEndInternal();
    CHECK(!(curEmulatorStateFlags & 0x40000000u));
    CHECK(g_flush == 0);
    CHECK(g_setPtr == nullptr);
    CHECK(g_setCb == &QueueImmCPUData);
    // total = 24 vertex + 8 tex + 3 normal + 32 color
    CHECK(g_setSize == 67);
    CHECK(g_setDesc == 1);
    CHECK(g_desc.attributes[VAT_Position].enabled);
    CHECK(g_desc.attributes[VAT_Position].count == 3);
    CHECK(g_desc.attributes[VAT_Position].offset == 0);
    CHECK(g_desc.attributes[VAT_TexCoord].offset == 24);
    CHECK(g_desc.attributes[VAT_Normal].offset == 32);
    CHECK(g_desc.attributes[VAT_Normal].normalized);
    CHECK(g_desc.attributes[VAT_Color].offset == 35);
    CHECK(!g_desc.attributes[VAT_Color].normalized);
    CHECK(g_modeArg == 0x0004);
    CHECK(g_draw == 1 && g_drawMode == RDM_TriStrip);
    CHECK(g_drawFirst == 0 && g_drawCount == 2);

    // QueueImmCPUData: align8, memcpy each, align4 advance.
    QField<char*>(0x420) = g_stream + 1;
    QueueImmCPUData();
    // start aligned to +8; vertex 24 -> +32, tex 8 -> +40,
    // normal 3 -> align4 4 -> +44, color 32 -> +76,
    // final align8 -> +80.
    CHECK(QField<char*>(0x420) == g_stream + 80);
    CHECK(std::memcmp(g_stream + 8, vdata, 24) == 0);

    // Growth: many vertices, capacity = 3*needed/2 steps.
    emu_glBegin(0x0005);
    for (int i = 0; i < 100; i++)
        emu_glVertex3f((float)i, 0, 0);
    CHECK(GetImmediateVertexArray()->used == 1200);
    CHECK(GetImmediateVertexArray()->capacity >= 1200);
    const float* big =
        (const float*)GetImmediateVertexArray()->data;
    CHECK(big[99 * 3] == 99.0f);
    // Disabled attributes in desc: only enabled cleared.
    emu_glEndInternal();
    CHECK(g_desc.attributes[VAT_Position].enabled);
    CHECK(!g_desc.attributes[VAT_TexCoord].enabled);
    CHECK(!g_desc.attributes[VAT_Color].enabled);
    CHECK(g_drawCount == 100);

    // Flush when queue nearly full.
    ResetQueue();
    QField<char*>(0x400) = g_stream + 16;
    emu_glBegin(0x0004);
    emu_glVertex2f(0, 0);
    emu_glEndInternal();
    CHECK(g_flush == 1);

    // Representative remaining families (v + scalar).
    emu_glBegin(0x0004);
    const int16 s3[3] = {1, 2, 3};
    emu_glVertex3sv(s3);
    CHECK(GetImmediateVertexArray()->format == VAF_Short);
    emu_glTexCoord1d(0.5);
    emu_glTexCoord4s(1, 2, 3, 4); // stale stride 4
    const float n3[3] = {0, 1, 0};
    emu_glNormal3fv(n3);
    const int8 cb[3] = {5, 6, 7};
    emu_glColor3bv(cb);
    const uint8* cd2 =
        (const uint8*)GetImmediateColorArray()->data;
    CHECK(cd2[3] == 0x7F);
    emu_glColor3f(0.1f, 0.2f, 0.3f); // stale stride 4
    emu_glEndInternal();

    // GLTypeToRQ arithmetic.
    CHECK(GLTypeToRQ(0x1400) == VAF_Byte);
    CHECK(GLTypeToRQ(0x1401) == VAF_UByte);
    CHECK(GLTypeToRQ(0x1402) == VAF_Short);
    CHECK(GLTypeToRQ(0x1403) == VAF_UShort);
    CHECK(GLTypeToRQ(0x1406) == VAF_Float); // GL_FLOAT: >>2 != 0x500
    CHECK(GLTypeToRQ(0x1234) == VAF_Float);
    emu_glColorMaterial(0x0404, 0x1200); // no-op

    // Shutdown frees + zeroes used/stride, keeps capacity.
    int32 cap = GetImmediateVertexArray()->capacity;
    emu_ShutdownImm();
    CHECK(GetImmediateVertexArray()->data == nullptr);
    CHECK(GetImmediateVertexArray()->used == 0);
    CHECK(GetImmediateVertexArray()->stride == 0);
    CHECK(GetImmediateVertexArray()->capacity == cap);
    emu_ShutdownImm(); // double shutdown safe

    // Every ledger symbol is defined (addresses taken).
    const void* syms[] = {
        (const void*)&GetGlobalColor,
        (const void*)&emu_glBegin,
        (const void*)&QueueImmCPUData,
        (const void*)&emu_glEndInternal,
        (const void*)&emu_glColor3b,
        (const void*)&emu_glColor4usv,
        (const void*)&emu_glTexCoord1dv,
        (const void*)&emu_glTexCoord4sv,
        (const void*)&emu_glVertex2d,
        (const void*)&emu_glVertex4sv,
        (const void*)&emu_glNormal3s,
        (const void*)&emu_glNormal3dv,
        (const void*)&GLTypeToRQ,
        (const void*)&emu_glColorMaterial,
        (const void*)&emu_ShutdownImm,
    };
    for (const void* p : syms)
        CHECK(p != nullptr);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures ? 1 : 0;
}
