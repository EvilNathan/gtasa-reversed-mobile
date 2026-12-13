#include "AnimBlendAssocGroup.h"

#include <cctype>

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey @ 0x4D7280
                            // (already reversed, reused)

// Reimplemented from the arm64 disassembly of the locked target
// at 0x460C28..0x461730. External calls/globals, all via PLT/GOT
// in the original (resolved through .rela.plt):
//   CAnimManager::GetAnimationBlock(const char*) @ 0x4668F0
//   CAnimManager::GetAnimation(const char*, const CAnimBlock*)
//     @ 0x466A3C
//   CAnimManager::UncompressAnimation(CAnimBlendHierarchy*)
//     @ 0x466740
//   CAnimManager::ms_aAnimations (CAnimBlendHierarchy array)
//     @ 0xB8EB80
//   CModelInfo::GetModelInfoFromHashKey(uint32, int32*)
//     @ 0x45C794, ::GetModelInfo(const char*, int32*) @ 0x45C6CC,
//     ::ms_lastPositionSearched (int32) @ 0xB8D7E0
//   RpAnimBlendClumpInit(RpClump*) @ 0x46A7D4
//   GetFirstAtomic(RpClump*) @ 0x6F5070 (geometry ptr at
//     atomic+0x30, TERAMATI)
//   RpSkinGeometryGetSkin(void*) @ 0x25DEA0
//   RpClumpForAllAtomics(RpClump*, callback, void*) @ 0x2BA020
//   AtomicRemoveAnimFromSkinCB(RpAtomic*, void*) @ 0x6F5A3C
//   RpClumpDestroy(RpClump*) @ 0x2BAAB0
//   islower @ LIBC
// None of those classes are reversed in this repo yet; asm labels
// keep the mangled names matching the binary without pre-empting
// their future headers. CModelInfo is only ever used through a
// virtual call at vtable slot 0x58/8 = 11 returning an RpClump*
// (TERAMATI; the method name, probably CreateInstance, is
// INFERENSI), so it stays an opaque pointer here.
struct RpAtomic;

extern "C" {
CAnimBlock* CAnimManager_GetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
CAnimBlendHierarchy* CAnimManager_GetAnimation(const char* name,
                                               const CAnimBlock* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
void CAnimManager_UncompressAnimation(CAnimBlendHierarchy* hierarchy)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
extern CAnimBlendHierarchy CAnimManager_ms_aAnimations[]
    asm("_ZN12CAnimManager14ms_aAnimationsE");
void* CModelInfo_GetModelInfoFromHashKey(uint32 hashKey, int32* index)
    asm("_ZN10CModelInfo23GetModelInfoFromHashKeyEjPi");
void* CModelInfo_GetModelInfo(const char* name, int32* index)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
extern int32 CModelInfo_ms_lastPositionSearched
    asm("_ZN10CModelInfo23ms_lastPositionSearchedE");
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
}

namespace {
// Shared tail of the two model-info CreateAssociations overloads
// (TERAMATI identical in both): build a clump from the model
// info, init the association from it, strip skin animation when
// the first atomic has a skin, then destroy the clump.
void InitFromModelInfo(void* modelInfo, CAnimBlendHierarchy* hierarchy,
                       CAnimBlendStaticAssociation* association) {
    void** vtable = *static_cast<void***>(modelInfo);
    auto createClump =
        reinterpret_cast<RpClump* (*)(void*)>(vtable[11]); // +0x58
    RpClump* clump = createClump(modelInfo);
    RpAnimBlendClumpInit(clump);
    association->Init(clump, hierarchy);
    RpAtomic* atomic = GetFirstAtomic(clump);
    if (atomic) {
        void* geometry = *reinterpret_cast<void**>(
            static_cast<uint8*>(static_cast<void*>(atomic)) + 0x30);
        if (RpSkinGeometryGetSkin(geometry))
            RpClumpForAllAtomics(clump, AtomicRemoveAnimFromSkinCB,
                                 nullptr);
    }
    RpClumpDestroy(clump);
}

// Name lookup shared by GetAnimation/CopyAnimation/GetAnimationId
// (TERAMATI same loop): first association whose hierarchy hash
// key matches. The hierarchy pointer is dereferenced unchecked.
CAnimBlendStaticAssociation* FindByName(CAnimBlendAssocGroup* group,
                                        const char* name) {
    const uint32 hashKey = CKeyGen::GetUppercaseKey(name);
    for (int32 i = 0; i < group->m_numAssociations; ++i) {
        CAnimBlendStaticAssociation* association =
            &group->m_aAssociationArray[i];
        if (association->m_pAnimBlendHierarchy->GetHashKey() == hashKey)
            return association;
    }
    return nullptr;
}
} // namespace

// 0x460C28. pad0 at 0x1C is left uninitialised (quirk, TERAMATI).
CAnimBlendAssocGroup::CAnimBlendAssocGroup()
    : m_pAnimBlock(nullptr), m_aAssociationArray(nullptr),
      m_numAssociations(0), m_idOffset(0), m_grpId(-1) {}

// 0x460C3C. Body identical to DestroyAssociations (inlined).
CAnimBlendAssocGroup::~CAnimBlendAssocGroup() { DestroyAssociations(); }

// 0x460C9C. Quirk: with no array the count is left untouched;
// m_pAnimBlock/m_idOffset/m_grpId are never reset here.
void CAnimBlendAssocGroup::DestroyAssociations() {
    if (m_aAssociationArray) {
        delete[] m_aAssociationArray;
        m_aAssociationArray = nullptr;
        m_numAssociations = 0;
    }
}

// 0x460CFC. Returns true when the strings match ignoring case
// (only islower chars are upper-cased) and digits, with quirks
// (all TERAMATI): a digit is only skipped when the other side
// also has a digit or has ended, so "a1b" != "ab" but "a1" ==
// "a" == "a22"; digit pairs need not be equal ("a12" == "a34").
// Each pointer advances only while its current char is non-zero.
bool strcmpIgnoringDigits(const char* a, const char* b) {
    for (;;) {
        uint8 ca = static_cast<uint8>(*a);
        uint8 cb = static_cast<uint8>(*b);
        if ((ca | cb) == 0)
            return true;
        if (std::islower(ca))
            ca = static_cast<uint8>(ca - 0x20);
        if (std::islower(cb))
            cb = static_cast<uint8>(cb - 0x20);
        const bool aDigitOrEnd =
            ca == 0 || static_cast<uint32>(ca - '0') <= 9;
        if (!aDigitOrEnd) {
            if (ca != cb)
                return false;
        } else if (ca != cb && cb != 0 &&
                   static_cast<uint32>(cb - '0') >= 10) {
            return false;
        }
        if (ca != 0)
            ++a;
        if (cb != 0)
            ++b;
    }
}

// 0x460DE0. One association per animation in the block; when no
// model info matches the hierarchy hash key the slot is left
// default-constructed but still gets its id/group (quirk). The
// final count is overwritten with the block's numAnims.
void CAnimBlendAssocGroup::CreateAssociations(const char* blockName) {
    DestroyAssociations();
    m_pAnimBlock = CAnimManager_GetAnimationBlock(blockName);
    const int32 numAnims = m_pAnimBlock->m_numAnims;
    m_aAssociationArray = new CAnimBlendStaticAssociation[numAnims];
    m_numAssociations = 0;
    for (int32 i = 0; i < numAnims; ++i) {
        CAnimBlendHierarchy* hierarchy =
            &CAnimManager_ms_aAnimations[m_pAnimBlock->m_animIndex + i];
        void* modelInfo = CModelInfo_GetModelInfoFromHashKey(
            hierarchy->GetHashKey(), nullptr);
        if (modelInfo)
            InitFromModelInfo(modelInfo, hierarchy,
                              &m_aAssociationArray[i]);
        m_aAssociationArray[i].m_animId =
            static_cast<int16>(i + m_idOffset);
        m_aAssociationArray[i].m_animGrp = static_cast<int16>(m_grpId);
        ++m_numAssociations;
    }
    m_numAssociations = m_pAnimBlock->m_numAnims;
}

// 0x460FAC. For each block animation, find its name in
// animNameData (fixed-size buffers, nameSize apart, numAnims
// entries searched, LAST match wins — quirk, the search does not
// break) and build the association from the model named at the
// same index in modelNameData. Unmatched animations and missing
// models are skipped without advancing the count, so the array
// is compacted (but still allocated for numAnims).
void CAnimBlendAssocGroup::CreateAssociations(const char* blockName,
                                              const char* animNameData,
                                              const char* modelNameData,
                                              int32 nameSize) {
    if (!modelNameData) {
        CreateAssociations(blockName);
        return;
    }
    DestroyAssociations();
    m_pAnimBlock = CAnimManager_GetAnimationBlock(blockName);
    m_aAssociationArray =
        new CAnimBlendStaticAssociation[m_pAnimBlock->m_numAnims];
    m_numAssociations = 0;
    for (int32 i = 0; i < m_pAnimBlock->m_numAnims; ++i) {
        CAnimBlendHierarchy* hierarchy =
            &CAnimManager_ms_aAnimations[m_pAnimBlock->m_animIndex + i];
        int32 found = -1;
        const char* namePtr = animNameData;
        for (int32 j = 0; j < m_pAnimBlock->m_numAnims; ++j) {
            if (CKeyGen::GetUppercaseKey(namePtr) ==
                hierarchy->GetHashKey())
                found = j;
            namePtr += nameSize;
        }
        if (found == -1)
            continue;
        CModelInfo_ms_lastPositionSearched = 0;
        void* modelInfo = CModelInfo_GetModelInfo(
            modelNameData + found * nameSize, nullptr);
        if (!modelInfo)
            continue;
        CAnimBlendStaticAssociation* association =
            &m_aAssociationArray[m_numAssociations];
        InitFromModelInfo(modelInfo, hierarchy, association);
        association->m_animId = static_cast<int16>(i + m_idOffset);
        association->m_animGrp = static_cast<int16>(m_grpId);
        ++m_numAssociations;
    }
}

// 0x46120C. Like the one-arg overload but every association is
// initialised from the given clump (not destroyed, no
// RpAnimBlendClumpInit). Final count overwritten with numAnims.
void CAnimBlendAssocGroup::CreateAssociations(const char* blockName,
                                              RpClump* clump) {
    DestroyAssociations();
    m_pAnimBlock = CAnimManager_GetAnimationBlock(blockName);
    const int32 numAnims = m_pAnimBlock->m_numAnims;
    m_aAssociationArray = new CAnimBlendStaticAssociation[numAnims];
    m_numAssociations = 0;
    for (int32 i = 0; i < numAnims; ++i) {
        CAnimBlendHierarchy* hierarchy =
            &CAnimManager_ms_aAnimations[m_pAnimBlock->m_animIndex + i];
        m_aAssociationArray[i].Init(clump, hierarchy);
        m_aAssociationArray[i].m_animId =
            static_cast<int16>(i + m_idOffset);
        m_aAssociationArray[i].m_animGrp = static_cast<int16>(m_grpId);
        ++m_numAssociations;
    }
    m_numAssociations = m_pAnimBlock->m_numAnims;
}

// 0x461380. Array sized by the caller's numAnims, not the
// block's. An empty name leaves the slot default-constructed
// with animId -1; a non-empty name is resolved through
// CAnimManager::GetAnimation (result unchecked, may be null).
// Final count overwritten with the caller's numAnims.
void CAnimBlendAssocGroup::CreateAssociations(const char* blockName,
                                              RpClump* clump,
                                              const char** animNames,
                                              int32 numAnims) {
    DestroyAssociations();
    m_pAnimBlock = CAnimManager_GetAnimationBlock(blockName);
    m_aAssociationArray = new CAnimBlendStaticAssociation[numAnims];
    m_numAssociations = 0;
    for (int32 i = 0; i < numAnims; ++i) {
        if (animNames[i][0] != '\0') {
            CAnimBlendHierarchy* hierarchy =
                CAnimManager_GetAnimation(animNames[i], m_pAnimBlock);
            m_aAssociationArray[i].Init(clump, hierarchy);
            m_aAssociationArray[i].m_animId =
                static_cast<int16>(i + m_idOffset);
        } else {
            m_aAssociationArray[i].m_animId = -1;
        }
        m_aAssociationArray[i].m_animGrp = static_cast<int16>(m_grpId);
        ++m_numAssociations;
    }
    m_numAssociations = numAnims;
}

// 0x461508. Re-init only the associations that have no sequence
// array yet, from the given clump and their stored hierarchy.
void CAnimBlendAssocGroup::InitEmptyAssociations(RpClump* clump) {
    for (int32 i = 0; i < m_numAssociations; ++i) {
        CAnimBlendStaticAssociation* association =
            &m_aAssociationArray[i];
        if (!association->m_pAnimBlendSequences)
            association->Init(clump,
                              association->m_pAnimBlendHierarchy);
    }
}

// 0x461574.
CAnimBlendStaticAssociation*
CAnimBlendAssocGroup::GetAnimation(const char* name) {
    return FindByName(this, name);
}

// 0x4615D4. Unchecked index arithmetic (quirk): animId below
// m_idOffset wraps to a huge unsigned offset.
CAnimBlendStaticAssociation*
CAnimBlendAssocGroup::GetAnimation(uint32 animId) {
    return &m_aAssociationArray[animId -
                                static_cast<uint32>(m_idOffset)];
}

// 0x4615E8. Uncompresses the hierarchy before allocating the
// copy (TERAMATI order).
CAnimBlendAssociation*
CAnimBlendAssocGroup::CopyAnimation(const char* name) {
    CAnimBlendStaticAssociation* association = FindByName(this, name);
    if (!association)
        return nullptr;
    CAnimManager_UncompressAnimation(
        association->m_pAnimBlendHierarchy);
    return new CAnimBlendAssociation(*association);
}

// 0x461670. Same unchecked index as GetAnimation(uint32); the
// null check only fires when the computed pointer is null.
CAnimBlendAssociation* CAnimBlendAssocGroup::CopyAnimation(uint32 animId) {
    CAnimBlendStaticAssociation* association = GetAnimation(animId);
    if (!association)
        return nullptr;
    CAnimManager_UncompressAnimation(
        association->m_pAnimBlendHierarchy);
    return new CAnimBlendAssociation(*association);
}

// 0x4616C4. Returns the stored animId sign-extended, or
// 0xFFFFFFFF when the name is not found.
uint32 CAnimBlendAssocGroup::GetAnimationId(const char* name) {
    CAnimBlendStaticAssociation* association = FindByName(this, name);
    if (!association)
        return 0xFFFFFFFFu;
    return static_cast<uint32>(
        static_cast<int32>(association->m_animId));
}
