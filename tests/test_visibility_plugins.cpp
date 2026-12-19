// Host tests for CVisibilityPlugins (Renderer/VisibilityPlugins.cpp).
// All RenderWare/game externals are stubbed here; fake objects are
// byte buffers with fields at the TERAMATI offsets. Plugin offsets
// are placed past the fake object bodies (atomic/clump +0x80,
// frame +0xC8) instead of inside a real RW allocation.
#include "../source/game/Renderer/VisibilityPlugins.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        g_checks++;                                                     \
        if (!(cond)) {                                                  \
            g_failures++;                                               \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)
#define CHECK_FLOAT(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

using VP = CVisibilityPlugins;

// --- Stub state ------------------------------------------------
static int g_renderCount = 0;
static void* g_lastRendered = nullptr;
static std::vector<float> g_modulate;
static int g_modulateOff = 0;
static std::vector<std::pair<int, intptr_t>> g_states;
static int g_skipBlend = -1, g_skipNonblend = -1;
static int g_frustumResult = 1;
static int g_resyncCount = 0;
static int g_renderOneNonRoad = 0;
static int g_clumpRenderCount = 0;
static int g_setupLighting = 0, g_removeLighting = 0;
static bool g_lightingResult = true, g_removeLightingArg = false;
static int g_registerResult[3] = {0x80, 0xC8, 0x80};
static uint32 g_registerIds[3] = {0, 0, 0};
static int32 g_registerSizes[3] = {0, 0, 0};
static std::vector<RpAtomic*> g_clumpAtomics;
static int g_setTextureCount = 0;
static int g_gunFlash[4] = {0, 0, 0, 0}; // set false/true, reset, vcall
static int g_frameUpdateCount = 0;
static RwMatrixTag g_matrixArray[64];

// --- External stubs (original mangled names) --------------------
extern "C" {
}
float FadeDistMult = 1.0f;
float gVehicleDistanceFromCamera = 0.0f;
uint16 MI_GRASSHOUSE = 900;
uint16 MI_GASSTATION = 901;
alignas(16) char stub_TheCamera[0x200] asm("TheCamera");
alignas(16) char stub_Players[0x200] asm("_ZN6CWorld7PlayersE");
alignas(16) char stub_settings[0x20] asm("_ZN14MobileSettings8settingsE");
float stub_farClip asm("_ZN9CRenderer16ms_fFarClipPlaneE");
float stub_lowLodScale asm("_ZN9CRenderer18ms_lowLodDistScaleE");
int32 stub_currArea asm("_ZN5CGame8currAreaE");
void* stub_modelInfoPtrs[64] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
RwV3d stub_YaxisIK asm("_ZN6CPedIK7YaxisIKE");

using PluginCtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
int32 stub_RpAtomicRegisterPlugin(int32 size, uint32 id, PluginCtor,
                                  PluginCtor, PluginCopy)
    asm("_Z22RpAtomicRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 stub_RpAtomicRegisterPlugin(int32 size, uint32 id, PluginCtor,
                                  PluginCtor, PluginCopy) {
    g_registerSizes[0] = size;
    g_registerIds[0] = id;
    return g_registerResult[0];
}
int32 stub_RwFrameRegisterPlugin(int32 size, uint32 id, PluginCtor,
                                 PluginCtor, PluginCopy)
    asm("_Z21RwFrameRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 stub_RwFrameRegisterPlugin(int32 size, uint32 id, PluginCtor,
                                 PluginCtor, PluginCopy) {
    g_registerSizes[1] = size;
    g_registerIds[1] = id;
    return g_registerResult[1];
}
int32 stub_RpClumpRegisterPlugin(int32 size, uint32 id, PluginCtor,
                                 PluginCtor, PluginCopy)
    asm("_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 stub_RpClumpRegisterPlugin(int32 size, uint32 id, PluginCtor,
                                 PluginCtor, PluginCopy) {
    g_registerSizes[2] = size;
    g_registerIds[2] = id;
    return g_registerResult[2];
}
int32 stub_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(int32 state, void* value) {
    g_states.push_back({state, reinterpret_cast<intptr_t>(value)});
    return 1;
}
RpAtomic* stub_AtomicDefaultRenderCallBack(RpAtomic* atomic)
    asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
RpAtomic* stub_AtomicDefaultRenderCallBack(RpAtomic* atomic) {
    g_renderCount++;
    g_lastRendered = atomic;
    return atomic;
}
void stub_emu_EnableAlphaModulate(float alpha)
    asm("_Z23emu_EnableAlphaModulatef");
void stub_emu_EnableAlphaModulate(float alpha) {
    g_modulate.push_back(alpha);
}
void stub_emu_DisableAlphaModulate() asm("_Z24emu_DisableAlphaModulatev");
void stub_emu_DisableAlphaModulate() { g_modulateOff++; }
RwMatrixTag* stub_RwFrameGetLTM(RwFrame* frame)
    asm("_Z13RwFrameGetLTMP7RwFrame");
RwMatrixTag* stub_RwFrameGetLTM(RwFrame* frame) {
    return reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<char*>(frame) + 0x60);
}
RpClump* stub_RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*), void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* stub_RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*), void* data) {
    for (RpAtomic* atomic : g_clumpAtomics)
        callback(atomic, data);
    return clump;
}
RwV3d* stub_RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32,
                                 const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
RwV3d* stub_RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32,
                                 const RwMatrixTag* matrix) {
    RwV3d result = {in->x + matrix->pos.x, in->y + matrix->pos.y,
                    in->z + matrix->pos.z};
    *out = result;
    return out;
}
int32 stub_RwCameraFrustumTestSphere(const void*, const void*)
    asm("_Z25RwCameraFrustumTestSpherePK8RwCameraPK8RwSphere");
int32 stub_RwCameraFrustumTestSphere(const void*, const void*) {
    return g_frustumResult;
}
void stub_resync(RpAtomic*) asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");
void stub_resync(RpAtomic*) { g_resyncCount++; }
void stub_skipBlend(bool skip) asm("_Z18_rpSkipBlendRenderb");
void stub_skipBlend(bool skip) { g_skipBlend = skip; }
void stub_skipNonblend(bool skip) asm("_Z21_rpSkipNonblendRenderb");
void stub_skipNonblend(bool skip) { g_skipNonblend = skip; }
RwMatrixTag* stub_RwMatrixTranslate(RwMatrixTag* matrix, const RwV3d*,
                                    int32)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
RwMatrixTag* stub_RwMatrixTranslate(RwMatrixTag* matrix, const RwV3d*,
                                    int32) {
    return matrix;
}
RwMatrixTag* stub_RwMatrixRotate(RwMatrixTag* matrix, const RwV3d*, float,
                                 int32)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
RwMatrixTag* stub_RwMatrixRotate(RwMatrixTag* matrix, const RwV3d*, float,
                                 int32) {
    return matrix;
}
RwFrame* stub_RwFrameUpdateObjects(RwFrame* frame)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
RwFrame* stub_RwFrameUpdateObjects(RwFrame* frame) {
    g_frameUpdateCount++;
    return frame;
}
int32 stub_RpHAnimIDGetIndex(void*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 stub_RpHAnimIDGetIndex(void*, int32 id) { return id; }
RwMatrixTag* stub_matrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
RwMatrixTag* stub_matrixArray(void*) { return g_matrixArray; }
void* stub_RpClumpRender(void* clump) asm("_Z13RpClumpRenderP7RpClump");
void* stub_RpClumpRender(void* clump) {
    g_clumpRenderCount++;
    return clump;
}
void* stub_GetAnimHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* stub_GetAnimHierarchy(void*) {
    static char hierarchy[16];
    return hierarchy;
}
float stub_RwV3dLength(const RwV3d* v) asm("_Z11RwV3dLengthPK5RwV3d");
float stub_RwV3dLength(const RwV3d* v) {
    return std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}
void stub_SetAmbientColours() asm("_Z17SetAmbientColoursv");
void stub_SetAmbientColours() {}
void stub_DeActivateDirectional() asm("_Z21DeActivateDirectionalv");
void stub_DeActivateDirectional() {}
void* stub_RpGeometryForAllMaterials(
    void* geometry, RpMaterial* (*callback)(RpMaterial*, void*),
    void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
void* stub_RpGeometryForAllMaterials(
    void* geometry, RpMaterial* (*callback)(RpMaterial*, void*),
    void* data) {
    alignas(16) static char material[0x20];
    callback(reinterpret_cast<RpMaterial*>(material), data);
    return geometry;
}
RpMaterial* stub_RpMaterialSetTexture(RpMaterial* material, void*)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
RpMaterial* stub_RpMaterialSetTexture(RpMaterial* material, void*) {
    g_setTextureCount++;
    return material;
}
void stub_RenderOneNonRoad(void*) asm("_ZN9CRenderer16RenderOneNonRoadEP7CEntity");
void stub_RenderOneNonRoad(void*) { g_renderOneNonRoad++; }
void stub_SetGunFlashAlpha(void*, bool alpha)
    asm("_ZN4CPed16SetGunFlashAlphaEb");
void stub_SetGunFlashAlpha(void*, bool alpha) {
    g_gunFlash[alpha ? 1 : 0]++;
}
void stub_ResetGunFlashAlpha(void*) asm("_ZN4CPed18ResetGunFlashAlphaEv");
void stub_ResetGunFlashAlpha(void*) { g_gunFlash[2]++; }
int8 stub_GetWeaponSkill(void*) asm("_ZN4CPed14GetWeaponSkillEv");
int8 stub_GetWeaponSkill(void*) { return 1; }
alignas(16) static char g_weaponInfo[0x20];
void* stub_GetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* stub_GetWeaponInfo(int32, int8) { return g_weaponInfo; }

// --- Fake objects ----------------------------------------------
template <typename T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct FakeFrame {
    alignas(16) char bytes[0xD0];
    FakeFrame() { std::memset(bytes, 0, sizeof(bytes)); }
    RwFrame* get() { return reinterpret_cast<RwFrame*>(bytes); }
    RwMatrixTag& modelling() { return At<RwMatrixTag>(bytes, 0x20); }
    RwMatrixTag& ltm() { return At<RwMatrixTag>(bytes, 0x60); }
};
struct FakeClump {
    alignas(16) char bytes[0x100];
    FakeFrame frame;
    FakeClump() {
        std::memset(bytes, 0, sizeof(bytes));
        bytes[0] = 2; // clump type
        At<RwFrame*>(bytes, 0x8) = frame.get();
    }
    RpClump* get() { return reinterpret_cast<RpClump*>(bytes); }
};
struct FakeAtomic {
    alignas(16) char bytes[0x100];
    FakeFrame frame;
    FakeAtomic() {
        std::memset(bytes, 0, sizeof(bytes));
        bytes[0] = 1; // atomic type
        At<RwFrame*>(bytes, 0x8) = frame.get();
    }
    RpAtomic* get() { return reinterpret_cast<RpAtomic*>(bytes); }
    void setClump(FakeClump& clump) {
        At<RpClump*>(bytes, 0x58) = clump.get();
    }
};
struct FakeModelInfo {
    alignas(16) char bytes[0x80];
    alignas(16) char colModel[0x40];
    void* vtable[8];
    FakeModelInfo() {
        std::memset(bytes, 0, sizeof(bytes));
        std::memset(colModel, 0, sizeof(colModel));
        std::memset(vtable, 0, sizeof(vtable));
        At<void*>(bytes, 0) = vtable;
        At<void*>(bytes, 0x30) = colModel;
        At<uint8>(bytes, 0x26) = 255; // m_alpha
    }
    CBaseModelInfo* get() {
        return reinterpret_cast<CBaseModelInfo*>(bytes);
    }
};
static int g_modelType = 0;
static int FakeGetModelType(void*) { return g_modelType; }

struct FakeEntity {
    alignas(16) char bytes[0x80];
    void* vtable[24];
    FakeEntity() {
        std::memset(bytes, 0, sizeof(bytes));
        std::memset(vtable, 0, sizeof(vtable));
        At<void*>(bytes, 0) = vtable;
        vtable[20] = reinterpret_cast<void*>(&FakeSetupLighting);
        vtable[21] = reinterpret_cast<void*>(&FakeRemoveLighting);
    }
    static bool FakeSetupLighting(void*) {
        g_setupLighting++;
        return g_lightingResult;
    }
    static void FakeRemoveLighting(void*, bool reset) {
        g_removeLighting++;
        g_removeLightingArg = reset;
    }
    CEntity* get() { return reinterpret_cast<CEntity*>(bytes); }
    uint64& flags() { return At<uint64>(bytes, 0x28); }
};

static void ResetCounters() {
    g_renderCount = 0;
    g_modulate.clear();
    g_modulateOff = 0;
    g_states.clear();
    g_renderOneNonRoad = 0;
    g_clumpRenderCount = 0;
}

int main() {
    // PluginAttach: frame offset is not checked (quirk).
    g_registerResult[0] = 0x80;
    g_registerResult[1] = -1;
    g_registerResult[2] = 0x80;
    CHECK(VP::PluginAttach() == 1);
    CHECK(g_registerSizes[0] == 8 && g_registerIds[0] == 0x253F200);
    CHECK(g_registerSizes[1] == 8 && g_registerIds[1] == 0x253F202);
    CHECK(g_registerSizes[2] == 0x10 && g_registerIds[2] == 0x253F201);
    g_registerResult[0] = -1;
    CHECK(VP::PluginAttach() == 0);
    VP::ms_atomicPluginOffset = 0x80;
    VP::ms_framePluginOffset = 0xC8;
    VP::ms_clumpPluginOffset = 0x80;

    // Atomic plugin accessors; id/flags/userValue share +2.
    FakeAtomic atomic;
    VP::AtomicConstructor(atomic.get(), 0x80, 8);
    CHECK(VP::GetModelInfoIndex(atomic.get()) == -1);
    CHECK(VP::GetAtomicId(atomic.get()) == 0);
    CHECK(VP::GetModelInfo(atomic.get()) == nullptr);
    FakeModelInfo modelInfo;
    stub_modelInfoPtrs[7] = modelInfo.get();
    VP::SetModelInfoIndex(atomic.get(), 7);
    CHECK(VP::GetModelInfo(atomic.get()) == modelInfo.get());
    VP::SetAtomicId(atomic.get(), 0x1234);
    CHECK(VP::GetUserValue(atomic.get()) == 0x1234);
    VP::SetAtomicFlag(atomic.get(), 0x8000);
    CHECK(VP::GetAtomicId(atomic.get()) == 0x9234);
    VP::ClearAtomicFlag(atomic.get(), 0x1200);
    CHECK(VP::GetAtomicId(atomic.get()) == 0x8034);
    VP::SetUserValue(atomic.get(), 5);
    CHECK(VP::GetAtomicId(atomic.get()) == 5);
    FakeAtomic atomic2;
    VP::AtomicCopyConstructor(atomic2.get(), atomic.get(), 0x80, 8);
    CHECK(VP::GetModelInfoIndex(atomic2.get()) == 7);
    CHECK(VP::GetAtomicId(atomic2.get()) == 5);

    // Clump plugin: alpha overlaps the callback high half.
    FakeClump clump;
    VP::ClumpConstructor(clump.get(), 0x80, 0x10);
    CHECK(VP::GetClumpAlpha(clump.get()) == 0xFF);
    CHECK(At<uint32>(clump.bytes, 0x80) ==
          static_cast<uint32>(reinterpret_cast<uintptr_t>(
              &VP::DefaultVisibilityCB)));
    CHECK(At<uint32>(clump.bytes, 0x84) == 0xFF);
    VP::SetClumpAlpha(clump.get(), 128);
    CHECK(VP::GetClumpAlpha(clump.get()) == 128);
    CHECK(VP::DefaultVisibilityCB(clump.get()) == 1);
    At<void*>(clump.bytes, 0x80) =
        reinterpret_cast<void*>(&VP::DefaultVisibilityCB);
    CHECK(VP::IsClumpVisible(clump.get()) == 1);
    FakeClump clump2;
    VP::ClumpCopyConstructor(clump2.get(), clump.get(), 0x80, 0x10);
    CHECK(At<void*>(clump2.bytes, 0x80) ==
          reinterpret_cast<void*>(&VP::DefaultVisibilityCB));

    // Frame plugin + SetClumpModelInfo callback selection.
    VP::FrameConstructor(clump.frame.get(), 0xC8, 8);
    CHECK(VP::GetFrameHierarchyId(clump.frame.get()) == 0);
    VP::SetFrameHierarchyId(clump.frame.get(), 42);
    CHECK(VP::GetFrameHierarchyId(clump.frame.get()) == 42);
    modelInfo.vtable[5] = reinterpret_cast<void*>(&FakeGetModelType);
    g_modelType = 6;
    At<int32>(modelInfo.bytes, 0x6C) = 8;
    VP::SetClumpModelInfo(clump.get(),
                          reinterpret_cast<CClumpModelInfo*>(
                              modelInfo.get()));
    CHECK(VP::GetClumpModelInfo(clump.get()) ==
          reinterpret_cast<CClumpModelInfo*>(modelInfo.get()));
    CHECK(At<void*>(clump.bytes, 0x80) ==
          reinterpret_cast<void*>(&VP::VehicleVisibilityCB_BigVehicle));
    At<int32>(modelInfo.bytes, 0x6C) = 0;
    VP::SetClumpModelInfo(clump.get(),
                          reinterpret_cast<CClumpModelInfo*>(
                              modelInfo.get()));
    CHECK(At<void*>(clump.bytes, 0x80) ==
          reinterpret_cast<void*>(&VP::VehicleVisibilityCB));
    g_modelType = 1;
    VP::SetClumpModelInfo(clump.get(),
                          reinterpret_cast<CClumpModelInfo*>(
                              modelInfo.get()));
    CHECK(At<void*>(clump.bytes, 0x80) ==
          reinterpret_cast<void*>(&VP::VehicleVisibilityCB));

    // SetClumpForAllAtomicsFlag via stubbed RpClumpForAllAtomics.
    g_clumpAtomics = {atomic.get(), atomic2.get()};
    VP::SetAtomicId(atomic.get(), 0);
    VP::SetAtomicId(atomic2.get(), 0xFFFF);
    VP::SetClumpForAllAtomicsFlag(clump.get(), 0x40);
    CHECK(VP::GetAtomicId(atomic.get()) == 0x40);
    VP::ClearClumpForAllAtomicsFlag(clump.get(), 0x41);
    CHECK(VP::GetAtomicId(atomic.get()) == 0);
    CHECK(VP::GetAtomicId(atomic2.get()) == 0xFFBE);

    // Lists: initialise, sorted insert, descending render, full.
    VP::Initialise();
    CHECK(VP::m_alphaList.m_firstLink.item.dist == 0.0f);
    CHECK(VP::m_alphaList.m_lastLink.item.dist == 100000000.0f);
    CHECK(VP::m_alphaEntityList.m_pStore != nullptr);
    static std::vector<float> renderedDists;
    auto record = [](void*, float dist) { renderedDists.push_back(dist); };
    CHECK(VP::InsertObjectIntoSortedList(nullptr, 30.0f, record));
    CHECK(VP::InsertObjectIntoSortedList(nullptr, 10.0f, record));
    CHECK(VP::InsertObjectIntoSortedList(nullptr, 20.0f, record));
    VP::RenderOrderedList(VP::m_alphaEntityList);
    CHECK(renderedDists.size() == 3);
    CHECK(renderedDists[0] == 30.0f && renderedDists[1] == 20.0f &&
          renderedDists[2] == 10.0f);
    for (int i = 0; i < 20; i++)
        CHECK(VP::InsertAtomicIntoSortedList(atomic.get(), float(i)));
    CHECK(!VP::InsertAtomicIntoSortedList(atomic.get(), 1.0f));
    VP::InitAlphaAtomicList();
    CHECK(VP::InsertAtomicIntoSortedList(atomic.get(), 1.0f));
    VP::InitAlphaEntityList(); // clears entity/boat/underwater/last
    renderedDists.clear();
    VP::RenderOrderedList(VP::m_alphaEntityList);
    CHECK(renderedDists.empty());
    CHECK(VP::m_alphaList.m_firstLink.m_pNext !=
          &VP::m_alphaList.m_lastLink); // alpha list untouched

    // InsertEntityIntoSortedList routing.
    FakeEntity entity;
    At<int16>(entity.bytes, 0x32) = static_cast<int16>(MI_GRASSHOUSE);
    CHECK(VP::InsertEntityIntoSortedList(entity.get(), 5.0f));
    CHECK(VP::m_alphaReallyDrawLastList.m_firstLink.m_pNext->item.pObj ==
          entity.get());
    VP::InitAlphaEntityList();
    At<int16>(entity.bytes, 0x32) = 7;
    entity.flags() = uint64(1) << 20; // bUnderwater
    CHECK(VP::InsertEntityIntoSortedList(entity.get(), 5.0f));
    CHECK(VP::m_alphaUnderwaterEntityList.m_firstLink.m_pNext->item
              .pObj == entity.get());
    VP::InitAlphaEntityList();
    entity.flags() = 0;
    CHECK(VP::InsertEntityIntoSortedList(entity.get(), 5.0f));
    CHECK(VP::m_alphaEntityList.m_firstLink.m_pNext->item.pObj ==
          entity.get());
    VP::InitAlphaEntityList();

    // Camera + distances.
    alignas(16) static char camera[0x40];
    FakeFrame cameraFrame;
    std::memset(camera, 0, sizeof(camera));
    At<RwFrame*>(camera, 0x8) = cameraFrame.get();
    cameraFrame.modelling().pos = {0, 0, 0};
    At<float>(stub_TheCamera, 0xF4) = 1.0f;
    At<float>(stub_TheCamera, 0xF8) = 1.0f;
    At<int32>(stub_settings, 0x10) = 0;
    VP::SetRenderWareCamera(reinterpret_cast<RwCamera*>(camera));
    CHECK(VP::ms_pCameraPosn == &cameraFrame.modelling().pos);
    CHECK_FLOAT(VP::ms_cullCompsDist, 400.0f);
    CHECK_FLOAT(VP::ms_cullBigCompsDist, 2500.0f);
    CHECK_FLOAT(VP::ms_vehicleLod0RenderMultiPassDist, 4050.0f);
    CHECK_FLOAT(VP::ms_vehicleLod0Dist, 9800.0f);
    CHECK_FLOAT(VP::ms_vehicleLod1Dist, 45000.0f);
    CHECK_FLOAT(VP::ms_bigVehicleLod0Dist, 45000.0f);
    CHECK_FLOAT(VP::ms_pedLodDist, 4050.0f);
    CHECK_FLOAT(VP::ms_pedFadeDist, 5512.5f);
    At<int32>(stub_settings, 0x10) = 3;
    VP::SetRenderWareCamera(reinterpret_cast<RwCamera*>(camera));
    CHECK_FLOAT(VP::ms_pedLodDist, 7200.0f);
    CHECK_FLOAT(VP::ms_pedFadeDist, 9800.0f);
    RwV3d point = {3, 4, 0};
    CHECK_FLOAT(VP::GetDistanceSquaredFromCamera(&point), 25.0f);
    FakeFrame frame;
    frame.ltm().pos = {1, 2, 2};
    CHECK_FLOAT(VP::GetDistanceSquaredFromCamera(frame.get()), 9.0f);

    // GetDotProductWithCameraVector branches.
    RwMatrixTag matrix{};
    RwMatrixTag vehicle{};
    vehicle.right = {1, 0, 0};
    vehicle.up = {0, 1, 0};
    vehicle.at = {0, 0, 1};
    matrix.pos = {1, 0, 0};
    CHECK_FLOAT(VP::GetDotProductWithCameraVector(&matrix, &vehicle, 0),
                0.0f);
    CHECK_FLOAT(
        VP::GetDotProductWithCameraVector(&matrix, &vehicle, 0x04), -1.0f);
    CHECK_FLOAT(
        VP::GetDotProductWithCameraVector(&matrix, &vehicle, 0x08), 1.0f);
    matrix.pos = {0, 2, 0};
    CHECK_FLOAT(
        VP::GetDotProductWithCameraVector(&matrix, &vehicle, 0x10), 2.0f);
    matrix.pos = {1, 0, 2};
    CHECK_FLOAT(VP::GetDotProductWithCameraVector(&matrix, &vehicle,
                                                  0x8004),
                4.0f); // dot -1 dinegasi + 2.5*atDot(2)
    // 0x100: s4 = x*up.x + y*up.y - z*up.z; up=(0,0,1)
    vehicle.up = {0, 0, 1};
    matrix.pos = {-1, 0, 3}; // right dot -1 dinegasi jadi 1, s4 -3
    CHECK_FLOAT(VP::GetDotProductWithCameraVector(&matrix, &vehicle,
                                                  0x104),
                1.0f);
    vehicle.up = {0, 1, 0};

    // CalculateFadingAtomicAlpha.
    FakeModelInfo fadeInfo;
    At<float>(fadeInfo.bytes, 0x38) = 100.0f; // m_lodDistance
    At<float>(fadeInfo.colModel, 0x24) = 10.0f;
    stub_farClip = 1000.0f;
    stub_lowLodScale = 0.5f;
    FadeDistMult = 1.0f;
    FakeEntity fadeEntity;
    // lodDist=100, fadeDist=22, dist=100: (22/22)*0.8*255 = 204
    CHECK(VP::CalculateFadingAtomicAlpha(fadeInfo.get(),
                                         fadeEntity.get(), 100.0f) == 204);
    // dist far beyond: negative, no lower clamp
    CHECK(VP::CalculateFadingAtomicAlpha(fadeInfo.get(),
                                         fadeEntity.get(), 1000.0f) < 0);
    // BIG building halves lodDist: (50+22-50)/22*0.8*255 = 204
    fadeEntity.flags() = uint64(1) << 8;
    CHECK(VP::CalculateFadingAtomicAlpha(fadeInfo.get(),
                                         fadeEntity.get(), 50.0f) == 204);
    fadeEntity.flags() = 0;

    // Vehicle callbacks.
    atomic.setClump(clump);
    VP::SetClumpAlpha(clump.get(), 0xFF);
    VP::SetAtomicId(atomic.get(), 0);
    ResetCounters();
    gVehicleDistanceFromCamera = 100.0f; // < lod0 9800
    VP::RenderVehicleReallyLowDetailCB(atomic.get());
    CHECK(g_renderCount == 0);
    gVehicleDistanceFromCamera = 20000.0f;
    VP::RenderVehicleReallyLowDetailCB(atomic.get());
    CHECK(g_renderCount == 1);
    CHECK(VP::GetAtomicId(atomic.get()) & 0x2000);
    VP::SetClumpAlpha(clump.get(), 128);
    ResetCounters();
    VP::RenderVehicleReallyLowDetailCB(atomic.get());
    CHECK(g_modulate.size() == 1);
    CHECK_FLOAT(g_modulate[0], 128.0f / 255.0f);
    CHECK(g_modulateOff == 1);
    // Hi detail: inside lod0 renders, beyond returns.
    VP::SetClumpAlpha(clump.get(), 0xFF);
    gVehicleDistanceFromCamera = 100.0f;
    ResetCounters();
    VP::RenderVehicleHiDetailCB(atomic.get());
    CHECK(g_renderCount == 1);
    CHECK(!(VP::GetAtomicId(atomic.get()) & 0x2000)); // multipass clear
    gVehicleDistanceFromCamera = 20000.0f;
    VP::RenderVehicleHiDetailCB(atomic.get());
    CHECK(g_renderCount == 1);
    // Hi detail alpha inserts into alpha list.
    VP::InitAlphaAtomicList();
    gVehicleDistanceFromCamera = 100.0f;
    VP::SetAtomicId(atomic.get(), 0x04);
    atomic.frame.ltm().pos = {1, 0, 0};
    clump.frame.ltm().right = {1, 0, 0};
    clump.frame.ltm().up = {0, 1, 0};
    clump.frame.ltm().at = {0, 0, 1};
    clump.frame.ltm().pos = {0, 0, 0};
    ResetCounters();
    VP::RenderVehicleHiDetailAlphaCB(atomic.get());
    CHECK(g_renderCount == 0);
    CHECK(VP::m_alphaList.m_firstLink.m_pNext->item.pObj == atomic.get());
    CHECK_FLOAT(VP::m_alphaList.m_firstLink.m_pNext->item.dist, 99.0f);
    VP::InitAlphaAtomicList();
    // Boat alpha: flag 0x40 inserts, without renders.
    VP::SetAtomicId(atomic.get(), 0x40);
    VP::RenderVehicleHiDetailAlphaCB_Boat(atomic.get());
    CHECK(g_renderCount == 0);
    CHECK(VP::m_alphaBoatAtomicList.m_firstLink.m_pNext->item.pObj ==
          atomic.get());
    VP::InitAlphaEntityList();
    VP::SetAtomicId(atomic.get(), 0);
    VP::RenderVehicleHiDetailAlphaCB_Boat(atomic.get());
    CHECK(g_renderCount == 1);

    // Ped/weapon/player callbacks.
    clump.frame.ltm().pos = {1, 0, 0};
    ResetCounters();
    VP::RenderPedCB(atomic.get());
    CHECK(g_renderCount == 1);
    clump.frame.ltm().pos = {1000, 0, 0};
    VP::RenderPedCB(atomic.get());
    CHECK(g_renderCount == 1);
    clump.frame.ltm().pos = {1, 0, 0};
    At<float>(modelInfo.bytes, 0x38) = 100.0f;
    VP::SetClumpModelInfo(clump.get(),
                          reinterpret_cast<CClumpModelInfo*>(
                              modelInfo.get()));
    g_modelType = 1;
    VP::RenderWeaponCB(atomic.get());
    CHECK(g_renderCount == 2);
    At<void*>(stub_Players, 0x1C8) = reinterpret_cast<void*>(0x1234);
    g_setTextureCount = 0;
    VP::RenderPlayerCB(atomic.get());
    CHECK(g_setTextureCount == 1);
    CHECK(g_renderCount == 3);
    // SetAlphaCB writes the colour alpha byte.
    alignas(16) char material[0x20] = {};
    SetAlphaCB(reinterpret_cast<RpMaterial*>(material),
               reinterpret_cast<void*>(intptr_t(77)));
    CHECK(static_cast<uint8>(material[0xB]) == 77);

    // RenderObjNormalAtomic culling.
    atomic.frame.ltm().pos = {0, 0, -20};
    atomic.frame.ltm().up = {0, 0, 1};
    ResetCounters();
    VP::RenderObjNormalAtomic(atomic.get());
    CHECK(g_renderCount == 0); // dot -20 < 20 * -0.3
    atomic.frame.ltm().pos = {0, 0, 20};
    VP::RenderObjNormalAtomic(atomic.get());
    CHECK(g_renderCount == 1);

    // Visibility frustum callbacks.
    g_frustumResult = 0;
    At<RwSphere>(modelInfo.colModel, 0x18) = {{0, 0, 0}, 5.0f};
    CHECK(VP::FrustumSphereCB(clump.get()) == 0);
    g_frustumResult = 2;
    CHECK(VP::FrustumSphereCB(clump.get()) == 1);
    CHECK(VP::VehicleVisibilityCB_BigVehicle(clump.get()) == 1);
    clump.frame.ltm().pos = {1000, 0, 0}; // beyond lod1
    CHECK(VP::VehicleVisibilityCB(clump.get()) == 0);
    clump.frame.ltm().pos = {1, 0, 0};
    CHECK(VP::VehicleVisibilityCB(clump.get()) == 1);
    atomic.bytes[0x78] = 0x2;
    g_resyncCount = 0;
    CHECK(VP::IsAtomicVisible(atomic.get()) == 1);
    CHECK(g_resyncCount == 1);

    // SetupVehicleVariables.
    clump.frame.ltm().pos = {3, 4, 0};
    clump.frame.modelling().pos = {0, 0, -10};
    gVehicleDistanceFromCamera = -1.0f;
    VP::SetupVehicleVariables(clump.get());
    CHECK_FLOAT(gVehicleDistanceFromCamera, 25.0f);
    clump.bytes[0] = 1;
    gVehicleDistanceFromCamera = -1.0f;
    VP::SetupVehicleVariables(clump.get());
    CHECK_FLOAT(gVehicleDistanceFromCamera, -1.0f);
    clump.bytes[0] = 2;

    // RenderEntity: non-fade goes to RenderOneNonRoad.
    FakeEntity renderEntity;
    At<void*>(renderEntity.bytes, 0x20) = clump.get();
    At<int16>(renderEntity.bytes, 0x32) = 7;
    stub_currArea = 0;
    At<uint32>(modelInfo.bytes, 0x2C) = 0;
    ResetCounters();
    VP::RenderEntity(renderEntity.get(), 10.0f);
    CHECK(g_renderOneNonRoad == 1);
    CHECK(g_states.size() == 1 && g_states[0].first == 30 &&
          g_states[0].second == 100);
    stub_currArea = 5;
    ResetCounters();
    VP::RenderEntity(renderEntity.get(), 10.0f);
    CHECK(g_states[0].second == 0);
    stub_currArea = 0;
    // Fade path, clump object.
    renderEntity.flags() = uint64(1) << 15;
    At<float>(modelInfo.bytes, 0x38) = 100.0f;
    g_clumpAtomics = {atomic.get()};
    atomic.bytes[2] = 4; // flags+2 bit2 gate RenderAtomicWithAlphaCB (0x6FA144)
    ResetCounters();
    g_setupLighting = g_removeLighting = 0;
    VP::RenderEntity(renderEntity.get(), 100.0f);
    CHECK(g_setupLighting == 1 && g_removeLighting == 1);
    CHECK(g_removeLightingArg == true);
    CHECK(g_renderCount == 1);
    CHECK(g_modulate.size() == 1);
    CHECK(!(renderEntity.flags() & (uint64(1) << 13)));
    atomic.bytes[2] = 0;
    // No RwObject: nothing happens.
    At<void*>(renderEntity.bytes, 0x20) = nullptr;
    ResetCounters();
    VP::RenderEntity(renderEntity.get(), 10.0f);
    CHECK(g_renderOneNonRoad == 0 && g_states.empty());

    // RenderFadingEntities quality 3 renders entity list twice.
    At<int32>(stub_settings, 0x10) = 3;
    renderedDists.clear();
    VP::InsertObjectIntoSortedList(nullptr, 1.0f, record);
    g_skipBlend = g_skipNonblend = -1;
    VP::RenderFadingEntities();
    CHECK(renderedDists.size() == 2);
    CHECK(g_skipBlend == 0 && g_skipNonblend == 0);
    VP::InitAlphaEntityList();
    At<int32>(stub_settings, 0x10) = 0;

    // RenderWeaponPedsForPC.
    alignas(16) static char ped[0x900];
    std::memset(ped, 0, sizeof(ped));
    static void* pedVtable[24];
    std::memset(pedVtable, 0, sizeof(pedVtable));
    pedVtable[20] = reinterpret_cast<void*>(
        +[](void*) { g_gunFlash[3]++; });
    At<void*>(ped, 0) = pedVtable;
    FakeClump weaponClump;
    At<void*>(ped, 0x650) = weaponClump.get();
    At<void*>(ped, 0x20) = clump.get();
    At<int32>(ped, 0x730) = 30; // weapon type, slot 0
    ped[0x8DC] = 0;
    for (int i = 0; i < 64; i++)
        g_matrixArray[i].pos = {float(i), 0, 0};
    std::memset(g_weaponInfo, 0, sizeof(g_weaponInfo));
    VP::AddWeaponPedForPC(reinterpret_cast<CPed*>(ped));
    ResetCounters();
    std::memset(g_gunFlash, 0, sizeof(g_gunFlash));
    VP::RenderWeaponPedsForPC();
    CHECK(g_gunFlash[3] == 1); // vtable slot 20
    CHECK(g_gunFlash[0] == 1 && g_gunFlash[2] == 1);
    CHECK(g_clumpRenderCount == 1);
    CHECK_FLOAT(weaponClump.frame.modelling().pos.x, 24.0f);
    // Dual-wield bit: second pass with bone 34.
    g_weaponInfo[0x19] = 0x8;
    ResetCounters();
    std::memset(g_gunFlash, 0, sizeof(g_gunFlash));
    VP::RenderWeaponPedsForPC();
    CHECK(g_clumpRenderCount == 2);
    CHECK(g_gunFlash[1] == 1);
    CHECK_FLOAT(weaponClump.frame.modelling().pos.x, 34.0f);
    VP::ResetWeaponPedsForPC();
    CHECK(VP::ms_weaponPedsForPC.m_firstLink.m_pNext ==
          &VP::ms_weaponPedsForPC.m_lastLink);

    // Shutdown frees and nulls every store.
    VP::Shutdown();
    CHECK(VP::m_alphaList.m_pStore == nullptr);
    CHECK(VP::m_alphaEntityList.m_pStore == nullptr);
    CHECK(VP::ms_weaponPedsForPC.m_pStore == nullptr);

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
