#include "PedClothesDesc.h"

#include <cstring>

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey (reversed)

// CPedClothesDesc — Clothes/clothes.cpp in the original. All 10
// ledger rows (9 distinct bodies; C1/C2 share 0x5409FC) from the
// arm64 disassembly of the locked build. Status: reversed, NOT
// yet verified on device. TERAMATI unless marked otherwise.
//
// Externals reached: memset (libc) and
// CKeyGen::GetUppercaseKey (0x4D7280, already reversed) via PLT
// in the original (TERAMATI). CClothes::GetTextureDependency
// (0x540A68, already reversed) is inlined in the original
// SetTextureAndModel bodies as a bitmask test
// (0x300E00F >> part) & 1 plus the dependency table at
// 0x754D90 (TERAMATI); calling the reversed function here is
// semantically identical for every part value, including
// out-of-range ones, which report CLOTHES_MAX_MODELS
// (INFERENSI that the original source called it).

// 0x5409FC: tail-call memset(this, 0, 0x78). No -1 keys, no
// vtable store (TERAMATI).
CPedClothesDesc::CPedClothesDesc() {
    std::memset(this, 0, sizeof(*this));
}

// 0x540A08: identical memset, as a regular call (TERAMATI).
void CPedClothesDesc::Initialise() {
    std::memset(this, 0, sizeof(*this));
}

// 0x540A24. Quirk (TERAMATI): part is never bounds-checked.
// The unsigned compare against 18 and the dependency bitmask
// only decide whether the model store happens; the texture
// store at texturesKeyArray[part] always happens, so part 18
// overwrites m_fatStat, part -1 overwrites
// modelsKeyArray[CLOTHES_EXTRA1], and so on.
void CPedClothesDesc::SetTextureAndModel(uint32 texture,
                                         uint32 model,
                                         int32 part) {
    texturesKeyArray[part] = texture;
    const ePlayerClothesModels dependency =
        CClothes::GetTextureDependency(part);
    if (dependency != CLOTHES_MAX_MODELS)
        modelsKeyArray[dependency] = model;
}

// 0x540A88. Null names become key 0 without a GetUppercaseKey
// call (TERAMATI); texture key first, then model key, then the
// same store logic as the uint32 overload (inlined there).
void CPedClothesDesc::SetTextureAndModel(const char* texture,
                                         const char* model,
                                         int32 part) {
    const uint32 textureKey =
        texture ? CKeyGen::GetUppercaseKey(texture) : 0;
    const uint32 modelKey =
        model ? CKeyGen::GetUppercaseKey(model) : 0;
    SetTextureAndModel(textureKey, modelKey, part);
}

// 0x540B28: single store, no bounds check (TERAMATI).
void CPedClothesDesc::SetModel(uint32 model, int32 part) {
    modelsKeyArray[part] = model;
}

// 0x540B30: null model becomes key 0, no bounds check
// (TERAMATI).
void CPedClothesDesc::SetModel(const char* model, int32 part) {
    modelsKeyArray[part] =
        model ? CKeyGen::GetUppercaseKey(model) : 0;
}

// 0x540B68: modelsKeyArray[9] (CLOTHES_EXTRA1, +0x24) against
// GetUppercaseKey("balaclava") (string at 0x754E08, TERAMATI),
// recomputed every call.
bool CPedClothesDesc::GetIsWearingBalaclava() {
    return modelsKeyArray[CLOTHES_EXTRA1] ==
           CKeyGen::GetUppercaseKey("balaclava");
}

// 0x540B98. Short-circuit order is TERAMATI: balaclava key,
// then "head" key (0x745868) against modelsKeyArray[CLOTHES_HEAD],
// then a nonzero hat model (+0x20) hides the haircut without
// another key call, and only arg == 1 goes on to require
// modelsKeyArray[CLOTHES_HEAD] == GetUppercaseKey("afro")
// (0x755648). Any other arg value passes that last test.
bool CPedClothesDesc::HasVisibleNewHairCut(int32 arg) {
    if (modelsKeyArray[CLOTHES_EXTRA1] ==
        CKeyGen::GetUppercaseKey("balaclava"))
        return false;
    if (modelsKeyArray[CLOTHES_HEAD] ==
        CKeyGen::GetUppercaseKey("head"))
        return false;
    if (modelsKeyArray[CLOTHES_HAT] != 0)
        return false;
    if (arg == 1 &&
        modelsKeyArray[CLOTHES_HEAD] !=
            CKeyGen::GetUppercaseKey("afro"))
        return false;
    return true;
}

// 0x540C24: unrolled nonzero test over the nine tattoo texture
// slots +0x38..+0x58 (CLOTHES_TEX_TATTOOS1..9, TERAMATI). No
// other slot is consulted.
bool CPedClothesDesc::HasVisibleTattoo() {
    for (int32 part = CLOTHES_TEX_TATTOOS1;
         part <= CLOTHES_TEX_TATTOOS9; ++part) {
        if (texturesKeyArray[part] != 0)
            return true;
    }
    return false;
}
