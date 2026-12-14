// Host tests for FxSystemBP_c. Symbols already reversed
// elsewhere (FxEmitterBP_c, CKeyGen, g_fxMan) are stubbed weak
// at the front; unreversed externals (ListItem_c, FxPrimBP_c
// dtor, FxMemoryPool_c::GetMem, ReadLine) are stubbed strong.
// No libc/std::/new/delete or vtable/typeinfo stubs.
#include <cstdio>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Fx/FxSystemBP.h"

static int failures = 0;
#define CHECK(cond)                                                 \
    do {                                                            \
        if (!(cond)) {                                              \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,     \
                        #cond);                                     \
            ++failures;                                             \
        }                                                           \
    } while (0)

// --- recording state ------------------------------------------
static std::vector<int> primUpdateIds;
static float lastPrimDelta = -1.0f;
static std::vector<int> primRenderIds;
static uint32 lastRenderUnknown = 999;
static float lastRenderAlpha = -1.0f;
static int lastRenderHeat = -1;
static void* lastRenderCamera = nullptr;
static std::vector<int> primFreeIds;
static uint8 primFreeResult[8] = {};
static std::vector<int> primLoadVersions;
static std::vector<void*> primLoadNames;
static int primLoadFlagFlat = -1;
static int primLoadFlagHeat = -1;
static std::vector<int> primTexVersions;
static std::vector<void*> primTexNames;
static std::vector<int32> isFxInfoTypes;
static std::vector<unsigned long> emitterNewSizes;
static std::string lastHashInput;
static std::vector<int32> poolSizes;
static std::vector<int32> poolAligns;
static std::vector<void*> poolPtrs;
static std::vector<std::string> fileLines;
static unsigned long fileLinePos = 0;
static std::vector<int32> readLineSizes;

extern uint8 g_fxMan[] asm("g_fxMan");
__attribute__((weak)) alignas(16) uint8 g_fxManData[0x118]
    asm("g_fxMan");

// Fake prim BP: no extra members (fits the 0x78 emitter
// allocation); m_type doubles as the recording id.
class TestPrim : public FxPrimBP_c {
public:
    uint8 Load(unsigned long long, int32 version,
               FxName32_t* names) override {
        primLoadVersions.push_back(version);
        primLoadNames.push_back(names);
        uint8* bytes = reinterpret_cast<uint8*>(this);
        primLoadFlagFlat = bytes[0x74];
        primLoadFlagHeat = bytes[0x75];
        return 0;
    }
    uint8 LoadTextures(FxName32_t* names, int32 version) override {
        primTexVersions.push_back(version);
        primTexNames.push_back(names);
        return 0;
    }
    FxPrim_c* CreateInstance() override { return nullptr; }
    int32 Update(float deltaTime) override {
        primUpdateIds.push_back(m_type);
        lastPrimDelta = deltaTime;
        return 7; // must be ignored by FxSystemBP_c::Update
    }
    void Render(RwCamera* camera, uint32 unknown, float alpha,
                uint8 heatHaze) override {
        primRenderIds.push_back(m_type);
        lastRenderCamera = camera;
        lastRenderUnknown = unknown;
        lastRenderAlpha = alpha;
        lastRenderHeat = heatHaze;
    }
    uint8 FreePrtFromPrim(FxSystem_c*) override {
        primFreeIds.push_back(m_type);
        return primFreeResult[m_type & 7];
    }
};

// --- weak stubs: already reversed -----------------------------
__attribute__((weak)) uint32
CKeyGen::GetUppercaseKey(const char* str) {
    lastHashInput = str;
    uint32 hash = 0;
    for (; *str; ++str) {
        hash = hash * 31 + static_cast<uint8>(*str);
    }
    return hash;
}

void* EmitterNewStub(unsigned long size)
    asm("_ZN13FxEmitterBP_cnwEm");
__attribute__((weak)) void* EmitterNewStub(unsigned long size) {
    emitterNewSizes.push_back(size);
    void* mem = ::operator new(size);
    std::memset(mem, 0xAB, size); // dirty: ctor/flags must write
    return mem;
}

void* EmitterCtorStub(void* mem) asm("_ZN13FxEmitterBP_cC1Ev");
__attribute__((weak)) void* EmitterCtorStub(void* mem) {
    TestPrim* prim = new (mem) TestPrim();
    prim->m_type = 99;
    return mem;
}

uint8 IsFxInfoPresentStub(void* emitter, int32 type)
    asm("_ZN13FxEmitterBP_c15IsFxInfoPresentEi");
__attribute__((weak)) uint8 IsFxInfoPresentStub(void*, int32 type) {
    isFxInfoTypes.push_back(type);
    return type == 0x4020 ? 1 : 0;
}

// --- strong stubs: not yet reversed ---------------------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}
// List_c is reversed (Fx/FxList.cpp): weak.
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
__attribute__((weak)) List_c::~List_c() {}
FxPrimBP_c::FxPrimBP_c() {}
FxPrimBP_c::~FxPrimBP_c() {}

alignas(16) static uint8 poolArena[8192];
static unsigned long poolBump = 0;
uint8* PoolGetMemStub(void* pool, int32 size, int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
uint8* PoolGetMemStub(void* pool, int32 size, int32 align) {
    poolPtrs.push_back(pool);
    poolSizes.push_back(size);
    poolAligns.push_back(align);
    poolBump = (poolBump + 15) & ~15ul;
    uint8* mem = poolArena + poolBump;
    poolBump += size > 0 ? size : 0;
    return mem;
}

uint8 ReadLineStub(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
uint8 ReadLineStub(unsigned long long, char* buf, int32 size) {
    readLineSizes.push_back(size);
    if (fileLinePos >= fileLines.size()) {
        buf[0] = '\0';
        return 0;
    }
    std::strncpy(buf, fileLines[fileLinePos++].c_str(), size - 1);
    buf[size - 1] = '\0';
    return 1;
}

static void ResetPool(uint8 fill) {
    std::memset(poolArena, fill, sizeof(poolArena));
    poolBump = 0;
    poolSizes.clear();
    poolAligns.clear();
    poolPtrs.clear();
}

static void ResetFile(std::vector<std::string> lines) {
    fileLines = lines;
    fileLinePos = 0;
    readLineSizes.clear();
}

int main() {
    // --- ctor / operator new / dtor / Unload ---
    ResetPool(0xAB);
    void* mem = FxSystemBP_c::operator new(sizeof(FxSystemBP_c));
    CHECK(poolSizes.size() == 1 && poolSizes[0] == 0x38);
    CHECK(poolAligns[0] == 4);
    CHECK(poolPtrs[0] == g_fxMan + 0x100);
    FxSystemBP_c* bp = new (mem) FxSystemBP_c();
    CHECK(bp->m_prev == nullptr && bp->m_next == nullptr);
    CHECK(bp->m_boundingSphere == nullptr);
    CHECK(bp->GetBoundingSphere() == nullptr);
    bp->m_numFxPrimBPs = 3;
    bp->m_fxPrimBPPtrs =
        reinterpret_cast<FxPrimBP_c**>(static_cast<uintptr_t>(0x1234));
    bp->Unload(); // empty: nothing changes
    CHECK(bp->m_numFxPrimBPs == 3);
    bp->~FxSystemBP_c(); // base only: fields untouched (leak)
    CHECK(bp->m_fxPrimBPPtrs ==
          reinterpret_cast<FxPrimBP_c**>(static_cast<uintptr_t>(0x1234)));

    // --- SetBoundingSphere: only first positive radius ---
    ResetPool(0xAB);
    FxSystemBP_c bp2;
    RwV3d center = {1.0f, 2.0f, 3.0f};
    bp2.SetBoundingSphere(&center, 0.0f);
    bp2.SetBoundingSphere(&center, -1.0f);
    CHECK(bp2.m_boundingSphere == nullptr);
    CHECK(poolSizes.empty());
    bp2.SetBoundingSphere(&center, 2.5f);
    CHECK(poolSizes.size() == 1 && poolSizes[0] == 0x14);
    CHECK(poolAligns[0] == 4 && poolPtrs[0] == g_fxMan + 0x100);
    FxSphere_c* sphere = bp2.GetBoundingSphere();
    CHECK(sphere != nullptr);
    CHECK(sphere->m_center.x == 1.0f && sphere->m_center.y == 2.0f &&
          sphere->m_center.z == 3.0f);
    CHECK(sphere->m_radius == 2.5f);
    CHECK(sphere->m_lastPlaneRejected == 0); // was 0xAB-filled
    RwV3d other = {9.0f, 9.0f, 9.0f};
    bp2.SetBoundingSphere(&other, 5.0f); // ignored entirely
    CHECK(poolSizes.size() == 1);
    CHECK(bp2.GetBoundingSphere() == sphere);
    CHECK(sphere->m_center.x == 1.0f && sphere->m_radius == 2.5f);

    // --- Update / Render / FreePrtFromSystem loops ---
    TestPrim prims[3];
    FxPrimBP_c* primPtrs[3];
    for (int i = 0; i < 3; ++i) {
        prims[i].m_type = static_cast<int8>(i);
        primPtrs[i] = &prims[i];
    }
    FxSystemBP_c bp3;
    bp3.m_numFxPrimBPs = 3;
    bp3.m_fxPrimBPPtrs = primPtrs;
    CHECK(bp3.Update(0.25f) == 0); // prim return 7 ignored
    CHECK(primUpdateIds == std::vector<int>({0, 1, 2}));
    CHECK(lastPrimDelta == 0.25f);
    RwCamera* camera =
        reinterpret_cast<RwCamera*>(static_cast<uintptr_t>(0x5678));
    bp3.Render(camera, 0.75f, 1);
    CHECK(primRenderIds == std::vector<int>({0, 1, 2}));
    CHECK(lastRenderCamera == camera);
    CHECK(lastRenderUnknown == 0);
    CHECK(lastRenderAlpha == 0.75f && lastRenderHeat == 1);
    primFreeResult[0] = 0;
    primFreeResult[1] = 1;
    primFreeResult[2] = 1;
    CHECK(bp3.FreePrtFromSystem(nullptr) == 1);
    CHECK(primFreeIds == std::vector<int>({0, 1})); // short-circuit
    primFreeResult[1] = 0;
    primFreeResult[2] = 0;
    primFreeIds.clear();
    CHECK(bp3.FreePrtFromSystem(nullptr) == 0);
    CHECK(primFreeIds == std::vector<int>({0, 1, 2}));
    bp3.m_numFxPrimBPs = 0;
    primUpdateIds.clear();
    CHECK(bp3.Update(1.0f) == 0 && primUpdateIds.empty());
    bp3.m_numFxPrimBPs = -2;
    CHECK(bp3.Update(1.0f) == 0 && primUpdateIds.empty());

    // --- Load, version 109 (all branches), 2 emitter prims ---
    ResetPool(0xAB);
    primLoadVersions.clear();
    primLoadNames.clear();
    primTexVersions.clear();
    primTexNames.clear();
    isFxInfoTypes.clear();
    emitterNewSizes.clear();
    ResetFile({
        "FX_SYSTEM_DATA:",          // discarded
        "VERSION: 109",             // >= 101 extra line
        "NAME: testfx",             // hash name
        "LENGTH: 4.5",
        "LOOP_MIN: 1.25",           // >= 106
        "LOOP_MAX: 2.75",
        "PLAY_MODE: 258",           // truncates to int8 2
        "CULL_DIST: 1.5",           // 1.5 * 256 = 384
        "BOUNDING_SPHERE: 1 2 3 4.5", // >= 104
        "NUM_PRIMS: 2",
        "FX_PRIM_EMITTER_DATA:",
        "EMITTER_A:",               // extra ReadLine before Load
        "FX_PRIM_EMITTER_DATA:",
        "EMITTER_B:",
        "EXTRA_INT: 42",            // > 107
        "EXTRA_TOKEN: xyz",         // != 108
    });
    FxSystemBP_c bp4;
    bp4.m_boundingSphere =
        reinterpret_cast<FxSphere_c*>(static_cast<uintptr_t>(0x9999));
    CHECK(bp4.Load(nullptr, 1234, 109) == 0); // name ignored
    CHECK(fileLinePos == fileLines.size());
    for (int32 s : readLineSizes) {
        CHECK(s == 0x100);
    }
    CHECK(lastHashInput == "testfx");
    CHECK(bp4.m_hashName != 0);
    CHECK(bp4.m_length == 4.5f);
    CHECK(bp4.m_loopIntervalMin == 1.25f);
    CHECK(bp4.m_loopIntervalMax == 2.75f);
    CHECK(bp4.m_playMode == 2);
    CHECK(bp4.m_cullDist_ui16 == 384);
    CHECK(bp4.m_boundingSphere != nullptr);
    CHECK(bp4.m_boundingSphere->m_center.x == 1.0f);
    CHECK(bp4.m_boundingSphere->m_center.y == 2.0f);
    CHECK(bp4.m_boundingSphere->m_center.z == 3.0f);
    CHECK(bp4.m_boundingSphere->m_radius == 4.5f);
    CHECK(bp4.m_numFxPrimBPs == 2);
    CHECK(poolSizes == std::vector<int32>({0x14, 16}));
    CHECK(emitterNewSizes ==
          std::vector<unsigned long>({0x78, 0x78}));
    CHECK(primLoadVersions == std::vector<int>({109, 109}));
    CHECK(primLoadFlagFlat == 0 && primLoadFlagHeat == 0);
    CHECK(static_cast<char*>(primLoadNames[1]) -
              static_cast<char*>(primLoadNames[0]) ==
          0x80);
    CHECK(isFxInfoTypes ==
          std::vector<int32>({0x4020, 0x4008, 0x4020, 0x4008}));
    for (int i = 0; i < 2; ++i) {
        uint8* bytes =
            reinterpret_cast<uint8*>(bp4.m_fxPrimBPPtrs[i]);
        CHECK(bytes[0x74] == 1 && bytes[0x75] == 0);
    }
    CHECK(primTexVersions == std::vector<int>({109, 109}));
    CHECK(primTexNames == primLoadNames);

    // --- Load, version 100 (no optional lines), 1 prim ---
    ResetPool(0xAB);
    primLoadVersions.clear();
    primTexVersions.clear();
    ResetFile({
        "FX_SYSTEM_DATA:",
        "NAME: oldfx",
        "LENGTH: 1.0",
        "PLAY_MODE: 1",
        "CULL_DIST: 0.25", // 64
        "NUM_PRIMS: 1",
        "FX_PRIM_EMITTER_DATA:",
        "EMITTER:",
    });
    FxSystemBP_c bp5;
    bp5.m_loopIntervalMin = 9.0f;
    bp5.m_loopIntervalMax = 9.0f;
    FxSphere_c sentinelSphere;
    bp5.m_boundingSphere = &sentinelSphere;
    CHECK(bp5.Load(nullptr, 55, 100) == 0);
    CHECK(fileLinePos == fileLines.size());
    CHECK(lastHashInput == "oldfx");
    CHECK(bp5.m_loopIntervalMin == 0.0f); // zeroed, < 106
    CHECK(bp5.m_loopIntervalMax == 0.0f);
    CHECK(bp5.m_playMode == 1 && bp5.m_cullDist_ui16 == 64);
    CHECK(bp5.m_boundingSphere == &sentinelSphere); // < 104: kept
    CHECK(primLoadVersions == std::vector<int>({100}));
    CHECK(primTexVersions == std::vector<int>({100}));

    // --- Load, version 108: int line but no token line ---
    ResetPool(0xAB);
    ResetFile({
        "FX_SYSTEM_DATA:",
        "VERSION: 108",
        "NAME: v108",
        "LENGTH: 2.0",
        "LOOP_MIN: 0.5",
        "LOOP_MAX: 0.5",
        "PLAY_MODE: 0",
        "CULL_DIST: 2.0",
        "BOUNDING_SPHERE: 0 0 0 0", // radius 0: no sphere
        "NUM_PRIMS: 0",
        "EXTRA_INT: 7",
    });
    FxSystemBP_c bp6;
    CHECK(bp6.Load(nullptr, 77, 108) == 0);
    CHECK(fileLinePos == fileLines.size());
    CHECK(bp6.m_boundingSphere == nullptr);
    CHECK(bp6.m_numFxPrimBPs == 0);
    CHECK(poolSizes == std::vector<int32>({0})); // 0 prims * 8

    // --- Load, non-emitter header: slot untouched (quirk) ---
    // Pre-fill the pool arena with a repeating prim pointer so
    // the untouched slot deterministically holds that prim;
    // LoadTextures still dereferences it.
    TestPrim presetPrim;
    presetPrim.m_type = 5;
    for (unsigned long i = 0; i + sizeof(void*) <= sizeof(poolArena);
         i += sizeof(void*)) {
        void* p = &presetPrim;
        std::memcpy(poolArena + i, &p, sizeof(void*));
    }
    poolBump = 0;
    poolSizes.clear();
    primTexVersions.clear();
    primLoadVersions.clear();
    ResetFile({
        "FX_SYSTEM_DATA:",
        "NAME: weirdfx",
        "LENGTH: 1.0",
        "PLAY_MODE: 0",
        "CULL_DIST: 1.0",
        "NUM_PRIMS: 1",
        "FX_PRIM_UNKNOWN_DATA:",
    });
    FxSystemBP_c bp7;
    CHECK(bp7.Load(nullptr, 88, 100) == 0);
    CHECK(fileLinePos == fileLines.size());
    CHECK(bp7.m_fxPrimBPPtrs[0] == &presetPrim); // never written
    CHECK(primLoadVersions.empty());
    CHECK(primTexVersions == std::vector<int>({100}));

    if (failures == 0) {
        std::printf("test_fx_system_bp: all checks passed\n");
    }
    return failures ? 1 : 0;
}
