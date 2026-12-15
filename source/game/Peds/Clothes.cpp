#include "Clothes.h"

#include <cstring>
#include <strings.h>

#include "ClothesBuilder.h" // CPedClothesDesc layout, CClothesBuilder

// CClothes bodies from the arm64 disassembly of the locked
// target (0x540A68..0x541A28). Reversed, NOT verified. Quirks
// are kept and marked; see the header for conflicts.
//
// Field access into CPlayerPed/CBaseModelInfo/CTxdStore/
// CAnimManager goes through the accessor structs below at
// TERAMATI offsets, because their canonical headers cannot be
// included together with ClothesBuilder.h (duplicate RwV3d /
// RwTexDictionary definitions; dedupe at integration).

// ---- external declarations (asm labels, original mangling) ----

float CStats_GetStatValue(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt");
void CTimer_Suspend() asm("_ZN6CTimer7SuspendEv");
void CTimer_Resume() asm("_ZN6CTimer6ResumeEv");
int32 CStreaming_AddImageToList(const char* name, bool bRegister)
    asm("_ZN10CStreaming14AddImageToListEPKcb");
void CStreaming_RequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void CStreaming_SetModelIsDeletable(int32 model)
    asm("_ZN10CStreaming19SetModelIsDeletableEi");
void CStreaming_LoadAllRequestedModels(bool bPriorityOnly)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
int32 CAnimManager_GetAnimationBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
uint32 CKeyGen_GetUppercaseKey(const char* str)
    asm("_ZN7CKeyGen15GetUppercaseKeyEPKc");
unsigned long long CFileMgr_OpenFile(const char* name,
                                     const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
int32 CFileMgr_CloseFile(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy");
char* CFileLoader_LoadLine(unsigned long long file)
    asm("_ZN11CFileLoader8LoadLineEy");
// Same original TU, separate ledger row (unmapped).
int32 GetClothesModelFromName(const char* name)
    asm("_Z23GetClothesModelFromNamePKc");
void CWorld_Remove(void* entity) asm("_ZN6CWorld6RemoveEP7CEntity");
void CPed_Dress(void* ped) asm("_ZN4CPed5DressEv");
void* CTaskManager_GetTaskSecondary(const void* taskManager,
                                    int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* RpAnimBlendClumpExtractAssociations(RpClump* clump)
    asm("_Z35RpAnimBlendClumpExtractAssociationsP7RpClump");
void RpAnimBlendClumpGiveAssociations(RpClump* clump, void* assoc)
    asm("_Z32RpAnimBlendClumpGiveAssociationsP7RpClump"
        "P21CAnimBlendAssociation");
extern "C" RwTexDictionary* RwTexDictionaryCreate();
void CBaseModelInfo_AddTexDictionaryRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo19AddTexDictionaryRefEv");
void CBaseModelInfo_RemoveTexDictionaryRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo22RemoveTexDictionaryRefEv");

// ---- accessor layouts (TERAMATI offsets) ----

// CPlayerPed fields touched here (CEntity/CPed DWARF offsets).
struct PlayerPedFields {
    uint8 pad00[0x20];
    RpClump* m_pRwObject;      // 0x20 (CEntity)
    uint8 pad28[0x32 - 0x28];
    int16 m_nModelIndex;       // 0x32 (CEntity)
    uint8 pad34[0x538 - 0x34];
    uint8* m_pPedIntelligence; // 0x538 (CPed)
    uint8* m_pPlayerData;      // 0x540 (CPed)
};
VALIDATE_OFFSET(PlayerPedFields, m_pRwObject, 0x20);
VALIDATE_OFFSET(PlayerPedFields, m_nModelIndex, 0x32);
VALIDATE_OFFSET(PlayerPedFields, m_pPedIntelligence, 0x538);
VALIDATE_OFFSET(PlayerPedFields, m_pPlayerData, 0x540);

// CPlayerPedData::m_pClothes at +0x08; CPedIntelligence::
// m_taskManager at +0x08 (both DWARF, see Peds/Ped.h).
static CPedClothesDesc* PlayerClothesDesc(PlayerPedFields* player) {
    return *reinterpret_cast<CPedClothesDesc**>(
        player->m_pPlayerData + 0x8);
}

// CBaseModelInfo fields touched here (DWARF offsets).
struct ModelInfoFields {
    uint8 pad00[0x24];
    int16 m_txdIndex;     // 0x24
    uint8 pad26[0x40 - 0x26];
    RpClump* m_pRwObject; // 0x40
};
VALIDATE_OFFSET(ModelInfoFields, m_txdIndex, 0x24);
VALIDATE_OFFSET(ModelInfoFields, m_pRwObject, 0x40);
extern ModelInfoFields* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// CTxdStore pool: TxdDef stride 0x40, pTxd first (TxdStore.h).
struct TxdDefFields {
    RwTexDictionary* pTxd; // 0x00
    uint8 pad08[0x38];
};
VALIDATE_SIZE(TxdDefFields, 0x40);
struct TxdPoolFields {
    TxdDefFields* m_pObjects; // 0x00
};
extern TxdPoolFields* ext_txdPool asm("_ZN9CTxdStore11ms_pTxdPoolE");

// CAnimBlendAssocGroup stride 0x20, m_pAnimBlock first;
// CAnimBlock::m_loaded at +0x10 (AnimBlendAssocGroup.h).
struct AnimAssocGroupFields {
    uint8* m_pAnimBlock; // 0x00
    uint8 pad08[0x18];
};
VALIDATE_SIZE(AnimAssocGroupFields, 0x20);
extern AnimAssocGroupFields* ext_animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");

// Virtual call through a TERAMATI vtable slot.
template <typename Fn>
static Fn VSlot(void* object, int32 slot) {
    void** vtable = *reinterpret_cast<void***>(object);
    return reinterpret_cast<Fn>(vtable[slot]);
}

// File static of the original TU (_ZL16gOldClothesState,
// 0xC3EBA0). Its ctor is CPedClothesDesc's (separate batch);
// the original memsets the desc to zero (TERAMATI 0x5409FC).
static CPedClothesDesc gOldClothesState;

uint32 CClothes::ms_clothesRules[600];
uint32 CClothes::ms_numRuleTags;
int32 CClothes::ms_clothesImageId;

namespace {

// Stat ids (TERAMATI immediates; names INFERENSI from
// gta-reversed: STAT_FAT / STAT_MUSCLE).
constexpr uint16 kStatFat = 21;
constexpr uint16 kStatMuscle = 23;
// AssocGroupId values (AnimManager.h DWARF enum).
constexpr int32 kAnimPlayerPed = 54;       // ANIM_PLAYER_PED
constexpr int32 kAnimPlayerFatPed = 55;    // ANIM_PLAYER_FAT_PED
constexpr int32 kAnimPlayerMusclePed = 56; // ANIM_PLAYER_MUSCLE_PED

void RefreshFatAndMuscle(CPedClothesDesc* desc) {
    desc->m_fatStat = CStats_GetStatValue(kStatFat);
    desc->m_strengthStat = CStats_GetStatValue(kStatMuscle);
}

void PushRule(uint32 value) {
    CClothes::ms_clothesRules[CClothes::ms_numRuleTags++] = value;
}

} // namespace

ePlayerClothesModels CClothes::GetTextureDependency(int32 part) {
    // TERAMATI table at 0x754D40; tattoo slots (4..12) depend
    // on no model and report CLOTHES_MAX_MODELS.
    static const int32 kDependency[CLOTHES_MAX_TEXTURES] = {
        CLOTHES_SHIRT,    CLOTHES_HEAD,     CLOTHES_TROUSERS,
        CLOTHES_SHOES,    CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS,
        CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS,
        CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS, CLOTHES_MAX_MODELS,
        CLOTHES_MAX_MODELS, CLOTHES_NECKLACE, CLOTHES_WATCH,
        CLOTHES_GLASSES,  CLOTHES_HAT,      CLOTHES_EXTRA1,
    };
    if (static_cast<uint32>(part) >= CLOTHES_MAX_TEXTURES)
        return CLOTHES_MAX_MODELS;
    return static_cast<ePlayerClothesModels>(kDependency[part]);
}

ePlayerClothesTextures CClothes::GetDependentTexture(int32 part) {
    // TERAMATI table at 0x754DE0; hands have no texture and
    // report CLOTHES_MAX_TEXTURES.
    static const int32 kTexture[CLOTHES_MAX_MODELS] = {
        CLOTHES_TEX_SHIRT,   CLOTHES_TEX_HEAD,
        CLOTHES_MAX_TEXTURES, CLOTHES_TEX_TROUSERS,
        CLOTHES_TEX_SHOES,   CLOTHES_TEX_NECKLACE,
        CLOTHES_TEX_WATCH,   CLOTHES_TEX_GLASSES,
        CLOTHES_TEX_HAT,     CLOTHES_TEX_EXTRA1,
    };
    if (static_cast<uint32>(part) >= CLOTHES_MAX_MODELS)
        return CLOTHES_MAX_TEXTURES;
    return static_cast<ePlayerClothesTextures>(kTexture[part]);
}

void CClothes::RebuildPlayer(CPlayerPed* playerPed, bool arg) {
    auto* player = reinterpret_cast<PlayerPedFields*>(playerPed);
    void* associations =
        RpAnimBlendClumpExtractAssociations(player->m_pRwObject);
    // TASK_SECONDARY_IK (5); MakeAbortable is CTask vtable
    // slot 7 (TERAMATI), priority 2, no event.
    void* ikTask = CTaskManager_GetTaskSecondary(
        player->m_pPedIntelligence + 0x8, 5);
    if (ikTask) {
        using MakeAbortable = bool (*)(void*, void*, int32, void*);
        VSlot<MakeAbortable>(ikTask, 7)(ikTask, playerPed, 2,
                                        nullptr);
    }
    // CEntity::DeleteRwObject, vtable slot 9 (TERAMATI).
    VSlot<void (*)(void*)>(playerPed, 9)(playerPed);
    CWorld_Remove(playerPed);
    if (!arg)
        RefreshFatAndMuscle(PlayerClothesDesc(player));
    ConstructPedModel(
        static_cast<uint16>(player->m_nModelIndex),
        *PlayerClothesDesc(player), &gOldClothesState, false);
    CPed_Dress(playerPed);
    RpAnimBlendClumpGiveAssociations(player->m_pRwObject,
                                     associations);
    std::memcpy(&gOldClothesState, PlayerClothesDesc(player),
                sizeof(CPedClothesDesc));
}

void CClothes::RebuildCutscenePlayer(CPlayerPed* playerPed,
                                     int32 model) {
    auto* player = reinterpret_cast<PlayerPedFields*>(playerPed);
    RefreshFatAndMuscle(PlayerClothesDesc(player));
    ConstructPedModel(static_cast<uint32>(model),
                      *PlayerClothesDesc(player), nullptr, true);
}

void CClothes::ConstructPedModel(uint32 modelId,
                                 CPedClothesDesc& desc,
                                 const CPedClothesDesc* oldDesc,
                                 bool force) {
    CTimer_Suspend();
    ModelInfoFields* modelInfo = ext_modelInfoPtrs[modelId];
    // The txd slot's dictionary is created on the spot when
    // missing and stored back (TERAMATI; no refcount change).
    RwTexDictionary*& dict =
        ext_txdPool->m_pObjects[modelInfo->m_txdIndex].pTxd;
    if (!dict)
        dict = RwTexDictionaryCreate();
    RpClump* clump = CClothesBuilder::CreateSkinnedClump(
        modelInfo->m_pRwObject, dict, desc, oldDesc, force);
    if (clump) {
        RequestMotionGroupAnims();
        CBaseModelInfo_AddTexDictionaryRef(modelInfo);
        // CBaseModelInfo::DeleteRwObject slot 9, then
        // CClumpModelInfo::SetClump slot 17 (TERAMATI).
        VSlot<void (*)(void*)>(modelInfo, 9)(modelInfo);
        VSlot<void (*)(void*, RpClump*)>(modelInfo, 17)(modelInfo,
                                                        clump);
        CBaseModelInfo_RemoveTexDictionaryRef(modelInfo);
        CStreaming_LoadAllRequestedModels(true);
    }
    CTimer_Resume();
}

void CClothes::RebuildPlayerIfNeeded(CPlayerPed* playerPed) {
    auto* player = reinterpret_cast<PlayerPedFields*>(playerPed);
    CPedClothesDesc* desc = PlayerClothesDesc(player);
    // Exact float inequality (TERAMATI fcmp/b.ne): a NaN on
    // either side also triggers the rebuild.
    if (desc->m_fatStat != CStats_GetStatValue(kStatFat) ||
        desc->m_strengthStat != CStats_GetStatValue(kStatMuscle))
        RebuildPlayer(playerPed, false);
}

void CClothes::Init() {
    // Every texture key and every model key it depends on is
    // reset to -1 (TERAMATI inlined switch; fat/strength are
    // left untouched).
    for (int32 i = 0; i < CLOTHES_MAX_TEXTURES; ++i) {
        gOldClothesState.texturesKeyArray[i] = 0xFFFFFFFFu;
        ePlayerClothesModels dependency = GetTextureDependency(i);
        if (dependency != CLOTHES_MAX_MODELS)
            gOldClothesState.modelsKeyArray[dependency] =
                0xFFFFFFFFu;
    }
    ms_numRuleTags = 0;
    ms_clothesImageId =
        CStreaming_AddImageToList("TEXDB\\PLAYER.IMG", false);
    LoadClothesFile();
}

void CClothes::LoadClothesFile() {
    // Rule tags (TERAMATI): 0 cuts, 1 setc, 2 tex, 3 hide,
    // 4 endignore, 5 ignore, 6 endexclusive, 7 exclusive.
    // Push counts per tag: cuts/tex +2 keys, setc +4 (key,
    // model, key-or-0, key-or-0), hide +2 (key, model),
    // ignore-family +1 key. No bounds check on the 600-entry
    // rule array (TERAMATI quirk).
    static const char* const whitespace = " \t,"; // 0x754D38
    ms_numRuleTags = 0;
    unsigned long long file =
        CFileMgr_OpenFile("DATA\\CLOTHES.DAT", "r");
    char* line = CFileLoader_LoadLine(file);
    bool inRule = false;
    // An unrecognised tag word reuses the previous line's tag
    // (TERAMATI quirk); the original leaves the first value
    // uninitialised, 0 here (BELUM TERBUKTI, only observable
    // for an unknown first tag word).
    int32 tag = 0;
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (!inRule) {
                // Prefix match: "rule..." opens a rule block.
                if (std::strncmp("rule", line, 4) == 0)
                    inRule = true;
            } else if (std::strncmp("end", line, 3) == 0) {
                // Prefix match, checked before the tag words:
                // "endignore"/"endexclusive" lines inside a
                // block close it instead of parsing as tags
                // when they start the line (TERAMATI quirk;
                // the tag words below only match after this
                // test fails, e.g. with leading whitespace
                // already stripped by LoadLine -- INFERENSI).
                inRule = false;
            } else {
                char* token = std::strtok(line, whitespace);
                if (token) {
                    if (strcasecmp(token, "cuts") == 0)
                        tag = 0;
                    else if (strcasecmp(token, "setc") == 0)
                        tag = 1;
                    else if (strcasecmp(token, "tex") == 0)
                        tag = 2;
                    else if (strcasecmp(token, "hide") == 0)
                        tag = 3;
                    else if (strcasecmp(token, "ignore") == 0)
                        tag = 5;
                    else if (strcasecmp(token, "endignore") == 0)
                        tag = 4;
                    else if (strcasecmp(token, "exclusive") == 0)
                        tag = 7;
                    else if (strcasecmp(token,
                                        "endexclusive") == 0)
                        tag = 6;
                    PushRule(static_cast<uint32>(tag));
                    char* arg1 = std::strtok(nullptr, whitespace);
                    char* arg2 = std::strtok(nullptr, whitespace);
                    switch (tag) {
                    case 0: // cuts
                    case 2: // tex
                        PushRule(CKeyGen_GetUppercaseKey(arg1));
                        PushRule(CKeyGen_GetUppercaseKey(arg2));
                        break;
                    case 1: { // setc
                        char* arg3 =
                            std::strtok(nullptr, whitespace);
                        char* arg4 =
                            std::strtok(nullptr, whitespace);
                        PushRule(CKeyGen_GetUppercaseKey(arg1));
                        PushRule(static_cast<uint32>(
                            GetClothesModelFromName(arg2)));
                        PushRule(std::strcmp("-", arg3) == 0
                                     ? 0
                                     : CKeyGen_GetUppercaseKey(arg3));
                        PushRule(std::strcmp("-", arg4) == 0
                                     ? 0
                                     : CKeyGen_GetUppercaseKey(arg4));
                        break;
                    }
                    case 3: // hide
                        PushRule(CKeyGen_GetUppercaseKey(arg1));
                        PushRule(static_cast<uint32>(
                            GetClothesModelFromName(arg2)));
                        break;
                    case 4: // endignore
                    case 5: // ignore
                    case 6: // endexclusive
                    case 7: // exclusive
                        PushRule(CKeyGen_GetUppercaseKey(arg1));
                        break;
                    default:
                        break;
                    }
                }
            }
        }
        line = CFileLoader_LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}

void CClothes::RequestMotionGroupAnims() {
    // Anim block indices are requested as streaming models at
    // index + 25575 with flags 0x12 (TERAMATI immediates).
    // Stat values are re-read rather than cached (TERAMATI
    // call sequence preserved in all three motion functions).
    if (CStats_GetStatValue(kStatFat) > 500.0f) {
        float muscle = CStats_GetStatValue(kStatMuscle);
        if (muscle < CStats_GetStatValue(kStatFat)) {
            int32 fatBlock =
                CAnimManager_GetAnimationBlockIndex("fat");
            int32 muscularBlock =
                CAnimManager_GetAnimationBlockIndex("muscular");
            CStreaming_RequestModel(fatBlock + 25575, 0x12);
            CStreaming_SetModelIsDeletable(muscularBlock + 25575);
            return;
        }
    }
    float muscle = CStats_GetStatValue(kStatMuscle);
    int32 fatBlock = CAnimManager_GetAnimationBlockIndex("fat");
    int32 muscularBlock =
        CAnimManager_GetAnimationBlockIndex("muscular");
    if (muscle > 500.0f)
        CStreaming_RequestModel(muscularBlock + 25575, 0x12);
    else
        CStreaming_SetModelIsDeletable(muscularBlock + 25575);
    CStreaming_SetModelIsDeletable(fatBlock + 25575);
}

AssocGroupId CClothes::GetPlayerMotionGroupToLoad() {
    if (CStats_GetStatValue(kStatFat) > 500.0f) {
        float muscle = CStats_GetStatValue(kStatMuscle);
        if (muscle < CStats_GetStatValue(kStatFat))
            return static_cast<AssocGroupId>(kAnimPlayerFatPed);
    }
    return static_cast<AssocGroupId>(
        CStats_GetStatValue(kStatMuscle) > 500.0f
            ? kAnimPlayerMusclePed
            : kAnimPlayerPed);
}

AssocGroupId CClothes::GetDefaultPlayerMotionGroup() {
    int32 group;
    if (CStats_GetStatValue(kStatFat) > 500.0f) {
        float muscle = CStats_GetStatValue(kStatMuscle);
        if (muscle < CStats_GetStatValue(kStatFat)) {
            group = kAnimPlayerFatPed;
            goto checkLoaded;
        }
    }
    if (CStats_GetStatValue(kStatMuscle) <= 500.0f)
        return static_cast<AssocGroupId>(kAnimPlayerPed);
    group = kAnimPlayerMusclePed;
checkLoaded:
    // Falls back to the plain player group until the fat/
    // muscle anim block is actually loaded (TERAMATI).
    uint8* animBlock = ext_animAssocGroups[group].m_pAnimBlock;
    if (!animBlock || animBlock[0x10] == 0)
        return static_cast<AssocGroupId>(kAnimPlayerPed);
    return static_cast<AssocGroupId>(group);
}
