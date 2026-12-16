// RxOpenGLMeshInstanceData::DrawStored — from arm64
// disassembly at 0x2CD634 (116 bytes) of the locked target
// (see RxOpenGLMeshInstanceData.h). Status: reversed, NOT
// verified on device.
//
// TERAMATI shape: skipBlendRender (0x89B350) and
// emu_InternalBlendEnabled (0x891178) are both loaded first;
// if skipBlendRender && emu_InternalBlendEnabled, return
// without reading skipNonblendRender (0x89B351). Otherwise
// skipNonblendRender is loaded and the function returns when
// it is set while blending is disabled. The draw itself is a
// tail branch (b, no frame) into emu_ArraysDrawStored
// (0x2503B8) or emu_ArraysDrawStoredSeparate (0x2504A0),
// chosen purely by which of vertexBufferRef/indexBufferRef
// are zero; primType (+0x00) is always the mode argument.

#include "RxOpenGLMeshInstanceData.h"

void RxOpenGLMeshInstanceData::DrawStored() {
    const bool skipBlend = skipBlendRender;
    const bool blendEnabled = emu_InternalBlendEnabled;
    if (skipBlend && blendEnabled)
        return;
    if (skipNonblendRender && !blendEnabled)
        return;

    if (!vertexBufferRef) {
        emu_ArraysDrawStored(emuArrayRef, primType);
    } else if (!indexBufferRef) {
        emu_ArraysDrawStored(vertexBufferRef, primType);
    } else {
        emu_ArraysDrawStoredSeparate(indexBufferRef,
                                     vertexBufferRef, primType,
                                     indexOffset, numIndices);
    }
}
