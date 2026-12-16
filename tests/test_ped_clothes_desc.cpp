// Host tests for CPedClothesDesc. No device, no game process.
// Both externals (CKeyGen::GetUppercaseKey and
// CClothes::GetTextureDependency) are already reversed
// elsewhere, so their stubs here are weak, attribute in front
// of the out-of-line definition. Neither has a weak inert stub
// in tests/collision_stubs.cpp (checked), and there is no
// unreversed base class. memset is libc, not stubbed.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Peds/PedClothesDesc.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
// Deterministic fake key: FNV-1a over the uppercased name. The
// real GetUppercaseKey is CRC-based; only equality/inequality
// and call order matter here.
static uint32 FakeKey(const char* str) {
    uint32 hash = 2166136261u;
    for (const char* p = str; *p; ++p) {
        char c = *p;
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
        hash = (hash ^ static_cast<uint8>(c)) * 16777619u;
    }
    return hash;
}
static std::vector<std::string> g_keyCalls;

__attribute__((weak)) uint32
CKeyGen::GetUppercaseKey(const char* str) {
    g_keyCalls.push_back(str);
    return FakeKey(str);
}

// Replicates the TERAMATI table at 0x754D40 / reversed
// Clothes.cpp, including CLOTHES_MAX_MODELS out of range.
__attribute__((weak)) ePlayerClothesModels
CClothes::GetTextureDependency(int32 part) {
    static const int32 kDependency[CLOTHES_MAX_TEXTURES] = {
        CLOTHES_SHIRT,      CLOTHES_HEAD,       CLOTHES_TROUSERS,
        CLOTHES_SHOES,      CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS,
        CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS,
        CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS,
        CLOTHES_MAX_MODELS, CLOTHES_NECKLACE,   CLOTHES_WATCH,
        CLOTHES_GLASSES,    CLOTHES_HAT,        CLOTHES_EXTRA1,
    };
    if (static_cast<uint32>(part) >= CLOTHES_MAX_TEXTURES)
        return CLOTHES_MAX_MODELS;
    return static_cast<ePlayerClothesModels>(kDependency[part]);
}

static bool AllZero(const CPedClothesDesc& desc) {
    const uint8* bytes = reinterpret_cast<const uint8*>(&desc);
    for (std::size_t i = 0; i < sizeof(desc); ++i)
        if (bytes[i] != 0)
            return false;
    return true;
}

int main() {
    // Ctor: whole 0x78 zeroed even over dirty memory.
    alignas(CPedClothesDesc) uint8 raw[sizeof(CPedClothesDesc)];
    std::memset(raw, 0xA5, sizeof(raw));
    CPedClothesDesc* placed = new (raw) CPedClothesDesc();
    CHECK(AllZero(*placed));
    placed->~CPedClothesDesc();

    CPedClothesDesc desc;
    CHECK(AllZero(desc));

    // Initialise re-zeroes everything, stats included.
    desc.modelsKeyArray[0] = 7;
    desc.texturesKeyArray[17] = 9;
    desc.m_fatStat = 500.0f;
    desc.m_strengthStat = 250.0f;
    desc.Initialise();
    CHECK(AllZero(desc));

    // SetTextureAndModel (keys): dependent part writes both.
    desc.SetTextureAndModel(111, 222, CLOTHES_TEX_SHIRT);
    CHECK(desc.texturesKeyArray[CLOTHES_TEX_SHIRT] == 111);
    CHECK(desc.modelsKeyArray[CLOTHES_SHIRT] == 222);
    // Trousers texture (2) depends on model slot 3, shoes (3)
    // on model slot 4: the mapping is not identity.
    desc.SetTextureAndModel(113, 224, CLOTHES_TEX_TROUSERS);
    CHECK(desc.texturesKeyArray[CLOTHES_TEX_TROUSERS] == 113);
    CHECK(desc.modelsKeyArray[CLOTHES_TROUSERS] == 224);
    CHECK(desc.modelsKeyArray[CLOTHES_HANDS] == 0);
    desc.SetTextureAndModel(114, 225, CLOTHES_TEX_SHOES);
    CHECK(desc.modelsKeyArray[CLOTHES_SHOES] == 225);
    // Necklace..extra1 textures 13..17 map to models 5..9.
    for (int32 part = CLOTHES_TEX_NECKLACE;
         part <= CLOTHES_TEX_EXTRA1; ++part) {
        desc.SetTextureAndModel(1000 + part, 2000 + part, part);
        CHECK(desc.texturesKeyArray[part] ==
              static_cast<uint32>(1000 + part));
        CHECK(desc.modelsKeyArray[part - 8] ==
              static_cast<uint32>(2000 + part));
    }
    // Tattoo parts write the texture only; models untouched.
    uint32 modelsBefore[CLOTHES_MAX_MODELS];
    std::memcpy(modelsBefore, desc.modelsKeyArray,
                sizeof(modelsBefore));
    for (int32 part = CLOTHES_TEX_TATTOOS1;
         part <= CLOTHES_TEX_TATTOOS9; ++part)
        desc.SetTextureAndModel(3000 + part, 4000 + part, part);
    CHECK(std::memcmp(modelsBefore, desc.modelsKeyArray,
                      sizeof(modelsBefore)) == 0);
    CHECK(desc.texturesKeyArray[CLOTHES_TEX_TATTOOS9] == 3012);

    // Quirk: out-of-range part still writes the texture slot
    // (part 18 == m_fatStat bits), model store skipped.
    desc.Initialise();
    desc.SetTextureAndModel(0x3F800000u, 999, CLOTHES_MAX_TEXTURES);
    CHECK(desc.m_fatStat == 1.0f);
    CHECK(desc.modelsKeyArray[CLOTHES_SHIRT] == 0);
    // Negative part -1 writes modelsKeyArray[CLOTHES_EXTRA1]
    // (offset 0x24), again with no model store.
    desc.Initialise();
    desc.SetTextureAndModel(555, 999, -1);
    CHECK(desc.modelsKeyArray[CLOTHES_EXTRA1] == 555);
    CHECK(desc.texturesKeyArray[0] == 0);

    // SetTextureAndModel (names): keys via GetUppercaseKey,
    // texture hashed before model.
    desc.Initialise();
    g_keyCalls.clear();
    desc.SetTextureAndModel("shirttex", "shirtmodel",
                            CLOTHES_TEX_SHIRT);
    CHECK(g_keyCalls.size() == 2);
    CHECK(g_keyCalls[0] == "shirttex");
    CHECK(g_keyCalls[1] == "shirtmodel");
    CHECK(desc.texturesKeyArray[CLOTHES_TEX_SHIRT] ==
          FakeKey("SHIRTtex")); // stub uppercases
    CHECK(desc.modelsKeyArray[CLOTHES_SHIRT] ==
          FakeKey("shirtmodel"));
    // Null names become key 0 with no hash call, both slots.
    g_keyCalls.clear();
    desc.SetTextureAndModel(nullptr, nullptr, CLOTHES_TEX_HEAD);
    CHECK(g_keyCalls.empty());
    CHECK(desc.texturesKeyArray[CLOTHES_TEX_HEAD] == 0);
    CHECK(desc.modelsKeyArray[CLOTHES_HEAD] == 0);
    // Null texture only: model still hashed and stored.
    g_keyCalls.clear();
    desc.SetTextureAndModel(nullptr, "headmodel",
                            CLOTHES_TEX_HEAD);
    CHECK(g_keyCalls.size() == 1);
    CHECK(desc.texturesKeyArray[CLOTHES_TEX_HEAD] == 0);
    CHECK(desc.modelsKeyArray[CLOTHES_HEAD] ==
          FakeKey("headmodel"));

    // SetModel (key): direct store.
    desc.Initialise();
    desc.SetModel(777, CLOTHES_HAT);
    CHECK(desc.modelsKeyArray[CLOTHES_HAT] == 777);
    // SetModel (name): hashed; null becomes 0, no hash call.
    g_keyCalls.clear();
    desc.SetModel("cap", CLOTHES_HAT);
    CHECK(g_keyCalls.size() == 1 && g_keyCalls[0] == "cap");
    CHECK(desc.modelsKeyArray[CLOTHES_HAT] == FakeKey("cap"));
    g_keyCalls.clear();
    desc.SetModel(nullptr, CLOTHES_HAT);
    CHECK(g_keyCalls.empty());
    CHECK(desc.modelsKeyArray[CLOTHES_HAT] == 0);

    // GetIsWearingBalaclava: only modelsKeyArray[EXTRA1],
    // key recomputed per call.
    desc.Initialise();
    g_keyCalls.clear();
    CHECK(!desc.GetIsWearingBalaclava());
    CHECK(g_keyCalls.size() == 1 &&
          g_keyCalls[0] == "balaclava");
    desc.modelsKeyArray[CLOTHES_EXTRA1] = FakeKey("balaclava");
    CHECK(desc.GetIsWearingBalaclava());
    desc.modelsKeyArray[CLOTHES_EXTRA1] = FakeKey("balaclava2");
    CHECK(!desc.GetIsWearingBalaclava());

    // HasVisibleNewHairCut: plain desc, visible for any arg
    // except the arg==1 afro requirement.
    desc.Initialise();
    CHECK(desc.HasVisibleNewHairCut(0));
    CHECK(desc.HasVisibleNewHairCut(2));
    CHECK(desc.HasVisibleNewHairCut(-1));
    CHECK(!desc.HasVisibleNewHairCut(1)); // head != "afro"
    desc.modelsKeyArray[CLOTHES_HEAD] = FakeKey("afro");
    CHECK(desc.HasVisibleNewHairCut(1));
    CHECK(desc.HasVisibleNewHairCut(0));
    // "head" model hides it regardless of arg.
    desc.modelsKeyArray[CLOTHES_HEAD] = FakeKey("head");
    CHECK(!desc.HasVisibleNewHairCut(0));
    CHECK(!desc.HasVisibleNewHairCut(1));
    // Any hat model hides it; afro key not consulted then.
    desc.modelsKeyArray[CLOTHES_HEAD] = FakeKey("afro");
    desc.modelsKeyArray[CLOTHES_HAT] = 1;
    g_keyCalls.clear();
    CHECK(!desc.HasVisibleNewHairCut(1));
    CHECK(g_keyCalls.size() == 2); // balaclava, head only
    // Balaclava hides it and short-circuits before "head".
    desc.Initialise();
    desc.modelsKeyArray[CLOTHES_EXTRA1] = FakeKey("balaclava");
    g_keyCalls.clear();
    CHECK(!desc.HasVisibleNewHairCut(0));
    CHECK(g_keyCalls.size() == 1 &&
          g_keyCalls[0] == "balaclava");

    // HasVisibleTattoo: only tattoo texture slots 4..12.
    desc.Initialise();
    CHECK(!desc.HasVisibleTattoo());
    desc.texturesKeyArray[CLOTHES_TEX_SHIRT] = 1;
    desc.texturesKeyArray[CLOTHES_TEX_NECKLACE] = 1;
    desc.modelsKeyArray[CLOTHES_SHIRT] = 1;
    CHECK(!desc.HasVisibleTattoo());
    for (int32 part = CLOTHES_TEX_TATTOOS1;
         part <= CLOTHES_TEX_TATTOOS9; ++part) {
        desc.Initialise();
        desc.texturesKeyArray[part] = 1;
        CHECK(desc.HasVisibleTattoo());
    }

    if (failures == 0)
        std::printf("test_ped_clothes_desc: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
