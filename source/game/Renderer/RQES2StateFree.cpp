#include "RQES2StateFree.h"

#include <cstring>

// RQES2StateFree, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept
// and noted in the header. GL/EGL entry points are the
// target's PLT imports (TERAMATI via .rela.plt);
// constants are the immediates/table in the disassembly.

extern "C" {
void glBlendFunc(uint32 sfactor, uint32 dfactor);
void glBlendFuncSeparate(uint32 srcRGB, uint32 dstRGB,
                         uint32 srcAlpha, uint32 dstAlpha);
void glEnable(uint32 cap);
void glDisable(uint32 cap);
void glCullFace(uint32 mode);
void* eglGetProcAddress(const char* procname);
}

namespace {
constexpr uint32 kGLCullFace = 0xB44;
constexpr uint32 kGLFront = 0x404;
constexpr uint32 kGLBack = 0x405;
constexpr uint32 kGLFrontAndBack = 0x408;
constexpr uint32 kGLNever = 0x200;
constexpr uint32 kGLAlways = 0x207;
constexpr uint32 kGLCW = 0x900;
constexpr uint32 kGLCCW = 0x901;
constexpr uint32 kGLAlphaTestQCOM = 0xBC0;
constexpr uint32 kGLInvSrcColor = 0x301;

template <typename T>
T Load(const char* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}
} // namespace

bool cullEnabled;
RQCullMode curMode;
bool cullDisabled;

GLenum GLFactorFromRQFactor(RQBlendFactor factor) {
    // Table at 0x712EC0 (TERAMATI).
    static constexpr GLenum kTable[10] = {
        0, 1, 0x300, 0x301, 0x302,
        0x303, 0x304, 0x305, 0x306, 0x307,
    };
    uint32 v = static_cast<uint32>(factor);
    return v <= 9 ? kTable[v] : 0;
}

GLenum GLDepthFuncFromRQ(RQDepthFunc func) {
    uint32 v = static_cast<uint32>(func);
    return v <= 7 ? kGLNever + v : kGLAlways;
}

GLenum GLWOFromRQ(RQWindingOrder order) {
    return order == WO_CW ? kGLCW : kGLCCW;
}

void RQ_Command_rqBlendFunc(char*& p) {
    int32 src = Load<int32>(p);
    int32 dst = Load<int32>(p + 4);
    p += 8;
    GLenum srcFactor =
        GLFactorFromRQFactor(static_cast<RQBlendFactor>(src));
    if (dst == RBF_InvSrcColor && srcFactor == 0) {
        glBlendFuncSeparate(0, kGLInvSrcColor, 1, 1);
        return;
    }
    glBlendFunc(srcFactor, GLFactorFromRQFactor(
                               static_cast<RQBlendFactor>(dst)));
}

void es2SetCull(RQCullMode mode) {
    bool want = mode != RCM_None && !cullDisabled;
    if (want != cullEnabled) {
        if (want)
            glEnable(kGLCullFace);
        else
            glDisable(kGLCullFace);
        cullEnabled = want;
    }
    if (cullEnabled) {
        if (mode == RCM_All)
            glCullFace(kGLFrontAndBack);
        else if (mode == RCM_Back)
            glCullFace(kGLBack);
        else if (mode == RCM_Front)
            glCullFace(kGLFront);
    }
    curMode = mode;
}

void RQ_Command_rqSetAlphaTest(char*& p) {
    int32 func = Load<int32>(p);
    float ref = Load<float>(p + 4);
    p += 8;
    using AlphaFunc = void (*)(uint32, float);
    // Statics at 0x89A1B0 / 0x852330 / 0x852334 with
    // .data initializers GL_NEVER / -1.0f (TERAMATI).
    static AlphaFunc glAlphaFuncQCOM = nullptr;
    static uint32 curFunc = kGLNever;
    static float curVal = -1.0f;
    if (!glAlphaFuncQCOM)
        glAlphaFuncQCOM = reinterpret_cast<AlphaFunc>(
            eglGetProcAddress("glAlphaFuncQCOM"));
    uint32 glFunc = GLDepthFuncFromRQ(
        static_cast<RQDepthFunc>(func));
    if (glFunc == curFunc &&
        (glFunc == kGLNever || curVal == ref))
        return;
    if (glFunc == kGLNever) {
        glDisable(kGLAlphaTestQCOM);
        ref = -1.0f;
    } else {
        glEnable(kGLAlphaTestQCOM);
        glAlphaFuncQCOM(glFunc, ref);
    }
    curVal = ref;
    curFunc = glFunc;
}
