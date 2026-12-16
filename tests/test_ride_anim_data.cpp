// Host tests for CRideAnimData (Animation/RideAnimData.cpp).
// No device, no game process. The class touches no external
// symbols, so there is nothing to stub: no weak/strong stubs,
// and no libc/std::/new/delete or vtable/typeinfo stubs.
// Reversed, NOT verified.
#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Animation/RideAnimData.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// noinline so the optimiser cannot fold post-dtor reads back
// to the pre-dtor stores.
__attribute__((noinline)) static std::uint32_t WordAt(
    const std::uint8_t* buf, int offset) {
    std::uint32_t v;
    std::memcpy(&v, buf + offset, sizeof(v));
    return v;
}

static bool AllZero(const CRideAnimData& d) {
    return d.m_animGroup == 0 && d.m_fBarSteerAngle == 0.0f &&
           d.m_fLeanAngle == 0.0f && d.m_fDesiredLeanAngle == 0.0f &&
           d.m_fLeanFwd == 0.0f && d.m_fAnimLeanLeft == 0.0f &&
           d.m_fAnimLeanFwd == 0.0f;
}

int main() {
    // Ctor zeroes the whole 0x1C object over poison — every
    // word bit-exact +0, m_animGroup included — and writes
    // nothing past it (guard bytes keep their poison).
    {
        alignas(16) std::uint8_t buf[0x30];
        std::memset(buf, 0xAB, sizeof(buf));
        // No () here: value-initialisation would zero the
        // object before the ctor and hide what it writes.
        CRideAnimData* d = new (buf) CRideAnimData;
        CHECK(AllZero(*d));
        for (int i = 0; i < 0x1C; i += 4)
            CHECK(WordAt(buf, i) == 0);
        for (int i = 0x1C; i < 0x30; ++i)
            CHECK(buf[i] == 0xAB);
        d->~CRideAnimData();
    }

    // Plain construction, including an array (each element's
    // ctor runs, as for the CBike/CQuadBike members).
    {
        CRideAnimData a;
        CHECK(AllZero(a));
        CRideAnimData items[3];
        for (int i = 0; i < 3; ++i)
            CHECK(AllZero(items[i]));
    }

    // Quirk: re-constructing a live object wipes everything,
    // m_animGroup and all lean/steer values alike (callers
    // such as CBike set m_animGroup only after construction).
    {
        CRideAnimData d;
        d.m_animGroup = 10;
        d.m_fBarSteerAngle = 0.5f;
        d.m_fLeanAngle = -0.25f;
        d.m_fDesiredLeanAngle = 0.75f;
        d.m_fLeanFwd = 1.0f;
        d.m_fAnimLeanLeft = -1.0f;
        d.m_fAnimLeanFwd = 2.0f;
        new (&d) CRideAnimData;
        CHECK(AllZero(d));
    }

    // Quirk: the dtor is empty — every value survives it
    // verbatim in the storage, guard bytes untouched.
    {
        alignas(16) std::uint8_t buf[0x30];
        std::memset(buf, 0xAB, sizeof(buf));
        CRideAnimData* d = new (buf) CRideAnimData;
        d->m_animGroup = 7;
        d->m_fBarSteerAngle = 0.5f;
        d->m_fLeanAngle = -0.25f;
        d->m_fDesiredLeanAngle = 0.75f;
        d->m_fLeanFwd = 1.0f;
        d->m_fAnimLeanLeft = -1.0f;
        d->m_fAnimLeanFwd = 2.0f;
        std::uint32_t before[7];
        for (int i = 0; i < 7; ++i)
            before[i] = WordAt(buf, i * 4);
        d->~CRideAnimData();
        for (int i = 0; i < 7; ++i)
            CHECK(WordAt(buf, i * 4) == before[i]);
        for (int i = 0x1C; i < 0x30; ++i)
            CHECK(buf[i] == 0xAB);
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all CRideAnimData tests passed\n");
    return 0;
}
