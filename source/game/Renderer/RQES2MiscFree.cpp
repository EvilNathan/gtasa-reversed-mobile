#include "RQES2MiscFree.h"

#include <cstdlib>
#include <cstring>

// RQES2Misc free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept
// and noted in the header. GL entry points are the
// target's PLT imports (TERAMATI via .rela.plt).

namespace ext { // external symbols, original mangled names
int32 OS_SystemChip() asm("_Z13OS_SystemChipv"); // 0x32154C
void OS_ScreenSwapBuffers()
    asm("_Z20OS_ScreenSwapBuffersv");          // 0x31E2A4
void ES2InitTextures() asm("_Z15ES2InitTexturesv"); // 0x265384
} // namespace ext

// GLES entry points (external, declared only).
extern "C" {
uint32 glGetError();
void glFrontFace(uint32 mode);
const char* glGetString(uint32 name);
void glHint(uint32 target, uint32 mode);
void glGetIntegerv(uint32 pname, int32* params);
void glPolygonOffset(float factor, float units);
char* strdup(const char* str);
}

// TU globals (0x896130..0x896150), plain symbols, .bss zero.
bool RQCaps[16] asm("RQCaps");
int32 RQMaxBones asm("RQMaxBones");
const char* rqVendor asm("rqVendor");
const char* rqRenderer asm("rqRenderer");

namespace {
bool HasExt(const char* extensions, const char* name) {
    return std::strstr(extensions, name) != nullptr;
}
} // namespace

// 0x261154.
void RQ_Command_rqInit(char*& /*p*/) {
    glGetError();
    glFrontFace(0x901); // GL_CW
    rqVendor = strdup(glGetString(0x1F00)); // GL_VENDOR
    const char* renderer = glGetString(0x1F01); // GL_RENDERER
    rqRenderer = strdup(renderer);
    const char* extensions = glGetString(0x1F03); // GL_EXTENSIONS

    if (std::strcmp(renderer, "Adreno (TM) 320") == 0)
        RQCaps[RQC_IsAdreno320] = true;
    if (HasExt(extensions, "GL_OES_depth24"))
        RQCaps[RQC_Depth24] = true;
    if (HasExt(extensions, "GL_OES_packed_depth_stencil"))
        RQCaps[RQC_PackedDepthStencil] = true;
    if (HasExt(extensions, "GL_NV_depth_nonlinear"))
        RQCaps[RQC_NonLinearZ] = true;
    if (HasExt(extensions, "GL_EXT_texture_compression_dxt1") ||
        HasExt(extensions, "GL_EXT_texture_compression_s3tc"))
        RQCaps[RQC_DXT] = true;
    if (HasExt(extensions, "GL_AMD_compressed_ATC_texture")) {
        RQCaps[RQC_ATC] = true;
        RQCaps[RQC_IsAdreno320] = true;
    }
    // The PVR bit is read back when the extension is absent,
    // so a stale bit suppresses IsMali (quirk kept).
    bool pvr = RQCaps[RQC_PVR];
    if (HasExt(extensions, "GL_IMG_texture_compression_pvrtc"))
        pvr = RQCaps[RQC_PVR] = true;
    if (!(RQCaps[RQC_DXT] | RQCaps[RQC_ATC] | pvr))
        RQCaps[RQC_IsMali] = true;
    if (HasExt(extensions, "GL_OES_rgb8_rgba8"))
        RQCaps[RQC_RenderRGBA8] = true;
    if (HasExt(extensions, "GL_EXT_texture_filter_anisotropic"))
        RQCaps[RQC_Aniso] = true;
    if (HasExt(extensions, "GL_QCOM_alpha_test"))
        RQCaps[RQC_AlphaTest] = true;
    if (HasExt(extensions, "GL_QCOM_binning_control")) {
        glHint(0x8FB0, 0x8FB1);
        RQCaps[RQC_BinningControl] = true;
    }
    if ((uint32)ext::OS_SystemChip() <= 1) {
        RQCaps[RQC_LowMemory] = true;
        RQCaps[RQC_SlowGPU] = true;
    }
    if (RQCaps[RQC_ATC] && std::strstr(renderer, "225"))
        RQCaps[RQC_SlowGPU] = true;
    if (RQCaps[RQC_PVR] && std::strstr(renderer, "540"))
        RQCaps[RQC_SlowGPU] = true;

    RQCaps[RQC_VertexState] = false;
    int32 maxUniformVectors = 128;
    glGetIntegerv(0x8DFB, &maxUniformVectors);
    int32 maxBones = (maxUniformVectors - 32) / 3;
    RQMaxBones = maxBones < 128 ? maxBones : 128;

    if (RQCaps[RQC_Depth24] && !RQCaps[RQC_PVR] &&
        !RQCaps[RQC_IsMali])
        glPolygonOffset(-0.15625f, -0.015625f);
    else
        glPolygonOffset(-10.0f, -1.0f);
    ext::ES2InitTextures();
}

// 0x261470.
void RQ_Command_rqShutdown(char*& /*p*/) {
    std::free(const_cast<char*>(rqVendor));
    std::free(const_cast<char*>(rqRenderer));
}

// 0x26149C.
const char* RQGetVendor() { return rqVendor; }

// 0x2614AC.
const char* RQGetRenderer() { return rqRenderer; }

// 0x26150C.
void RQ_Command_rqSwapBuffers(char*& /*p*/) {
    ext::OS_ScreenSwapBuffers();
}

// 0x261510.
void RQ_Command_rqDebugMarker(char*& /*p*/) {
    glHint(0x8192, 0x1100);
}
