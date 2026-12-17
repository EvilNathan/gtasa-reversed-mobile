#include "EmuRenderState.h"

#include "RenderQueue.h" // canonical queue layout/opcodes

// EmuRenderState, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
//
// Cap map (values TERAMATI; GL names INFERENSI):
//   0xB50 GL_LIGHTING      shader bit 1, emulator bit 28
//   0xB57 GL_COLOR_MATERIAL emulator bit 27
//   0xB71 GL_DEPTH_TEST    queue rqEnableDepthRead (32),
//                          emulator bit 24
//   0xBC0 GL_ALPHA_TEST    shader bit 0
//   0xBE2 GL_BLEND         queue rqEnableBlend (34) on
//                          transition, emulator bit 26,
//                          emu_InternalBlendEnabled byte
//   0xDE1 GL_TEXTURE_2D    shader bit 5 (not in IsEnabled)
//   0x4000..0x4007 GL_LIGHT0..7 via GetLight(cap - 0x4000),
//                          emulator bit 28
// The original compares cap as a signed int32 against
// 0xBE1/0xBBF first, so high-bit caps fall through to the
// default; a switch on the exact values is equivalent.

namespace emuext { // external symbols, original names
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");
// bool in DWARF (ImplInternal.cpp:34); reached as a raw
// byte below because IsEnabled returns it unnormalised.
extern uint8 emu_InternalBlendEnabled
    asm("emu_InternalBlendEnabled");

// EmuLight* in the original (EmuLighting.h); only the
// active (0x00) and dirty (0x01) bytes are touched here.
uint8* GetLight(uint32 index) asm("_Z8GetLightj");
// RQMatrix* in the original (EmuMatrices.h); only arr[16]
// at offset 0 is copied.
float* GetCurrentObjectMatrix()
    asm("_Z22GetCurrentObjectMatrixv");
float* GetCurrentViewMatrix() asm("_Z20GetCurrentViewMatrixv");
float* GetCurrentProjectionMatrix()
    asm("_Z26GetCurrentProjectionMatrixv");
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
} // namespace emuext

namespace {

// The original reloads the renderQueue global for every
// field written (TERAMATI); the volatile read keeps that.
RenderQueue* Queue() {
    return *reinterpret_cast<RenderQueue* volatile*>(
        &renderQueue);
}

// One queued command: opcode mirrored at curQueueingCommand
// (+0x428), opcode + one int32 word at the cursor (+0x420),
// then under the optional mutex (useMutex +0x3E9,
// commandMutex +0x3F0) the committed pointer (mainPointer
// +0x418) is atomically advanced (ldaxr/stlxr loop),
// Process runs unless multiThread (+0x3E8) is set, Flush
// when mainPointer + 0x400 passes queueEnd (+0x400). No
// reserve check up front (quirk, as in EmuShader.cpp).
void QueueCommand(int32 opcode, int32 arg) {
    Queue()->curQueueingCommand = (RQCommand)opcode;
    *reinterpret_cast<int32*>(Queue()->mainWorkPointer) =
        opcode;
    Queue()->mainWorkPointer += 4;
    *reinterpret_cast<int32*>(Queue()->mainWorkPointer) = arg;
    Queue()->mainWorkPointer += 4;
    RenderQueue* queue = Queue();
    if (queue->useMutex)
        emuext::OS_MutexObtain(queue->commandMutex);
    int64 delta = queue->mainWorkPointer - queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<uintptr_t*>(&queue->mainPointer),
        (uintptr_t)delta, __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        emuext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

bool IsLightCap(uint32 cap) {
    return cap - 0x4000 < 8; // unsigned, as in the original
}

} // namespace

void emu_glEnable(uint32 cap) { // 0x24E374
    if (IsLightCap(cap)) {
        uint8* light = emuext::GetLight(cap - 0x4000);
        // Dirty only when active is not exactly 1 (a raw
        // byte of e.g. 2 counts as not-enabled here).
        if (light[0] != 1)
            light[1] = 1;
        light[0] = 1;
        emuext::curEmulatorStateFlags |= 0x10000000;
        return;
    }
    switch (cap) {
    case 0xB50: // GL_LIGHTING
        emuext::curShaderStateFlags |= 0x2;
        emuext::curEmulatorStateFlags |= 0x10000000;
        break;
    case 0xB57: // GL_COLOR_MATERIAL
        emuext::curEmulatorStateFlags |= 0x08000000;
        break;
    case 0xB71: // GL_DEPTH_TEST, queued unconditionally
        QueueCommand(rqEnableDepthRead, 1);
        emuext::curEmulatorStateFlags |= 0x01000000;
        break;
    case 0xBC0: // GL_ALPHA_TEST
        emuext::curShaderStateFlags |= 0x1;
        break;
    case 0xBE2: // GL_BLEND, queued only on transition
        if (!emuext::emu_InternalBlendEnabled) {
            QueueCommand(rqEnableBlend, 1);
            emuext::emu_InternalBlendEnabled = 1;
        }
        emuext::curEmulatorStateFlags |= 0x04000000;
        break;
    case 0xDE1: // GL_TEXTURE_2D
        emuext::curShaderStateFlags |= 0x20;
        break;
    default:
        break;
    }
}

void emu_glDisable(uint32 cap) { // 0x24E5F8
    if (IsLightCap(cap)) {
        uint8* light = emuext::GetLight(cap - 0x4000);
        if (light[0] != 0)
            light[1] = 1;
        light[0] = 0;
        // Quirk: the dirty bit is set, not cleared.
        emuext::curEmulatorStateFlags |= 0x10000000;
        return;
    }
    switch (cap) {
    case 0xB50: // GL_LIGHTING; dirty bit set, not cleared
        emuext::curShaderStateFlags &= ~0x2u;
        emuext::curEmulatorStateFlags |= 0x10000000;
        break;
    case 0xB57: // GL_COLOR_MATERIAL
        emuext::curEmulatorStateFlags &= ~0x08000000u;
        break;
    case 0xB71: // GL_DEPTH_TEST, queued unconditionally
        QueueCommand(rqEnableDepthRead, 0);
        emuext::curEmulatorStateFlags &= ~0x01000000u;
        break;
    case 0xBC0: // GL_ALPHA_TEST
        emuext::curShaderStateFlags &= ~0x1u;
        break;
    case 0xBE2: // GL_BLEND, queued only on transition
        if (emuext::emu_InternalBlendEnabled) {
            QueueCommand(rqEnableBlend, 0);
            emuext::emu_InternalBlendEnabled = 0;
        }
        emuext::curEmulatorStateFlags &= ~0x04000000u;
        break;
    case 0xDE1: // GL_TEXTURE_2D
        emuext::curShaderStateFlags &= ~0x20u;
        break;
    default:
        break;
    }
}

uint8 emu_glIsEnabled(uint32 cap) { // 0x24E890
    if (IsLightCap(cap))
        return emuext::GetLight(cap - 0x4000)[0]; // raw byte
    switch (cap) {
    case 0xB50: // GL_LIGHTING
        return (emuext::curShaderStateFlags >> 1) & 1;
    case 0xB57: // GL_COLOR_MATERIAL
        return (emuext::curEmulatorStateFlags >> 27) & 1;
    case 0xB71: // GL_DEPTH_TEST; original reads byte 3 & 1
        return (emuext::curEmulatorStateFlags >> 24) & 1;
    case 0xBC0: // GL_ALPHA_TEST
        return emuext::curShaderStateFlags & 1;
    case 0xBE2: // GL_BLEND, raw byte unnormalised
        return emuext::emu_InternalBlendEnabled;
    default: // incl. 0xDE1 GL_TEXTURE_2D (quirk)
        return 0;
    }
}

void emu_glGetFloatv(uint32 pname, float* params) { // 0x24E94C
    const float* matrix;
    switch (pname) {
    case 0xBA6: // GL_MODELVIEW_MATRIX
        matrix = emuext::GetCurrentObjectMatrix();
        break;
    case 0xBA7: // GL_PROJECTION_MATRIX
        matrix = emuext::GetCurrentProjectionMatrix();
        break;
    case 0xBA8: // GL_TEXTURE_MATRIX: quirk, the VIEW matrix
        matrix = emuext::GetCurrentViewMatrix();
        break;
    default:
        return; // params untouched
    }
    for (int i = 0; i < 16; i++)
        params[i] = matrix[i];
}
