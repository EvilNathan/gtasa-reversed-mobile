// Host tests for RQES2StateFree (reversed, not
// device-verified). GL/EGL imports are unreversed
// externals, stubbed strong. No libc/libm/std::/new/
// delete/vtable/typeinfo stubs.

#include "../source/game/Renderer/RQES2StateFree.h"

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

// ---- strong stubs for GL/EGL imports -----------------------------
static uint32 g_blend[2];
static int g_blendCalls;
static uint32 g_blendSep[4];
static int g_blendSepCalls;
static uint32 g_enableCap, g_disableCap, g_cullFace;
static int g_enableCalls, g_disableCalls, g_cullFaceCalls;
static uint32 g_alphaFunc;
static float g_alphaRef;
static int g_alphaCalls, g_eglCalls;

extern "C" {
void glBlendFunc(uint32 s, uint32 d) {
    g_blend[0] = s;
    g_blend[1] = d;
    g_blendCalls++;
}
void glBlendFuncSeparate(uint32 a, uint32 b, uint32 c, uint32 d) {
    g_blendSep[0] = a;
    g_blendSep[1] = b;
    g_blendSep[2] = c;
    g_blendSep[3] = d;
    g_blendSepCalls++;
}
void glEnable(uint32 cap) {
    g_enableCap = cap;
    g_enableCalls++;
}
void glDisable(uint32 cap) {
    g_disableCap = cap;
    g_disableCalls++;
}
void glCullFace(uint32 mode) {
    g_cullFace = mode;
    g_cullFaceCalls++;
}
static void FakeAlphaFunc(uint32 func, float ref) {
    g_alphaFunc = func;
    g_alphaRef = ref;
    g_alphaCalls++;
}
void* eglGetProcAddress(const char* name) {
    g_eglCalls++;
    CHECK(std::strcmp(name, "glAlphaFuncQCOM") == 0);
    return reinterpret_cast<void*>(&FakeAlphaFunc);
}
} // extern "C"

static char g_buf[64];
static void PutI32(int off, int32 v) {
    std::memcpy(g_buf + off, &v, 4);
}
static void PutF32(int off, float v) {
    std::memcpy(g_buf + off, &v, 4);
}

int main() {
    // GLFactorFromRQFactor: table + out-of-range quirk.
    const GLenum kExpect[10] = {0, 1, 0x300, 0x301, 0x302,
                                0x303, 0x304, 0x305, 0x306, 0x307};
    for (int i = 0; i < 10; i++)
        CHECK(GLFactorFromRQFactor(
                  static_cast<RQBlendFactor>(i)) == kExpect[i]);
    CHECK(GLFactorFromRQFactor(
              static_cast<RQBlendFactor>(10)) == 0);
    CHECK(GLFactorFromRQFactor(
              static_cast<RQBlendFactor>(-1)) == 0);

    // GLDepthFuncFromRQ.
    for (int i = 0; i < 8; i++)
        CHECK(GLDepthFuncFromRQ(static_cast<RQDepthFunc>(i)) ==
              0x200u + i);
    CHECK(GLDepthFuncFromRQ(static_cast<RQDepthFunc>(8)) == 0x207);
    CHECK(GLDepthFuncFromRQ(static_cast<RQDepthFunc>(-1)) == 0x207);

    // GLWOFromRQ: only 1 is CW.
    CHECK(GLWOFromRQ(WO_CCW) == 0x901);
    CHECK(GLWOFromRQ(WO_CW) == 0x900);
    CHECK(GLWOFromRQ(static_cast<RQWindingOrder>(2)) == 0x901);
    CHECK(GLWOFromRQ(static_cast<RQWindingOrder>(-1)) == 0x901);

    // rqBlendFunc normal + cursor advance.
    char* p = g_buf;
    PutI32(0, RBF_SrcAlpha);
    PutI32(4, RBF_InvSrcAlpha);
    RQ_Command_rqBlendFunc(p);
    CHECK(p == g_buf + 8);
    CHECK(g_blendCalls == 1 && g_blend[0] == 0x302 &&
          g_blend[1] == 0x303);
    // dst InvSrcColor with nonzero src: plain blend func.
    p = g_buf;
    PutI32(0, RBF_One);
    PutI32(4, RBF_InvSrcColor);
    RQ_Command_rqBlendFunc(p);
    CHECK(g_blendCalls == 2 && g_blend[0] == 1 &&
          g_blend[1] == 0x301 && g_blendSepCalls == 0);
    // dst InvSrcColor with src Zero: separate quirk.
    p = g_buf;
    PutI32(0, RBF_Zero);
    PutI32(4, RBF_InvSrcColor);
    RQ_Command_rqBlendFunc(p);
    CHECK(g_blendCalls == 2 && g_blendSepCalls == 1 &&
          g_blendSep[0] == 0 && g_blendSep[1] == 0x301 &&
          g_blendSep[2] == 1 && g_blendSep[3] == 1);
    // Out-of-range src also has factor 0: separate quirk.
    p = g_buf;
    PutI32(0, 99);
    PutI32(4, RBF_InvSrcColor);
    RQ_Command_rqBlendFunc(p);
    CHECK(g_blendSepCalls == 2);
    // Out-of-range dst -> factor 0.
    p = g_buf;
    PutI32(0, RBF_SrcColor);
    PutI32(4, -3);
    RQ_Command_rqBlendFunc(p);
    CHECK(g_blendCalls == 3 && g_blend[0] == 0x300 &&
          g_blend[1] == 0);

    // es2SetCull.
    cullEnabled = false;
    cullDisabled = false;
    curMode = RCM_None;
    es2SetCull(RCM_Back);
    CHECK(g_enableCalls == 1 && g_enableCap == 0xB44 &&
          cullEnabled && g_cullFaceCalls == 1 &&
          g_cullFace == 0x405 && curMode == RCM_Back);
    es2SetCull(RCM_Front); // already enabled: no toggle
    CHECK(g_enableCalls == 1 && g_cullFace == 0x404 &&
          curMode == RCM_Front);
    es2SetCull(RCM_All);
    CHECK(g_cullFace == 0x408 && curMode == RCM_All);
    // Invalid nonzero mode: stays enabled, no glCullFace.
    int faces = g_cullFaceCalls;
    es2SetCull(static_cast<RQCullMode>(7));
    CHECK(cullEnabled && g_cullFaceCalls == faces &&
          curMode == static_cast<RQCullMode>(7));
    es2SetCull(RCM_None);
    CHECK(g_disableCalls == 1 && g_disableCap == 0xB44 &&
          !cullEnabled && curMode == RCM_None);
    es2SetCull(RCM_None); // no-op toggle
    CHECK(g_disableCalls == 1);
    // cullDisabled blocks enabling.
    cullDisabled = true;
    es2SetCull(RCM_Back);
    CHECK(!cullEnabled && g_enableCalls == 1 &&
          curMode == RCM_Back);
    cullDisabled = false;
    es2SetCull(RCM_Back);
    CHECK(cullEnabled && g_enableCalls == 2);

    // rqSetAlphaTest: initial cache GL_NEVER/-1.
    int en = g_enableCalls, dis = g_disableCalls;
    p = g_buf;
    PutI32(0, RDF_Never);
    PutF32(4, 0.5f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(p == g_buf + 8);
    CHECK(g_alphaCalls == 0 && g_enableCalls == en &&
          g_disableCalls == dis && g_eglCalls == 1);
    // Enable + call.
    p = g_buf;
    PutI32(0, RDF_Greater);
    PutF32(4, 0.5f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(g_enableCalls == en + 1 && g_enableCap == 0xBC0 &&
          g_alphaCalls == 1 && g_alphaFunc == 0x204 &&
          g_alphaRef == 0.5f && g_eglCalls == 1);
    // Same func+ref: no-op.
    p = g_buf;
    PutI32(0, RDF_Greater);
    PutF32(4, 0.5f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(g_alphaCalls == 1 && g_enableCalls == en + 1);
    // Same func, new ref: re-enable + call.
    p = g_buf;
    PutI32(0, RDF_Greater);
    PutF32(4, 0.25f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(g_alphaCalls == 2 && g_alphaRef == 0.25f);
    // Out-of-range func -> GL_ALWAYS.
    p = g_buf;
    PutI32(0, 42);
    PutF32(4, 0.25f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(g_alphaCalls == 3 && g_alphaFunc == 0x207);
    // GL_NEVER: disable, ref cached as -1.
    p = g_buf;
    PutI32(0, RDF_Never);
    PutF32(4, 0.9f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(g_disableCalls == dis + 1 && g_disableCap == 0xBC0 &&
          g_alphaCalls == 3);
    p = g_buf;
    PutI32(0, RDF_Never);
    PutF32(4, 0.1f);
    RQ_Command_rqSetAlphaTest(p);
    CHECK(g_disableCalls == dis + 1); // already NEVER: no-op

    if (failures == 0)
        std::printf("test_rq_es2_state_free: all checks pass\n");
    return failures != 0;
}
