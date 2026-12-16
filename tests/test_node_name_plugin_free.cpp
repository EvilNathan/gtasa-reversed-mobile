// Host tests for NodeNamePluginFree (RwStuff/NodeNamePlugin.cpp).
// No device, no game process. RwFrameRegisterPlugin is already
// reversed elsewhere (RwFrame.cpp), so it gets a weak recording
// stub; the not-yet-reversed externals (RwFrameRegisterPlugin-
// Stream, RwStreamRead/Write, RwEngineInstance storage) get
// strong recording fakes with the original symbol names. The
// file-static plugin callbacks are exercised through the
// pointers Attach registers.
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/NodeNamePluginFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- recording state ----------------------------------------------
using CtorFn = void* (*)(void*, int32, int32);
using CopyFn = void* (*)(void*, const void*, int32, int32);
using ReadFn = RwStream* (*)(RwStream*, int32, void*, int32, int32);
using WriteFn = RwStream* (*)(RwStream*, int32, const void*, int32,
                              int32);
using GetSizeFn = int32 (*)(const void*, int32, int32);

static int32 g_registerResult = 0xC8;
static int32 g_registerSize = -1;
static uint32 g_registerId = 0, g_streamId = 0;
static int g_registerCalls = 0, g_streamCalls = 0;
static CtorFn g_ctor = nullptr, g_dtor = nullptr;
static CopyFn g_copy = nullptr;
static ReadFn g_read = nullptr;
static WriteFn g_write = nullptr;
static GetSizeFn g_getSize = nullptr;
static char g_order[8] = {};
static int g_orderLen = 0;

static char g_readData[64] = {};
static uint32 g_readResult = 0;
static void* g_lastReadDst = nullptr;
static uint32 g_lastReadLen = 0;
static const void* g_lastWriteSrc = nullptr;
static uint32 g_lastWriteLen = 0;
static char g_written[64] = {};

static int g_strlenCalls = 0;
static uint64 FakeStrlen(const char* s) {
    ++g_strlenCalls;
    return std::strlen(s);
}
alignas(16) static unsigned char g_engine[0x400];

// ---- stubs / fakes --------------------------------------------------
extern "C" {
WEAK void* RwEngineInstance = g_engine;
}

// Already reversed in RwFrame.cpp: weak stub.
WEAK int32 RwFrameRegisterPlugin(int32 size, uint32 pluginID,
                                 RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB,
                                 RwPluginObjectCopy copyCB) {
    ++g_registerCalls;
    g_order[g_orderLen++] = 'R';
    g_registerSize = size;
    g_registerId = pluginID;
    g_ctor = constructCB;
    g_dtor = destructCB;
    g_copy = copyCB;
    return g_registerResult;
}

// Not yet reversed: strong recording fakes.
RwBool RwFrameRegisterPluginStream(uint32 pluginID, ReadFn readCB,
                                   WriteFn writeCB,
                                   GetSizeFn getSizeCB) {
    ++g_streamCalls;
    g_order[g_orderLen++] = 'S';
    g_streamId = pluginID;
    g_read = readCB;
    g_write = writeCB;
    g_getSize = getSizeCB;
    return 0; // Attach must ignore this
}
uint32 RwStreamRead(RwStream*, void* data, uint32 length) {
    g_lastReadDst = data;
    g_lastReadLen = length;
    std::memcpy(data, g_readData, length);
    return g_readResult;
}
RwStream* RwStreamWrite(RwStream*, const void* data, uint32 length) {
    g_lastWriteSrc = data;
    g_lastWriteLen = length;
    std::memcpy(g_written, data, length);
    return nullptr; // caller must ignore this
}

int main() {
    *reinterpret_cast<void**>(g_engine + 0x220) =
        reinterpret_cast<void*>(&FakeStrlen);

    // Frame storage with the plugin slot at +0xC8 and guard bytes
    // on both sides for the -1 / overflow quirks.
    alignas(16) static char buf[0xC8 + 0x18 + 8];
    RwFrame* frame = reinterpret_cast<RwFrame*>(buf);
    char* slot = buf + 0xC8;

    // Before Attach gPluginOffset is 0 (.bss): Get/Set are inert.
    std::memset(buf, 'x', sizeof(buf));
    CHECK(GetFrameNodeName(frame) == nullptr);
    SetFrameNodeName(frame, "nope");
    CHECK(buf[0] == 'x' && slot[0] == 'x');

    // Attach: size/id/callbacks, register before stream-register.
    CHECK(NodeNamePluginAttach() == 1);
    CHECK(g_registerCalls == 1 && g_streamCalls == 1);
    CHECK(std::strcmp(g_order, "RS") == 0);
    CHECK(g_registerSize == 0x18);
    CHECK(g_registerId == 0x0253F2FEu);
    CHECK(g_streamId == 0x0253F2FEu);
    CHECK(g_ctor && g_dtor && g_copy && g_read && g_write &&
          g_getSize);

    // Constructor zeroes only name[0]; destructor touches nothing.
    std::memset(buf, 'x', sizeof(buf));
    CHECK(g_ctor(buf, 0xC8, 0x18) == buf);
    CHECK(slot[0] == '\0' && slot[1] == 'x');
    CHECK(g_dtor(buf, 0xC8, 0x18) == buf);
    CHECK(slot[1] == 'x');

    // Set/Get roundtrip; strncpy zero-pads the 23 copied bytes.
    SetFrameNodeName(frame, "wheel_rf");
    CHECK(GetFrameNodeName(frame) == slot);
    CHECK(std::strcmp(slot, "wheel_rf") == 0);
    CHECK(slot[9] == '\0' && slot[22] == '\0' && slot[23] == '\0');

    // Long names truncate to 23 chars + forced terminator.
    SetFrameNodeName(frame, "abcdefghijklmnopqrstuvwxyz0123456789");
    CHECK(std::strlen(slot) == 23);
    CHECK(std::strncmp(slot, "abcdefghijklmnopqrstuvw", 23) == 0);
    CHECK(slot[23] == '\0');

    // Copy: 23 bytes, dst byte 23 preserved (no terminator added).
    alignas(16) static char srcBuf[0xC8 + 0x18 + 8];
    alignas(16) static char dstBuf[0xC8 + 0x18 + 8];
    std::memset(srcBuf, 's', sizeof(srcBuf));
    std::memset(dstBuf, 'd', sizeof(dstBuf));
    std::memcpy(srcBuf + 0xC8, "12345678901234567890123", 23);
    CHECK(g_copy(dstBuf, srcBuf, 0xC8, 0x18) == dstBuf);
    CHECK(std::memcmp(dstBuf + 0xC8, "12345678901234567890123", 23) ==
          0);
    CHECK(dstBuf[0xC8 + 23] == 'd');
    // Short copy zero-pads like strncpy.
    std::memcpy(srcBuf + 0xC8, "ab\0", 3);
    g_copy(dstBuf, srcBuf, 0xC8, 0x18);
    CHECK(std::strcmp(dstBuf + 0xC8, "ab") == 0);
    CHECK(dstBuf[0xC8 + 22] == '\0' && dstBuf[0xC8 + 23] == 'd');

    // StreamRead fills the slot, terminates at [length], returns
    // the stream even when the read reports 0 bytes.
    alignas(16) static char streamBuf[64];
    RwStream* stream = reinterpret_cast<RwStream*>(streamBuf);
    std::memset(buf, 'x', sizeof(buf));
    std::memcpy(g_readData, "hello", 5);
    g_readResult = 0;
    CHECK(g_read(stream, 5, buf, 0xC8, 0x18) == stream);
    CHECK(g_lastReadDst == slot && g_lastReadLen == 5);
    CHECK(std::strcmp(slot, "hello") == 0 && slot[6] == 'x');
    // length == slot size writes the terminator one past the slot.
    std::memset(g_readData, 'y', 0x18);
    g_read(stream, 0x18, buf, 0xC8, 0x18);
    CHECK(slot[0x18] == '\0');

    // StreamWrite passes slot+length, returns stream, ignores the
    // null result from RwStreamWrite.
    SetFrameNodeName(frame, "door_lf");
    CHECK(g_write(stream, 7, buf, 0xC8, 0x18) == stream);
    CHECK(g_lastWriteSrc == slot && g_lastWriteLen == 7);
    CHECK(std::memcmp(g_written, "door_lf", 7) == 0);

    // GetSize goes through engine strlen at +0x220.
    g_strlenCalls = 0;
    CHECK(g_getSize(buf, 0xC8, 0x18) == 7);
    CHECK(g_strlenCalls == 1);

    // Offset 0 (registration "succeeds" with 0): Attach still
    // returns 1 (only -1 fails), Get/Set/ctor stay inert, and
    // GetSize(nullptr) hits the null-sum early return.
    g_registerResult = 0;
    CHECK(NodeNamePluginAttach() == 1);
    CHECK(GetFrameNodeName(frame) == nullptr);
    std::memset(buf, 'x', sizeof(buf));
    SetFrameNodeName(frame, "nope");
    CHECK(buf[0] == 'x');
    CHECK(g_ctor(buf, 0, 0x18) == buf && buf[0] == 'x');
    g_strlenCalls = 0;
    CHECK(g_getSize(nullptr, 0, 0x18) == 0);
    CHECK(g_strlenCalls == 0);

    // Offset -1: Attach returns 0 but stream registration still
    // ran; Get/Set/ctor inert, yet Copy has no guard and copies
    // at object-1 (quirk).
    g_registerResult = -1;
    const int streamCallsBefore = g_streamCalls;
    CHECK(NodeNamePluginAttach() == 0);
    CHECK(g_streamCalls == streamCallsBefore + 1);
    CHECK(GetFrameNodeName(frame) == nullptr);
    std::memset(srcBuf, 's', sizeof(srcBuf));
    std::memset(dstBuf, 'd', sizeof(dstBuf));
    std::memcpy(srcBuf, "neg", 4); // src slot is (srcBuf+1)-1
    g_copy(dstBuf + 1, srcBuf + 1, -1, 0x18);
    CHECK(std::strcmp(dstBuf, "neg") == 0);

    if (failures == 0)
        std::printf("test_node_name_plugin_free: OK\n");
    return failures ? 1 : 0;
}
