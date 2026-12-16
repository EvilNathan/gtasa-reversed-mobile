// Host tests for CEntitySeekPosCalculatorEntitySurface
// (source/game/Task/EntitySeekPosCalculatorEntitySurface.cpp).
// The reversed function is a pure tail-call forwarder to
// CPedGeometryAnalyser::ComputeClosestSurfacePoint(const CPed&,
// CEntity&, CVector&) (0x5A9554, already reversed), so that
// callee is stubbed WEAK below, ahead of the out-of-line
// definition under test: the stub records its arguments, and
// the real PedGeometryAnalyser.cpp definition wins if the
// integrator links it into the same binary. The base class
// CEntitySeekPosCalculator is already reversed too; link its
// real EntitySeekPosCalculator.cpp (it provides the base
// vtable/typeinfo) instead of stubbing either. No vptr
// asserts. Reversed != verified: these tests pin the
// forwarding read from the disassembly, not device behaviour.
//
// Build (host):
//   g++ -std=c++17 -O2 -Isource
//     source/game/Task/EntitySeekPosCalculatorEntitySurface.cpp
//     source/game/Task/EntitySeekPosCalculator.cpp
//     tests/test_entity_seek_pos_calculator_entity_surface.cpp
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "game/Peds/PedGeometryAnalyser.h"
#include "game/Task/EntitySeekPosCalculatorEntitySurface.h"

#define CHECK(x) assert(x)

namespace {

int g_calls = 0;
const CPed* g_seenPed = nullptr;
CEntity* g_seenEntity = nullptr;
CVector* g_seenOut = nullptr;
bool g_returnValue = true;
CVector g_writeValue(11.0f, 22.0f, 33.0f);

// CPed/CEntity are only forward-declared in the headers and
// the function under test reads neither (TERAMATI: it only
// shuffles the reference registers), so poisoned stand-in
// storage is enough to form the references and check pointer
// identity through the forwarder.
alignas(16) unsigned char g_pedStorage[256];
alignas(16) unsigned char g_entityStorage[256];

const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}
const CEntity& FakeEntity() {
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}

void ResetStub(bool returnValue) {
    g_calls = 0;
    g_seenPed = nullptr;
    g_seenEntity = nullptr;
    g_seenOut = nullptr;
    g_returnValue = returnValue;
}

} // namespace

// Weak stub for the already-reversed callee (see header note).
__attribute__((weak)) bool
CPedGeometryAnalyser::ComputeClosestSurfacePoint(const CPed& ped,
                                                 CEntity& entity,
                                                 CVector& point) {
    g_calls++;
    g_seenPed = &ped;
    g_seenEntity = &entity;
    g_seenOut = &point;
    point = g_writeValue;
    return g_returnValue;
}

int main() {
    // Layout (also pinned by VALIDATE_SIZE in the header):
    // exactly one pointer — the inherited vptr, no data
    // members of its own (DWARF size 0x08, base at 0x00).
    CHECK(sizeof(CEntitySeekPosCalculatorEntitySurface) == 0x8);
    CHECK(sizeof(CEntitySeekPosCalculatorEntitySurface) ==
          sizeof(CEntitySeekPosCalculator));
    CHECK(alignof(CEntitySeekPosCalculatorEntitySurface) ==
          alignof(void*));

    std::memset(g_pedStorage, 0xA5, sizeof(g_pedStorage));
    std::memset(g_entityStorage, 0x5A, sizeof(g_entityStorage));

    const CEntitySeekPosCalculatorEntitySurface calc;

    // Direct call: ped/entity/out are forwarded by identity,
    // exactly once, and the callee's write lands in outSeekPos.
    // The entity address must survive the const_cast unchanged.
    {
        ResetStub(true);
        CVector out(1.0f, 2.0f, 3.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_calls == 1);
        CHECK(g_seenPed == &FakePed());
        CHECK(g_seenEntity ==
              const_cast<CEntity*>(&FakeEntity()));
        CHECK(g_seenOut == &out);
        CHECK(out.x == 11.0f && out.y == 22.0f && out.z == 33.0f);
    }

    // Quirk, explicitly: the callee's bool result is discarded.
    // A false ("no surface point") return neither throws the
    // write away nor substitutes a fallback position — the
    // caller just gets whatever the callee left in outSeekPos.
    {
        ResetStub(false);
        CVector out(4.0f, 5.0f, 6.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_calls == 1);
        CHECK(out.x == 11.0f && out.y == 22.0f && out.z == 33.0f);
    }

    // Virtual dispatch through a base reference reaches this
    // override (single vtable slot, DWARF TERAMATI), not the
    // base class's no-op — proven by the stub being called,
    // without asserting on the vptr itself.
    {
        ResetStub(true);
        const CEntitySeekPosCalculator& baseRef = calc;
        CVector out(0.0f, 0.0f, 0.0f);
        baseRef.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(g_calls == 1);
        CHECK(out.x == 11.0f && out.y == 22.0f && out.z == 33.0f);
    }

    // No hidden state: a second instance and repeated calls
    // forward identically (`this` is never read in the
    // original), and distinct out vectors stay distinct.
    {
        const CEntitySeekPosCalculatorEntitySurface other;
        ResetStub(true);
        CVector out1, out2;
        g_writeValue = CVector(-1.0f, -2.0f, -3.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out1);
        other.ComputeEntitySeekPos(FakePed(), FakeEntity(), out2);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out1);
        CHECK(g_calls == 3);
        CHECK(g_seenOut == &out1);
        CHECK(out1.x == -1.0f && out2.x == -1.0f);
        CHECK(out1.z == -3.0f && out2.z == -3.0f);
    }

    std::printf(
        "test_entity_seek_pos_calculator_entity_surface: OK\n");
    return 0;
}
