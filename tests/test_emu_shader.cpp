// Host tests for EmuShader (reversed, not device-verified).
// Unreversed externals are stubbed strong here (several also
// have weak inert stubs in collision_stubs.cpp). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/Renderer/EmuShader.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake RQShader ------------------------------------------------
struct FakeShader : RQShader {
    struct VecCall { int id; float v[4]; int n; };
    struct MatCall { int id; const float* data; };
    std::vector<VecCall> vecs;
    std::vector<MatCall> mats;
    int bonesCount = -1;
    const float* bonesData = nullptr;
    const float* colorData = nullptr;
    int selects = 0;
    void SetVectorConstant(RQShaderVectorConstantID id,
                           const float* data,
                           int32 numVals) override {
        VecCall c{};
        c.id = id;
        c.n = numVals;
        for (int i = 0; i < 4; i++)
            c.v[i] = data[i];
        vecs.push_back(c);
    }
    void SetMatrixConstant(RQShaderMatrixConstantID id,
                           const float* data) override {
        mats.push_back({(int)id, data});
    }
    void SetBonesConstant(int32 numBones,
                          const float* data) override {
        bonesCount = numBones;
        bonesData = data;
    }
    void SetColorAttribute(const float* data) override {
        colorData = data;
    }
    void Select() override { selects++; }
};

// Access to protected members without changing layout.
struct TestShader : EmuShader {
    using EmuShader::EvaluateRenderFlags;
    using EmuShader::nextShader;
    using EmuShader::ownsShader;
    using EmuShader::pCodeHash;
    using EmuShader::programFlags;
    using EmuShader::Recompile;
    using EmuShader::ReevaluateLightingFlags;
    using EmuShader::shader;
    using EmuShader::ShaderCloset;
    using EmuShader::vCodeHash;
};

// ---- globals (strong) ---------------------------------------------
EmuShader* curAssignedShader asm("curAssignedShader");
bool ShaderClosetInitialized asm("ShaderClosetInitialized");
uint32 curShaderStateFlags asm("curShaderStateFlags");
uint32 curEmulatorStateFlags asm("curEmulatorStateFlags");
uint8 RQCaps[16] asm("RQCaps");
void* renderQueue asm("renderQueue");
bool emu_InternalBlendEnabled asm("emu_InternalBlendEnabled");
float detailTilingFactor asm("detailTilingFactor");
float waterVars[4] asm("waterVars");
float colorInterp asm("colorInterp");
float DirectionalLightColourFromDay[4]
    asm("DirectionalLightColourFromDay");

// ---- external stubs -------------------------------------------------
static int g_process, g_flush, g_mutexObtain, g_mutexRelease;
void StubProcess(void*) asm("_ZN11RenderQueue7ProcessEv");
void StubProcess(void*) { g_process++; }
void StubFlush(void*) asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }

static int g_initCache, g_register;
static uint32 g_registerFlags;
void StubInitCache() asm("_Z15InitShaderCachev");
void StubInitCache() { g_initCache++; }
void StubRegister(uint32 f) asm("_Z14RegisterShaderj");
void StubRegister(uint32 f) { g_register++; g_registerFlags = f; }

static float g_alpha = 0.25f;
float StubAlpha() asm("_Z16GetAlphaModulatev");
float StubAlpha() { return g_alpha; }

uint32 StubHash(const char*) asm("_Z10HashStringPKc");
uint32 StubHash(const char* s) {
    uint32 h = 2166136261u;
    while (*s)
        h = (h ^ (uint8)*s++) * 16777619u;
    return h;
}
static uint32 g_buildFlags;
static int g_buildCalls;
void StubBuildSource(uint32, const char**, const char**)
    asm("_ZN8RQShader11BuildSourceEjPPKcS2_");
void StubBuildSource(uint32 flags, const char** pixel,
                     const char** vertex) {
    g_buildFlags = flags;
    g_buildCalls++;
    *pixel = "PIXEL";
    *vertex = "VERTEX";
}
static std::vector<FakeShader*> g_created;
static std::string g_createPixel, g_createVertex;
static uint32 g_createFlags;
RQShader* StubCreate(const char*, const char*, uint32)
    asm("_Z14RQCreateShaderPKcS0_j");
RQShader* StubCreate(const char* p, const char* v, uint32 f) {
    g_createPixel = p;
    g_createVertex = v;
    g_createFlags = f;
    FakeShader* s = new FakeShader();
    g_created.push_back(s);
    return s;
}
static std::vector<RQShader*> g_deleted;
void StubDelete(RQShader*) asm("_Z14RQDeleteShaderP8RQShader");
void StubDelete(RQShader* s) { g_deleted.push_back(s); }

// Lights: raw 0x60-byte blocks with the TERAMATI offsets.
struct FakeLight {
    uint8 enabled, dirty;
    char pad02[0x12];
    float vec14[3];
    char pad20[0x14];
    float vec34[3];
    float field40;
    char pad44[0x14];
    float field58;
};
static FakeLight g_lights[8];
static FakeLight* g_byType[3];
static std::vector<std::pair<int, int>> g_setTypeIndex;
void* StubGetLight(uint32) asm("_Z8GetLightj");
void* StubGetLight(uint32 i) { return &g_lights[i]; }
void StubSetType(void*, uint32) asm("_Z19SetLightToTypeIndexP8EmuLightj");
void StubSetType(void* light, uint32 index) {
    g_setTypeIndex.push_back(
        {(int)((FakeLight*)light - g_lights), (int)index});
}
void* StubGetByType(int32, uint32) asm("_Z14GetLightByType12EmuLightTypej");
void* StubGetByType(int32 type, uint32 index) {
    CHECK(type == 0);
    return g_byType[index];
}
static int32 g_mobileEffect = 1;
int32 StubMobile() asm("_Z22GetMobileEffectSettingv");
int32 StubMobile() { return g_mobileEffect; }

static bool g_depthWrite = true, g_altRT, g_altDrawing;
bool StubDepth() asm("_Z16rwIsDepthWriteOnv");
bool StubDepth() { return g_depthWrite; }
bool StubAltRT() asm("_Z21emu_IsAltRenderTargetv");
bool StubAltRT() { return g_altRT; }
uint8 StubAltDraw() asm("_Z16emu_IsAltDrawingv");
uint8 StubAltDraw() { return g_altDrawing ? 1 : 0; }

static RQMatrix g_objMat, g_viewMat, g_projMat, g_texMat;
RQMatrix* StubObjMat() asm("_Z22GetCurrentObjectMatrixv");
RQMatrix* StubObjMat() { return &g_objMat; }
RQMatrix* StubViewMat() asm("_Z20GetCurrentViewMatrixv");
RQMatrix* StubViewMat() { return &g_viewMat; }
RQMatrix* StubProjMat() asm("_Z26GetCurrentProjectionMatrixv");
RQMatrix* StubProjMat() { return &g_projMat; }
RQMatrix* StubTexMat() asm("_Z23GetCurrentTextureMatrixv");
RQMatrix* StubTexMat() { return &g_texMat; }

static float g_envCoeff = 2.0f;
float StubEnv() asm("_Z24emu_GetEnvMapCoefficientv");
float StubEnv() { return g_envCoeff; }

static uint8 g_fogDirty;
static float g_fogParams[3] = {1, 2, 3};
static float g_fogColor[3] = {4, 5, 6};
uint8 StubFogDirty() asm("_Z22emu_DistanceFogIsDirtyv");
uint8 StubFogDirty() { return g_fogDirty; }
float* StubFogParams() asm("_Z28emu_DistanceFogGetParametersv");
float* StubFogParams() { return g_fogParams; }
float* StubFogColor() asm("_Z23emu_DistanceFogGetColorv");
float* StubFogColor() { return g_fogColor; }
void StubFogSetDirty(uint8) asm("_Z23emu_DistanceFogSetDirtyh");
void StubFogSetDirty(uint8 v) { g_fogDirty = v; }

static uint8 g_camDirty;
static float g_camPos[3] = {7, 8, 9};
uint8 StubCamDirty() asm("_Z25emu_CameraPositionIsDirtyv");
uint8 StubCamDirty() { return g_camDirty; }
float* StubCamPos() asm("_Z21emu_GetCameraPositionv");
float* StubCamPos() { return g_camPos; }
void StubCamSetDirty(uint8) asm("_Z26emu_CameraPositionSetDirtyh");
void StubCamSetDirty(uint8 v) { g_camDirty = v; }

static bool g_skinDirty;
static int32 g_skinCount;
static float g_skinMats[4] = {1, 1, 1, 1};
bool StubSkinDirty() asm("_Z29emu_InternalSkinMatricesDirtyv");
bool StubSkinDirty() { return g_skinDirty; }
int32 StubSkinCount() asm("_Z30emu_InternalSkinGetVectorCountv");
int32 StubSkinCount() { return g_skinCount; }
float* StubSkinMats() asm("_Z27emu_InternalSkinGetMatricesv");
float* StubSkinMats() { return g_skinMats; }

static bool g_ambientDirty;
static float g_ambientColor[3] = {0.1f, 0.2f, 0.3f};
bool* StubAmbientDirty() asm("_Z20GetAmbientLightDirtyv");
bool* StubAmbientDirty() { return &g_ambientDirty; }
float* StubAmbientColor() asm("_Z20GetAmbientLightColorv");
float* StubAmbientColor() { return g_ambientColor; }

static bool g_materialDirty;
static float g_matParam[4] = {9, 8, 7, 6};
static std::vector<uint32> g_matParamIds;
bool StubMatDirty() asm("_Z16GetMaterialDirtyv");
bool StubMatDirty() { return g_materialDirty; }
float* StubMatParam(uint32) asm("_Z20GetMaterialParameterj");
float* StubMatParam(uint32 id) {
    g_matParamIds.push_back(id);
    return g_matParam;
}
void StubSetMatDirty(bool) asm("_Z16SetMaterialDirtyb");
void StubSetMatDirty(bool v) { g_materialDirty = v; }

static bool g_globalDirty;
static float g_globalColor[4] = {1, 0, 0, 1};
bool* StubGlobalDirty() asm("_Z19GetGlobalColorDirtyv");
bool* StubGlobalDirty() { return &g_globalDirty; }
float* StubGlobalColor() asm("_Z14GetGlobalColorv");
float* StubGlobalColor() { return g_globalColor; }

// ---- fake RenderQueue ----------------------------------------------
alignas(16) static char g_queue[0x440];
alignas(16) static char g_stream[0x1000];
template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}
static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_stream, 0, sizeof(g_stream));
    QField<char*>(0x400) = g_stream + 0x800;
    QField<char*>(0x418) = g_stream;
    QField<char*>(0x420) = g_stream;
    renderQueue = g_queue;
    g_process = g_flush = g_mutexObtain = g_mutexRelease = 0;
}
static int QueueWords() {
    return (int)(QField<char*>(0x420) - g_stream) / 4;
}
static int32 QueueWord(int i) {
    return *reinterpret_cast<int32*>(g_stream + i * 4);
}
static float QueueFloat(int i) {
    return *reinterpret_cast<float*>(g_stream + i * 4);
}

static TestShader* AsTest(EmuShader* s) {
    return static_cast<TestShader*>(s);
}
static FakeShader* Fake(EmuShader* s) {
    return static_cast<FakeShader*>(AsTest(s)->shader);
}
static void ResetLights() {
    std::memset(g_lights, 0, sizeof(g_lights));
    g_byType[0] = g_byType[1] = g_byType[2] = nullptr;
    g_setTypeIndex.clear();
}

int main() {
    ResetQueue();
    ResetLights();
    std::memset(RQCaps, 0, sizeof(RQCaps));

    // Ctor(uint32): build/hash/create/register.
    EmuShader* a = new EmuShader(0x1234);
    CHECK(AsTest(a)->programFlags == 0x1234);
    CHECK(AsTest(a)->nextShader == nullptr);
    CHECK(AsTest(a)->ownsShader);
    CHECK(g_buildFlags == 0x1234);
    CHECK(AsTest(a)->pCodeHash == StubHash("PIXEL"));
    CHECK(AsTest(a)->vCodeHash == StubHash("VERTEX"));
    CHECK(g_createPixel == "PIXEL" && g_createVertex == "VERTEX");
    CHECK(g_createFlags == 0x1234);
    CHECK(g_register == 1 && g_registerFlags == 0x1234);
    CHECK(a->GetFlags() == 0x1234);
    CHECK(a->GetShader() == AsTest(a)->shader);

    // Ctor(const char*, const char*): flags 0, create -1,
    // hashes uninitialised (0xAA pattern kept).
    alignas(16) static char raw[sizeof(EmuShader)];
    std::memset(raw, 0xAA, sizeof(raw));
    EmuShader* b = new (raw) EmuShader("p", "v");
    CHECK(AsTest(b)->programFlags == 0);
    CHECK(g_createFlags == 0xFFFFFFFFu);
    CHECK(AsTest(b)->pCodeHash == 0xAAAAAAAAu);
    CHECK(AsTest(b)->vCodeHash == 0xAAAAAAAAu);
    CHECK(AsTest(b)->ownsShader);

    // Dtor ignores ownsShader.
    AsTest(b)->ownsShader = false;
    RQShader* bShader = AsTest(b)->shader;
    b->~EmuShader();
    CHECK(g_deleted.size() == 1 && g_deleted[0] == bShader);

    // Recompile: replaces shader, no delete, no register.
    RQShader* aShader = AsTest(a)->shader;
    int regBefore = g_register;
    AsTest(a)->Recompile();
    CHECK(AsTest(a)->shader != aShader);
    CHECK(g_deleted.size() == 1);
    CHECK(g_register == regBefore);
    CHECK(g_createFlags == 0x1234);

    // RecompileShaders walks buckets and lists.
    EmuShader* c = new EmuShader(0x41);
    EmuShader* d = new EmuShader(0x141);
    AsTest(c)->nextShader = d;
    TestShader::ShaderCloset[0x41] = c;
    TestShader::ShaderCloset[0x42] = a;
    RQShader* cShader = AsTest(c)->shader;
    RQShader* dShader = AsTest(d)->shader;
    EmuShader::RecompileShaders();
    CHECK(AsTest(c)->shader != cShader);
    CHECK(AsTest(d)->shader != dShader);
    std::memset(TestShader::ShaderCloset, 0,
                sizeof(TestShader::ShaderCloset));

    // ReevaluateLightingFlags: census + count bits.
    ResetLights();
    curShaderStateFlags = 0x2;
    curEmulatorStateFlags = (1u << 28);
    g_lights[0].enabled = 1; // type 0 (field40 == 0)
    g_lights[1].enabled = 1;
    g_lights[1].field40 = 1.0f;
    g_lights[1].field58 = 90.0f; // type 3
    g_lights[2].enabled = 1;
    g_lights[2].field40 = 1.0f;
    g_lights[2].field58 = 270.0f; // type 0
    g_byType[0] = &g_lights[0];
    g_byType[1] = &g_lights[1];
    g_byType[2] = &g_lights[2];
    TestShader::ReevaluateLightingFlags(true);
    CHECK(g_setTypeIndex.size() == 3);
    CHECK(g_setTypeIndex[0] == std::make_pair(0, 0));
    CHECK(g_setTypeIndex[1] == std::make_pair(1, 0));
    CHECK(g_setTypeIndex[2] == std::make_pair(2, 1));
    // counts[0] == 2: bits 0x2000|0x4000 set, 0x8000 clear.
    CHECK((curShaderStateFlags & 0xE000) == 0x6000);
    CHECK(g_lights[0].dirty && g_lights[1].dirty);
    CHECK(!g_lights[2].dirty);
    CHECK(!(curEmulatorStateFlags & (1u << 28)));
    // counts[0] == 1.
    ResetLights();
    g_lights[0].enabled = 1;
    g_byType[0] = &g_lights[0];
    curShaderStateFlags = 0x2 | 0xE000;
    TestShader::ReevaluateLightingFlags(true);
    CHECK((curShaderStateFlags & 0xE000) == 0x2000);
    // counts[0] == 3 + mobile effect gate.
    ResetLights();
    g_lights[0].enabled = g_lights[1].enabled =
        g_lights[2].enabled = 1;
    g_byType[0] = &g_lights[0];
    g_byType[1] = &g_lights[1];
    g_byType[2] = &g_lights[2];
    curShaderStateFlags = 0x2;
    g_mobileEffect = 0;
    TestShader::ReevaluateLightingFlags(true);
    CHECK((curShaderStateFlags & 0xE000) == 0x6000);
    g_mobileEffect = 1;
    curShaderStateFlags = 0x2;
    TestShader::ReevaluateLightingFlags(true);
    CHECK((curShaderStateFlags & 0xE000) == 0xE000);
    // No lights: all three bits clear.
    ResetLights();
    curShaderStateFlags = 0x2 | 0xE000;
    TestShader::ReevaluateLightingFlags(true);
    CHECK((curShaderStateFlags & 0xE000) == 0);
    // force=false: census skipped, bits cleared, emulator
    // bit 28 kept.
    curShaderStateFlags = 0x2 | 0xE000;
    curEmulatorStateFlags = (1u << 28);
    TestShader::ReevaluateLightingFlags(false);
    CHECK((curShaderStateFlags & 0xE000) == 0);
    CHECK(curEmulatorStateFlags & (1u << 28));
    // Lighting bit clear + force: bits cleared, bit28 cleared.
    curShaderStateFlags = 0xE000;
    TestShader::ReevaluateLightingFlags(true);
    CHECK((curShaderStateFlags & 0xE000) == 0);
    CHECK(!(curEmulatorStateFlags & (1u << 28)));

    // EvaluateRenderFlags.
    ResetQueue();
    g_depthWrite = true;
    g_altRT = false;
    emu_InternalBlendEnabled = false;
    curEmulatorStateFlags = 0;
    curShaderStateFlags = 0x201; // bit9+bit0: bit0 survives
    TestShader::EvaluateRenderFlags();
    // bit5 clear -> bits 11/16/17 dropped (none set);
    // final: set bit4, clear bit3.
    CHECK(curShaderStateFlags == 0x211);
    curShaderStateFlags = 0x200; // (f&0x201)==0x200: bit9 drop
    TestShader::EvaluateRenderFlags();
    CHECK(curShaderStateFlags == 0x10);
    g_depthWrite = false;
    curShaderStateFlags = 0x1; // (f&0x201)==1: bit0 drop
    TestShader::EvaluateRenderFlags();
    CHECK(curShaderStateFlags == 0x10);
    g_depthWrite = true;
    // Bit5 set keeps bits 11/16/17; bit16 dropped via 0x10040.
    curShaderStateFlags = 0x20 | 0x800 | 0x10000 | 0x20000;
    TestShader::EvaluateRenderFlags();
    CHECK(curShaderStateFlags ==
          (0x20 | 0x800 | 0x20000 | 0x10));
    // Blend queue: bit2 set, blend disabled.
    ResetQueue();
    emu_InternalBlendEnabled = false;
    curEmulatorStateFlags = (1u << 23); // keep bit2
    curShaderStateFlags = 0x4;
    TestShader::EvaluateRenderFlags();
    CHECK(QueueWords() == 2);
    CHECK(QueueWord(0) == 34 && QueueWord(1) == 1);
    CHECK(QField<int32>(0x428) == 34);
    CHECK(emu_InternalBlendEnabled);
    CHECK(curShaderStateFlags == (0x4 | 0x10));
    CHECK(g_process == 1);
    // Emulator bit27 + flag bit1: set bit3, clear bit4.
    curEmulatorStateFlags = (1u << 27) | (1u << 23);
    curShaderStateFlags = 0x2 | 0x10;
    TestShader::EvaluateRenderFlags();
    CHECK(curShaderStateFlags == (0x2 | 0x8));
    // Bit23 clear drops bit2 even with blend already on.
    curEmulatorStateFlags = 0;
    curShaderStateFlags = 0x4;
    TestShader::EvaluateRenderFlags();
    CHECK(curShaderStateFlags == 0x10);
    // 0x800000 mask clears bits 2/6/9/11/12/16/24.
    curShaderStateFlags = 0x800000 | 0x40 | 0x200 | 0x1000 |
                          0x1000000 | 0x20;
    TestShader::EvaluateRenderFlags();
    CHECK(curShaderStateFlags == (0x800000 | 0x20 | 0x10));

    // AssignShader with custom shader: queue only if caps.
    ResetQueue();
    EmuShader::SetCustomShader(a);
    RQCaps[0xB] = 0;
    EmuShader::AssignShader(true);
    CHECK(QueueWords() == 0);
    RQCaps[0xB] = 1;
    EmuShader::AssignShader(true);
    CHECK(QueueWords() == 3);
    CHECK(QueueWord(0) == 39 && QueueWord(1) == 0 &&
          QueueWord(2) == 0);
    EmuShader::SetCustomShader(nullptr);

    // AssignShader: first call initialises closet, creates,
    // selects; flags global restored to pre-evaluate value.
    ResetQueue();
    ResetLights();
    ShaderClosetInitialized = false;
    curAssignedShader = a; // must be cleared by init
    curShaderStateFlags = 0x10;
    curEmulatorStateFlags = 0;
    RQCaps[0xB] = 0;
    g_created.clear();
    EmuShader::AssignShader(false);
    CHECK(ShaderClosetInitialized);
    CHECK(g_initCache == 1);
    CHECK(curShaderStateFlags == 0x10); // restored
    CHECK(curAssignedShader != nullptr);
    CHECK(curAssignedShader != a);
    // Evaluated flags: 0x10 -> bit4 set, bit3 clear = 0x10.
    CHECK(AsTest(curAssignedShader)->programFlags == 0x10);
    CHECK(TestShader::ShaderCloset[0x10] == curAssignedShader);
    CHECK(EmuShader::curSelectedShader ==
          AsTest(curAssignedShader)->shader);
    EmuShader* assigned1 = curAssignedShader;
    // Second call, same flags: curAssigned match, Select(false)
    // (no new shader, no closet search).
    size_t createdBefore = g_created.size();
    EmuShader::AssignShader(false);
    CHECK(g_created.size() == createdBefore);
    CHECK(curAssignedShader == assigned1);
    // Different evaluated flags found in closet: Select(true)
    // then curAssignedShader updated.
    curShaderStateFlags = 0x20 | 0x10; // evaluates to itself
    EmuShader* closetNode = new EmuShader(0x30);
    TestShader::ShaderCloset[0x30] = closetNode;
    createdBefore = g_created.size();
    EmuShader::AssignShader(false);
    CHECK(g_created.size() == createdBefore);
    CHECK(curAssignedShader == closetNode);
    // Alpha queue: evaluated bit0 set + caps on.
    ResetQueue();
    RQCaps[0xB] = 1;
    g_alpha = 0.25f;
    curShaderStateFlags = 0x1 | 0x4 | 0x800 | 0x20;
    // Evaluate: bit5 set; blend bit2 with blend on; final
    // set bit4 clear bit3. flags = 0x1|0x4|0x800|0x20|0x10.
    emu_InternalBlendEnabled = true;
    curEmulatorStateFlags = (1u << 23);
    EmuShader::AssignShader(false);
    CHECK(QueueWords() == 3);
    CHECK(QueueWord(0) == 39 && QueueWord(1) == 4);
    CHECK(QueueFloat(2) == 0.25f * 0.8f); // bit11 scale
    // Bit0 cleared for the closet search.
    CHECK(AsTest(curAssignedShader)->programFlags ==
          (0x4 | 0x800 | 0x20 | 0x10));
    // Alpha scales: bit9 -> 0.2, neither -> 0.5, no bit2 ->
    // alpha 1.0.
    ResetQueue();
    curShaderStateFlags = 0x1 | 0x200 | 0x20;
    EmuShader::AssignShader(false);
    CHECK(QueueFloat(2) == 1.0f * 0.2f);
    ResetQueue();
    curShaderStateFlags = 0x1 | 0x20;
    EmuShader::AssignShader(false);
    CHECK(QueueFloat(2) == 1.0f * 0.5f);
    // Bit0 clear + caps on: queue {39,0,0}.
    ResetQueue();
    curShaderStateFlags = 0x20;
    EmuShader::AssignShader(false);
    CHECK(QueueWords() == 3 && QueueWord(1) == 0);
    RQCaps[0xB] = 0;

    // Select: matrices dirty/force, texture matrix bit25.
    EmuShader* s = new EmuShader(0);
    FakeShader* fs = Fake(s);
    g_objMat.dirty = true;
    g_viewMat.dirty = false;
    g_projMat.dirty = true;
    g_globalDirty = false;
    s->Select(false);
    CHECK(EmuShader::curSelectedShader == fs);
    CHECK(fs->mats.size() == 2);
    CHECK(fs->mats[0].id == SCM_ObjectMatrix);
    CHECK(fs->mats[1].id == SCM_ProjectionMatrix);
    CHECK(!g_objMat.dirty && !g_projMat.dirty);
    fs->mats.clear();
    s->Select(true); // force: all three, order obj/view/proj
    CHECK(fs->mats.size() == 3);
    CHECK(fs->mats[0].id == SCM_ObjectMatrix);
    CHECK(fs->mats[1].id == SCM_ViewMatrix);
    CHECK(fs->mats[2].id == SCM_ProjectionMatrix);
    AsTest(s)->programFlags = (1u << 25);
    fs->mats.clear();
    g_objMat.dirty = g_viewMat.dirty = g_projMat.dirty = false;
    s->Select(false);
    CHECK(fs->mats.size() == 1);
    CHECK(fs->mats[0].id == SCM_NormalMatrix);
    CHECK(fs->mats[0].data == g_texMat.arr);

    // Select: envmap/alpha/detail/fog/water/colorInterp/
    // camera/skin.
    detailTilingFactor = 3.0f;
    waterVars[0] = 5.0f;
    colorInterp = 6.0f;
    g_fogDirty = 1;
    g_camDirty = 1;
    g_skinDirty = true;
    g_skinCount = 2;
    AsTest(s)->programFlags = 0x40 | 0x4 | 0x10000 | 0x400 |
                              0x80000 | 0x100000 | 0x40 |
                              0x80;
    fs->vecs.clear();
    fs->bonesCount = -1;
    s->Select(false);
    // EnvMap (0x40, bit5 clear -> halved), Alpha, Detail,
    // FogDist, FogColor, Water, ColorInterp, Camera.
    CHECK(fs->vecs.size() == 8);
    if (fs->vecs.size() == 8) {
        CHECK(fs->vecs[0].id == SCV_EnvMapCoefficient);
        CHECK(fs->vecs[0].v[0] == 1.0f); // 2.0 * 0.5
        CHECK(fs->vecs[1].id == SCV_AlphaModulate);
        CHECK(fs->vecs[1].v[0] == g_alpha);
        CHECK(fs->vecs[2].id == SCV_DetailTilingFactor);
        CHECK(fs->vecs[2].v[0] == 3.0f);
        CHECK(fs->vecs[3].id == SCV_FogDistances);
        CHECK(fs->vecs[4].id == SCV_FogColor);
        CHECK(fs->vecs[5].id == SCV_WaterSpecs);
        CHECK(fs->vecs[6].id == SCV_ColorInterp);
        CHECK(fs->vecs[7].id == SCV_CameraPosition);
    }
    CHECK(g_fogDirty == 0 && g_camDirty == 0);
    CHECK(fs->bonesCount == 2 && fs->bonesData == g_skinMats);
    // EnvMap with bit5 set: not halved. Fog/camera clean and
    // not forced: skipped.
    AsTest(s)->programFlags = 0x40 | 0x20 | 0x400;
    fs->vecs.clear();
    s->Select(false);
    CHECK(fs->vecs.size() == 1);
    CHECK(fs->vecs[0].v[0] == 2.0f);

    // Select lighting: force with no lights -> zero/one/one.
    ResetLights();
    g_ambientDirty = false;
    g_materialDirty = false;
    g_globalDirty = false;
    curEmulatorStateFlags = 0;
    AsTest(s)->programFlags = 0x2 | 0x2000 | 0x4000 | 0x8000;
    fs->vecs.clear();
    g_matParamIds.clear();
    s->Select(true);
    // Ambient, L0(1,2,3), L1(4,5), L2(6,7), Emissive,
    // MatAmbient, MatDiffuse (0xE000 bits set).
    CHECK(fs->vecs.size() == 11);
    if (fs->vecs.size() == 11) {
        CHECK(fs->vecs[0].id == SCV_AmbientLightColor);
        CHECK(fs->vecs[1].id == 1 && fs->vecs[1].v[2] == 0.0f &&
              fs->vecs[1].v[3] == 1.0f); // zero
        CHECK(fs->vecs[2].id == 2 && fs->vecs[2].v[2] == 1.0f);
        CHECK(fs->vecs[3].id == 3 && fs->vecs[3].v[2] == 1.0f);
        CHECK(fs->vecs[4].id == 4 && fs->vecs[5].id == 5);
        CHECK(fs->vecs[6].id == 6 && fs->vecs[7].id == 7);
        CHECK(fs->vecs[8].id == SCV_MaterialEmissive);
        CHECK(fs->vecs[9].id == SCV_MaterialAmbient);
        CHECK(fs->vecs[10].id == SCV_MaterialDiffuse);
    }
    CHECK(g_matParamIds.size() == 3);
    CHECK(!g_materialDirty);
    CHECK(fs->colorData == g_globalColor);
    CHECK(!g_globalDirty);

    // Select lighting: dirty light values, not forced.
    ResetLights();
    FakeLight light0{};
    light0.dirty = 1;
    light0.vec14[0] = 1; light0.vec14[1] = 2; light0.vec14[2] = 3;
    light0.vec34[0] = 10; light0.vec34[1] = 20;
    light0.vec34[2] = 30;
    light0.field40 = 40;
    g_byType[0] = &light0;
    g_ambientDirty = true;
    g_materialDirty = true;
    g_globalDirty = true;
    AsTest(s)->programFlags = 0x2 | 0x2000 | 0x8;
    fs->vecs.clear();
    fs->colorData = nullptr;
    g_matParamIds.clear();
    s->Select(false);
    // Ambient, L0 ids 1/2/3 (3 = vec34 * -0.2), MatAmbient,
    // MatDiffuse (0x2000 is in the 0xE000 mask; bit3 skips
    // emissive).
    CHECK(fs->vecs.size() == 6);
    if (fs->vecs.size() == 6) {
        CHECK(fs->vecs[1].v[0] == 1.0f);
        CHECK(fs->vecs[2].v[0] == 10.0f);
        CHECK(fs->vecs[3].v[0] == 10.0f * -0.2f);
        CHECK(fs->vecs[3].v[2] == 30.0f * -0.2f);
        CHECK(fs->vecs[4].id == SCV_MaterialAmbient);
        CHECK(fs->vecs[5].id == SCV_MaterialDiffuse);
    }
    CHECK(!light0.dirty);
    CHECK(!g_ambientDirty && !g_materialDirty && !g_globalDirty);
    CHECK(fs->colorData == g_globalColor);
    // Clean light + clean ambient/material/global: nothing.
    fs->vecs.clear();
    fs->colorData = nullptr;
    s->Select(false);
    CHECK(fs->vecs.empty());
    CHECK(fs->colorData == nullptr);
    // Global color gated by emulator bit23.
    g_globalDirty = true;
    curEmulatorStateFlags = (1u << 23);
    s->Select(false);
    CHECK(fs->colorData == nullptr);
    CHECK(g_globalDirty); // not cleared
    curEmulatorStateFlags = 0;

    // Select force + bit9: directional colour + diffuse alpha.
    DirectionalLightColourFromDay[0] = 0.5f;
    AsTest(s)->programFlags = 0x200 | 0x4;
    fs->vecs.clear();
    s->Select(true);
    // AlphaModulate (bit2), CameraPosition (bit9 is in the
    // camera mask), Ambient=directional, MatAmbient.
    CHECK(fs->vecs.size() == 4);
    if (fs->vecs.size() == 4) {
        CHECK(fs->vecs[1].id == SCV_CameraPosition);
        CHECK(fs->vecs[2].id == SCV_AmbientLightColor);
        CHECK(fs->vecs[2].v[0] == 0.5f);
        CHECK(fs->vecs[3].id == SCV_MaterialAmbient);
        CHECK(fs->vecs[3].v[0] == 1.0f &&
              fs->vecs[3].v[3] == g_alpha);
    }

    delete s;
    delete a;
    delete c;
    delete d;
    if (failures == 0)
        std::printf("test_emu_shader: all checks passed\n");
    return failures ? 1 : 0;
}
