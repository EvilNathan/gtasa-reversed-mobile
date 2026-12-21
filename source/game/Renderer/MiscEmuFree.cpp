#include "MiscEmuFree.h"

#include "EmuRenderTarget.h" // emu_IsAltDrawing,
                             // emu_FlushAltRenderTarget,
                             // emu_ShutdownAltRenderTarget
#include "RenderQueue.h"     // RenderQueue, rqReadPixels,
                             // renderQueue (canonical)
#include "RpSkin.h"          // SkinGlobals, _rpSkinGlobals,
                             // RpSkinType (canonical)

// MiscEmuFree free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept
// and noted in the header.

namespace miscemuext { // external symbols, original names;
// canonical headers conflict with RenderQueue.h (see header)
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");
extern EmuLight* AssignedLights[3][8] asm("AssignedLights");
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex)
    asm("_Z15OS_MutexReleasePv");
// EmuShader::AssignShader(bool), EmuShader.h
void AssignShader(bool force)
    asm("_ZN9EmuShader12AssignShaderEb");
void emu_glEndInternal() asm("_Z17emu_glEndInternalv");
void emu_ShutdownShaders() asm("_Z19emu_ShutdownShadersv");
void emu_ShutdownImm() asm("_Z15emu_ShutdownImmv");
} // namespace miscemuext

namespace miscemuimm {

// ImmArray mirror (canonical: EmuImmRendering.h, size 0x20;
// offsets TERAMATI there and in emu_glEnd). Only the fields
// emu_glEnd reads are named.
struct ImmArray {
    void* data;     // 0x00
    int32 capacity; // 0x08
    int32 used;     // 0x0C bytes appended this Begin
    uint32 count;   // 0x10 components per vertex
    int32 stride;   // 0x14 bytes per vertex; 0 = unset
    int32 format;   // 0x18 RQVertexAttributeFormat
    uint32 pad1C;   // 0x1C
};
VALIDATE_SIZE(ImmArray, 0x20);
VALIDATE_OFFSET(ImmArray, used, 0x0C);
VALIDATE_OFFSET(ImmArray, count, 0x10);
VALIDATE_OFFSET(ImmArray, stride, 0x14);
VALIDATE_OFFSET(ImmArray, format, 0x18);

// Imm (EmuImmRendering.cpp, 0x80): vertex/texCoord/normal/
// color in VAT order (TERAMATI).
struct ImmArrays {
    ImmArray vertex;   // 0x00
    ImmArray texCoord; // 0x20
    ImmArray normal;   // 0x40
    ImmArray color;    // 0x60
};
VALIDATE_SIZE(ImmArrays, 0x80);
VALIDATE_OFFSET(ImmArrays, texCoord, 0x20);
VALIDATE_OFFSET(ImmArrays, normal, 0x40);
VALIDATE_OFFSET(ImmArrays, color, 0x60);
} // namespace miscemuimm
extern miscemuimm::ImmArrays Imm asm("Imm");
namespace {
using miscemuimm::ImmArray;

// EmuLight fields GetType reads (canonical: EmuLighting.h,
// size 0x6C; position 0x34 so position.w is 0x40,
// spotCutoff 0x58, TERAMATI).
struct EmuLightTypeFields {
    uint8 pad00[0x40];
    float positionW; // 0x40
    uint8 pad44[0x58 - 0x44];
    float spotCutoff; // 0x58
};
VALIDATE_OFFSET(EmuLightTypeFields, positionW, 0x40);
VALIDATE_OFFSET(EmuLightTypeFields, spotCutoff, 0x58);

// EmuTypeBuffer::GetNum() const (emutypebuffer.h:35,
// inlined): used/stride, signed; 0 stride = empty.
int32 GetNum(const ImmArray& array) {
    return array.stride ? array.used / array.stride : 0;
}

// Inlined RenderQueue push, as in RQDrawFree.cpp: the
// original reloads the renderQueue global per field queued.
void QueueCommand(RQCommand command) {
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = command;
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) =
        (uint32)command;
    renderQueue->mainWorkPointer += 4;
}

template <typename T> void QueueData(T value) {
    *reinterpret_cast<T*>(renderQueue->mainWorkPointer) = value;
    renderQueue->mainWorkPointer += sizeof(T);
}

void ApplyQueued() {
    RenderQueue* queue = renderQueue;
    if (queue->useMutex)
        miscemuext::OS_MutexObtain(queue->commandMutex);
    int64 delta = queue->mainWorkPointer - queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        miscemuext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

} // namespace

// 0x247E98, EmuBufferReading.cpp:11.
void emu_glReadPixels(int32 x, int32 y, int32 width,
                      int32 height, uint32 format,
                      uint32 type, void* pixels) {
    (void)format; // dropped, never queued (quirk)
    (void)type;   // dropped, never queued (quirk)
    if (emu_IsAltDrawing())
        emu_FlushAltRenderTarget();
    renderQueue->Flush();
    QueueCommand(rqReadPixels);
    QueueData(x);
    QueueData(y);
    QueueData(width);
    QueueData(height);
    QueueData(pixels);
    ApplyQueued();
    renderQueue->Flush();
}

// 0x248734, EmuImmRendering.cpp:187. Store order matches
// the original: curShaderStateFlags after the texCoord
// 0x40000 step (only when texCoords are present) and again
// after the 0x20000 step, curEmulatorStateFlags at the
// color step, final curShaderStateFlags before
// AssignShader.
void emu_glEnd() {
    uint32 flags = miscemuext::curShaderStateFlags;
    const ImmArray& texCoord = Imm.texCoord;
    if (GetNum(texCoord) >= 1) {
        flags = texCoord.count == 4 ? flags | 0x40000
                                    : flags & ~0x40000u;
        miscemuext::curShaderStateFlags = flags;
        // format 0 = VAF_Float clears, anything else sets
        // (quirk vs SetupDrawState's VAF_Short test).
        flags = texCoord.format == 0 ? flags & ~0x20000u
                                     : flags | 0x20000;
    } else {
        flags &= ~0x40000u; // 0x20000 survives (quirk)
    }
    miscemuext::curShaderStateFlags = flags;

    if (GetNum(Imm.color) >= 1) {
        miscemuext::curEmulatorStateFlags |= 0x800000;
        flags &= ~0x200000u;
    } else {
        miscemuext::curEmulatorStateFlags &= ~0x800000u;
        flags |= 0x200000;
    }

    const ImmArray& normal = Imm.normal;
    bool hasNormal = false;
    if (normal.stride) {
        hasNormal = GetNum(normal) > 0;
        // format 2 = VAF_UByte; bits 0x180 always cleared.
        flags = hasNormal && normal.format == 2
                    ? (flags | 0x400000) & ~0x180u
                    : flags & ~0x400180u;
    } else {
        flags &= ~0x400180u;
    }
    miscemuext::curShaderStateFlags = flags;

    miscemuext::AssignShader(hasNormal);
    miscemuext::emu_glEndInternal();
}

// 0x24CEA8, EmuLighting.cpp:70 (GetType inlined,
// emulight.h:55; 180.0f constant TERAMATI at 0x70C0DC).
void SetLightToTypeIndex(EmuLight* light, uint32 index) {
    const EmuLightTypeFields& fields =
        *reinterpret_cast<const EmuLightTypeFields*>(light);
    int32 type = fields.positionW == 0.0f
                     ? 0 // ELT_DIRECTIONAL
                     : fields.spotCutoff >= 180.0f
                           ? 1  // ELT_POINT
                           : 2; // ELT_SPOT (NaN included, A/B
                                // gl2_light_getters 2026-12-21)
    miscemuext::AssignedLights[type][index] = light;
}

// 0x24E36C, EmuMisc.cpp:12.
GLenum emu_glGetError() { return 0; }

// 0x252D08, ImplInternal.cpp:36.
void emu_Shutdown() {
    miscemuext::emu_ShutdownShaders();
    emu_ShutdownAltRenderTarget();
    miscemuext::emu_ShutdownImm();
}

// 0x25CAE4, skinplatform.cpp:58. pipelines[type - 1] with
// no bounds check (type 0 reads the module fields at
// +0x30 as a pointer: quirk kept via the raw offset).
extern "C" RxPipeline* RpSkinGetOpenGLPipeline(
    RpSkinType type) {
    return *reinterpret_cast<RxPipeline**>(
        reinterpret_cast<char*>(&_rpSkinGlobals) + 0x30 +
        (int32)type * 8);
}
