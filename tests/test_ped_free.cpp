// Host tests for PedFree (4 free functions of Peds/Ped.cpp).
// No device, no game process; externals (GetAtomicId,
// IsEntityPointerValid, FindPlayerPed, CAnimManager::
// GetAnimationBlock/ms_aAnimations, RpAnimBlend first/next,
// CPools::ms_pPedPool) are stubbed weak, repo pattern, with an
// order log. Elements are raw buffers at the original strides
// so no real ctor runs.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_ped_free.cpp source/game/Peds/PedFree.cpp
//       -o /tmp/test_ped_free
#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Animation/AnimManager.h"
#include "../source/game/Core/Pools.h"
#include "../source/game/Peds/PedFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::string g_log;
static void Log(const char* s) { g_log += s; g_log += ';'; }

// ---- stubs ----
static int32 g_atomicId = 0;
static void* g_atomicArg = nullptr;
__attribute__((weak)) int32 StubGetAtomicId(void* atomic)
    asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic");
__attribute__((weak)) int32 StubGetAtomicId(void* atomic) {
    Log("atomicid");
    g_atomicArg = atomic;
    return g_atomicId;
}

static bool g_entityResult = false;
static void* g_entityArg = nullptr;
__attribute__((weak)) bool IsEntityPointerValid(CEntity* entity) {
    Log("entity");
    g_entityArg = entity;
    return g_entityResult;
}

static CPed* g_player = nullptr;
static int32 g_findArg = 0;
__attribute__((weak)) CPed* FindPlayerPed(int32 player) {
    Log("findplayer");
    g_findArg = player;
    return g_player;
}

__attribute__((weak)) CPedPool* CPools::ms_pPedPool = nullptr;

__attribute__((weak)) alignas(16) char g_animations[2500 * 0x28]
    asm("_ZN12CAnimManager14ms_aAnimationsE");

static CAnimBlock* g_block = nullptr;
static const char* g_blockName = nullptr;
__attribute__((weak)) CAnimBlock*
CAnimManager::GetAnimationBlock(const char* name) {
    Log("getblock");
    g_blockName = name;
    return g_block;
}

static CAnimBlendAssociation* g_assocs[16];
static int g_numAssocs = 0;
static void* g_clumpArg = nullptr;
__attribute__((weak)) CAnimBlendAssociation*
RpAnimBlendClumpGetFirstAssociation(RpClump* clump) {
    Log("first");
    g_clumpArg = clump;
    return g_numAssocs ? g_assocs[0] : nullptr;
}
__attribute__((weak)) CAnimBlendAssociation*
RpAnimBlendGetNextAssociation(CAnimBlendAssociation* assoc) {
    Log("next");
    for (int i = 0; i + 1 < g_numAssocs; ++i)
        if (g_assocs[i] == assoc)
            return g_assocs[i + 1];
    return nullptr;
}

// ---- fake ped pool (stride 0x9C8) ----
constexpr int32 kPedStride = 0x9C8;
constexpr int32 kSlots = 4;
alignas(16) static uint8 g_pedStorage[kSlots * kPedStride];
static uint8 g_pedFlags[kSlots];
static CPedPool g_pool;

static CPed* PedAt(int slot, int offset = 0) {
    return reinterpret_cast<CPed*>(
        reinterpret_cast<uintptr_t>(g_pedStorage) +
        slot * kPedStride + offset);
}
template <typename T>
static T& Field(CPed* ped, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8*>(ped) +
                                 offset);
}
static void ResetPeds() {
    std::memset(g_pedStorage, 0, sizeof(g_pedStorage));
    std::memset(g_pedFlags, 0, sizeof(g_pedFlags));
    g_pool.m_aStorage = reinterpret_cast<CCopPed*>(g_pedStorage);
    g_pool.m_aFlags = g_pedFlags;
    g_pool.m_nSize = kSlots;
    CPools::ms_pPedPool = &g_pool;
    g_player = nullptr;
    g_entityResult = false;
    g_entityArg = nullptr;
    g_log.clear();
}

// ---- fake associations ----
alignas(16) static uint8 g_assocBuf[16][0x60];
static CAnimBlendAssociation* AssocAt(int i, int hierarchyIndex,
                                     int hierarchyOffset = 0) {
    auto* assoc =
        reinterpret_cast<CAnimBlendAssociation*>(g_assocBuf[i]);
    assoc->m_pAnimBlendHierarchy =
        reinterpret_cast<CAnimBlendHierarchy*>(
            g_animations + hierarchyIndex * 0x28 + hierarchyOffset);
    assoc->m_fBlendDelta = 1.5f; // sentinel
    return assoc;
}

int main() {
    CHECK(sizeof(CPed) == 0x988);
    CHECK(sizeof(CAnimBlendAssociation) == 0x60);
    CHECK(sizeof(CAnimBlendHierarchy) == 0x28);
    CHECK(sizeof(CAnimBlock) == 0x20);

    // --- SetAtomicVisibilityCB ---
    {
        alignas(16) uint8 object[0x10];
        std::memset(object, 0xFF, sizeof(object));
        g_atomicId = 5;
        g_log.clear();
        // High half of data ignored; flags overwritten with 0x04
        // (other 0xFF bits cleared — quirk).
        void* data = reinterpret_cast<void*>(
            static_cast<uintptr_t>(0x100000005ull));
        RwObject* ret = SetAtomicVisibilityCB(
            reinterpret_cast<RwObject*>(object), data);
        CHECK(ret == reinterpret_cast<RwObject*>(object));
        CHECK(object[2] == 0x04);
        CHECK(object[1] == 0xFF && object[3] == 0xFF);
        CHECK(g_atomicArg == object);
        CHECK(g_log == "atomicid;");
        // Mismatch (incl. negative id vs low bits) -> 0x00.
        g_atomicId = -1;
        SetAtomicVisibilityCB(reinterpret_cast<RwObject*>(object),
                              reinterpret_cast<void*>(
                                  static_cast<uintptr_t>(0xFFFFFFFFull)));
        CHECK(object[2] == 0x04); // -1 == 0xFFFFFFFF low 32
        SetAtomicVisibilityCB(reinterpret_cast<RwObject*>(object),
                              nullptr);
        CHECK(object[2] == 0x00);
    }

    // --- IsPedPointerValid: pool gate ---
    ResetPeds();
    Field<void*>(PedAt(1), 0xD8) = PedAt(1); // entry head
    CHECK(IsPedPointerValid(PedAt(1)));
    CHECK(g_log.empty()); // no external call on entry path
    g_pedFlags[1] = 0x80; // free
    CHECK(!IsPedPointerValid(PedAt(1)));
    g_pedFlags[1] = 0x7F; // generation bits ignored
    CHECK(IsPedPointerValid(PedAt(1)));
    CHECK(!IsPedPointerValid(nullptr));
    CHECK(!IsPedPointerValid(PedAt(0, -kPedStride)));
    CHECK(!IsPedPointerValid(PedAt(kSlots))); // past end
    Field<void*>(PedAt(1, 7), 0xD8) = PedAt(1); // shifted entry head
    CHECK(IsPedPointerValid(PedAt(1, 7)));    // window: first 8 B
    Field<void*>(PedAt(1, 8), 0xD8) = PedAt(1);
    CHECK(!IsPedPointerValid(PedAt(1, 8)));   // deeper: rejected

    // --- entry head null -> player comparison ---
    ResetPeds();
    g_player = PedAt(2);
    CHECK(IsPedPointerValid(PedAt(2)));
    CHECK(g_findArg == -1);
    CHECK(g_log == "findplayer;");
    g_log.clear();
    CHECK(!IsPedPointerValid(PedAt(1)));
    CHECK(g_log == "findplayer;");

    // --- in vehicle + vehicle -> entity check only ---
    ResetPeds();
    Field<uint8>(PedAt(1), 0x585) = 0x01; // bInVehicle
    Field<void*>(PedAt(1), 0x708) = PedAt(3); // m_pMyVehicle
    Field<void*>(PedAt(1), 0xD8) = PedAt(1); // entry ignored here
    g_entityResult = false;
    CHECK(!IsPedPointerValid(PedAt(1)));
    CHECK(g_entityArg == PedAt(3));
    CHECK(g_log == "entity;");
    g_entityResult = true;
    CHECK(IsPedPointerValid(PedAt(1)));

    // --- in vehicle but null vehicle -> falls through ---
    ResetPeds();
    Field<uint8>(PedAt(1), 0x585) = 0x01;
    Field<void*>(PedAt(1), 0xD8) = PedAt(1);
    CHECK(IsPedPointerValid(PedAt(1)));
    CHECK(g_log.empty());

    // --- not in vehicle: vehicle pointer ignored ---
    ResetPeds();
    Field<void*>(PedAt(1), 0x708) = PedAt(3);
    g_player = PedAt(1);
    CHECK(IsPedPointerValid(PedAt(1)));
    CHECK(g_log == "findplayer;");

    // --- RemoveAnimsFromAnimationBlock ---
    {
        CAnimBlock block{};
        block.m_animIndex = 10;
        block.m_numAnims = 3; // [10, 13)
        g_block = &block;
        g_assocs[0] = AssocAt(0, 9);
        g_assocs[1] = AssocAt(1, 10);
        g_assocs[2] = AssocAt(2, 12);
        g_assocs[3] = AssocAt(3, 13);
        g_assocs[4] = AssocAt(4, 10, 7); // within first 8 B: idx 10
        g_assocs[5] = AssocAt(5, 11, 8); // deeper: index wraps away
        g_numAssocs = 6;
        alignas(16) uint8 clump[0x10] = {};
        g_log.clear();
        RemoveAnimsFromAnimationBlock(
            reinterpret_cast<RpClump*>(clump), "blockname");
        CHECK(g_blockName != nullptr &&
              std::strcmp(g_blockName, "blockname") == 0);
        CHECK(g_clumpArg == clump);
        CHECK(g_log == "getblock;first;next;next;next;next;next;next;");
        CHECK(g_assocs[0]->m_fBlendDelta == 1.5f);
        CHECK(g_assocs[1]->m_fBlendDelta == -1000.0f);
        CHECK(g_assocs[2]->m_fBlendDelta == -1000.0f);
        CHECK(g_assocs[3]->m_fBlendDelta == 1.5f);
        CHECK(g_assocs[4]->m_fBlendDelta == -1000.0f);
        CHECK(g_assocs[5]->m_fBlendDelta == 1.5f);

        // Empty range / no associations / null block with none.
        block.m_numAnims = 0;
        g_assocs[1]->m_fBlendDelta = 1.5f;
        RemoveAnimsFromAnimationBlock(
            reinterpret_cast<RpClump*>(clump), "b");
        CHECK(g_assocs[1]->m_fBlendDelta == 1.5f);
        g_numAssocs = 0;
        g_block = nullptr; // harmless without associations
        g_log.clear();
        RemoveAnimsFromAnimationBlock(
            reinterpret_cast<RpClump*>(clump), "b");
        CHECK(g_log == "getblock;first;");
    }

    // --- PlayRandomAnimationsFromAnimBlock: empty ---
    g_log.clear();
    PlayRandomAnimationsFromAnimBlock(nullptr,
                                      static_cast<AssocGroupId>(7),
                                      0xFFFFFFFFu, -3);
    PlayRandomAnimationsFromAnimBlock(PedAt(0),
                                      static_cast<AssocGroupId>(0), 0, 0);
    CHECK(g_log.empty());

    if (failures == 0)
        std::printf("test_ped_free: all checks passed\n");
    return failures ? 1 : 0;
}
