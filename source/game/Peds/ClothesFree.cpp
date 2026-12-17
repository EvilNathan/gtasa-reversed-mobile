#include "ClothesFree.h"

#include <cstdlib> // atoi
#include <cstring> // strcmp

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey
#include "../Core/Stats.h"  // CStats::SetStatValue

// Bodies from the arm64 disassembly of the locked target
// (0x540CB4..0x5412E4). Reversed, NOT verified. Quirks kept
// and marked in the header.

// CWorld::Players (0xBDC738): only Players[0].pPed (+0x00) is
// touched here; the full CPlayerInfo layout/stride (0x1D8)
// is owned by Core/PlayerInfo.h + Core/World.h.
struct PlayerInfoHead {
    CPlayerPed* pPed; // 0x00
};
VALIDATE_OFFSET(PlayerInfoHead, pPed, 0x0);
extern PlayerInfoHead ext_Players[]
    asm("_ZN6CWorld7PlayersE");

// CPlayerPed::m_pPlayerData at +0x540 (TERAMATI; same offset
// as Clothes.cpp's PlayerPedFields), and
// CPlayerPedData::m_pClothes at +0x08 (Core/PlayerInfo.h).
static uint8* PlayerDataOf(CPlayerPed* player) {
    return *reinterpret_cast<uint8**>(
        reinterpret_cast<uint8*>(player) + 0x540);
}
static CPedClothesDesc* ClothesDescOf(uint8* playerData) {
    return *reinterpret_cast<CPedClothesDesc**>(playerData +
                                                0x8);
}
static uint32 KeyOf(const char* name) {
    return name ? CKeyGen::GetUppercaseKey(name) : 0;
}

namespace {
// Stat ids (TERAMATI immediates; names INFERENSI).
constexpr uint16 kStatFat = 21;
constexpr uint16 kStatMuscle = 23;
} // namespace

void SetFatStat(float value) {
    CStats::SetStatValue(kStatFat, value);
    CClothes::RebuildPlayer(ext_Players[0].pPed, false);
}

void SetMuscleStat(float value) {
    CStats::SetStatValue(kStatMuscle, value);
    CClothes::RebuildPlayer(ext_Players[0].pPed, false);
}

void TryClothes(const char* texture, const char* model,
                const char* part) {
    // Fetched before the "-" compares (TERAMATI order).
    uint8* playerData = PlayerDataOf(ext_Players[0].pPed);
    if (std::strcmp(texture, "-") == 0)
        texture = nullptr;
    if (std::strcmp(model, "-") == 0)
        model = nullptr;

    // Sequential tests in TERAMATI order (not else-if: every
    // strcmp runs even after a match).
    struct PartSlot {
        const char* name;
        int32 texSlot;
        int32 modelSlot;
    };
    static const PartSlot kParts[] = {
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
    for (const PartSlot& slot : kParts) {
        if (std::strcmp(part, slot.name) != 0)
            continue;
        CPedClothesDesc* desc = ClothesDescOf(playerData);
        const uint32 textureKey = KeyOf(texture);
        const uint32 modelKey = KeyOf(model);
        desc->texturesKeyArray[slot.texSlot] = textureKey;
        desc->modelsKeyArray[slot.modelSlot] = modelKey;
    }
    CClothes::RebuildPlayer(ext_Players[0].pPed, false);
}

void TryTattoo(const char* texture, const char* part) {
    if (std::strcmp(texture, "-") == 0)
        texture = nullptr;
    const int32 slot = std::atoi(part);
    if (static_cast<uint32>(slot - 1) > 7)
        return; // no rebuild (TERAMATI)
    CPlayerPed* player = ext_Players[0].pPed;
    CPedClothesDesc* desc = ClothesDescOf(PlayerDataOf(player));
    uint32 key = 0;
    if (texture) {
        key = CKeyGen::GetUppercaseKey(texture);
        player = ext_Players[0].pPed; // reloaded (TERAMATI)
    }
    // slot 1..8 -> CLOTHES_TEX_TATTOOS1..8; TATTOOS9
    // unreachable (TERAMATI quirk).
    desc->texturesKeyArray[slot + 3] = key;
    CClothes::RebuildPlayer(player, false);
}

int32 GetClothesModelFromName(const char* name) {
    // Else-if chain in TERAMATI order; the index IS the
    // ePlayerClothesModels value. Unknown -> 0 (quirk).
    static const char* const kNames[CLOTHES_MAX_MODELS] = {
        "torso", "head", "hands", "legs",  "feet",
        "necklace", "watch", "glasses", "hat", "extra1",
    };
    for (int32 i = 0; i < CLOTHES_MAX_MODELS; ++i) {
        if (std::strcmp(name, kNames[i]) == 0)
            return i;
    }
    return CLOTHES_SHIRT;
}
