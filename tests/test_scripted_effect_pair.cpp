// Host tests for CScriptedEffectPair
// (source/game/Renderer/ScriptedEffectPair.cpp). The class
// has no external calls (TERAMATI from the disassembly), so
// there are no stubs at all -- no libc/libm/std::/new/delete
// or vtable/typeinfo stubs, and no vptr is asserted.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Renderer/ScriptedEffectPair.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

bool IsFlushed(const CScriptedEffectPair& pair) {
    const int32* ints = &pair.m_iEffect1;
    // m_iPartnerTask2 (index 6, +0x18) is never stored by
    // ctor/Flush (TERAMATI 0x6C09F8/0x6C0A14), so it is
    // excluded here.
    for (int i = 0; i < 8; ++i)
        if (i != 6 && ints[i] != -1)
            return false;
    uint8 byte;
    std::memcpy(&byte, &pair.m_bUsePartnerImmediately, 1);
    return byte == 0;
}

void Dirty(CScriptedEffectPair& pair, int32 base) {
    int32* ints = &pair.m_iEffect1;
    for (int i = 0; i < 8; ++i)
        ints[i] = base + i;
    // Non-0/1 bool byte: Flush must still store a zero byte
    // (strb wzr in the original, TERAMATI).
    const uint8 byte = 0xAB;
    std::memcpy(&pair.m_bUsePartnerImmediately, &byte, 1);
}
} // namespace

int main() {
    // Ctor flushes everything, pad bytes untouched (quirk).
    {
        alignas(CScriptedEffectPair) char buf[sizeof(
            CScriptedEffectPair)];
        std::memset(buf, 0x5A, sizeof(buf));
        CScriptedEffectPair* pair =
            new (buf) CScriptedEffectPair;
        CHECK(IsFlushed(*pair));
        for (uint8 pad : pair->m_pad21)
            CHECK(pad == 0x5A);
        pair->~CScriptedEffectPair();
    }

    // Flush resets a populated object (incl. a non-0/1 bool
    // byte), pads untouched, and is idempotent.
    {
        CScriptedEffectPair pair;
        Dirty(pair, 100);
        std::memset(pair.m_pad21, 0x77, 3);
        pair.Flush();
        CHECK(IsFlushed(pair));
        for (uint8 pad : pair.m_pad21)
            CHECK(pad == 0x77);
        pair.Flush();
        CHECK(IsFlushed(pair));
    }

    // Dtor modifies nothing (bare ret in the original).
    {
        alignas(CScriptedEffectPair) char buf[sizeof(
            CScriptedEffectPair)];
        CScriptedEffectPair* pair =
            new (buf) CScriptedEffectPair;
        Dirty(*pair, 200);
        std::memset(pair->m_pad21, 0x33, 3);
        char before[sizeof(CScriptedEffectPair)];
        std::memcpy(before, buf, sizeof(before));
        pair->~CScriptedEffectPair();
        CHECK(std::memcmp(before, buf, sizeof(before)) == 0);
    }

    // Array construction flushes every element; instances
    // are independent.
    {
        CScriptedEffectPair pairs[4];
        for (const CScriptedEffectPair& pair : pairs)
            CHECK(IsFlushed(pair));
        Dirty(pairs[1], 300);
        pairs[1].Flush();
        CHECK(IsFlushed(pairs[1]));
        Dirty(pairs[2], 400);
        CHECK(IsFlushed(pairs[0]));
        CHECK(IsFlushed(pairs[3]));
        CHECK(pairs[2].m_iEffect1 == 400);
        CHECK(pairs[2].m_iPartnerUseMode2 == 407);
    }

    if (g_failures == 0)
        std::printf("test_scripted_effect_pair: OK\n");
    return g_failures == 0 ? 0 : 1;
}
