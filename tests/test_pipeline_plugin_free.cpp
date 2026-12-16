// Host tests for PipelinePluginFree (RwStuff/PipelinePlugin.cpp).
// No device, no game process. RpAtomicRegisterPlugin(Stream)
// are already reversed elsewhere (RwClump.cpp), so they get weak
// recording stubs; the not-yet-reversed externals
// (RwStreamRead/Write) get strong recording fakes with the
// original symbol names. The file-static plugin callbacks are
// exercised through the pointers Attach registers.
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/PipelinePluginFree.h"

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
static int32 g_registerResult = 0x40;
static RwBool g_streamResult = 1;
static int32 g_registerSize = -1;
static uint32 g_registerId = 0, g_streamId = 0;
static int g_registerCalls = 0, g_streamCalls = 0;
static RwPluginObjectConstructor g_ctor = nullptr;
static RwPluginObjectDestructor g_dtor = nullptr;
static RwPluginObjectCopy g_copy = nullptr;
static RwPluginDataChunkReadCallBack g_read = nullptr;
static RwPluginDataChunkWriteCallBack g_write = nullptr;
static RwPluginDataChunkGetSizeCallBack g_getSize = nullptr;
static char g_order[8] = {};
static int g_orderLen = 0;

static unsigned char g_readData[64] = {};
static uint32 g_readResult = 0;
static void* g_lastReadDst = nullptr;
static uint32 g_lastReadLen = 0;
static const void* g_lastWriteSrc = nullptr;
static uint32 g_lastWriteLen = 0;
static unsigned char g_written[64] = {};

// ---- stubs / fakes --------------------------------------------------
// Already reversed in RwClump.cpp: weak stubs.
WEAK int32 RpAtomicRegisterPlugin(int32 size, uint32 pluginID,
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
WEAK RwBool RpAtomicRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    ++g_streamCalls;
    g_order[g_orderLen++] = 'S';
    g_streamId = pluginID;
    g_read = readCB;
    g_write = writeCB;
    g_getSize = getSizeCB;
    return g_streamResult;
}

// Not yet reversed: strong recording fakes.
uint32 RwStreamRead(RwStream*, void* data, uint32 length) {
    g_lastReadDst = data;
    g_lastReadLen = length;
    std::memcpy(data, g_readData,
                length < sizeof(g_readData) ? length
                                            : sizeof(g_readData));
    return g_readResult;
}
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length) {
    g_lastWriteSrc = data;
    g_lastWriteLen = length;
    std::memcpy(g_written, data,
                length < sizeof(g_written) ? length
                                           : sizeof(g_written));
    return stream;
}

static uint32 SlotAt(const unsigned char* buf, int32 offset) {
    uint32 v;
    std::memcpy(&v, buf + offset, sizeof(v));
    return v;
}
static void PutSlot(unsigned char* buf, int32 offset, uint32 v) {
    std::memcpy(buf + offset, &v, sizeof(v));
}

int main() {
    alignas(16) unsigned char buf[256];
    alignas(16) unsigned char srcBuf[256];
    alignas(16) unsigned char dstBuf[256];
    auto* atomic = reinterpret_cast<RpAtomic*>(buf);
    auto* stream = reinterpret_cast<RwStream*>(buf + 128);

    // Before Attach gPluginOffset is -1 (.data): Get/Set have no
    // guard and touch atomic-1 (quirk).
    std::memset(buf, 0, sizeof(buf));
    PutSlot(buf, 0, 0x53F2009Cu);
    CHECK(GetPipelineID(reinterpret_cast<RpAtomic*>(buf + 1)) ==
          0x53F2009Cu);
    CHECK(SetPipelineID(reinterpret_cast<RpAtomic*>(buf + 1),
                        0x53F20098u) == 0x53F20098u);
    CHECK(SlotAt(buf, 0) == 0x53F20098u);

    // Attach success: size 4, ID 0x0253F2F3, null destructor,
    // register before stream-register, returns 1.
    g_registerResult = 0x40;
    g_streamResult = 1;
    CHECK(PipelinePluginAttach() == 1);
    CHECK(g_registerCalls == 1 && g_streamCalls == 1);
    CHECK(g_orderLen == 2 && g_order[0] == 'R' && g_order[1] == 'S');
    CHECK(g_registerSize == 4);
    CHECK(g_registerId == 0x0253F2F3u);
    CHECK(g_streamId == 0x0253F2F3u);
    CHECK(g_ctor != nullptr && g_dtor == nullptr && g_copy != nullptr);
    CHECK(g_read != nullptr && g_write != nullptr &&
          g_getSize != nullptr);

    // Constructor zeroes only the slot, returns the object, and
    // ignores its offset/size parameters.
    std::memset(buf, 0xAB, sizeof(buf));
    CHECK(g_ctor(buf, 999, 999) == buf);
    CHECK(SlotAt(buf, 0x40) == 0);
    CHECK(buf[0x3F] == 0xAB && buf[0x44] == 0xAB);

    // Get/Set round-trip at the registered offset; Set returns
    // the ID itself.
    CHECK(GetPipelineID(atomic) == 0);
    CHECK(SetPipelineID(atomic, 0x53F2009Au) == 0x53F2009Au);
    CHECK(SlotAt(buf, 0x40) == 0x53F2009Au);
    CHECK(GetPipelineID(atomic) == 0x53F2009Au);
    CHECK(SetPipelineID(atomic, 0) == 0);
    CHECK(GetPipelineID(atomic) == 0);

    // Copy moves only the slot, returns dst.
    std::memset(srcBuf, 0x11, sizeof(srcBuf));
    std::memset(dstBuf, 0x22, sizeof(dstBuf));
    PutSlot(srcBuf, 0x40, 0xDEADBEEFu);
    CHECK(g_copy(dstBuf, srcBuf, 999, 999) == dstBuf);
    CHECK(SlotAt(dstBuf, 0x40) == 0xDEADBEEFu);
    CHECK(dstBuf[0x3F] == 0x22 && dstBuf[0x44] == 0x22);

    // StreamGetSize: 0 for a zero ID (not streamed), else 4.
    PutSlot(buf, 0x40, 0);
    CHECK(g_getSize(buf, 999, 999) == 0);
    PutSlot(buf, 0x40, 1);
    CHECK(g_getSize(buf, 999, 999) == 4);
    PutSlot(buf, 0x40, 0xFFFFFFFFu);
    CHECK(g_getSize(buf, 999, 999) == 4);

    // StreamRead fills the slot from the stream, ignores the
    // read result, returns the stream.
    std::memset(buf, 0, sizeof(buf));
    PutSlot(g_readData, 0, 0x53F2009Cu);
    g_readResult = 0; // short/failed read: still ignored
    CHECK(g_read(stream, 4, buf, 999, 999) == stream);
    CHECK(g_lastReadDst == buf + 0x40);
    CHECK(g_lastReadLen == 4);
    CHECK(SlotAt(buf, 0x40) == 0x53F2009Cu);

    // StreamWrite writes the slot, returns the stream.
    std::memset(g_written, 0, sizeof(g_written));
    CHECK(g_write(stream, 4, buf, 999, 999) == stream);
    CHECK(g_lastWriteSrc == buf + 0x40);
    CHECK(g_lastWriteLen == 4);
    CHECK(SlotAt(g_written, 0) == 0x53F2009Cu);

    // Length passes through as uint32 (negative wraps, quirk);
    // the fake caps its memcpy.
    CHECK(g_read(stream, -1, buf, 0, 4) == stream);
    CHECK(g_lastReadLen == 0xFFFFFFFFu);
    CHECK(g_write(stream, -1, buf, 0, 4) == stream);
    CHECK(g_lastWriteLen == 0xFFFFFFFFu);

    // Stream registration returning 0 counts as success (sign
    // test only, quirk): Attach still returns 1, offset kept.
    g_registerResult = 0x40;
    g_streamResult = 0;
    CHECK(PipelinePluginAttach() == 1);
    PutSlot(buf, 0x40, 0x12345678u);
    CHECK(GetPipelineID(atomic) == 0x12345678u);

    // Negative stream result: Attach returns 0 and resets the
    // offset to -1 (Get touches atomic-1 again).
    g_streamResult = -1;
    CHECK(PipelinePluginAttach() == 0);
    std::memset(buf, 0, sizeof(buf));
    PutSlot(buf, 0, 0xABCDEF01u);
    CHECK(GetPipelineID(reinterpret_cast<RpAtomic*>(buf + 1)) ==
          0xABCDEF01u);
    // Constructor is inert while offset < 1.
    CHECK(g_ctor(buf + 1, -1, 4) == buf + 1);
    CHECK(SlotAt(buf, 0) == 0xABCDEF01u);
    // Copy/GetSize have no guard and work at object-1 (quirk).
    std::memset(srcBuf, 0, sizeof(srcBuf));
    std::memset(dstBuf, 0, sizeof(dstBuf));
    PutSlot(srcBuf, 0, 0x0BADF00Du);
    CHECK(g_copy(dstBuf + 1, srcBuf + 1, -1, 4) == dstBuf + 1);
    CHECK(SlotAt(dstBuf, 0) == 0x0BADF00Du);
    CHECK(g_getSize(srcBuf + 1, -1, 4) == 4);
    PutSlot(srcBuf, 0, 0);
    CHECK(g_getSize(srcBuf + 1, -1, 4) == 0);

    // Register failure (-1): Attach returns 0 and the stream
    // registration does NOT run (unlike NodeNamePlugin).
    g_registerResult = -1;
    g_streamResult = 1;
    const int streamCallsBefore = g_streamCalls;
    CHECK(PipelinePluginAttach() == 0);
    CHECK(g_streamCalls == streamCallsBefore);

    // Offset 0: Attach returns 1 (0 != -1), constructor inert
    // (guard is >= 1), Get/Set use object+0.
    g_registerResult = 0;
    CHECK(PipelinePluginAttach() == 1);
    std::memset(buf, 0xCD, sizeof(buf));
    PutSlot(buf, 0, 0x77777777u);
    CHECK(g_ctor(buf, 0, 4) == buf);
    CHECK(SlotAt(buf, 0) == 0x77777777u);
    CHECK(GetPipelineID(atomic) == 0x77777777u);
    CHECK(SetPipelineID(atomic, 5) == 5);
    CHECK(SlotAt(buf, 0) == 5);

    if (failures == 0)
        std::printf("test_pipeline_plugin_free: OK\n");
    return failures ? 1 : 0;
}
