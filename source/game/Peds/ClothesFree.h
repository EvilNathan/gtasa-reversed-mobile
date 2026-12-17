#pragma once

#include "PedClothesDesc.h" // CPedClothesDesc layout, CClothes,
                            // ePlayerClothesModels/Textures

// ClothesFree — the 5 free functions of the original
// Clothes/clothes.cpp (ledger source_file_dwarf=
// 'Clothes/clothes.cpp', class-less rows; the CPedClothesDesc
// and CClothes methods of the same TU are already done in
// PedClothesDesc.cpp / Clothes.cpp), reimplemented in
// ClothesFree.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before reversing). Status: reversed, NOT verified
// on device. Claims are TERAMATI (disassembly/DWARF/
// relocations/string bytes) unless marked INFERENSI /
// BELUM TERBUKTI. DWARF carries no formal-parameter DIEs for
// these, so parameter names are INFERENSI from use; types are
// from the mangled names, and GetClothesModelFromName's
// int32 return is DWARF DW_AT_type (the other four have no
// DW_AT_type = void).
//
// Shared TERAMATI facts: the player is always
// CWorld::Players[0].pPed (Players at 0xBDC738, pPed at +0x00;
// GOT slot 0x84E7A8 relocates to _ZN6CWorld7PlayersE), his
// CPlayerPedData pointer is at ped+0x540 and the
// CPedClothesDesc pointer at playerData+0x08. All name
// compares are strcmp (PLT 0x228660), i.e. case-SENSITIVE,
// unlike the strcasecmp in CClothes::LoadClothesFile. A "-"
// texture/model name becomes nullptr and then key 0 without a
// CKeyGen::GetUppercaseKey call (PLT 0x22D8E0).
//
// Integration note: Clothes.cpp declares
// GetClothesModelFromName itself (same signature) and
// tests/test_clothes.cpp defines it weak; both coexist with
// this TU, dedupe the declaration to this header later.

// 0x540CB4, size 40, decl clothes.cpp:137, void.
// CStats::SetStatValue(21, value) (stat 21 = fat, name
// INFERENSI), then tail CClothes::RebuildPlayer(
// Players[0].pPed, false). The player pointer is read AFTER
// SetStatValue (TERAMATI order).
void SetFatStat(float value);

// 0x540DC4, size 40, decl clothes.cpp:142, void.
// Same shape with stat 23 (muscle, name INFERENSI).
void SetMuscleStat(float value);

// 0x540DEC, size 812, decl clothes.cpp:148, void.
// playerData is fetched before any strcmp (TERAMATI); "-"
// texture/model become nullptr. Then nine SEQUENTIAL (not
// else-if) strcmp(part, name) tests in the order torso,
// legs, feet, head, necklace, watch, glasses, hat, extra1;
// on a match the desc pointer is reloaded from
// playerData+0x08 and texturesKeyArray[texSlot] /
// modelsKeyArray[modelSlot] are stored the texture/model
// keys (nullptr -> 0, texture hashed before model), i.e. an
// inlined CPedClothesDesc::SetTextureAndModel(texture,
// model, texSlot). Slot pairs (tex, model): torso (0,0),
// legs (2,3), feet (3,4), head (1,1), necklace (13,5),
// watch (14,6), glasses (15,7), hat (16,8), extra1 (17,9);
// CLOTHES_HANDS is never written. Finally
// RebuildPlayer(Players[0].pPed reloaded, false) runs
// unconditionally, even for an unknown part (TERAMATI
// quirks: unknown part changes nothing but still rebuilds;
// "hands" is unknown here).
void TryClothes(const char* texture, const char* model,
                const char* part);

// 0x541118, size 164, decl clothes.cpp:178, void.
// "-" texture becomes nullptr; slot = atoi(part) (PLT
// 0x22A550). Unless 1 <= slot <= 8 (unsigned (slot-1) <= 7)
// it returns WITHOUT rebuilding. Otherwise
// texturesKeyArray[slot + 3] = texture key (nullptr -> 0),
// so slot 1..8 writes CLOTHES_TEX_TATTOOS1..8 and
// CLOTHES_TEX_TATTOOS9 is unreachable (TERAMATI quirk), then
// RebuildPlayer(player, false). The desc pointer is cached
// before hashing; the player pointer is reloaded after
// hashing only when texture is non-null (TERAMATI).
void TryTattoo(const char* texture, const char* part);

// 0x5411BC, size 296, decl clothes.cpp:196, int32.
// Else-if strcmp chain in the order torso, head, hands,
// legs, feet, necklace, watch, glasses, hat, extra1,
// returning the ePlayerClothesModels value 0..9. An unknown
// name returns 0 (CLOTHES_SHIRT), indistinguishable from
// "torso" (TERAMATI quirk).
int32 GetClothesModelFromName(const char* name);
