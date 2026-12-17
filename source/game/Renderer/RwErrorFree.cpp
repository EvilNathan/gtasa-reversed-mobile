// RwErrorFree — RWMBR/SDK/src/plcore/baerr.cpp, see
// RwErrorFree.h for layout, state and quirks. Status:
// reversed, NOT verified on device.
#include "RwErrorFree.h"

// baerr.cpp:69. File-static exactly as in the original
// (_ZL11errorModule, split into .0/.1 by the compiler there).
static RwModuleInfo errorModule; // 0x89A82C

namespace {
// The stored error lives in the engine globals at
// RwEngineInstance + errorModule.globalsOffset (sign-extended
// int32); RwEngineInstance is dereferenced unchecked, exactly
// as in the original.
RwError* StoredError() {
    return reinterpret_cast<RwError*>(
        static_cast<char*>(RwEngineInstance) +
        errorModule.globalsOffset);
}

// "No error" sentinel (TERAMATI literal 0x80000000).
constexpr int32 kNoErrorCode = static_cast<int32>(0x80000000u);
} // namespace

void* _rwErrorOpen(void* object, int32 offset, int32 size) {
    // 0x27D220. size is unused; the slot is written through
    // the global RwEngineInstance, not through object.
    (void)size;
    ++errorModule.numInstances;
    errorModule.globalsOffset = offset;
    RwError* stored = StoredError();
    stored->pluginID = 0;
    stored->errorCode = kNoErrorCode;
    return object;
}

void* _rwErrorClose(void* object, int32 offset, int32 size) {
    // 0x27D260. Only the instance count drops; globalsOffset
    // and the stored error are left untouched (quirk).
    (void)offset;
    (void)size;
    --errorModule.numInstances;
    return object;
}

RwError* RwErrorSet(RwError* code) { // 0x27D274
    RwError* stored = StoredError();
    // First error wins: store only over the sentinel.
    if (stored->pluginID == 0 &&
        stored->errorCode == kNoErrorCode) {
        // A negative errorCode drops code->pluginID to 0.
        stored->pluginID =
            code->errorCode < 0 ? 0 : code->pluginID;
        stored->errorCode = code->errorCode;
    }
    return code;
}

RwError* RwErrorGet(RwError* code) { // 0x27D2D0
    RwError* stored = StoredError();
    *code = *stored;
    stored->pluginID = 0;
    stored->errorCode = kNoErrorCode;
    return code;
}

int32 _rwerror(int32 code, ...) { // 0x27D308
    // Empty stub in this build: the original only saves the
    // variadic register area (va_list ap, baerr.cpp:207) and
    // returns code unchanged; the stored error is untouched.
    return code;
}
