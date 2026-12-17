// Host tests for ClothesFree (5 free functions of
// Clothes/clothes.cpp). No device, no game process;
// CStats/CKeyGen/CClothes::RebuildPlayer and CWorld::Players
// are stubbed (weak, repo pattern) with an order log.
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Peds/ClothesFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static std::string g_log;
static void Log(const char* s) { g_log += s; g_log += ';'; }
static void (*g_onSetStat)() = nullptr;
static void (*g_onKey)(const char*) = nullptr;

__attribute__((weak)) alignas(16) char g_players[0x1D8 * 2]
    asm("_ZN6CWorld7PlayersE");

static uint16 g_statId = 0;
static float g_statValue = 0;
__attribute__((weak)) void CStats::SetStatValue(uint16 stat,
                                                float value) {
    Log("setstat");
    g_statId = stat;
    g_statValue = value;
    if (g_onSetStat)
        g_onSetStat();
}

// Distinct deterministic key per name; logs call order.
__attribute__((weak)) uint32
CKeyGen::GetUppercaseKey(const char* str) {
    Log(str);
    if (g_onKey)
        g_onKey(str);
    uint32 key = 5381;
    for (const char* p = str; *p; ++p)
        key = key * 33 + static_cast<uint8>(*p);
    return key;
}
static uint32 Key(const char* str) {
    uint32 key = 5381;
    for (const char* p = str; *p; ++p)
        key = key * 33 + static_cast<uint8>(*p);
    return key;
}

static CPlayerPed* g_rebuiltPed = nullptr;
static bool g_rebuiltArg = true;
static int g_rebuilds = 0;
__attribute__((weak)) void
CClothes::RebuildPlayer(CPlayerPed* player, bool arg) {
    Log("rebuild");
    g_rebuiltPed = player;
    g_rebuiltArg = arg;
    ++g_rebuilds;
}

// ---- fake player / playerData / desc (raw buffers: the
// CPedClothesDesc ctor lives in PedClothesDesc.cpp) ----
alignas(16) static uint8 g_ped[0x600];
alignas(16) static uint8 g_ped2[0x600];
alignas(16) static uint8 g_playerData[0x100];
alignas(16) static uint8 g_descBuf[sizeof(CPedClothesDesc)];
alignas(16) static uint8 g_descBuf2[sizeof(CPedClothesDesc)];
static CPedClothesDesc* Desc() {
    return reinterpret_cast<CPedClothesDesc*>(g_descBuf);
}
static void SetPlayerPed(uint8* ped) {
    reinterpret_cast<void**>(g_players)[0] = ped;
}
static void Reset() {
    g_log.clear();
    g_rebuilds = 0;
    g_rebuiltPed = nullptr;
    g_rebuiltArg = true;
    g_onSetStat = nullptr;
    g_onKey = nullptr;
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_ped2, 0, sizeof(g_ped2));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    std::memset(g_descBuf, 0xAA, sizeof(g_descBuf));
    std::memset(g_descBuf2, 0xBB, sizeof(g_descBuf2));
    *reinterpret_cast<uint8**>(g_ped + 0x540) = g_playerData;
    *reinterpret_cast<uint8**>(g_ped2 + 0x540) = g_playerData;
    *reinterpret_cast<CPedClothesDesc**>(g_playerData + 0x8) =
        Desc();
    SetPlayerPed(g_ped);
}
static bool DescUntouched() {
    for (uint8 b : g_descBuf)
        if (b != 0xAA)
            return false;
    return true;
}

int main() {
    // ---- SetFatStat / SetMuscleStat ----
    Reset();
    SetFatStat(123.5f);
    CHECK(g_statId == 21 && g_statValue == 123.5f);
    CHECK(g_log == "setstat;rebuild;");
    CHECK(g_rebuiltPed ==
              reinterpret_cast<CPlayerPed*>(g_ped) &&
          !g_rebuiltArg && g_rebuilds == 1);

    Reset();
    SetMuscleStat(-4.0f);
    CHECK(g_statId == 23 && g_statValue == -4.0f);
    CHECK(g_log == "setstat;rebuild;");

    // Player pointer is read after SetStatValue (TERAMATI).
    Reset();
    g_onSetStat = [] { SetPlayerPed(g_ped2); };
    SetFatStat(1.0f);
    CHECK(g_rebuiltPed == reinterpret_cast<CPlayerPed*>(g_ped2));

    // ---- TryClothes: every part slot pair ----
    struct Case {
        const char* part;
        int tex, model;
    };
    const Case cases[] = {
        {"torso", CLOTHES_TEX_SHIRT, CLOTHES_SHIRT},
        {"legs", CLOTHES_TEX_TROUSERS, CLOTHES_TROUSERS},
        {"feet", CLOTHES_TEX_SHOES, CLOTHES_SHOES},
        {"head", CLOTHES_TEX_HEAD, CLOTHES_HEAD},
        {"necklace", CLOTHES_TEX_NECKLACE, CLOTHES_NECKLACE},
        {"watch", CLOTHES_TEX_WATCH, CLOTHES_WATCH},
        {"glasses", CLOTHES_TEX_GLASSES, CLOTHES_GLASSES},
        {"hat", CLOTHES_TEX_HAT, CLOTHES_HAT},
        {"extra1", CLOTHES_TEX_EXTRA1, CLOTHES_EXTRA1},
    };
    for (const Case& c : cases) {
        Reset();
        TryClothes("texname", "modelname", c.part);
        CHECK(Desc()->texturesKeyArray[c.tex] == Key("texname"));
        CHECK(Desc()->modelsKeyArray[c.model] ==
              Key("modelname"));
        // Texture hashed before model, rebuild last, once.
        CHECK(g_log == "texname;modelname;rebuild;");
        CHECK(g_rebuilds == 1 && !g_rebuiltArg);
        // No other slot written.
        for (int i = 0; i < CLOTHES_MAX_TEXTURES; ++i)
            if (i != c.tex)
                CHECK(Desc()->texturesKeyArray[i] == 0xAAAAAAAAu);
        for (int i = 0; i < CLOTHES_MAX_MODELS; ++i)
            if (i != c.model)
                CHECK(Desc()->modelsKeyArray[i] == 0xAAAAAAAAu);
    }

    // "-" becomes key 0 with no hash call, per side.
    Reset();
    TryClothes("-", "-", "torso");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_SHIRT] == 0);
    CHECK(Desc()->modelsKeyArray[CLOTHES_SHIRT] == 0);
    CHECK(g_log == "rebuild;");
    Reset();
    TryClothes("-", "modelname", "head");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_HEAD] == 0);
    CHECK(Desc()->modelsKeyArray[CLOTHES_HEAD] ==
          Key("modelname"));
    CHECK(g_log == "modelname;rebuild;");

    // Unknown part, "hands" and wrong case: nothing written
    // (strcmp is case-sensitive) but still rebuilds (quirk).
    for (const char* part : {"hands", "Torso", "", "torso2"}) {
        Reset();
        TryClothes("texname", "modelname", part);
        CHECK(DescUntouched());
        CHECK(g_log == "rebuild;" && g_rebuilds == 1);
    }

    // Sequential, not else-if: mutating the part buffer from
    // inside the model hash makes a later branch match too.
    Reset();
    static char partBuf[16];
    std::strcpy(partBuf, "torso");
    g_onKey = [](const char* name) {
        if (std::strcmp(name, "modelname") == 0)
            std::strcpy(partBuf, "legs");
    };
    TryClothes("texname", "modelname", partBuf);
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_SHIRT] ==
          Key("texname"));
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_TROUSERS] ==
          Key("texname"));
    CHECK(Desc()->modelsKeyArray[CLOTHES_TROUSERS] ==
          Key("modelname"));
    CHECK(g_rebuilds == 1);

    // Desc pointer is loaded before hashing: swapping it
    // mid-hash still writes the old desc.
    Reset();
    g_onKey = [](const char*) {
        *reinterpret_cast<CPedClothesDesc**>(g_playerData +
                                             0x8) =
            reinterpret_cast<CPedClothesDesc*>(g_descBuf2);
    };
    TryClothes("texname", "modelname", "hat");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_HAT] ==
          Key("texname"));
    CHECK(g_descBuf2[0] == 0xBB);

    // ---- TryTattoo ----
    Reset();
    TryTattoo("tatname", "1");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_TATTOOS1] ==
          Key("tatname"));
    CHECK(g_log == "tatname;rebuild;");
    Reset();
    TryTattoo("tatname", "8");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_TATTOOS8] ==
          Key("tatname"));
    // atoi semantics: leading space + trailing junk.
    Reset();
    TryTattoo("tatname", " 3x");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_TATTOOS3] ==
          Key("tatname"));
    // "-" -> key 0, no hash call, still rebuilds.
    Reset();
    TryTattoo("-", "5");
    CHECK(Desc()->texturesKeyArray[CLOTHES_TEX_TATTOOS5] == 0);
    CHECK(g_log == "rebuild;");
    // Out of range (incl. "9": TATTOOS9 unreachable): no
    // write, no hash, no rebuild.
    for (const char* part : {"9", "0", "-1", "abc", ""}) {
        Reset();
        TryTattoo("tatname", part);
        CHECK(DescUntouched());
        CHECK(g_log.empty() && g_rebuilds == 0);
    }
    // Player reloaded after hashing only when texture given.
    Reset();
    g_onKey = [](const char*) { SetPlayerPed(g_ped2); };
    TryTattoo("tatname", "2");
    CHECK(g_rebuiltPed == reinterpret_cast<CPlayerPed*>(g_ped2));
    Reset();
    TryTattoo("-", "2");
    CHECK(g_rebuiltPed == reinterpret_cast<CPlayerPed*>(g_ped));

    // ---- GetClothesModelFromName ----
    const char* names[CLOTHES_MAX_MODELS] = {
        "torso", "head", "hands", "legs",  "feet",
        "necklace", "watch", "glasses", "hat", "extra1",
    };
    for (int i = 0; i < CLOTHES_MAX_MODELS; ++i)
        CHECK(GetClothesModelFromName(names[i]) == i);
    // Unknown / wrong case / empty -> 0, same as "torso".
    CHECK(GetClothesModelFromName("unknown") == 0);
    CHECK(GetClothesModelFromName("Torso") == 0);
    CHECK(GetClothesModelFromName("") == 0);
    CHECK(GetClothesModelFromName("-") == 0);

    if (failures == 0)
        std::printf("test_clothes_free: all checks passed\n");
    return failures ? 1 : 0;
}
