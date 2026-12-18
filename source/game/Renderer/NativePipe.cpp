// NativePipe — reimplemented from the arm64 disassembly of
// the locked target (native.cpp free functions
// 0x2C9978..0x2CB4C4). Reversed, NOT verified on device.

#include "NativePipe.h"

#include "ImplArrays.h" // emu_Arrays* (canonical)

#include <cmath>
#include <cstdlib>
#include <cstring>

OSArray<_rpGeometryStreamBuilder> streams;
bool modelNightBoost;
bool modelForceColorAlpha;

namespace {

// Geometry flag bits touched here (TERAMATI masks; names
// INFERENSI from RenderWare): prelit 0x8, normals 0x10,
// extra colour 0x200, native 0x1000000.
constexpr uint32 kFlagPrelit = 0x8;
constexpr uint32 kFlagNormals = 0x10;
constexpr uint32 kFlagExtraColour = 0x200;
constexpr uint32 kFlagNative = 0x1000000;

// TERAMATI .rodata constants.
constexpr float kPreciseUVLimit = 63.998046875f; // 0x71A208
constexpr float kPreciseSkinLimit = 0.07f;       // 0x710AE8

uint8 Brighten(uint8 value) {
    const uint32 raised = value + 18;
    return static_cast<uint8>(raised < 255 ? raised : 255);
}

} // namespace

// 0x2C9978. Appends a zeroed builder (desc.enabled and
// desc.offset stay 0, quirk kept) to the global streams.
void RegisterStream(RQVertexAttributeType type, uint32 count,
                    RQVertexAttributeFormat format,
                    bool normalized, uint32 stride,
                    void* buffer, bool ownsBuffer) {
    _rpGeometryStreamBuilder builder;
    std::memset(static_cast<void*>(&builder), 0, sizeof(builder));
    builder.type = type;
    builder.desc.count = count;
    builder.desc.format = format;
    builder.desc.normalized = normalized;
    builder.desc.stride = stride;
    builder.buffer = buffer;
    builder.ownsBuffer = ownsBuffer;
    streams.Add(builder);
}

// 0x2C9AC0. True when any u/v of the set exceeds the limit;
// large negative coordinates do not count (quirk kept), and
// the set index is unchecked.
bool _rpGeometryNeedsPrecideUVs(const RpGeometry* geometry,
                                int32 texCoordSet) {
    if (geometry->numVertices < 1)
        return false;
    const RwTexCoords* coords = geometry->texCoords[texCoordSet];
    for (int32 i = 0; i < geometry->numVertices; i++) {
        if (coords[i].u > kPreciseUVLimit ||
            coords[i].v > kPreciseUVLimit)
            return true;
    }
    return false;
}

// 0x2C9B24. The maxWeights gate reads the skin argument,
// but the weights come from the geometry's own skin
// (quirk kept). NaN weights never raise the maximum
// (fmaxnm in the original).
bool _rpGeometryNeedsPreciseSkin(const RpGeometry* geometry,
                                 RpSkin* skin) {
    if (skin->vertexMaps.maxWeights != 4)
        return false;
    const RwMatrixWeights* weights = RpSkinGetVertexBoneWeights(
        RpSkinGeometryGetSkin(
            const_cast<RpGeometry*>(geometry)));
    if (geometry->numVertices == 0)
        return false;
    float maxW3 = 0.0f;
    for (uint32 i = 0;
         i < static_cast<uint32>(geometry->numVertices); i++) {
        if (weights[i].w3 > maxW3)
            maxW3 = weights[i].w3;
    }
    return maxW3 >= kPreciseSkinLimit;
}

// 0x2C9BFC (RwInt8 return, DWARF). Asymmetric scale: 127
// up, 128 down, both rounded by +0.5 and clamped. NaN takes
// the negative branch and converts to 0 on arm64.
int8 _rpGeometryNativeCompressNormal(float value) {
    if (std::isnan(value))
        return 0;
    if (value >= 0.0f) {
        const int32 scaled =
            static_cast<int32>(value * 127.0f + 0.5f);
        return static_cast<int8>(scaled < 127 ? scaled : 127);
    }
    const int32 scaled =
        static_cast<int32>(value * 128.0f + 0.5f);
    return static_cast<int8>(scaled > -128 ? scaled : -128);
}

// 0x2C9C4C. fcvtzs with 9 fractional bits: trunc(value*512),
// no clamping.
int16 _rpGeometryNativeCompressTexCoord(float value) {
    return static_cast<int16>(
        static_cast<int32>(value * 512.0f));
}

// 0x2CAB2C. Table TERAMATI at 0x71A230; VAF_CMP and any
// out-of-range format map to 0.
GLenum VertexAttrFormatToGL(RQVertexAttributeFormat format) {
    static const GLenum kTable[] = {0x1406, 0x1400, 0x1401,
                                    0x1402, 0x1403};
    if (static_cast<uint32>(format) > 4)
        return 0;
    return kTable[format];
}

// 0x2C9C54. Builds the global stream list, interleaves it
// into one vertex buffer and writes count + stream infos +
// buffer. Without the native flag the stream is returned
// untouched. Failure leaks the vertex buffer (quirk kept).
RwStream* _rpGeometryNativeWrite(RwStream* stream,
                                 const RpGeometry* geometry) {
    if (!(geometry->flags & kFlagNative))
        return stream;
    const int32 numVertices = geometry->numVertices;
    streams.numEntries = 0;

    RegisterStream(VAT_Position, 3, VAF_Float, false, 12,
                   geometry->morphTarget->verts, false);

    if (geometry->numTexCoordSets >= 1) {
        RwTexCoords* coords = geometry->texCoords[0];
        if (_rpGeometryNeedsPrecideUVs(geometry, 0)) {
            RegisterStream(VAT_TexCoord, 2, VAF_Float, false, 8,
                           coords, false);
        } else {
            int16* packed = static_cast<int16*>(std::malloc(
                static_cast<size_t>(
                    static_cast<int64>(numVertices) * 4)));
            for (int32 i = 0; i < numVertices; i++) {
                packed[2 * i] =
                    _rpGeometryNativeCompressTexCoord(coords[i].u);
                packed[2 * i + 1] =
                    _rpGeometryNativeCompressTexCoord(coords[i].v);
            }
            RegisterStream(VAT_TexCoord, 2, VAF_Short, false, 4,
                           packed, true);
        }
    }

    if (geometry->flags & kFlagNormals) {
        int8* packed = static_cast<int8*>(std::malloc(
            static_cast<size_t>(numVertices * 4)));
        const RwV3d* normals = geometry->morphTarget->normals;
        for (int32 i = 0; i < numVertices; i++) {
            packed[4 * i] =
                _rpGeometryNativeCompressNormal(normals[i].x);
            packed[4 * i + 1] =
                _rpGeometryNativeCompressNormal(normals[i].y);
            packed[4 * i + 2] =
                _rpGeometryNativeCompressNormal(normals[i].z);
            packed[4 * i + 3] = 0;
        }
        RegisterStream(VAT_Normal, 3, VAF_Byte, true, 4, packed,
                       true);
    }

    if (geometry->flags & kFlagPrelit) {
        RegisterStream(VAT_Color, 4, VAF_UByte, true, 4,
                       geometry->preLitLum, false);
    }
    if (geometry->flags & kFlagExtraColour) {
        RegisterStream(
            VAT_Color2, 4, VAF_UByte, true, 4,
            GetExtraColorPtr(const_cast<RpGeometry*>(geometry)),
            false);
    }
    if ((geometry->flags & (kFlagPrelit | kFlagExtraColour)) ==
        (kFlagPrelit | kFlagExtraColour)) {
        uint8* extra =
            GetExtraColorPtr(const_cast<RpGeometry*>(geometry));
        uint8* preLit =
            reinterpret_cast<uint8*>(geometry->preLitLum);
        for (uint32 i = 0;
             i < static_cast<uint32>(numVertices); i++) {
            for (int32 c = 0; c < 3; c++) {
                preLit[4 * i + c] = Brighten(preLit[4 * i + c]);
                extra[4 * i + c] = Brighten(extra[4 * i + c]);
            }
        }
    }

    RpSkin* skin = RpSkinGeometryGetSkin(
        const_cast<RpGeometry*>(geometry));
    if (skin) {
        const RwMatrixWeights* weights =
            RpSkinGetVertexBoneWeights(skin);
        if (_rpGeometryNeedsPreciseSkin(geometry, skin)) {
            uint16* packed = static_cast<uint16*>(std::malloc(
                static_cast<size_t>(
                    static_cast<int64>(numVertices) * 8)));
            for (int32 i = 0; i < numVertices; i++) {
                packed[4 * i] = static_cast<uint16>(
                    static_cast<int32>(weights[i].w0 * 65535.0f));
                packed[4 * i + 1] = static_cast<uint16>(
                    static_cast<int32>(weights[i].w1 * 65535.0f));
                packed[4 * i + 2] = static_cast<uint16>(
                    static_cast<int32>(weights[i].w2 * 65535.0f));
                packed[4 * i + 3] = static_cast<uint16>(
                    static_cast<int32>(weights[i].w3 * 65535.0f));
            }
            RegisterStream(VAT_BoneWeight, 4, VAF_UShort, true,
                           8, packed, true);
        } else {
            uint8* packed = static_cast<uint8*>(std::malloc(
                static_cast<size_t>(
                    static_cast<int64>(numVertices) * 4)));
            for (int32 i = 0; i < numVertices; i++) {
                const RwMatrixWeights& w = weights[i];
                // w3 is dropped; the rest renormalise to 255
                // only when w3 was nonzero (quirk kept).
                const float scale =
                    w.w3 == 0.0f
                        ? 255.0f
                        : 255.0f / (w.w0 + w.w1 + w.w2);
                packed[4 * i] = static_cast<uint8>(
                    static_cast<int32>(w.w0 * scale));
                packed[4 * i + 1] = static_cast<uint8>(
                    static_cast<int32>(w.w1 * scale));
                packed[4 * i + 2] = static_cast<uint8>(
                    static_cast<int32>(w.w2 * scale));
                packed[4 * i + 3] = 0;
            }
            RegisterStream(VAT_BoneWeight, 4, VAF_UByte, true, 4,
                           packed, true);
        }
        const uint32* indices =
            RpSkinGetVertexBoneIndices(skin);
        uint8* packedIndices = static_cast<uint8*>(std::malloc(
            static_cast<size_t>(
                static_cast<int64>(numVertices) * 4)));
        if (numVertices >= 1) {
            std::memcpy(packedIndices, indices,
                        static_cast<size_t>(numVertices) * 4);
        }
        RegisterStream(VAT_BoneIndices, 4, VAF_UByte, false, 4,
                       packedIndices, true);
    }

    uint32 totalStride = 0;
    for (uint32 i = 0; i < streams.numEntries; i++) {
        streams.dataPtr[i].desc.offset = totalStride;
        totalStride += streams.dataPtr[i].desc.stride;
    }
    uint8* vertexBuffer = static_cast<uint8*>(std::malloc(
        static_cast<uint32>(numVertices) * totalStride));
    for (uint32 i = 0; i < streams.numEntries; i++) {
        _rpGeometryStreamBuilder& builder = streams.dataPtr[i];
        const uint8* src =
            static_cast<const uint8*>(builder.buffer);
        uint8* dst = vertexBuffer + builder.desc.offset;
        for (int32 v = 0; v < numVertices; v++) {
            std::memcpy(dst, src, builder.desc.stride);
            dst += totalStride;
            src += builder.desc.stride;
        }
        if (builder.ownsBuffer) {
            std::free(builder.buffer);
            builder.buffer = nullptr;
            builder.ownsBuffer = false;
        }
    }
    for (uint32 i = 0; i < streams.numEntries; i++)
        streams.dataPtr[i].desc.stride = totalStride;

    int32 numStreams = static_cast<int32>(streams.numEntries);
    RwStreamWriteInt32(stream, &numStreams, 4); // result ignored
    for (uint32 i = 0; i < streams.numEntries; i++) {
        if (!streams.dataPtr[i].WriteStreamInfo(stream))
            return nullptr;
    }
    if (!RwStreamWrite(stream, vertexBuffer,
                       static_cast<uint32>(numVertices) *
                           totalStride))
        return nullptr;
    std::free(vertexBuffer);
    return stream;
}

// 0x2CAB4C. Reads the stream headers into emu array state,
// then the interleaved buffer. Without the native flag the
// geometry is returned untouched; a zero read returns
// nullptr and leaks the buffer (quirk kept).
RpGeometry* _rpGeometryNativeRead(RwStream* stream,
                                  RpGeometry* geometry) {
    if (!(geometry->flags & kFlagNative))
        return geometry;
    if (geometry->numTexCoordSets >= 2) {
        // Downgrade to one set: clear textured/textured2
        // (0x84), set textured (0x4). TERAMATI mask.
        geometry->flags = (geometry->flags & ~0x84u) | 0x4u;
        geometry->numTexCoordSets = 1;
    }
    emu_ArraysReset();
    int32 numStreams = 0;
    RwStreamReadInt32(stream, &numStreams, 4); // result ignored

    // Built and freed but never read (quirk kept): component
    // size (4/4/4/2/2, 1 out of range), a constant 1, and
    // the offset, per stream.
    OSArray<int32> compSizes;
    OSArray<int32> ones;
    OSArray<int32> offsets;
    int32 colorOffset = -1;
    int32 color2Offset = -1;
    int32 stride = 0; // uninitialised in the original if none
    for (uint32 i = 0; i < static_cast<uint32>(numStreams);
         i++) {
        int32 field = 0;
        RwStreamReadInt32(stream, &field, 4);
        const int32 type = field;
        RwStreamReadInt32(stream, &field, 4);
        const RQVertexAttributeFormat format =
            static_cast<RQVertexAttributeFormat>(field);
        RwStreamReadInt32(stream, &field, 4);
        const bool normalized = field != 0;
        RwStreamReadInt32(stream, &field, 4);
        const int32 count = field;
        RwStreamReadInt32(stream, &field, 4);
        stride = field;
        RwStreamReadInt32(stream, &field, 4);
        const int32 offset = field;

        emu_ArraysVertexAttrib(
            static_cast<GLuint>(type), count,
            VertexAttrFormatToGL(format),
            static_cast<GLboolean>(normalized), offset);
        const int32 compSize =
            format == VAF_Short || format == VAF_UShort
                ? 2
                : (static_cast<uint32>(format) <= 2 ? 4 : 1);
        compSizes.Add(compSize);
        ones.Add(1);
        offsets.Add(offset);
        if (type == VAT_Color)
            colorOffset = offset;
        if (type == VAT_Color2)
            color2Offset = offset;
    }

    const int32 numVertices = geometry->numVertices;
    const int32 bufferSize = numVertices * stride;
    uint8* vertexBuffer = static_cast<uint8*>(
        std::malloc(static_cast<size_t>(bufferSize)));
    if (RwStreamRead(stream, vertexBuffer,
                     static_cast<uint32>(bufferSize)) == 0)
        return nullptr;

    if (numVertices != 0) {
        const bool nightBoost =
            color2Offset != -1 && modelNightBoost;
        if (nightBoost) {
            for (uint32 i = 0;
                 i < static_cast<uint32>(numVertices); i++) {
                uint8* colour =
                    vertexBuffer + color2Offset +
                    static_cast<size_t>(i) *
                        static_cast<uint32>(stride);
                colour[0] = static_cast<uint8>(colour[0] + 12);
                colour[1] = static_cast<uint8>(colour[1] + 12);
                colour[2] = static_cast<uint8>(colour[2] + 16);
            }
        }
        // Skipped when the night boost ran (the original
        // zeroes its loop count there; quirk kept).
        if (!nightBoost && colorOffset != -1 &&
            color2Offset != -1 && modelForceColorAlpha) {
            for (uint32 i = 0;
                 i < static_cast<uint32>(numVertices); i++) {
                const size_t base =
                    static_cast<size_t>(i) *
                    static_cast<uint32>(stride);
                vertexBuffer[base + colorOffset + 3] = 255;
                vertexBuffer[base + color2Offset + 3] = 255;
            }
        }
    }

    emu_ArraysVertex(vertexBuffer,
                     static_cast<GLuint>(bufferSize),
                     static_cast<GLuint>(numVertices),
                     static_cast<GLuint>(stride));
    geometry->vertexBuffer = reinterpret_cast<void*>(
        static_cast<uintptr_t>(emu_ArraysStore(0, 1)));
    return geometry;
}

// 0x2CB2BC. 4 + per-stream 0x18 header + interleaved bytes,
// as Write would emit — except Color2 is not charged and
// every texcoord set is (quirks kept).
int32 _rpGeometryNativeSize(const RpGeometry* geometry) {
    if (!(geometry->flags & kFlagNative))
        return 0;
    const int32 numVertices = geometry->numVertices;
    int32 size = numVertices * 12;
    int32 numStreams = 1;
    if (geometry->numTexCoordSets >= 1) {
        const int32 shift =
            _rpGeometryNeedsPrecideUVs(geometry, 0) ? 3 : 2;
        size += (geometry->numTexCoordSets << shift) *
                numVertices;
        numStreams = 2;
    }
    if (geometry->flags & kFlagNormals) {
        numStreams++;
        size += numVertices * 4;
    }
    if (geometry->flags & kFlagPrelit) {
        numStreams++;
        size += numVertices * 4;
    }
    RpSkin* skin = RpSkinGeometryGetSkin(
        const_cast<RpGeometry*>(geometry));
    if (skin) {
        numStreams += 2;
        size += numVertices *
                (_rpGeometryNeedsPreciseSkin(geometry, skin)
                     ? 12
                     : 8);
    }
    return size + numStreams * 0x18 + 4;
}

// 0x2CB47C. Looks the world up, ignores it, writes nothing.
RwStream* _rpWorldSectorNativeWrite(
    RwStream* stream, const RpWorldSector* sector) {
    RpWorldSectorGetWorld(sector);
    return stream;
}

// 0x2CB4A4. Returns the sector untouched.
RpWorldSector* _rpWorldSectorNativeRead(
    RwStream* stream, RpWorldSector* sector) {
    (void)stream;
    return sector;
}

// 0x2CB4AC. Looks the world up, ignores it, returns 0.
int32 _rpWorldSectorNativeSize(const RpWorldSector* sector) {
    RpWorldSectorGetWorld(sector);
    return 0;
}
