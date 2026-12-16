// CCustomRoadsignMgr bodies from the arm64 disassembly of the
// locked target at 0x6C908C..0x6C9C88. See CustomRoadsignMgr.h
// for layout/conflict notes. Status: reversed, NOT verified on
// device.
#include "CustomRoadsignMgr.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

// RenderWare dependencies, not yet reversed in this repo;
// declared with their original mangled names (addresses TERAMATI
// via PLT/GOT relocations). Return types the original ignores
// are INFERENSI from RenderWare conventions.
RwTexture* RwTextureRead(const char* name, const char* maskName);
void RwTextureDestroy(RwTexture* texture);
uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 lockMode);
void RwRasterUnlock(RwRaster* raster);
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags);
void RwRasterDestroy(RwRaster* raster);
RwTexture* RwTextureCreate(RwRaster* raster);
void RwTextureSetName(RwTexture* texture, const char* name);
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture);
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data);
RpMaterial* RpMaterialCreate();
void RpMaterialDestroy(RpMaterial* material);
RpGeometry* RpGeometryCreate(int32 numVertices, int32 numTriangles,
                             uint32 flags);
void RpGeometryUnlock(RpGeometry* geometry);
void RpGeometryDestroy(RpGeometry* geometry);
void RpGeometryTriangleSetVertexIndices(const RpGeometry* geometry,
                                        RpTriangle* triangle,
                                        uint16 vert1, uint16 vert2,
                                        uint16 vert3);
void RpGeometryTriangleSetMaterial(RpGeometry* geometry,
                                   RpTriangle* triangle,
                                   RpMaterial* material);
RpAtomic* RpAtomicCreate();
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic, RpGeometry* geometry,
                              uint32 flags);
void RpAtomicDestroy(RpAtomic* atomic);
RwFrame* RwFrameCreate();
RwFrame* RwFrameSetIdentity(RwFrame* frame);
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
int32 RwRenderStateSet(RwRenderState state, void* value);

namespace {

// Layouts touched here (DWARF sizes/offsets TERAMATI; field
// names INFERENSI from RenderWare where noted). RpGeometry
// bageomet.h size 0xA8, RpMorphTarget size 0x28, RpMaterial
// bamateri.h size 0x28, RpAtomic size 0xA8, RwFrame size 0xC8.
struct RpGeometryLayout {
    uint8 pad00[0x38];
    RpTriangle* triangles;  // 0x38
    uint8* preLitLum;       // 0x40 (RwRGBA*)
    float* texCoords[8];    // 0x48 (RwTexCoords*[8])
    uint8 pad88[0x18];
    void* morphTarget;      // 0xA0 (RpMorphTarget*)
};
VALIDATE_SIZE(RpGeometryLayout, 0xA8);
VALIDATE_OFFSET(RpGeometryLayout, triangles, 0x38);
VALIDATE_OFFSET(RpGeometryLayout, preLitLum, 0x40);
VALIDATE_OFFSET(RpGeometryLayout, texCoords, 0x48);
VALIDATE_OFFSET(RpGeometryLayout, morphTarget, 0xA0);

struct RwSphereLayout {
    float center[3]; // 0x00
    float radius;    // 0x0C
};
VALIDATE_SIZE(RwSphereLayout, 0x10);
VALIDATE_OFFSET(RwSphereLayout, radius, 0xC);

struct RpMorphTargetLayout {
    RpGeometry* parentGeom;        // 0x00
    RwSphereLayout boundingSphere; // 0x08
    float* verts;                  // 0x18 (RwV3d*)
    float* normals;                // 0x20 (RwV3d*)
};
VALIDATE_SIZE(RpMorphTargetLayout, 0x28);
VALIDATE_OFFSET(RpMorphTargetLayout, boundingSphere, 0x8);
VALIDATE_OFFSET(RpMorphTargetLayout, verts, 0x18);
VALIDATE_OFFSET(RpMorphTargetLayout, normals, 0x20);

struct RpMaterialLayout {
    RwTexture* texture; // 0x00
    uint8 color[4];     // 0x08 (RwRGBA)
    uint8 pad0C[4];
    void* pipeline;     // 0x10 (RxPipeline*)
    float ambient;      // 0x18 (surfaceProps, INFERENSI names)
    float specular;     // 0x1C
    float diffuse;      // 0x20
    int16 refCount;     // 0x24
    int16 pad26;
};
VALIDATE_SIZE(RpMaterialLayout, 0x28);
VALIDATE_OFFSET(RpMaterialLayout, color, 0x8);
VALIDATE_OFFSET(RpMaterialLayout, ambient, 0x18);
VALIDATE_OFFSET(RpMaterialLayout, diffuse, 0x20);
VALIDATE_OFFSET(RpMaterialLayout, refCount, 0x24);

struct RpAtomicLayout {
    uint8 type;      // 0x00 (object.type, INFERENSI)
    uint8 subType;   // 0x01
    uint8 flags;     // 0x02
    uint8 pad03[5];
    RwFrame* frame;  // 0x08 (object.frame)
    uint8 pad10[0x20];
    RpGeometry* geometry; // 0x30
    uint8 pad38[0x38];
    RpAtomic* (*renderCallBack)(RpAtomic* atomic); // 0x70
    uint8 pad78[0x30];
};
VALIDATE_SIZE(RpAtomicLayout, 0xA8);
VALIDATE_OFFSET(RpAtomicLayout, flags, 0x2);
VALIDATE_OFFSET(RpAtomicLayout, frame, 0x8);
VALIDATE_OFFSET(RpAtomicLayout, geometry, 0x30);
VALIDATE_OFFSET(RpAtomicLayout, renderCallBack, 0x70);

struct RwFrameLayout {
    uint8 pad00[0x50];
    float modellingPos[3]; // 0x50 (modelling.pos, INFERENSI)
    uint8 pad5C[0x6C];
};
VALIDATE_SIZE(RwFrameLayout, 0xC8);
VALIDATE_OFFSET(RwFrameLayout, modellingPos, 0x50);

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// Glyph offset tables (TERAMATI rodata 0x763B30 / 0x763E20,
// 94 int64 entries for bytes 0x21..0x7E). The destination
// offset is pLockedCharsetRaster + kGlyphOffsetY[i] +
// kGlyphOffsetX[i] (add order TERAMATI).
const int64 kGlyphOffsetX[94] = {
    0, 0, 96, 0, 64, 64, 0, 0,
    32, 32, 64, 0, 0, 32, 0, 96,
    0, 32, 64, 96, 0, 32, 64, 96,
    0, 64, 32, 64, 0, 96, 96, 64,
    0, 32, 64, 96, 0, 32, 64, 96,
    0, 32, 64, 96, 0, 32, 64, 96,
    0, 32, 64, 96, 0, 32, 64, 96,
    0, 32, 64, 0, 0, 0, 0, 0,
    32, 64, 96, 0, 32, 64, 96, 0,
    32, 64, 96, 0, 32, 64, 96, 0,
    32, 64, 96, 0, 32, 64, 96, 0,
    32, 64, 0, 96, 64, 32,
};
const int64 kGlyphOffsetY[94] = {
    0, 53248, 43008, 45056, 43008, 0, 53248, 2048,
    2048, 45056, 2048, 53248, 4096, 4096, 53248, 4096,
    6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192,
    10240, 10240, 10240, 40960, 53248, 40960, 10240, 45056,
    12288, 12288, 12288, 12288, 14336, 14336, 14336, 14336,
    16384, 16384, 16384, 16384, 18432, 18432, 18432, 18432,
    20480, 20480, 20480, 20480, 22528, 22528, 22528, 22528,
    24576, 24576, 24576, 53248, 26624, 43008, 53248, 53248,
    26624, 26624, 26624, 28672, 28672, 28672, 28672, 30720,
    30720, 30720, 30720, 32768, 32768, 32768, 32768, 34816,
    34816, 34816, 34816, 36864, 36864, 36864, 36864, 38912,
    38912, 38912, 47104, 45056, 47104, 43008,
};

void DestroyMaterials(RpMaterial* materials[4]) {
    for (int i = 0; i < 4; i++) {
        if (materials[i]) RpMaterialDestroy(materials[i]);
    }
}

} // namespace

// Declared through void* so the layout types above can stay in
// the anonymous namespace; mangling is the original's.
void* RoadsignCalcBoundingSphere(const void* morphTarget, void* sphere)
    asm("_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere");

// 0xCC7EE8, file-static in the original (DWARF
// CustomRoadsignMgr.cpp:139, uint8*).
static uint8* pLockedCharsetRaster asm("_ZL20pLockedCharsetRaster");

RwTexture* CCustomRoadsignMgr::pCharsetTex; // 0xCC7EE0

// 0x6C95C8, file-static in the original.
static RpMaterial* SetTextureMatCB(RpMaterial* material, void* data) {
    RpMaterialSetTexture(material, static_cast<RwTexture*>(data));
    return material;
}

// 0x6C9620, file-static in the original: colour alpha byte at
// material +0x0B = low byte of the data pointer; the material
// pointer is returned unchanged.
static RpMaterial* SetMaterialAlphaCB(RpMaterial* material,
                                      void* data) {
    At<uint8>(material, 0xB) =
        static_cast<uint8>(reinterpret_cast<std::uintptr_t>(data));
    return material;
}

// 0x6C908C
bool8 CCustomRoadsignMgr::Initialise() {
    const int32 slot = CTxdStore::FindTxdSlot("particle");
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(slot, nullptr);
    RwTexture* texture = RwTextureRead("roadsignfont", nullptr);
    // No null check before the +0x60 store (quirk kept).
    At<uint16>(texture, 0x60) = 0x3301;
    pCharsetTex = texture;
    CTxdStore::PopCurrentTxd();
    pLockedCharsetRaster = RwRasterLock(pCharsetTex->raster, 0, 2);
    return 1;
}

// 0x6C9110
void CCustomRoadsignMgr::Shutdown() {
    if (pCharsetTex) {
        if (pLockedCharsetRaster) {
            RwRasterUnlock(pCharsetTex->raster);
            pLockedCharsetRaster = nullptr;
        }
        RwTextureDestroy(pCharsetTex);
        pCharsetTex = nullptr;
    }
}

// 0x6C915C
bool8 CCustomRoadsignMgr::RenderTest(const CVector&) { return 1; }

// 0x6C9164
void CCustomRoadsignMgr::DebugDrawInternalTexture() {}

// 0x6C9168
RwTexture* CCustomRoadsignMgr::CreateRoadsignTexture(char* text,
                                                     int32 numLetters) {
    RwRaster* raster = RwRasterCreate(
        static_cast<int32>(static_cast<uint32>(numLetters) << 3), 16,
        32, 0x1504);
    if (!raster) return nullptr;
    // pCharsetTex is dereferenced without a null check (quirk).
    RwRaster* charsetRaster = pCharsetTex->raster;
    if (!charsetRaster) {
        RwRasterDestroy(raster);
        return nullptr;
    }
    uint8* pixels = RwRasterLock(raster, 0, 5);
    if (!pixels || !pLockedCharsetRaster ||
        charsetRaster->stride == 0 || raster->stride == 0) {
        // Destroyed without unlocking even when the lock had
        // succeeded (quirk kept).
        RwRasterDestroy(raster);
        return nullptr;
    }
    if (numLetters >= 1) {
        for (int32 i = 0; i < numLetters; i++) {
            const uint32 index =
                static_cast<uint8>(text[i]) - 0x21u;
            int64 offsetX = 0;
            int64 offsetY = 0xD000;
            if (index <= 0x5Du) {
                offsetX = kGlyphOffsetX[index];
                offsetY = kGlyphOffsetY[index];
            }
            const uint8* src = pLockedCharsetRaster + offsetY + offsetX;
            uint8* dest = pixels + i * 32;
            for (int row = 0; row < 16; row++) {
                std::memcpy(dest, src, 32);
                src += charsetRaster->stride;
                dest += raster->stride;
            }
        }
    }
    RwRasterUnlock(raster);
    // privateFlags at +0x40 (DWARF name, inside Sprite2d.h's
    // pad28) gains bit 0x200.
    At<uint16>(raster, 0x40) |= 0x200;
    RwTexture* texture = RwTextureCreate(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return nullptr;
    }
    char name[11] = {};
    std::strncpy(name, text, 10);
    RwTextureSetName(texture, name);
    At<uint8>(texture, 0x60) = 2;
    return texture;
}

// 0x6C9574
RpAtomic* CCustomRoadsignMgr::SetupRoadsignAtomic(RpAtomic* atomic,
                                                  char* text,
                                                  int32 numLetters) {
    // Geometry is loaded before the texture is created; a null
    // atomic faults here, a null geometry is passed on (quirk).
    RpGeometry* geometry =
        reinterpret_cast<RpAtomicLayout*>(atomic)->geometry;
    RwTexture* texture = CreateRoadsignTexture(text, numLetters);
    if (!texture) return nullptr;
    RpGeometryForAllMaterials(geometry, SetTextureMatCB, texture);
    return atomic;
}

// 0x6C95EC
RpAtomic* CCustomRoadsignMgr::SetAtomicAlpha(RpAtomic* atomic,
                                             uint8 alpha) {
    RpGeometryForAllMaterials(
        reinterpret_cast<RpAtomicLayout*>(atomic)->geometry,
        SetMaterialAlphaCB,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(alpha)));
    return atomic;
}

// 0x6C9628
RpAtomic* CCustomRoadsignMgr::CreateRoadsignAtomicA(
    float width, float height, int32 numLines, char* line1,
    char* line2, char* line3, char* line4, int32 numLetters,
    uint8 palette) {
    char* lines[4] = {line1, line2, line3, line4};
    RpMaterial* materials[4] = {};
    if (numLines >= 1) {
        // Palette tint formula TERAMATI (csinv pair): only
        // palette 1 (black), 2 (0,128,128) and 3 (black) differ
        // from white; the shift count wraps mod 32 as in the
        // original lsr.
        const uint32 paletteMinus1 =
            static_cast<uint32>(palette) - 1u;
        const bool tinted = (paletteMinus1 & 0xFFu) < 3u;
        const uint8 red = static_cast<uint8>(
            tinted ? (0xFF8000u >> (paletteMinus1 & 31u)) : 0xFFFFFFFFu);
        const uint8 green = static_cast<uint8>(
            tinted ? (paletteMinus1 << 7) : 0xFFFFFFFFu);
        for (int32 i = 0; i < numLines; i++) {
            RpMaterial* material = RpMaterialCreate();
            if (!material) {
                DestroyMaterials(materials);
                return nullptr;
            }
            // The original calls the CRGBA ctor (0x6C5998) and
            // never a dtor; placement construction keeps that.
            alignas(CRGBA) unsigned char colourBuf[sizeof(CRGBA)];
            CRGBA* colour =
                new (colourBuf) CRGBA(255, 255, 255, 255);
            colour->r = red;
            colour->g = green;
            colour->b = green;
            std::memcpy(
                reinterpret_cast<RpMaterialLayout*>(material)->color,
                colour, sizeof(CRGBA));
            RwTexture* texture =
                CreateRoadsignTexture(lines[i], numLetters);
            if (!texture) {
                // The current material is leaked: it is only
                // stored into materials[] after this point in
                // the original too (quirk kept).
                DestroyMaterials(materials);
                return nullptr;
            }
            RpMaterialSetTexture(material, texture);
            RwTextureDestroy(texture);
            RpMaterialLayout* layout =
                reinterpret_cast<RpMaterialLayout*>(material);
            layout->ambient = 0.3f;
            layout->specular = 0.3f;
            layout->diffuse = 0.7f;
            materials[i] = material;
        }
    }
    RpGeometry* geometry = RpGeometryCreate(
        static_cast<int32>(static_cast<uint32>(numLines) << 2),
        static_cast<int32>(static_cast<uint32>(numLines) << 1),
        0x4E);
    if (!geometry) {
        DestroyMaterials(materials);
        return nullptr;
    }
    RpGeometryLayout* geometryLayout =
        reinterpret_cast<RpGeometryLayout*>(geometry);
    RpMorphTargetLayout* morphTarget =
        static_cast<RpMorphTargetLayout*>(geometryLayout->morphTarget);
    if (numLines >= 1) {
        const float lineHeight =
            height / static_cast<float>(numLines);
        const float halfWidth = width * -0.5f;
        const float right = halfWidth + width;
        const float quadHeight = lineHeight * 0.95f;
        float* verts = morphTarget->verts;
        for (int32 i = 0; i < numLines; i++) {
            // Per-line Y base (switch TERAMATI): 1 line centred,
            // 2/3/4 lines stepped by lineHeight, more lines all
            // share base 0 (quirk). The original also writes a
            // throwaway quad before the loop; the first
            // iteration overwrites it, so it is not reproduced.
            float baseY = 0.0f;
            switch (numLines) {
            case 1:
                baseY = lineHeight * -0.5f;
                break;
            case 2:
                baseY = (i == 1) ? -lineHeight : 0.0f;
                break;
            case 3: {
                static const float kStep[3] = {0.5f, -0.5f, -1.5f};
                if (i <= 2) baseY = lineHeight * kStep[i];
                break;
            }
            case 4:
                if (i == 0)
                    baseY = lineHeight;
                else if (i == 2)
                    baseY = -lineHeight;
                else if (i == 3)
                    baseY = lineHeight * -2.0f;
                break;
            default:
                break;
            }
            float* quad = verts + i * 12;
            quad[0] = halfWidth;
            quad[1] = baseY;
            quad[2] = 0.0f;
            quad[3] = right;
            quad[4] = baseY;
            quad[5] = 0.0f;
            quad[6] = right;
            quad[7] = baseY + quadHeight;
            quad[8] = 0.0f;
            quad[9] = halfWidth;
            quad[10] = baseY + quadHeight;
            quad[11] = 0.0f;
        }
        float* texCoords = geometryLayout->texCoords[0];
        for (int32 i = 0; i < numLines; i++) {
            float* uv = texCoords + i * 8;
            uv[0] = 0.0f;
            uv[1] = 1.0f;
            uv[2] = 1.0f;
            uv[3] = 1.0f;
            uv[4] = 1.0f;
            uv[5] = 0.0f;
            uv[6] = 0.0f;
            uv[7] = 0.0f;
        }
        std::memset(geometryLayout->preLitLum, 0xFF,
                    static_cast<std::size_t>(
                        (numLines - 1) * 16 + 16));
        for (int32 i = 0; i < numLines; i++) {
            // RpTriangle stride is 8 bytes (TERAMATI pointer
            // arithmetic); indices (0,2,1) and (0,2,3) per line.
            RpTriangle* first = reinterpret_cast<RpTriangle*>(
                reinterpret_cast<char*>(geometryLayout->triangles) +
                i * 16);
            RpTriangle* second = reinterpret_cast<RpTriangle*>(
                reinterpret_cast<char*>(geometryLayout->triangles) +
                i * 16 + 8);
            const uint16 base = static_cast<uint16>(i * 4);
            RpGeometryTriangleSetVertexIndices(
                geometry, first, base, static_cast<uint16>(base + 2),
                static_cast<uint16>(base + 1));
            RpGeometryTriangleSetMaterial(geometry, first,
                                          materials[i]);
            RpGeometryTriangleSetVertexIndices(
                geometry, second, base, static_cast<uint16>(base + 2),
                static_cast<uint16>(base + 3));
            RpGeometryTriangleSetMaterial(geometry, second,
                                          materials[i]);
            RpMaterialDestroy(materials[i]);
            materials[i] = nullptr;
        }
    }
    RwSphereLayout sphere;
    RoadsignCalcBoundingSphere(morphTarget, &sphere);
    morphTarget->boundingSphere = sphere;
    RpGeometryUnlock(geometry);
    RpAtomic* atomic = RpAtomicCreate();
    if (!atomic) {
        DestroyMaterials(materials);
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    if (!RpAtomicSetGeometry(atomic, geometry, 0)) {
        DestroyMaterials(materials);
        RpGeometryDestroy(geometry);
        RpAtomicDestroy(atomic);
        return nullptr;
    }
    RpGeometryDestroy(geometry);
    reinterpret_cast<RpAtomicLayout*>(atomic)->flags = 4;
    RwFrame* frame = RwFrameCreate();
    RwFrameSetIdentity(frame);
    RpAtomicSetFrame(atomic, frame);
    return atomic;
}

// 0x6C9B48
RpAtomic* CCustomRoadsignMgr::CreateRoadsignAtomic(
    float width, float height, int32 numLines, char* line1,
    char* line2, char* line3, char* line4, int32 numLetters,
    uint8 palette) {
    // 16-byte stack buffer holding " " (TERAMATI rodata
    // 0x763B00); every null line points at this same buffer.
    char emptyLine[16] = {' ', '\0'};
    if (!line1) line1 = emptyLine;
    if (!line2) line2 = emptyLine;
    if (!line3) line3 = emptyLine;
    if (!line4) line4 = emptyLine;
    return CreateRoadsignAtomicA(width, height, numLines, line1,
                                 line2, line3, line4, numLetters,
                                 palette);
}

// 0x6C9BC0
RpAtomic* CCustomRoadsignMgr::RenderRoadsignAtomic(
    RpAtomic* atomic, const CVector& cameraPos) {
    RpAtomicLayout* layout = reinterpret_cast<RpAtomicLayout*>(atomic);
    const float* pos =
        reinterpret_cast<RwFrameLayout*>(layout->frame)->modellingPos;
    const float dx = cameraPos.x - pos[0];
    const float dy = cameraPos.y - pos[1];
    const float dz = cameraPos.z - pos[2];
    const float distSq = dx * dx + dy * dy + dz * dz;
    if (distSq > 250000.0f) return atomic;
    // SetAtomicAlpha is inlined here in the original (DWARF
    // inlined subroutine at call lines 1170/1180), so the alpha
    // reaches ForAllMaterials unmasked as a sign-extended int.
    if (!(distSq >= 1600.0f)) {
        // Also taken for NaN distSq (fcmp/b.ge shape, quirk).
        RwRenderStateSet(static_cast<RwRenderState>(30),
                         reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(100)));
        RpGeometryForAllMaterials(
            layout->geometry, SetMaterialAlphaCB,
            reinterpret_cast<void*>(
                static_cast<std::uintptr_t>(0xFF)));
    } else {
        const int32 alpha = static_cast<int32>(
            (250000.0f - distSq) / 248400.0f * 254.0f);
        RpGeometryForAllMaterials(
            layout->geometry, SetMaterialAlphaCB,
            reinterpret_cast<void*>(
                static_cast<std::intptr_t>(alpha)));
    }
    return layout->renderCallBack(atomic);
}
