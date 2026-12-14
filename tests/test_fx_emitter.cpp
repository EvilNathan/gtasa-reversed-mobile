// Host tests for FxEmitterBP_c. Symbols already reversed
// elsewhere (List_c, FxSystem_c, FxManager_c methods, g_fx,
// g_fxMan) are stubbed weak at the front; unreversed
// externals are stubbed strong. No libc/std::/new/delete or
// FxEmitterBP_c vtable/typeinfo stubs.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Fx/FxEmitter.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- recording state ------------------------------------------
static int returnParticleCalls = 0;
static int matrixCreateCalls = 0;
static int matrixDestroyCalls = 0;
static RwMatrixTag poolMatrix;
static int smokeAddCalls = 0;
static FxPrtMult_c lastSmokeMult;
static int renderBeginCalls = 0;
static int renderEndCalls = 0;
static int renderAddTriCalls = 0;
static int lastTriR = -1, lastTriG = -1, lastTriB = -1,
           lastTriA = -1;
static std::vector<int> renderStates;
static std::vector<uintptr_t> renderStateValues;
static RenderInfo_t renderInfoTemplate;
static float movementRot[4] = {0, 0, 0, 0};
static uint8 movementFloat = 0, movementUnderwater = 0;
static uint8 waterHit = 0;
static float waterLevelValue = 0.0f;
static int baseLoadCalls = 0;
static std::vector<std::string> fileLines;
static unsigned long fileLinePos = 0;
static std::vector<std::string> textureReads;
static int textureReadFailures = 0;
static void* poolAllocPtr = nullptr;
static int32 poolAllocSize = -1, poolAllocAlign = -1;

asm(".globl g_fxMan\n.data\ng_fxMan:\n.zero 512\n.text");
asm(".globl g_fx\n.data\ng_fx:\n.zero 512\n.text");
extern uint8 test_g_fxMan[] asm("g_fxMan");
extern uint8 test_g_fx[] asm("g_fx");

// --- weak stubs: already reversed -----------------------------
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
__attribute__((weak)) List_c::~List_c() {}
__attribute__((weak)) int32 List_c::AddItem(ListItem_c* item) {
    int32 old = m_numItems;
    item->m_prev = nullptr;
    item->m_next = m_head;
    if (m_head) {
        m_head->m_prev = item;
    } else {
        m_tail = item;
    }
    m_head = item;
    ++m_numItems;
    return old;
}
__attribute__((weak)) int32 List_c::RemoveItem(ListItem_c* item) {
    int32 old = m_numItems;
    if (item->m_prev) {
        item->m_prev->m_next = item->m_next;
    } else {
        m_head = item->m_next;
    }
    if (item->m_next) {
        item->m_next->m_prev = item->m_prev;
    } else {
        m_tail = item->m_prev;
    }
    --m_numItems;
    return old;
}
__attribute__((weak)) int32 List_c::GetNumItems() {
    return m_numItems;
}

__attribute__((weak)) FxSystem_c::FxSystem_c() {
    std::memset(reinterpret_cast<char*>(this), 0, sizeof(*this));
}
__attribute__((weak)) FxSystem_c::~FxSystem_c() {}
__attribute__((weak)) void
FxSystem_c::GetCompositeMatrix(RwMatrixTag* matrix) {
    *matrix = {};
    matrix->right.x = matrix->up.y = matrix->at.z = 1.0f;
    matrix->pos = {10.0f, 0.0f, 0.0f};
}
__attribute__((weak)) void FxSystem_c::AddParticle(
    RwV3d*, RwV3d*, float, FxPrtMult_c* mult, float, float,
    float, uint8) {
    ++smokeAddCalls;
    lastSmokeMult = *mult;
}

__attribute__((weak)) RwMatrixTag* FxManCreateStub(void*)
    asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
__attribute__((weak)) RwMatrixTag* FxManCreateStub(void*) {
    ++matrixCreateCalls;
    return &poolMatrix;
}
__attribute__((weak)) void FxManDestroyStub(void*, RwMatrixTag*)
    asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");
__attribute__((weak)) void FxManDestroyStub(void*, RwMatrixTag*) {
    ++matrixDestroyCalls;
}
__attribute__((weak)) void FxManReturnStub(void*, FxEmitterPrt_c*)
    asm("_ZN11FxManager_c14ReturnParticleEP14FxEmitterPrt_c");
__attribute__((weak)) void FxManReturnStub(void*,
                                          FxEmitterPrt_c*) {
    ++returnParticleCalls;
}

// --- strong stubs: not yet reversed ---------------------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}

FxPrimBP_c::FxPrimBP_c() {
    m_texturePtr = m_texturePtr2 = m_texturePtr3 =
        m_texturePtr4 = nullptr;
}
FxPrimBP_c::~FxPrimBP_c() {}
uint8 FxPrimBP_c::Load(unsigned long long, int32, FxName32_t*) {
    ++baseLoadCalls;
    return 1;
}
uint8 FxPrimBP_c::LoadTextures(FxName32_t*, int32) { return 0; }
FxPrim_c* FxPrimBP_c::CreateInstance() { return nullptr; }
int32 FxPrimBP_c::Update(float) { return 0; }
void FxPrimBP_c::Render(RwCamera*, uint32, float, uint8) {}
uint8 FxPrimBP_c::FreePrtFromPrim(FxSystem_c*) { return 0; }
RwMatrixTag* FxPrimBP_c::GetRWMatrix(RwMatrixTag* m) { return m; }

FxPrim_c::FxPrim_c()
    : m_bpPtr(nullptr), m_fxSysPtr(nullptr), m_enabled(1) {}
FxPrim_c::~FxPrim_c() {}
uint8 FxPrim_c::Init(FxPrimBP_c*, FxSystem_c*) { return 0; }
void FxPrim_c::Update(float, float) {}
void FxPrim_c::Reset() {}
void FxPrim_c::AddParticle(RwV3d*, RwV3d*, float, FxPrtMult_c*,
                           float, float, uint8) {}
void FxPrim_c::AddParticle(RwMatrixTag*, RwV3d*, float,
                           FxPrtMult_c*, float, float, uint8) {}
void FxPrim_c::Enable(uint8 enable) { m_enabled = enable; }

FxInfo_c::~FxInfo_c() {}
uint8 FxInfo_c::Load(unsigned long long, int32) { return 0; }
void FxInfo_c::GetValue(float, float, float, float, uint8,
                        void*) {}

FxSystemBP_c::FxSystemBP_c() { std::memset(reinterpret_cast<char*>(this), 0, sizeof(*this)); }
FxSystemBP_c::~FxSystemBP_c() {}

FxPrtMult_c::FxPrtMult_c()
    : m_red(0), m_green(0), m_blue(0), m_alpha(0), m_size(0),
      m_rot(0), m_life(0) {}
FxPrtMult_c::FxPrtMult_c(float r, float g, float b, float a,
                         float s, float rot, float life)
    : m_red(r), m_green(g), m_blue(b), m_alpha(a), m_size(s),
      m_rot(rot), m_life(life) {}

void FxInfoManager_c::ProcessMovementInfo(float, float, float,
                                          float, uint8,
                                          MovementInfo_t* info) {
    std::memcpy(info->rot, movementRot, sizeof(info->rot));
    info->hasFloatInfo = movementFloat;
    info->hasUnderwaterInfo = movementUnderwater;
}
void FxInfoManager_c::ProcessRenderInfo(float, float, float,
                                        float, uint8,
                                        RenderInfo_t* info) {
    *info = renderInfoTemplate;
}
void FxInfoManager_c::ProcessEmissionInfo(float, float, float,
                                          uint8, void*) {}
uint8 FxInfoManager_c::Load(unsigned long long, int32) {
    return 0;
}
FxInfo_c* FxInfoManager_c::AddFxInfo(int32) { return nullptr; }

uint8 WaterStub(float, float, float, float* level, bool, void*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
uint8 WaterStub(float, float, float, float* level, bool, void*) {
    *level = waterLevelValue;
    return waterHit;
}

void RenderBeginStub(RwRaster*, RwMatrixTag*, uint32)
    asm("_Z11RenderBeginP8RwRasterP11RwMatrixTagj");
void RenderBeginStub(RwRaster*, RwMatrixTag*, uint32) {
    ++renderBeginCalls;
}
void RenderEndStub() asm("_Z9RenderEndv");
void RenderEndStub() { ++renderEndCalls; }
void RenderAddTriStub(float, float, float, float, float, float,
                      float, float, float, float, float, float,
                      float, float, float, int32 r, int32 g,
                      int32 b, int32 a, int32, int32, int32,
                      int32, int32, int32, int32, int32)
    asm("_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii");
void RenderAddTriStub(float, float, float, float, float, float,
                      float, float, float, float, float, float,
                      float, float, float, int32 r, int32 g,
                      int32 b, int32 a, int32, int32, int32,
                      int32, int32, int32, int32, int32) {
    ++renderAddTriCalls;
    lastTriR = r;
    lastTriG = g;
    lastTriB = b;
    lastTriA = a;
}
int32 RwRenderStateSetStub(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 RwRenderStateSetStub(int32 state, void* value) {
    renderStates.push_back(state);
    renderStateValues.push_back(
        reinterpret_cast<uintptr_t>(value));
    return 1;
}
RwV3d* RwV3dNormalizeStub(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RwV3d* RwV3dNormalizeStub(RwV3d* out, const RwV3d* in) {
    float len = std::sqrt(in->x * in->x + in->y * in->y +
                          in->z * in->z);
    *out = {in->x / len, in->y / len, in->z / len};
    return out;
}
RwV3d* RwV3dTransformPointsStub(RwV3d* out, const RwV3d* in,
                                int32, const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
RwV3d* RwV3dTransformPointsStub(RwV3d* out, const RwV3d* in,
                                int32, const RwMatrixTag* matrix) {
    *out = {in->x + matrix->pos.x, in->y + matrix->pos.y,
            in->z + matrix->pos.z};
    return out;
}
float RwV3dLengthStub(const RwV3d* v)
    asm("_Z11RwV3dLengthPK5RwV3d");
float RwV3dLengthStub(const RwV3d* v) {
    return std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}
static int fakeRaster;
static int fakeTextureStorage[8];
RwTexture* RwTextureReadStub(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* RwTextureReadStub(const char* name, const char* mask) {
    textureReads.push_back(std::string(name) + "|" +
                           (mask ? mask : "(null)"));
    if (textureReadFailures > 0) {
        --textureReadFailures;
        return nullptr;
    }
    fakeTextureStorage[0] =
        static_cast<int>(reinterpret_cast<uintptr_t>(&fakeRaster));
    return reinterpret_cast<RwTexture*>(fakeTextureStorage);
}
uint8 ReadLineStub(unsigned long long, char* buf, int32)
    asm("_Z8ReadLineyPci");
uint8 ReadLineStub(unsigned long long, char* buf, int32) {
    std::strcpy(buf, fileLines[fileLinePos++].c_str());
    return 1;
}
uint8* GetMemStub(void* pool, int32 size, int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
uint8* GetMemStub(void* pool, int32 size, int32 align) {
    poolAllocPtr = pool;
    poolAllocSize = size;
    poolAllocAlign = align;
    static uint8 mem[256];
    return mem;
}

int32 blendStub[16] asm("g_blendFunctions") = {100, 101, 102, 103};
float sinTable[256] asm("_ZN6CMaths11ms_SinTableE");
asm(".globl TheCamera\n.data\nTheCamera:\n.zero 8192\n.text");
float timeStepStub asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
asm(".globl _ZTV11FxEmitter_c\n.data\n_ZTV11FxEmitter_c:\n"
    ".zero 128\n.text");

// --- fixtures ---------------------------------------------------
struct Fixture {
    FxEmitterBP_c bp;
    FxSystemBP_c systemBp;
    FxSystem_c system;
    FxEmitterPrt_c particle;
    uint8 cameraStorage[64];
    uint8 frameStorage[128];
    int rasterStorage;
    int textureStorage[2];

    Fixture() {
        std::memset(cameraStorage, 0, sizeof(cameraStorage));
        std::memset(frameStorage, 0, sizeof(frameStorage));
        At<void*>(cameraStorage, 0x8) = frameStorage;
        RwMatrixTag& camMat = At<RwMatrixTag>(frameStorage, 0x20);
        camMat.right = {1, 0, 0};
        camMat.up = {0, 1, 0};
        camMat.at = {0, 0, 1};
        camMat.pos = {0, 0, -10};
        textureStorage[0] =
            static_cast<int>(reinterpret_cast<uintptr_t>(
                &rasterStorage));
        bp.m_texturePtr =
            reinterpret_cast<RwTexture*>(textureStorage);
        bp.m_alphaOn = 0;
        bp.m_srcBlendId = 2;
        bp.m_dstBlendId = 3;
        bp.m_hasHeatHazeFxInfo = 0;
        bp.m_fxInfoMan.m_numFxInfos = 0;
        bp.m_fxInfoMan.m_fxInfoPtrs = nullptr;
        systemBp.m_length = 10.0f;
        system.m_bpPtr = &systemBp;
        system.m_playStatus = 0;
        system.m_killStatus = 0;
        system.m_currTime = 1.0f;
        system.m_timeMult_ui16 = 1000;
        std::memset(reinterpret_cast<char*>(&particle), 0, sizeof(particle));
        particle.m_life = 10.0f;
        particle.m_currLife = 0.0f;
        particle.m_pos = {0, 0, 0};
        particle.m_vel = {1, 0, 0};
        particle.m_fxSysPtr = &system;
        particle.m_multR = particle.m_multG = particle.m_multB =
            particle.m_multA = particle.m_multSize =
                particle.m_multRot = 0xFF;
        particle.m_brightness = 200;
        particle.m_zRot = 0xFF;
        std::memset(reinterpret_cast<char*>(&renderInfoTemplate), 0,
                    sizeof(renderInfoTemplate));
        renderInfoTemplate.colour = {255, 128, 0, 200};
        renderInfoTemplate.size = {1.0f, 1.0f};
        renderInfoTemplate.spriteRect = {0.5f, -0.5f, 0.5f,
                                         -0.5f};
        renderInfoTemplate.smokeType = -1;
        renderBeginCalls = renderEndCalls = renderAddTriCalls = 0;
        renderStates.clear();
        renderStateValues.clear();
        returnParticleCalls = 0;
        test_g_fxMan[0x110] = 0;
    }
    RwCamera* Camera() {
        return reinterpret_cast<RwCamera*>(cameraStorage);
    }
};

int main() {
    for (int i = 0; i < 256; ++i) {
        sinTable[i] = std::sin(i * 6.2831853f / 256.0f);
    }

    // ctor / operator new / CreateInstance
    {
        FxEmitterBP_c bp;
        CHECK(bp.m_type == 0);
        CHECK(bp.m_texturePtr == nullptr);
        CHECK(bp.m_particleList.GetNumItems() == 0);
        void* mem = FxEmitterBP_c::operator new(0x78);
        CHECK(mem != nullptr);
        CHECK(poolAllocPtr == test_g_fxMan + 0x100);
        CHECK(poolAllocSize == 0x78 && poolAllocAlign == 4);
        FxPrim_c* prim = bp.CreateInstance();
        CHECK(prim->m_enabled == 1);
        CHECK(prim->m_bpPtr == nullptr);
        // vtable swapped to FxEmitter_c's (stubbed zero table)
        CHECK(At<void*>(prim, 0) != nullptr);
        ::operator delete(prim);
    }

    // UpdateParticle: move, death, rotation, water
    {
        Fixture f;
        movementRot[0] = movementRot[1] = movementRot[2] =
            movementRot[3] = 0;
        movementFloat = movementUnderwater = 0;
        CHECK(f.bp.UpdateParticle(2.0f, &f.particle) == 0);
        CHECK_NEAR(f.particle.m_currLife, 2.0f);
        CHECK_NEAR(f.particle.m_pos.x, 2.0f);
        CHECK(f.bp.UpdateParticle(20.0f, &f.particle) == 1);

        f.particle.m_currLife = 0;
        f.particle.m_currRot = 0;
        f.particle.m_multRot = 255;
        f.particle.m_randR = 255;
        movementRot[0] = 10.0f;
        movementRot[1] = 20.0f;
        CHECK(f.bp.UpdateParticle(1.0f, &f.particle) == 0);
        CHECK_NEAR(f.particle.m_currRot, 20.0f);
        movementRot[0] = movementRot[1] = 0;
        movementRot[2] = 10.0f;
        movementRot[3] = 20.0f;
        CHECK(f.bp.UpdateParticle(1.0f, &f.particle) == 0);
        CHECK_NEAR(f.particle.m_currRot, 0.0f);

        movementRot[2] = movementRot[3] = 0;
        movementFloat = 1;
        waterHit = 1;
        waterLevelValue = 5.0f;
        f.particle.m_pos.z = 0.0f;
        f.particle.m_currLife = 0;
        CHECK(f.bp.UpdateParticle(0.1f, &f.particle) == 0);
        CHECK_NEAR(f.particle.m_pos.z, 5.0f);
        movementFloat = 0;
        movementUnderwater = 1;
        f.particle.m_pos.z = 6.0f;
        CHECK(f.bp.UpdateParticle(0.1f, &f.particle) == 1);
        waterHit = 0;
        CHECK(f.bp.UpdateParticle(0.1f, &f.particle) == 1);
        movementUnderwater = 0;
    }

    // Update: count, paused skip, killStatus un-kill, freeing
    {
        Fixture f;
        f.bp.m_particleList.AddItem(&f.particle);
        f.system.m_playStatus = 2;
        f.system.m_killStatus = 3;
        CHECK(f.bp.Update(1.0f) == 1);
        CHECK(f.system.m_killStatus == 2);
        CHECK_NEAR(f.particle.m_currLife, 0.0f);
        f.system.m_playStatus = 0;
        f.particle.m_currLife = 100.0f;
        CHECK(f.bp.Update(1.0f) == 1); // pre-loop count
        CHECK(f.bp.m_particleList.GetNumItems() == 0);
        CHECK(returnParticleCalls == 1);
    }

    // IsFxInfoPresent / FreePrtFromPrim
    {
        Fixture f;
        FxInfo_c infos[2];
        infos[0].m_type = 0x1234;
        infos[1].m_type = 0x4008;
        FxInfo_c* ptrs[2] = {&infos[0], &infos[1]};
        f.bp.m_fxInfoMan.m_numFxInfos = 2;
        f.bp.m_fxInfoMan.m_fxInfoPtrs = ptrs;
        CHECK(f.bp.IsFxInfoPresent(0x4008) == 1);
        CHECK(f.bp.IsFxInfoPresent(0x9999) == 0);
        f.bp.m_particleList.AddItem(&f.particle);
        FxSystem_c other;
        CHECK(f.bp.FreePrtFromPrim(&other) == 0);
        CHECK(f.bp.FreePrtFromPrim(&f.system) == 1);
        CHECK(returnParticleCalls == 1);
        CHECK(f.bp.m_particleList.GetNumItems() == 0);
    }

    // Load: lod fixed point, base called
    {
        Fixture f;
        fileLines = {"lodStart 1.5", "lodEnd 2.25"};
        fileLinePos = 0;
        baseLoadCalls = 0;
        CHECK(f.bp.Load(123, 100, nullptr) == 1);
        CHECK(baseLoadCalls == 1);
        CHECK(f.bp.m_lodStart_ui16 == 96);
        CHECK(f.bp.m_lodEnd_ui16 == 144);
    }

    // LoadTextures: version gate, NULL skip, mask fallback
    {
        Fixture f;
        FxName32_t names[4];
        std::strcpy(names[0].m_name, "tex1");
        std::strcpy(names[1].m_name, "NULL");
        std::strcpy(names[2].m_name, "tex3");
        std::strcpy(names[3].m_name, "tex4");
        textureReads.clear();
        textureReadFailures = 1; // first read fails -> fallback
        f.bp.m_texturePtr2 = reinterpret_cast<RwTexture*>(1);
        CHECK(f.bp.LoadTextures(names, 101) == 1);
        CHECK(textureReads.size() == 2);
        CHECK(textureReads[0] == "tex1|tex1m");
        CHECK(textureReads[1] == "tex1|(null)");
        textureReads.clear();
        CHECK(f.bp.LoadTextures(names, 102) == 1);
        CHECK(textureReads.size() == 3); // tex1, tex3, tex4
        CHECK(f.bp.m_texturePtr2 ==
              reinterpret_cast<RwTexture*>(1)); // NULL untouched
        CHECK(f.bp.m_texturePtr3 != nullptr);
    }

    // Render: heat-haze info suppresses, sets found flag
    {
        Fixture f;
        FxInfo_c info;
        info.m_type = 0x4008;
        FxInfo_c* ptrs[1] = {&info};
        f.bp.m_fxInfoMan.m_numFxInfos = 1;
        f.bp.m_fxInfoMan.m_fxInfoPtrs = ptrs;
        f.bp.m_particleList.AddItem(&f.particle);
        f.bp.Render(f.Camera(), 0, 1.0f, 0);
        CHECK(test_g_fxMan[0x110] == 1);
        CHECK(renderAddTriCalls == 0);
        // heatHaze stage without m_hasHeatHazeFxInfo: nothing
        f.bp.Render(f.Camera(), 0, 1.0f, 1);
        CHECK(renderAddTriCalls == 0);
    }

    // Render: normal quad, blend states, colour
    {
        Fixture f;
        f.bp.m_particleList.AddItem(&f.particle);
        f.bp.Render(f.Camera(), 0, 1.0f, 0);
        CHECK(renderBeginCalls == 1 && renderEndCalls == 1);
        CHECK(renderAddTriCalls == 2);
        CHECK(renderStates.size() == 3);
        CHECK(renderStates[0] == 12 && renderStateValues[0] == 0);
        CHECK(renderStateValues[1] == 101); // blend[1]
        CHECK(renderStateValues[2] == 100); // blend[0]
        CHECK(lastTriR == 255 && lastTriG == 128 &&
              lastTriB == 0);
        CHECK(lastTriA > 0 && lastTriA <= 200);
    }

    // Render: alphaOn blend ids + smoke spawn
    {
        Fixture f;
        f.bp.m_alphaOn = 1;
        renderInfoTemplate.smokeType = 0;
        renderInfoTemplate.smokeRed = 255;
        renderInfoTemplate.smokeAlpha = 128;
        renderInfoTemplate.smokeBright = 0;
        renderInfoTemplate.smokeSize = 2.0f;
        renderInfoTemplate.smokeTime = 3.0f;
        FxSystem_c smoke;
        At<FxSystem_c*>(test_g_fx, 0x40) = &smoke;
        smokeAddCalls = 0;
        f.bp.m_particleList.AddItem(&f.particle);
        f.bp.Render(f.Camera(), 0, 1.0f, 0);
        CHECK(renderStateValues[1] == 102); // blend[src=2]
        CHECK(renderStateValues[2] == 103); // blend[dst=3]
        CHECK(smokeAddCalls == 1);
        CHECK_NEAR(lastSmokeMult.m_red, 1.0f);
        CHECK_NEAR(lastSmokeMult.m_size, 2.0f);
        CHECK_NEAR(lastSmokeMult.m_life, 3.0f);
    }

    // RenderHeatHaze: fixed states, black quad with alpha
    {
        Fixture f;
        f.bp.m_particleList.AddItem(&f.particle);
        f.bp.RenderHeatHaze(f.Camera(), 0, 1.0f);
        CHECK(renderAddTriCalls == 2);
        CHECK(renderStateValues[0] == 1);
        CHECK(renderStateValues[1] == 5);
        CHECK(renderStateValues[2] == 2);
        CHECK(lastTriR == 0 && lastTriG == 0 && lastTriB == 0);
        CHECK(lastTriA == 200);
    }

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all FxEmitterBP_c tests passed\n");
    return 0;
}
