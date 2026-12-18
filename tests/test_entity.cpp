// Host tests for CEntity (source/game/Core/Entity.cpp).
// External dependencies not linked here are stubbed below with
// their original mangled names; recording stubs let the tests
// assert on calls the original makes. Run at -O2 as well as -O0.
#include "../source/game/Core/Entity.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Animation/RpAnimBlend.h"
#include "../source/game/Core/Clock.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/ModelInfo/BaseModelInfo.h"
#include "../source/game/ModelInfo/ClumpModelInfo.h"

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- Minimal redeclarations matching ModelInfo.h / Entity.cpp ---
class C2dEffect {
public:
    CVector m_posn;
    uint8 m_type;
    char m_pad0D[3];
    uint8 attr[0x30];
};
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};
CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];

// --- Recording state ---
static int g_coronaCalls = 0;
static uint8 g_coronaR = 0, g_coronaA = 0;
static int g_addLightCalls = 0;
static uint8 g_addLightType = 0;
static float g_addLightRange = 0;
static int g_shadowCalls = 0;
static int g_poleShadowCalls = 0;
static int g_streakCalls = 0;
static int g_trafficDisplayCalls = 0;
static int g_pickupCalls = 0;
static int g_glassCalls = 0;
static int g_tagAddCalls = 0;
static int g_streamAddCalls = 0, g_streamRemoveCalls = 0;
static int g_worldRemoveCalls = 0;
static bool g_sphereVisible = true;
static bool g_riots = false;
static bool g_bridgeFlashing = false;
static bool g_hasEmptySlot = true;
static int g_entryExitAddCalls = 0;
static int g_escalatorAddCalls = 0;
static int g_fxCreateCalls = 0, g_fxDestroyCalls = 0;
static int g_brainRequestCalls = 0, g_brainReleaseCalls = 0;
static float g_generateBrightness = 0.8f;
static float g_lightColoursArg = -1.0f;
static int g_activateCalls = 0, g_deactivateCalls = 0;
static int g_removeLightsCalls = 0;
static int g_animUpdateCalls = 0;
static float g_animUpdateStep = 0;
static bool g_animUpdateFlag = false;
static int g_hanimCalls = 0;
static int g_clumpRenderCalls = 0;
static int g_atomicRenderCalls = 0;
static int g_roadsignRenderCalls = 0;
static int g_get2dCalls = 0;
static int32 g_get2dIdx[16] = {};
static int g_get2dMutateCount = -1; // >=0: set on first call
static void* g_roadsignLastAtomic = nullptr;
static const void* g_roadsignCamPtr = nullptr;
static float g_roadsignCamVal[3] = {};
static int g_materialAlphaCalls = 0;
static void* g_skin = nullptr;
static CAnimBlendAssociation* g_firstAssoc = nullptr;

// --- Fake model info ---
struct FakeModel : CAtomicModelInfo {
    RwObject* instance = nullptr;
    uint8 modelType = 1;
    C2dEffect* effects = nullptr;
    RwObject* CreateInstance() override { return instance; }
    RwObject* CreateInstance(RwMatrixTag*) override { return instance; }
    uint8 GetModelType() override { return modelType; }
};
static FakeModel g_model;
static CColModel g_col;

// CBaseModelInfo / CAtomicModelInfo bodies not linked here.
CBaseModelInfo::CBaseModelInfo() : m_numRefs(0), m_txdIndex(-1) {}
CAtomicModelInfo* CBaseModelInfo::AsAtomicModelInfoPtr() { return nullptr; }
CDamageAtomicModelInfo* CBaseModelInfo::AsDamageAtomicModelInfoPtr() {
    return nullptr;
}
CLodAtomicModelInfo* CBaseModelInfo::AsLodAtomicModelInfoPtr() {
    return nullptr;
}
CTimeInfo* CBaseModelInfo::GetTimeInfo() { return nullptr; }
void CBaseModelInfo::Init() {}
void CBaseModelInfo::Shutdown() {}
void CBaseModelInfo::SetAnimFile(const char*) {}
void CBaseModelInfo::ConvertAnimFileIndex() {}
u_native CBaseModelInfo::GetAnimFileIndex() {
    return static_cast<u_native>(-1);
}
void CBaseModelInfo::AddRef() { ++m_numRefs; }
void CBaseModelInfo::RemoveRef() { --m_numRefs; }
C2dEffect* CBaseModelInfo::Get2dEffect(int32 index) {
    if (g_get2dCalls < 16) g_get2dIdx[g_get2dCalls] = index;
    ++g_get2dCalls;
    if (g_get2dMutateCount >= 0 && g_get2dCalls == 1)
        m_num2dEffects = static_cast<uint8>(g_get2dMutateCount);
    return &static_cast<FakeModel*>(this)->effects[index];
}
CAtomicModelInfo* CAtomicModelInfo::AsAtomicModelInfoPtr() { return this; }
void CAtomicModelInfo::Init() {}
void CAtomicModelInfo::DeleteRwObject() {}
int32 CAtomicModelInfo::GetRwModelType() { return 1; }
bool CDamageAtomicModelInfo::m_bCreateDamagedVersion = false;
CBoundingBox::CBoundingBox() {}
CColModel::CColModel() {}
CColModel::~CColModel() {}
uint8 CAtomicModelInfo::GetModelType() { return 1; }
RwObject* CAtomicModelInfo::CreateInstance() { return nullptr; }
RwObject* CAtomicModelInfo::CreateInstance(RwMatrixTag*) { return nullptr; }
void CAtomicModelInfo::SetAtomic(RpAtomic*) {}
extern "C" void stub_quaternion_get(const void*, void*)
    asm("_ZNK11CQuaternion3GetEP11RwMatrixTag");
extern "C" void stub_quaternion_get(const void*, void*) {}

// --- Globals ---
alignas(16) static char g_cameraStorage[0xC80];
extern "C" alignas(16) char TheCameraStorage[0xC80] asm("TheCamera") = {};
static char* Camera() { return TheCameraStorage; }

uint16 MI_COLLECTABLE1 = 900, MI_MONEY = 901, MI_CARMINE = 902,
       MI_NAUTICALMINE = 903, MI_BRIEFCASE = 904, MI_BEACHBALL = 905,
       MI_MAGNOCRANE_HOOK = 906, MI_WRECKING_BALL = 907,
       MI_CRANE_MAGNET = 908, MI_MINI_MAGNET = 909, MI_CRANE_HARNESS = 910,
       MI_WINDSOCK = 911, MI_FLARE = 912, MI_JELLYFISH = 913,
       MI_JELLYFISH01 = 914, MI_TRAFFICLIGHTS = 915,
       MI_TRAFFICLIGHTS_VERTICAL = 916, MI_TRAFFICLIGHTS_3 = 917,
       MI_TRAFFICLIGHTS_4 = 918, MI_TRAFFICLIGHTS_5 = 919,
       MI_TRAFFICLIGHTS_GAY = 920, MI_TRAFFICLIGHTS_MIAMI = 921,
       MI_TRAFFICLIGHTS_TWOVERTICAL = 922, MI_TRAFFICLIGHTS_VEGAS = 923,
       MI_SINGLESTREETLIGHTS1 = 924, MI_SINGLESTREETLIGHTS2 = 925,
       MI_SINGLESTREETLIGHTS3 = 926, MI_DOUBLESTREETLIGHTS = 927;
void* gpCoronaTexture = reinterpret_cast<void*>(0x1000);
void* gpShadowPedTex = reinterpret_cast<void*>(0x1001);
void* gpShadowExplosionTex = reinterpret_cast<void*>(0x1002);
int32 gBuildings = 0;
int32 numBBfailed = 0;
float WindTabel[16] = {};
float BannerWindTabel[32] = {};
bool deletingEscalator = false;

uint32 CTimer::m_snTimeInMilliseconds = 0;
float CTimer::ms_fTimeStep = 1.0f;
float CTimer::ms_fTimeStepNonClipped = 2.0f;
uint32 CTimer::m_FrameCounter = 0;
bool CTimer::m_UserPause = false;
bool CTimer::m_CodePause = false;
uint8 CClock::ms_nGameClockDays = 1;
uint8 CClock::ms_nGameClockHours = 0;
uint8 CClock::ms_nGameClockMinutes = 0;
uint16 CClock::ms_nGameClockSeconds = 0;

// Static storage declared in Entity.cpp's external classes,
// provided via asm labels. Array symbols are defined as arrays
// (not pointers), matching the original declarations.
extern "C" {
char g_sectors[120 * 120 * 16] asm("_ZN6CWorld11ms_aSectorsE") = {};
char g_repeatSectors[256 * 0x18] asm("_ZN6CWorld17ms_aRepeatSectorsE") = {};
void* g_lodLists[30 * 30] asm("_ZN6CWorld15ms_aLodPtrListsE") = {};
void* movingAsm asm("_ZN6CWorld23ms_listMovingEntityPtrsE") = nullptr;
char g_coronas[64 * 0x50] asm("_ZN8CCoronas8aCoronasE") = {};
char g_escalators[32 * 0x208] asm("_ZN11CEscalators6aArrayE") = {};
char g_occluders[8 * 0xAC] asm("_ZN10COcclusion16aActiveOccludersE") = {};
int32 numOccludersAsm asm("_ZN10COcclusion18NumActiveOccludersE") = 0;
char g_colours[0x100] asm("_ZN10CTimeCycle16m_CurrentColoursE") = {};
CVector g_sunVectors[8] asm("_ZN10CTimeCycle13m_VectorToSunE") = {};
int32 storedAsm asm("_ZN10CTimeCycle20m_CurrentStoredValueE") = 0;
float fovAsm asm("_ZN5CDraw7ms_fFOVE") = 70.0f;
float wetAsm asm("_ZN8CWeather8WetRoadsE") = 0;
float rainAsm asm("_ZN8CWeather4RainE") = 0;
float windAsm asm("_ZN8CWeather4WindE") = 0;
CVector windDirAsm asm("_ZN8CWeather7WindDirE") = CVector(1, 0, 0);
float sunGlareAsm asm("_ZN8CWeather8SunGlareE") = -1;
float treeAsm asm("_ZN7CObject18fDistToNearestTreeE") = 1e9f;
void* emptyRefsAsm asm("_ZN11CReferences10pEmptyListE") = nullptr;
void* pedPoolAsm asm("_ZN6CPools11ms_pPedPoolE") = nullptr;
void* vehiclePoolAsm asm("_ZN6CPools15ms_pVehiclePoolE") = nullptr;
void* objectPoolAsm asm("_ZN6CPools14ms_pObjectPoolE") = nullptr;
void* entryPoolAsm asm("_ZN17CEntryExitManager17mp_poolEntryExitsE") = nullptr;
char g_scriptsForBrains[0x40] asm("_ZN11CTheScripts16ScriptsForBrainsE") = {};
char g_fxStorage[0x40] asm("g_fx") = {};
} // extern "C"
static CColModel g_specialCol[4] = {};
extern "C" CColModel specialColAsm[4] asm("_ZN8CVehicle18m_aSpecialColModelE");
extern "C" CColModel specialColAsm[4] = {};

struct RsGlobalType {
    char pad[8];
    int32 width;
    int32 height;
};
RsGlobalType RsGlobal = {{}, 1000, 1000};

// --- Function stubs (asm labels) ---
#define STUB(name, mangled) \
    extern "C" void name() asm(mangled); \
    extern "C" void name()

STUB(stub_tag_add, "_ZN11CTagManager6AddTagEP7CEntity") { ++g_tagAddCalls; }
STUB(stub_tag_reset, "_ZN11CTagManager10ResetAlphaEP7CEntity") {}
STUB(stub_tag_render, "_ZN11CTagManager14RenderTagForPCEP8RpAtomic") {}
STUB(stub_traffic_display, "_ZN14CTrafficLights18DisplayActualLightEP7CEntity") {
    ++g_trafficDisplayCalls;
}
STUB(stub_glass, "_ZN6CGlass31AskForObjectToBeRenderedInGlassEP7CEntity") {
    ++g_glassCalls;
}
STUB(stub_pickup_collect, "_ZN8CPickups20DoCollectableEffectsEP7CEntity") {
    ++g_pickupCalls;
}
STUB(stub_pickup_money, "_ZN8CPickups14DoMoneyEffectsEP7CEntity") {
    ++g_pickupCalls;
}
STUB(stub_pickup_mine, "_ZN8CPickups13DoMineEffectsEP7CEntity") {
    ++g_pickupCalls;
}
STUB(stub_pickup, "_ZN8CPickups15DoPickUpEffectsEP7CEntity") {
    ++g_pickupCalls;
}
STUB(stub_world_remove, "_ZN6CWorld6RemoveEP7CEntity") {
    ++g_worldRemoveCalls;
}
STUB(stub_activate, "_Z19ActivateDirectionalv") { ++g_activateCalls; }
STUB(stub_deactivate, "_Z21DeActivateDirectionalv") { ++g_deactivateCalls; }
STUB(stub_ambient, "_Z17SetAmbientColoursv") {}
STUB(stub_remove_lights, "_ZN12CPointLights27RemoveLightsAffectingObjectEv") {
    ++g_removeLightsCalls;
}
STUB(stub_clump_render, "_Z13RpClumpRenderP7RpClump") { ++g_clumpRenderCalls; }
STUB(stub_clump_destroy, "_Z14RpClumpDestroyP7RpClump") {}
STUB(stub_atomic_destroy, "_Z15RpAtomicDestroyP8RpAtomic") {}
STUB(stub_frame_destroy, "_Z14RwFrameDestroyP7RwFrame") {}
STUB(stub_frame_identity, "_Z18RwFrameSetIdentityP7RwFrame") {}
STUB(stub_frame_update, "_Z20RwFrameUpdateObjectsP7RwFrame") {}
STUB(stub_hanim, "_Z30RpHAnimHierarchyUpdateMatricesP16RpHAnimHierarchy") {
    ++g_hanimCalls;
}
STUB(stub_skin_cb, "_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv") {}
STUB(stub_uv_cb, "_Z22MaterialUpdateUVAnimCBP10RpMaterialPv") {}
STUB(stub_wind_mod, "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_") {}
STUB(stub_fx_create, "_ZN4Fx_c14CreateEntityFxEP7CEntityPcP5RwV3dP11RwMatrixTag") {
    ++g_fxCreateCalls;
}
STUB(stub_fx_destroy, "_ZN4Fx_c15DestroyEntityFxEP7CEntity") {
    ++g_fxDestroyCalls;
}
STUB(stub_brain_req,
     "_ZN17CScriptsForBrains39RequestAttractorScriptBrainWithThisNameEPKc") {
    ++g_brainRequestCalls;
}
STUB(stub_brain_rel,
     "_ZN17CScriptsForBrains52MarkAttractorScriptBrainWithThisNameAsNoLongerNeededEPKc") {
    ++g_brainReleaseCalls;
}
STUB(stub_entry_delete, "_ZN17CEntryExitManager9DeleteOneEi") {}
STUB(stub_escalator_add,
     "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity") {
    ++g_escalatorAddCalls;
}
STUB(stub_shadow_pole, "_ZN8CShadows18StoreShadowForPoleEP7CEntityfffffj") {
    ++g_poleShadowCalls;
}
STUB(stub_streak, "_ZN18CMotionBlurStreaks14RegisterStreakEmhhhh7CVectorS0_") {
    ++g_streakCalls;
}
extern "C" void stub_roadsign_render(void* atomic,
                                     const float* cameraPos)
    asm("_ZN18CCustomRoadsignMgr20RenderRoadsignAtomicEP8RpAtomicRK7CVector");
extern "C" void stub_roadsign_render(void* atomic,
                                     const float* cameraPos) {
    ++g_roadsignRenderCalls;
    g_roadsignLastAtomic = atomic;
    g_roadsignCamPtr = cameraPos;
    g_roadsignCamVal[0] = cameraPos[0];
    g_roadsignCamVal[1] = cameraPos[1];
    g_roadsignCamVal[2] = cameraPos[2];
}
STUB(stub_physical_moving, "_ZN9CPhysical15AddToMovingListEv") {}
STUB(stub_stream_remove, "_ZN10CStreaming12RemoveEntityEP5CLinkIP7CEntityE") {
    ++g_streamRemoveCalls;
}
STUB(stub_stream_render, "_ZN10CStreaming12RenderEntityEP5CLinkIP7CEntityE") {}
STUB(stub_assoc_set, "_ZN21CAnimBlendAssociation14SetCurrentTimeEf") {}

// Stubs needing arguments/returns, declared with real types via
// asm labels on C++ functions.
extern "C" bool stub_is_tag(const void*) asm("_ZN11CTagManager5IsTagEPK7CEntity");
extern "C" bool stub_is_tag(const void*) { return false; }
extern "C" bool stub_is_traffic(int32) asm("_ZN14CTrafficLights16IsMITrafficLightEi");
extern "C" bool stub_is_traffic(int32) { return false; }
extern "C" bool stub_riots_ret() asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
extern "C" bool stub_riots_ret() { return g_riots; }
extern "C" bool stub_bridge_ret() asm("_ZN7CBridge22ShouldLightsBeFlashingEv");
extern "C" bool stub_bridge_ret() { return g_bridgeFlashing; }
extern "C" void* stub_stream_add(void*) asm("_ZN10CStreaming9AddEntityEP7CEntity");
static char g_streamLink[0x20] = {};
extern "C" void* stub_stream_add(void*) {
    ++g_streamAddCalls;
    return g_streamLink;
}
extern "C" void* stub_first_atomic(void*) asm("_Z14GetFirstAtomicP7RpClump");
extern "C" void* stub_first_atomic(void* clump) {
    return At<void*>(clump, 0x10); // test-only slot
}
extern "C" void* stub_skin(void*) asm("RpSkinGeometryGetSkin");
extern "C" void* stub_skin(void*) { return g_skin; }
extern "C" void* stub_hierarchy(void*) asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
static char g_hierarchy[0x40] = {};
extern "C" void* stub_hierarchy(void*) { return g_hierarchy; }
extern "C" void* stub_first_assoc(void*)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump");
extern "C" void* stub_first_assoc(void*) { return g_firstAssoc; }
extern "C" void stub_anim_update(void*, float step, bool flag)
    asm("_Z32RpAnimBlendClumpUpdateAnimationsP7RpClumpfb");
extern "C" void stub_anim_update(void*, float step, bool flag) {
    ++g_animUpdateCalls;
    g_animUpdateStep = step;
    g_animUpdateFlag = flag;
}
extern "C" bool stub_sphere_visible(const void*, const CVector&, float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
extern "C" bool stub_sphere_visible(const void*, const CVector&, float) {
    return g_sphereVisible;
}
extern "C" bool stub_cbpc(void*)
    asm("_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic");
extern "C" bool stub_cbpc(void*) { return false; }
extern "C" int32 stub_matfx(void*) asm("_Z25RpMatFXAtomicQueryEffectsP8RpAtomic");
extern "C" int32 stub_matfx(void*) { return 0; }
extern "C" void* stub_for_all_atomics(void* clump,
                                      void* (*cb)(void*, void*), void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
extern "C" void* stub_for_all_atomics(void* clump,
                                      void* (*cb)(void*, void*), void* data) {
    if (void* atomic = At<void*>(clump, 0x10))
        cb(atomic, data);
    return clump;
}
extern "C" void* stub_for_all_materials(void* geo,
                                        void* (*cb)(void*, void*), void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
static char g_material[0x20] = {};
extern "C" void* stub_for_all_materials(void* geo,
                                        void* (*cb)(void*, void*), void* data) {
    ++g_materialAlphaCalls;
    cb(g_material, data);
    return geo;
}
extern "C" void* stub_atomic_set_frame(void* atomic, void*)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
extern "C" void* stub_atomic_set_frame(void* atomic, void*) { return atomic; }
extern "C" void* stub_frame_rotate(void* frame, const void*, float, int32)
    asm("_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType");
extern "C" void* stub_frame_rotate(void* frame, const void*, float, int32) {
    return frame;
}
extern "C" void* stub_frame_translate(void* frame, const void*, int32)
    asm("_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType");
extern "C" void* stub_frame_translate(void* frame, const void*, int32) {
    return frame;
}
extern "C" int32 stub_render_state_get(int32, void** value)
    asm("_Z16RwRenderStateGet13RwRenderStatePv");
extern "C" int32 stub_render_state_get(int32, void** value) {
    *value = reinterpret_cast<void*>(0x1234);
    return 1;
}
extern "C" int32 stub_render_state_set(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
extern "C" int32 stub_render_state_set(int32, void*) { return 1; }
extern "C" void stub_corona(uint64, void*, uint8 r, uint8, uint8, uint8 a,
                            const CVector&, float, float, void*, uint8, uint8,
                            uint8, uint8, float, bool, float, bool, float,
                            bool, bool)
    asm("_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb");
extern "C" void stub_corona(uint64, void*, uint8 r, uint8, uint8, uint8 a,
                            const CVector&, float, float, void*, uint8, uint8,
                            uint8, uint8, float, bool, float, bool, float,
                            bool, bool) {
    ++g_coronaCalls;
    g_coronaR = r;
    g_coronaA = a;
}
extern "C" void stub_add_light(uint8 type, CVector, CVector, float range,
                               float, float, float, uint8, bool, void*)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
extern "C" void stub_add_light(uint8 type, CVector, CVector, float range,
                               float, float, float, uint8, bool, void*) {
    ++g_addLightCalls;
    g_addLightType = type;
    g_addLightRange = range;
}
extern "C" void stub_shadow(uint8, void*, CVector*, float, float, float,
                            float, int16, uint8, uint8, uint8, float, bool,
                            float, void*, bool)
    asm("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb");
extern "C" void stub_shadow(uint8, void*, CVector*, float, float, float,
                            float, int16, uint8, uint8, uint8, float, bool,
                            float, void*, bool) {
    ++g_shadowCalls;
}
extern "C" float stub_generate(const CVector*, float*, void*)
    asm("_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity");
extern "C" float stub_generate(const CVector*, float*, void*) {
    return g_generateBrightness;
}
extern "C" void stub_light_colours(float value)
    asm("_Z36SetLightColoursForPedsCarsAndObjectsf");
extern "C" void stub_light_colours(float value) { g_lightColoursArg = value; }
extern "C" bool stub_water(float, float, float, float*, float*, float*)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
extern "C" bool stub_water(float, float, float, float* level, float*, float*) {
    *level = 0.0f;
    return true;
}
extern "C" int32 stub_entry_add(float, float, float, float, float, float,
                                float, float, float, float, float, int32,
                                int32, int32, int32, int32, int32, const char*)
    asm("_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc");
extern "C" int32 stub_entry_add(float, float, float, float, float, float,
                                float, float, float, float, float, int32,
                                int32, int32, int32, int32, int32,
                                const char*) {
    ++g_entryExitAddCalls;
    return -1;
}
extern "C" int32 stub_entry_find(const CVector2D&, float, int32)
    asm("_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi");
extern "C" int32 stub_entry_find(const CVector2D&, float, int32) { return -1; }
extern "C" void* stub_roadsign_create(float, float, int32, char*, char*, char*,
                                      char*, int32, uint16)
    asm("_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_it");
static char g_roadsignAtomic[0xC0] = {};
extern "C" void* stub_roadsign_create(float, float, int32, char*, char*, char*,
                                      char*, int32, uint16) {
    return g_roadsignAtomic;
}
struct CRoadsignAttrFlags {
    uint16 value;
};
extern "C" int32 stub_rs_lines(CRoadsignAttrFlags)
    asm("_ZN9C2dEffect29Roadsign_GetNumLinesFromFlagsE18CRoadsignAttrFlags");
extern "C" int32 stub_rs_lines(CRoadsignAttrFlags) { return 1; }
extern "C" int32 stub_rs_letters(CRoadsignAttrFlags)
    asm("_ZN9C2dEffect31Roadsign_GetNumLettersFromFlagsE18CRoadsignAttrFlags");
extern "C" int32 stub_rs_letters(CRoadsignAttrFlags) { return 4; }
extern "C" int32 stub_rs_palette(CRoadsignAttrFlags)
    asm("_ZN9C2dEffect30Roadsign_GetPaletteIDFromFlagsE18CRoadsignAttrFlags");
extern "C" int32 stub_rs_palette(CRoadsignAttrFlags) { return 0; }
extern "C" void* stub_attractor_mgr() asm("_Z22GetPedAttractorManagerv");
static char g_attractorMgr[0x40] = {};
extern "C" void* stub_attractor_mgr() { return g_attractorMgr; }
extern "C" bool stub_has_empty(const void*, const void*, const void*)
    asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity");
extern "C" bool stub_has_empty(const void*, const void*, const void*) {
    return g_hasEmptySlot;
}

// Transform helpers: real math for the simple transform / matrix.
void TransformPoint(RwV3d& out, const CSimpleTransform& transform,
                    const RwV3d& in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    out.x = transform.m_translate.x + c * in.x - s * in.y;
    out.y = transform.m_translate.y + s * in.x + c * in.y;
    out.z = transform.m_translate.z + in.z;
}
void TransformVectors(RwV3d* out, int32 count, const CMatrix& matrix,
                      const RwV3d* in) {
    for (int32 i = 0; i < count; ++i) {
        CVector v = matrix * CVector(in[i].x, in[i].y, in[i].z);
        out[i] = {v.x, v.y, v.z};
    }
}
void TransformVectors(RwV3d* out, int32 count,
                      const CSimpleTransform& transform, const RwV3d* in) {
    for (int32 i = 0; i < count; ++i)
        TransformPoint(out[i], transform, in[i]);
}

// Node allocation.
struct CPtrNodeSingleLink {
    CEntity* item;
    CPtrNodeSingleLink* next;
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
};
void* CPtrNodeSingleLink::operator new(std::size_t size) {
    return std::malloc(size);
}
void CPtrNodeSingleLink::operator delete(void* ptr) { std::free(ptr); }
struct CPtrNodeDoubleLink {
    CEntity* item;
    CPtrNodeDoubleLink* next;
    CPtrNodeDoubleLink* prev;
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
};
void* CPtrNodeDoubleLink::operator new(std::size_t size) {
    return std::malloc(size);
}
void CPtrNodeDoubleLink::operator delete(void* ptr) { std::free(ptr); }

// RwMatrix helpers for Matrix.cpp / Placeable.cpp.
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) { return matrix; }
int32 RwMatrixDestroy(RwMatrixTag*) { return 1; }

// --- Fake RwObject storage ---
struct FakeRw {
    alignas(16) char object[0xC0];
    alignas(16) char frame[0xC8];
    alignas(16) char geometry[0x40];
    FakeRw(uint8 type) {
        std::memset(object, 0, sizeof(object));
        std::memset(frame, 0, sizeof(frame));
        std::memset(geometry, 0, sizeof(geometry));
        object[0] = static_cast<char>(type);
        At<void*>(object, 0x8) = frame;
        At<void*>(object, 0x30) = geometry;
        At<void*>(object, 0x10) = object; // first atomic = self
        RwMatrixTag& mat = At<RwMatrixTag>(frame, 0x20);
        mat.right = {1, 0, 0};
        mat.up = {0, 1, 0};
        mat.at = {0, 0, 1};
        mat.pos = {0, 0, 0};
    }
    RwObject* get() { return reinterpret_cast<RwObject*>(object); }
};

static void ResetModel() {
    std::memset(&g_col, 0, sizeof(g_col));
    g_col.m_boxBound.m_vecMin = CVector(-1, -2, -3);
    g_col.m_boxBound.m_vecMax = CVector(1, 2, 3);
    g_col.m_sphereBound.m_vecCentre = CVector(0, 0, 0);
    g_col.m_sphereBound.m_fRadius = 2.0f;
    g_model.m_flags = 0;
    g_model.m_alpha = 0;
    g_model.m_numRefs = 0;
    g_model.m_num2dEffects = 0;
    g_model.effects = nullptr;
    g_model.instance = nullptr;
    g_model.modelType = 1;
    g_model.m_pColModel = &g_col;
    g_model.m_pRwObject = nullptr;
    CModelInfo::ms_modelInfoPtrs[100] = &g_model;
    for (int32 i = 900; i < 1000; ++i)
        CModelInfo::ms_modelInfoPtrs[i] = &g_model;
    CModelInfo::ms_modelInfoPtrs[0x156] = &g_model;
    CModelInfo::ms_modelInfoPtrs[0x157] = &g_model;
    CModelInfo::ms_modelInfoPtrs[0x158] = &g_model;
    CModelInfo::ms_modelInfoPtrs[0x159] = &g_model;
    CModelInfo::ms_modelInfoPtrs[0x1D0] = &g_model;
}

static void ResetGlobals() {
    std::memset(g_sectors, 0, sizeof(g_sectors));
    std::memset(g_repeatSectors, 0, sizeof(g_repeatSectors));
    std::memset(g_lodLists, 0, sizeof(g_lodLists));
    std::memset(g_coronas, 0, sizeof(g_coronas));
    std::memset(g_escalators, 0, sizeof(g_escalators));
    std::memset(g_occluders, 0, sizeof(g_occluders));
    std::memset(Camera(), 0, 0xC80);
    movingAsm = nullptr;
    emptyRefsAsm = nullptr;
    pedPoolAsm = vehiclePoolAsm = objectPoolAsm = nullptr;
    numOccludersAsm = 0;
    gBuildings = 0;
    numBBfailed = 0;
    g_coronaCalls = g_addLightCalls = g_shadowCalls = 0;
    g_poleShadowCalls = g_streakCalls = g_trafficDisplayCalls = 0;
    g_pickupCalls = g_glassCalls = g_tagAddCalls = 0;
    g_streamAddCalls = g_streamRemoveCalls = g_worldRemoveCalls = 0;
    g_entryExitAddCalls = g_escalatorAddCalls = 0;
    g_fxCreateCalls = g_fxDestroyCalls = 0;
    g_brainRequestCalls = g_brainReleaseCalls = 0;
    g_animUpdateCalls = g_hanimCalls = g_clumpRenderCalls = 0;
    g_roadsignRenderCalls = g_materialAlphaCalls = 0;
    g_get2dCalls = 0;
    g_get2dMutateCount = -1;
    g_roadsignLastAtomic = nullptr;
    g_roadsignCamPtr = nullptr;
    g_sphereVisible = true;
    g_riots = false;
    g_hasEmptySlot = true;
    g_skin = nullptr;
    g_firstAssoc = nullptr;
    CTimer::m_UserPause = CTimer::m_CodePause = false;
    CTimer::m_snTimeInMilliseconds = 0;
    CClock::ms_nGameClockHours = 0;
    CClock::ms_nGameClockMinutes = 0;
    CClock::ms_nGameClockSeconds = 0;
    windAsm = 0;
    rainAsm = 0;
    wetAsm = 0;
    sunGlareAsm = -1;
    treeAsm = 1e9f;
    ResetModel();
}

int main() {
    std::srand(12345);
    CPlaceable::InitMatrixArray();

    // Layout + ctor.
    CHECK(sizeof(CEntity) == 0x60);
    ResetGlobals();
    {
        CEntity e;
        CHECK(e.m_pRwObject == nullptr);
        CHECK(e.m_nModelIndex == -1);
        CHECK(e.m_nFlags.bIsVisible);
        CHECK(e.m_nFlags.bBackfaceCulled);
        CHECK(e.m_info.nType == 0);
        CHECK(e.m_info.nStatus == 4);
        CHECK(e.numLodChildren == 0);
        CHECK(e.m_pLod == nullptr);
        CHECK(e.pReferences == nullptr);
        e.SetIsStatic(true);
        CHECK(e.m_nFlags.bIsStatic);
        e.SetIsStatic(false);
        CHECK(!e.m_nFlags.bIsStatic);
        CHECK(e.TestCollision(true) == false);
        bool a = true, b = true;
        CHECK(e.SpecialEntityCalcCollisionSteps(a, b) == 1);
        CHECK(a && b);
        e.ProcessControl();
        e.ProcessCollision();
        e.ProcessShift();
        e.Teleport(CVector(1, 2, 3), 0);
        e.FlagToDestroyWhenNextProcessed();
    }

    // SetModelIndexNoCreate quirks: drawLast only set,
    // backfaceCulled only cleared, tag registration.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        g_model.m_flags = 0x2; // drawLast
        e.SetModelIndexNoCreate(100);
        CHECK(e.m_nModelIndex == 100);
        CHECK(e.m_nFlags.bDrawLast);
        CHECK(!e.m_nFlags.bBackfaceCulled);
        g_model.m_flags = 0x40; // backface culled model
        e.SetModelIndexNoCreate(100);
        CHECK(e.m_nFlags.bDrawLast);       // not cleared
        CHECK(!e.m_nFlags.bBackfaceCulled); // not set back
        g_model.m_flags = 0x8000 | 0x3000;  // tag
        e.SetModelIndexNoCreate(100);
        CHECK(g_tagAddCalls == 1);
    }

    // HasPreRenderEffects.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        CHECK(!e.HasPreRenderEffects());
        g_model.m_flags = 0x800; // tree
        CHECK(e.HasPreRenderEffects());
        CHECK(e.DoesNotCollideWithFlyers());
        g_model.m_flags = 0x400; // dontCollideWithFlyer
        CHECK(e.DoesNotCollideWithFlyers());
        g_model.m_flags = 0;
        CModelInfo::ms_modelInfoPtrs[MI_FLARE] = &g_model;
        CModelInfo::ms_modelInfoPtrs[0x157] = &g_model;
        e.m_nModelIndex = MI_FLARE;
        CHECK(e.HasPreRenderEffects());
        e.m_nModelIndex = 0x157; // excluded neighbour
        CHECK(!e.HasPreRenderEffects());
        e.m_nModelIndex = 100;
        C2dEffect fx[1] = {};
        fx[0].m_type = 0;
        g_model.effects = fx;
        g_model.m_num2dEffects = 1;
        CHECK(e.HasPreRenderEffects());
    }

    // Create/Attach/Detach/Delete RwObject + moving list.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        FakeRw atomic(1);
        g_model.instance = atomic.get();
        e.CreateRwObject();
        CHECK(e.m_pRwObject == atomic.get());
        CHECK(gBuildings == 1);
        CHECK(g_model.m_numRefs == 1);
        CHECK(g_streamAddCalls == 1);
        CHECK(e.m_nFlags.bLightObject); // pipeline not attached stub
        e.DeleteRwObject();
        CHECK(e.m_pRwObject == nullptr);
        CHECK(gBuildings == 0);
        CHECK(g_model.m_numRefs == 0);
        CHECK(g_streamRemoveCalls == 1);

        FakeRw clump(2);
        g_model.m_flags = 0x100; // animated
        g_model.modelType = 5;   // clump: moving-list removal
        g_model.instance = clump.get();
        e.CreateRwObject();
        CHECK(movingAsm != nullptr); // on moving list
        e.DetachFromRwObject();
        CHECK(e.m_pRwObject == nullptr);
        CHECK(movingAsm == nullptr);

        e.m_nFlags.bIsVisible = false;
        e.AttachToRwObject(clump.get(), false);
        CHECK(e.m_pRwObject == nullptr); // invisible: untouched
        e.m_nFlags.bIsVisible = true;
        e.AttachToRwObject(clump.get(), true);
        CHECK(e.m_pRwObject == clump.get());
        CHECK(e.m_pMat != nullptr);
        e.DeleteRwObject();
    }

    // Bounds / touching / visible.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        e.m_transform.m_translate = CVector(10, 20, 5);
        CRect rect = e.GetBoundRect();
        CHECK_NEAR(rect.left, 9);
        CHECK_NEAR(rect.right, 11);
        CHECK_NEAR(rect.bottom, 18);
        CHECK_NEAR(rect.top, 22);
        CVector centre = e.GetBoundCentre();
        CHECK_NEAR(centre.x, 10);
        CHECK_NEAR(centre.y, 20);
        CHECK(e.GetIsTouching(CVector(11, 20, 5), 1.0f));
        CHECK(!e.GetIsTouching(CVector(20, 20, 5), 1.0f));
        CEntity other;
        other.m_nModelIndex = 100;
        other.m_transform.m_translate = CVector(12, 20, 5);
        CHECK(e.GetIsTouching(&other));
        CHECK(e.GetIsOnScreen());
        g_sphereVisible = false;
        CHECK(!e.GetIsOnScreen());
        CHECK(!e.IsVisible()); // no RwObject
        FakeRw atomic(1);
        e.m_pRwObject = atomic.get();
        g_sphereVisible = true;
        CHECK(e.IsVisible());
        e.m_pRwObject = nullptr;
        CHECK_NEAR(e.GetDistanceFromCentreOfMassToBaseOfModel(), 3.0f);
        CHECK(&e.GetColModel() == &g_col);
    }

    // Sector Add/Remove (building single, object double, BIG).
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        e.m_transform.m_translate = CVector(0, 0, 0);
        e.Add();
        int32 found = 0;
        for (int32 i = 0; i < 120 * 120; ++i) {
            auto* head = At<CPtrNodeSingleLink*>(g_sectors, i * 16);
            for (auto* n = head; n; n = n->next)
                if (n->item == &e)
                    ++found;
        }
        CHECK(found >= 1);
        CHECK(e.LivesInThisNonOverlapSector(60, 60));
        CHECK(!e.LivesInThisNonOverlapSector(61, 60));
        e.Remove();
        found = 0;
        for (int32 i = 0; i < 120 * 120; ++i) {
            auto* head = At<CPtrNodeSingleLink*>(g_sectors, i * 16);
            for (auto* n = head; n; n = n->next)
                if (n->item == &e)
                    ++found;
        }
        CHECK(found == 0);

        CEntity obj;
        obj.SetType(4);
        obj.m_nModelIndex = 100;
        obj.Add();
        obj.Remove();

        CEntity big;
        big.SetType(1);
        big.m_nModelIndex = 100;
        big.m_nFlags.bIsBIGBuilding = true;
        big.Add();
        CHECK(g_lodLists[15 * 30 + 15] != nullptr);
        big.Remove();
        CHECK(g_lodLists[15 * 30 + 15] == nullptr);
    }

    // SetupBigBuilding masks.
    ResetGlobals();
    {
        CEntity e;
        e.m_nModelIndex = 100;
        e.m_nFlags.bCollisionProcessed = true;
        e.m_nFlags.bIsBIGBuilding = true;
        e.SetupBigBuilding();
        CHECK(!e.m_nFlags.bCollisionProcessed);
        CHECK(e.m_nFlags.bIsBIGBuilding);
        CHECK(e.m_nFlags.bDontCastShadowsOn);
        CHECK(g_model.m_flags & 0x20);
    }

    // Effects create/destroy.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        C2dEffect fx[4] = {};
        fx[0].m_type = 0; // light
        fx[1].m_type = 1; // particle
        fx[2].m_type = 6; // entry/exit
        fx[3].m_type = 10; // escalator
        At<bool>(fx + 3, 0x34) = true;
        g_model.effects = fx;
        g_model.m_num2dEffects = 4;
        e.CreateEffects();
        CHECK(e.m_nFlags.bHasPreRenderEffects);
        CHECK(g_fxCreateCalls == 1);
        CHECK(g_entryExitAddCalls == 1);
        CHECK(g_escalatorAddCalls == 1);
        e.DestroyEffects();
        CHECK(g_fxDestroyCalls == 1);
    }

    // PreRender: tree wind + traffic light pole shadow.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        e.m_nFlags.bHasPreRenderEffects = true;
        g_model.m_flags = 0x800; // tree
        FakeRw atomic(1);
        e.m_pRwObject = atomic.get();
        windAsm = 0.1f;
        e.PreRender();
        CHECK(g_model.m_flags & 0x1); // hasBeenPreRendered
        CHECK(g_model.m_alpha == 16);
        CHECK(treeAsm < 1e9f);
        e.m_pRwObject = nullptr;

        CEntity dummy;
        dummy.SetType(5);
        dummy.m_nModelIndex = MI_SINGLESTREETLIGHTS1;
        dummy.m_nFlags.bHasPreRenderEffects = true;
        g_model.m_flags = 0x1;
        dummy.PreRender();
        CHECK(g_poleShadowCalls == 1);
    }

    // ModifyMatrixForBannerInWind / windsock / crane / glass.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        BannerWindTabel[0] = 1.0f;
        windAsm = 0.05f;
        e.ModifyMatrixForBannerInWind();
        CHECK(e.m_pMat != nullptr);
        FakeRw atomic(1);
        e.m_pRwObject = atomic.get();
        e.BuildWindSockMatrix();
        e.ModifyMatrixForCrane();
        g_model.m_flags = 0x2000; // code glass type field
        e.PreRenderForGlassWindow();
        CHECK(g_glassCalls == 1);
        CHECK(!e.m_nFlags.bIsVisible);
        e.m_pRwObject = nullptr;
    }

    // Render / RenderEffects.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        FakeRw clump(2);
        e.m_pRwObject = clump.get();
        e.Render();
        CHECK(g_clumpRenderCalls == 1);
        CHECK(!e.m_nFlags.bImBeingRendered);
        e.m_pRwObject = nullptr;
    }

    // SetRwObjectAlpha, FindTriggerPointCoors, GetRandom2dEffect.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        FakeRw atomic(1);
        e.m_pRwObject = atomic.get();
        e.SetRwObjectAlpha(77);
        CHECK(g_materialAlphaCalls == 1);
        CHECK(g_material[0xB] == 77);
        CHECK(At<uint32>(atomic.geometry, 0x10) & 0x40);
        e.m_pRwObject = nullptr;

        C2dEffect fx[2] = {};
        fx[0].m_type = 8;
        At<int32>(fx, 0x10) = 5;
        fx[0].m_posn = CVector(1, 2, 3);
        fx[1].m_type = 0;
        g_model.effects = fx;
        g_model.m_num2dEffects = 2;
        CVector trigger = e.FindTriggerPointCoors(5);
        CHECK_NEAR(trigger.x, 1);
        CHECK_NEAR(trigger.z, 3);
        CVector none = e.FindTriggerPointCoors(9);
        CHECK_NEAR(none.x, 0);
        C2dEffect* random = e.GetRandom2dEffect(0, 0);
        CHECK(random == &fx[1]);
        CHECK(e.GetRandom2dEffect(7, 0) == nullptr);
    }

    // CalculateBBProjection axis X.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        g_col.m_boxBound.m_vecMin = CVector(-5, -1, -1);
        g_col.m_boxBound.m_vecMax = CVector(5, 1, 1);
        CVector a, b, c, d;
        e.CalculateBBProjection(&a, &b, &c, &d);
        CHECK(a.x > c.x);
        CHECK_NEAR(a.z, 0);
        CHECK_NEAR(b.z, 0);
    }

    // References.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(4);
        CEntity* ref = &e;
        CReference nodes[2] = {};
        nodes[0].pNext = &nodes[1];
        emptyRefsAsm = &nodes[0];
        e.RegisterReference(&ref);
        CHECK(e.pReferences == &nodes[0]);
        CHECK(nodes[0].ppReferenceAddress == &ref);
        e.RegisterReference(&ref); // duplicate: no-op
        CHECK(e.pReferences == &nodes[0]);
        CHECK(emptyRefsAsm == &nodes[1]);
        e.ResolveReferences();
        CHECK(ref == nullptr);
        CHECK(e.pReferences == nullptr);
        CHECK(emptyRefsAsm == &nodes[0]);

        ref = &e;
        e.RegisterReference(&ref);
        e.CleanUpOldReference(&ref);
        CHECK(e.pReferences == nullptr);
        e.RegisterReference(&ref);
        ref = nullptr; // stale
        e.PruneReferences();
        CHECK(e.pReferences == nullptr);

        // Building without IPL index/flags: no reference.
        CEntity building;
        building.SetType(1);
        CEntity* bref = &building;
        building.RegisterReference(&bref);
        CHECK(building.pReferences == nullptr);
    }

    // Lighting setup/remove.
    ResetGlobals();
    {
        CEntity e;
        e.m_nModelIndex = 100;
        CHECK(!e.SetupLighting()); // bLightObject clear
        e.m_nFlags.bLightObject = true;
        CHECK(e.SetupLighting());
        CHECK(g_activateCalls == 1);
        CHECK_NEAR(g_lightColoursArg, 0.4f);
        e.RemoveLighting(false);
        CHECK(g_deactivateCalls == 0);
        e.RemoveLighting(true);
        CHECK(g_deactivateCalls == 1);
        CHECK(g_removeLightsCalls == 1);
    }

    // ProcessLightsForEntity: night light corona + point light.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        C2dEffect fx[1] = {};
        fx[0].m_type = 0;
        At<uint8>(fx, 0x10) = 255;
        At<uint8>(fx, 0x11) = 128;
        At<float>(fx, 0x14) = 50.0f;
        At<float>(fx, 0x18) = 10.0f;
        At<float>(fx, 0x1C) = 2.0f;
        At<uint16>(fx, 0x24) = 0x60; // on day and night
        At<float>(g_colours, 0x44) = 10.0f;
        g_model.effects = fx;
        g_model.m_num2dEffects = 1;
        CClock::ms_nGameClockHours = 0; // night = 1
        e.ProcessLightsForEntity();
        CHECK(g_coronaCalls == 1);
        CHECK(g_addLightCalls == 1);
        CHECK(g_addLightType == 0);
        CHECK_NEAR(g_addLightRange, 10.0f);
        // Daytime with day-only flags clear: corona off path.
        g_coronaCalls = 0;
        g_addLightCalls = 0;
        CClock::ms_nGameClockHours = 12;
        At<uint16>(fx, 0x24) = 0x40; // night only
        e.ProcessLightsForEntity();
        CHECK(g_addLightCalls == 0);
    }

    // RemoveEscalatorsForEntity.
    ResetGlobals();
    {
        CEntity e;
        char* esc = g_escalators;
        esc[0x80] = 1;
        esc[0x81] = 0;
        At<CEntity*>(esc, 0xB0) = &e;
        e.RemoveEscalatorsForEntity();
        CHECK(esc[0x80] == 0);
    }

    // IsEntityOccluded: none, then one covering occluder.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        e.m_transform.m_translate = CVector(0, 0, 10);
        CHECK(!e.IsEntityOccluded());
        // Camera view matrix identity at +0xA10.
        CMatrix& view = At<CMatrix>(Camera(), 0xA10);
        view.xx = view.yy = view.zz = 1.0f;
        view.tx = view.ty = view.tz = 0;
        char* occ = g_occluders;
        At<int16>(occ, 0x78) = 0;  // far distance
        occ[0x7A] = 1;              // one edge line
        occ[0x7B] = 0;              // no planes
        // Edge: point (0,0), direction (1,0): value = screenY.
        At<float>(occ, 0x8) = 1.0f;
        numOccludersAsm = 1;
        // Centre projects to screenY = 0 (y=0): margin test
        // fails, corner test decides; box corners project with
        // y<0 visible, so not occluded.
        CHECK(!e.IsEntityOccluded());
        At<float>(occ, 0x4) = -10000.0f; // edge far below centre
        CHECK(e.IsEntityOccluded());
    }

    // GetIsBoundingBoxOnScreen.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        // Camera plane points at +0xB80, normals +0xB80/+0xBB0,
        // constants +0xBE0/+0xBF0: all zero -> dot 0 <= 0 passes.
        CHECK(e.GetIsBoundingBoxOnScreen());
        At<float>(Camera(), 0xBE0) = -100.0f;
        At<float>(Camera(), 0xBF0) = -100.0f;
        CHECK(!e.GetIsBoundingBoxOnScreen());
        CHECK(numBBfailed == 1);
    }

    // UpdateAnim / UpdateRpHAnim.
    ResetGlobals();
    {
        CEntity e;
        e.SetType(1);
        e.m_nModelIndex = 100;
        FakeRw clump(2);
        e.m_pRwObject = clump.get();
        alignas(16) static char assocStorage[0x80] = {};
        g_firstAssoc =
            reinterpret_cast<CAnimBlendAssociation*>(assocStorage);
        e.UpdateAnim();
        CHECK(g_animUpdateCalls == 1);
        g_skin = reinterpret_cast<void*>(0x2000);
        e.UpdateRpHAnim();
        CHECK(g_hanimCalls == 1);
        e.m_pRwObject = nullptr;
    }

    // RenderEffects (wave157): flag gate, count cached before
    // the loop (orig ldrb model+0x27 once), type-7 filter, and
    // the camera position passed by reference straight into
    // camera storage (orig csel matrix+0x30 / camera+0x8, no
    // copy) -- a sink mutating m_num2dEffects must not change
    // the trip count.
    ResetGlobals();
    {
        static C2dEffect fx[5];
        for (int i = 0; i < 5; ++i) {
            fx[i].m_type = 1;
            At<void*>(&fx[i], 0x30) =
                reinterpret_cast<void*>(0xA000 + i);
        }
        fx[0].m_type = 7;
        fx[2].m_type = 7;
        g_model.effects = fx;
        g_model.m_num2dEffects = 3;
        CEntity e;
        e.m_nModelIndex = 100;
        // Flag off: no Get2dEffect at all.
        e.RenderEffects();
        CHECK(g_get2dCalls == 0 && g_roadsignRenderCalls == 0);
        // Flag on, camera matrix null: pos ref = camera+0x8.
        e.m_nFlags.bHasRoadsignText = true;
        At<float>(Camera(), 0x8) = 11.0f;
        At<float>(Camera(), 0xC) = 22.0f;
        At<float>(Camera(), 0x10) = 33.0f;
        e.RenderEffects();
        CHECK(g_get2dCalls == 3);
        CHECK(g_get2dIdx[0] == 0 && g_get2dIdx[1] == 1 &&
              g_get2dIdx[2] == 2);
        CHECK(g_roadsignRenderCalls == 2);
        CHECK(g_roadsignLastAtomic ==
              reinterpret_cast<void*>(0xA002));
        CHECK(g_roadsignCamPtr == Camera() + 0x8);
        CHECK(g_roadsignCamVal[0] == 11.0f &&
              g_roadsignCamVal[1] == 22.0f &&
              g_roadsignCamVal[2] == 33.0f);
        // Count shrinks inside first Get2dEffect: still 3.
        g_get2dCalls = g_roadsignRenderCalls = 0;
        g_model.m_num2dEffects = 3;
        g_get2dMutateCount = 1;
        e.RenderEffects();
        CHECK(g_get2dCalls == 3 && g_roadsignRenderCalls == 2);
        // Count grows inside first Get2dEffect: still 1.
        g_get2dCalls = g_roadsignRenderCalls = 0;
        g_model.m_num2dEffects = 1;
        g_get2dMutateCount = 5;
        e.RenderEffects();
        CHECK(g_get2dCalls == 1 && g_roadsignRenderCalls == 1);
        g_get2dMutateCount = -1;
        // Camera matrix present: pos ref = matrix+0x30.
        alignas(16) static char matrixStorage[0x40] = {};
        At<void*>(Camera(), 0x18) = matrixStorage;
        At<float>(matrixStorage, 0x30) = 44.0f;
        At<float>(matrixStorage, 0x34) = 55.0f;
        At<float>(matrixStorage, 0x38) = 66.0f;
        g_get2dCalls = g_roadsignRenderCalls = 0;
        g_model.m_num2dEffects = 1;
        e.RenderEffects();
        CHECK(g_roadsignRenderCalls == 1);
        CHECK(g_roadsignCamPtr == matrixStorage + 0x30);
        CHECK(g_roadsignCamVal[0] == 44.0f &&
              g_roadsignCamVal[2] == 66.0f);
        At<void*>(Camera(), 0x18) = nullptr;
    }

    if (g_failures == 0)
        std::printf("test_entity: all checks passed\n");
    return g_failures ? 1 : 0;
}
