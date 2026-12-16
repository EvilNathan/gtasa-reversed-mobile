// NodeNamePluginFree.cpp — see NodeNamePluginFree.h. Bodies
// from the arm64 disassembly of RwStuff/NodeNamePlugin.cpp in
// the locked target (0x57405C..0x574218). Status: reversed,
// NOT verified.

#include "NodeNamePluginFree.h"

#include <cstring>

// ---- externals (other TUs, mangling TERAMATI via PLT) -----------
// babinfrm.cpp, not yet reversed in this repo; result ignored
// by Attach. RwFrameRegisterPlugin is declared in RwFrame.h.
RwBool RwFrameRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSizeCB)(const void*, int32, int32)); // 0x26B888
// bastream.cpp, not yet reversed; identical signatures to
// NativePipe.h (not included: it pulls unrelated layouts).
uint32 RwStreamRead(RwStream* stream, void* data,
                    uint32 length); // 0x28091C
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length); // 0x280A84
extern "C" void* RwEngineInstance;      // 0x89A358

// ---- module state -------------------------------------------------
static int32 gPluginOffset; // 0xC885C0 (.bss: 0 before Attach)

static char* NameSlot(void* object) {
    return static_cast<char*>(object) + gPluginOffset;
}
static const char* NameSlot(const void* object) {
    return static_cast<const char*>(object) + gPluginOffset;
}

static void* NodeNameConstructor(void* object, int32 offset,
                                 int32 size);
static void* NodeNameDestructor(void* object, int32 offset,
                                int32 size);
static void* NodeNameCopy(void* dst, const void* src, int32 offset,
                          int32 size);
static RwStream* NodeNameStreamRead(RwStream* stream, int32 length,
                                    void* object, int32 offset,
                                    int32 size);
static RwStream* NodeNameStreamWrite(RwStream* stream, int32 length,
                                     const void* object,
                                     int32 offset, int32 size);
static int32 NodeNameStreamGetSize(const void* object, int32 offset,
                                   int32 size);

// 0x57405C
RwBool NodeNamePluginAttach() {
    gPluginOffset = RwFrameRegisterPlugin(0x18, 0x0253F2FE,
                                          NodeNameConstructor,
                                          NodeNameDestructor,
                                          NodeNameCopy);
    RwFrameRegisterPluginStream(0x0253F2FE, NodeNameStreamRead,
                                NodeNameStreamWrite,
                                NodeNameStreamGetSize);
    return gPluginOffset != -1;
}

// 0x5740D4
static void* NodeNameConstructor(void* object, int32, int32) {
    if (gPluginOffset >= 1)
        NameSlot(object)[0] = '\0';
    return object;
}

// 0x5740EC
static void* NodeNameDestructor(void* object, int32, int32) {
    return object;
}

// 0x5740F0
static void* NodeNameCopy(void* dst, const void* src, int32, int32) {
    std::strncpy(NameSlot(dst), NameSlot(src), 0x17);
    return dst;
}

// 0x574128
static RwStream* NodeNameStreamRead(RwStream* stream, int32 length,
                                    void* object, int32, int32) {
    char* slot = NameSlot(object);
    RwStreamRead(stream, slot, static_cast<uint32>(length));
    slot[length] = '\0';
    return stream;
}

// 0x574170
static RwStream* NodeNameStreamWrite(RwStream* stream, int32 length,
                                     const void* object, int32,
                                     int32) {
    RwStreamWrite(stream, NameSlot(object),
                  static_cast<uint32>(length));
    return stream;
}

// 0x5741A8
static int32 NodeNameStreamGetSize(const void* object, int32, int32) {
    const char* slot = NameSlot(object);
    if (!slot)
        return 0;
    using StrlenFn = uint64 (*)(const char*);
    auto engineStrlen = *reinterpret_cast<StrlenFn*>(
        static_cast<char*>(RwEngineInstance) + 0x220);
    return static_cast<int32>(engineStrlen(slot));
}

// 0x5741DC
void SetFrameNodeName(RwFrame* frame, const char* name) {
    if (gPluginOffset < 1)
        return;
    char* slot = NameSlot(frame);
    std::strncpy(slot, name, 0x17);
    slot[0x17] = '\0';
}

// 0x574218
char* GetFrameNodeName(RwFrame* frame) {
    return gPluginOffset > 0 ? NameSlot(frame) : nullptr;
}
