// Host tests for FxInfoManager_c (Fx/FxInfoManager.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem) are stubbed weak at the front,
// out-of-line; the not-yet-reversed FxInfo subclasses, interp
// infos and ReadLine are stubbed strong, mimicking the ctor
// bodies inlined in the original AddFxInfo (m_type,
// m_numAttribs, m_keys pool allocation). No libc/std::/new/
// delete or vtable/typeinfo stubs, no vptr asserts.
// Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoManager.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere ----
__attribute__((weak)) alignas(16) uint8 g_fxManStorage[0x118]
    asm("g_fxMan");

static uint8 poolBuffer[65536];
static int poolUsed = 0;
static int getMemCalls = 0;
static int32 getMemSize[256];
static int32 getMemAlign[256];
static void* getMemPool[256];

__attribute__((weak)) uint8* FxMemoryPool_c::GetMem(int32 size,
                                                    int32 align) {
    getMemPool[getMemCalls] = this;
    getMemSize[getMemCalls] = size;
    getMemAlign[getMemCalls] = align;
    ++getMemCalls;
    if (align > 1)
        poolUsed = (poolUsed + align - 1) / align * align;
    uint8* p = poolBuffer + poolUsed;
    poolUsed += size;
    return p;
}

static void ResetPool() {
    std::memset(poolBuffer, 0, sizeof(poolBuffer));
    poolUsed = 0;
    getMemCalls = 0;
}

// ---- strong stubs: interp infos (bodies match the originals:
// ctor zeroes m_looped/m_times/m_keys only) ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInterpInfoFloat_c::FxInterpInfoFloat_c() : m_keys(nullptr) {}
FxInterpInfoFloat_c::~FxInterpInfoFloat_c() {}
void FxInterpInfoFloat_c::Load(unsigned long long) {}
void FxInterpInfoFloat_c::GetVal(float*, float) {}
float FxInterpInfoFloat_c::GetVal(int32, float, float) { return 0.0f; }
FxInterpInfoU255_c::FxInterpInfoU255_c() : m_keys(nullptr) {}
FxInterpInfoU255_c::~FxInterpInfoU255_c() {}
void FxInterpInfoU255_c::Load(unsigned long long) {}
void FxInterpInfoU255_c::GetVal(float*, float) {}
FxInterpInfo32_c::FxInterpInfo32_c() : m_keys(nullptr) {}
FxInterpInfo32_c::~FxInterpInfo32_c() {}
void FxInterpInfo32_c::Load(unsigned long long) {}
void FxInterpInfo32_c::GetVal(float*, float) {}
FxInterpInfo255_c::FxInterpInfo255_c() : m_keys(nullptr) {}
FxInterpInfo255_c::~FxInterpInfo255_c() {}
void FxInterpInfo255_c::Load(unsigned long long) {}
void FxInterpInfo255_c::GetVal(float*, float) {}

// ---- strong stubs: FxInfo subclasses + ReadLine ----
FxInfo_c::~FxInfo_c() {}

static int loadCalls = 0;
static uint16 loadTypes[64];
static unsigned long long loadFile = 0;
static int32 loadVersion = -1;

static int getValueCalls = 0;
static uint16 getValueTypes[64];
static float getValueArgs[64][4];
static uint8 getValueFlag[64];
static void* getValueOut[64];
static FxInfoManager_c* mutateManager = nullptr;

static void RecordLoad(FxInfo_c* self, unsigned long long file,
                       int32 version) {
    loadTypes[loadCalls++] = self->m_type;
    loadFile = file;
    loadVersion = version;
}
static void RecordGetValue(FxInfo_c* self, float a, float b, float c,
                           float d, uint8 flag, void* out) {
    getValueTypes[getValueCalls] = self->m_type;
    getValueArgs[getValueCalls][0] = a;
    getValueArgs[getValueCalls][1] = b;
    getValueArgs[getValueCalls][2] = c;
    getValueArgs[getValueCalls][3] = d;
    getValueFlag[getValueCalls] = flag;
    getValueOut[getValueCalls] = out;
    ++getValueCalls;
    if (mutateManager) // bound re-read quirk probe
        mutateManager->m_movementOffset = 1;
}

#define FX_INFO_STUB(name, type, attribs)                              \
    name::name() {                                                     \
        m_type = type;                                                 \
        m_interpInfo.m_numAttribs = attribs;                           \
        if (attribs)                                                   \
            m_interpInfo.m_keys =                                      \
                reinterpret_cast<decltype(m_interpInfo.m_keys)>(       \
                    reinterpret_cast<FxMemoryPool_c*>(                 \
                        g_fxManStorage + 0x100)                        \
                        ->GetMem(attribs * 8, 4));                     \
    }                                                                  \
    name::~name() {}                                                   \
    void name::Load(unsigned long long file, int32 version) {          \
        RecordLoad(this, file, version);                               \
    }                                                                  \
    void name::GetValue(float a, float b, float c, float d,            \
                        uint8 flag, void* out) {                       \
        RecordGetValue(this, a, b, c, d, flag, out);                   \
    }

FX_INFO_STUB(FxInfoEmRate_c, 0x1001, 1)
FX_INFO_STUB(FxInfoEmSize_c, 0x1004, 7)
FX_INFO_STUB(FxInfoEmSpeed_c, 0x1008, 2)
FX_INFO_STUB(FxInfoEmDir_c, 0x1010, 3)
FX_INFO_STUB(FxInfoEmAngle_c, 0x1020, 2)
FX_INFO_STUB(FxInfoEmLife_c, 0x1040, 2)
FX_INFO_STUB(FxInfoEmPos_c, 0x1080, 3)
FX_INFO_STUB(FxInfoEmWeather_c, 0x1100, 4)
FX_INFO_STUB(FxInfoEmRotation_c, 0x1200, 2)
FX_INFO_STUB(FxInfoNoise_c, 0x2001, 1)
FX_INFO_STUB(FxInfoForce_c, 0x2002, 3)
FX_INFO_STUB(FxInfoFriction_c, 0x2004, 1)
FX_INFO_STUB(FxInfoAttractPt_c, 0x2008, 4)
FX_INFO_STUB(FxInfoAttractLine_c, 0x2010, 7)
FX_INFO_STUB(FxInfoGroundCollide_c, 0x2020, 3)
FX_INFO_STUB(FxInfoWind_c, 0x2040, 1)
FX_INFO_STUB(FxInfoJitter_c, 0x2080, 1)
FX_INFO_STUB(FxInfoRotSpeed_c, 0x2100, 4)
FX_INFO_STUB(FxInfoFloat_c, 0x2200, 0)
FX_INFO_STUB(FxInfoUnderwater_c, 0x2400, 0)
FX_INFO_STUB(FxInfoColour_c, 0x4001, 4)
FX_INFO_STUB(FxInfoSize_c, 0x4002, 4)
FX_INFO_STUB(FxInfoSpriteRect_c, 0x4004, 4)
FX_INFO_STUB(FxInfoHeatHaze_c, 0x4008, 0)
FX_INFO_STUB(FxInfoTrail_c, 0x4010, 2)
FX_INFO_STUB(FxInfoFlat_c, 0x4020, 9)
FX_INFO_STUB(FxInfoDir_c, 0x4040, 3)
FX_INFO_STUB(FxInfoAnimTexture_c, 0x4080, 1)
FX_INFO_STUB(FxInfoColourRange_c, 0x4100, 7)
FX_INFO_STUB(FxInfoSelfLit_c, 0x4200, 0)
FX_INFO_STUB(FxInfoColourBright_c, 0x4400, 5)
FX_INFO_STUB(FxInfoSmoke_c, 0x8001, 8)
#undef FX_INFO_STUB

static const char* loadLines[64];
static int loadLineCount = 0;
static int loadLineIndex = 0;
static int readLineCalls = 0;

uint8 ReadLineStub(unsigned long long, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
uint8 ReadLineStub(unsigned long long, char* buf, int32 size) {
    ++readLineCalls;
    if (loadLineIndex >= loadLineCount) {
        buf[0] = '\0';
        return 0;
    }
    std::strncpy(buf, loadLines[loadLineIndex++], size - 1);
    buf[size - 1] = '\0';
    return 1;
}

static int8 NumAttribs(FxInfo_c* info) {
    return reinterpret_cast<uint8*>(info)[0x1A];
}
static void* KeysPtr(FxInfo_c* info) {
    void* p;
    std::memcpy(&p, reinterpret_cast<uint8*>(info) + 0x28, sizeof(p));
    return p;
}

int main() {
    FxInfoManager_c man;
    std::memset(static_cast<void*>(&man), 0xAB, sizeof(man));

    // AddFxInfo: all 32 types, factory only (this untouched).
    static const struct {
        int32 type;
        int8 attribs;
    } kTypes[] = {
        {0x1001, 1}, {0x1004, 7}, {0x1008, 2}, {0x1010, 3},
        {0x1020, 2}, {0x1040, 2}, {0x1080, 3}, {0x1100, 4},
        {0x1200, 2}, {0x2001, 1}, {0x2002, 3}, {0x2004, 1},
        {0x2008, 4}, {0x2010, 7}, {0x2020, 3}, {0x2040, 1},
        {0x2080, 1}, {0x2100, 4}, {0x2200, 0}, {0x2400, 0},
        {0x4001, 4}, {0x4002, 4}, {0x4004, 4}, {0x4008, 0},
        {0x4010, 2}, {0x4020, 9}, {0x4040, 3}, {0x4080, 1},
        {0x4100, 7}, {0x4200, 0}, {0x4400, 5}, {0x8001, 8},
    };
    for (const auto& t : kTypes) {
        ResetPool();
        FxInfo_c* info = man.AddFxInfo(t.type);
        CHECK(info != nullptr);
        CHECK(info->m_type == t.type);
        CHECK(NumAttribs(info) == t.attribs);
        CHECK(getMemSize[0] == 0x30 && getMemAlign[0] == 4);
        CHECK(getMemPool[0] == g_fxManStorage + 0x100);
        if (t.attribs) {
            CHECK(getMemCalls == 2);
            CHECK(getMemSize[1] == t.attribs * 8);
            CHECK(KeysPtr(info) != nullptr);
        } else {
            CHECK(getMemCalls == 1); // no m_keys allocation
            CHECK(KeysPtr(info) == nullptr);
        }
    }
    CHECK(reinterpret_cast<uint8*>(&man)[0] == 0xAB); // untouched
    ResetPool();
    CHECK(man.AddFxInfo(0) == nullptr);
    CHECK(man.AddFxInfo(0x1002) == nullptr);
    CHECK(man.AddFxInfo(-1) == nullptr);
    CHECK(getMemCalls == 0);

    // Process* with a hand-built array.
    ResetPool();
    FxInfo_c* infos[5];
    infos[0] = man.AddFxInfo(0x1001);
    infos[1] = man.AddFxInfo(0x2001);
    infos[2] = man.AddFxInfo(0x1004);
    infos[3] = man.AddFxInfo(0x4001);
    infos[4] = man.AddFxInfo(0x8001);
    man.m_numFxInfos = 5;
    man.m_fxInfoPtrs = infos;
    man.m_movementOffset = 3;
    man.m_renderOffset = 3;

    getValueCalls = 0;
    EmissionInfo_t emission;
    std::memset(static_cast<void*>(&emission), 0xAB, sizeof(emission));
    man.ProcessEmissionInfo(1.5f, 2.0f, 3.5f, 1, &emission);
    CHECK(emission.count == 20.0f);
    CHECK(emission.radius == 0.0f && emission.sizeMin.x == 0.0f);
    CHECK(emission.sizeMax.z == 0.0f && emission.speed.x == 0.0f);
    CHECK(emission.dir.x == 0.0f && emission.dir.z == 1.0f);
    CHECK(emission.angle.x == 0.0f && emission.life.x == 1.0f);
    CHECK(emission.life.y == 0.0f && emission.pos.y == 0.0f);
    CHECK(emission.rot[0] == 0.0f && emission.rot[1] == 0.0f);
    CHECK(emission.weather[0] == 0.0f && emission.weather[1] == 2.0f);
    CHECK(emission.weather[2] == 0.0f && emission.weather[3] == 2.0f);
    CHECK(getValueCalls == 2); // 0x1001 + 0x1004, not 0x2001
    CHECK(getValueTypes[0] == 0x1001 && getValueTypes[1] == 0x1004);
    CHECK(getValueArgs[0][0] == 1.5f && getValueArgs[0][1] == 0.0f);
    CHECK(getValueArgs[0][2] == 2.0f && getValueArgs[0][3] == 3.5f);
    CHECK(getValueFlag[0] == 1 && getValueOut[0] == &emission);

    // Bound re-read: callee shrinks m_movementOffset to 1.
    man.m_movementOffset = 3;
    getValueCalls = 0;
    mutateManager = &man;
    man.ProcessEmissionInfo(0.0f, 0.0f, 0.0f, 0, &emission);
    mutateManager = nullptr;
    CHECK(getValueCalls == 1);
    man.m_movementOffset = 1;
    man.m_renderOffset = 3;

    getValueCalls = 0;
    MovementInfo_t movement;
    std::memset(static_cast<void*>(&movement), 0xAB, sizeof(movement));
    man.ProcessMovementInfo(1.0f, 2.0f, 3.0f, 4.0f, 0, &movement);
    CHECK(movement.rot[0] == 0.0f && movement.rot[3] == 0.0f);
    CHECK(movement.hasFloatInfo == 0);
    CHECK(movement.hasUnderwaterInfo == 0);
    CHECK(movement.pos.x != 0.0f); // pos/vel left untouched
    CHECK(getValueCalls == 1 && getValueTypes[0] == 0x2001);
    CHECK(getValueArgs[0][3] == 4.0f);

    getValueCalls = 0;
    RenderInfo_t render;
    std::memset(static_cast<void*>(&render), 0xAB, sizeof(render));
    man.ProcessRenderInfo(1.0f, 2.0f, 3.0f, 4.0f, 1, &render);
    CHECK(render.colour.r == 0xFF && render.colour.a == 0xFF);
    CHECK(render.colour2.r == 0xAB); // untouched
    CHECK(render.colId == 0 && render.size.x == 0.1f);
    CHECK(render.sizeBias.x == 0.0f);
    CHECK(render.spriteRect.x == 0.5f && render.spriteRect.y == -0.5f);
    CHECK(render.trailId == 0 && render.hasAnimTextures == 0);
    CHECK(render.currTexId != 0); // untouched (0xAB)
    CHECK(render.hasHeatHaze == 0 && render.isSelfLit == 0);
    CHECK(render.isFlat == 0 && render.hasDir == 0);
    CHECK(render.useVel == 0 && render.smokeType == -1);
    CHECK(getValueCalls == 2); // 0x4001 + 0x8001 (>= 0x4000)
    CHECK(getValueTypes[0] == 0x4001 && getValueTypes[1] == 0x8001);

    // Load, version >= 1: emission name takes no time-mode line,
    // later names do; offsets latch first movement/render index.
    ResetPool();
    loadCalls = 0;
    readLineCalls = 0;
    loadLineIndex = 0;
    const char* lines1[] = {
        "FX_INFO_MANAGER_DATA:", "FX_NUM_FXINFOS: 3",
        "FX_INFO_EMRATE_DATA:", "end0",
        "FX_INFO_NOISE_DATA:", "FX_TIMEMODE: 0", "end1",
        "FX_INFO_COLOUR_DATA:", "FX_TIMEMODE: 300", "end2",
    };
    loadLines[0] = lines1[0];
    for (int i = 0; i < 10; ++i)
        loadLines[i] = lines1[i];
    loadLineCount = 10;
    FxInfoManager_c loaded;
    loaded.Load(0x1234, 1);
    CHECK(loaded.m_numFxInfos == 3);
    CHECK(loaded.m_movementOffset == 1);
    CHECK(loaded.m_renderOffset == 2);
    CHECK(loadCalls == 3 && loadFile == 0x1234 && loadVersion == 1);
    CHECK(loadTypes[0] == 0x1001 && loadTypes[1] == 0x2001);
    CHECK(loadTypes[2] == 0x4001);
    CHECK(loaded.m_fxInfoPtrs[0]->m_timeModeParticle == 1);
    CHECK(loaded.m_fxInfoPtrs[1]->m_timeModeParticle == 0);
    CHECK(loaded.m_fxInfoPtrs[2]->m_timeModeParticle == 44); // 300 & 0xFF
    CHECK(getMemSize[0] == 24 && getMemAlign[0] == 4); // 3 pointers
    CHECK(readLineCalls == 10);

    // Load, version 0: no time-mode lines are read.
    ResetPool();
    loadCalls = 0;
    readLineCalls = 0;
    loadLineIndex = 0;
    const char* lines0[] = {
        "hdr", "FX_NUM: 2",
        "FX_INFO_NOISE_DATA:", "end0",
        "FX_INFO_SMOKE_DATA:", "end1",
    };
    for (int i = 0; i < 6; ++i)
        loadLines[i] = lines0[i];
    loadLineCount = 6;
    FxInfoManager_c loaded0;
    loaded0.Load(7, 0);
    CHECK(loaded0.m_movementOffset == 0);
    CHECK(loaded0.m_renderOffset == 1); // 0x8001 latches render
    CHECK(loaded0.m_fxInfoPtrs[0]->m_timeModeParticle == 1);
    CHECK(readLineCalls == 6);

    // Load, zero entries: offsets collapse to the count.
    ResetPool();
    loadLineIndex = 0;
    loadLines[0] = "hdr";
    loadLines[1] = "FX_NUM: 0";
    loadLineCount = 2;
    FxInfoManager_c empty;
    empty.Load(7, 1);
    CHECK(empty.m_numFxInfos == 0);
    CHECK(empty.m_movementOffset == 0 && empty.m_renderOffset == 0);
    CHECK(getMemSize[0] == 0);

    // Load, unknown name: slot keeps pool contents and is still
    // dereferenced (pre-fill pool with a fake FxInfo pointer).
    alignas(16) static uint8 fakeStorage[0x30];
    FxInfo_c* fake = new (fakeStorage) FxInfoNoise_c;
    ResetPool();
    for (int i = 0; i < 64; ++i)
        std::memcpy(poolBuffer + i * 8, &fake, sizeof(fake));
    loadCalls = 0;
    loadLineIndex = 0;
    loadLines[0] = "hdr";
    loadLines[1] = "FX_NUM: 1";
    loadLines[2] = "FX_INFO_BOGUS_DATA:";
    loadLineCount = 3;
    FxInfoManager_c unknown;
    unknown.Load(7, 1);
    CHECK(loadCalls == 0);
    CHECK(unknown.m_fxInfoPtrs[0] == fake);
    CHECK(fake->m_timeModeParticle == 1);
    CHECK(unknown.m_movementOffset == 0);
    CHECK(unknown.m_renderOffset == 1);

    if (failures == 0)
        std::printf("test_fx_info_manager: all checks passed\n");
    return failures ? 1 : 0;
}
