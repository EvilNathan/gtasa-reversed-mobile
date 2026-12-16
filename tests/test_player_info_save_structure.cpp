// Host tests for CPlayerInfoSaveStructure (reversed, NOT
// verified on device). Construct/Extract call nothing external,
// so no stubs are needed at all. CPlayerInfo objects are raw
// storage (its ctor is external/reversed elsewhere and would
// also overwrite the sentinels these tests rely on).
#undef NDEBUG
#include "../source/game/Peds/PlayerInfoSaveStructure.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static uint8& byteAt(void* base, std::size_t off) {
    return at<uint8>(base, off);
}

alignas(8) static uint8 infoStorage[sizeof(CPlayerInfo)];
static CPlayerInfo& info() {
    return *reinterpret_cast<CPlayerInfo*>(infoStorage);
}

static void fillInfo() {
    std::memset(infoStorage, 0x5A, sizeof(infoStorage));
    info().Score = -123456;
    info().CarDensityForCurrentZone = 0xBEEF;
    info().PlayerState = 0xA5;
    info().RoadDensityAroundPlayer = 2.5f;
    info().DisplayScore = 654321;
    info().TimeLastEaten = 0x1234;
    info().CollectablesPickedUp = 77;
    info().TotalNumCollectables = 100;
    info().DoesNotGetTired = true;
    info().FastReload = false;
    info().FireProof = true;
    info().MaxHealth = 200;
    info().MaxArmour = 150;
    info().bGetOutOfJailFree = false;
    info().bFreeHealthCare = true;
    info().bCanDoDriveBy = false;
    info().m_nBustedAudioStatus = 0x3C;
    info().m_nLastBustMessageNumber = 0xCAFE;
}

int main() {
    CHECK(sizeof(CPlayerInfoSaveStructure) == 0x28);

    // ---- Construct: all 18 fields, padding untouched ----
    fillInfo();
    CPlayerInfoSaveStructure save;
    std::memset(&save, 0xEE, sizeof(save));
    save.Construct(&info());
    CHECK(save.m_Score == -123456);
    CHECK(save.m_CarDensityForCurrentZone == 0xBEEF);
    CHECK(save.m_PlayerState == 0xA5);
    CHECK(save.m_RoadDensityAroundPlayer == 2.5f);
    CHECK(save.m_DisplayScore == 654321);
    CHECK(save.m_TimeLastEaten == 0x34); // low byte of 0x1234
    CHECK(save.m_CollectablesPickedUp == 77);
    CHECK(save.m_TotalNumCollectables == 100);
    CHECK(save.m_DoesNotGetTired == true);
    CHECK(save.m_FastReload == false);
    CHECK(save.m_FireProof == true);
    CHECK(save.m_MaxHealth == 200);
    CHECK(save.m_MaxArmour == 150);
    CHECK(save.m_bGetOutOfJailFree == false);
    CHECK(save.m_bFreeHealthCare == true);
    CHECK(save.m_bCanDoDriveBy == false);
    CHECK(save.m_nBustedAudioStatus == 0x3C);
    CHECK(save.m_nLastBustMessageNumber == 0xCAFE);
    // Padding bytes 0x07, 0x11..0x13, 0x25 keep the sentinel.
    CHECK(byteAt(&save, 0x07) == 0xEE);
    CHECK(byteAt(&save, 0x11) == 0xEE);
    CHECK(byteAt(&save, 0x12) == 0xEE);
    CHECK(byteAt(&save, 0x13) == 0xEE);
    CHECK(byteAt(&save, 0x25) == 0xEE);

    // TimeLastEaten truncation quirk, negative values.
    info().TimeLastEaten = -1;
    save.Construct(&info());
    CHECK(save.m_TimeLastEaten == 0xFF);
    info().TimeLastEaten = -256;
    save.Construct(&info());
    CHECK(save.m_TimeLastEaten == 0x00);

    // Raw byte/word copies: an out-of-range bool byte and a NaN
    // payload survive Construct bit-for-bit (ldrb/strb, ldr/str).
    byteAt(infoStorage, 0x188) = 0xA5; // DoesNotGetTired storage
    at<uint32>(infoStorage, 0x170) = 0x7FC00001u; // NaN payload
    save.Construct(&info());
    CHECK(byteAt(&save, 0x1C) == 0xA5);
    CHECK(at<uint32>(&save, 0x08) == 0x7FC00001u);

    // ---- Extract: all 18 fields, rest of CPlayerInfo untouched
    // (the duplicated CarDensity store is not observable here;
    // it is TERAMATI in the disassembly, see the .cpp). ----
    fillInfo();
    save.Construct(&info());
    std::memset(infoStorage, 0x5A, sizeof(infoStorage));
    save.Extract(&info());
    CHECK(info().Score == -123456);
    CHECK(info().CarDensityForCurrentZone == 0xBEEF);
    CHECK(info().PlayerState == 0xA5);
    CHECK(info().RoadDensityAroundPlayer == 2.5f);
    CHECK(info().DisplayScore == 654321);
    CHECK(info().TimeLastEaten == 0x34);
    CHECK(info().CollectablesPickedUp == 77);
    CHECK(info().TotalNumCollectables == 100);
    CHECK(info().DoesNotGetTired == true);
    CHECK(info().FastReload == false);
    CHECK(info().FireProof == true);
    CHECK(info().MaxHealth == 200);
    CHECK(info().MaxArmour == 150);
    CHECK(info().bGetOutOfJailFree == false);
    CHECK(info().bFreeHealthCare == true);
    CHECK(info().bCanDoDriveBy == false);
    CHECK(info().m_nBustedAudioStatus == 0x3C);
    CHECK(info().m_nLastBustMessageNumber == 0xCAFE);
    // Untouched regions keep the 0x5A sentinel: pPed, the timer
    // block, HavocCaused, CurrentChaseValue, bGetOject, tail.
    CHECK(byteAt(infoStorage, 0x00) == 0x5A);
    CHECK(at<uint32>(infoStorage, 0x100) == 0x5A5A5A5Au);
    CHECK(at<uint32>(infoStorage, 0x17C) == 0x5A5A5A5Au);
    CHECK(at<uint32>(infoStorage, 0x184) == 0x5A5A5A5Au);
    CHECK(byteAt(infoStorage, 0x1A0) == 0x5A);
    CHECK(at<uint32>(infoStorage, 0x1D4) == 0x5A5A5A5Au);

    // TimeLastEaten zero-extension quirk: >= 0x80 stays positive.
    save.m_TimeLastEaten = 0x80;
    save.Extract(&info());
    CHECK(info().TimeLastEaten == 128);
    save.m_TimeLastEaten = 0xFF;
    save.Extract(&info());
    CHECK(info().TimeLastEaten == 255);

    // Raw copies the other way too.
    byteAt(&save, 0x1D) = 0xA5; // m_FastReload storage
    at<uint32>(&save, 0x08) = 0xFFC00002u; // negative NaN payload
    save.Extract(&info());
    CHECK(byteAt(infoStorage, 0x189) == 0xA5);
    CHECK(at<uint32>(infoStorage, 0x170) == 0xFFC00002u);

    // Round trip Construct -> Extract preserves every field
    // (TimeLastEaten only within its saved byte, quirk above).
    fillInfo();
    info().TimeLastEaten = 0x7F;
    save.Construct(&info());
    std::memset(infoStorage, 0, sizeof(infoStorage));
    save.Extract(&info());
    CHECK(info().Score == -123456);
    CHECK(info().CarDensityForCurrentZone == 0xBEEF);
    CHECK(info().TimeLastEaten == 0x7F);
    CHECK(info().m_nLastBustMessageNumber == 0xCAFE);

    if (failures == 0)
        std::printf("test_player_info_save_structure: OK\n");
    return failures ? 1 : 0;
}
