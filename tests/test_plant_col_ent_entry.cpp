// Host tests for CPlantColEntEntry (reversed, not
// device-verified). CMemoryMgr::Malloc/Free, the CEntity
// reference/col-model methods and the CPlantMgr list heads are
// already reversed in other TUs, so their definitions here are
// weak and out-of-line (strong definitions there win when
// linked together). CPlantLocTri::Release is not yet reversed
// and has a weak-inert stub in collision_stubs.cpp, so its
// stub here is strong. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Renderer/PlantColEntEntry.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak definitions: already-reversed storage/functions -------
__attribute__((weak)) CPlantColEntEntry*
    CPlantMgr::m_UnusedColEntListHead;
__attribute__((weak)) CPlantColEntEntry*
    CPlantMgr::m_CloseColEntListHead;

static int g_mallocCalls;
static unsigned long g_lastMallocSize;
static int g_freeCalls;
static void* g_lastFreed;
__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    g_mallocCalls++;
    g_lastMallocSize = size;
    return std::malloc(size);
}
__attribute__((weak)) void CMemoryMgr::Free(void* ptr) {
    g_freeCalls++;
    g_lastFreed = ptr;
    std::free(ptr);
}

// Fake entity/col-model/col-data: raw buffers, only the fields
// AddEntry touches are written (m_pColData @ CColModel+0x30,
// m_nNoOfTriangles int16 @ CCollisionData+0x4).
alignas(16) static char g_entityBuf[sizeof(CEntity)];
alignas(16) static char g_colModelBuf[sizeof(CColModel)];
alignas(16) static char g_colDataBuf[sizeof(CCollisionData)];
static CEntity* g_entity =
    reinterpret_cast<CEntity*>(g_entityBuf);

static int g_registerCalls;
static CEntity* g_registerThis;
static CEntity** g_registerRef;
static int g_cleanupCalls;
static CEntity** g_cleanupRef;
static int g_getColModelCalls;

__attribute__((weak)) void CEntity::RegisterReference(CEntity** ref) {
    g_registerCalls++;
    g_registerThis = this;
    g_registerRef = ref;
}
__attribute__((weak)) void
CEntity::CleanUpOldReference(CEntity** ref) {
    g_cleanupCalls++;
    g_cleanupRef = ref;
    // Deliberately does not null *ref: ReleaseEntry must.
}
__attribute__((weak)) CColModel& CEntity::GetColModel() {
    g_getColModelCalls++;
    CHECK(this == g_entity);
    return *reinterpret_cast<CColModel*>(g_colModelBuf);
}

// ---- strong stub: not yet reversed -------------------------------
static CPlantLocTri* g_released[16];
static int g_releaseCalls;
extern "C" void stub_locTriRelease(CPlantLocTri* tri)
    asm("_ZN12CPlantLocTri7ReleaseEv");
extern "C" void stub_locTriRelease(CPlantLocTri* tri) {
    if (g_releaseCalls < 16)
        g_released[g_releaseCalls] = tri;
    g_releaseCalls++;
}

static void SetColData(bool present, int16 numTris) {
    CCollisionData* data =
        present ? reinterpret_cast<CCollisionData*>(g_colDataBuf)
                : nullptr;
    std::memcpy(g_colModelBuf + 0x30, &data, sizeof(data));
    std::memcpy(g_colDataBuf + 0x4, &numTris, sizeof(numTris));
}

// Link entries[0..n) as a list and return its head.
static CPlantColEntEntry* Link(CPlantColEntEntry* entries, int n) {
    for (int i = 0; i < n; i++) {
        entries[i].m_pNextEntry =
            i + 1 < n ? &entries[i + 1] : nullptr;
        entries[i].m_pPrevEntry = i > 0 ? &entries[i - 1] : nullptr;
    }
    return n ? &entries[0] : nullptr;
}

int main() {
    // ---- AddEntry success: middle of the unused list ----
    CPlantColEntEntry unused[3]{};
    CPlantColEntEntry close[1]{};
    CPlantMgr::m_UnusedColEntListHead = Link(unused, 3);
    CPlantMgr::m_CloseColEntListHead = Link(close, 1);
    SetColData(true, 3);
    g_registerCalls = g_mallocCalls = g_getColModelCalls = 0;

    CPlantColEntEntry* entry = &unused[1];
    CHECK(entry->AddEntry(g_entity) == entry);
    CHECK(entry->m_pEntity == g_entity);
    CHECK(g_registerCalls == 1 && g_registerThis == g_entity &&
          g_registerRef == &entry->m_pEntity);
    CHECK(g_getColModelCalls == 1);
    CHECK(g_mallocCalls == 1 &&
          g_lastMallocSize == 3 * sizeof(CPlantLocTri*));
    CHECK(entry->m_nNumTris == 3);
    CHECK(entry->m_LocTriArray != nullptr);
    CHECK(entry->m_LocTriArray[0] == nullptr &&
          entry->m_LocTriArray[1] == nullptr &&
          entry->m_LocTriArray[2] == nullptr);
    // Unlinked from unused, pushed on close.
    CHECK(CPlantMgr::m_UnusedColEntListHead == &unused[0]);
    CHECK(unused[0].m_pNextEntry == &unused[2]);
    CHECK(unused[2].m_pPrevEntry == &unused[0]);
    CHECK(CPlantMgr::m_CloseColEntListHead == entry);
    CHECK(entry->m_pPrevEntry == nullptr);
    CHECK(entry->m_pNextEntry == &close[0]);
    CHECK(close[0].m_pPrevEntry == entry);

    // ---- ReleaseEntry: null slot skipped, order kept ----
    CPlantLocTri triA{}, triB{};
    entry->m_LocTriArray[0] = &triA;
    entry->m_LocTriArray[2] = &triB;
    void* array = entry->m_LocTriArray;
    g_releaseCalls = g_freeCalls = g_cleanupCalls = 0;
    entry->ReleaseEntry();
    CHECK(g_releaseCalls == 2 && g_released[0] == &triA &&
          g_released[1] == &triB);
    CHECK(g_freeCalls == 1 && g_lastFreed == array);
    CHECK(entry->m_LocTriArray == nullptr);
    CHECK(entry->m_nNumTris == 0);
    CHECK(g_cleanupCalls == 1 &&
          g_cleanupRef == &entry->m_pEntity);
    CHECK(entry->m_pEntity == nullptr); // nulled by ReleaseEntry
    CHECK(CPlantMgr::m_CloseColEntListHead == &close[0]);
    CHECK(close[0].m_pPrevEntry == nullptr);
    CHECK(CPlantMgr::m_UnusedColEntListHead == entry);
    CHECK(entry->m_pNextEntry == &unused[0]);
    CHECK(unused[0].m_pPrevEntry == entry);

    // ---- AddEntry failure: no col data. Reference kept,
    // entry stays unused, array/count untouched (quirk) ----
    CPlantColEntEntry lone{};
    CPlantMgr::m_UnusedColEntListHead = Link(&lone, 1);
    CPlantMgr::m_CloseColEntListHead = nullptr;
    lone.m_LocTriArray =
        reinterpret_cast<CPlantLocTri**>(g_colDataBuf);
    lone.m_nNumTris = 9;
    SetColData(false, 5);
    g_registerCalls = g_mallocCalls = 0;
    CHECK(lone.AddEntry(g_entity) == nullptr);
    CHECK(lone.m_pEntity == g_entity); // kept
    CHECK(g_registerCalls == 1 &&
          g_registerRef == &lone.m_pEntity);
    CHECK(g_mallocCalls == 0);
    CHECK(lone.m_nNumTris == 9);
    CHECK(lone.m_LocTriArray ==
          reinterpret_cast<CPlantLocTri**>(g_colDataBuf));
    CHECK(CPlantMgr::m_UnusedColEntListHead == &lone);
    CHECK(CPlantMgr::m_CloseColEntListHead == nullptr);

    // ---- AddEntry failure: count 0 and negative ----
    for (int16 n : {int16(0), int16(-5)}) {
        SetColData(true, n);
        g_registerCalls = g_mallocCalls = 0;
        CHECK(lone.AddEntry(g_entity) == nullptr);
        CHECK(g_registerCalls == 1); // re-registered, old kept
        CHECK(g_mallocCalls == 0);
        CHECK(CPlantMgr::m_UnusedColEntListHead == &lone);
    }

    // ---- Retry after failure succeeds, count 1 ----
    lone.m_LocTriArray = nullptr;
    SetColData(true, 1);
    CHECK(lone.AddEntry(g_entity) == &lone);
    CHECK(lone.m_nNumTris == 1);
    CHECK(lone.m_LocTriArray != nullptr &&
          lone.m_LocTriArray[0] == nullptr);
    CHECK(CPlantMgr::m_UnusedColEntListHead == nullptr);
    CHECK(CPlantMgr::m_CloseColEntListHead == &lone);
    lone.ReleaseEntry(); // back to unused, frees the array
    CHECK(CPlantMgr::m_UnusedColEntListHead == &lone);
    CHECK(CPlantMgr::m_CloseColEntListHead == nullptr);

    // ---- ReleaseEntry quirks: null array keeps stale count,
    // null entity skips cleanup, list move still happens ----
    CPlantColEntEntry stale{};
    stale.m_pEntity = nullptr;
    stale.m_LocTriArray = nullptr;
    stale.m_nNumTris = 7;
    CPlantMgr::m_CloseColEntListHead = Link(&stale, 1);
    CPlantMgr::m_UnusedColEntListHead = nullptr;
    g_freeCalls = g_cleanupCalls = g_releaseCalls = 0;
    stale.ReleaseEntry();
    CHECK(stale.m_nNumTris == 7); // stale count survives
    CHECK(g_freeCalls == 0 && g_cleanupCalls == 0 &&
          g_releaseCalls == 0);
    CHECK(CPlantMgr::m_CloseColEntListHead == nullptr);
    CHECK(CPlantMgr::m_UnusedColEntListHead == &stale);

    // ---- ReleaseEntry: array present, count 0 still frees ----
    CPlantColEntEntry zero{};
    zero.m_LocTriArray = static_cast<CPlantLocTri**>(
        std::malloc(sizeof(CPlantLocTri*)));
    zero.m_nNumTris = 0;
    CPlantMgr::m_CloseColEntListHead = Link(&zero, 1);
    CPlantMgr::m_UnusedColEntListHead = nullptr;
    g_freeCalls = g_releaseCalls = 0;
    zero.ReleaseEntry();
    CHECK(g_freeCalls == 1 && g_releaseCalls == 0);
    CHECK(zero.m_LocTriArray == nullptr && zero.m_nNumTris == 0);
    CHECK(CPlantMgr::m_UnusedColEntListHead == &zero);

    if (failures == 0)
        std::printf("test_plant_col_ent_entry: all checks passed\n");
    return failures ? 1 : 0;
}
