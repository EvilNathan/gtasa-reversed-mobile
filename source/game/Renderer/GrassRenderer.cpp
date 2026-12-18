#include "GrassRenderer.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// CGrassRenderer bodies; see GrassRenderer.h for the symbol map,
// quirks and integration conflicts. External dependencies not yet
// reversed in this repo are declared minimally below with their
// original mangled names/addresses (TERAMATI via PLT/GOT).

struct RwFrame; // RenderWare, layout mirrored locally below
enum RwOpCombineType : int32;

// --- RenderWare / Fx externals ---
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* offset,
                          RwOpCombineType combine); // 0x270060
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix);   // 0x27E218
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data); // 0x2BCE78
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture); // 0x2BE620

// Fx_c::GetFxQuality is reversed in Fx/Fx.cpp (returns the
// FxQuality_e enum there; int32 here, return type is not mangled).
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    int32 GetFxQuality(); // 0x436160
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8

// Layouts touched here (TERAMATI offsets; RpAtomic/RwFrame sizes
// from DWARF via Animation/RpAnimBlend.h). Field names for
// frame/geometry/renderCallBack are INFERENSI from RenderWare.
struct RpAtomicLayout {
    uint8 pad0[0x8];
    RwFrame* frame;     // 0x08 (object.frame)
    uint8 pad1[0x20];
    RpGeometry* geometry; // 0x30
    uint8 pad2[0x38];
    RpAtomic* (*renderCallBack)(RpAtomic* atomic); // 0x70
    uint8 pad3[0x30];
};
VALIDATE_SIZE(RpAtomicLayout, 0xA8);
VALIDATE_OFFSET(RpAtomicLayout, frame, 0x8);
VALIDATE_OFFSET(RpAtomicLayout, geometry, 0x30);
VALIDATE_OFFSET(RpAtomicLayout, renderCallBack, 0x70);

struct RwFrameLayout {
    uint8 pad0[0x20];      // object + inDirtyListLink
    RwMatrixTag modelling; // 0x20
    uint8 pad1[0x68];
};
VALIDATE_SIZE(RwFrameLayout, 0xC8);
VALIDATE_OFFSET(RwFrameLayout, modelling, 0x20);

struct RpMaterialLayout {
    RwTexture* texture; // 0x00
    RwRGBA color;       // 0x08
};
VALIDATE_OFFSET(RpMaterialLayout, texture, 0x0);
VALIDATE_OFFSET(RpMaterialLayout, color, 0x8);

CVector CGrassRenderer::m_vecCameraPos;      // 0x8EAC38
float CGrassRenderer::m_windBending;         // 0x8EAC44
float CGrassRenderer::m_closeDist;           // 0x8EAC48
float CGrassRenderer::m_farDist = 10.0f;     // 0x85EBD0

// File-static in the original TU: PPTriPlantBuffer 0x8EAC50,
// _pPlantTexture 0x8EB980. Static zero-init matches the original
// ctor's observable state (count/set/tabs zero, plants untouched
// until written); the CPPTriPlantBuffer ctor itself belongs to
// that separate ledger class.
static CPPTriPlantBuffer PPTriPlantBuffer;
static RwTexture* _pPlantTexture;

// 0x38F324, file-static in the original. data points at the
// packed RwRGBA computed in DrawTriPlants.
static RpMaterial* setMatColourAndTextureCB(RpMaterial* material,
                                            void* data) {
    auto* layout = reinterpret_cast<RpMaterialLayout*>(material);
    layout->color = *static_cast<RwRGBA*>(data);
    if (layout->texture != _pPlantTexture)
        RpMaterialSetTexture(material, _pPlantTexture);
    return material;
}

// Inlined CPPTriPlantBuffer::Flush: draw the buffered plants,
// clear the count, then reseed rand() with the pre-draw value so
// the caller's RNG sequence is undisturbed (TERAMATI).
static void FlushBuffer() {
    if (PPTriPlantBuffer.m_currentIndex < 1)
        return;
    int32 set = PPTriPlantBuffer.m_plantModelsSet;
    RpAtomic** tab = static_cast<uint32>(set) > 3
                         ? nullptr
                         : PPTriPlantBuffer.m_pPlantModelsTab[set];
    int32 seed = rand();
    CGrassRenderer::DrawTriPlants(PPTriPlantBuffer.m_Buffer,
                                  PPTriPlantBuffer.m_currentIndex,
                                  tab, nullptr);
    PPTriPlantBuffer.m_currentIndex = 0;
    srand(static_cast<uint32>(seed));
}

CGrassRenderer::CGrassRenderer() {}
CGrassRenderer::~CGrassRenderer() {}

bool CGrassRenderer::Initialise() { return true; }
void CGrassRenderer::Shutdown() {}
void CGrassRenderer::SetCurrentScanCode(uint16) {}

void CGrassRenderer::AddTriPlant(PPTriPlant* plant,
                                 uint32 plantModelsSet) {
    // Inlined ChangeCurrentPlantModelsSet.
    if (static_cast<uint32>(PPTriPlantBuffer.m_plantModelsSet) !=
        plantModelsSet) {
        FlushBuffer();
        PPTriPlantBuffer.m_plantModelsSet =
            static_cast<int32>(plantModelsSet);
    }
    if (PPTriPlantBuffer.m_currentIndex >= 32)
        FlushBuffer();
    // Only 0x64 bytes: every member, not the tail padding.
    std::memcpy(static_cast<void*>(
                    &PPTriPlantBuffer
                         .m_Buffer[PPTriPlantBuffer.m_currentIndex]),
                plant, 0x64);
    // Inlined IncreaseBufferIndex(1, plantModelsSet); the set
    // check always passes here but is kept as emitted.
    if (static_cast<uint32>(PPTriPlantBuffer.m_plantModelsSet) ==
        plantModelsSet) {
        if (++PPTriPlantBuffer.m_currentIndex >= 32)
            FlushBuffer();
    }
}

void CGrassRenderer::FlushTriPlantBuffer() { FlushBuffer(); }

bool8 CGrassRenderer::SetPlantModelsTab(uint32 plantModelsSet,
                                        RpAtomic** tab) {
    if (plantModelsSet > 3)
        return 0;
    PPTriPlantBuffer.m_pPlantModelsTab[plantModelsSet] = tab;
    return 1;
}

RpAtomic** CGrassRenderer::GetPlantModelsTab(uint32 plantModelsSet) {
    if (plantModelsSet > 3)
        return nullptr;
    return PPTriPlantBuffer.m_pPlantModelsTab[plantModelsSet];
}

void CGrassRenderer::SetGlobalCameraPos(const CVector& pos) {
    m_vecCameraPos = pos;
}

void CGrassRenderer::SetCloseFarAlphaDist(float closeDist,
                                          float farDist) {
    m_closeDist = closeDist;
    m_farDist = farDist;
}

void CGrassRenderer::SetGlobalWindBending(float bending) {
    m_windBending = bending;
}

// rand() scaled to [0, 1): the original multiplies by 2^-31
// (constant at 0x70C0E0), not by 1/RAND_MAX.
static float Rand01() {
    return static_cast<float>(rand()) * (1.0f / 2147483648.0f);
}

RwBool CGrassRenderer::DrawTriPlants(PPTriPlant* plants, int32 num,
                                     RpAtomic** plantModelsTab,
                                     RwMatrixTag* /*matrix*/) {
    for (int32 i = 0; i < num; i++) {
        PPTriPlant& plant = plants[i];
        float dx = plant.center.x - m_vecCameraPos.x;
        float dy = plant.center.y - m_vecCameraPos.y;
        float dz = plant.center.z - m_vecCameraPos.z;
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

        // Low Fx quality halves the far distance.
        float farDist = g_fx.GetFxQuality() > 1
                            ? m_farDist
                            : m_farDist * 0.5f;
        float limit = farDist + 20.0f;
        if (dist > limit)
            continue;

        RpAtomic* atomic = plantModelsTab[plant.model_id];
        auto* atomicLayout =
            reinterpret_cast<RpAtomicLayout*>(atomic);
        RwFrame* frame = atomicLayout->frame;
        srand(static_cast<uint32>(plant.seed));

        uint8 alpha = plant.color.a;
        if (dist >= farDist) {
            float fade = (limit - dist) / 20.0f *
                         static_cast<float>(alpha);
            // fcvtms (floor) then clamp to [0, 255] as emitted.
            float a = static_cast<float>(
                static_cast<int32>(std::floor(fade)));
            a = std::fmin(a, 255.0f);
            a = static_cast<float>(static_cast<int32>(a));
            a = std::fmax(a, 0.0f);
            alpha = static_cast<uint8>(static_cast<int32>(a));
        }
        RwRGBA color;
        color.r = static_cast<uint8>(
            (plant.intensity * plant.color.r) >> 8);
        color.g = static_cast<uint8>(
            (plant.intensity * plant.color.g) >> 8);
        color.b = static_cast<uint8>(
            (plant.intensity * plant.color.b) >> 8);
        color.a = alpha;
        _pPlantTexture = plant.texture_ptr;
        RpGeometryForAllMaterials(atomicLayout->geometry,
                                  setMatColourAndTextureCB, &color);

        auto* frameLayout =
            reinterpret_cast<RwFrameLayout*>(frame);
        for (uint32 n = plant.num_plants; n != 0; n--) {
            // Inlined GenPointInTriangle: barycentric weights,
            // reflected when r1 + r2 > 1.
            float r1 = Rand01();
            float r2 = Rand01();
            float w2 = r1;
            float w3 = r2;
            if (r1 + r2 > 1.0f) {
                w2 = 1.0f - r1;
                w3 = 1.0f - r2;
            }
            float w1 = 1.0f - w2 - w3;
            CVector pos;
            pos.x = plant.V1.x * w1 + plant.V2.x * w2 +
                    plant.V3.x * w3;
            pos.y = plant.V1.y * w1 + plant.V2.y * w2 +
                    plant.V3.y * w3;
            pos.z = plant.V3.z * w3 +
                    (plant.V2.z * w2 + plant.V1.z * w1);

            float px = pos.x - m_vecCameraPos.x;
            float py = pos.y - m_vecCameraPos.y;
            float pz = pos.z - m_vecCameraPos.z;
            float posDist =
                std::sqrt(px * px + py * py + pz * pz);
            if (!(posDist >= m_closeDist - 2.0f)) {
                // Too close: skip, but keep the RNG sequence.
                rand();
                rand();
                rand();
                continue;
            }

            RwFrameTranslate(
                frame, reinterpret_cast<const RwV3d*>(&pos),
                static_cast<RwOpCombineType>(0));
            RwMatrixTag& modelling = frameLayout->modelling;
            float scaleXY =
                plant.scale_var_xy * Rand01() + plant.scale.x;
            modelling.right.x *= scaleXY;
            modelling.up.y *= scaleXY;
            float scaleZ =
                plant.scale_var_z * Rand01() + plant.scale.y;
            modelling.at.z *= scaleZ;
            float wind = m_windBending * plant.wind_bend_scale;
            wind += plant.wind_bend_var * Rand01() * wind;
            modelling.at.x = wind;
            modelling.at.y = wind;
            RwMatrixUpdate(&modelling);
            atomicLayout->renderCallBack(atomic);
        }
    }
    return 1;
}
