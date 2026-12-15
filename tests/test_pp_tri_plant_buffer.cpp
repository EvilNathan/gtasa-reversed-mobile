// Host tests for CPPTriPlantBuffer (reversed, not
// device-verified). CGrassRenderer::DrawTriPlants is already
// reversed in Renderer/GrassRenderer.cpp, so it gets a weak
// stub here (weak attribute in front of the definition,
// out-of-line, original mangled name via asm label).

#include "../source/game/Renderer/PPTriPlantBuffer.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: CGrassRenderer::DrawTriPlants (reversed) ----
struct RwMatrixTag;
static int g_drawCalls;
static PPTriPlant* g_lastPlants;
static int32 g_lastNum;
static RpAtomic** g_lastTab;
static void* g_lastMatrix;
static bool g_drawConsumesRand;

__attribute__((weak)) int32 stub_DrawTriPlants(PPTriPlant*, int32,
                                               RpAtomic**, void*)
    asm("_ZN14CGrassRenderer13DrawTriPlantsEP10PPTriPlantiPP8RpAtomicP11RwMatrixTag");
__attribute__((weak)) int32 stub_DrawTriPlants(PPTriPlant* plants,
                                               int32 num,
                                               RpAtomic** tab,
                                               void* matrix) {
    g_drawCalls++;
    g_lastPlants = plants;
    g_lastNum = num;
    g_lastTab = tab;
    g_lastMatrix = matrix;
    if (g_drawConsumesRand) {
        rand();
        rand();
    }
    return 1;
}

static RpAtomic* g_tabA[2];
static RpAtomic* g_tabB[2];

static void ResetDraw() {
    g_drawCalls = 0;
    g_lastPlants = nullptr;
    g_lastNum = -1;
    g_lastTab = nullptr;
    g_lastMatrix = nullptr;
    g_drawConsumesRand = false;
}

// Expected rand() value after a flush that started from
// srand(start): flush takes seed = first rand(), reseeds with
// it, so the next caller rand() is the first value after
// srand(seed).
static int ExpectedAfterFlush(unsigned start) {
    srand(start);
    int seed = rand();
    srand(static_cast<unsigned>(seed));
    return rand();
}

int main() {
    // ---- ctor: zeroes count/set/tabs, buffer untouched ----
    {
        alignas(CPPTriPlantBuffer) unsigned char raw[sizeof(CPPTriPlantBuffer)];
        std::memset(raw, 0xAA, sizeof(raw));
        CPPTriPlantBuffer* b = new (raw) CPPTriPlantBuffer();
        CHECK(b->m_currentIndex == 0);
        CHECK(b->m_plantModelsSet == 0);
        for (int i = 0; i < 4; i++)
            CHECK(b->m_pPlantModelsTab[i] == nullptr);
        // m_Buffer bytes (offset 0x8) keep the 0xAA fill.
        CHECK(raw[0x8] == 0xAA);
        CHECK(raw[0x8 + 31 * 0x68 + 0x40] == 0xAA);
        b->~CPPTriPlantBuffer();
    }

    CPPTriPlantBuffer buf;
    CHECK(buf.SetPlantModelsTab(0, g_tabA) == 1);
    CHECK(buf.SetPlantModelsTab(3, g_tabB) == 1);
    CHECK(buf.SetPlantModelsTab(4, g_tabA) == 0);
    CHECK(buf.SetPlantModelsTab(0xFFFFFFFFu, g_tabA) == 0);
    CHECK(buf.GetPlantModelsTab(0) == g_tabA);
    CHECK(buf.GetPlantModelsTab(3) == g_tabB);
    CHECK(buf.GetPlantModelsTab(1) == nullptr);
    CHECK(buf.GetPlantModelsTab(4) == nullptr);
    CHECK(buf.GetPlantModelsTab(0xFFFFFFFFu) == nullptr);

    // ---- Flush: count < 1 is a no-op, count not reset ----
    ResetDraw();
    buf.m_currentIndex = 0;
    buf.Flush();
    CHECK(g_drawCalls == 0);
    buf.m_currentIndex = -5;
    buf.Flush();
    CHECK(g_drawCalls == 0);
    CHECK(buf.m_currentIndex == -5);

    // ---- Flush: draws, zeroes, reseeds rand ----
    ResetDraw();
    g_drawConsumesRand = true;
    buf.m_currentIndex = 7;
    buf.m_plantModelsSet = 3;
    int expected = ExpectedAfterFlush(999);
    srand(999);
    buf.Flush();
    CHECK(g_drawCalls == 1);
    CHECK(g_lastPlants == buf.m_Buffer);
    CHECK(g_lastNum == 7);
    CHECK(g_lastTab == g_tabB);
    CHECK(g_lastMatrix == nullptr);
    CHECK(buf.m_currentIndex == 0);
    CHECK(rand() == expected);

    // Flush with out-of-range / negative set: nullptr table.
    ResetDraw();
    buf.m_currentIndex = 2;
    buf.m_plantModelsSet = 4;
    buf.Flush();
    CHECK(g_drawCalls == 1 && g_lastTab == nullptr);
    ResetDraw();
    buf.m_currentIndex = 2;
    buf.m_plantModelsSet = -1;
    buf.Flush();
    CHECK(g_drawCalls == 1 && g_lastTab == nullptr);
    CHECK(buf.m_currentIndex == 0);

    // ---- ChangeCurrentPlantModelsSet ----
    // Same set: nothing happens, even with plants buffered.
    ResetDraw();
    buf.m_plantModelsSet = 3;
    buf.m_currentIndex = 5;
    buf.ChangeCurrentPlantModelsSet(3);
    CHECK(g_drawCalls == 0);
    CHECK(buf.m_currentIndex == 5);
    CHECK(buf.m_plantModelsSet == 3);

    // Changed set with count >= 1: flush with the OLD set's
    // table, then store the new set.
    ResetDraw();
    buf.ChangeCurrentPlantModelsSet(0);
    CHECK(g_drawCalls == 1);
    CHECK(g_lastNum == 5);
    CHECK(g_lastTab == g_tabB);
    CHECK(buf.m_currentIndex == 0);
    CHECK(buf.m_plantModelsSet == 0);

    // Changed set with count < 1: no flush, negative count
    // is NOT reset, set still stored.
    ResetDraw();
    buf.m_currentIndex = -3;
    buf.ChangeCurrentPlantModelsSet(2);
    CHECK(g_drawCalls == 0);
    CHECK(buf.m_currentIndex == -3);
    CHECK(buf.m_plantModelsSet == 2);

    // ---- GetPPTriPlantPtr ----
    buf.m_plantModelsSet = 0;
    ResetDraw();
    buf.m_currentIndex = 0;
    CHECK(buf.GetPPTriPlantPtr(100) == &buf.m_Buffer[0]);
    CHECK(g_drawCalls == 0); // count < 1: never flushes

    buf.m_currentIndex = 10;
    CHECK(buf.GetPPTriPlantPtr(22) == &buf.m_Buffer[10]);
    CHECK(g_drawCalls == 0); // 10 + 22 = 32 < 33
    CHECK(buf.m_currentIndex == 10);

    // 10 + 23 = 33: flush, return start of buffer.
    CHECK(buf.GetPPTriPlantPtr(23) == &buf.m_Buffer[0]);
    CHECK(g_drawCalls == 1);
    CHECK(g_lastNum == 10);
    CHECK(g_lastTab == g_tabA);
    CHECK(buf.m_currentIndex == 0);

    // count == 32, num == 0: 32 < 33, one past the end.
    ResetDraw();
    buf.m_currentIndex = 32;
    CHECK(buf.GetPPTriPlantPtr(0) == &buf.m_Buffer[32]);
    CHECK(g_drawCalls == 0);

    // Negative count: unchecked pointer before the buffer.
    buf.m_currentIndex = -2;
    CHECK(reinterpret_cast<std::uintptr_t>(
              buf.GetPPTriPlantPtr(1000)) ==
          reinterpret_cast<std::uintptr_t>(buf.m_Buffer) -
              2 * sizeof(PPTriPlant));
    CHECK(g_drawCalls == 0);

    // ---- IncreaseBufferIndex ----
    buf.m_plantModelsSet = 1;
    buf.SetPlantModelsTab(1, g_tabB);
    ResetDraw();
    buf.m_currentIndex = 10;
    buf.IncreaseBufferIndex(0, 5); // wrong set: no-op
    CHECK(buf.m_currentIndex == 10);
    CHECK(g_drawCalls == 0);

    buf.IncreaseBufferIndex(1, 5);
    CHECK(buf.m_currentIndex == 15);
    CHECK(g_drawCalls == 0);

    // Reaching exactly 32 flushes with the argument's table.
    buf.IncreaseBufferIndex(1, 17);
    CHECK(g_drawCalls == 1);
    CHECK(g_lastNum == 32);
    CHECK(g_lastTab == g_tabB);
    CHECK(buf.m_currentIndex == 0);

    // Overshoot: stored before the check, draws > 32.
    ResetDraw();
    buf.m_currentIndex = 30;
    buf.IncreaseBufferIndex(1, 10);
    CHECK(g_drawCalls == 1);
    CHECK(g_lastNum == 40);
    CHECK(buf.m_currentIndex == 0);

    // Negative inc: count drops, no flush.
    ResetDraw();
    buf.m_currentIndex = 10;
    buf.IncreaseBufferIndex(1, -4);
    CHECK(buf.m_currentIndex == 6);
    CHECK(g_drawCalls == 0);

    // Out-of-range set equal to m_plantModelsSet: flush with
    // nullptr table.
    ResetDraw();
    buf.m_plantModelsSet = 9;
    buf.m_currentIndex = 31;
    buf.IncreaseBufferIndex(9, 1);
    CHECK(g_drawCalls == 1);
    CHECK(g_lastTab == nullptr);
    CHECK(buf.m_currentIndex == 0);

    if (failures == 0)
        std::printf("test_pp_tri_plant_buffer: all checks passed\n");
    return failures ? 1 : 0;
}
