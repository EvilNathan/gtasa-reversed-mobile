// Host tests for RwBinCamera (babincam.cpp). No device, no
// game process. Symbols already reversed elsewhere
// (RwCamera.cpp) are stubbed weak so this TU links standalone;
// the stream/plugin-registry/mem/error externals get strong
// recording fakes with the original mangled names. No
// libc/libm/std::/new/delete/vtable stubs (the test itself
// may use the standard library).
#undef NDEBUG
#include "../source/game/Renderer/RwBinCamera.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- globals owned by other TUs ------------------------------------
// cameraTKList (0x20 RwPluginRegistry) is owned by
// bacamera.cpp; weak-stub it here.
__attribute__((weak)) alignas(8) unsigned char stub_cameraTKList[0x20]
    asm("cameraTKList") = {0xB0, 0x1, 0, 0, 0xB0, 0x1, 0, 0};

// ---- recording fakes -------------------------------------------------
static std::vector<std::string> g_log;
static void Log(const char* s) { g_log.emplace_back(s); }
static int LogIndex(const char* s) {
    for (size_t i = 0; i < g_log.size(); ++i)
        if (g_log[i] == s)
            return static_cast<int>(i);
    return -1;
}

struct FakeStream {
    std::vector<unsigned char> in;
    size_t pos = 0;
    std::vector<unsigned char> out;
};
static RwStream* AsStream(FakeStream* s) {
    return reinterpret_cast<RwStream*>(s);
}

static bool g_findOk = true;
static uint32 g_findLength = 0x20;
static uint32 g_findVersion = 0x36003;
static uint32 g_findType = 0;
static bool g_findVersionNull = false;
RwBool RwStreamFindChunk(RwStream*, uint32 type, uint32* length,
                         uint32* version) {
    Log("FindChunk");
    g_findType = type;
    g_findVersionNull = version == nullptr;
    if (!g_findOk)
        return 0;
    *length = g_findLength;
    if (version)
        *version = g_findVersion;
    return 1;
}
static int32 g_readShortBy = 0; // return length - this
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    Log("StreamRead");
    FakeStream* s = reinterpret_cast<FakeStream*>(stream);
    uint32 n = length - static_cast<uint32>(g_readShortBy);
    if (s->pos + n > s->in.size())
        n = static_cast<uint32>(s->in.size() - s->pos);
    std::memcpy(buffer, s->in.data() + s->pos, n);
    s->pos += n;
    return n;
}
static bool g_writeOk = true;
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    Log("StreamWrite");
    if (!g_writeOk)
        return nullptr;
    FakeStream* s = reinterpret_cast<FakeStream*>(stream);
    const unsigned char* p = static_cast<const unsigned char*>(buffer);
    s->out.insert(s->out.end(), p, p + length);
    return stream;
}
static uint32 g_skipArg = 0;
static bool g_skipOk = true;
RwStream* RwStreamSkip(RwStream* stream, uint32 length) {
    Log("StreamSkip");
    g_skipArg = length;
    return g_skipOk ? stream : nullptr;
}
struct HeaderCall {
    int32 type, size;
    uint32 version, buildNum;
};
static std::vector<HeaderCall> g_headers;
static int32 g_headerFailAt = -1; // index of header call to fail
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    Log("ChunkHeader");
    int32 idx = static_cast<int32>(g_headers.size());
    g_headers.push_back({type, size, version, buildNum});
    return idx == g_headerFailAt ? nullptr : stream;
}
static std::vector<std::string> g_mem;
static void* MemFake(const char* name, void* mem, uint32 size) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s:%u", name, size);
    g_mem.emplace_back(buf);
    return mem;
}
void* RwMemNative32(void* m, uint32 s) { return MemFake("Native32", m, s); }
void* RwMemLittleEndian32(void* m, uint32 s) {
    return MemFake("LittleEndian32", m, s);
}
void* RwMemRealToFloat32(void* m, uint32 s) {
    return MemFake("RealToFloat32", m, s);
}
void* RwMemFloat32ToReal(void* m, uint32 s) {
    return MemFake("Float32ToReal", m, s);
}
static int32 g_errorCode = 0;
static RwError g_setError{-1, -1};
int32 _rwerror(int32 code, ...) {
    g_errorCode = code;
    return code;
}
void RwErrorSet(RwError* error) { g_setError = *error; }

static const void* g_registrySeen = nullptr;
static uint32 g_pluginIdSeen = 0;
static const void* g_cbSeen[3] = {};
static RwBool g_registryRet = 7;
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    g_registrySeen = registry;
    g_pluginIdSeen = pluginID;
    g_cbSeen[0] = reinterpret_cast<const void*>(readCB);
    g_cbSeen[1] = reinterpret_cast<const void*>(writeCB);
    g_cbSeen[2] = reinterpret_cast<const void*>(getSizeCB);
    return g_registryRet;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB) {
    g_registrySeen = registry;
    g_pluginIdSeen = pluginID;
    g_cbSeen[0] = reinterpret_cast<const void*>(alwaysCB);
    return g_registryRet;
}
static int32 g_pluginSize = 0x40;
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void*) {
    Log("RegistryGetSize");
    g_registrySeen = registry;
    return g_pluginSize;
}
static bool g_pluginWriteOk = true;
static bool g_pluginReadOk = true;
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, const void*) {
    Log("RegistryWrite");
    g_registrySeen = registry;
    return g_pluginWriteOk ? stream : nullptr;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void*) {
    Log("RegistryRead");
    g_registrySeen = registry;
    return g_pluginReadOk ? stream : nullptr;
}

// Camera storage + weak fakes for the already-reversed
// bacamera.cpp symbols.
alignas(8) static unsigned char g_camBytes[0x1B0];
static RwCamera* Cam() {
    return reinterpret_cast<RwCamera*>(g_camBytes);
}
static bool g_createOk = true;
__attribute__((weak)) RwCamera* RwCameraCreate() {
    Log("CameraCreate");
    std::memset(g_camBytes, 0, sizeof(g_camBytes));
    return g_createOk ? Cam() : nullptr;
}
__attribute__((weak)) RwCamera* RwCameraSetViewWindow(
    RwCamera* camera, const RwV2d* v) {
    Log("SetViewWindow");
    camera->viewWindow[0] = v->x;
    camera->viewWindow[1] = v->y;
    return camera;
}
__attribute__((weak)) RwCamera* RwCameraSetViewOffset(
    RwCamera* camera, const RwV2d* v) {
    Log("SetViewOffset");
    camera->viewOffset[0] = v->x;
    camera->viewOffset[1] = v->y;
    return camera;
}
__attribute__((weak)) RwCamera* RwCameraSetNearClipPlane(
    RwCamera* camera, float f) {
    Log("SetNear");
    camera->nearPlane = f;
    return camera;
}
__attribute__((weak)) RwCamera* RwCameraSetFarClipPlane(
    RwCamera* camera, float f) {
    Log("SetFar");
    camera->farPlane = f;
    return camera;
}
static bool g_projectionOk = true;
__attribute__((weak)) RwCamera* RwCameraSetProjection(
    RwCamera* camera, RwCameraProjection p) {
    Log("SetProjection");
    if (!g_projectionOk)
        return nullptr; // rejected; caller must ignore (quirk)
    camera->projectionType = p;
    return camera;
}

static void Reset() {
    g_log.clear();
    g_mem.clear();
    g_headers.clear();
    g_findOk = true;
    g_findLength = 0x20;
    g_findVersion = 0x36003;
    g_readShortBy = 0;
    g_writeOk = true;
    g_skipOk = true;
    g_headerFailAt = -1;
    g_pluginSize = 0x40;
    g_pluginWriteOk = true;
    g_pluginReadOk = true;
    g_createOk = true;
    g_projectionOk = true;
    g_errorCode = 0;
    g_setError = {-1, -1};
    std::memset(g_camBytes, 0, sizeof(g_camBytes));
}

static rwStreamCamera SampleChunk() {
    rwStreamCamera c;
    c.viewWindow = {0.5f, 0.25f};
    c.viewOffset = {1.5f, -2.5f};
    c.nearPlane = 0.1f;
    c.farPlane = 300.0f;
    c.fogPlane = 200.0f;
    c.projection = 1;
    return c;
}
static FakeStream StreamWith(const rwStreamCamera& c, size_t bytes) {
    FakeStream s;
    const unsigned char* p =
        reinterpret_cast<const unsigned char*>(&c);
    s.in.assign(p, p + bytes);
    return s;
}
static bool MemSeq(std::vector<std::string> want) {
    return g_mem == want;
}

int main() {
    // Registration tail-calls forward to cameraTKList.
    Reset();
    auto readCB = [](RwStream*, int32, void*, int32, int32) {
        return static_cast<RwStream*>(nullptr);
    };
    auto writeCB = [](RwStream*, int32, const void*, int32, int32) {
        return static_cast<RwStream*>(nullptr);
    };
    auto sizeCB = [](const void*, int32, int32) { return 0; };
    CHECK(RwCameraRegisterPluginStream(0x1234, readCB, writeCB,
                                       sizeCB) == 7);
    CHECK(g_registrySeen == &cameraTKList);
    CHECK(g_pluginIdSeen == 0x1234);
    CHECK(g_cbSeen[0] ==
          reinterpret_cast<const void*>(+readCB));
    CHECK(g_cbSeen[2] ==
          reinterpret_cast<const void*>(+sizeCB));
    auto alwaysCB = [](void*, int32, int32) { return 0; };
    CHECK(RwCameraSetStreamAlwaysCallBack(0x99, alwaysCB) == 7);
    CHECK(g_registrySeen == &cameraTKList && g_pluginIdSeen == 0x99);
    CHECK(g_cbSeen[0] ==
          reinterpret_cast<const void*>(+alwaysCB));

    // GetSize = plugin size + 0x38.
    Reset();
    CHECK(RwCameraStreamGetSize(Cam()) == 0x40 + 0x38);
    CHECK(g_registrySeen == &cameraTKList);

    // StreamWrite success: headers, bytes, conversion order.
    Reset();
    RwCamera* cam = Cam();
    cam->projectionType = 2;
    cam->viewWindow[0] = 0.5f;
    cam->viewWindow[1] = 0.25f;
    cam->viewOffset[0] = 1.5f;
    cam->viewOffset[1] = -2.5f;
    cam->nearPlane = 0.1f;
    cam->farPlane = 300.0f;
    cam->fogPlane = 200.0f;
    FakeStream ws;
    CHECK(RwCameraStreamWrite(cam, AsStream(&ws)) == cam);
    CHECK(g_headers.size() == 2);
    CHECK(g_headers[0].type == 5 &&
          g_headers[0].size == 0x40 + 0x38 &&
          g_headers[0].version == 0x36003 &&
          g_headers[0].buildNum == 0xFFFF);
    CHECK(g_headers[1].type == 1 && g_headers[1].size == 0x20);
    CHECK(ws.out.size() == 0x20);
    rwStreamCamera written;
    std::memcpy(&written, ws.out.data(), 0x20);
    CHECK(written.viewWindow.x == 0.5f &&
          written.viewWindow.y == 0.25f);
    CHECK(written.viewOffset.x == 1.5f &&
          written.viewOffset.y == -2.5f);
    CHECK(written.nearPlane == 0.1f && written.farPlane == 300.0f);
    CHECK(written.fogPlane == 200.0f && written.projection == 2);
    CHECK(MemSeq({"RealToFloat32:8", "RealToFloat32:8",
                  "RealToFloat32:4", "RealToFloat32:4",
                  "RealToFloat32:4", "LittleEndian32:32"}));
    CHECK(LogIndex("RegistryWrite") > LogIndex("StreamWrite"));

    // StreamWrite failures all return nullptr.
    Reset();
    g_headerFailAt = 0;
    CHECK(RwCameraStreamWrite(Cam(), AsStream(&ws)) == nullptr);
    CHECK(g_headers.size() == 1);
    Reset();
    g_headerFailAt = 1;
    CHECK(RwCameraStreamWrite(Cam(), AsStream(&ws)) == nullptr);
    Reset();
    g_writeOk = false;
    CHECK(RwCameraStreamWrite(Cam(), AsStream(&ws)) == nullptr);
    CHECK(LogIndex("RegistryWrite") == -1);
    Reset();
    g_pluginWriteOk = false;
    CHECK(RwCameraStreamWrite(Cam(), AsStream(&ws)) == nullptr);

    // StreamRead success: plugin read before setters, fields
    // applied, fog stored directly.
    Reset();
    rwStreamCamera sample = SampleChunk();
    FakeStream rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == Cam());
    CHECK(g_findType == 1 && !g_findVersionNull);
    CHECK(Cam()->viewWindow[0] == 0.5f &&
          Cam()->viewWindow[1] == 0.25f);
    CHECK(Cam()->viewOffset[0] == 1.5f &&
          Cam()->viewOffset[1] == -2.5f);
    CHECK(Cam()->nearPlane == 0.1f && Cam()->farPlane == 300.0f);
    CHECK(Cam()->fogPlane == 200.0f);
    CHECK(Cam()->projectionType == 1);
    CHECK(MemSeq({"Native32:32", "Float32ToReal:8",
                  "Float32ToReal:8", "Float32ToReal:4",
                  "Float32ToReal:4", "Float32ToReal:4"}));
    CHECK(LogIndex("RegistryRead") < LogIndex("SetViewWindow"));
    CHECK(LogIndex("SetViewWindow") < LogIndex("SetViewOffset"));
    CHECK(LogIndex("SetNear") < LogIndex("SetFar"));
    CHECK(LogIndex("SetFar") < LogIndex("SetProjection"));

    // Rejected projection is ignored; camera still returned.
    Reset();
    g_projectionOk = false;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == Cam());

    // Short chunk: tail stays zero (quirk).
    Reset();
    g_findLength = 0x10;
    rs = StreamWith(sample, 0x10);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == Cam());
    CHECK(Cam()->nearPlane == 0.0f && Cam()->fogPlane == 0.0f);
    CHECK(Cam()->viewWindow[0] == 0.5f);

    // Version window boundaries.
    Reset();
    g_findVersion = 0x34000;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == Cam());
    Reset();
    g_findVersion = 0x36004; // ((v-0x34000)>>2) == 0x801
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == nullptr);
    CHECK(g_errorCode == static_cast<int32>(0x80000004u));
    CHECK(g_setError.pluginID == 0 &&
          g_setError.errorCode == static_cast<int32>(0x80000004u));
    CHECK(LogIndex("CameraCreate") == -1);

    // StreamRead failures.
    Reset();
    g_findOk = false;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == nullptr);
    Reset();
    g_readShortBy = 1;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == nullptr);
    CHECK(LogIndex("CameraCreate") == -1);
    Reset();
    g_createOk = false;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == nullptr);
    CHECK(LogIndex("RegistryRead") == -1);
    Reset();
    g_pluginReadOk = false;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraStreamRead(AsStream(&rs)) == nullptr);
    CHECK(LogIndex("SetViewWindow") == -1); // fields never applied

    // ChunkInfoRead success with extra chunk bytes to skip.
    Reset();
    g_findLength = 0x28;
    rs = StreamWith(sample, 0x20);
    rwStreamCamera info;
    std::memset(&info, 0xFF, sizeof(info));
    int32 bytes = -1;
    CHECK(RwCameraChunkInfoRead(AsStream(&rs), &info, &bytes) ==
          &info);
    CHECK(g_findType == 1 && g_findVersionNull);
    CHECK(bytes == 0x28 + 0xC);
    CHECK(g_skipArg == 0x8);
    CHECK(info.viewWindow.x == 0.5f && info.fogPlane == 200.0f &&
          info.projection == 1);
    CHECK(MemSeq({"Native32:32", "Float32ToReal:8",
                  "Float32ToReal:8", "Float32ToReal:4",
                  "Float32ToReal:4", "Float32ToReal:4"}));

    // Skip failure ignored; short chunk wraps the skip (quirk).
    Reset();
    g_findLength = 0x10;
    g_skipOk = false;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraChunkInfoRead(AsStream(&rs), &info, &bytes) ==
          &info);
    CHECK(bytes == 0x10 + 0xC);
    CHECK(g_skipArg == 0x10u - 0x20u);

    // ChunkInfoRead failures: find failure leaves info/bytes
    // untouched; short read leaves info zeroed (quirk).
    Reset();
    g_findOk = false;
    std::memset(&info, 0xFF, sizeof(info));
    bytes = -1;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraChunkInfoRead(AsStream(&rs), &info, &bytes) ==
          nullptr);
    CHECK(info.projection == 0xFFFFFFFFu && bytes == -1);
    Reset();
    g_readShortBy = 4;
    std::memset(&info, 0xFF, sizeof(info));
    bytes = -1;
    rs = StreamWith(sample, 0x20);
    CHECK(RwCameraChunkInfoRead(AsStream(&rs), &info, &bytes) ==
          nullptr);
    // Zeroed first, then the partial read overwrites the head;
    // the unread tail (projection) stays zero, not 0xFF.
    CHECK(info.viewWindow.x == 0.5f && info.projection == 0);
    CHECK(bytes == -1);

    if (failures == 0)
        std::printf("test_rw_bin_camera: all checks passed\n");
    return failures ? 1 : 0;
}
