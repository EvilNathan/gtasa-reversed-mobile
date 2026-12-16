// Host tests for FxInfoUnderwater_c (Fx/FxInfoUnderwater.cpp).
// Symbols already reversed elsewhere (FxInterpInfoU255_c
// ctor/dtor/Load) are stubbed weak at the front, out-of-line;
// the not-yet-reversed base FxInfo_c dtor is stubbed strong.
// No libc/std::/new/delete or vtable/typeinfo stubs, and no
// vptr assertions. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoUnderwater.h"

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
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;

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

__attribute__((weak)) void InterpLoadStub(void* self,
                                          unsigned long long file)
    asm("_ZN18FxInterpInfoU255_c4LoadEy");
__attribute__((weak)) void InterpLoadStub(void* self,
                                          unsigned long long file) {
    ++interpLoadCalls;
    interpThis = self;
    interpLoadFile = file;
}

// ---- strong stub: base FxInfo_c not yet reversed ----
// Pure-virtual dtor definition; also emits the base
// vtable/typeinfo naturally.
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: m_type set, m_numAttribs = 0,
    // no m_keys allocation (interp ctor's nullptr stands),
    // m_timeModeParticle left untouched.
    alignas(16) uint8 raw[sizeof(FxInfoUnderwater_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    FxInfoUnderwater_c* uw = new (raw) FxInfoUnderwater_c();
    CHECK(interpCtorCalls == 1);
    CHECK(interpThis == &uw->m_interpInfo);
    CHECK(uw->m_type == 0x2400);
    CHECK(uw->m_interpInfo.m_numAttribs == 0);
    CHECK(uw->m_interpInfo.m_looped == 0);
    CHECK(uw->m_interpInfo.m_times == nullptr);
    CHECK(uw->m_interpInfo.m_keys == nullptr);
    CHECK(raw[0x0A] == 0xAB); // m_timeModeParticle uninitialised

    // Load forwards the file even with 0 attribs; version is
    // ignored.
    uw->Load(0x1234, 1);
    CHECK(interpLoadCalls == 1);
    CHECK(interpThis == &uw->m_interpInfo);
    CHECK(interpLoadFile == 0x1234);
    uw->Load(0x5678, 999);
    CHECK(interpLoadCalls == 2);
    CHECK(interpLoadFile == 0x5678);

    // GetValue stores byte 1 at out+0x29
    // (hasUnderwaterInfo) and touches nothing else, whatever
    // a/b/c/d/flag say.
    MovementInfo_t info;
    std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
    uw->GetValue(0.5f, 9.0f, 8.0f, 7.0f, 1, &info);
    CHECK(info.hasUnderwaterInfo == 1);
    const uint8* bytes = reinterpret_cast<const uint8*>(&info);
    bool restUntouched = true;
    for (std::size_t i = 0; i < sizeof(info); ++i) {
        if (i == 0x29)
            continue;
        if (bytes[i] != 0xCD)
            restUntouched = false;
    }
    CHECK(restUntouched);
    CHECK(info.hasFloatInfo == 0xCD);

    // flag = 0 and different floats: marker is unconditional.
    MovementInfo_t info2;
    std::memset(static_cast<void*>(&info2), 0, sizeof(info2));
    uw->GetValue(-1.0f, -2.0f, -3.0f, -4.0f, 0, &info2);
    CHECK(info2.hasUnderwaterInfo == 1);
    CHECK(info2.hasFloatInfo == 0);

    // Dtor destroys m_interpInfo only.
    uw->~FxInfoUnderwater_c();
    CHECK(interpDtorCalls == 1);
    CHECK(interpThis == &uw->m_interpInfo);

    // Deleting through the base (D0 path) also destroys the
    // interp member exactly once.
    FxInfo_c* base = new FxInfoUnderwater_c();
    CHECK(base->m_type == 0x2400);
    const int dtorBefore = interpDtorCalls;
    delete base;
    CHECK(interpDtorCalls == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_fx_info_underwater: OK\n");
    return failures ? 1 : 0;
}
