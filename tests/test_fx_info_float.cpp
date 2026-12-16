// Host tests for FxInfoFloat_c (Fx/FxInfoFloat.cpp).
// Symbols already reversed elsewhere (FxInterpInfoFloat_c
// ctor/dtor/Load) are stubbed weak at the front, out-of-line;
// the not-yet-reversed bases FxInfo_c / FxInterpInfo_c are
// stubbed strong and inert. No libc/std::/new/delete or
// vtable/typeinfo stubs, no vptr asserts. Reversed, NOT
// verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoFloat.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere ----
// Mimic the reversed FxInterpInfoFloat_c bodies' observable
// effects (ctor zeroes m_looped/m_times/m_keys only) while
// recording calls.
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;

__attribute__((weak)) FxInterpInfoFloat_c::FxInterpInfoFloat_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
}
__attribute__((weak)) FxInterpInfoFloat_c::~FxInterpInfoFloat_c() {
    ++interpDtorCalls;
}
__attribute__((weak)) void
FxInterpInfoFloat_c::Load(unsigned long long file) {
    ++interpLoadCalls;
    interpLoadFile = file;
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

int main() {
    // Ctor: type 0x2200, numAttribs 0, no m_keys allocation;
    // m_timeModeParticle and m_numKeys left uninitialised
    // (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoFloat_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoFloat_c* info = new (storage) FxInfoFloat_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x2200);
    CHECK(info->m_timeModeParticle == 0xAB);
    CHECK(info->m_interpInfo.m_looped == 0);
    CHECK(info->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(info->m_interpInfo.m_numAttribs == 0);
    CHECK(info->m_interpInfo.m_times == nullptr);
    CHECK(info->m_interpInfo.m_keys == nullptr);

    // Load forwards the file (even with 0 attribs) and
    // ignores the version.
    info->Load(0x1234, 0);
    CHECK(interpLoadCalls == 1 && interpLoadFile == 0x1234);
    info->Load(0x5678, 99);
    CHECK(interpLoadCalls == 2 && interpLoadFile == 0x5678);

    // GetValue sets only hasFloatInfo (+0x28) to 1; a/b/c/d/
    // flag and the rest of MovementInfo_t are untouched.
    MovementInfo_t movement;
    std::memset(static_cast<void*>(&movement), 0xAB, sizeof(movement));
    movement.hasFloatInfo = 0;
    movement.hasUnderwaterInfo = 0;
    movement.pos.x = 3.0f;
    movement.vel.y = 4.0f;
    info->GetValue(0.5f, 100.0f, -2.0f, 9.0f, 1, &movement);
    CHECK(movement.hasFloatInfo == 1);
    CHECK(movement.hasUnderwaterInfo == 0);
    CHECK(movement.pos.x == 3.0f && movement.vel.y == 4.0f);
    // Idempotent, and flag 0 does not clear it.
    info->GetValue(-1.0f, 0.0f, 0.0f, 0.0f, 0, &movement);
    CHECK(movement.hasFloatInfo == 1);
    // Writes the full byte 1 over any prior value.
    movement.hasFloatInfo = 0x7F;
    info->GetValue(0.0f, 0.0f, 0.0f, 0.0f, 0, &movement);
    CHECK(movement.hasFloatInfo == 1);

    // Dtor destroys m_interpInfo.
    info->~FxInfoFloat_c();
    CHECK(interpDtorCalls == 1);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoFloat_c;
    CHECK(heap->m_type == 0x2200);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_float: OK\n");
    return failures ? 1 : 0;
}
