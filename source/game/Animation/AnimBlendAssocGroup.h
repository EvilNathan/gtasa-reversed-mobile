#pragma once

#include "../../core/Types.h"
#include "AnimBlendAssociation.h" // CAnimBlendStaticAssociation,
                                  // CAnimBlendAssociation, RpClump

// Animation/AnimBlendAssocGroup.h in the original (DWARF decl
// line 19, size 0x20). Layout from DWARF in the target build;
// bodies in AnimBlendAssocGroup.cpp from the arm64 disassembly at
// 0x460C28..0x461730. Status: reversed, NOT yet verified on
// device (see ledger). No vtable/inheritance (TERAMATI: ctor
// writes no vptr). Members are public here (ponytail, same as
// AnimBlendAssociation.h); original access level is not in DWARF
// for the members (methods are public).

// CAnimBlock — Animation/AnimManager.h in the original (DWARF
// size 0x20), not yet reversed in this repo; defined here only
// for the two fields this class reads (m_animIndex/m_numAnims).
// Move to an AnimManager header when that class is reversed.
class CAnimBlock {
public:
    char m_name[16];        // 0x00
    bool m_loaded;          // 0x10
    uint8 pad0;             // 0x11
    int16 m_numRefs;        // 0x12
    int32 m_animIndex;      // 0x14 first index into
                            // CAnimManager::ms_aAnimations
    int32 m_numAnims;       // 0x18
    int32 m_firstAssocGroup; // 0x1C (DWARF type AssocGroupId;
                             // underlying type INFERENSI int32)
};
VALIDATE_SIZE(CAnimBlock, 0x20);
VALIDATE_OFFSET(CAnimBlock, m_name, 0x0);
VALIDATE_OFFSET(CAnimBlock, m_loaded, 0x10);
VALIDATE_OFFSET(CAnimBlock, m_numRefs, 0x12);
VALIDATE_OFFSET(CAnimBlock, m_animIndex, 0x14);
VALIDATE_OFFSET(CAnimBlock, m_numAnims, 0x18);
VALIDATE_OFFSET(CAnimBlock, m_firstAssocGroup, 0x1C);

// Free function from Animation/AnimBlendAssocGroup.cpp (DWARF
// decl line 33, bool return). Case-insensitive compare with
// digit quirks; see the .cpp for the exact rules (TERAMATI).
bool strcmpIgnoringDigits(const char* a, const char* b);

// CAnimBlendAssocGroup — size 0x20. All 15 ledger symbols
// (C1/C2 and D1/D2 share bodies) plus strcmpIgnoringDigits
// reimplemented in the .cpp. The accessors below are
// header-inline in the original (DWARF decls, no symbols);
// bodies INFERENSI from the member names. SetRequiredAnimations
// is declared in DWARF but has no symbol and its inline body was
// not recovered; declared only, not defined (BELUM TERBUKTI),
// same treatment as CAnimBlendAssociation::CheckValidity.
class CAnimBlendAssocGroup {
public:
    CAnimBlendAssocGroup();  // 0x460C28
    ~CAnimBlendAssocGroup(); // 0x460C3C (= DestroyAssociations)

    // Header-inline in the original (INFERENSI bodies).
    void SetGroupId(int32 grpId) { m_grpId = grpId; }
    int32 GetGroupId() { return m_grpId; }
    void SetIdOffset(int32 idOffset) { m_idOffset = idOffset; }
    int32 GetIdOffset() { return m_idOffset; }
    // BELUM TERBUKTI body; array presence is the guess.
    bool IsCreated() { return m_aAssociationArray != nullptr; }
    int32 GetNumAnimations() { return m_numAssociations; }
    CAnimBlock* GetAnimBlock() { return m_pAnimBlock; }

    void CreateAssociations(const char* blockName); // 0x460DE0
    // animNameData/modelNameData are arrays of fixed-size char
    // buffers (nameSize bytes apart); parameter names INFERENSI.
    // A null modelNameData delegates to the one-arg overload.
    void CreateAssociations(const char* blockName,
                            const char* animNameData,
                            const char* modelNameData,
                            int32 nameSize); // 0x460FAC
    void CreateAssociations(const char* blockName,
                            RpClump* clump); // 0x46120C
    void CreateAssociations(const char* blockName, RpClump* clump,
                            const char** animNames,
                            int32 numAnims); // 0x461380
    void InitEmptyAssociations(RpClump* clump); // 0x461508
    void DestroyAssociations();                 // 0x460C9C
    CAnimBlendStaticAssociation* GetAnimation(const char* name);
    // 0x461574
    CAnimBlendStaticAssociation* GetAnimation(uint32 animId);
    // 0x4615D4, unchecked: &array[animId - m_idOffset]
    CAnimBlendAssociation* CopyAnimation(const char* name);
    // 0x4615E8, nullptr when not found
    CAnimBlendAssociation* CopyAnimation(uint32 animId); // 0x461670
    uint32 GetAnimationId(const char* name); // 0x4616C4,
                                             // 0xFFFFFFFF if absent
    void SetRequiredAnimations(char** animNames, int32 numAnims);
    // DWARF decl only, no symbol (see above)

    CAnimBlock* m_pAnimBlock; // 0x00
    CAnimBlendStaticAssociation* m_aAssociationArray; // 0x08
    int32 m_numAssociations; // 0x10
    int32 m_idOffset;        // 0x14
    int32 m_grpId;           // 0x18 (ctor sets -1)
    uint32 pad0;             // 0x1C (untouched by ctor)
};
VALIDATE_SIZE(CAnimBlendAssocGroup, 0x20);
VALIDATE_OFFSET(CAnimBlendAssocGroup, m_pAnimBlock, 0x0);
VALIDATE_OFFSET(CAnimBlendAssocGroup, m_aAssociationArray, 0x8);
VALIDATE_OFFSET(CAnimBlendAssocGroup, m_numAssociations, 0x10);
VALIDATE_OFFSET(CAnimBlendAssocGroup, m_idOffset, 0x14);
VALIDATE_OFFSET(CAnimBlendAssocGroup, m_grpId, 0x18);
