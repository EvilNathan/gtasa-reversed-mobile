#pragma once

#include "../../core/Types.h"

// CClothes — original in Clothes/clothes.cpp (DWARF decl
// Clothes/clothes.h:137, size 0x01: all-static utility class, no
// instances, no vtable). All 11 ledger CClothes symbols
// (0x540A68..0x541A28) reimplemented in Clothes.cpp from the
// arm64 disassembly/DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CPedClothesDesc layout is owned by Peds/ClothesBuilder.h
//   (DWARF clothes.h:82, size 0x78); it is only forward-declared
//   here so this header can coexist with Peds/Ped.h, which
//   cannot be included together with ClothesBuilder.h
//   (duplicate RwV3d). Clothes.cpp includes ClothesBuilder.h
//   and reaches CPlayerPed/CBaseModelInfo/CTxdStore/
//   CAnimManager fields by their TERAMATI offsets.
// - Core/Cheat.cpp, Core/Shopping.cpp, Core/GameLogic.cpp and
//   Peds/ClothesBuilder.cpp carry minimal local CClothes
//   stand-ins; replace them with this header at dedupe.
//   tests/test_clothes_builder.cpp defines the three statics
//   and GetDependentTexture itself (strong), so it must drop
//   those definitions when linked with Clothes.cpp.
// - Test/RenderTest are DWARF-declared (clothes.h:146/147) but
//   have no symbols in the locked build (TERAMATI), so they
//   are not declared here.
// - CPedClothesDesc's own methods (ctor/Initialise/SetModel/
//   SetTextureAndModel/GetIsWearingBalaclava/
//   HasVisibleNewHairCut/HasVisibleTattoo) and the same-TU
//   free functions SetFatStat/SetMuscleStat/TryClothes/
//   TryTattoo/GetClothesModelFromName are separate ledger
//   rows, not part of this batch; GetClothesModelFromName
//   stays external.

class CPlayerPed;
class CPedClothesDesc;
enum AssocGroupId : int32; // full enum in Animation/AnimManager.h

// ePlayerClothesModels (clothes.h:26, DWARF).
enum ePlayerClothesModels : int32 {
    CLOTHES_SHIRT = 0,
    CLOTHES_HEAD = 1,
    CLOTHES_HANDS = 2,
    CLOTHES_TROUSERS = 3,
    CLOTHES_SHOES = 4,
    CLOTHES_NECKLACE = 5,
    CLOTHES_WATCH = 6,
    CLOTHES_GLASSES = 7,
    CLOTHES_HAT = 8,
    CLOTHES_EXTRA1 = 9,
    CLOTHES_MAX_MODELS = 10,
};

// ePlayerClothesTextures (clothes.h:41, DWARF).
enum ePlayerClothesTextures : int32 {
    CLOTHES_TEX_SHIRT = 0,
    CLOTHES_TEX_HEAD = 1,
    CLOTHES_TEX_TROUSERS = 2,
    CLOTHES_TEX_SHOES = 3,
    CLOTHES_TEX_TATTOOS1 = 4,
    CLOTHES_TEX_TATTOOS2 = 5,
    CLOTHES_TEX_TATTOOS3 = 6,
    CLOTHES_TEX_TATTOOS4 = 7,
    CLOTHES_TEX_TATTOOS5 = 8,
    CLOTHES_TEX_TATTOOS6 = 9,
    CLOTHES_TEX_TATTOOS7 = 10,
    CLOTHES_TEX_TATTOOS8 = 11,
    CLOTHES_TEX_TATTOOS9 = 12,
    CLOTHES_TEX_NECKLACE = 13,
    CLOTHES_TEX_WATCH = 14,
    CLOTHES_TEX_GLASSES = 15,
    CLOTHES_TEX_HAT = 16,
    CLOTHES_TEX_EXTRA1 = 17,
    CLOTHES_MAX_TEXTURES = 18,
};

class CClothes {
public:
    // Statics (TERAMATI addresses; all in .bss, zero-init).
    static uint32 ms_clothesRules[600]; // 0xC3E238
    static uint32 ms_numRuleTags;       // 0xC3EB98
    static int32 ms_clothesImageId;     // 0xC3EB9C

    // Texture slot -> model slot it depends on; CLOTHES_MAX_MODELS
    // (10) for tattoo slots and any out-of-range input (unsigned
    // compare, so negatives also give 10). 0x540A68
    static ePlayerClothesModels GetTextureDependency(int32 part);
    // Rebuilds the player's clump from his clothes desc; unless
    // `arg` is set the desc fat/strength are refreshed from
    // stats 21/23 first. 0x540CDC
    static void RebuildPlayer(CPlayerPed* player, bool arg);
    // Resets gOldClothesState model/texture keys to -1,
    // registers TEXDB\PLAYER.IMG and loads DATA\CLOTHES.DAT.
    // 0x5412E4
    static void Init();
    // Parses the rule stream into ms_clothesRules. 0x5413A8
    static void LoadClothesFile();
    // Refreshes desc fat/strength from stats, then
    // ConstructPedModel(model, desc, nullptr, true). 0x541700
    static void RebuildCutscenePlayer(CPlayerPed* player,
                                      int32 model);
    // Builds a skinned clump for the model info and installs it
    // (SetClump) when construction succeeds. 0x541764
    static void ConstructPedModel(uint32 modelId,
                                  CPedClothesDesc& desc,
                                  const CPedClothesDesc* oldDesc,
                                  bool force);
    // RebuildPlayer(player, false) when the desc fat/strength
    // differ from stats 21/23 (exact float compare). 0x541848
    static void RebuildPlayerIfNeeded(CPlayerPed* player);
    // Requests the fat/muscular anim block the stats call for
    // and marks the other deletable. 0x5418BC
    static void RequestMotionGroupAnims();
    // ANIM_PLAYER_FAT_PED (55) / ANIM_PLAYER_MUSCLE_PED (56) /
    // ANIM_PLAYER_PED (54) from stats 21/23 vs 500. 0x54199C
    static AssocGroupId GetPlayerMotionGroupToLoad();
    // Like above, but falls back to ANIM_PLAYER_PED when the
    // chosen group's anim block is missing or not loaded.
    // 0x541A28
    static AssocGroupId GetDefaultPlayerMotionGroup();
    // Model slot -> texture slot; CLOTHES_MAX_TEXTURES (18) for
    // hands and any out-of-range input. 0x541A08
    static ePlayerClothesTextures GetDependentTexture(int32 part);
};

VALIDATE_SIZE(CClothes, 0x1);
