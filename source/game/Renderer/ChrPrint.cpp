#include "ChrPrint.h"

#include "RwImmediate.h" // RwRenderStateGet/Set /
                         // RwIm2DRenderIndexedPrimitive /
                         // RwIm2DGetNearScreenZ /
                         // RwRenderState enumerators (canonical)

#include <cmath>
#include <cstring>

// ChrPrint.cpp -- see ChrPrint.h. Addresses in comments are
// the locked target's; behaviour including quirks follows
// the disassembly exactly where observable.

// Externals (other TUs; mangling TERAMATI from the PLT
// relocations of the locked build). _rtCharsetAtariFontGet
// is declared in RtCharse.h.
int32 _rwerror(int32 code, ...); // 0x27D308
void RwErrorSet(RwError* error); // 0x27D274

// chrprint.cpp:30, BSS 0x89B058 (plain symbol TERAMATI).
RtCharsetBuffer _rtgBuffer;

namespace {

// Engine function table inside the RwGlobals block
// (TERAMATI offsets, INFERENSI names, as in RtCharse.cpp):
// +0x220 stringFuncs strlen, +0x248 malloc, +0x250 free.
template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}

// Shared Flush/Print tail (duplicated in the original):
// save states 6,8,10,11,1,9,20, set the charset state,
// render indexed triangles, restore in the save order.
// Saved ints are sign-extended back except state 20, which
// is zero-extended (TERAMATI ldrsw vs ldr w).
void RenderChars(RwRaster* charSet, RwOpenGLVertex* vertices,
                 uint16* indices, uint32 numChars) {
    int32 savedZTest, savedZWrite, savedSrcBlend, savedDestBlend;
    void* savedTexture;
    int32 savedFilter;
    uint32 savedCull;
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &savedZTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &savedZWrite);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &savedSrcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &savedDestBlend);
    RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &savedTexture);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &savedFilter);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &savedCull);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, nullptr);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, nullptr);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     reinterpret_cast<void*>(int64(1)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, charSet);
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void*>(int64(5)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                     reinterpret_cast<void*>(int64(6)));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void*>(int64(1)));

    // 3 = rwPRIMTYPETRILIST (enumerator canonical in
    // RwIm3D.h, only forward-declared via RwImmediate.h).
    RwIm2DRenderIndexedPrimitive(
        static_cast<RwPrimitiveType>(3), vertices,
        static_cast<int32>(numChars << 2), indices,
        static_cast<int32>(numChars * 6));

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                     reinterpret_cast<void*>(int64(savedZTest)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                     reinterpret_cast<void*>(int64(savedZWrite)));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void*>(int64(savedSrcBlend)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                     reinterpret_cast<void*>(int64(savedDestBlend)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, savedTexture);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     reinterpret_cast<void*>(int64(savedFilter)));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void*>(uint64(savedCull)));
}

} // namespace

// 0x28A478, chrprint.cpp:38. File-static in the original.
// Draws up to count chars at (x, y), advancing x by
// desc.width per char whether drawn or not, clipped to the
// current camera's frameBuffer; returns the drawn count.
// Vertex order per glyph: (left,top), (left,bottom),
// (right,bottom), (right,top) with indices 0,1,2, 0,2,3
// offset by baseIndex. Positions/UVs are inset by 0.5px
// (TERAMATI fmadd shapes); clipping shrinks the quad and
// the UV window together, with the far edges capped at
// camW-1 / camH-1 rather than camW / camH (quirk).
static int32 CharsetProcessString(const char* string,
                                  uint32 count,
                                  RwRaster* charSet, int32 x,
                                  int32 y,
                                  RwOpenGLVertex* vertices,
                                  uint16* indices,
                                  uint16 baseIndex,
                                  int32 hideSpace) {
    RtCharsetDesc desc;
    int32 rasSize;
    _rtCharsetAtariFontGet(&desc, &rasSize);

    // RwGlobals.curCamera (+0x00), RwCamera.frameBuffer
    // (+0x80) and nearPlane (+0xA8); no null checks (quirk).
    char* camera = *reinterpret_cast<char**>(RwEngineInstance);
    RwRaster* frameBuffer =
        *reinterpret_cast<RwRaster**>(camera + 0x80);
    const int32 camWidth = frameBuffer->width;
    const int32 camHeight = frameBuffer->height;
    const float invRasterWidth = 1.0f / (float)charSet->width;
    const float invRasterHeight = 1.0f / (float)charSet->height;
    const float z = RwIm2DGetNearScreenZ();
    const float rhw =
        1.0f / *reinterpret_cast<float*>(camera + 0xA8);

    // Function-static (BSS 0x89B080): once any hideSpace == 0
    // call sets it, spaces are never hidden again (quirk).
    static RwBool space = 0;
    if (!hideSpace)
        space = 1;
    const uint32 skipChar = space ? 0u : 0x20u;

    int32 drawn = 0;
    if (count == 0)
        return drawn;

    const int32 yBottom = y + desc.height;
    const bool yVisible = camHeight > y && yBottom > 0;
    const float topY = (float)(y < 0 ? 0 : y) + 0.5f;
    const float bottomY =
        (float)(yBottom < camHeight ? yBottom : camHeight - 1) +
        0.5f;
    const int32 negY = y < 0 ? y : 0;
    const float uInset = invRasterWidth * 0.5f;
    const float vInset = invRasterHeight * 0.5f;

    for (uint32 i = 0; i < count; i++, x += desc.width) {
        const uint32 c = (uint8)string[i];
        if (c == skipChar)
            continue;
        const int32 xRight = x + desc.width;
        if (!(x < camWidth) || xRight < 1 || !yVisible)
            continue;

        // Unsigned tile lookup, no range check (quirk).
        const uint32 glyph = c - 0x20;
        const uint32 row = glyph / (uint32)desc.tilewidth;
        const uint32 col = glyph % (uint32)desc.tilewidth;
        const int32 tileU = desc.width_internal * (int32)col;
        const int32 tileV = desc.height_internal * (int32)row;

        const int32 uLeftPx = tileU - (x < 0 ? x : 0);
        const int32 uRightPx = xRight < camWidth
                                   ? tileU + desc.width
                                   : camWidth - 1 - x + tileU;
        const int32 vTopPx = tileV - negY;
        const int32 vBottomPx = yBottom < camHeight
                                    ? tileV + desc.height
                                    : camHeight - 1 - y + tileV;
        const float uLeft =
            std::fmaf(invRasterWidth, (float)uLeftPx, uInset);
        const float uRight =
            std::fmaf(invRasterWidth, (float)uRightPx, uInset);
        const float vTop =
            std::fmaf(invRasterHeight, (float)vTopPx, vInset);
        const float vBottom =
            std::fmaf(invRasterHeight, (float)vBottomPx, vInset);
        const float leftX = (float)(x < 0 ? 0 : x) + 0.5f;
        const float rightX =
            (float)(xRight < camWidth ? xRight : camWidth - 1) +
            0.5f;

        RwOpenGLVertex* quad = vertices + drawn * 4;
        const float xs[4] = {leftX, leftX, rightX, rightX};
        const float ys[4] = {topY, bottomY, bottomY, topY};
        const float us[4] = {uLeft, uLeft, uRight, uRight};
        const float vs[4] = {vTop, vBottom, vBottom, vTop};
        for (int32 v = 0; v < 4; v++) {
            quad[v].x = xs[v];
            quad[v].y = ys[v];
            quad[v].z = z;
            quad[v].rhw = rhw;
            quad[v].r = quad[v].g = quad[v].b = quad[v].a = 0xFF;
            quad[v].s = us[v];
            quad[v].t = vs[v];
        }
        uint16* index = indices + drawn * 6;
        const uint32 base = (uint32)(drawn * 4) + baseIndex;
        index[0] = (uint16)base;
        index[1] = (uint16)(base + 1);
        index[2] = (uint16)(base + 2);
        index[3] = (uint16)base;
        index[4] = (uint16)(base + 2);
        index[5] = (uint16)(base + 3);
        drawn++;
    }
    return drawn;
}

// 0x28A1B4, chrprint.cpp:427. Defined under its exact
// mangled name returning RwBool (DWARF); RtCharse.h still
// declares it void (see ChrPrint.h conflict note).
RwBool RtCharsetBufferFlushImpl()
    asm("_Z20RtCharsetBufferFlushv");
RwBool RtCharsetBufferFlushImpl() {
    if (_rtgBuffer.numChars != 0)
        RenderChars(_rtgBuffer.charSet, _rtgBuffer.vertices,
                    _rtgBuffer.indices, _rtgBuffer.numChars);
    _rtgBuffer.numChars = 0;
    _rtgBuffer.charSet = nullptr;
    return 1;
}

// 0x28A308, chrprint.cpp:549.
RtCharset* RtCharsetPrintBuffered(RtCharset* charSet,
                                  const char* string, int32 x,
                                  int32 y, int32 hideSpace) {
    // Emptiness via the engine strlen slot, chunk lengths
    // via libc strlen (quirk TERAMATI).
    if (EngineFn<int32 (*)(const char*)>(0x220)(string) == 0)
        return nullptr;

    RtCharsetDesc desc;
    int32 rasSize;
    _rtCharsetAtariFontGet(&desc, &rasSize);

    if (_rtgBuffer.charSet && _rtgBuffer.charSet != charSet)
        RtCharsetBufferFlushImpl();
    _rtgBuffer.charSet = charSet;

    uint32 length = (uint32)std::strlen(string);
    while (length != 0) {
        const uint32 numChars = _rtgBuffer.numChars;
        const uint32 remaining = 0x400 - numChars;
        RwOpenGLVertex* vertices =
            _rtgBuffer.vertices + numChars * 4;
        uint16* indices = _rtgBuffer.indices + numChars * 6;
        const uint16 baseIndex = (uint16)(numChars * 4);
        if (length < remaining) {
            _rtgBuffer.numChars =
                numChars + (uint32)CharsetProcessString(
                               string, length, charSet, x, y,
                               vertices, indices, baseIndex,
                               hideSpace);
            break;
        }
        _rtgBuffer.numChars =
            numChars + (uint32)CharsetProcessString(
                           string, remaining, charSet, x, y,
                           vertices, indices, baseIndex,
                           hideSpace);
        RtCharsetBufferFlushImpl();
        string += remaining;
        x += desc.width * (int32)remaining;
        _rtgBuffer.charSet = charSet;
        length = (uint32)std::strlen(string);
    }
    if (_rtgBuffer.numChars == 0)
        _rtgBuffer.charSet = nullptr;
    return charSet;
}

// 0x28A768, chrprint.cpp:685.
RtCharset* RtCharsetPrint(RtCharset* charSet,
                          const char* string, int32 x,
                          int32 y) {
    const uint64 length = std::strlen(string);
    if ((uint32)length == 0)
        return charSet;

    // Size shapes TERAMATI: vertices (uint32)(length*4)
    // quads, indices ((length*3)<<2) & 0x1FFFFFFFC bytes.
    const uint64 vertBytes =
        (uint64)(uint32)(length << 2) * sizeof(RwOpenGLVertex);
    const uint64 indexBytes = ((length * 3) << 2) & 0x1FFFFFFFC;
    auto* vertices = static_cast<RwOpenGLVertex*>(
        EngineFn<void* (*)(uint64)>(0x248)(vertBytes));
    auto* indices = static_cast<uint16*>(
        EngineFn<void* (*)(uint64)>(0x248)(indexBytes));

    if (!vertices || !indices) {
        if (vertices)
            EngineFn<void (*)(void*)>(0x250)(vertices);
        if (indices)
            EngineFn<void (*)(void*)>(0x250)(indices);
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(
            static_cast<int32>(0x80000013),
            static_cast<int32>(vertBytes + indexBytes));
        RwErrorSet(&error);
        return nullptr;
    }

    const int32 drawn = CharsetProcessString(
        string, (uint32)length, charSet, x, y, vertices,
        indices, 0, 0);
    if (drawn > 0)
        RenderChars(charSet, vertices, indices, (uint32)drawn);
    EngineFn<void (*)(void*)>(0x250)(indices);
    EngineFn<void (*)(void*)>(0x250)(vertices);
    // Nothing drawn: nullptr with no error (quirk).
    return drawn > 0 ? charSet : nullptr;
}
