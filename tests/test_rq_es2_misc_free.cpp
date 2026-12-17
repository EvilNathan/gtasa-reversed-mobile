// Host tests for RQES2Misc free functions (reversed, not
// device-verified). ES2InitTextures (reversed in
// RQES2Texture.cpp) is stubbed weak; OS_SystemChip /
// OS_ScreenSwapBuffers (unreversed) and the GL imports are
// stubbed strong. RQCaps/RQMaxBones/rqVendor/rqRenderer
// are the real definitions from RQES2MiscFree.cpp. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs
// (strdup/free/strstr/strcmp are the real libc ones).

#include "../source/game/Renderer/RQES2MiscFree.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stub for the reversed external ------------------------
static int g_initTextures;
__attribute__((weak)) void StubInitTextures()
    asm("_Z15ES2InitTexturesv");
__attribute__((weak)) void StubInitTextures() { g_initTextures++; }

// ---- strong stubs for unreversed externals ----------------------
static int32 g_chip;
int32 StubSystemChip() asm("_Z13OS_SystemChipv");
int32 StubSystemChip() { return g_chip; }
static int g_swapBuffers;
void StubSwapBuffers() asm("_Z20OS_ScreenSwapBuffersv");
void StubSwapBuffers() { g_swapBuffers++; }

// ---- recording GL stubs -----------------------------------------
static const char* g_vendor = "";
static const char* g_renderer = "";
static const char* g_extensions = "";
static int32 g_maxUniformVectors;
static std::vector<std::string> g_calls;
static float g_polyFactor, g_polyUnits;
extern "C" {
uint32 glGetError() {
    g_calls.push_back("glGetError");
    return 0x500;
}
void glFrontFace(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "glFrontFace(%x)", mode);
    g_calls.push_back(buf);
}
const char* glGetString(uint32 name) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "glGetString(%x)", name);
    g_calls.push_back(buf);
    if (name == 0x1F00)
        return g_vendor;
    if (name == 0x1F01)
        return g_renderer;
    return g_extensions;
}
void glHint(uint32 target, uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "glHint(%x,%x)", target, mode);
    g_calls.push_back(buf);
}
void glGetIntegerv(uint32 pname, int32* params) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "glGetIntegerv(%x,%d)", pname,
                  *params); // pre-seeded value is observable
    g_calls.push_back(buf);
    *params = g_maxUniformVectors;
}
void glPolygonOffset(float factor, float units) {
    g_polyFactor = factor;
    g_polyUnits = units;
    g_calls.push_back("glPolygonOffset");
}
} // extern "C"

static bool HasCall(const char* call) {
    for (auto& c : g_calls)
        if (c == call)
            return true;
    return false;
}

static void ResetState() {
    std::memset(RQCaps, 0, sizeof(RQCaps));
    RQMaxBones = -777;
    rqVendor = rqRenderer = nullptr;
    g_calls.clear();
    g_initTextures = 0;
    g_chip = 19; // UnknownAndroid: no LowMemory/SlowGPU
    g_maxUniformVectors = 224; // (224-32)/3 = 64
}

int main() {
    char stream[16] = {};
    char* p = stream;

    // ---- full-featured Adreno 320 ------------------------------
    ResetState();
    g_vendor = "Qualcomm";
    g_renderer = "Adreno (TM) 320";
    g_extensions =
        "GL_OES_depth24 GL_OES_packed_depth_stencil "
        "GL_NV_depth_nonlinear "
        "GL_EXT_texture_compression_dxt1 "
        "GL_AMD_compressed_ATC_texture "
        "GL_IMG_texture_compression_pvrtc GL_OES_rgb8_rgba8 "
        "GL_EXT_texture_filter_anisotropic GL_QCOM_alpha_test "
        "GL_QCOM_binning_control";
    RQCaps[RQC_VertexState] = true; // cleared by init
    RQCaps[RQC_PS3] = true;         // never touched
    RQ_Command_rqInit(p);
    CHECK(p == stream); // cursor untouched (quirk)
    CHECK(RQGetVendor() && std::strcmp(RQGetVendor(), "Qualcomm") == 0);
    CHECK(RQGetRenderer() &&
          std::strcmp(RQGetRenderer(), "Adreno (TM) 320") == 0);
    CHECK(RQGetVendor() != g_vendor); // strdup copy
    for (int i : {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 12})
        CHECK(RQCaps[i]);
    CHECK(!RQCaps[RQC_LowMemory]);   // chip 19
    CHECK(!RQCaps[RQC_VertexState]); // cleared by init
    CHECK(!RQCaps[RQC_IsMali]);
    CHECK(!RQCaps[RQC_SlowGPU]); // chip 19, no 225/540 match
    CHECK(RQCaps[RQC_PS3]);      // stale bit kept (quirk)
    CHECK(RQMaxBones == 64);
    CHECK(g_polyFactor == -10.0f && g_polyUnits == -1.0f); // PVR set
    CHECK(g_initTextures == 1);
    CHECK(g_calls.size() >= 6 && g_calls[0] == "glGetError" &&
          g_calls[1] == "glFrontFace(901)" &&
          g_calls[2] == "glGetString(1f00)" &&
          g_calls[3] == "glGetString(1f01)" &&
          g_calls[4] == "glGetString(1f03)");
    CHECK(HasCall("glHint(8fb0,8fb1)"));
    CHECK(HasCall("glGetIntegerv(8dfb,128)")); // pre-seeded 128
    RQ_Command_rqShutdown(p);
    CHECK(p == stream);
    // Pointers not nulled by shutdown (quirk): compare only,
    // never dereference the freed strings.
    CHECK(rqVendor != nullptr && rqRenderer != nullptr);

    // ---- bare Mali-like: no extensions, old chip ----------------
    ResetState();
    g_vendor = "ARM";
    g_renderer = "Mali-400 MP";
    g_extensions = "GL_OES_texture_npot";
    g_chip = 1;                  // <= 1: LowMemory + SlowGPU
    g_maxUniformVectors = 1024;  // (1024-32)/3 = 330 -> clamp 128
    RQ_Command_rqInit(p);
    CHECK(!RQCaps[RQC_Depth24] && !RQCaps[RQC_DXT] &&
          !RQCaps[RQC_ATC] && !RQCaps[RQC_PVR]);
    CHECK(RQCaps[RQC_IsMali]);    // no compressed format
    CHECK(RQCaps[RQC_LowMemory] && RQCaps[RQC_SlowGPU]);
    CHECK(RQMaxBones == 128);
    CHECK(g_polyFactor == -10.0f && g_polyUnits == -1.0f);
    CHECK(!HasCall("glHint(8fb0,8fb1)"));
    RQ_Command_rqShutdown(p);

    // ---- depth24 + DXT via s3tc: fine polygon offset ------------
    ResetState();
    g_vendor = "NVIDIA";
    g_renderer = "NVIDIA Tegra";
    g_extensions =
        "GL_OES_depth24 GL_EXT_texture_compression_s3tc";
    g_chip = -1; // unsigned > 1: no LowMemory
    g_maxUniformVectors = 32; // (32-32)/3 = 0
    RQ_Command_rqInit(p);
    CHECK(RQCaps[RQC_Depth24] && RQCaps[RQC_DXT]);
    CHECK(!RQCaps[RQC_IsMali] && !RQCaps[RQC_LowMemory]);
    CHECK(RQMaxBones == 0);
    CHECK(g_polyFactor == -0.15625f && g_polyUnits == -0.015625f);
    RQ_Command_rqShutdown(p);

    // ---- ATC "225" / PVR "540" slow-GPU probes ------------------
    ResetState();
    g_vendor = "Qualcomm";
    g_renderer = "Adreno (TM) 225";
    g_extensions = "GL_AMD_compressed_ATC_texture";
    g_maxUniformVectors = 20; // (20-32)/3 = -4, kept (no floor)
    RQ_Command_rqInit(p);
    CHECK(RQCaps[RQC_ATC] && RQCaps[RQC_IsAdreno320]);
    CHECK(RQCaps[RQC_SlowGPU]);
    CHECK(RQMaxBones == -4);
    RQ_Command_rqShutdown(p);

    ResetState();
    g_vendor = "Imagination";
    g_renderer = "PowerVR SGX 540";
    g_extensions = "GL_IMG_texture_compression_pvrtc";
    RQ_Command_rqInit(p);
    CHECK(RQCaps[RQC_PVR] && RQCaps[RQC_SlowGPU]);
    CHECK(!RQCaps[RQC_IsMali]);
    RQ_Command_rqShutdown(p);

    // ---- stale PVR bit suppresses IsMali (quirk) ----------------
    ResetState();
    g_vendor = "ARM";
    g_renderer = "Mali-T760";
    g_extensions = "";
    RQCaps[RQC_PVR] = true; // left over from a previous init
    RQ_Command_rqInit(p);
    CHECK(RQCaps[RQC_PVR]);     // never cleared
    CHECK(!RQCaps[RQC_IsMali]); // stale bit counts
    RQ_Command_rqShutdown(p);

    // ---- swap buffers / debug marker ----------------------------
    g_calls.clear();
    g_swapBuffers = 0;
    RQ_Command_rqSwapBuffers(p);
    CHECK(g_swapBuffers == 1 && p == stream);
    RQ_Command_rqDebugMarker(p);
    CHECK(p == stream);
    CHECK(g_calls.size() == 1 && g_calls[0] == "glHint(8192,1100)");

    if (failures == 0)
        std::printf("test_rq_es2_misc_free: all checks passed\n");
    return failures ? 1 : 0;
}
