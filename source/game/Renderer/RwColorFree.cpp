// RwColorFree — RWMBR/SDK/src/plcore/bacolor.cpp, see
// RwColorFree.h for layout, state and quirks. Status:
// reversed, NOT verified on device.
#include "RwColorFree.h"

// bacolor.cpp:68. File-static exactly as in the original;
// only numInstances (_ZL11colorModule.1, 0x89A828) is emitted
// there — globalsOffset is never touched by either function.
static RwModuleInfo colorModule;

void* _rwColorOpen(void* instance, int32 offset, int32 size) {
    // 0x27D1F8. offset/size unused; globalsOffset is NOT
    // stored (quirk) and instance is returned verbatim.
    (void)offset;
    (void)size;
    ++colorModule.numInstances;
    return instance;
}

void* _rwColorClose(void* instance, int32 offset, int32 size) {
    // 0x27D20C. Decrements even if never opened; instance is
    // returned verbatim.
    (void)offset;
    (void)size;
    --colorModule.numInstances;
    return instance;
}
