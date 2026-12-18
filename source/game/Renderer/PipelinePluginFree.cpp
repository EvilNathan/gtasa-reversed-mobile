// PipelinePluginFree.cpp — see PipelinePluginFree.h. Bodies
// from the arm64 disassembly of RwStuff/PipelinePlugin.cpp in
// the locked target (0x574230..0x5743A4). Status: reversed,
// NOT verified.

#include "PipelinePluginFree.h"

// ---- externals (other TUs, mangling TERAMATI via PLT) -----------
// bastream.cpp, not yet reversed; identical signatures to
// NativePipe.h (not included: it pulls unrelated layouts).
// RpAtomicRegisterPlugin(Stream) are declared in RwClump.h.
uint32 RwStreamRead(RwStream* stream, void* data,
                    uint32 length); // 0x28091C
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length); // 0x280A84

// ---- module state -------------------------------------------------
static int32 gPluginOffset = -1; // 0x88BDB8 (.data, TERAMATI)

static uint32* IdSlot(void* object) {
    return reinterpret_cast<uint32*>(static_cast<char*>(object) +
                                     gPluginOffset);
}
static const uint32* IdSlot(const void* object) {
    return reinterpret_cast<const uint32*>(
        static_cast<const char*>(object) + gPluginOffset);
}

static void* PipelineConstructor(void* object, int32 offset,
                                 int32 size);
static void* PipelineCopy(void* dst, const void* src, int32 offset,
                          int32 size);
static RwStream* PipelineStreamRead(RwStream* stream, int32 length,
                                    void* object, int32 offset,
                                    int32 size);
static RwStream* PipelineStreamWrite(RwStream* stream, int32 length,
                                     const void* object, int32 offset,
                                     int32 size);
static int32 PipelineStreamGetSize(const void* object, int32 offset,
                                   int32 size);

// 0x574230
RwBool PipelinePluginAttach() {
    gPluginOffset = RpAtomicRegisterPlugin(4, 0x0253F2F3,
                                           PipelineConstructor,
                                           nullptr, PipelineCopy);
    if (gPluginOffset == -1)
        return 0;
    if (RpAtomicRegisterPluginStream(0x0253F2F3, PipelineStreamRead,
                                     PipelineStreamWrite,
                                     PipelineStreamGetSize) < 0) {
        gPluginOffset = -1;
        return 0;
    }
    return gPluginOffset != -1;
}

// 0x5742C8
static void* PipelineConstructor(void* object, int32, int32) {
    if (gPluginOffset >= 1)
        *IdSlot(object) = 0;
    return object;
}

// 0x5742E0
static void* PipelineCopy(void* dst, const void* src, int32, int32) {
    *IdSlot(dst) = *IdSlot(src);
    return dst;
}

// 0x5742F4
static RwStream* PipelineStreamRead(RwStream* stream, int32 length,
                                    void* object, int32, int32) {
    RwStreamRead(stream, IdSlot(object),
                 static_cast<uint32>(length));
    return stream;
}

// 0x57432C
static RwStream* PipelineStreamWrite(RwStream* stream, int32 length,
                                     const void* object, int32,
                                     int32) {
    RwStreamWrite(stream, IdSlot(object),
                  static_cast<uint32>(length));
    return stream;
}

// 0x574364
static int32 PipelineStreamGetSize(const void* object, int32, int32) {
    return *IdSlot(object) == 0 ? 0 : 4;
}

// 0x574380
uint32 GetPipelineID(RpAtomic* atomic) { // DWARF: const uint32
    return *IdSlot(atomic);
}

// 0x574390
uint32 SetPipelineID(RpAtomic* atomic, uint32 id) {
    *IdSlot(atomic) = id;
    return id;
}
