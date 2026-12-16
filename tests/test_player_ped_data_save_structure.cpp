// Host tests for CPlayerPedDataSaveStructure (reversed, NOT
// verified on device). The two bodies call only memcpy; the
// sole stub is the already-reversed CPedClothesDesc ctor
// (weak, so the real definition wins when linked into the
// full suite), needed to placement-new the save structure.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Core/Wanted.h" // CWanted
#include "../source/game/Peds/PlayerPedDataSaveStructure.h"

#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// Weak stub of the reversed CPedClothesDesc ctor (memset
// 0x78, TERAMATI in PedClothesDesc.h).
__attribute__((weak)) CPedClothesDesc::CPedClothesDesc() {
    std::memset(this, 0, sizeof(*this));
}

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

static uint32 floatBits(float f) {
    uint32 bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}
static float bitsFloat(uint32 bits) {
    float f;
    std::memcpy(&f, &bits, sizeof(f));
    return f;
}

int main() {
    // Implicit ctor: only m_Clothes is zeroed (member ctor);
    // the scalar fields and padding stay untouched.
    {
        uint8 buf[sizeof(CPlayerPedDataSaveStructure)];
        std::memset(buf, 0xAB, sizeof(buf));
        // No parens: default-init, as at the original call
        // sites (value-init would zero the scalars too).
        auto* save = new (buf) CPlayerPedDataSaveStructure;
        for (std::size_t i = 0; i < sizeof(CPedClothesDesc); i++)
            CHECK(buf[0x8 + i] == 0);
        CHECK(buf[0x0] == 0xAB && buf[0x4] == 0xAB &&
              buf[0x5] == 0xAB && buf[0x80] == 0xAB &&
              buf[0x81] == 0xAB && buf[0x84] == 0xAB);
        (void)save;
    }

    // Construct: full-width m_nWantedLevel, truncated
    // m_WantedLevel byte, whole clothes block, chosen weapon,
    // multiplier bit copy (NaN payload preserved); padding
    // untouched.
    CWanted wanted{};
    uint8 clothesBuf[sizeof(CPedClothesDesc)];
    for (std::size_t i = 0; i < sizeof(clothesBuf); i++)
        clothesBuf[i] = static_cast<uint8>(i * 7 + 3);
    CPlayerPedData data{};
    data.m_Wanted = &wanted;
    data.m_pClothes =
        reinterpret_cast<CPedClothesDesc*>(clothesBuf);
    wanted.m_nWantedLevel = -12345;
    wanted.m_WantedLevel = static_cast<eWantedLevel>(0x1AB);
    wanted.m_fMultiplier = bitsFloat(0x7FC00001u); // NaN
    data.m_nChosenWeapon = -5;

    uint8 saveBuf[sizeof(CPlayerPedDataSaveStructure)];
    std::memset(saveBuf, 0xAB, sizeof(saveBuf));
    auto* save =
        reinterpret_cast<CPlayerPedDataSaveStructure*>(saveBuf);
    save->Construct(&data);
    CHECK(save->m_nWantedLevel == -12345);
    CHECK(save->m_WantedLevel == 0xAB); // truncated (quirk)
    CHECK(std::memcmp(&save->m_Clothes, clothesBuf,
                      sizeof(clothesBuf)) == 0);
    CHECK(save->m_nChosenWeapon == -5);
    CHECK(floatBits(save->m_fMultiplier) == 0x7FC00001u);
    CHECK(saveBuf[0x5] == 0xAB && saveBuf[0x6] == 0xAB &&
          saveBuf[0x7] == 0xAB && saveBuf[0x81] == 0xAB &&
          saveBuf[0x82] == 0xAB && saveBuf[0x83] == 0xAB);
    // Source untouched.
    CHECK(wanted.m_WantedLevel ==
          static_cast<eWantedLevel>(0x1AB));
    CHECK(data.m_nChosenWeapon == -5);

    // Extract into fresh targets: m_WantedLevel zero-extends
    // (0xAB -> 171, not sign-extended, quirk); neighbouring
    // fields in CWanted/CPlayerPedData are not written.
    CWanted wanted2{};
    wanted2.m_nWantedLevelBeforeParole = 777;
    wanted2.m_WantedLevelBeforeParole = WANTED_LEVEL3;
    wanted2.m_TimeOfParole = 4242;
    uint8 clothesBuf2[sizeof(CPedClothesDesc)];
    std::memset(clothesBuf2, 0xCD, sizeof(clothesBuf2));
    CPlayerPedData data2{};
    data2.m_Wanted = &wanted2;
    data2.m_pClothes =
        reinterpret_cast<CPedClothesDesc*>(clothesBuf2);
    data2.m_nCarDangerCounter = 99;
    save->Extract(&data2);
    CHECK(wanted2.m_nWantedLevel == -12345);
    CHECK(wanted2.m_WantedLevel ==
          static_cast<eWantedLevel>(0xAB));
    CHECK(std::memcmp(clothesBuf2, clothesBuf,
                      sizeof(clothesBuf)) == 0);
    CHECK(data2.m_nChosenWeapon == -5);
    CHECK(floatBits(wanted2.m_fMultiplier) == 0x7FC00001u);
    CHECK(wanted2.m_nWantedLevelBeforeParole == 777);
    CHECK(wanted2.m_WantedLevelBeforeParole == WANTED_LEVEL3);
    CHECK(wanted2.m_TimeOfParole == 4242);
    CHECK(data2.m_nCarDangerCounter == 99);
    // Save buffer itself unchanged by Extract, padding too.
    CHECK(saveBuf[0x5] == 0xAB && saveBuf[0x81] == 0xAB);

    // Round-trip with in-range values is exact.
    wanted.m_nWantedLevel = 6;
    wanted.m_WantedLevel = WANTED_LEVEL6;
    wanted.m_fMultiplier = 2.5f;
    data.m_nChosenWeapon = 38;
    save->Construct(&data);
    save->Extract(&data2);
    CHECK(wanted2.m_nWantedLevel == 6);
    CHECK(wanted2.m_WantedLevel == WANTED_LEVEL6);
    CHECK(wanted2.m_fMultiplier == 2.5f);
    CHECK(data2.m_nChosenWeapon == 38);

    if (failures == 0)
        std::printf("test_player_ped_data_save_structure: "
                    "all checks passed\n");
    return failures ? 1 : 0;
}
