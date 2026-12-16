// Host tests for FxInfoSelfLit_c (Fx/FxInfoSelfLit.cpp).
// Symbols already reversed elsewhere (FxInterpInfoU255_c
// ctor/dtor) are stubbed weak at the front, out-of-line; the
// not-yet-reversed base FxInfo_c dtor is stubbed strong. No
// libc/std::/new/delete or vtable/typeinfo stubs, and no
// vptr assertions. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoSelfLit.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere ----
// FxInterpInfoU255_c stubs mimic the reversed bodies' visible
// effects (ctor zeroes m_looped/m_times/m_keys only).
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static void* interpThis = nullptr;

__attribute__((weak)) void InterpCtorStub(void* self)
    asm("_ZN18FxInterpInfoU255_cC1Ev");
__attribute__((weak)) void InterpCtorStub(void* self) {
    ++interpCtorCalls;
    interpThis = self;
    uint8* p = static_cast<uint8*>(self);
    p[0x08] = 0; // m_looped
    std::memset(p + 0x10, 0, sizeof(void*)); // m_times
    std::memset(p + 0x18, 0, sizeof(void*)); // m_keys
}

__attribute__((weak)) void InterpDtorStub(void* self)
    asm("_ZN18FxInterpInfoU255_cD1Ev");
__attribute__((weak)) void InterpDtorStub(void* self) {
    ++interpDtorCalls;
    interpThis = self;
}

// ---- strong stub: base FxInfo_c not yet reversed ----
// Pure-virtual dtor definition; also emits the base
// vtable/typeinfo naturally.
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: m_type/m_numAttribs set, no
    // m_keys allocation (stays null from the interp ctor),
    // m_timeModeParticle left untouched.
    alignas(16) uint8 raw[sizeof(FxInfoSelfLit_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    FxInfoSelfLit_c* selfLit = new (raw) FxInfoSelfLit_c();
    CHECK(interpCtorCalls == 1);
    CHECK(interpThis == &selfLit->m_interpInfo);
    CHECK(selfLit->m_type == 0x4200);
    CHECK(selfLit->m_interpInfo.m_numAttribs == 0);
    CHECK(selfLit->m_interpInfo.m_looped == 0);
    CHECK(selfLit->m_interpInfo.m_times == nullptr);
    CHECK(selfLit->m_interpInfo.m_keys == nullptr);
    CHECK(raw[0x0A] == 0xAB); // m_timeModeParticle uninitialised

    // Load is a no-op for any file/version and does not touch
    // the object.
    alignas(16) uint8 snapshot[sizeof(FxInfoSelfLit_c)];
    std::memcpy(snapshot, raw, sizeof(raw));
    selfLit->Load(0x1234, 1);
    selfLit->Load(0, 999);
    CHECK(std::memcmp(snapshot, raw, sizeof(raw)) == 0);

    // GetValue sets only isSelfLit (out+0x37) to 1; a/b/c/d/
    // flag and the rest of `out` are untouched.
    RenderInfo_t info;
    std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
    info.isSelfLit = 0;
    selfLit->GetValue(0.5f, 9.0f, 8.0f, 7.0f, 1, &info);
    CHECK(info.isSelfLit == 1);
    const uint8* bytes = reinterpret_cast<const uint8*>(&info);
    bool restUntouched = true;
    for (std::size_t i = 0; i < sizeof(info); ++i) {
        if (i == 0x37)
            continue;
        if (bytes[i] != 0xCD)
            restUntouched = false;
    }
    CHECK(restUntouched);

    // Different a/b/c/d/flag: identical result, and it never
    // writes 0 back.
    RenderInfo_t info2;
    std::memset(static_cast<void*>(&info2), 0, sizeof(info2));
    selfLit->GetValue(-1.0f, -2.0f, -3.0f, -4.0f, 0, &info2);
    CHECK(info2.isSelfLit == 1);
    selfLit->GetValue(0.0f, 0.0f, 0.0f, 0.0f, 0, &info2);
    CHECK(info2.isSelfLit == 1);

    // Dtor destroys m_interpInfo only.
    selfLit->~FxInfoSelfLit_c();
    CHECK(interpDtorCalls == 1);
    CHECK(interpThis == &selfLit->m_interpInfo);

    // Deleting through the base (D0 path) also destroys the
    // interp member exactly once.
    FxInfo_c* base = new FxInfoSelfLit_c();
    CHECK(base->m_type == 0x4200);
    const int dtorBefore = interpDtorCalls;
    delete base;
    CHECK(interpDtorCalls == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_fx_info_self_lit: OK\n");
    return failures ? 1 : 0;
}
