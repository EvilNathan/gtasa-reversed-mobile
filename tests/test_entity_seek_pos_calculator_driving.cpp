// Host tests for CEntitySeekPosCalculatorDriving
// (source/game/Task/EntitySeekPosCalculatorDriving.cpp).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly at 0x6627AC, not device behaviour.
// No vptr asserts.
//
// Externals: the reversed TU tail-calls
// CPedGeometryAnalyser::ComputeClearTarget (already reversed,
// Peds/PedGeometryAnalyser.cpp), stubbed here weak up front
// so the standalone test records the exact arguments instead
// of linking the real analyser; the real strong definition
// wins when both are linked. The base class is already
// reversed too (Task/EntitySeekPosCalculator.cpp, bare
// `ret`); its out-of-line definition is likewise stubbed
// weak/inert up front for the vtable/typeinfo key. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
//
// CEntity/CPed are never constructed: the original reads
// only entity.m_pMat (+0x18) and passes either
// &m_transform.m_translate (+0x08) or &m_pMat->tx (+0x30) by
// reference, so raw storage laid out at those exact offsets
// is both sufficient and a check of the offsets.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Peds/PedGeometryAnalyser.h"
#include "game/Task/EntitySeekPosCalculatorDriving.h"

#define CHECK(x) assert(x)

namespace {

const CPed* g_seenPed = nullptr;
const CVector* g_seenTarget = nullptr;
CVector* g_seenOut = nullptr;
int g_clearCalls = 0;

} // namespace

__attribute__((weak)) void
CEntitySeekPosCalculator::ComputeEntitySeekPos(
    const CPed&, const CEntity&, CVector&) const {}

// Records its arguments and copies target to out verbatim, so
// the tests can prove exactly which position storage the
// calculator handed over (and that m_vOffset was not added).
__attribute__((weak)) void
CPedGeometryAnalyser::ComputeClearTarget(const CPed& ped,
                                         const CVector& target,
                                         CVector& clearTarget) {
    g_seenPed = &ped;
    g_seenTarget = &target;
    g_seenOut = &clearTarget;
    ++g_clearCalls;
    clearTarget = target;
}

namespace {

alignas(16) unsigned char g_pedStorage[256];
alignas(16) unsigned char g_entityStorage[256];
alignas(16) unsigned char g_matrixStorage[256];

const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}
const CEntity& FakeEntity() {
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}

void PutFloat(unsigned char* base, std::size_t off, float v) {
    std::memcpy(base + off, &v, sizeof(v));
}
void PutPtr(unsigned char* base, std::size_t off, const void* p) {
    std::memcpy(base + off, &p, sizeof(p));
}

// Poison everything, then set only the fields the original
// reads: transform translation at +0x08, heading at +0x14,
// m_pMat at +0x18; matrix translation at +0x30.
void SetupEntity(bool withMatrix) {
    std::memset(g_pedStorage, 0xA5, sizeof(g_pedStorage));
    std::memset(g_entityStorage, 0x5A, sizeof(g_entityStorage));
    std::memset(g_matrixStorage, 0x3C, sizeof(g_matrixStorage));
    PutFloat(g_entityStorage, 0x08, 10.0f);  // transform x
    PutFloat(g_entityStorage, 0x0C, -20.0f); // transform y
    PutFloat(g_entityStorage, 0x10, 30.5f);  // transform z
    PutFloat(g_entityStorage, 0x14, 1.25f);  // heading
    PutFloat(g_matrixStorage, 0x30, -1.0f);  // matrix tx
    PutFloat(g_matrixStorage, 0x34, 2.0f);   // matrix ty
    PutFloat(g_matrixStorage, 0x38, -3.75f); // matrix tz
    PutPtr(g_entityStorage, 0x18,
           withMatrix ? static_cast<const void*>(g_matrixStorage)
                      : nullptr);
    g_seenPed = nullptr;
    g_seenTarget = nullptr;
    g_seenOut = nullptr;
    g_clearCalls = 0;
}

void CheckOut(const CVector& out, float x, float y, float z) {
    CHECK(out.x == x && out.y == y && out.z == z);
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE/OFFSET in the
    // header): inherited vptr + m_vOffset at +0x08, size
    // 0x18. Default construction zeroes m_vOffset, as the
    // inlined ctor in CreateTask does (0x589A24).
    CHECK(sizeof(CEntitySeekPosCalculatorDriving) == 0x18);
    CEntitySeekPosCalculatorDriving calc;
    CHECK(reinterpret_cast<const unsigned char*>(&calc.m_vOffset) -
              reinterpret_cast<const unsigned char*>(&calc) ==
          0x8);
    CheckOut(calc.m_vOffset, 0.0f, 0.0f, 0.0f);

    // A non-zero m_vOffset must be ignored (the quirk): set
    // one for every case below.
    calc.m_vOffset = CVector(100.0f, 200.0f, 300.0f);

    // No matrix: target is &entity.m_transform.m_translate
    // (+0x08) itself, not a copy and not offset-adjusted.
    {
        SetupEntity(false);
        CVector out(999.0f, 999.0f, 999.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_clearCalls == 1);
        CHECK(g_seenPed == &FakePed());
        CHECK(g_seenTarget ==
              reinterpret_cast<const CVector*>(g_entityStorage + 0x8));
        CHECK(g_seenOut == &out);
        CheckOut(out, 10.0f, -20.0f, 30.5f);
    }

    // Matrix allocated: target is &m_pMat->tx (+0x30), even
    // though the transform holds a different position.
    {
        SetupEntity(true);
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_clearCalls == 1);
        CHECK(g_seenTarget ==
              reinterpret_cast<const CVector*>(g_matrixStorage + 0x30));
        CheckOut(out, -1.0f, 2.0f, -3.75f);
    }

    // Aliasing kept: when outSeekPos is the entity's own
    // position storage, target and out are the same object,
    // exactly as the original pointer select produces.
    {
        SetupEntity(false);
        CVector& out =
            reinterpret_cast<CVector&>(g_entityStorage[0x8]);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_seenTarget == g_seenOut);
        CheckOut(out, 10.0f, -20.0f, 30.5f);
    }

    // Virtual dispatch through the base reaches the Driving
    // override (single vtable slot, as in the original).
    {
        SetupEntity(true);
        const CEntitySeekPosCalculator& base = calc;
        CVector out(0.0f, 0.0f, 0.0f);
        base.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_clearCalls == 1);
        CheckOut(out, -1.0f, 2.0f, -3.75f);
    }

    std::printf("test_entity_seek_pos_calculator_driving: OK\n");
    return 0;
}
