// Host tests for CGangs / CGangInfo (reversed, NOT verified
// on device). All externals (CPopulation, CStreaming, CCarCtrl,
// CGenericGameStorage) are already-reversed classes, so their
// stubs are weak. No libc/std::/new/delete/vtable/typeinfo
// stubs.
#undef NDEBUG
#include "../source/game/Peds/Gangs.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Peds/Population.h" // also CStreaming
#include "../source/game/Vehicles/CarCtrl.h"

#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// ---- fixture state ----
static int32 initSequenceArg = -999;
static int32 initSequenceCalls = 0;
static int32 sequenceValues[8] = {};
static int32 findSequenceCalls = 0;
static std::vector<std::vector<uint8>> savedChunks;
static std::vector<uint8> loadSource;
static std::size_t loadPos = 0;

// ---- weak stubs: already-reversed externals ----
__attribute__((weak)) int32 CPopulation::m_TranslationArray[33][3];
__attribute__((weak)) int32 CPopulation::CurrentWorldZone;
__attribute__((weak)) uint16 CPopulation::m_PedGroups[57][21];
__attribute__((weak)) int16 CPopulation::m_nNumPedsInGroup[57];
__attribute__((weak)) CStreamingInfo
    CStreaming::ms_aInfoForModel[26316];

__attribute__((weak)) void CCarCtrl::InitSequence(int32 num) {
    initSequenceArg = num;
    initSequenceCalls++;
}
__attribute__((weak)) int32 CCarCtrl::FindSequenceElement(int32 i) {
    findSequenceCalls++;
    return sequenceValues[i];
}
__attribute__((weak)) bool
CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    savedChunks.emplace_back(p, p + size);
    return false; // result must be ignored by Save
}
__attribute__((weak)) bool
CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, loadSource.data() + loadPos,
                static_cast<std::size_t>(size));
    loadPos += static_cast<std::size_t>(size);
    return false; // result must be ignored by Load
}

static int32 weapon(const eWeaponType& w) {
    return static_cast<int32>(w);
}

int main() {
    // CGangInfo ctor: override -1, weapons unarmed, padding
    // bytes left untouched.
    alignas(CGangInfo) uint8 raw[sizeof(CGangInfo)];
    std::memset(raw, 0xAB, sizeof(raw));
    CGangInfo* info = new (raw) CGangInfo();
    CHECK(info->PedModelOverride == -1);
    CHECK(weapon(info->FirstWeapon) == 0);
    CHECK(weapon(info->SecondWeapon) == 0);
    CHECK(weapon(info->ThirdWeapon) == 0);
    CHECK(raw[1] == 0xAB && raw[2] == 0xAB && raw[3] == 0xAB);
    info->~CGangInfo();

    // Static array starts ctor-initialised.
    for (int32 i = 0; i < 10; ++i)
        CHECK(CGangs::Gang[i].PedModelOverride == -1);

    // Initialise table + stale-slot quirks.
    CGangs::Gang[0].PedModelOverride = 5;
    CGangs::Gang[1].SecondWeapon = static_cast<eWeaponType>(99);
    CGangs::Gang[3].FirstWeapon = static_cast<eWeaponType>(77);
    CGangs::Gang[5].SecondWeapon = static_cast<eWeaponType>(88);
    CGangs::Gang[8].ThirdWeapon = static_cast<eWeaponType>(66);
    CGangs::Initialise();
    // gang: first, second, third (22 pistol, 28 micro-uzi,
    // 24 desert eagle, 30 AK47, 0 unarmed)
    const int32 expect[10][3] = {
        {22, 28, 0}, {22, 0, 0}, {22, 0, 0}, {77, 0, 0},
        {22, 28, 0}, {24, 0, 0}, {22, 30, 0}, {22, 28, 0},
        // 64-bit First/Second store resets Second for
        // gangs 1/2/5 (TERAMATI 0x594B40).
        {0, 0, 66},  {0, 0, 0},
    };
    for (int32 i = 0; i < 10; ++i) {
        CHECK(weapon(CGangs::Gang[i].FirstWeapon) == expect[i][0]);
        CHECK(weapon(CGangs::Gang[i].SecondWeapon) == expect[i][1]);
        CHECK(weapon(CGangs::Gang[i].ThirdWeapon) == expect[i][2]);
    }
    CHECK(CGangs::Gang[0].PedModelOverride == 5); // never reset
    CGangs::Gang[0].PedModelOverride = -1;

    // SetGangWeapons: negative leaves the slot unchanged.
    CGangs::SetGangWeapons(2, 30, -1, 16);
    CHECK(weapon(CGangs::Gang[2].FirstWeapon) == 30);
    CHECK(weapon(CGangs::Gang[2].SecondWeapon) == 0);
    CHECK(weapon(CGangs::Gang[2].ThirdWeapon) == 16);
    CGangs::SetGangWeapons(2, -5, 29, -5);
    CHECK(weapon(CGangs::Gang[2].FirstWeapon) == 30);
    CHECK(weapon(CGangs::Gang[2].SecondWeapon) == 29);

    // SetGangPedModelOverride.
    CGangs::SetGangPedModelOverride(4, 3);
    CHECK(CGangs::Gang[4].PedModelOverride == 3);
    CGangs::SetGangPedModelOverride(4, -1);
    CHECK(CGangs::Gang[4].PedModelOverride == -1);

    // WillAttackPlayerWithCops: gang types 7..16 only.
    CGangs::SetWillAttackPlayerWithCops(PEDTYPE_GANG1, true);
    CGangs::SetWillAttackPlayerWithCops(PEDTYPE_GANG10, true);
    CGangs::SetWillAttackPlayerWithCops(PEDTYPE_COP, true);
    CGangs::SetWillAttackPlayerWithCops(PEDTYPE_DEALER, true);
    CHECK(CGangs::GetWillAttackPlayerWithCops(PEDTYPE_GANG1));
    CHECK(CGangs::GetWillAttackPlayerWithCops(PEDTYPE_GANG10));
    CHECK(!CGangs::GetWillAttackPlayerWithCops(PEDTYPE_GANG2));
    CHECK(!CGangs::GetWillAttackPlayerWithCops(PEDTYPE_COP));
    CHECK(!CGangs::GetWillAttackPlayerWithCops(PEDTYPE_DEALER));
    CHECK(!CGangs::GetWillAttackPlayerWithCops(
        static_cast<ePedType>(-7)));
    CGangs::SetWillAttackPlayerWithCops(PEDTYPE_GANG1, false);
    CHECK(!CGangs::GetWillAttackPlayerWithCops(PEDTYPE_GANG1));

    // ChooseGangPedModel fixture: gang 0 -> translation row
    // 18; zone column 0 = group 2 (count), current zone 1 =
    // group 3 (models 10, 11, 12).
    CPopulation::m_TranslationArray[18][0] = 2;
    CPopulation::m_TranslationArray[18][1] = 3;
    CPopulation::CurrentWorldZone = 1;
    CPopulation::m_PedGroups[3][0] = 10;
    CPopulation::m_PedGroups[3][1] = 11;
    CPopulation::m_PedGroups[3][2] = 12;
    CPopulation::m_nNumPedsInGroup[2] = 3;
    sequenceValues[0] = 2;
    sequenceValues[1] = 0;
    sequenceValues[2] = 1;

    // Override: value itself ignored, first model of the
    // group wins, loaded status not checked.
    CGangs::SetGangPedModelOverride(0, 1);
    CHECK(CGangs::ChooseGangPedModel(0) == 10);
    CGangs::SetGangPedModelOverride(0, -2);
    CHECK(CGangs::ChooseGangPedModel(0) == 10);
    CGangs::SetGangPedModelOverride(0, -1);

    // Random: sequence order 2,0,1 -> models 12,10,11; first
    // loaded (status 1) wins.
    CStreaming::ms_aInfoForModel[12].m_status = 1;
    initSequenceCalls = 0;
    findSequenceCalls = 0;
    CHECK(CGangs::ChooseGangPedModel(0) == 12);
    CHECK(initSequenceArg == 3);
    CHECK(initSequenceCalls == 1);
    CHECK(findSequenceCalls == 1);

    CStreaming::ms_aInfoForModel[12].m_status = 0;
    CStreaming::ms_aInfoForModel[11].m_status = 1;
    findSequenceCalls = 0;
    CHECK(CGangs::ChooseGangPedModel(0) == 11);
    CHECK(findSequenceCalls == 3);

    // None loaded -> -1.
    CStreaming::ms_aInfoForModel[11].m_status = 0;
    CHECK(CGangs::ChooseGangPedModel(0) ==
          static_cast<uint32>(-1));

    // Count < 1: InitSequence still runs, no candidate walk.
    CPopulation::m_nNumPedsInGroup[2] = 0;
    initSequenceCalls = 0;
    findSequenceCalls = 0;
    CHECK(CGangs::ChooseGangPedModel(0) ==
          static_cast<uint32>(-1));
    CHECK(initSequenceCalls == 1);
    CHECK(initSequenceArg == 0);
    CHECK(findSequenceCalls == 0);
    CPopulation::m_nNumPedsInGroup[2] = 3;

    // Save: 10 chunks of 16 bytes, byte-exact incl. padding,
    // always true even when the storage stub reports failure.
    CGangs::Gang[0]._pad01[0] = 0x5A;
    savedChunks.clear();
    CHECK(CGangs::Save());
    CHECK(savedChunks.size() == 10);
    for (int32 i = 0; i < 10; ++i) {
        CHECK(savedChunks[i].size() == 16);
        CHECK(std::memcmp(savedChunks[i].data(), &CGangs::Gang[i],
                          16) == 0);
    }

    // Load: overwrites Gang from the stream, leaves
    // GangAttackWithCops alone, always true.
    loadSource.assign(160, 0);
    for (int32 i = 0; i < 10; ++i) {
        CGangInfo tmp;
        tmp.PedModelOverride = static_cast<int8>(i);
        tmp.FirstWeapon = static_cast<eWeaponType>(40 + i);
        std::memcpy(loadSource.data() + i * 16, &tmp, 16);
    }
    loadPos = 0;
    CGangs::GangAttackWithCops[0] = true;
    CHECK(CGangs::Load());
    CHECK(loadPos == 160);
    for (int32 i = 0; i < 10; ++i) {
        CHECK(CGangs::Gang[i].PedModelOverride == i);
        CHECK(weapon(CGangs::Gang[i].FirstWeapon) == 40 + i);
    }
    CHECK(CGangs::GangAttackWithCops[0]);

    if (failures == 0)
        std::printf("test_gangs: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
