// Host tests for CEntitySeekPosCalculator
// (source/game/Task/EntitySeekPosCalculator.cpp). The reversed
// function has no externals at all (the original body is a
// bare `ret`, TERAMATI), so this test needs no stubs of any
// kind; the class vtable/typeinfo come from the real
// out-of-line definition. No vptr asserts. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Task/EntitySeekPosCalculator.h"

#define CHECK(x) assert(x)

namespace {

// CPed/CEntity are only forward-declared in the header and
// the base implementation reads neither argument (TERAMATI:
// bare ret), so poisoned stand-in storage is enough to form
// the references. If a future change made the base read them,
// these tests would be the wrong place to prove it anyway.
alignas(16) unsigned char g_pedStorage[256];
alignas(16) unsigned char g_entityStorage[256];

const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}
const CEntity& FakeEntity() {
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}

void CheckUntouched(const CVector& v, const CVector& before) {
    CHECK(std::memcmp(&v, &before, sizeof(CVector)) == 0);
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE in the header):
    // exactly one pointer, the vptr; no data members.
    CHECK(sizeof(CEntitySeekPosCalculator) == 0x8);
    CHECK(alignof(CEntitySeekPosCalculator) == alignof(void*));

    std::memset(g_pedStorage, 0xA5, sizeof(g_pedStorage));
    std::memset(g_entityStorage, 0x5A, sizeof(g_entityStorage));

    CEntitySeekPosCalculator calc;

    // Quirk, explicitly: the out vector is left bit-for-bit
    // as passed — not zeroed, not overwritten. Use values
    // whose bit patterns would expose any write, including
    // -0.0f and a NaN payload.
    {
        CVector out(1.5f, -0.0f, -1234.25f);
        const CVector before = out;
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CheckUntouched(out, before);
    }
    {
        CVector out;
        const std::uint32_t bits[3] = {0x7FC00001u, 0xFF800000u,
                                       0x00000001u}; // NaN, -inf, denormal
        std::memcpy(&out, bits, sizeof(bits));
        const CVector before = out;
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CheckUntouched(out, before);
    }
    {
        // Poisoned out storage: no byte is written.
        alignas(CVector) unsigned char buf[sizeof(CVector)];
        std::memset(buf, 0xFF, sizeof(buf));
        calc.ComputeEntitySeekPos(
            FakePed(), FakeEntity(),
            reinterpret_cast<CVector&>(buf));
        for (std::size_t i = 0; i < sizeof(buf); i++)
            CHECK(buf[i] == 0xFF);
    }

    // Repeated calls and a second instance behave identically
    // (no hidden state: the class has no data members).
    {
        CEntitySeekPosCalculator other;
        CVector out(3.0f, 4.0f, 5.0f);
        const CVector before = out;
        for (int i = 0; i < 3; i++)
            calc.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                      out);
        other.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CheckUntouched(out, before);
    }

    // Virtual dispatch through a base pointer reaches the
    // same no-op (single vtable slot, DWARF TERAMATI) — and a
    // derived override still wins, proving the slot is the
    // virtual one without asserting on the vptr itself.
    {
        struct Derived : CEntitySeekPosCalculator {
            void ComputeEntitySeekPos(const CPed&, const CEntity&,
                                      CVector& out) const override {
                out = CVector(9.0f, 8.0f, 7.0f);
            }
        };
        Derived derived;
        const CEntitySeekPosCalculator& baseRef = derived;
        CVector out(0.0f, 0.0f, 0.0f);
        baseRef.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                     out);
        CHECK(out.x == 9.0f && out.y == 8.0f && out.z == 7.0f);

        const CEntitySeekPosCalculator& plainRef = calc;
        CVector out2(6.0f, 6.0f, 6.0f);
        const CVector before2 = out2;
        plainRef.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                      out2);
        CheckUntouched(out2, before2);
    }

    std::printf("test_entity_seek_pos_calculator: OK\n");
    return 0;
}
