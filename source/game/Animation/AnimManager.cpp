#include "AnimManager.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>

#include "../Core/KeyGen.h"

// Reimplemented from the arm64 disassembly of the locked target:
// AnimManager.cpp 0x466668..0x469AF4 (LoadAnimFile's old-IFF path
// continues in an out-of-line chunk at 0x468930, which the ledger
// lists as an 8-byte symbol e843419@...), AnimManagerData.cpp
// 0x46992C..0x469AF4, Initialise 0x55E5F4 and
// ReadAnimAssociationDefinitions 0x560CC4 (Init_overlay.cpp).
// External calls/globals, all via PLT/GOT in the original:
//   CStreaming::RemoveModel(int) @ 0x391FF0
//   CFileMgr::SetDir @ 0x4D293C, ::OpenFile @ 0x4D2B74,
//     ::CloseFile @ 0x4D2F4C (declared in MemoryHeap.h)
//   CFileLoader::LoadLine(unsigned long long) @ 0x4D007C
//   CModelInfo::ms_modelInfoPtrs @ 0xB666E0 (virtual call at
//     vtable+0x58 creates the associated clump)
//   RpAnimBlendClumpInit @ 0x46A7D4, GetFirstAtomic @ 0x6F5070,
//     RpSkinGeometryGetSkin @ 0x25DEA0,
//     RpClumpForAllAtomics @ 0x2BA020,
//     AtomicRemoveAnimFromSkinCB @ 0x6F5A3C,
//     RpClumpDestroy @ 0x2BAAB0
//   CheckForPump() @ 0x285140
//   ClumpOffset (int32) @ 0xBA962C
//   aStdAnimDescs (AnimDescriptor[191]) @ 0x861520
//   CMemoryMgr::Malloc @ 0x6F7A68 (declared in AnimBlendSequence.h)
// None of those are reversed in this repo yet; asm labels keep the
// mangled names matching the binary without pre-empting their
// future headers.
extern "C" {
void CStreaming_RemoveModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");
void CFileMgr_SetDir(const char* dir) asm("_ZN8CFileMgr6SetDirEPKc");
unsigned long long CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
char* CFileLoader_LoadLine(unsigned long long file)
    asm("_ZN11CFileLoader8LoadLineEy");
extern void* CModelInfo_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
void RpAnimBlendClumpInit(RpClump* clump)
    asm("_Z20RpAnimBlendClumpInitP7RpClump");
RpAtomic* GetFirstAtomic(RpClump* clump) asm("_Z14GetFirstAtomicP7RpClump");
void* RpSkinGeometryGetSkin(void* geometry) asm("RpSkinGeometryGetSkin");
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpAtomic* AtomicRemoveAnimFromSkinCB(RpAtomic* atomic, void* data)
    asm("_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv");
void RpClumpDestroy(RpClump* clump) asm("_Z14RpClumpDestroyP7RpClump");
void CheckForPump() asm("_Z12CheckForPumpv");
extern int32 ClumpOffset asm("ClumpOffset");
extern CAnimManager::AnimDescriptor aStdAnimDescs[] asm("aStdAnimDescs");
} // extern "C"
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
extern "C" int32 ClumpOffset; // 0xBA962C .bss

namespace {
// Layout mirrors for members that are protected in the reused
// headers; the original accesses them directly (same subsystem).
// CAnimBlendHierarchy: hashKey u32@0, sequences*@8, numSequences
// i16@0x10, isCompressed bool@0x12, runCompressed bool@0x13,
// animBlock i32@0x14, totalTime f32@0x18, link*@0x20.
// CAnimBlendSequence: bitsFlag u16@4, numKeyFrames i16@6,
// keyFrames u8*@8.
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}
uint32 HierHashKey(CAnimBlendHierarchy* h) { return At<uint32>(h, 0); }
CAnimBlendSequence*& HierSequences(CAnimBlendHierarchy* h) {
    return At<CAnimBlendSequence*>(h, 0x8);
}
int16& HierNumSequences(CAnimBlendHierarchy* h) {
    return At<int16>(h, 0x10);
}
bool& HierIsCompressed(CAnimBlendHierarchy* h) {
    return At<bool>(h, 0x12);
}
bool& HierRunCompressed(CAnimBlendHierarchy* h) {
    return At<bool>(h, 0x13);
}
int32 HierAnimBlock(CAnimBlendHierarchy* h) { return At<int32>(h, 0x14); }
float HierTotalTime(CAnimBlendHierarchy* h) { return At<float>(h, 0x18); }
CLink<CAnimBlendHierarchy*>*& HierLink(CAnimBlendHierarchy* h) {
    return At<CLink<CAnimBlendHierarchy*>*>(h, 0x20);
}
uint16& SeqFlags(CAnimBlendSequence* s) { return At<uint16>(s, 4); }
int16 SeqNumKeyFrames(CAnimBlendSequence* s) { return At<int16>(s, 6); }
uint8* SeqKeyFrames(CAnimBlendSequence* s) { return At<uint8*>(s, 8); }

// fcvtzs + strh in the original: truncate toward zero with int32
// saturation (NaN -> 0), then keep the low 16 bits.
int16 TruncToInt16(float v) {
    if (!(v == v))
        return 0;
    if (v > 2147483647.0f)
        v = 2147483647.0f;
    if (v < -2147483648.0f)
        v = -2147483648.0f;
    return static_cast<int16>(
        static_cast<uint16>(static_cast<uint32>(static_cast<int32>(v))));
}

// Clump association list: CAnimBlendClumpData* at clump+ClumpOffset,
// its m_list is the sentinel; association m_list is at +8.
CAnimBlendClumpData* ClumpData(RpClump* clump) {
    return At<CAnimBlendClumpData*>(clump, ClumpOffset);
}
CAnimBlendAssociation* AssocFromLink(ListLink* link) {
    return reinterpret_cast<CAnimBlendAssociation*>(
        reinterpret_cast<uint8*>(link) - 8);
}
void InsertAssocHead(CAnimBlendClumpData* data,
                     CAnimBlendAssociation* assoc) {
    ListLink* link = &assoc->m_list;
    link->pNext = data->GetList()->pNext;
    if (link->pNext)
        link->pNext->pPrev = link;
    link->pPrev = data->GetList();
    data->GetList()->pNext = link;
}
// Start, or sync with `sync` when this association has flag 0x20
// (shared tail of AddAnimation/AddAnimationAndSync/BlendAnimation).
void SyncOrStart(CAnimBlendAssociation* assoc,
                 CAnimBlendAssociation* sync) {
    if (sync && (assoc->m_bitsFlag & 0x20)) {
        assoc->SyncAnimation(sync);
        assoc->m_bitsFlag = static_cast<uint16>(assoc->m_bitsFlag | 0x1);
    } else {
        assoc->Start(0.0f);
    }
}
// First association in the clump list with flag 0x20, or nullptr.
CAnimBlendAssociation* FindSyncAssoc(CAnimBlendClumpData* data) {
    for (ListLink* link = data->GetList()->pNext; link;
         link = link->pNext) {
        CAnimBlendAssociation* assoc = AssocFromLink(link);
        if (assoc->m_bitsFlag & 0x20)
            return assoc;
    }
    return nullptr;
}
} // namespace

// --- statics ---
CAnimBlock CAnimManager::ms_aAnimBlocks[180];
CAnimBlendHierarchy CAnimManager::ms_aAnimations[2500];
int32 CAnimManager::ms_numAnimations;
int32 CAnimManager::ms_numAnimBlocks;
CAnimBlendAssocGroup* CAnimManager::ms_aAnimAssocGroups;
int32 CAnimManager::ms_numAnimAssocDefinitions;
CLinkList<CAnimBlendHierarchy*> CAnimManager::ms_animCache;
// The 118 built-in definitions from .data @ 0x865940 (TERAMATI:
// group, block, associatedClumpId, numReqAnims; aReqAnims and
// aAnimDesc start null and are filled by
// ReadAnimAssociationDefinitions/AddAnimAssocDefinition).
// Entries 118..144 are zero.
CAnimManager::AnimAssocDefinition
    CAnimManager::ms_aAnimAssocDefinitions[145] = {
        {"default", "ped", 7, 191, nullptr, nullptr},
        {"door", "ped", -1, 2, nullptr, nullptr},
        {"bikes", "bikes", 7, 12, nullptr, nullptr},
        {"bikev", "bikev", 7, 12, nullptr, nullptr},
        {"bikeh", "bikeh", 7, 12, nullptr, nullptr},
        {"biked", "biked", 7, 12, nullptr, nullptr},
        {"wayfarer", "wayfarer", 7, 12, nullptr, nullptr},
        {"bmx", "bmx", 7, 15, nullptr, nullptr},
        {"mtb", "mtb", 7, 15, nullptr, nullptr},
        {"choppa", "choppa", 7, 15, nullptr, nullptr},
        {"quad", "quad", 7, 12, nullptr, nullptr},
        {"python", "python", 7, 4, nullptr, nullptr},
        {"pythonbad", "python", 7, 4, nullptr, nullptr},
        {"colt45", "colt45", 7, 4, nullptr, nullptr},
        {"colt_cop", "colt45", 7, 4, nullptr, nullptr},
        {"colt45pro", "colt45", 7, 4, nullptr, nullptr},
        {"sawnoff", "colt45", 7, 4, nullptr, nullptr},
        {"sawnoffpro", "colt45", 7, 4, nullptr, nullptr},
        {"silenced", "silenced", 7, 4, nullptr, nullptr},
        {"shotgun", "shotgun", 7, 2, nullptr, nullptr},
        {"shotgunbad", "shotgun", 7, 2, nullptr, nullptr},
        {"buddy", "buddy", 7, 4, nullptr, nullptr},
        {"buddybad", "buddy", 7, 4, nullptr, nullptr},
        {"uzi", "uzi", 7, 4, nullptr, nullptr},
        {"uzibad", "uzi", 7, 4, nullptr, nullptr},
        {"rifle", "rifle", 7, 4, nullptr, nullptr},
        {"riflebad", "rifle", 7, 4, nullptr, nullptr},
        {"sniper", "rifle", 7, 4, nullptr, nullptr},
        {"grenade", "grenade", 7, 3, nullptr, nullptr},
        {"flame", "flame", 7, 1, nullptr, nullptr},
        {"rocket", "rocket", 7, 1, nullptr, nullptr},
        {"spraycan", "spraycan", 7, 1, nullptr, nullptr},
        {"goggles", "goggles", 7, 1, nullptr, nullptr},
        {"melee_1", "ped", 7, 10, nullptr, nullptr},
        {"melee_2", "fight_b", 7, 10, nullptr, nullptr},
        {"melee_3", "fight_c", 7, 10, nullptr, nullptr},
        {"melee_4", "fight_d", 7, 10, nullptr, nullptr},
        {"bbbat_1", "baseball", 7, 10, nullptr, nullptr},
        {"gclub_1", "baseball", 7, 10, nullptr, nullptr},
        {"knife_1", "knife", 7, 10, nullptr, nullptr},
        {"sword_1", "sword", 7, 10, nullptr, nullptr},
        {"dildo_1", "dildo", 7, 10, nullptr, nullptr},
        {"flowers_1", "flowers", 7, 8, nullptr, nullptr},
        {"csaw_1", "chainsaw", 7, 10, nullptr, nullptr},
        {"kick_std", "fight_e", 7, 7, nullptr, nullptr},
        {"pistlwhp", "ped", 7, 7, nullptr, nullptr},
        {"medic", "medic", 7, 1, nullptr, nullptr},
        {"beach", "beach", 7, 5, nullptr, nullptr},
        {"sunbathe", "sunbathe", 7, 16, nullptr, nullptr},
        {"playidles", "playidles", 7, 4, nullptr, nullptr},
        {"riot", "riot", 7, 7, nullptr, nullptr},
        {"strip", "strip", 7, 7, nullptr, nullptr},
        {"gangs", "gangs", 7, 29, nullptr, nullptr},
        {"attractors", "attractors", 7, 3, nullptr, nullptr},
        {"player", "ped", 7, 6, nullptr, nullptr},
        {"fat", "fat", 7, 6, nullptr, nullptr},
        {"muscular", "muscular", 7, 6, nullptr, nullptr},
        {"playerrocket", "ped", 7, 6, nullptr, nullptr},
        {"playerrocketf", "fat", 7, 6, nullptr, nullptr},
        {"playerrocketm", "muscular", 7, 6, nullptr, nullptr},
        {"player2armed", "ped", 7, 6, nullptr, nullptr},
        {"player2armedf", "fat", 7, 6, nullptr, nullptr},
        {"player2armedm", "muscular", 7, 6, nullptr, nullptr},
        {"playerBBBat", "ped", 7, 6, nullptr, nullptr},
        {"playerBBBatf", "fat", 7, 6, nullptr, nullptr},
        {"playerBBBatm", "muscular", 7, 6, nullptr, nullptr},
        {"playercsaw", "ped", 7, 6, nullptr, nullptr},
        {"playercsawf", "fat", 7, 6, nullptr, nullptr},
        {"playercsawm", "muscular", 7, 6, nullptr, nullptr},
        {"playersneak", "ped", 7, 6, nullptr, nullptr},
        {"playerjetpack", "ped", 7, 6, nullptr, nullptr},
        {"swim", "swim", 7, 6, nullptr, nullptr},
        {"drivebys", "drivebys", 7, 8, nullptr, nullptr},
        {"bike_dbz", "bike_dbz", 7, 4, nullptr, nullptr},
        {"cop_dbz", "cop_dvbyz", 7, 4, nullptr, nullptr},
        {"quad_dbz", "quad_dbz", 7, 4, nullptr, nullptr},
        {"fat_tired", "fat", 7, 1, nullptr, nullptr},
        {"handsignal", "ghands", 7, 5, nullptr, nullptr},
        {"handsignalL", "ghands", 7, 5, nullptr, nullptr},
        {"lhand", "ghands", 7, 5, nullptr, nullptr},
        {"rhand", "ghands", 7, 5, nullptr, nullptr},
        {"carry", "carry", 7, 3, nullptr, nullptr},
        {"carry05", "carry", 7, 3, nullptr, nullptr},
        {"carry105", "carry", 7, 3, nullptr, nullptr},
        {"int_house", "int_house", 7, 10, nullptr, nullptr},
        {"int_office", "int_office", 7, 9, nullptr, nullptr},
        {"int_shop", "int_shop", 7, 3, nullptr, nullptr},
        {"stealth_kn", "knife", 7, 4, nullptr, nullptr},
        {"stdcaramims", "ped", 7, 40, nullptr, nullptr},
        {"lowcaramims", "ped", 7, 40, nullptr, nullptr},
        {"trkcaranims", "truck", 7, 40, nullptr, nullptr},
        {"stdbikeanims", "ped", 7, 40, nullptr, nullptr},
        {"sportbikeanims", "bikes", 7, 40, nullptr, nullptr},
        {"vespabikeanims", "bikev", 7, 40, nullptr, nullptr},
        {"harleybikeanims", "bikeh", 7, 40, nullptr, nullptr},
        {"dirtbikeanims", "biked", 7, 40, nullptr, nullptr},
        {"wayfbikeanims", "wayfarer", 7, 40, nullptr, nullptr},
        {"bmxbikeanims", "bmx", 7, 40, nullptr, nullptr},
        {"mtbbikeanims", "mtb", 7, 40, nullptr, nullptr},
        {"choppabikeanims", "choppa", 7, 40, nullptr, nullptr},
        {"quadbikeanims", "quad", 7, 40, nullptr, nullptr},
        {"vancaranims", "van", 7, 40, nullptr, nullptr},
        {"rustplaneanims", "rustler", 7, 40, nullptr, nullptr},
        {"coachcaranims", "coach", 7, 40, nullptr, nullptr},
        {"buscaranims", "bus", 7, 40, nullptr, nullptr},
        {"dozercaranims", "dozer", 7, 40, nullptr, nullptr},
        {"kartcaranims", "kart", 7, 40, nullptr, nullptr},
        {"convcaranims", "ped", 7, 40, nullptr, nullptr},
        {"mtrkcaranims", "truck", 7, 40, nullptr, nullptr},
        {"traincarranims", "coach", 7, 40, nullptr, nullptr},
        {"stdtallcaramims", "ped", 7, 40, nullptr, nullptr},
        {"hovercaranims", "vortex", 7, 40, nullptr, nullptr},
        {"tankcaranims", "tank", 7, 40, nullptr, nullptr},
        {"bfinjcaramims", "BF_injection", 7, 40, nullptr, nullptr},
        {"learplaneanims", "shamal", 7, 40, nullptr, nullptr},
        {"harrplaneanims", "rustler", 7, 40, nullptr, nullptr},
        {"stdcarupright", "ped", 7, 40, nullptr, nullptr},
        {"nvadaplaneanims", "nevada", 7, 40, nullptr, nullptr},
    };

// 0x55E5F4
void CAnimManager::Initialise() {
    ms_numAnimations = 0;
    ms_numAnimBlocks = 0;
    ms_numAnimAssocDefinitions = 118;
    ms_animCache.Init(50);
    ReadAnimAssociationDefinitions();
    RegisterAnimBlock("ped");
}

// 0x466668. Quirk: ms_aAnimAssocGroups is not nulled after
// delete[], and the definition name/descriptor arrays leak.
void CAnimManager::Shutdown() {
    for (int32 i = 0; i < 180; ++i)
        CStreaming_RemoveModel(i + 25575);
    for (int32 i = 0; i < ms_numAnimations; ++i)
        ms_aAnimations[i].Shutdown();
    ms_animCache.Shutdown();
    delete[] ms_aAnimAssocGroups;
}

// 0x466740. Cache of at most 50 uncompressed hierarchies (the
// free-list size from Initialise). Run-compressed hierarchies
// only get their total time calculated; already-uncompressed
// ones are moved to the front of the used list.
void CAnimManager::UncompressAnimation(CAnimBlendHierarchy* hierarchy) {
    if (HierRunCompressed(hierarchy)) {
        if (HierTotalTime(hierarchy) == 0.0f)
            hierarchy->CalcTotalTimeCompressed();
        return;
    }
    if (!HierIsCompressed(hierarchy)) {
        CLink<CAnimBlendHierarchy*>* link = HierLink(hierarchy);
        if (link) {
            link->Remove();
            link->Insert(&ms_animCache.m_firstLink);
        }
        return;
    }
    CLink<CAnimBlendHierarchy*>* link = ms_animCache.Insert(hierarchy);
    if (!link) {
        // Evict the least recently used hierarchy and retry.
        CLink<CAnimBlendHierarchy*>* last =
            ms_animCache.m_lastLink.m_pPrev;
        last->item->RemoveUncompressedData();
        ms_animCache.Remove(last);
        HierLink(last->item) = nullptr;
        link = ms_animCache.Insert(hierarchy);
    }
    HierLink(hierarchy) = link;
    hierarchy->Uncompress();
}

// 0x4668AC
void CAnimManager::RemoveFromUncompressedCache(
    CAnimBlendHierarchy* hierarchy) {
    CLink<CAnimBlendHierarchy*>* link = HierLink(hierarchy);
    if (link) {
        ms_animCache.Remove(link);
        HierLink(hierarchy) = nullptr;
    }
}

// 0x4668F0
CAnimBlock* CAnimManager::GetAnimationBlock(const char* name) {
    for (int32 i = 0; i < ms_numAnimBlocks; ++i)
        if (strcasecmp(ms_aAnimBlocks[i].m_name, name) == 0)
            return &ms_aAnimBlocks[i];
    return nullptr;
}

// 0x46695C
int32 CAnimManager::GetAnimationBlockIndex(const char* name) {
    CAnimBlock* block = GetAnimationBlock(name);
    return block ? static_cast<int32>(block - ms_aAnimBlocks) : -1;
}

// 0x4669DC. Only the first 118 (built-in) definitions are
// searched, even after more are added from ANIMGRP.DAT.
AssocGroupId CAnimManager::GetFirstAssocGroup(const char* blockName) {
    for (int32 i = 0; i < 118; ++i)
        if (strcasecmp(ms_aAnimAssocDefinitions[i].pBlockName,
                       blockName) == 0)
            return static_cast<AssocGroupId>(i);
    return static_cast<AssocGroupId>(118);
}

// 0x466A3C
CAnimBlendHierarchy* CAnimManager::GetAnimation(const char* name,
                                                const CAnimBlock* block) {
    return GetAnimation(CKeyGen::GetUppercaseKey(name), block);
}

// 0x466AA4
CAnimBlendHierarchy* CAnimManager::GetAnimation(uint32 hashKey,
                                                const CAnimBlock* block) {
    for (int32 i = 0; i < block->m_numAnims; ++i) {
        CAnimBlendHierarchy* hierarchy =
            &ms_aAnimations[block->m_animIndex + i];
        if (HierHashKey(hierarchy) == hashKey)
            return hierarchy;
    }
    return nullptr;
}

// 0x466AF0 / 0x466B04. Unchecked index (unsigned conversion).
const char* CAnimManager::GetAnimGroupName(AssocGroupId group) {
    return ms_aAnimAssocDefinitions[static_cast<uint32>(group)].pName;
}
const char* CAnimManager::GetAnimBlockName(AssocGroupId group) {
    return ms_aAnimAssocDefinitions[static_cast<uint32>(group)].pBlockName;
}

// 0x466B1C / 0x466B34 / 0x466B4C
CAnimBlendAssociation* CAnimManager::CreateAnimAssociation(
    AssocGroupId group, AnimationId anim) {
    return ms_aAnimAssocGroups[group].CopyAnimation(
        static_cast<uint32>(anim));
}
CAnimBlendStaticAssociation* CAnimManager::GetAnimAssociation(
    AssocGroupId group, AnimationId anim) {
    return ms_aAnimAssocGroups[group].GetAnimation(
        static_cast<uint32>(anim));
}
CAnimBlendStaticAssociation* CAnimManager::GetAnimAssociation(
    AssocGroupId group, const char* name) {
    return ms_aAnimAssocGroups[group].GetAnimation(name);
}

// 0x466B64
CAnimBlendAssociation* CAnimManager::AddAnimation(RpClump* clump,
                                                  AssocGroupId group,
                                                  AnimationId anim) {
    CAnimBlendAssociation* assoc = CreateAnimAssociation(group, anim);
    CAnimBlendClumpData* data = ClumpData(clump);
    SyncOrStart(assoc, (assoc->m_bitsFlag & 0x20) ? FindSyncAssoc(data)
                                                  : nullptr);
    InsertAssocHead(data, assoc);
    return assoc;
}

// 0x466C14. Flags are stored truncated to 16 bits.
CAnimBlendAssociation* CAnimManager::AddAnimation(
    RpClump* clump, CAnimBlendHierarchy* hierarchy, int32 flags) {
    CAnimBlendAssociation* assoc =
        new CAnimBlendAssociation(clump, hierarchy);
    assoc->m_bitsFlag = static_cast<uint16>(flags);
    assoc->ReferenceAnimBlock();
    UncompressAnimation(hierarchy);
    CAnimBlendClumpData* data = ClumpData(clump);
    SyncOrStart(assoc, (assoc->m_bitsFlag & 0x20) ? FindSyncAssoc(data)
                                                  : nullptr);
    InsertAssocHead(data, assoc);
    return assoc;
}

// 0x466CE0
CAnimBlendAssociation* CAnimManager::AddAnimationAndSync(
    RpClump* clump, CAnimBlendAssociation* syncAssociation,
    AssocGroupId group, AnimationId anim) {
    CAnimBlendAssociation* assoc = CreateAnimAssociation(group, anim);
    CAnimBlendClumpData* data = ClumpData(clump);
    SyncOrStart(assoc, syncAssociation);
    InsertAssocHead(data, assoc);
    return assoc;
}

// Shared tail of both BlendAnimation overloads: an existing
// association gets blendDelta = delta - amount*delta (and a
// restart if it had finished); a new one starts at amount 1, or
// amount 0/delta when something else was blended out or flag
// 0x10 is set.
namespace {
CAnimBlendAssociation* FinishBlend(CAnimBlendAssociation* assoc,
                                   bool isNew, bool blendedOut,
                                   uint16 flags, float blendDelta) {
    if (!isNew) {
        assoc->m_fBlendDelta =
            blendDelta - assoc->m_fBlendAmount * blendDelta;
        if (assoc->m_fCurrentTime ==
            HierTotalTime(assoc->m_pAnimBlendHierarchy))
            assoc->Start(0.0f);
    } else if (blendedOut || (flags & 0x10)) {
        assoc->m_fBlendAmount = 0.0f;
        assoc->m_fBlendDelta = blendDelta;
    } else {
        assoc->m_fBlendAmount = 1.0f;
    }
    CAnimManager::UncompressAnimation(assoc->m_pAnimBlendHierarchy);
    return assoc;
}
// Blend-out delta for an association being replaced. Returns
// false when the original leaves m_fBlendDelta untouched (the
// flag-0x10 cross-block case in the hierarchy overload).
bool BlendOutDelta(CAnimBlendAssociation* assoc, float blendDelta,
                   bool keepIfSlower) {
    if (assoc->m_fBlendAmount > 0.0f) {
        const float delta = -assoc->m_fBlendAmount * blendDelta;
        if (keepIfSlower && assoc->m_fBlendDelta <= delta)
            return false;
        assoc->m_fBlendDelta = delta < -0.05f ? delta : -0.05f;
    } else {
        assoc->m_fBlendDelta = -4.0f;
    }
    return true;
}
} // namespace

// 0x466D8C
CAnimBlendAssociation* CAnimManager::BlendAnimation(
    RpClump* clump, CAnimBlendHierarchy* hierarchy, int32 flags,
    float blendDelta) {
    CAnimBlendClumpData* data = ClumpData(clump);
    CAnimBlendAssociation* found = nullptr;
    bool blendedOut = false;
    for (ListLink* link = data->GetList()->pNext; link;
         link = link->pNext) {
        CAnimBlendAssociation* assoc = AssocFromLink(link);
        CAnimBlendHierarchy* assocHierarchy =
            assoc->m_pAnimBlendHierarchy;
        if (assocHierarchy && assocHierarchy == hierarchy) {
            found = assoc;
            continue;
        }
        if (((assoc->m_bitsFlag >> 4) & 1) != ((flags >> 4) & 1))
            continue;
        // With flag 0x10, an association from a different anim
        // block whose blend-out is already faster keeps its
        // delta (but still gets flag 0x4 below).
        bool keepIfSlower = false;
        if ((flags & 0x10) && assocHierarchy &&
            HierAnimBlock(assocHierarchy) != 0 &&
            HierAnimBlock(assocHierarchy) != HierAnimBlock(hierarchy))
            keepIfSlower = true;
        BlendOutDelta(assoc, blendDelta, keepIfSlower);
        assoc->m_bitsFlag = static_cast<uint16>(assoc->m_bitsFlag | 0x4);
        blendedOut = true;
    }
    if (found)
        return FinishBlend(found, false, blendedOut,
                           static_cast<uint16>(flags), blendDelta);
    CAnimBlendAssociation* assoc =
        new CAnimBlendAssociation(clump, hierarchy);
    assoc->m_bitsFlag = static_cast<uint16>(flags);
    assoc->ReferenceAnimBlock();
    UncompressAnimation(hierarchy);
    InsertAssocHead(data, assoc);
    assoc->Start(0.0f);
    return FinishBlend(assoc, true, blendedOut,
                       static_cast<uint16>(flags), blendDelta);
}

// 0x466F3C. Quirk: GetAnimation is called three times for the
// same static association in the original (compiler artefact,
// no observable difference); once here.
CAnimBlendAssociation* CAnimManager::BlendAnimation(
    RpClump* clump, AssocGroupId group, AnimationId anim,
    float blendDelta) {
    CAnimBlendStaticAssociation* staticAssoc =
        GetAnimAssociation(group, anim);
    const uint16 flags = staticAssoc->m_bitsFlag;
    CAnimBlendClumpData* data = ClumpData(clump);
    CAnimBlendAssociation* found = nullptr;
    CAnimBlendAssociation* sync = nullptr;
    bool blendedOut = false;
    for (ListLink* link = data->GetList()->pNext; link;
         link = link->pNext) {
        CAnimBlendAssociation* assoc = AssocFromLink(link);
        if ((flags & 0x20) && (assoc->m_bitsFlag & 0x20))
            sync = assoc;
        if (assoc->m_animId == anim && assoc->m_animGrp == group) {
            found = assoc;
            continue;
        }
        if ((flags ^ assoc->m_bitsFlag) & 0x10)
            continue;
        // Blend out only when the 0x8000 sign bits differ
        // (TERAMATI formula; bit meaning INFERENSI).
        const bool signDiffers =
            (static_cast<int16>(flags) >= 0) !=
            ((assoc->m_bitsFlag & 0x8000) != 0);
        if (!signDiffers)
            continue;
        // Keep a faster existing blend-out only when flag 0x10
        // is set on the incoming animation.
        BlendOutDelta(assoc, blendDelta, (flags & 0x10) != 0);
        assoc->m_bitsFlag = static_cast<uint16>(assoc->m_bitsFlag | 0x4);
        blendedOut = true;
    }
    if (found)
        return FinishBlend(found, false, blendedOut, flags, blendDelta);
    CAnimBlendAssociation* assoc = CreateAnimAssociation(group, anim);
    SyncOrStart(assoc, sync);
    InsertAssocHead(data, assoc);
    return FinishBlend(assoc, true, blendedOut, flags, blendDelta);
}

// 0x46719C. The filename is built on the stack in the original.
void CAnimManager::LoadAnimFiles() {
    char filename[] = "ANIM\\PED.IFP";
    RwStream* stream = RwStreamOpen(static_cast<RwStreamType>(2),
                                    static_cast<RwStreamAccessType>(1),
                                    filename);
    LoadAnimFile(stream, true, nullptr);
    RwStreamClose(stream, nullptr);
    ms_aAnimAssocGroups =
        new CAnimBlendAssocGroup[ms_numAnimAssocDefinitions];
    CreateAnimAssocGroups();
}

// 0x46729C. Quirk: the name is copied to a fixed stack buffer
// with no length check.
void CAnimManager::LoadAnimFile(const char* name) {
    char filename[256];
    std::memcpy(filename, name, std::strlen(name) + 1);
    RwStream* stream = RwStreamOpen(static_cast<RwStreamType>(2),
                                    static_cast<RwStreamAccessType>(1),
                                    filename);
    LoadAnimFile(stream, true, nullptr);
    RwStreamClose(stream, nullptr);
}

// 0x467328
void CAnimManager::CreateAnimAssocGroups() {
    for (int32 i = 0; i < ms_numAnimAssocDefinitions; ++i) {
        AnimAssocDefinition& definition = ms_aAnimAssocDefinitions[i];
        CAnimBlock* block = GetAnimationBlock(definition.pBlockName);
        if (!block || !block->m_loaded)
            continue;
        CAnimBlendAssocGroup& group = ms_aAnimAssocGroups[i];
        if (group.m_aAssociationArray)
            continue;
        RpClump* clump = nullptr;
        if (definition.associatedClumpId != -1) {
            void* modelInfo =
                CModelInfo_ms_modelInfoPtrs[definition.associatedClumpId];
            // Virtual call at vtable+0x58 creates the clump.
            using CreateClumpFn = RpClump* (*)(void*);
            CreateClumpFn createClump = reinterpret_cast<CreateClumpFn>(
                (*reinterpret_cast<void***>(modelInfo))[11]);
            clump = createClump(modelInfo);
            RpAnimBlendClumpInit(clump);
        }
        group.m_grpId = i;
        group.m_idOffset = definition.aAnimDesc[0].id;
        group.CreateAssociations(definition.pBlockName, clump,
                                 definition.aReqAnims,
                                 definition.numReqAnims);
        for (int32 j = 0; j < group.m_numAssociations; ++j) {
            CAnimBlendStaticAssociation* assoc =
                group.GetAnimation(
                    static_cast<uint32>(definition.aAnimDesc[j].id));
            assoc->m_bitsFlag = static_cast<uint16>(
                assoc->m_bitsFlag | definition.aAnimDesc[j].defaultFlags);
        }
        if (clump) {
            RpAtomic* atomic = GetFirstAtomic(clump);
            if (atomic &&
                RpSkinGeometryGetSkin(At<void*>(atomic, 0x30)))
                RpClumpForAllAtomics(clump, AtomicRemoveAnimFromSkinCB,
                                     nullptr);
            RpClumpDestroy(clump);
        }
    }
}

// 0x467500. Quirk: scanning for the first empty definition
// starts at ms_numAnimAssocDefinitions and rewrites it to the
// found index; names are strcpy'd into 16-byte fields unchecked.
CAnimManager::AnimAssocDefinition* CAnimManager::AddAnimAssocDefinition(
    const char* groupName, const char* blockName,
    uint32 associatedClumpId, uint32 numAnims,
    AnimDescriptor* descriptors) {
    int32 index = ms_numAnimAssocDefinitions;
    while (ms_aAnimAssocDefinitions[index].pName[0] != '\0')
        ++index;
    if (index != ms_numAnimAssocDefinitions)
        ms_numAnimAssocDefinitions = index;
    AnimAssocDefinition& definition = ms_aAnimAssocDefinitions[index];
    std::strcpy(definition.pName, groupName);
    std::strcpy(definition.pBlockName, blockName);
    definition.associatedClumpId =
        static_cast<int32>(associatedClumpId);
    definition.numReqAnims = static_cast<int32>(numAnims);
    definition.aAnimDesc = descriptors;
    definition.aReqAnims = new const char*[numAnims];
    char* names = new char[numAnims * 24];
    for (uint32 i = 0; i < numAnims; ++i) {
        definition.aReqAnims[i] = names + i * 24;
        names[i * 24] = '\0';
    }
    if (ms_numAnimAssocDefinitions < 144)
        ms_aAnimAssocDefinitions[ms_numAnimAssocDefinitions + 1]
            .pName[0] = '\0';
    ++ms_numAnimAssocDefinitions;
    return &definition;
}

// 0x46763C. First empty name slot, strcpy unchecked; running
// past the array if all slots are full (quirk TERAMATI).
void CAnimManager::AddAnimToAssocDefinition(
    AnimAssocDefinition* definition, const char* animName) {
    const char** slot = definition->aReqAnims;
    while ((*slot)[0] != '\0')
        ++slot;
    std::strcpy(const_cast<char*>(*slot), animName);
}

// 0x467650. Quirk: a new block's m_loaded/m_numRefs/m_animIndex
// are left as-is; only the name, m_numAnims and
// m_firstAssocGroup are written.
int32 CAnimManager::RegisterAnimBlock(const char* name) {
    CAnimBlock* block = GetAnimationBlock(name);
    if (block)
        return static_cast<int32>(block - ms_aAnimBlocks);
    const int32 index = ms_numAnimBlocks;
    block = &ms_aAnimBlocks[index];
    ms_numAnimBlocks = index + 1;
    std::strncpy(block->m_name, name, 16);
    block->m_numAnims = 0;
    block->m_firstAssocGroup = GetFirstAssocGroup(block->m_name);
    return index;
}

// --- LoadAnimFile(RwStream*, bool, const char (*)[32]) ---
namespace {
struct ChunkHeader {
    char type[4];
    int32 size;
};
// Old-IFF chunk sizes are rounded up to a multiple of 4.
int32 AlignChunkSize(int32 size) {
    if (size & 3)
        size = static_cast<int32>(static_cast<uint32>(size) + 4 -
                                  (static_cast<uint32>(size) & 3));
    return size;
}
void ReadChunkHeader(RwStream* stream, ChunkHeader& chunk) {
    RwStreamRead(stream, &chunk, 8);
    chunk.size = AlignChunkSize(chunk.size);
}
bool ChunkIs(const ChunkHeader& chunk, const char* type) {
    return std::strncmp(chunk.type, type, 4) == 0;
}
// Read a chunk payload into a fixed buffer, discarding any
// excess (the original reads into an unchecked stack buffer;
// sizes in real files fit).
void ReadPayload(RwStream* stream, void* buffer, int32 bufferSize,
                 int32 size) {
    const int32 kept = size < bufferSize ? size : bufferSize;
    if (kept > 0)
        RwStreamRead(stream, buffer, static_cast<uint32>(kept));
    char discard[64];
    for (int32 left = size - kept; left > 0;) {
        const int32 step = left < 64 ? left : 64;
        RwStreamRead(stream, discard, static_cast<uint32>(step));
        left -= step;
    }
}
// Find or register the block for a loaded file and stamp its
// animation range (inlined in both LoadAnimFile paths). An
// existing block that already has animations keeps its range.
CAnimBlock* PrepareAnimBlock(const char* blockName, int32 numAnims) {
    CAnimBlock* block = CAnimManager::GetAnimationBlock(blockName);
    if (!block) {
        const int32 index = CAnimManager::ms_numAnimBlocks;
        block = &CAnimManager::ms_aAnimBlocks[index];
        CAnimManager::ms_numAnimBlocks = index + 1;
        std::strncpy(block->m_name, blockName, 16);
        block->m_animIndex = CAnimManager::ms_numAnimations;
        block->m_numAnims = numAnims;
        block->m_firstAssocGroup =
            CAnimManager::GetFirstAssocGroup(block->m_name);
    } else if (block->m_numAnims == 0) {
        block->m_animIndex = CAnimManager::ms_numAnimations;
        block->m_numAnims = numAnims;
    }
    block->m_loaded = true;
    return block;
}
void FinishLoadAnimFile(int32 endIndex) {
    if (endIndex > CAnimManager::ms_numAnimations)
        CAnimManager::ms_numAnimations = endIndex;
}
// ANP2/ANP3 sequence: name[24], type, numFrames, boneTag, then
// raw keyframes. Types 1..4 = (noTrans,trans) x (raw,compressed)
// in that order: 1 raw/noTrans, 2 raw/trans, 3 comp/noTrans,
// 4 comp/trans. Other types read nothing (quirk TERAMATI).
// Returns the keyframe block cursor (ANP3 shared block).
uint8* LoadAnpSequence(RwStream* stream, CAnimBlendSequence* sequence,
                       uint8* keyFrameBlock, bool sharedBlock,
                       bool* hierarchyCompressed) {
    char name[25] = {};
    RwStreamRead(stream, name, 24);
    int32 type, numFrames, boneTag;
    RwStreamReadInt32(stream, &type, 4);
    RwStreamReadInt32(stream, &numFrames, 4);
    RwStreamReadInt32(stream, &boneTag, 4);
    sequence->SetName(name);
    sequence->SetBoneTag(boneTag);
    if (hierarchyCompressed)
        *hierarchyCompressed = (type - 1 > 1);
    if (type < 1 || type > 4)
        return keyFrameBlock;
    const bool hasTranslation = (type & 1) == 0;
    const bool compressed = type > 2;
    sequence->SetNumFrames(numFrames, hasTranslation, compressed,
                           keyFrameBlock);
    const int32 frameSize =
        hasTranslation ? (compressed ? 16 : 32) : (compressed ? 10 : 20);
    RwStreamRead(stream, SeqKeyFrames(sequence),
                 static_cast<uint32>(numFrames * frameSize));
    if (sharedBlock) {
        keyFrameBlock += numFrames * frameSize;
        SeqFlags(sequence) = static_cast<uint16>(SeqFlags(sequence) | 0x8);
    }
    return keyFrameBlock;
}
void LoadAnpAnimFile(RwStream* stream, bool isAnp3) {
    char blockName[25] = {};
    RwStreamRead(stream, blockName, 24);
    int32 numAnims;
    RwStreamReadInt32(stream, &numAnims, 4);
    CAnimBlock* block = PrepareAnimBlock(blockName, numAnims);
    const int32 blockIndex =
        static_cast<int32>(block - CAnimManager::ms_aAnimBlocks);
    int32 animIndex = block->m_animIndex;
    for (int32 i = 0; i < numAnims; ++i, ++animIndex) {
        CAnimBlendHierarchy* hierarchy =
            &CAnimManager::ms_aAnimations[animIndex];
        char animName[25] = {};
        RwStreamRead(stream, animName, 24);
        int32 numSequences;
        RwStreamReadInt32(stream, &numSequences, 4);
        uint8* keyFrameBlock = nullptr;
        if (isAnp3) {
            int32 keyFrameBytes, compressedFlag;
            RwStreamReadInt32(stream, &keyFrameBytes, 4);
            RwStreamReadInt32(stream, &compressedFlag, 4);
            HierIsCompressed(hierarchy) = (compressedFlag & 1) != 0;
            keyFrameBlock = static_cast<uint8*>(
                CMemoryMgr::Malloc(static_cast<unsigned long>(
                    static_cast<int64>(keyFrameBytes))));
        }
        hierarchy->SetName(animName);
        HierRunCompressed(hierarchy) = false;
        HierNumSequences(hierarchy) = static_cast<int16>(numSequences);
        At<int32>(hierarchy, 0x14) = blockIndex;
        CAnimBlendSequence* sequences =
            new CAnimBlendSequence[numSequences];
        HierSequences(hierarchy) = sequences;
        for (int32 j = 0; j < numSequences; ++j) {
            bool hierarchyCompressed = false;
            keyFrameBlock = LoadAnpSequence(
                stream, &sequences[j], keyFrameBlock, isAnp3,
                j == 0 ? &hierarchyCompressed : nullptr);
            if (j == 0)
                HierIsCompressed(hierarchy) = hierarchyCompressed;
        }
        if (!HierIsCompressed(hierarchy)) {
            hierarchy->RemoveQuaternionFlips();
            hierarchy->CalcTotalTime();
        }
    }
    FinishLoadAnimFile(animIndex);
}

// Old IFF keyframe conversion. Quaternion xyz are negated, w is
// not; compressed scales are quat 4096, translation 1024, time
// 60 with +0.5 rounding (TERAMATI constants).
void ConvertIffKeyFrame(CAnimBlendSequence* sequence, int32 frame,
                        bool compressed, bool hasTranslation,
                        bool clampTranslation, const float* quat,
                        const CVector* translation, float time) {
    uint8* dst = SeqKeyFrames(sequence);
    if (compressed) {
        dst += frame * (hasTranslation ? 16 : 10);
        auto* out = reinterpret_cast<CCompressedAnimBlendKeyFrame*>(dst);
        for (int32 i = 0; i < 3; ++i) {
            float v = quat[i];
            // KRT0 only: |quat| > 8 becomes 0 (quirk TERAMATI).
            reinterpret_cast<int16*>(&out->m_quatRotation)[i] =
                (clampTranslation && std::fabs(v) > 8.0f)
                    ? int16(0)
                    : TruncToInt16(v * -4096.0f);
        }
        out->m_quatRotation.w = TruncToInt16(quat[3] * 4096.0f);
        out->m_fDeltaTime =
            TruncToInt16(__builtin_fmaf(time, 60.0f, 0.5f));
        if (hasTranslation) {
            const float trans[3] = {translation->x, translation->y,
                                    translation->z};
            int16* outTrans =
                reinterpret_cast<int16*>(&out->m_vecTranslation);
            for (int32 i = 0; i < 3; ++i) {
                float v = trans[i];
                if (clampTranslation && std::fabs(v) > 32.0f)
                    v = 0.0f;
                outTrans[i] = TruncToInt16(v * 1024.0f);
            }
        }
    } else {
        dst += frame * (hasTranslation ? 32 : 20);
        auto* out = reinterpret_cast<CAnimBlendKeyFrame*>(dst);
        out->m_quatRotation.v[0] = -quat[0];
        out->m_quatRotation.v[1] = -quat[1];
        out->m_quatRotation.v[2] = -quat[2];
        out->m_quatRotation.v[3] = quat[3];
        out->m_fDeltaTime = time;
        if (hasTranslation)
            out->m_vecTranslation = *translation;
    }
}
void LoadIffAnimFile(RwStream* stream, bool compressedDefault,
                     const char (*namesToLoad)[32],
                     const ChunkHeader& firstChunk) {
    // First chunk payload: int32 numAnims, then the block name.
    char buffer[256] = {};
    ReadPayload(stream, buffer, sizeof(buffer), firstChunk.size);
    const int32 numAnims = *reinterpret_cast<int32*>(buffer);
    CAnimBlock* block = PrepareAnimBlock(buffer + 4, numAnims);
    const int32 blockIndex =
        static_cast<int32>(block - CAnimManager::ms_aAnimBlocks);
    int32 animIndex = block->m_animIndex;
    for (int32 i = 0; i < block->m_numAnims; ++i, ++animIndex) {
        ChunkHeader chunk;
        ReadChunkHeader(stream, chunk);
        std::memset(buffer, 0, sizeof(buffer));
        ReadPayload(stream, buffer, sizeof(buffer), chunk.size);
        CAnimBlendHierarchy* hierarchy =
            &CAnimManager::ms_aAnimations[animIndex];
        hierarchy->SetName(buffer);
        At<int32>(hierarchy, 0x14) = blockIndex;
        bool compressed = compressedDefault;
        if (namesToLoad) {
            for (int32 j = 0; namesToLoad[j][0] != '\0'; ++j)
                if (CKeyGen::GetUppercaseKey(namesToLoad[j]) ==
                    HierHashKey(hierarchy))
                    compressed = false;
        }
        HierIsCompressed(hierarchy) = compressed;
        HierRunCompressed(hierarchy) = false;
        ReadChunkHeader(stream, chunk);
        ReadChunkHeader(stream, chunk);
        std::memset(buffer, 0, sizeof(buffer));
        ReadPayload(stream, buffer, sizeof(buffer), chunk.size);
        const int32 numSequences = *reinterpret_cast<int32*>(buffer);
        HierNumSequences(hierarchy) = static_cast<int16>(numSequences);
        CAnimBlendSequence* sequences =
            new CAnimBlendSequence[numSequences];
        HierSequences(hierarchy) = sequences;
        for (int32 j = 0; j < numSequences; ++j) {
            CheckForPump();
            ReadChunkHeader(stream, chunk);
            ReadChunkHeader(stream, chunk);
            CAnimManager::CIFFAnimData animData = {};
            ReadPayload(stream, &animData, sizeof(animData),
                        chunk.size);
            CAnimBlendSequence* sequence = &sequences[j];
            sequence->SetName(animData.NodeName);
            if (chunk.size == 0x2C)
                sequence->SetBoneTag(animData.BoneTag);
            if (animData.NFrames == 0)
                continue;
            ReadChunkHeader(stream, chunk);
            const bool isKrts = ChunkIs(chunk, "KRTS");
            const bool isKrt0 = ChunkIs(chunk, "KRT0");
            const bool isKr00 = ChunkIs(chunk, "KR00");
            if (!isKrts && !isKrt0 && !isKr00)
                continue; // no SetNumFrames, no keyframes read
            const bool hasTranslation = isKrts || isKrt0;
            sequence->SetNumFrames(animData.NFrames, hasTranslation,
                                   compressed, nullptr);
            for (int32 k = 0; k < SeqNumKeyFrames(sequence); ++k) {
                if (isKrts) {
                    CAnimManager::CIFFRTSKey key;
                    RwStreamRead(stream, &key, sizeof(key));
                    ConvertIffKeyFrame(sequence, k, compressed, true,
                                       false, key.quatRotation.v,
                                       &key.vecTranslation, key.time);
                } else if (isKrt0) {
                    CAnimManager::CIFFRTKey key;
                    RwStreamRead(stream, &key, sizeof(key));
                    ConvertIffKeyFrame(sequence, k, compressed, true,
                                       true, key.quatRotation.v,
                                       &key.vecTranslation, key.time);
                } else {
                    CAnimManager::CIFFRKey key;
                    RwStreamRead(stream, &key, sizeof(key));
                    ConvertIffKeyFrame(sequence, k, compressed, false,
                                       false, key.quatRotation.v,
                                       nullptr, key.time);
                }
            }
        }
        if (!compressed) {
            hierarchy->RemoveQuaternionFlips();
            hierarchy->CalcTotalTime();
        }
    }
    FinishLoadAnimFile(animIndex);
}
} // namespace

// 0x46776C
void CAnimManager::LoadAnimFile(RwStream* stream, bool compressed,
                                const char (*namesToLoad)[32]) {
    ChunkHeader chunk;
    RwStreamRead(stream, &chunk, 8);
    if (ChunkIs(chunk, "ANP2") || ChunkIs(chunk, "ANP3")) {
        LoadAnpAnimFile(stream, ChunkIs(chunk, "ANP3"));
        return;
    }
    chunk.size = AlignChunkSize(chunk.size);
    ChunkHeader nameChunk;
    ReadChunkHeader(stream, nameChunk);
    LoadIffAnimFile(stream, compressed, namesToLoad, nameChunk);
}

// 0x468710. Quirk: ms_numAnimations is rewound to the removed
// block's first animation even if later blocks were loaded.
void CAnimManager::RemoveLastAnimFile() {
    const int32 index = --ms_numAnimBlocks;
    CAnimBlock& block = ms_aAnimBlocks[index];
    ms_numAnimations = block.m_animIndex;
    for (int32 i = 0; i < block.m_numAnims; ++i)
        ms_aAnimations[block.m_animIndex + i].Shutdown();
    block.m_loaded = false;
}

// 0x4687D4
void CAnimManager::RemoveAnimBlock(int32 blockIndex) {
    CAnimBlock& block = ms_aAnimBlocks[blockIndex];
    for (int32 i = 0; i < ms_numAnimAssocDefinitions; ++i)
        if (ms_aAnimAssocGroups[i].m_pAnimBlock == &block)
            ms_aAnimAssocGroups[i].DestroyAssociations();
    for (int32 i = 0; i < block.m_numAnims; ++i)
        ms_aAnimations[block.m_animIndex + i].Shutdown();
    block.m_loaded = false;
    block.m_numRefs = 0;
}

// 0x4688B4 / 0x4688D4 / 0x4688F4 / 0x468914. Unchecked index,
// int16 refcount wraps.
void CAnimManager::AddAnimBlockRef(int32 block) {
    ++ms_aAnimBlocks[block].m_numRefs;
}
void CAnimManager::RemoveAnimBlockRef(int32 block) {
    --ms_aAnimBlocks[block].m_numRefs;
}
void CAnimManager::RemoveAnimBlockRefWithoutDelete(int32 block) {
    --ms_aAnimBlocks[block].m_numRefs;
}
int32 CAnimManager::GetNumRefsToAnimBlock(int32 block) {
    return ms_aAnimBlocks[block].m_numRefs;
}

// 0x560CC4. DATA\ANIMGRP.DAT: a header line
// "%s %s %s %d" (group, block, ignored, numAnims) followed by
// that many animation names and an "end" line. Every group
// shares aStdAnimDescs and associatedClumpId 7 (TERAMATI).
// Quirk: sscanf into 32-byte stack buffers, unchecked.
void CAnimManager::ReadAnimAssociationDefinitions() {
    CFileMgr_SetDir("");
    const unsigned long long file =
        CFileMgr_OpenFile("DATA\\ANIMGRP.DAT", "rb");
    bool inGroup = false;
    AnimAssocDefinition* definition = nullptr;
    for (char* line = CFileLoader_LoadLine(file); line;
         line = CFileLoader_LoadLine(file)) {
        if (line[0] == '#' || line[0] == '\0')
            continue;
        if (inGroup) {
            char animName[32];
            if (std::sscanf(line, "%s", animName) != 1)
                continue;
            if (std::strcmp(animName, "end") == 0)
                inGroup = false;
            else
                AddAnimToAssocDefinition(definition, animName);
        } else {
            char groupName[32], blockName[32], ignored[32];
            int32 numAnims = 0;
            std::sscanf(line, "%s %s %s %d", groupName, blockName,
                        ignored, &numAnims);
            definition = AddAnimAssocDefinition(
                groupName, blockName, 7,
                static_cast<uint32>(numAnims), aStdAnimDescs);
            inGroup = true;
        }
    }
    CFileMgr::CloseFile(file);
}

// SwapEndianness instantiations (0x467740..0x46776C): all empty.
template void SwapEndianness<CompressedQuat>(CompressedQuat*);
template void SwapEndianness<CompressedVector>(CompressedVector*);
template void SwapEndianness<QuaternionData>(QuaternionData*);
template void
SwapEndianness<CCompressedAnimBlendKeyFrame>(CCompressedAnimBlendKeyFrame*);
template void SwapEndianness<CCompressedAnimBlendKeyFrameNoTrans>(
    CCompressedAnimBlendKeyFrameNoTrans*);
template void SwapEndianness<CAnimBlendKeyFrame>(CAnimBlendKeyFrame*);
template void
SwapEndianness<CAnimBlendKeyFrameNoTrans>(CAnimBlendKeyFrameNoTrans*);
template void SwapEndianness<CAnimManager::CIFFAnimData>(
    CAnimManager::CIFFAnimData*);
template void
SwapEndianness<CAnimManager::CIFFRTKey>(CAnimManager::CIFFRTKey*);
template void
SwapEndianness<CAnimManager::CIFFRKey>(CAnimManager::CIFFRKey*);
template void
SwapEndianness<CAnimManager::CIFFRTSKey>(CAnimManager::CIFFRTSKey*);

// 0x46992C. Switch over bone tags (TERAMATI mapping); unknown
// tags in range and out-of-range tags return nullptr, except
// tag 5 which falls into the default "Head".
const char* ConvertBoneTag2BoneName(int32 boneTag) {
    switch (boneTag) {
    case 0: return "Root";
    case 1: return "Pelvis";
    case 2: return "Spine";
    case 3: return "Spine1";
    case 4: return "Neck";
    case 6: return "L Brow";
    case 7: return "R Brow";
    case 8: return "Jaw";
    case 21: return "Bip01 R Clavicle";
    case 22: return "R UpperArm";
    case 23: return "R Forearm";
    case 24: return "R Hand";
    case 25: return "R Fingers";
    case 26: return "R Finger01";
    case 31: return "Bip01 L Clavicle";
    case 32: return "L UpperArm";
    case 33: return "L Forearm";
    case 34: return "L Hand";
    case 35: return "L Fingers";
    case 36: return "L Finger01";
    case 41: return "L Thigh";
    case 42: return "L Calf";
    case 43: return "L Foot";
    case 44: return "L Toe";
    case 51: return "R Thigh";
    case 52: return "R Calf";
    case 53: return "R Foot";
    case 54: return "R Toe";
    case 201: return "Belly";
    case 301: return "R Breast";
    case 302: return "L Breast";
    case 5: return "Head";
    default: return nullptr;
    }
}

// 0x469AD0. Ped node 1..18 to bone tag (TERAMATI table).
int32 ConvertPedNode2BoneTag(int32 pedNode) {
    static const int32 kBoneTags[18] = {3,  5,  32, 22, 34, 24,
                                        41, 51, 43, 53, 52, 42,
                                        33, 23, 31, 21, 4,  8};
    if (pedNode < 1 || pedNode > 18)
        return -1;
    return kBoneTags[pedNode - 1];
}
