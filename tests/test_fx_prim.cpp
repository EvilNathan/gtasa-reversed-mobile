// Host tests for FxPrim_c. The class touches no external
// symbols, so there is nothing to stub: no weak/strong
// stubs, and no libc/std::/new/delete or vtable/typeinfo
// stubs. The pure-virtual slots are overridden inertly by
// the concrete test derived class below (strong, out of
// line, as a real derived class would). vptr is never
// asserted.
#include <cstdio>
#include <cstring>
#include <new>

#undef NDEBUG
#include <cassert>
#define CHECK(cond) assert(cond)

#include "../source/game/Fx/FxPrim.h"

// Concrete derived class to instantiate the abstract base.
// Also proves the tail-padding reuse: m_tailFloat must land
// at 0x1C (where FxEmitter_c::m_particleCount sits) and the
// derived size must stay 0x20, which only holds because
// FxPrim_c has no explicit pad array after m_enabled.
class TestPrim : public FxPrim_c {
public:
    float m_tailFloat; // 0x1C, in FxPrim_c tail padding

    using FxPrim_c::Enable;
    using FxPrim_c::m_bpPtr;
    using FxPrim_c::m_enabled;
    using FxPrim_c::m_fxSysPtr;

    void DestroyBase() { this->FxPrim_c::~FxPrim_c(); }

    uint8 Init(FxPrimBP_c*, FxSystem_c*) override { return 0; }
    void Update(float, float) override {}
    void Reset() override {}
    void AddParticle(RwV3d*, RwV3d*, float, FxPrtMult_c*,
                     float, float, uint8) override {}
    void AddParticle(RwMatrixTag*, RwV3d*, float,
                     FxPrtMult_c*, float, float,
                     uint8) override {}
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(TestPrim, 0x20);
VALIDATE_OFFSET(TestPrim, m_tailFloat, 0x1C);
#pragma GCC diagnostic pop

// noinline so the optimiser cannot fold post-dtor byte
// reads back to the pre-dtor stores.
__attribute__((noinline)) static uint8 ByteAt(
    const uint8* buf, int offset) {
    return buf[offset];
}

int main() {
    // --- ctor: pointers nulled, enabled = 1 ---
    {
        TestPrim prim;
        CHECK(prim.m_bpPtr == nullptr);
        CHECK(prim.m_fxSysPtr == nullptr);
        CHECK(prim.m_enabled == 1);
    }

    // --- ctor leaves tail padding untouched ---
    {
        alignas(16) uint8 buf[0x20];
        std::memset(buf, 0xAB, sizeof(buf));
        // No () here: value-initialisation would zero the
        // whole object (incl. tail padding) before the ctor.
        TestPrim* prim = new (buf) TestPrim;
        CHECK(prim->m_bpPtr == nullptr);
        CHECK(prim->m_fxSysPtr == nullptr);
        CHECK(prim->m_enabled == 1);
        // 0x19..0x1F poison survives the base ctor (the
        // derived float member is uninitialised, as in the
        // original FxEmitter_c).
        for (int i = 0x19; i < 0x20; ++i) {
            CHECK(buf[i] == 0xAB);
        }
        prim->~TestPrim();
    }

    // --- Enable stores the raw byte, no normalisation ---
    {
        TestPrim prim;
        prim.Enable(0);
        CHECK(prim.m_enabled == 0);
        prim.Enable(1);
        CHECK(prim.m_enabled == 1);
        prim.Enable(0xAB);
        CHECK(prim.m_enabled == 0xAB);
        prim.Enable(0xFF);
        CHECK(prim.m_enabled == 0xFF);
    }

    // --- dtor keeps m_enabled/tail (it also nulls both
    //     pointers in the source, but host g++ -O2
    //     dead-store-eliminates those stores, so they are
    //     not observable here; NDK clang arm64 keeps the
    //     exact `stp xzr, xzr, [x0, #8]` of the original,
    //     verified from the object disassembly) ---
    {
        alignas(16) uint8 buf[0x20];
        TestPrim* prim = new (buf) TestPrim;
        // Non-null sentinels (never dereferenced).
        prim->m_bpPtr =
            reinterpret_cast<FxPrimBP_c*>(buf);
        prim->m_fxSysPtr =
            reinterpret_cast<FxSystem_c*>(buf + 8);
        prim->Enable(0xAB);
        std::memset(buf + 0x19, 0xCD, 0x20 - 0x19);
        prim->~TestPrim();
        // Read the raw bytes: the object is destroyed.
        CHECK(ByteAt(buf, 0x18) == 0xAB); // m_enabled kept
        for (int i = 0x19; i < 0x20; ++i) {
            CHECK(ByteAt(buf, i) == 0xCD);
        }
    }

    // --- base dtor body runs via the derived class ---
    {
        alignas(16) uint8 buf[0x20];
        TestPrim* prim = new (buf) TestPrim;
        prim->Enable(0x5A);
        prim->DestroyBase(); // protected base dtor
        CHECK(ByteAt(buf, 0x18) == 0x5A);
    }

    std::printf("test_fx_prim: all checks passed\n");
    return 0;
}
