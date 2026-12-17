// CGangInfo / CGangs bodies — see Gangs.h. Reversed from the
// arm64 disassembly of the locked build; status reversed, NOT
// verified on device. Quirks of the original are preserved and
// marked TERAMATI.
#include "Gangs.h"

#include "../Core/GenericGameStorage.h" // _Save/_LoadDataFromWorkBuffer
#include "../Vehicles/CarCtrl.h"        // InitSequence/FindSequenceElement
#include "../Weapons/Weapon.h"          // eWeaponType values
#include "Population.h"                 // m_TranslationArray etc.

#include <cstdlib>
#include <cstring>

// 0xC88744 / 0xC887E4 in the original. Static construction
// runs CGangInfo's ctor on each element (_GLOBAL__sub_I_Gangs
// at 0x236B84 in the locked build, TERAMATI).
CGangInfo CGangs::Gang[10];
bool CGangs::GangAttackWithCops[10];

// 0x594B14. Only PedModelOverride and the three weapons are
// written; the +0x01..+0x03 padding is left untouched.
CGangInfo::CGangInfo()
    : PedModelOverride(-1),
      FirstWeapon(WEAPONTYPE_UNARMED),
      SecondWeapon(WEAPONTYPE_UNARMED),
      ThirdWeapon(WEAPONTYPE_UNARMED) {}

// 0x594B28. Empty.
CGangInfo::~CGangInfo() {}

// 0x5802DC. Each gang is copied into a fresh 16-byte malloc
// block (padding included, TERAMATI q-register copy), handed
// to the work buffer and freed. The storage result is ignored
// and Save always returns true; a failed malloc would be
// dereferenced (no null check in the original).
bool CGangs::Save() {
    for (int32 i = 0; i < 10; ++i) {
        void* buffer = std::malloc(sizeof(CGangInfo));
        std::memcpy(buffer, &Gang[i], sizeof(CGangInfo));
        CGenericGameStorage::_SaveDataToWorkBuffer(
            buffer, static_cast<int32>(sizeof(CGangInfo)));
        std::free(buffer);
    }
    return true;
}

// 0x580468. Reads each gang straight over Gang[i] (padding
// included); result ignored, always returns true. Note
// GangAttackWithCops is neither saved nor loaded (TERAMATI:
// only the 10 CGangInfo blocks pass through here).
bool CGangs::Load() {
    for (int32 i = 0; i < 10; ++i) {
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            &Gang[i], static_cast<int32>(sizeof(CGangInfo)));
    }
    return true;
}

// 0x594AC8. Gang ped types are PEDTYPE_GANG1..GANG10 (7..16);
// anything outside is silently ignored.
void CGangs::SetWillAttackPlayerWithCops(ePedType type,
                                         bool attack) {
    const uint32 gang = static_cast<uint32>(type - PEDTYPE_GANG1);
    if (gang <= 9)
        GangAttackWithCops[gang] = attack;
}

// 0x594AE8. Out-of-range types read as false.
bool CGangs::GetWillAttackPlayerWithCops(ePedType type) {
    const uint32 gang = static_cast<uint32>(type - PEDTYPE_GANG1);
    if (gang > 9)
        return false;
    return GangAttackWithCops[gang];
}

// 0x594B2C. Only the stores below happen (TERAMATI): gangs
// 3, 8 and 9 are not touched at all, and PedModelOverride is
// never reset. First/Second are written by one 64-bit store
// per gang, so SecondWeapon is also reset to UNARMED for
// gangs 1/2/5 (wave-2 A/B diff at Gang[1].SecondWeapon).
void CGangs::Initialise() {
    Gang[0].FirstWeapon = WEAPONTYPE_PISTOL;
    Gang[0].SecondWeapon = WEAPONTYPE_MICRO_UZI;
    Gang[0].ThirdWeapon = WEAPONTYPE_UNARMED;

    Gang[1].FirstWeapon = WEAPONTYPE_PISTOL;
    Gang[1].SecondWeapon = WEAPONTYPE_UNARMED;
    Gang[1].ThirdWeapon = WEAPONTYPE_UNARMED;

    Gang[2].FirstWeapon = WEAPONTYPE_PISTOL;
    Gang[2].SecondWeapon = WEAPONTYPE_UNARMED;
    Gang[2].ThirdWeapon = WEAPONTYPE_UNARMED;

    Gang[4].FirstWeapon = WEAPONTYPE_PISTOL;
    Gang[4].SecondWeapon = WEAPONTYPE_MICRO_UZI;
    Gang[4].ThirdWeapon = WEAPONTYPE_UNARMED;

    Gang[5].FirstWeapon = WEAPONTYPE_DESERT_EAGLE;
    Gang[5].SecondWeapon = WEAPONTYPE_UNARMED;
    Gang[5].ThirdWeapon = WEAPONTYPE_UNARMED;

    Gang[6].FirstWeapon = WEAPONTYPE_PISTOL;
    Gang[6].SecondWeapon = WEAPONTYPE_AK47;
    Gang[6].ThirdWeapon = WEAPONTYPE_UNARMED;

    Gang[7].FirstWeapon = WEAPONTYPE_PISTOL;
    Gang[7].SecondWeapon = WEAPONTYPE_MICRO_UZI;
    Gang[7].ThirdWeapon = WEAPONTYPE_UNARMED;
}

// 0x594B88. Each weapon is stored only when non-negative
// (negative = leave unchanged); the gang index is not
// bounds-checked.
void CGangs::SetGangWeapons(int16 gang, int32 first,
                            int32 second, int32 third) {
    if (first >= 0)
        Gang[gang].FirstWeapon = static_cast<eWeaponType>(first);
    if (second >= 0)
        Gang[gang].SecondWeapon = static_cast<eWeaponType>(second);
    if (third >= 0)
        Gang[gang].ThirdWeapon = static_cast<eWeaponType>(third);
}

// 0x594BCC. No bounds check on the gang index.
void CGangs::SetGangPedModelOverride(int16 gang, int8 model) {
    Gang[gang].PedModelOverride = model;
}

// 0x594BE0. The translation row is gang + 18 (TERAMATI; what
// rows 18..27 mean in m_TranslationArray is INFERENSI).
//
// Override path: any PedModelOverride other than -1 returns
// the FIRST model of the current zone's ped group — the
// override value itself is never used as an index, and the
// model's loaded status is not checked (both TERAMATI).
//
// Random path: the candidate count comes from zone column 0
// while the models come from the CurrentWorldZone column
// (TERAMATI mismatch). InitSequence runs even when the count
// is < 1. Candidates are walked in sequence order and the
// first whose streaming status is 1 (loaded) wins; the count
// is re-read after every candidate. No loaded candidate (or
// count < 1) returns -1 as uint32.
uint32 CGangs::ChooseGangPedModel(int16 gang) {
    if (Gang[gang].PedModelOverride != -1) {
        const int32 group =
            CPopulation::m_TranslationArray[gang + 18]
                                           [CPopulation::CurrentWorldZone];
        return CPopulation::m_PedGroups[group][0];
    }

    CCarCtrl::InitSequence(CPopulation::m_nNumPedsInGroup
                               [CPopulation::m_TranslationArray[gang + 18][0]]);
    if (CPopulation::m_nNumPedsInGroup
            [CPopulation::m_TranslationArray[gang + 18][0]] < 1)
        return static_cast<uint32>(-1);

    for (int32 i = 0;; ++i) {
        const int32 element = CCarCtrl::FindSequenceElement(i);
        const int32 group =
            CPopulation::m_TranslationArray[gang + 18]
                                           [CPopulation::CurrentWorldZone];
        const uint32 model = CPopulation::m_PedGroups[group][element];
        if (CStreaming::ms_aInfoForModel[model].m_status == 1)
            return model;
        if (i + 1 >= CPopulation::m_nNumPedsInGroup
                         [CPopulation::m_TranslationArray[gang + 18][0]])
            break;
    }
    return static_cast<uint32>(-1);
}
