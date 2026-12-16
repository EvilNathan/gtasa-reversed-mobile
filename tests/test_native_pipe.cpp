// Host tests for the native.cpp free functions (reversed,
// not device-verified). Externals are stubbed weak, out of
// line and first, so real definitions win if linked later.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/NativePipe.h"
#include "../source/game/Renderer/ImplArrays.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

// ---- weak external stubs -----------------------------------

static RpSkin* stubSkin;
static RwMatrixWeights* stubWeights;
static uint32* stubIndices;
static uint8* stubExtra;
static int stubGetWorldCalls;

extern "C" __attribute__((weak)) RpSkin* RpSkinGeometryGetSkin(
    RpGeometry*) {
    return stubSkin;
}
extern "C" __attribute__((weak)) RwMatrixWeights*
RpSkinGetVertexBoneWeights(RpSkin*) {
    return stubWeights;
}
extern "C" __attribute__((weak)) uint32*
RpSkinGetVertexBoneIndices(RpSkin*) {
    return stubIndices;
}
__attribute__((weak)) uint8* GetExtraColorPtr(RpGeometry*) {
    return stubExtra;
}
__attribute__((weak)) RpWorld* RpWorldSectorGetWorld(
    const RpWorldSector*) {
    stubGetWorldCalls++;
    return nullptr;
}

// Stream write capture: WriteInt32 values, WriteStreamInfo
// fields, and the interleaved buffer bytes.
static int32 stubWrittenInts[16];
static int stubWrittenIntCalls;
static int32 stubInfo[16][6];
static int stubInfoCalls;
static bool stubInfoFail;
static uint8 stubWrittenData[4096];
static uint32 stubWrittenDataSize;
static bool stubWriteFail;

__attribute__((weak)) RwStream* RwStreamWriteInt32(
    RwStream* stream, const int32* ints, uint32) {
    stubWrittenInts[stubWrittenIntCalls++] = *ints;
    return stream;
}
__attribute__((weak)) bool
_rpGeometryStreamBuilder::WriteStreamInfo(RwStream*) const {
    stubInfo[stubInfoCalls][0] = type;
    stubInfo[stubInfoCalls][1] = desc.format;
    stubInfo[stubInfoCalls][2] = desc.normalized;
    stubInfo[stubInfoCalls][3] = static_cast<int32>(desc.count);
    stubInfo[stubInfoCalls][4] = static_cast<int32>(desc.stride);
    stubInfo[stubInfoCalls][5] = static_cast<int32>(desc.offset);
    stubInfoCalls++;
    return !stubInfoFail;
}
__attribute__((weak)) RwStream* RwStreamWrite(
    RwStream* stream, const void* data, uint32 length) {
    if (stubWriteFail)
        return nullptr;
    std::memcpy(stubWrittenData, data, length);
    stubWrittenDataSize = length;
    return stream;
}

// Stream read feed: queued int32s, then raw buffer bytes.
static int32 stubReadInts[128];
static int stubReadIntCount;
static int stubReadIntPos;
static uint8 stubReadData[4096];
static uint32 stubReadDataSize;
static bool stubReadFail;

__attribute__((weak)) RwStream* RwStreamReadInt32(
    RwStream* stream, int32* ints, uint32) {
    *ints = stubReadInts[stubReadIntPos++];
    return stream;
}
__attribute__((weak)) uint32 RwStreamRead(RwStream*, void* data,
                                          uint32 length) {
    if (stubReadFail)
        return 0;
    std::memcpy(data, stubReadData, length);
    return length;
}

// emu_Arrays capture.
static int stubResetCalls;
static struct {
    GLuint index;
    int32 size;
    GLenum type;
    GLboolean normalized;
    int32 offset;
} stubAttribs[16];
static int stubAttribCalls;
static void* stubVertexPtr;
static GLuint stubVertexBuffSize;
static GLuint stubVertexCount;
static GLuint stubVertexStride;
static GLboolean stubStoreSkip;
static GLboolean stubStoreShare;

__attribute__((weak)) void emu_ArraysReset() {
    stubResetCalls++;
}
__attribute__((weak)) void emu_ArraysVertexAttrib(
    GLuint index, int32 size, GLenum type, GLboolean normalized,
    int32 offset) {
    stubAttribs[stubAttribCalls++] = {index, size, type,
                                      normalized, offset};
}
__attribute__((weak)) void emu_ArraysVertex(void* vertices,
                                            GLuint buffSize,
                                            GLuint vertexCount,
                                            GLuint vertexStride) {
    stubVertexPtr = vertices;
    stubVertexBuffSize = buffSize;
    stubVertexCount = vertexCount;
    stubVertexStride = vertexStride;
}
__attribute__((weak)) unsigned long long emu_ArraysStore(
    GLboolean skipGPU, GLboolean shareVertex) {
    stubStoreSkip = skipGPU;
    stubStoreShare = shareVertex;
    return 0xABC0;
}

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static RwStream* const kStream =
    reinterpret_cast<RwStream*>(static_cast<uintptr_t>(0x1234));

static void ResetStubs() {
    stubSkin = nullptr;
    stubWeights = nullptr;
    stubIndices = nullptr;
    stubExtra = nullptr;
    stubGetWorldCalls = 0;
    stubWrittenIntCalls = 0;
    stubInfoCalls = 0;
    stubInfoFail = false;
    stubWrittenDataSize = 0;
    stubWriteFail = false;
    stubReadIntCount = 0;
    stubReadIntPos = 0;
    stubReadDataSize = 0;
    stubReadFail = false;
    stubResetCalls = 0;
    stubAttribCalls = 0;
    stubVertexPtr = nullptr;
    modelNightBoost = false;
    modelForceColorAlpha = false;
}

int main() {
    // CompressNormal / CompressTexCoord / VertexAttrFormatToGL.
    CHECK(_rpGeometryNativeCompressNormal(0.0f) == 0);
    CHECK(_rpGeometryNativeCompressNormal(1.0f) == 127);
    CHECK(_rpGeometryNativeCompressNormal(-1.0f) == -127);
    CHECK(_rpGeometryNativeCompressNormal(0.5f) == 64);
    CHECK(_rpGeometryNativeCompressNormal(-0.5f) == -63);
    CHECK(_rpGeometryNativeCompressNormal(9.0f) == 127);
    CHECK(_rpGeometryNativeCompressNormal(-9.0f) == -128);
    CHECK(_rpGeometryNativeCompressNormal(NAN) == 0);
    CHECK(_rpGeometryNativeCompressTexCoord(1.0f) == 512);
    CHECK(_rpGeometryNativeCompressTexCoord(-1.5f) == -768);
    CHECK(_rpGeometryNativeCompressTexCoord(0.001f) == 0);
    CHECK(VertexAttrFormatToGL(VAF_Float) == 0x1406);
    CHECK(VertexAttrFormatToGL(VAF_Byte) == 0x1400);
    CHECK(VertexAttrFormatToGL(VAF_UByte) == 0x1401);
    CHECK(VertexAttrFormatToGL(VAF_Short) == 0x1402);
    CHECK(VertexAttrFormatToGL(VAF_UShort) == 0x1403);
    CHECK(VertexAttrFormatToGL(VAF_CMP) == 0);
    CHECK(VertexAttrFormatToGL(
              static_cast<RQVertexAttributeFormat>(-1)) == 0);

    // RegisterStream: fields, zeroed enabled/offset, growth.
    streams.numEntries = 0;
    int32 dummy = 0;
    RegisterStream(VAT_Normal, 3, VAF_Byte, true, 4, &dummy,
                   true);
    CHECK(streams.numEntries == 1);
    CHECK(streams.dataPtr[0].type == VAT_Normal);
    CHECK(streams.dataPtr[0].desc.count == 3);
    CHECK(streams.dataPtr[0].desc.format == VAF_Byte);
    CHECK(streams.dataPtr[0].desc.normalized);
    CHECK(!streams.dataPtr[0].desc.enabled);
    CHECK(streams.dataPtr[0].desc.offset == 0);
    CHECK(streams.dataPtr[0].desc.stride == 4);
    CHECK(streams.dataPtr[0].buffer == &dummy);
    CHECK(streams.dataPtr[0].ownsBuffer);
    for (int i = 0; i < 9; i++)
        RegisterStream(VAT_Position, 3, VAF_Float, false, 12,
                       nullptr, false);
    CHECK(streams.numEntries == 10);
    CHECK(streams.numAlloced >= 10);

    // Geometry fixture: 2 vertices, position + texcoord +
    // normals + prelit + extra colour, no skin.
    RpMorphTarget morph{};
    RwV3d verts[2] = {{1, 2, 3}, {4, 5, 6}};
    RwV3d normals[2] = {{1, 0, -1}, {0, 0.5f, 0}};
    morph.verts = verts;
    morph.normals = normals;
    RwTexCoords coords[2] = {{0.5f, -0.25f}, {2.0f, 1.0f}};
    RwRGBA preLit[2] = {{250, 10, 0, 7}, {0, 0, 0, 255}};
    uint8 extra[8] = {0, 240, 100, 9, 1, 2, 3, 4};
    RpGeometry geom{};
    geom.flags = 0x1000000 | 0x10 | 0x8 | 0x200;
    geom.numVertices = 2;
    geom.numTexCoordSets = 1;
    geom.texCoords[0] = coords;
    geom.preLitLum = preLit;
    geom.morphTarget = &morph;

    ResetStubs();
    stubExtra = extra;
    CHECK(!_rpGeometryNeedsPrecideUVs(&geom, 0));
    coords[1].u = 64.0f;
    CHECK(_rpGeometryNeedsPrecideUVs(&geom, 0));
    coords[1].u = -100.0f; // negative never counts
    CHECK(!_rpGeometryNeedsPrecideUVs(&geom, 0));
    coords[1].u = 2.0f;

    // Size: 4 + 4 streams*0x18 + (12+4+4+4)*2; Color2 free.
    CHECK(_rpGeometryNativeSize(&geom) ==
          4 + 4 * 0x18 + 24 * 2);
    geom.numTexCoordSets = 2; // charged, though Write emits 1
    CHECK(_rpGeometryNativeSize(&geom) ==
          4 + 4 * 0x18 + 28 * 2);
    geom.numTexCoordSets = 1;
    RpGeometry plain{};
    CHECK(_rpGeometryNativeSize(&plain) == 0);

    // Write: interleaved stride 12+4+4+4+4=28.
    CHECK(_rpGeometryNativeWrite(kStream, &geom) == kStream);
    CHECK(stubWrittenIntCalls == 1 && stubWrittenInts[0] == 5);
    CHECK(stubInfoCalls == 5);
    CHECK(stubInfo[0][0] == VAT_Position &&
          stubInfo[0][1] == VAF_Float && stubInfo[0][3] == 3 &&
          stubInfo[0][4] == 28 && stubInfo[0][5] == 0);
    CHECK(stubInfo[1][0] == VAT_TexCoord &&
          stubInfo[1][1] == VAF_Short && stubInfo[1][5] == 12);
    CHECK(stubInfo[2][0] == VAT_Normal &&
          stubInfo[2][1] == VAF_Byte && stubInfo[2][2] == 1 &&
          stubInfo[2][5] == 16);
    CHECK(stubInfo[3][0] == VAT_Color && stubInfo[3][5] == 20);
    CHECK(stubInfo[4][0] == VAT_Color2 && stubInfo[4][5] == 24);
    CHECK(stubWrittenDataSize == 56);
    float pos[3];
    std::memcpy(pos, stubWrittenData, 12);
    CHECK(pos[0] == 1 && pos[1] == 2 && pos[2] == 3);
    int16 uv[2];
    std::memcpy(uv, stubWrittenData + 12, 4);
    CHECK(uv[0] == 256 && uv[1] == -128);
    CHECK(static_cast<int8>(stubWrittenData[16]) == 127);
    CHECK(static_cast<int8>(stubWrittenData[17]) == 0);
    CHECK(static_cast<int8>(stubWrittenData[18]) == -127);
    CHECK(stubWrittenData[19] == 0);
    // Brightened in place (+18 clamp) and in the buffer.
    CHECK(preLit[0].r == 255 && preLit[0].g == 28 &&
          preLit[0].a == 7);
    CHECK(extra[1] == 255 && extra[2] == 118 && extra[3] == 9);
    CHECK(stubWrittenData[20] == 255 &&
          stubWrittenData[24] == 18);
    // Owned buffers freed and nulled; entries remain.
    CHECK(streams.numEntries == 5);
    CHECK(streams.dataPtr[1].buffer == nullptr &&
          !streams.dataPtr[1].ownsBuffer);

    // Write without the native flag: untouched.
    ResetStubs();
    CHECK(_rpGeometryNativeWrite(kStream, &plain) == kStream);
    CHECK(stubWrittenIntCalls == 0 && stubInfoCalls == 0);

    // Skin: precise (w3 max >= 0.07) vs packed bytes.
    RpSkin skin{};
    skin.vertexMaps.maxWeights = 4;
    RwMatrixWeights weights[2] = {{0.5f, 0.25f, 0.125f, 0.125f},
                                  {1, 0, 0, 0}};
    uint32 indices[2] = {0x04030201, 0x08070605};
    ResetStubs();
    stubSkin = &skin;
    stubWeights = weights;
    stubIndices = indices;
    stubExtra = extra;
    CHECK(_rpGeometryNeedsPreciseSkin(&geom, &skin));
    geom.flags = 0x1000000;
    geom.numTexCoordSets = 0;
    CHECK(_rpGeometryNativeSize(&geom) ==
          4 + 3 * 0x18 + (12 + 12) * 2);
    CHECK(_rpGeometryNativeWrite(kStream, &geom) == kStream);
    CHECK(stubInfoCalls == 3);
    CHECK(stubInfo[1][0] == VAT_BoneWeight &&
          stubInfo[1][1] == VAF_UShort && stubInfo[1][5] == 12);
    CHECK(stubInfo[2][0] == VAT_BoneIndices &&
          stubInfo[2][2] == 0 && stubInfo[2][5] == 20);
    uint16 packedW[4];
    std::memcpy(packedW, stubWrittenData + 12, 8);
    CHECK(packedW[0] == 32767 && packedW[3] == 8191);
    CHECK(stubWrittenData[20] == 1 && stubWrittenData[23] == 4);

    weights[0].w3 = 0.01f; // below the limit: byte packing
    CHECK(!_rpGeometryNeedsPreciseSkin(&geom, &skin));
    CHECK(_rpGeometryNativeSize(&geom) ==
          4 + 3 * 0x18 + (12 + 8) * 2);
    ResetStubs();
    stubSkin = &skin;
    stubWeights = weights;
    stubIndices = indices;
    CHECK(_rpGeometryNativeWrite(kStream, &geom) == kStream);
    CHECK(stubInfo[1][1] == VAF_UByte);
    // Renormalised over w0+w1+w2 (0.875): 0.5*255/0.875=145.
    CHECK(stubWrittenData[12] == 145);
    CHECK(stubWrittenData[15] == 0);
    // Second vertex w3 == 0: plain 255 scale.
    CHECK(stubWrittenData[12 + 20] == 255);
    skin.vertexMaps.maxWeights = 3; // gate closed
    CHECK(!_rpGeometryNeedsPreciseSkin(&geom, &skin));
    skin.vertexMaps.maxWeights = 4;

    // Read: 3 streams, stride 20, colour + colour2 offsets.
    RpGeometry readGeom{};
    readGeom.flags = 0x1000000 | 0x84;
    readGeom.numVertices = 2;
    readGeom.numTexCoordSets = 2;
    ResetStubs();
    const int32 headers[] = {
        3,                                    // numStreams
        VAT_Position, VAF_Float, 0, 3, 20, 0,
        VAT_Color, VAF_UByte, 1, 4, 20, 12,
        VAT_Color2, VAF_UByte, 1, 4, 20, 16,
    };
    std::memcpy(stubReadInts, headers, sizeof(headers));
    std::memset(stubReadData, 0, 40);
    stubReadData[12] = 10;  // colour r, vertex 0
    stubReadData[15] = 30;  // colour a
    stubReadData[16] = 250; // colour2 r (wraps on boost)
    stubReadData[17] = 1;
    stubReadData[18] = 2;
    stubReadData[19] = 40; // colour2 a
    modelNightBoost = true;
    modelForceColorAlpha = true; // suppressed by the boost
    CHECK(_rpGeometryNativeRead(kStream, &readGeom) ==
          &readGeom);
    CHECK(readGeom.numTexCoordSets == 1);
    CHECK((readGeom.flags & 0x84) == 0x4);
    CHECK(stubResetCalls == 1 && stubAttribCalls == 3);
    CHECK(stubAttribs[0].index == VAT_Position &&
          stubAttribs[0].type == 0x1406 &&
          stubAttribs[0].offset == 0);
    CHECK(stubAttribs[1].normalized == 1 &&
          stubAttribs[1].offset == 12);
    CHECK(stubVertexBuffSize == 40 && stubVertexCount == 2 &&
          stubVertexStride == 20);
    CHECK(stubStoreSkip == 0 && stubStoreShare == 1);
    CHECK(readGeom.vertexBuffer ==
          reinterpret_cast<void*>(
              static_cast<uintptr_t>(0xABC0)));
    const uint8* buf = static_cast<const uint8*>(stubVertexPtr);
    CHECK(buf[16] == static_cast<uint8>(250 + 12));
    CHECK(buf[17] == 13 && buf[18] == 18);
    CHECK(buf[15] == 30 && buf[19] == 40); // alpha untouched

    // Force-alpha without the boost.
    ResetStubs();
    std::memcpy(stubReadInts, headers, sizeof(headers));
    modelForceColorAlpha = true;
    CHECK(_rpGeometryNativeRead(kStream, &readGeom) ==
          &readGeom);
    buf = static_cast<const uint8*>(stubVertexPtr);
    CHECK(buf[15] == 255 && buf[19] == 255);
    CHECK(buf[16] == 250); // no boost

    // Zero read: nullptr. No native flag: untouched.
    ResetStubs();
    std::memcpy(stubReadInts, headers, sizeof(headers));
    stubReadFail = true;
    CHECK(_rpGeometryNativeRead(kStream, &readGeom) == nullptr);
    ResetStubs();
    CHECK(_rpGeometryNativeRead(kStream, &plain) == &plain);
    CHECK(stubResetCalls == 0);

    // Sector trio.
    ResetStubs();
    RpWorldSector* sector = reinterpret_cast<RpWorldSector*>(
        static_cast<uintptr_t>(0x5678));
    CHECK(_rpWorldSectorNativeWrite(kStream, sector) ==
          kStream);
    CHECK(_rpWorldSectorNativeRead(kStream, sector) == sector);
    CHECK(_rpWorldSectorNativeSize(sector) == 0);
    CHECK(stubGetWorldCalls == 2);

    if (failures == 0)
        std::printf("test_native_pipe: all checks passed\n");
    return failures ? 1 : 0;
}
