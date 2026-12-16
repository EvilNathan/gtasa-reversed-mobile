// Host tests for CEntitySeekPosCalculatorStandard
// (source/game/Task/EntitySeekPosCalculatorStandard.cpp).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly at 0x3FECF8, not device behaviour.
// No vptr asserts.
//
// The only external the reversed TU needs is the base class
// (its vtable/typeinfo, keyed on the base
// ComputeEntitySeekPos). The base is already reversed
// (Task/EntitySeekPosCalculator.cpp, body is a bare `ret`),
// so it is stubbed here as a weak out-of-line definition up
// front: standalone test links use this inert copy, and when
// the real base TU is linked too its strong definition wins.
// CEntity/CPed are never constructed: the original reads only
// entity.m_pMat (+0x18), m_transform.m_translate (+0x08) and
// m_pMat->tx (+0x30), so raw storage laid out at those exact
// offsets is both sufficient and a check of the offsets.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Task/EntitySeekPosCalculatorStandard.h"

__attribute__((weak)) void
CEntitySeekPosCalculator::ComputeEntitySeekPos(
    const CPed&, const CEntity&, CVector&) const {}

#define CHECK(x) assert(x)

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
float GetFloat(const unsigned char* base, std::size_t off) {
    float v;
    std::memcpy(&v, base + off, sizeof(v));
    return v;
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
}

void CheckOut(const CVector& out, float x, float y, float z) {
    CHECK(out.x == x && out.y == y && out.z == z);
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE in the header):
    // exactly one pointer, the inherited vptr; no members.
    CHECK(sizeof(CEntitySeekPosCalculatorStandard) == 0x8);
    CHECK(alignof(CEntitySeekPosCalculatorStandard) ==
          alignof(void*));

    CEntitySeekPosCalculatorStandard calc;

    // No matrix: seek position is the transform translation,
    // verbatim; the previous out value is fully overwritten.
    {
        SetupEntity(false);
        CVector out(999.0f, 999.0f, 999.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CheckOut(out, 10.0f, -20.0f, 30.5f);
        // Heading and poison around the read fields untouched.
        CHECK(GetFloat(g_entityStorage, 0x14) == 1.25f);
        CHECK(g_entityStorage[0x20] == 0x5A);
    }

    // Matrix allocated: matrix translation wins over the
    // transform, even though the transform still holds a
    // different position.
    {
        SetupEntity(true);
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CheckOut(out, -1.0f, 2.0f, -3.75f);
        CHECK(GetFloat(g_entityStorage, 0x08) == 10.0f);
    }

    // Bit-exact copy: -0.0f, a NaN payload and a denormal in
    // the source come through unchanged (plain loads/stores
    // in the original, no arithmetic).
    {
        SetupEntity(false);
        const std::uint32_t bits[3] = {0x80000000u, 0x7FC00001u,
                                       0x00000001u};
        std::memcpy(g_entityStorage + 0x08, bits, sizeof(bits));
        CVector out(1.0f, 2.0f, 3.0f);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CHECK(std::memcmp(&out, bits, sizeof(bits)) == 0);
    }

    // Quirk: `this` and the ped are never read — a second
    // instance and differently-poisoned ped storage give the
    // identical result.
    {
        SetupEntity(true);
        CEntitySeekPosCalculatorStandard other;
        std::memset(g_pedStorage, 0x00, sizeof(g_pedStorage));
        CVector out(0.0f, 0.0f, 0.0f);
        other.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
        CheckOut(out, -1.0f, 2.0f, -3.75f);
    }

    // Store-order quirk: z is stored before x/y are loaded.
    // With outSeekPos placed so out.z aliases the source x
    // (out at entity+0x00, source at entity+0x08), the z
    // store overwrites source x first, so out.x then reads
    // back z: result (z, y, z), not (x, y, z).
    {
        SetupEntity(false);
        CVector& aliased =
            reinterpret_cast<CVector&>(g_entityStorage[0]);
        calc.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                  aliased);
        CheckOut(aliased, 30.5f, -20.0f, 30.5f);
    }

    // Virtual dispatch through a base reference reaches the
    // Standard override (single vtable slot), while a plain
    // base object keeps the base no-op.
    {
        SetupEntity(false);
        const CEntitySeekPosCalculator& baseRef = calc;
        CVector out(0.0f, 0.0f, 0.0f);
        baseRef.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                     out);
        CheckOut(out, 10.0f, -20.0f, 30.5f);

        CEntitySeekPosCalculator plain;
        CVector out2(6.0f, 6.0f, 6.0f);
        plain.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                   out2);
        CheckOut(out2, 6.0f, 6.0f, 6.0f);
    }

    std::printf("test_entity_seek_pos_calculator_standard: OK\n");
    return 0;
}
