// Host tests for CScriptedEffectPairs
// (source/game/Renderer/ScriptedEffectPairs.cpp). The class
// has no external calls (TERAMATI from the disassembly), so
// there are no stubs at all -- no libc/libm/std::/new/delete
// or vtable/typeinfo stubs, and no vptr is asserted.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Renderer/ScriptedEffectPairs.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

const int32* Ints(const CScriptedEffectPair& pair) {
    return &pair.m_iEffect1;
}

bool PairIsFlushed(const CScriptedEffectPair& pair) {
    // Index 6 (m_iPartnerTask2, +0x18) is never stored by
    // ctor/Flush (TERAMATI 0x6C09F8/0x6C0A14).
    for (int i = 0; i < 8; ++i)
        if (i != 6 && Ints(pair)[i] != -1)
            return false;
    return !pair.m_bUsePartnerImmediately;
}

bool AllFlushed(const CScriptedEffectPairs& pairs) {
    if (pairs.m_iNoOfPairs != 0)
        return false;
    for (const CScriptedEffectPair& pair : pairs.m_pairs)
        if (!PairIsFlushed(pair))
            return false;
    return true;
}

CScriptedEffectPair MakePair(int32 base, uint8 boolByte) {
    CScriptedEffectPair pair;
    for (int i = 0; i < 8; ++i)
        const_cast<int32*>(Ints(pair))[i] = base + i;
    std::memcpy(&pair.m_bUsePartnerImmediately, &boolByte, 1);
    pair.m_pad21[0] = 0xA1;
    pair.m_pad21[1] = 0xA2;
    pair.m_pad21[2] = 0xA3;
    return pair;
}

bool PairEquals(const CScriptedEffectPair& pair, int32 base,
                uint8 boolByte) {
    for (int i = 0; i < 8; ++i)
        if (Ints(pair)[i] != base + i)
            return false;
    uint8 byte;
    std::memcpy(&byte, &pair.m_bUsePartnerImmediately, 1);
    return byte == boolByte;
}
} // namespace

int main() {
    // Ctor flushes everything, pad bytes untouched (quirk).
    {
        alignas(CScriptedEffectPairs) char buf[sizeof(
            CScriptedEffectPairs)];
        std::memset(buf, 0x5A, sizeof(buf));
        CScriptedEffectPairs* pairs =
            new (buf) CScriptedEffectPairs;
        CHECK(AllFlushed(*pairs));
        for (const CScriptedEffectPair& pair : pairs->m_pairs)
            for (uint8 pad : pair.m_pad21)
                CHECK(pad == 0x5A);
        pairs->~CScriptedEffectPairs();
    }

    // Flush resets a populated object, pads untouched.
    {
        CScriptedEffectPairs pairs;
        pairs.AddPair(MakePair(100, 1));
        pairs.AddPair(MakePair(200, 0));
        CHECK(pairs.m_iNoOfPairs == 2);
        pairs.Flush();
        CHECK(AllFlushed(pairs));
    }

    // AddPair appends in order, copies ints + bool byte
    // verbatim (non-0/1 byte included), not the pads.
    {
        CScriptedEffectPairs pairs;
        for (CScriptedEffectPair& pair : pairs.m_pairs)
            std::memset(pair.m_pad21, 0x77, 3);
        pairs.AddPair(MakePair(10, 1));
        pairs.AddPair(MakePair(20, 0));
        pairs.AddPair(MakePair(30, 0xAB));
        pairs.AddPair(MakePair(40, 1));
        CHECK(pairs.m_iNoOfPairs == 4);
        CHECK(PairEquals(pairs.m_pairs[0], 10, 1));
        CHECK(PairEquals(pairs.m_pairs[1], 20, 0));
        CHECK(PairEquals(pairs.m_pairs[2], 30, 0xAB));
        CHECK(PairEquals(pairs.m_pairs[3], 40, 1));
        for (const CScriptedEffectPair& pair : pairs.m_pairs)
            for (uint8 pad : pair.m_pad21)
                CHECK(pad == 0x77); // source pads 0xA1.. not copied

        // Full (> 3): silently does nothing.
        pairs.AddPair(MakePair(50, 1));
        CHECK(pairs.m_iNoOfPairs == 4);
        CHECK(PairEquals(pairs.m_pairs[3], 40, 1));

        // Count far past full: still nothing, count kept.
        pairs.m_iNoOfPairs = 100;
        pairs.AddPair(MakePair(60, 1));
        CHECK(pairs.m_iNoOfPairs == 100);
        CHECK(PairEquals(pairs.m_pairs[0], 10, 1));
    }

    // Negative count is not rejected (quirk): the pair lands
    // in the slot before m_pairs and the count increments
    // towards zero. Guard object in front absorbs the write.
    {
        CScriptedEffectPairs guard[2];
        CScriptedEffectPairs& pairs = guard[1];
        pairs.m_iNoOfPairs = -1;
        pairs.AddPair(MakePair(70, 1));
        // Destination was &pairs.m_pairs[-1], i.e. 0x20 bytes
        // before &pairs: the tail of guard[0]'s last pair.
        // Its bool byte lands exactly on m_iNoOfPairs's low
        // byte (stored before the count is reloaded and
        // incremented, TERAMATI order): 0xFFFFFFFF becomes
        // 0xFFFFFF01, then +1 gives -254, not 0.
        CHECK(pairs.m_iNoOfPairs == -254);
        const char* dst =
            reinterpret_cast<const char*>(&pairs) - 0x20;
        CScriptedEffectPair landed;
        std::memcpy(&landed, dst, sizeof(landed) - 3);
        // Ints as copied; bool byte now holds the count (2).
        CHECK(PairEquals(landed, 70, 2));
        // The object's own slots were not written. (No
        // further AddPair here: at count -254 it would write
        // far before the object, as in the original.)
        CHECK(PairIsFlushed(pairs.m_pairs[0]));
    }

    if (g_failures == 0)
        std::printf("test_scripted_effect_pairs: OK\n");
    return g_failures == 0 ? 0 : 1;
}
