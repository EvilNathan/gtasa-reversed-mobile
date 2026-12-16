#include "EmuRenderTarget.h"

#include <cstring>

// EmuRenderTarget, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted.
//
// RenderQueue pushes here have NO reserve/flush-up-front
// check (TERAMATI, same shape as EmuShader.cpp): opcode
// mirrored at curQueueingCommand, int32 words written at
// mainWorkPointer (renderQueue reloaded per word), then
// under the optional mutex mainPointer is atomically
// advanced, Process runs unless multiThread, Flush when
// mainPointer + 0x400 passes queueEnd.

namespace ext { // external symbols, original mangled names
extern bool RQCaps[16] asm("RQCaps"); // RQES2Misc.cpp:10
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");
extern bool emu_InternalBlendEnabled
    asm("emu_InternalBlendEnabled");
extern const char* contrastVShader asm("contrastVShader");
extern const char* contrastPShader asm("contrastPShader");
extern const char* gradingPShader asm("gradingPShader");
extern const char* blurPShader asm("blurPShader");
extern const char* shadowResolvePShader
    asm("shadowResolvePShader");

void OS_MutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void*) asm("_Z15OS_MutexReleasePv");
// Unsigned return INFERENSI from the udiv in emu_glViewport
// (other TUs declare int32; mangling is the same).
uint32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
uint32 OS_ScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
void* emu_CustomShaderCreate(const char*, const char*)
    asm("_Z22emu_CustomShaderCreatePKcS0_");
void emu_CustomShaderDelete(void*)
    asm("_Z22emu_CustomShaderDeletePv");
void emu_CustomShaderSet(void*) asm("_Z19emu_CustomShaderSetPv");
void emu_CustomShaderUniform(void*, uint32, int32, float*)
    asm("_Z23emu_CustomShaderUniformPvjiPf");
void emu_glBegin(uint32) asm("_Z11emu_glBeginj");
void emu_glEnd() asm("_Z9emu_glEndv");
void emu_glVertex3f(float, float, float)
    asm("_Z14emu_glVertex3ffff");
void emu_glTexCoord2f(float, float)
    asm("_Z16emu_glTexCoord2fff");
void ResetBlend() asm("_Z10ResetBlendv");
} // namespace ext

// TU globals, original symbol names / initial values
// (.data vs .bss TERAMATI from the locked build).
bool NoRenderTarget;
RQRenderTarget* backTarget;
RQRenderTarget* hackTarget;
RQRenderTarget* shadowTarget;
// RQVector in DWARF; float[4] here (see header note).
float contrastMult[4] asm("contrastMult") = {1.0f, 1.0f,
                                             1.0f, 1.0f};
float contrastAdd[4] asm("contrastAdd");
bool usingGrading;
float gradeBlur;
int32 renderWidth;
int32 renderHeight;
bool flushedSinceSwap;

static void* contrastShader asm("_ZL14contrastShader");
static void* gradingShader asm("_ZL13gradingShader");
static void* blurShader asm("_ZL10blurShader");
static void* shadowResolveShader
    asm("_ZL19shadowResolveShader");
static float redGrade[4] asm("_ZL8redGrade") = {1.0f, 0.0f,
                                                0.0f, 0.0f};
static float greenGrade[4] asm("_ZL10greenGrade") = {
    0.0f, 1.0f, 0.0f, 0.0f};
static float blueGrade[4] asm("_ZL9blueGrade") = {0.0f, 0.0f,
                                                  1.0f, 0.0f};
static float curClearColor[4] asm("_ZL13curClearColor") = {
    0.0f, 0.0f, 0.0f, 1.0f};
static float curClearDepth asm("_ZL13curClearDepth") = 1.0f;
static int32 curClearStencil asm("_ZL15curClearStencil");

namespace {

// One queued command: opcode + up to two int32 words, then
// the shared commit tail (see file note).
void QueueCommand(int32 opcode, int32 a, int32 b, int words) {
    renderQueue->curQueueingCommand = (RQCommand)opcode;
    int32 vals[3] = {opcode, a, b};
    for (int i = 0; i < words; i++) {
        char*& cursor = renderQueue->mainWorkPointer;
        *reinterpret_cast<int32*>(cursor) = vals[i];
        cursor += 4;
    }
    RenderQueue* queue = renderQueue;
    if (queue->useMutex)
        ext::OS_MutexObtain(queue->commandMutex);
    int64 delta = (int64)queue->mainWorkPointer -
                  (int64)queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        ext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

// Selects hackTarget and clears it black (alpha 1) when
// RQCaps[12] is set; shared by Bind/Resolve (inlined in
// the original at both sites). RQCaps[12] meaning BELUM
// TERBUKTI.
void ClearHackTarget() {
    if (!ext::RQCaps[12])
        return;
    RQRenderTarget::Select(hackTarget, false);
    float color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    RQRenderTarget::Clear(1, color, 1.0f, 0);
}

// Restores the blend state saved before the fullscreen
// draw and re-selects the previously selected texture
// (shared tail of Flush/Resolve, inlined in the original).
void RestoreBlendAndTexture(bool wasBlendEnabled,
                            RQTexture* prevTexture) {
    if (wasBlendEnabled) {
        if (!ext::emu_InternalBlendEnabled) {
            QueueCommand(rqEnableBlend, 1, 0, 2);
            ext::emu_InternalBlendEnabled = true;
        }
    } else if (ext::emu_InternalBlendEnabled) {
        QueueCommand(rqEnableBlend, 0, 0, 2);
        ext::emu_InternalBlendEnabled = false;
    }
    if (prevTexture)
        prevTexture->Select(0);
}

} // namespace

// 0x24E9B4.
void emu_glViewport(int32 x, int32 y, int32 width,
                    int32 height) {
    if (!NoRenderTarget && backTarget) {
        if (flushedSinceSwap)
            return;
        // Sequenced as in the original: render size is
        // reloaded and multiplied before each screen-size
        // call (width/height reload renderWidth/Height).
        uint32 scaledX = (uint32)renderWidth * (uint32)x;
        x = (int32)(scaledX / ext::OS_ScreenGetWidth());
        uint32 scaledY = (uint32)renderHeight * (uint32)y;
        y = (int32)(scaledY / ext::OS_ScreenGetHeight());
        uint32 scaledW = (uint32)renderWidth * (uint32)width;
        width = (int32)(scaledW / ext::OS_ScreenGetWidth());
        uint32 scaledH = (uint32)renderHeight * (uint32)height;
        height = (int32)(scaledH / ext::OS_ScreenGetHeight());
    }
    RQRenderTarget::Viewport(x, y, (uint32)width,
                             (uint32)height);
}

// 0x24EA90.
bool emu_IsAltRenderTarget() {
    return !NoRenderTarget && backTarget != nullptr;
}

// 0x24EAC0.
void emu_glClear(uint32 mask) {
    uint32 flags = ((mask >> 14) & 1) | ((mask >> 7) & 2) |
                   ((mask >> 8) & 4);
    if (flags)
        RQRenderTarget::Clear(flags, curClearColor,
                              curClearDepth, curClearStencil);
}

// 0x24EAFC.
void emu_glClearColor(float r, float g, float b, float a) {
    curClearColor[0] = r;
    curClearColor[1] = g;
    curClearColor[2] = b;
    curClearColor[3] = a;
}

// 0x24EB10.
void emu_glClearDepth(double depth) {
    curClearDepth = (float)depth;
}

// 0x24EB20.
void emu_glClearStencil(int32 stencil) {
    curClearStencil = stencil;
}

// 0x24EB2C. Empty in the original (quirk kept).
void emu_glScissor(int32, int32, int32, int32) {}

// 0x24EB30.
bool emu_IsAltDrawing() {
    return backTarget && !NoRenderTarget &&
           !flushedSinceSwap;
}

// 0x24EB68.
void emu_SetAltRenderTarget(int32 width, int32 height) {
    if (renderWidth == width && renderHeight == height)
        return;
    if (backTarget) {
        RQRenderTarget::Delete(backTarget);
        // backTarget is NOT nulled here (quirk); it is
        // overwritten below, or zeroed in the zero-size
        // path. The NoRenderTarget path leaves it dangling.
        if (width == 0 || height == 0) {
            if (shadowTarget) {
                RQRenderTarget::Delete(shadowTarget);
                shadowTarget = nullptr;
            }
            backTarget = nullptr;
            renderWidth = 0;
            renderHeight = 0;
            return;
        }
        if (shadowTarget) {
            RQRenderTarget::Delete(shadowTarget);
            shadowTarget = nullptr;
        }
    } else {
        if (!contrastShader) {
            contrastShader = ext::emu_CustomShaderCreate(
                ext::contrastPShader, ext::contrastVShader);
            gradingShader = ext::emu_CustomShaderCreate(
                ext::gradingPShader, ext::contrastVShader);
            blurShader = ext::emu_CustomShaderCreate(
                ext::blurPShader, ext::contrastVShader);
            shadowResolveShader =
                ext::emu_CustomShaderCreate(
                    ext::shadowResolvePShader,
                    ext::contrastVShader);
        }
        // Outside the shader check: with no backTarget and
        // RQCaps[12] set, hackTarget is recreated (leaking
        // the old one) on every call (quirk kept).
        if (ext::RQCaps[12])
            hackTarget = RQRenderTarget::Create(
                32, 32, TCT_RGBA_8888, TDT_None);
    }
    if (NoRenderTarget)
        return;
    renderWidth = width;
    renderHeight = height;
    backTarget = RQRenderTarget::Create(width, height,
                                        TCT_RGB_565,
                                        TDT_HighAcc);
    RQRenderTarget::Select(backTarget, true);
    float color[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    RQRenderTarget::Clear(1, color, 0.0f, 0);
}

// 0x24ED30.
void emu_ClearAltRenderTarget(float r, float g, float b) {
    RQRenderTarget::Select(backTarget, true);
    float color[4] = {r, g, b, 1.0f};
    RQRenderTarget::Clear(1, color, 0.0f, 0);
}

// 0x24ED9C. The bool argument is unused (quirk kept).
void SetTargetCoords(bool) {
    ext::emu_glVertex3f(-1.0f, 1.0f, gradeBlur);
    ext::emu_glTexCoord2f(0.0f, 1.0f);
    ext::emu_glVertex3f(1.0f, 1.0f, gradeBlur);
    ext::emu_glTexCoord2f(1.0f, 1.0f);
    ext::emu_glVertex3f(-1.0f, -1.0f, gradeBlur);
    ext::emu_glTexCoord2f(0.0f, 0.0f);
    ext::emu_glVertex3f(1.0f, -1.0f, gradeBlur);
    ext::emu_glTexCoord2f(1.0f, 0.0f);
}

// 0x24EE38. Unchecked dereferences (quirk kept).
void emu_SetAltTargetTexture() {
    backTarget->GetTexture()->Select(0);
}

// 0x24EE58. Unchecked dereferences (quirk kept).
void emu_SetShadowTargetTexture() {
    shadowTarget->GetTexture()->Select(0);
}

// 0x24EE78.
void emu_ResolveShadowTarget(float strength) {
    ClearHackTarget();
    RQRenderTarget::Select(backTarget, false);
    if (NoRenderTarget)
        return;
    uint32 savedFlags = ext::curEmulatorStateFlags;
    bool wasBlendEnabled = ext::emu_InternalBlendEnabled;
    ext::emu_CustomShaderSet(shadowResolveShader);
    float uniform[4] = {strength, strength, strength,
                        strength};
    ext::emu_CustomShaderUniform(shadowResolveShader, 20, 4,
                                 uniform);
    QueueCommand(rqEnableDepthRead, 0, 0, 2);
    if (!ext::emu_InternalBlendEnabled) {
        QueueCommand(rqEnableBlend, 1, 0, 2);
        ext::emu_InternalBlendEnabled = true;
    }
    QueueCommand(rqBlendFunc, 4, 5, 3);
    QueueCommand(rqSetCull, 0, 0, 2);
    RQTexture* prevTexture = RQTexture::GetSelected(0);
    shadowTarget->GetTexture()->Select(0);
    ext::emu_glBegin(5); // GL_TRIANGLE_STRIP (INFERENSI)
    SetTargetCoords(false);
    ext::emu_glEnd();
    ext::emu_CustomShaderSet(nullptr);
    if (savedFlags & 0x1000000)
        QueueCommand(rqEnableDepthRead, 1, 0, 2);
    ext::ResetBlend();
    RestoreBlendAndTexture(wasBlendEnabled, prevTexture);
}

// 0x24F544.
void emu_BindAltRenderTarget() {
    ClearHackTarget();
    RQRenderTarget::Select(backTarget, false);
}

// 0x24F5B8.
void emu_FlushAltRenderTarget() {
    if (flushedSinceSwap || !backTarget)
        return;
    RQRenderTarget::Select(nullptr, true);
    uint32 savedFlags = ext::curEmulatorStateFlags;
    bool wasBlendEnabled = ext::emu_InternalBlendEnabled;
    if (usingGrading) {
        void* shader =
            gradeBlur != 0.0f ? blurShader : gradingShader;
        ext::emu_CustomShaderSet(shader);
        ext::emu_CustomShaderUniform(shader, 20, 4, redGrade);
        ext::emu_CustomShaderUniform(shader, 21, 4,
                                     greenGrade);
        ext::emu_CustomShaderUniform(shader, 22, 4,
                                     blueGrade);
    } else {
        ext::emu_CustomShaderSet(contrastShader);
        ext::emu_CustomShaderUniform(contrastShader, 15, 3,
                                     contrastMult);
        ext::emu_CustomShaderUniform(contrastShader, 16, 3,
                                     contrastAdd);
    }
    QueueCommand(rqEnableDepthRead, 0, 0, 2);
    if (ext::emu_InternalBlendEnabled) {
        QueueCommand(rqEnableBlend, 0, 0, 2);
        ext::emu_InternalBlendEnabled = false;
    }
    QueueCommand(rqSetCull, 0, 0, 2);
    RQTexture* prevTexture = RQTexture::GetSelected(0);
    backTarget->GetTexture()->Select(0);
    ext::emu_glBegin(5); // GL_TRIANGLE_STRIP (INFERENSI)
    SetTargetCoords(false);
    ext::emu_glEnd();
    ext::emu_CustomShaderSet(nullptr);
    if (savedFlags & 0x1000000)
        QueueCommand(rqEnableDepthRead, 1, 0, 2);
    RestoreBlendAndTexture(wasBlendEnabled, prevTexture);
    flushedSinceSwap = true;
}

// 0x24FCA8.
void emu_SetAltRTGrading(const RQVector& red,
                         const RQVector& green,
                         const RQVector& blue) {
    usingGrading = true;
    std::memcpy(redGrade, &red, sizeof(redGrade));
    std::memcpy(greenGrade, &green, sizeof(greenGrade));
    std::memcpy(blueGrade, &blue, sizeof(blueGrade));
}

// 0x24FCEC.
void emu_SetAltBlurAmt(float amount) { gradeBlur = amount; }

// 0x24FCFC.
void emu_DropAltRenderTarget() {
    flushedSinceSwap = true;
    RQRenderTarget::Select(nullptr, true);
    float color[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    RQRenderTarget::Clear(2, color, 1.0f, 0);
}

// 0x24FD48.
void emu_SwapAltRenderTarget() {
    if (!flushedSinceSwap)
        emu_FlushAltRenderTarget();
    flushedSinceSwap = false;
}

// 0x24FD78.
void emu_BindShadowRenderTarget() {
    if (NoRenderTarget && !shadowTarget)
        shadowTarget = RQRenderTarget::Create(
            16, 16, TCT_RGB_565, TDT_None);
    if (!shadowTarget)
        shadowTarget = RQRenderTarget::Create(
            renderWidth, renderHeight, TCT_RGB_565,
            backTarget);
    RQRenderTarget::Select(shadowTarget, false);
    float color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    RQRenderTarget::Clear(1, color, 0.0f, 0);
}

// 0x24FE30. blurShader is not deleted (quirk kept).
void emu_ShutdownAltRenderTarget() {
    RQRenderTarget::Select(nullptr, false);
    if (hackTarget) {
        RQRenderTarget::Delete(hackTarget);
        hackTarget = nullptr;
    }
    if (backTarget) {
        RQRenderTarget::Delete(backTarget);
        backTarget = nullptr;
    }
    if (shadowTarget) {
        RQRenderTarget::Delete(shadowTarget);
        shadowTarget = nullptr;
    }
    if (contrastShader) {
        ext::emu_CustomShaderDelete(contrastShader);
        contrastShader = nullptr;
    }
    if (gradingShader) {
        ext::emu_CustomShaderDelete(gradingShader);
        gradingShader = nullptr;
    }
    if (shadowResolveShader) {
        ext::emu_CustomShaderDelete(shadowResolveShader);
        shadowResolveShader = nullptr;
    }
}
