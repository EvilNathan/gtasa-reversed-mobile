// Host tests for CZone::GetTranslatedName (reversed, NOT
// verified on device). External stubs are at the front,
// out-of-line; both externals (TheText storage and
// CText::Get, reversed in Text.cpp) are weak so the real
// definitions win if linked.
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Text.h" // CText (canonical)
#include "../source/game/Core/Zone.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- external stubs (weak: already reversed) -------------------------
static CText* g_getThis = nullptr;
static const char* g_getKey = nullptr;
static int g_getCalls = 0;
static uint16 g_name[4] = {'G', 'a', 'n', 0};

extern char stub_TheText[] asm("TheText");
__attribute__((weak)) alignas(16) char stub_TheText[sizeof(CText)] = {};

extern uint16* stub_TextGet(CText*, const char*)
    asm("_ZN5CText3GetEPKc");
__attribute__((weak)) uint16* stub_TextGet(CText* self,
                                            const char* key) {
    g_getThis = self;
    g_getKey = key;
    ++g_getCalls;
    return g_name;
}

// ---- tests -----------------------------------------------------------
int main() {
    CZone zone{};
    std::memcpy(&zone.InfoLabel, "INFO\0\0\0\0", 8);
    std::memcpy(&zone.TextLabel, "GANTON\0\0", 8);
    zone.x1 = 111;

    // Key is &TextLabel (+0x08) as char*, this is &TheText,
    // result passes through untouched.
    uint16* name = CZone_GetTranslatedName(&zone);
    CHECK(name == g_name);
    CHECK(g_getCalls == 1);
    CHECK(g_getThis == reinterpret_cast<CText*>(stub_TheText));
    CHECK(g_getKey == reinterpret_cast<const char*>(&zone.TextLabel));
    CHECK(g_getKey ==
          reinterpret_cast<const char*>(&zone) + 0x8);
    CHECK(std::strcmp(g_getKey, "GANTON") == 0);

    // InfoLabel is ignored: changing it changes nothing.
    std::memcpy(&zone.InfoLabel, "XXXX\0\0\0\0", 8);
    CHECK(CZone_GetTranslatedName(&zone) == g_name);
    CHECK(g_getCalls == 2);
    CHECK(std::strcmp(g_getKey, "GANTON") == 0);

    // A different zone yields its own label address/bytes.
    CZone other{};
    std::memcpy(&other.TextLabel, "LS\0\0\0\0\0\0", 8);
    CHECK(CZone_GetTranslatedName(&other) == g_name);
    CHECK(g_getKey ==
          reinterpret_cast<const char*>(&other.TextLabel));
    CHECK(std::strcmp(g_getKey, "LS") == 0);

    // Quirk: a label filling all 8 bytes is passed as-is,
    // with no terminator added (key bytes run on into x1).
    CZone full{};
    std::memcpy(&full.TextLabel, "ABCDEFGH", 8);
    full.x1 = 0;
    CHECK(CZone_GetTranslatedName(&full) == g_name);
    CHECK(std::memcmp(g_getKey, "ABCDEFGH", 8) == 0);
    CHECK(g_getKey[8] == '\0'); // x1 low byte, not added by us

    // Quirk: no null check — a null zone passes key
    // (char*)0x8 straight into CText::Get (the stub does
    // not dereference it; the real Get would fault).
    CHECK(CZone_GetTranslatedName(nullptr) == g_name);
    CHECK(g_getKey == reinterpret_cast<const char*>(0x8));
    CHECK(g_getThis == reinterpret_cast<CText*>(stub_TheText));

    if (failures == 0)
        std::printf("test_zone: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
