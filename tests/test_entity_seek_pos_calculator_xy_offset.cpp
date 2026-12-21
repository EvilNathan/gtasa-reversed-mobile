// Host tests for CEntitySeekPosCalculatorXYOffset
// (source/game/Task/EntitySeekPosCalculatorXYOffset.cpp).
// Link with EntitySeekPosCalculator.cpp (the reversed base,
// for its vtable/typeinfo) — no other production TU.
// CPedGeometryAnalyser::ComputeClearTarget is reversed in
// PedGeometryAnalyser.cpp but not linked here; the weak stub
// below records its arguments and writes a shifted copy to
// the out vector, proving the summed point reaches the
// caller only through that callee. No vptr asserts.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Core/Entity.h"
#include "game/Peds/PedGeometryAnalyser.h"
#include "game/Task/EntitySeekPosCalculatorXYOffset.h"

#define CHECK(x) assert(x)

// Address of the override, for the fake vtable in main().
extern "C" char g_xyComputeSymbol[] asm(
    "_ZNK32CEntitySeekPosCalculatorXYOffset20"
    "ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector");

namespace {

int g_clearCalls = 0;
const CPed* g_clearPed = nullptr;
CVector g_clearTarget;

} // namespace

// Weak stub for the reversed external (see header note).
void CPedGeometryAnalyser::ComputeClearTarget(
    const CPed& ped, const CVector& target, CVector& clearTarget) {
    g_clearCalls++;
    g_clearPed = &ped;
    g_clearTarget = target;
    clearTarget = CVector(target.x + 100.0f, target.y + 200.0f,
                          target.z + 300.0f);
}

namespace {

// CPed is only forward-declared for our purposes and the
// function never reads it (TERAMATI: it is forwarded to
// ComputeClearTarget), so poisoned storage is enough.
alignas(16) unsigned char g_pedStorage[256];
const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}

// Fake CEntity storage: only the fields GetPosition() reads
// are populated — m_transform.m_translate at +0x08 and
// m_pMat at +0x18 (canonical CPlaceable layout, pinned by
// VALIDATE_OFFSET in Placeable.h). The rest stays poisoned,
// so any extra field read would show up in the result.
alignas(16) unsigned char g_entityStorage[sizeof(CEntity)];
alignas(16) unsigned char g_matrixStorage[0x50];

static_assert(offsetof(CPlaceable, m_transform) == 0x8, "");
static_assert(offsetof(CPlaceable, m_pMat) == 0x18, "");

const CEntity& FakeEntity(const CVector& transformPos,
                          const CVector* matrixPos) {
    std::memset(g_entityStorage, 0xA5, sizeof(g_entityStorage));
    std::memcpy(g_entityStorage + 0x8, &transformPos,
                sizeof(CVector));
    void* mat = nullptr;
    if (matrixPos) {
        // Poison the whole matrix (basis included): only the
        // translation at +0x30 may influence the result.
        std::memset(g_matrixStorage, 0x5A, sizeof(g_matrixStorage));
        std::memcpy(g_matrixStorage + 0x30, matrixPos,
                    sizeof(CVector));
        mat = g_matrixStorage;
    }
    std::memcpy(g_entityStorage + 0x18, &mat, sizeof(mat));
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}

void CheckVec(const CVector& v, float x, float y, float z) {
    CHECK(v.x == x && v.y == y && v.z == z);
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE/OFFSET in header).
    CHECK(sizeof(CEntitySeekPosCalculatorXYOffset) == 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    CHECK(offsetof(CEntitySeekPosCalculatorXYOffset, m_vOffset) ==
          0x8);
#pragma GCC diagnostic pop

    std::memset(g_pedStorage, 0x3C, sizeof(g_pedStorage));

    CEntitySeekPosCalculatorXYOffset calc;
    calc.m_vOffset = CVector(1.0f, 2.0f, 3.0f);

    // No matrix: simple-transform position + offset, all
    // three components (z included despite the XY name),
    // delivered via ComputeClearTarget (stub adds 100/200/300).
    {
        g_clearCalls = 0;
        CVector out(-1.0f, -2.0f, -3.0f);
        calc.ComputeEntitySeekPos(
            FakePed(), FakeEntity(CVector(10.0f, 20.0f, 30.0f),
                                  nullptr),
            out);
        CHECK(g_clearCalls == 1);
        CHECK(g_clearPed == &FakePed());
        CheckVec(g_clearTarget, 11.0f, 22.0f, 33.0f);
        CheckVec(out, 111.0f, 222.0f, 333.0f);
    }

    // Matrix allocated: translation wins over the simple
    // transform, and the poisoned basis does not rotate the
    // offset (world-axis addition, TERAMATI).
    {
        const CVector matrixPos(-5.0f, 0.5f, 7.0f);
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(1000.0f, 2000.0f, 3000.0f),
                       &matrixPos),
            out);
        CheckVec(g_clearTarget, -4.0f, 2.5f, 10.0f);
        CheckVec(out, 96.0f, 202.5f, 310.0f);
    }

    // Negative / zero / fractional offsets pass through
    // componentwise (exact binary fractions, no rounding).
    {
        calc.m_vOffset = CVector(-0.25f, 0.0f, -8.5f);
        CVector out(9.0f, 9.0f, 9.0f);
        calc.ComputeEntitySeekPos(
            FakePed(), FakeEntity(CVector(0.25f, -4.0f, 8.5f),
                                  nullptr),
            out);
        CheckVec(g_clearTarget, 0.0f, -4.0f, 0.0f);
        CheckVec(out, 100.0f, 196.0f, 300.0f);
    }

    // Virtual dispatch through the base reaches the override
    // (single vtable slot), not the base no-op. The weak BSS
    // vtable stub in collision_stubs.cpp wins over the real
    // vtable at host link time (zero-filled, so the ctor
    // vptr points at null slots), so install a fake vtable
    // whose single slot is the override before dispatching.
    {
        // A pointer-to-member of a virtual function encodes
        // the vtable offset, not the code address, so take
        // the override address from its mangled symbol.
        static void* fakeVtable[3] = {nullptr, nullptr,
                                      g_xyComputeSymbol};
        *reinterpret_cast<void**>(&calc) = fakeVtable + 2;
        calc.m_vOffset = CVector(1.0f, 1.0f, 1.0f);
        const CEntitySeekPosCalculator& baseRef = calc;
        CVector out(0.0f, 0.0f, 0.0f);
        baseRef.ComputeEntitySeekPos(
            FakePed(), FakeEntity(CVector(1.0f, 2.0f, 3.0f),
                                  nullptr),
            out);
        CheckVec(g_clearTarget, 2.0f, 3.0f, 4.0f);
        CheckVec(out, 102.0f, 203.0f, 304.0f);
    }

    std::printf("test_entity_seek_pos_calculator_xy_offset: OK\n");
    return 0;
}
