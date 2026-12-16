#pragma once

#include "Clothes.h" // ePlayerClothesModels/Textures, CClothes

// CPedClothesDesc — original in Clothes/clothes.cpp (DWARF decl
// Clothes/clothes.h:82, byte_size 0x78, no vtable/base: ctor is a
// plain memset). All 10 ledger CPedClothesDesc rows
// (0x5409FC..0x540C24; C1/C2 share 0x5409FC, so 9 distinct
// bodies) reimplemented in PedClothesDesc.cpp from the arm64
// disassembly/DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before reversing).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/ClothesBuilder.h already defines this class (layout
//   only, 4 method declarations) because no header owned it
//   then; this header CANNOT be included together with
//   ClothesBuilder.h (duplicate class definition). At dedupe,
//   ClothesBuilder.h should include this header and drop its
//   local definition; Clothes.cpp includes ClothesBuilder.h,
//   so it gets the full definition transitively then.
// - Core/Cheat.cpp, Core/Shopping.cpp and Core/GameLogic.cpp
//   carry minimal local CPedClothesDesc stand-ins (Shopping's
//   even truncates texturesKeyArray to [10] + padding, same
//   offsets); replace them with this header at dedupe.
//   Core/PlayerInfo.h and Peds/Ped.h only forward-declare it,
//   which coexists with this definition. Core/Cam.cpp,
//   Peds/Ped.cpp, Peds/PlayerPed.cpp and
//   Task/TaskComplexInAirAndLand.cpp reach methods via asm
//   labels; they can call through this header at dedupe.
// - tests/test_clothes.cpp (weak ctor) and
//   tests/test_clothes_builder.cpp (ctor/SetModel/
//   SetTextureAndModel definitions) define members of this
//   class themselves; drop those definitions when linking
//   either test with PedClothesDesc.cpp.

class CPedClothesDesc {
public:
    uint32 modelsKeyArray[CLOTHES_MAX_MODELS];     // 0x00
    uint32 texturesKeyArray[CLOTHES_MAX_TEXTURES]; // 0x28
    float m_fatStat;                               // 0x70
    float m_strengthStat;                          // 0x74

    // memset(this, 0, 0x78): every key and both stats start at
    // 0, NOT -1 (TERAMATI). 0x5409FC
    CPedClothesDesc();
    // Same memset as the ctor (TERAMATI). 0x540A08
    void Initialise();
    // texturesKeyArray[part] = texture, then, unless the part
    // depends on no model (tattoo slots 4..12 and any
    // out-of-range part), modelsKeyArray[dependency] = model.
    // Quirk (TERAMATI): no bounds check on part — an
    // out-of-range part still writes texturesKeyArray[part]
    // (part 18 lands on m_fatStat), it just skips the model.
    // 0x540A24
    void SetTextureAndModel(uint32 texture, uint32 model,
                            int32 part);
    // Key version of the above: a null name hashes to key 0
    // instead of being passed to GetUppercaseKey (TERAMATI);
    // texture key is computed before the model key. 0x540A88
    void SetTextureAndModel(const char* texture,
                            const char* model, int32 part);
    // modelsKeyArray[part] = model, no bounds check
    // (TERAMATI). 0x540B28
    void SetModel(uint32 model, int32 part);
    // modelsKeyArray[part] = model ? GetUppercaseKey(model) : 0,
    // no bounds check (TERAMATI). 0x540B30
    void SetModel(const char* model, int32 part);
    // modelsKeyArray[CLOTHES_EXTRA1] == key("balaclava"); the
    // key is recomputed on every call (TERAMATI). 0x540B68
    bool GetIsWearingBalaclava();
    // False when wearing a balaclava, when the head model is
    // key("head"), or when any hat model is set; when arg == 1
    // additionally requires head model == key("afro")
    // (TERAMATI; what arg means to callers is BELUM TERBUKTI).
    // 0x540B98
    bool HasVisibleNewHairCut(int32 arg);
    // True when any tattoo texture slot (CLOTHES_TEX_TATTOOS1
    // ..CLOTHES_TEX_TATTOOS9) holds a nonzero key (TERAMATI).
    // 0x540C24
    bool HasVisibleTattoo();
};

VALIDATE_SIZE(CPedClothesDesc, 0x78);
VALIDATE_OFFSET(CPedClothesDesc, modelsKeyArray, 0x0);
VALIDATE_OFFSET(CPedClothesDesc, texturesKeyArray, 0x28);
VALIDATE_OFFSET(CPedClothesDesc, m_fatStat, 0x70);
VALIDATE_OFFSET(CPedClothesDesc, m_strengthStat, 0x74);
