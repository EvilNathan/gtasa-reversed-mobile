// Host tests for CScripted2dEffects
// (source/game/Renderer/Scripted2dEffects.cpp).
// Recording fakes for the two externals: the stub for the
// already-reversed CPedAttractorManager::RemoveEffect is
// weak (attribute in front of the out-of-line definition),
// GetPedAttractorManager (not yet reversed) is strong and
// lives only here. No libc/libm/std::/global new/delete or
// vtable/typeinfo stubs; no vptr is ever asserted.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Renderer/Scripted2dEffects.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

using S = CScripted2dEffects;

char g_manager[8];
int g_managerCalls = 0;
int g_removeCalls = 0;
const void* g_removeManager = nullptr;
const C2dEffect* g_removeEffect = nullptr;
bool g_activatedAtRemove = true;
int32 g_removeIndex = -1;
} // namespace

// --- strong stub (not yet reversed) ---------------------------
void* StubGetManager() asm("_Z22GetPedAttractorManagerv");
void* StubGetManager() {
    ++g_managerCalls;
    return g_manager;
}

// --- weak stub (already reversed) -----------------------------
__attribute__((weak)) bool StubRemoveEffect(
    const void* manager, const C2dEffect* effect)
    asm("_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffect");
__attribute__((weak)) bool StubRemoveEffect(
    const void* manager, const C2dEffect* effect) {
    ++g_removeCalls;
    g_removeManager = manager;
    g_removeEffect = effect;
    g_removeIndex = static_cast<int32>(effect - S::ms_effects);
    if (g_removeIndex >= 0 && g_removeIndex < 64)
        g_activatedAtRemove = S::ms_activated[g_removeIndex];
    return true; // discarded by the caller in the original
}

namespace {

void DirtyAll() {
    for (int32 i = 0; i < 64; ++i) {
        S::ms_activated[i] = true;
        S::ScriptReferenceIndex[i] = static_cast<uint16>(100 + i);
        S::ms_effectSequenceTaskIDs[i] = 1000 + i;
        S::ms_useAgainFlags[i] = true;
        S::ms_radii[i] = 42.0f;
        for (int32 k = 0; k < 4; ++k) {
            S::ms_userLists[i].m_userTypes[k] = 10 + k;
            S::ms_userLists[i].m_userTypesByPedType[k] = 20 + k;
        }
        S::ms_userLists[i].m_bUseList = true;
        S::ms_userLists[i].m_pad21[0] = 0x5A;
        S::ms_effectPairs[i].m_iNoOfPairs = 3;
        for (CScriptedEffectPair& pair :
             S::ms_effectPairs[i].m_pairs) {
            pair.m_iEffect1 = 1;
            pair.m_iWaitingTask1 = 2;
            pair.m_iPartnerTask1 = 3;
            pair.m_iPartnerUseMode1 = 4;
            pair.m_iEffect2 = 5;
            pair.m_iWaitingTask2 = 6;
            pair.m_iPartnerTask2 = 7;
            pair.m_iPartnerUseMode2 = 8;
            pair.m_bUsePartnerImmediately = true;
            pair.m_pad21[0] = 0xA5;
        }
        S::ms_effects[i].m_posn.x = 100.0f + i;
        S::ms_effects[i].m_type = 7;
        S::ms_effects[i].attr[0] = 0x3C;
    }
}

bool UserListFlushed(const CEffectUserList& list) {
    for (int32 k = 0; k < 4; ++k) {
        if (list.m_userTypes[k] != -1 ||
            list.m_userTypesByPedType[k] != -1)
            return false;
    }
    return !list.m_bUseList;
}

bool PairsFlushed(const CScriptedEffectPairs& pairs) {
    if (pairs.m_iNoOfPairs != 0)
        return false;
    for (const CScriptedEffectPair& pair : pairs.m_pairs) {
        if (pair.m_iEffect1 != -1 || pair.m_iWaitingTask1 != -1 ||
            pair.m_iPartnerTask1 != -1 ||
            pair.m_iPartnerUseMode1 != -1 ||
            pair.m_iEffect2 != -1 || pair.m_iWaitingTask2 != -1 ||
            // m_iPartnerTask2 (+0x18) untouched by Flush
            // (TERAMATI 0x6C0A14).
            pair.m_iPartnerUseMode2 != -1 ||
            pair.m_bUsePartnerImmediately)
            return false;
    }
    return true;
}

void TestInitSaveLoad() {
    DirtyAll();
    S::Init();
    for (int32 i = 0; i < 64; ++i) {
        CHECK(!S::ms_activated[i]);
        CHECK(S::ScriptReferenceIndex[i] == 1); // quirk
        CHECK(S::ms_effectSequenceTaskIDs[i] == -1);
        CHECK(!S::ms_useAgainFlags[i]);
        CHECK(S::ms_radii[i] == -1.0f);
        CHECK(UserListFlushed(S::ms_userLists[i]));
        CHECK(PairsFlushed(S::ms_effectPairs[i]));
        // Pad bytes and ms_effects are untouched (quirks).
        CHECK(S::ms_userLists[i].m_pad21[0] == 0x5A);
        CHECK(S::ms_effectPairs[i].m_pairs[0].m_pad21[0] == 0xA5);
        CHECK(S::ms_effects[i].m_posn.x == 100.0f + i);
        CHECK(S::ms_effects[i].m_type == 7);
        CHECK(S::ms_effects[i].attr[0] == 0x3C);
    }
    // Save/Load are empty in the original.
    S::ms_activated[5] = true;
    S::ms_radii[5] = 9.0f;
    S::Save();
    S::Load();
    CHECK(S::ms_activated[5]);
    CHECK(S::ms_radii[5] == 9.0f);
}

void TestAdd() {
    S::Init();
    // Slot 0 sentinels Add must not touch.
    S::ScriptReferenceIndex[0] = 77;
    S::ms_effects[0].m_posn.x = 123.0f;
    S::ms_useAgainFlags[0] = true;
    S::ms_effectSequenceTaskIDs[0] = 5;
    S::ms_userLists[0].m_userTypes[0] = 9;
    S::ms_userLists[0].m_bUseList = true;
    S::ms_effectPairs[0].m_iNoOfPairs = 2;

    CHECK(S::AddScripted2DEffect(2.5f) == 0);
    CHECK(S::ms_activated[0]);
    CHECK(S::ms_radii[0] == 2.5f);
    CHECK(S::ms_effectSequenceTaskIDs[0] == -1);
    CHECK(!S::ms_useAgainFlags[0]);
    CHECK(UserListFlushed(S::ms_userLists[0]));
    CHECK(PairsFlushed(S::ms_effectPairs[0]));
    CHECK(S::ScriptReferenceIndex[0] == 77); // untouched
    CHECK(S::ms_effects[0].m_posn.x == 123.0f); // untouched

    CHECK(S::AddScripted2DEffect(3.5f) == 1);
    CHECK(S::ms_radii[1] == 3.5f);
    // Lowest inactive slot is reused after a return.
    CHECK(S::AddScripted2DEffect(4.5f) == 2);
    S::ReturnScripted2DEffect(1);
    CHECK(S::AddScripted2DEffect(6.5f) == 1);
    CHECK(S::ms_radii[1] == 6.5f);

    // Full table: -1, nothing overwritten.
    for (int32 i = 0; i < 64; ++i)
        S::ms_activated[i] = true;
    S::ms_radii[63] = 9.0f;
    CHECK(S::AddScripted2DEffect(1.0f) == -1);
    CHECK(S::ms_radii[63] == 9.0f);
    // Only the last slot free: it is found.
    S::ms_activated[63] = false;
    CHECK(S::AddScripted2DEffect(8.0f) == 63);
    CHECK(S::ms_radii[63] == 8.0f);
}

void TestReturn() {
    S::Init();
    CHECK(S::AddScripted2DEffect(1.0f) == 0);
    CHECK(S::AddScripted2DEffect(1.0f) == 1);
    CHECK(S::AddScripted2DEffect(1.0f) == 2);
    CHECK(S::AddScripted2DEffect(1.0f) == 3);
    g_managerCalls = 0;
    g_removeCalls = 0;
    g_activatedAtRemove = true;
    S::ReturnScripted2DEffect(3);
    CHECK(!S::ms_activated[3]);
    CHECK(S::ms_activated[2]);
    CHECK(g_managerCalls == 1);
    CHECK(g_removeCalls == 1);
    CHECK(g_removeManager == g_manager);
    CHECK(g_removeEffect == &S::ms_effects[3]);
    // Activated flag is cleared before RemoveEffect runs.
    CHECK(!g_activatedAtRemove);
    // Returning an inactive slot still calls RemoveEffect
    // (no guard in the original).
    S::ReturnScripted2DEffect(3);
    CHECK(g_removeCalls == 2);
    CHECK(g_removeEffect == &S::ms_effects[3]);
}

void TestGetIndexAndPairs() {
    S::Init();
    CHECK(S::GetIndex(&S::ms_effects[0]) == 0);
    CHECK(S::GetIndex(&S::ms_effects[1]) == 1);
    CHECK(S::GetIndex(&S::ms_effects[62]) == 62);
    CHECK(S::GetIndex(&S::ms_effects[63]) == 63);
    // Not-found returns -1 (csinc w0,w8,w10,ne with
    // w8 = -1, TERAMATI 0x6C0C48).
    C2dEffect foreign;
    CHECK(S::GetIndex(&foreign) == -1);
    CHECK(S::GetIndex(nullptr) == -1);
    CHECK(S::GetIndex(&S::ms_effects[64]) == -1);
    const C2dEffect* misaligned = reinterpret_cast<const C2dEffect*>(
        reinterpret_cast<const char*>(S::ms_effects) + 1);
    CHECK(S::GetIndex(misaligned) == -1);

    CHECK(&S::GetEffectPairs(&S::ms_effects[0]) ==
          &S::ms_effectPairs[0]);
    CHECK(&S::GetEffectPairs(&S::ms_effects[63]) ==
          &S::ms_effectPairs[63]);
    // Quirk: not-found returns &ms_effectPairs[-1].
    const char* before = reinterpret_cast<const char*>(
        reinterpret_cast<std::uintptr_t>(S::ms_effectPairs) -
        sizeof(CScriptedEffectPairs));
    CHECK(reinterpret_cast<const char*>(
              &S::GetEffectPairs(&foreign)) == before);
    CHECK(reinterpret_cast<const char*>(
              &S::GetEffectPairs(nullptr)) == before);
    CHECK(reinterpret_cast<const char*>(
              &S::GetEffectPairs(misaligned)) == before);
    CHECK(reinterpret_cast<const char*>(
              &S::GetEffectPairs(&S::ms_effects[64])) == before);
}

} // namespace

int main() {
    TestInitSaveLoad();
    TestAdd();
    TestReturn();
    TestGetIndexAndPairs();
    if (g_failures == 0)
        std::printf("test_scripted_2d_effects: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
