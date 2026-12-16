// Host tests for CEntitySeekPosCalculatorFixedPos
// (source/game/Task/EntitySeekPosCalculatorFixedPos.cpp).
// The one external, CPedGeometryAnalyser::ComputeClearTarget,
// is already reversed (Peds/PedGeometryAnalyser.cpp) but
// pulling its TU in would drag in its own externals, so it
// is stubbed weak here, ahead of any out-of-line definition:
// if the real TU is ever linked into this test the weak stub
// yields to it (and the recording asserts below would need
// revisiting). The base CEntitySeekPosCalculator is linked
// for real (EntitySeekPosCalculator.cpp). No vptr asserts.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Peds/PedGeometryAnalyser.h"
#include "game/Task/EntitySeekPosCalculatorFixedPos.h"

#define CHECK(x) assert(x)

namespace {

struct ClearTargetCall {
    const CPed* ped = nullptr;
    const CVector* target = nullptr;
    CVector targetValue;
    CVector* out = nullptr;
    int count = 0;
};
ClearTargetCall g_call;

} // namespace

// Weak stub of the reversed external: records its arguments
// and writes target + (1, 2, 3) so tests can tell the out
// vector came from the callee, not from this class.
__attribute__((weak)) void
CPedGeometryAnalyser::ComputeClearTarget(const CPed& ped,
                                         const CVector& target,
                                         CVector& clearTarget) {
    g_call.ped = &ped;
    g_call.target = &target;
    g_call.targetValue = target;
    g_call.out = &clearTarget;
    g_call.count++;
    clearTarget = CVector(target.x + 1.0f, target.y + 2.0f,
                          target.z + 3.0f);
}

namespace {

// CPed/CEntity are only forward-declared in the headers and
// the implementation reads neither (TERAMATI: the entity
// register is overwritten unread, the ped is only forwarded
// to the stubbed callee), so poisoned stand-in storage is
// enough to form the references.
alignas(16) unsigned char g_pedStorage[256];
alignas(16) unsigned char g_entityStorage[256];
alignas(16) unsigned char g_otherEntityStorage[256];

const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}
const CEntity& FakeEntity() {
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}
const CEntity& FakeOtherEntity() {
    return reinterpret_cast<const CEntity&>(
        g_otherEntityStorage);
}

bool Eq(const CVector& a, float x, float y, float z) {
    return a.x == x && a.y == y && a.z == z;
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE/OFFSET in the
    // header): inherited vptr at 0x00, m_vecPos at 0x08,
    // sizeof 0x18.
    CHECK(sizeof(CEntitySeekPosCalculatorFixedPos) == 0x18);
    CHECK(alignof(CEntitySeekPosCalculatorFixedPos) ==
          alignof(void*));

    std::memset(g_pedStorage, 0xA5, sizeof(g_pedStorage));
    std::memset(g_entityStorage, 0x5A, sizeof(g_entityStorage));
    std::memset(g_otherEntityStorage, 0x3C,
                sizeof(g_otherEntityStorage));

    // Default construction zeroes m_vecPos (CVector default
    // member initialisers; the original ctor is inline-only).
    CEntitySeekPosCalculatorFixedPos calc;
    CHECK(reinterpret_cast<const unsigned char*>(&calc.m_vecPos) -
              reinterpret_cast<const unsigned char*>(&calc) ==
          0x8);
    CHECK(Eq(calc.m_vecPos, 0.0f, 0.0f, 0.0f));

    calc.m_vecPos = CVector(10.0f, -20.0f, 30.5f);

    // Forwarding, exactly: ComputeClearTarget(ped, m_vecPos,
    // out) — same ped reference, target is &calc.m_vecPos
    // itself (not a copy, not the entity), out is the
    // caller's vector, written only by the callee.
    {
        CVector out(-1.0f, -1.0f, -1.0f);
        const int before = g_call.count;
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_call.count == before + 1);
        CHECK(g_call.ped == &FakePed());
        CHECK(g_call.target == &calc.m_vecPos);
        CHECK(Eq(g_call.targetValue, 10.0f, -20.0f, 30.5f));
        CHECK(g_call.out == &out);
        CHECK(Eq(out, 11.0f, -18.0f, 33.5f));
    }

    // Quirk, explicitly: the entity is ignored. A different
    // (differently poisoned) entity changes nothing — the
    // seek target stays the fixed m_vecPos.
    {
        CVector out1, out2;
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out1);
        calc.ComputeEntitySeekPos(FakePed(), FakeOtherEntity(),
                                  out2);
        CHECK(Eq(out1, out2.x, out2.y, out2.z));
        CHECK(Eq(g_call.targetValue, 10.0f, -20.0f, 30.5f));
    }

    // m_vecPos is read live on every call, not captured
    // anywhere else: mutating it changes the next target.
    {
        calc.m_vecPos = CVector(1.0f, 2.0f, 3.0f);
        CVector out;
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(Eq(g_call.targetValue, 1.0f, 2.0f, 3.0f));
        CHECK(Eq(out, 2.0f, 4.0f, 6.0f));
        calc.m_vecPos = CVector(10.0f, -20.0f, 30.5f);
    }

    // Virtual dispatch through a base reference reaches this
    // override (single vtable slot, DWARF TERAMATI), while a
    // plain base instance keeps its no-op behaviour.
    {
        const CEntitySeekPosCalculator& baseRef = calc;
        CVector out;
        const int before = g_call.count;
        baseRef.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                     out);
        CHECK(g_call.count == before + 1);
        CHECK(Eq(out, 11.0f, -18.0f, 33.5f));

        CEntitySeekPosCalculator plain;
        CVector out2(6.0f, 6.0f, 6.0f);
        plain.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                   out2);
        CHECK(g_call.count == before + 1); // base: no callee
        CHECK(Eq(out2, 6.0f, 6.0f, 6.0f)); // untouched
    }

    // A second instance carries its own fixed pos.
    {
        CEntitySeekPosCalculatorFixedPos other;
        other.m_vecPos = CVector(-5.0f, 0.25f, 100.0f);
        CVector out;
        other.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_call.target == &other.m_vecPos);
        CHECK(Eq(out, -4.0f, 2.25f, 103.0f));
    }

    std::printf(
        "test_entity_seek_pos_calculator_fixed_pos: OK\n");
    return 0;
}
