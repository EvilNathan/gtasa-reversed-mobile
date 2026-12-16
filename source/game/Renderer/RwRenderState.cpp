#include "RwRenderState.h"

#include "TextureDatabaseRuntime.h" // TextureDatabaseEntry /
                                    // detailTextures /
                                    // RenderingTextureEntry

#include <cstring>

// barstate.cpp, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline;
// see RwRenderState.h for the list.
//
// RenderQueue pushes below are the inlined QueueCommand
// shape TERAMATI at every site: curQueueingCommand and the
// opcode/args are written at mainWorkPointer, then under the
// optional mutex the committed mainPointer is atomically
// advanced by the written delta, Process runs unless
// multiThread, and Flush runs when mainPointer + 0x400
// passes queueEnd (unsigned). No reserve/free-space check
// exists at these sites (quirk kept).

// Externals (TERAMATI addresses; defined in other TUs).
void emu_glEnable(uint32 cap);  // 0x24E8C8, EmuRenderState.cpp
void emu_glDisable(uint32 cap); // 0x24E5F8, EmuRenderState.cpp
void emu_glClearColor(float r, float g, float b, float a);
void emu_glClearStencil(int32 stencil);
void emu_glColor4f(float r, float g, float b, float a);
void emu_glLightModelfv(uint32 pname, const float* params);
void emu_glLightfv(uint32 light, uint32 pname,
                   const float* params);
void emu_glMaterialfv(uint32 face, uint32 pname,
                      const float* params);
void emu_glMatrixMode(uint32 mode);
void emu_glLoadIdentity();
uint8 emu_ArraysGetShareResource();
void emu_TexturingSetEnhancedDetail(uint8 enable);
void emu_SetCameraBasedNormals(uint8 enable);
void emu_TextureSetDetailTexture(void* tex, uint32 tiling);
void emu_DistanceFogSetEnabled(uint8 enable);
void emu_DistanceFogSetup(float minDistance, float maxDistance,
                          float red, float green, float blue);
bool AllowDistanceFog();
int32 GetMobileEffectSetting();
void _rwOpenGLIm2DSetVertexFuncs(int32 depthTest,
                                 int32 depthWrite,
                                 int32 vertexAlpha);
void OS_MutexObtain(void* mutex);
void OS_MutexRelease(void* mutex);

// File-static state (0x890120, _ZL11RenderState).
static rwOGlRenderState RenderState;

// TU globals (barstate.cpp:128..133).
int32 textureEnhanced;
int32 textureDetail;
int32 textureCameraNormals;
int32 textureForceZOff;
int32 textureDecalZ;
int32 gNoDetailTextures;

namespace {
// GL caps used here (values TERAMATI, names INFERENSI).
constexpr uint32 kGlBlend = 0x0BC0;
constexpr uint32 kGlAlphaTest = 0x0BE2;
constexpr uint32 kGlTexture2D = 0x0DE1;

// .rodata mapping tables (values TERAMATI).
// Indexed by RwBlendFunction; -1 entries are unreachable
// through the validated setters but are read for the other
// blend factor when it holds such a value (e.g. after
// ResetBlend it cannot; initial src/dest are 5/6).
constexpr int32 kSrcBlendTable[12] = {-1, 0, 1, -1, -1, 4,
                                      5,  6, 7, 8,  9,  4};
constexpr int32 kDestBlendTable[12] = {-1, 0, 1, 2, 3, 4,
                                       5,  6, 7, -1, -1, -1};
constexpr int32 kCullTable[4] = {-1, 0, 2, 1};
constexpr int32 kFilterTable[8] = {0, 0, 0, 1, 1, 2, 2, 1};

template <typename T> T& Field(void* p, int32 off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// RwRaster fields past Sprite2d.h's pad (TERAMATI offsets).
uint8& RasterCFormat(RwRaster* raster) {
    return Field<uint8>(raster, 0x2E);
}
TextureDatabaseEntry*& RasterDbEntry(RwRaster* raster) {
    return Field<TextureDatabaseEntry*>(raster, 0x38);
}
uint16 RasterPrivateFlags(RwRaster* raster) {
    return Field<uint16>(raster, 0x40);
}
_rwGlRasterExt* RasterExt(RwRaster* raster) {
    return reinterpret_cast<_rwGlRasterExt*>(
        reinterpret_cast<char*>(raster) + RasterExtOffset);
}

void QueueCommit() {
    RenderQueue* queue = renderQueue;
    if (queue->useMutex)
        OS_MutexObtain(queue->commandMutex);
    int64 delta = queue->mainWorkPointer - queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

void QueueCommand(int32 opcode, int32 arg0) {
    renderQueue->curQueueingCommand =
        static_cast<RQCommand>(opcode);
    *reinterpret_cast<int32*>(renderQueue->mainWorkPointer) =
        opcode;
    renderQueue->mainWorkPointer += 4;
    *reinterpret_cast<int32*>(renderQueue->mainWorkPointer) =
        arg0;
    renderQueue->mainWorkPointer += 4;
    QueueCommit();
}

void QueueCommand(int32 opcode, int32 arg0, int32 arg1) {
    renderQueue->curQueueingCommand =
        static_cast<RQCommand>(opcode);
    *reinterpret_cast<int32*>(renderQueue->mainWorkPointer) =
        opcode;
    renderQueue->mainWorkPointer += 4;
    *reinterpret_cast<int32*>(renderQueue->mainWorkPointer) =
        arg0;
    renderQueue->mainWorkPointer += 4;
    *reinterpret_cast<int32*>(renderQueue->mainWorkPointer) =
        arg1;
    renderQueue->mainWorkPointer += 4;
    QueueCommit();
}

void Im2DSetVertexFuncs() {
    _rwOpenGLIm2DSetVertexFuncs(RenderState.depthTestOn,
                                RenderState.depthWriteOn,
                                RenderState.alphaBlendingOn);
}

// Shared rwRENDERSTATETEXTURERASTER body of
// _rwOpenGLSetRenderState and ...NoExtras (identical
// TERAMATI code in both).
RwBool SetTextureRaster(void* value) {
    RwRaster* raster = static_cast<RwRaster*>(value);
    RwRaster* cached =
        RenderState.texRaster[RenderState.activeTexUnit];
    if (!raster) {
        if (!cached)
            return 1;
        emu_glDisable(kGlTexture2D);
        emu_glDisable(kGlBlend);
        if (RenderState.lastTextureHadAlpha) {
            RenderState.lastTextureHadAlpha = 0;
            if (!RenderState.alphaBlendingOn)
                emu_glDisable(kGlAlphaTest);
        }
        RenderState.texRaster[RenderState.activeTexUnit] =
            nullptr;
        HandleTextureEnhancements(nullptr);
        return 1;
    }
    if (!cached) {
        emu_glEnable(kGlTexture2D);
        // Re-read after the enable (TERAMATI reload).
        cached =
            RenderState.texRaster[RenderState.activeTexUnit];
    }
    if (cached == raster)
        return 1;
    RenderState.texRaster[RenderState.activeTexUnit] = raster;
    _rwGLHandleBlend(raster);
    RQTexture* tex = RasterExt(raster)->tex;
    if (!tex) {
        HandleTextureEnhancements(raster);
        return 1;
    }
    if (RasterDbEntry(raster) &&
        !(emu_ArraysGetShareResource() & 0xFF))
        TextureDatabaseRuntime::RenderingTextureEntry(
            RasterDbEntry(raster));
    tex->Select(0);
    RQWrapMode wrap =
        RenderState.texAddressModeU[RenderState.activeTexUnit] ==
                rwTEXTUREADDRESSCLAMP
            ? WM_Clamp
            : WM_Repeat;
    tex->SetWrap(wrap, wrap);
    return 1;
}
} // namespace

// 0x2403B4
bool rwIsDepthWriteOn() { return RenderState.depthWriteOn != 0; }

// 0x2403CC
bool rwIsAlphaBlendOn() {
    return RenderState.alphaBlendingOn != 0;
}

// 0x2403E4
void _rwOpenGLRenderStateClose() {
    if (RenderState.texRaster) {
        dgGGlobals.memFuncs->rwfree(RenderState.texRaster);
        RenderState.texRaster = nullptr;
    }
    if (RenderState.texFilterMode) {
        dgGGlobals.memFuncs->rwfree(RenderState.texFilterMode);
        RenderState.texFilterMode = nullptr;
    }
    if (RenderState.texAddressModeU) {
        dgGGlobals.memFuncs->rwfree(
            RenderState.texAddressModeU);
        RenderState.texAddressModeU = nullptr;
    }
    if (RenderState.texAddressModeV) {
        dgGGlobals.memFuncs->rwfree(
            RenderState.texAddressModeV);
        RenderState.texAddressModeV = nullptr;
    }
}

// 0x240484
void _rwOpenGLInvalidateRStateCachedTexture() {
    RenderState.texRaster[RenderState.activeTexUnit] = nullptr;
}

// 0x24049C. Quirk: the unit argument is ignored.
void _rwOpenGLSetActiveTextureUnit(uint8) {
    RenderState.activeTexUnit = 0;
}

// 0x2404B0
uint8 _rwOpenGLGetActiveTextureUnit() {
    return RenderState.activeTexUnit;
}

// 0x2404C0. Decision table (TERAMATI):
// - With a dbEntry, hasAlpha = (alphaFormat != 0) and
//   lastTextureHadAlpha = (alphaFormat == 2).
// - Without one, cFormat low nibble 6 means no alpha
//   (hasAlpha = 0, last = 0); anything else hasAlpha = 1,
//   last = 1. raster itself is dereferenced on this path
//   even when null (quirk kept).
// - When alpha blending is off, the alpha test is enabled
//   if last will be 1 and disabled if last will be 0,
//   before lastTextureHadAlpha is stored. Blend is then
//   enabled iff hasAlpha.
void _rwGLHandleBlend(RwRaster* raster) {
    bool hasAlpha;
    int32 last;
    TextureDatabaseEntry* entry =
        raster ? RasterDbEntry(raster) : nullptr;
    if (entry) {
        uint32 alphaFormat = entry->alphaFormat;
        hasAlpha = alphaFormat != 0;
        last = alphaFormat == 2 ? 1 : 0;
    } else {
        bool noAlpha = (RasterCFormat(raster) & 0xF) == 6;
        hasAlpha = !noAlpha;
        last = noAlpha ? 0 : 1;
    }
    if (!RenderState.alphaBlendingOn) {
        if (last)
            emu_glEnable(kGlAlphaTest);
        else
            emu_glDisable(kGlAlphaTest);
    }
    RenderState.lastTextureHadAlpha = last;
    if (hasAlpha)
        emu_glEnable(kGlBlend);
    else
        emu_glDisable(kGlBlend);
}

// 0x2405B8
RwBool _rwOpenGLSetRenderStateNoExtras(RwRenderState state,
                                       void* value) {
    if (state != rwRENDERSTATETEXTURERASTER)
        return 1;
    return SetTextureRaster(value);
}

// 0x2406E8. Fields only; nothing is queued (quirk).
void ResetBlend() {
    RenderState.srcBlend = rwBLENDZERO;
    RenderState.destBlend = rwBLENDZERO;
}

// 0x2406FC
RwBool _rwOpenGLSetRenderState(RwRenderState state,
                               void* value) {
    int32 v = static_cast<int32>(
        reinterpret_cast<uintptr_t>(value));
    switch (state) {
    case rwRENDERSTATETEXTURERASTER:
        return SetTextureRaster(value);
    case rwRENDERSTATETEXTUREADDRESS:
        RenderState.texAddressModeU[RenderState.activeTexUnit] =
            static_cast<RwTextureAddressMode>(v);
        RenderState.texAddressModeV[RenderState.activeTexUnit] =
            static_cast<RwTextureAddressMode>(v);
        return 1;
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        return value != nullptr ? 1 : 0;
    case rwRENDERSTATEZTESTENABLE:
        if (RenderState.depthTestOn == v)
            return 1;
        RenderState.depthTestOn = v;
        QueueCommand(rqDepthFunc, v ? 3 : 7);
        Im2DSetVertexFuncs();
        return 1;
    case rwRENDERSTATESHADEMODE:
        return 1; // ignored (quirk)
    case rwRENDERSTATEZWRITEENABLE:
        if (RenderState.depthWriteOn == v)
            return 1;
        RenderState.depthWriteOn = v;
        QueueCommand(rqEnableDepthWrite, v);
        Im2DSetVertexFuncs();
        return 1;
    case rwRENDERSTATETEXTUREFILTER: {
        RwRaster* raster =
            RenderState.texRaster[RenderState.activeTexUnit];
        if (!raster)
            return 1;
        _rwGlRasterExt* ext = RasterExt(raster);
        RQTexture* tex = ext->tex;
        // RQTexture::hasMips is protected; byte at +0x10.
        if (!Field<uint8>(tex, 0x10))
            return 1;
        if (ext->filterMode == v)
            return 1;
        if (static_cast<int8>(RasterCFormat(raster)) >= 0) {
            // Non-negative cFormat remaps mip filters down
            // (TERAMATI): 3/4 -> 1, 5/6 -> 2.
            if (v == 3 || v == 4)
                v = 1;
            else {
                if (v == 5 || v == 6)
                    v = 2;
                if (static_cast<uint32>(v - 1) > 5)
                    return 0;
            }
        } else if (static_cast<uint32>(v - 1) > 5) {
            return 0;
        }
        tex->SetMipMode(
            static_cast<RQMipMode>(kFilterTable[v]));
        ext->filterMode = v;
        RenderState.texFilterMode[RenderState.activeTexUnit] =
            static_cast<RwTextureFilterMode>(v);
        return 1;
    }
    case rwRENDERSTATESRCBLEND:
        // Valid: 1, 2, 5..11 (3/4 rejected, TERAMATI mask).
        if (static_cast<uint32>(v - 1) > 10 ||
            ((0x19u >> v) & 1u))
            return 0;
        if (RenderState.srcBlend == v)
            return 1;
        RenderState.srcBlend =
            static_cast<RwBlendFunction>(v);
        QueueCommand(rqBlendFunc, kSrcBlendTable[v],
                     kDestBlendTable[RenderState.destBlend]);
        return 1;
    case rwRENDERSTATEDESTBLEND:
        if (static_cast<uint32>(v - 1) > 7)
            return 0;
        if (RenderState.destBlend == v)
            return 1;
        RenderState.destBlend =
            static_cast<RwBlendFunction>(v);
        QueueCommand(rqBlendFunc,
                     kSrcBlendTable[RenderState.srcBlend],
                     kDestBlendTable[v]);
        return 1;
    case rwRENDERSTATEVERTEXALPHAENABLE:
        if (v) {
            if (RenderState.alphaBlendingOn)
                return 1;
            if (!RenderState.lastTextureHadAlpha)
                emu_glEnable(kGlAlphaTest);
            RenderState.alphaBlendingOn = 1;
        } else {
            if (!RenderState.alphaBlendingOn)
                return 1;
            emu_glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
            RenderState.alphaBlendingOn = 0;
            if (!RenderState.lastTextureHadAlpha)
                emu_glDisable(kGlAlphaTest);
        }
        Im2DSetVertexFuncs();
        return 1;
    case rwRENDERSTATEFOGENABLE:
        if (RenderState.fogOn == v)
            return 1;
        RenderState.fogOn = v;
        if (!v) {
            emu_DistanceFogSetEnabled(0);
            return 1;
        }
        if (AllowDistanceFog()) {
            emu_DistanceFogSetEnabled(1);
            // Camera floats at +0xB0/+0xAC (names BELUM
            // TERBUKTI); fog colour bytes are passed in
            // b, g, r order (quirk kept).
            emu_DistanceFogSetup(
                Field<float>(dgGGlobals.curCamera, 0xB0),
                Field<float>(dgGGlobals.curCamera, 0xAC),
                RenderState.fogColor.b / 255.0f,
                RenderState.fogColor.g / 255.0f,
                RenderState.fogColor.r / 255.0f);
        }
        return 1;
    case rwRENDERSTATEFOGCOLOR:
        std::memcpy(&RenderState.fogColor, &v, sizeof(v));
        return 1;
    case rwRENDERSTATECULLMODE:
        if (RenderState.cullMode == v)
            return 1;
        RenderState.cullMode = static_cast<RwCullMode>(v);
        // No bounds check on v (quirk kept).
        QueueCommand(rqSetCull, kCullTable[v]);
        return 1;
    case rwRENDERSTATEALPHATESTFUNCTION:
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        return 1; // ignored (quirk)
    default:
        return 0;
    }
}

// 0x240E68
RwBool _rwOpenGLGetRenderState(RwRenderState state,
                               void* value) {
    int32* out = static_cast<int32*>(value);
    switch (state) {
    case rwRENDERSTATETEXTURERASTER:
        *reinterpret_cast<RwRaster**>(value) =
            RenderState.texRaster[RenderState.activeTexUnit];
        return 1;
    case rwRENDERSTATETEXTUREADDRESS: {
        RwTextureAddressMode u =
            RenderState.texAddressModeU[RenderState.activeTexUnit];
        RwTextureAddressMode v =
            RenderState.texAddressModeV[RenderState.activeTexUnit];
        *out = u == v ? u : 0;
        return 1;
    }
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        *out = 1;
        return 1;
    case rwRENDERSTATEZTESTENABLE:
        *out = RenderState.depthTestOn;
        return 1;
    case rwRENDERSTATESHADEMODE:
        *out = RenderState.shadeMode;
        return 1;
    case rwRENDERSTATEZWRITEENABLE:
        *out = RenderState.depthWriteOn;
        return 1;
    case rwRENDERSTATETEXTUREFILTER:
        *out = RenderState.texFilterMode[RenderState.activeTexUnit];
        return 1;
    case rwRENDERSTATESRCBLEND:
        *out = RenderState.srcBlend;
        return 1;
    case rwRENDERSTATEDESTBLEND:
        *out = RenderState.destBlend;
        return 1;
    case rwRENDERSTATEVERTEXALPHAENABLE:
        *out = RenderState.alphaBlendingOn;
        return 1;
    case rwRENDERSTATEFOGENABLE:
        *out = RenderState.fogOn;
        return 1;
    case rwRENDERSTATEFOGCOLOR:
        std::memcpy(out, &RenderState.fogColor, sizeof(*out));
        return 1;
    case rwRENDERSTATEFOGTYPE:
        *out = RenderState.fogType;
        return 1;
    case rwRENDERSTATECULLMODE:
        *out = RenderState.cullMode;
        return 1;
    default:
        return 0;
    }
}

// 0x240F98. fogOn/fogColor/fogType/fogDensity are NOT
// initialised here (quirk kept); allocation results are not
// null-checked.
void _rwOpenGLSetInitialRenderState() {
    RenderState.depthTestOn = 1;
    RenderState.depthWriteOn = 1;
    RenderState.srcBlend = rwBLENDSRCALPHA;
    RenderState.destBlend = rwBLENDINVSRCALPHA;
    RenderState.alphaBlendingOn = 0;
    RenderState.texRaster = static_cast<RwRaster**>(
        dgGGlobals.memFuncs->rwmalloc(8));
    RenderState.texFilterMode =
        static_cast<RwTextureFilterMode*>(
            dgGGlobals.memFuncs->rwmalloc(4));
    RenderState.texAddressModeU =
        static_cast<RwTextureAddressMode*>(
            dgGGlobals.memFuncs->rwmalloc(4));
    RenderState.texAddressModeV =
        static_cast<RwTextureAddressMode*>(
            dgGGlobals.memFuncs->rwmalloc(4));
    RenderState.texRaster[0] = nullptr;
    RenderState.texAddressModeU[0] = rwTEXTUREADDRESSWRAP;
    RenderState.texAddressModeV[0] = rwTEXTUREADDRESSWRAP;
    RenderState.texFilterMode[0] = rwFILTERLINEAR;
    RenderState.stencilWriteMask = 1;
    RenderState.stencilFail = rwSTENCILOPERATIONKEEP;
    RenderState.stencilZFail = rwSTENCILOPERATIONKEEP;
    RenderState.stencilZPass = rwSTENCILOPERATIONKEEP;
    RenderState.stencilOn = 0;
    RenderState.stencilFunction = rwSTENCILFUNCTIONALWAYS;
    RenderState.stencilReference = 0;
    RenderState.stencilMask = 1;
    RenderState.activeTexUnit = 0;
    RenderState.lastTextureHadAlpha = 0;
    RenderState.shadeMode = rwSHADEMODEGOURAUD;
    RenderState.stencilClearVal = 0;
    RenderState.fogStart = -1.0f;
    RenderState.fogEnd = -1.0f;

    emu_glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    emu_glEnable(0x0B71); // GL_DEPTH_TEST
    QueueCommand(rqEnableDepthWrite, 1);
    QueueCommand(rqDepthFunc, 3);
    QueueCommand(rqBlendFunc, 4, 5);
    QueueCommand(rqEnableBlend, 0);
    emu_glDisable(kGlBlend);

    float ambient[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    emu_glLightModelfv(0x0B53, ambient); // GL_LIGHT_MODEL_AMBIENT
    for (uint32 light = 0x4000; light <= 0x4007; light++) {
        emu_glLightfv(light, 0x1200, ambient); // GL_AMBIENT
        emu_glLightfv(light, 0x1201, ambient); // GL_DIFFUSE
        emu_glLightfv(light, 0x1202, ambient); // GL_SPECULAR
        emu_glDisable(light);
    }
    emu_glMaterialfv(0x0404, 0x1200, ambient); // GL_FRONT
    emu_glMaterialfv(0x0404, 0x1201, ambient);
    emu_glMaterialfv(0x0404, 0x1202, ambient);
    emu_glDisable(0x0B50); // GL_LIGHTING

    RenderState.cullMode = rwCULLMODECULLBACK;
    QueueCommand(rqSetCull, 2);

    emu_glMatrixMode(0x1701); // GL_PROJECTION
    emu_glLoadIdentity();
    emu_glMatrixMode(0x1703); // GL_TEXTURE
    emu_glLoadIdentity();
    emu_glMatrixMode(0x1700); // GL_MODELVIEW
    emu_glLoadIdentity();
}

// 0x241658
void RwOpenGLSetStencilClear(uint32 value) {
    if (RenderState.stencilClearVal == value)
        return;
    RenderState.stencilClearVal = value;
    emu_glClearStencil(static_cast<int32>(value));
}

// 0x241678
uint32 RwOpenGLGetStencilClear() {
    return RenderState.stencilClearVal;
}

// 0x241688. privateFlags bits (TERAMATI): 0x80 enhanced
// detail, 0x20 camera-based normals, 0x40 detail texture,
// 0x400 disable blend afterwards.
void HandleTextureEnhancements(RwRaster* raster) {
    if (!raster) {
        if (textureEnhanced) {
            emu_TexturingSetEnhancedDetail(0);
            textureEnhanced = 0;
        }
        if (textureCameraNormals) {
            emu_SetCameraBasedNormals(0);
            textureCameraNormals = 0;
        }
        if (textureForceZOff) {
            if (RenderState.depthWriteOn)
                QueueCommand(rqEnableDepthWrite, 1);
            textureForceZOff = 0;
        }
        // No detail-texture clear and no HandleForceZOff on
        // this path (quirk kept).
        HandleDecalZ(0);
        return;
    }

    if (RasterPrivateFlags(raster) & 0x80) {
        if (!textureEnhanced) {
            emu_TexturingSetEnhancedDetail(1);
            textureEnhanced = 1;
        }
    } else if (textureEnhanced) {
        emu_TexturingSetEnhancedDetail(0);
        textureEnhanced = 0;
    }

    if (RasterPrivateFlags(raster) & 0x20) {
        if (!textureCameraNormals) {
            emu_SetCameraBasedNormals(1);
            textureCameraNormals = 1;
        }
    } else if (textureCameraNormals) {
        emu_SetCameraBasedNormals(0);
        textureCameraNormals = 0;
    }

    if ((RasterPrivateFlags(raster) & 0x40) &&
        !gNoDetailTextures && GetMobileEffectSetting() >= 2) {
        // dbEntry is dereferenced unchecked (quirk kept).
        TextureDatabaseEntry* entry = RasterDbEntry(raster);
        if ((entry->flags & 0x20) && entry->detailTexture) {
            RwTexture* detail =
                TextureDatabaseRuntime::detailTextures
                    .dataPtr[entry->detailTexture - 1];
            emu_TextureSetDetailTexture(
                RasterExt(detail->raster)->tex,
                entry->detailTiling);
            textureDetail = 1;
        }
        // Otherwise textureDetail is left as-is (quirk).
    } else if (textureDetail) {
        emu_TextureSetDetailTexture(nullptr, 0);
        textureDetail = 0;
    }

    uint16 flags = RasterPrivateFlags(raster);
    HandleForceZOff(flags);
    HandleDecalZ(flags);
    if (flags & 0x400)
        emu_glDisable(kGlBlend);
}

// 0x24191C
void HandleForceZOff(uint16 flags) {
    if (flags & 0x10) {
        if (textureForceZOff)
            return;
        if (RenderState.depthWriteOn)
            QueueCommand(rqEnableDepthWrite, 0);
        textureForceZOff = 1;
    } else {
        if (!textureForceZOff)
            return;
        if (RenderState.depthWriteOn)
            QueueCommand(rqEnableDepthWrite, 1);
        textureForceZOff = 0;
    }
}

// 0x241AE0
void HandleDecalZ(uint16 flags) {
    if (flags & 0x200) {
        if (textureDecalZ)
            return;
        QueueCommand(rqSetZBias, 1);
        QueueCommand(rqSetCull, 2);
        textureDecalZ = 1;
    } else {
        if (!textureDecalZ)
            return;
        QueueCommand(rqSetZBias, 0);
        QueueCommand(rqSetCull,
                     kCullTable[RenderState.cullMode]);
        textureDecalZ = 0;
    }
}
