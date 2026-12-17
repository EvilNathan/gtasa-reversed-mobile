// RwPipeFree — RWMBR/SDK/src/pipe/p2/bapipe.cpp, see
// RwPipeFree.h for state and quirks. Status: reversed,
// NOT verified on device.
#include "RwPipeFree.h"

// p2core.cpp, reversed in P2Core.cpp (declared there in
// P2Core.h; not included here to avoid the duplicate RwBool
// alias and the whole pipeline layout surface).
RwBool _rxPipelineOpen();  // 0x277450
RwBool _rxPipelineClose(); // 0x2773C4

void* _rwRenderPipelineOpen(void* object, int32 offset,
                            int32 size) { // 0x2768A4
    // size is unused; object is never dereferenced. The
    // offset store happens before the open call and is not
    // rolled back when the open fails (quirk).
    (void)size;
    _rxPipelineGlobalsOffset = offset;
    return _rxPipelineOpen() ? object : nullptr;
}

void* _rwRenderPipelineClose(void* object, int32 offset,
                             int32 size) { // 0x2768D8
    // offset/size and the close result are all ignored, and
    // _rxPipelineGlobalsOffset is left as-is (quirk).
    (void)offset;
    (void)size;
    _rxPipelineClose();
    return object;
}

RwBool _rwPipeAttach() { // 0x2768FC
    // Constant stub in this build: TRUE, no side effects.
    return 1;
}

void _rwPipeInitForCamera(const RwCamera* camera) { // 0x276904
    // Empty stub in this build: single ret, camera untouched.
    (void)camera;
}
