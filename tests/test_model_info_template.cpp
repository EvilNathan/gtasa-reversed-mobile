// Host tests for ModelInfoTemplate.cpp (GetModelFromName +
// ScaleLODDistance). The only externals are CModelInfo::
// ms_modelInfoPtrs, ms_lastPositionSearched,
// CModelInfo::GetModelInfo(const char*, int32*) and TheCamera,
// all already reversed in ModelInfo/ModelInfo.cpp and
// BaseModelInfo.h, so they are weak recording stubs here (the
// real TUs win when linked into gtarev). No libc/libm/std::
// global new/delete or vtable/typeinfo stubs: the fake model
// is raw storage at the original 0x48 size, so no real
// CBaseModelInfo ctor/vtable runs. Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_model_info_template.cpp
//       source/game/Models/ModelInfoTemplate.cpp
//       -o /tmp/test_model_info_template
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Models/ModelInfoTemplate.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- weak stubs: already reversed in ModelInfo/ModelInfo.cpp --
__attribute__((weak)) CBaseModelInfo*
    CModelInfo::ms_modelInfoPtrs[20000];
__attribute__((weak)) int32 CModelInfo::ms_lastPositionSearched;
__attribute__((weak)) CCamera TheCamera;

static const char* g_lastName = nullptr;
static int32* g_lastId = reinterpret_cast<int32*>(1);
static int32 g_cursorAtCall = -1;
static CBaseModelInfo* g_lookupResult = nullptr;
static int g_lookupCalls = 0;

__attribute__((weak)) CBaseModelInfo* CModelInfo::GetModelInfo(
    const char* name, int32* id) {
    g_lastName = name;
    g_lastId = id;
    g_cursorAtCall = ms_lastPositionSearched;
    ++g_lookupCalls;
    return g_lookupResult;
}

// --- fake model: raw 0x48 storage, m_lodDistance at +0x38 ------
alignas(16) static uint8 g_modelStorage[0x48];
static CBaseModelInfo* FakeModel() {
    return reinterpret_cast<CBaseModelInfo*>(g_modelStorage);
}
static float& LodDistance() {
    return *reinterpret_cast<float*>(g_modelStorage + 0x38);
}

int main() {
    // GetModelFromName: cursor reset to 0 BEFORE the lookup,
    // nullptr id, return value forwarded.
    CModelInfo::ms_lastPositionSearched = 12345;
    g_lookupResult = FakeModel();
    CHECK(GetModelFromName("infernus") == FakeModel());
    CHECK(g_lookupCalls == 1);
    CHECK(g_lastName != nullptr &&
          std::strcmp(g_lastName, "infernus") == 0);
    CHECK(g_lastId == nullptr);
    CHECK(g_cursorAtCall == 0);
    CHECK(CModelInfo::ms_lastPositionSearched == 0);

    // Miss: nullptr forwarded, cursor still reset (quirk).
    CModelInfo::ms_lastPositionSearched = 999;
    g_lookupResult = nullptr;
    CHECK(GetModelFromName("no_such_model") == nullptr);
    CHECK(g_cursorAtCall == 0);
    CHECK(CModelInfo::ms_lastPositionSearched == 0);

    // ScaleLODDistance: null slot is a no-op.
    std::memset(CModelInfo::ms_modelInfoPtrs, 0,
                sizeof(CModelInfo::ms_modelInfoPtrs));
    TheCamera.LODDistMultiplier = 2.0f;
    ScaleLODDistance(0);
    ScaleLODDistance(19999);

    // In place: lod *= multiplier, then *= 1.5f.
    std::memset(g_modelStorage, 0, sizeof(g_modelStorage));
    LodDistance() = 100.0f;
    CModelInfo::ms_modelInfoPtrs[42] = FakeModel();
    ScaleLODDistance(42);
    CHECK(LodDistance() == 300.0f); // 100 * 2.0 * 1.5

    // Destructive: a second call compounds (quirk).
    TheCamera.LODDistMultiplier = 0.5f;
    ScaleLODDistance(42);
    CHECK(LodDistance() == 225.0f); // 300 * 0.5 * 1.5

    // Zero multiplier / zero distance stay zero.
    TheCamera.LODDistMultiplier = 0.0f;
    ScaleLODDistance(42);
    CHECK(LodDistance() == 0.0f);
    LodDistance() = 0.0f;
    TheCamera.LODDistMultiplier = 3.0f;
    ScaleLODDistance(42);
    CHECK(LodDistance() == 0.0f);

    // Only m_lodDistance (+0x38) is written: neighbours intact.
    std::memset(g_modelStorage, 0xA5, sizeof(g_modelStorage));
    LodDistance() = 10.0f;
    TheCamera.LODDistMultiplier = 1.0f;
    ScaleLODDistance(42);
    CHECK(LodDistance() == 15.0f);
    for (int i = 0; i < 0x48; ++i) {
        if (i >= 0x38 && i < 0x3C)
            continue;
        CHECK(g_modelStorage[i] == 0xA5);
    }

    if (failures == 0)
        std::printf("test_model_info_template: all checks passed\n");
    return failures ? 1 : 0;
}
