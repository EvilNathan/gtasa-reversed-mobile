#pragma once

#include "../../core/Types.h"
#include "Vector.h"

class CEntity;
class CRect;
struct RpAtomic;

// CTagManager — original in Control/tag.cpp (DWARF decl tag.h:16,
// byte_size 0x01, all-static; TagDesc tag.h:18, size 0x10). All 20
// ledger symbols reimplemented in TagManager.cpp from the arm64
// disassembly of the locked target build (0x430C0C..0x431370,
// Save/Load 0x580BFC/0x580C80). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// A tag counts as tagged at alpha >= 229 (0xE5, TERAMATI in
// UpdateNumTagged/SetAlpha/GetPercentageTaggedInArea).
//
// Integration conflicts (do not edit those files from here):
// - ModelInfo/BaseModelInfo.h defines a partial CCamera/TheCamera
//   (LODDistMultiplier only); TagManager.cpp reaches
//   TheCamera.m_WideScreenOn (+0x43, Core/Camera.h) by asm label +
//   offset instead of including either camera header.
// - CModelInfo::ms_modelInfoPtrs is reached by asm label; the real
//   declaration is ModelInfo/ModelInfo.h (CBaseModelInfo*[20000]).
class CTagManager {
public:
    // tag.h:18 (DWARF). Only m_pEntity/m_alpha; the tail padding
    // (+0x09..+0x0F) is never touched (TERAMATI).
    struct TagDesc {
        CEntity* m_pEntity; // 0x00
        uint8 m_alpha;      // 0x08
        uint8 m_pad[7];     // 0x09
    };

    static TagDesc ms_tagDesc[150]; // 0xA058D0, 2400 bytes
    static uint32 ms_numTags;       // 0xA06230
    static uint32 ms_numTagged;     // 0xA06234

    static void Init();               // 0x430C0C
    static void ShutdownForRestart(); // 0x430C28
    static bool IsTag(const CEntity* entity); // 0x430D58
    static void SetAlpha(CEntity* entity, uint8 alpha); // 0x430DCC
    static uint8 GetAlpha(CEntity* entity);   // 0x430F88
    static uint8 GetAlpha(RpAtomic* atomic);  // 0x430FDC
    static void ResetAlpha(CEntity* entity);  // 0x430FF0

    // Inline in the original (DWARF decl tag.h:33/39, no symbols;
    // INFERENSI).
    static uint32 GetNumTags() { return ms_numTags; }
    static uint32 GetNumTagged() { return ms_numTagged; }

    // No bounds check; returns the entity position by reference
    // (matrix translation when allocated, else simple transform).
    static CVector& GetTagPos(int32 index); // 0x430CB8
    static void SetupAtomic(RpAtomic* atomic); // 0x4312DC
    // No 150 cap: writing past ms_tagDesc[149] corrupts whatever
    // follows (ms_numTags itself sits right after the array).
    static void AddTag(CEntity* entity); // 0x430CE0
    static int GetPercentageTaggedInArea(CRect& rect); // 0x431158
    static int GetPercentageTagged();                  // 0x431210
    static void UpdateNumTagged();                     // 0x430F30
    static void SetAlphaInArea(CRect& rect, uint8 alpha); // 0x431034
    // 2D distance only; see TagManager.cpp for the -1 quirk.
    static CEntity* GetNearestTag(const CVector& pos); // 0x431248
    static void RenderTagForPC(RpAtomic* atomic);      // 0x431300

    static bool Save(); // 0x580BFC
    static bool Load(); // 0x580C80

private:
    static void SetAlpha(RpAtomic* atomic, uint8 alpha); // 0x430F28
    // DWARF decl tag.h:53/56 but no symbols in the binary and no
    // call sites in the 20 functions above: declared only, NOT
    // implemented (BELUM TERBUKTI whether dead or inlined away).
    static RpAtomic* RenderCB(RpAtomic* atomic);
    // Searches newest-first, so a duplicate entity resolves to the
    // last AddTag; nullptr when absent.
    static TagDesc* FindTagDesc(CEntity* entity); // 0x430D0C
    static void CreateTagPipeline();
};

VALIDATE_SIZE(CTagManager, 0x1);
VALIDATE_SIZE(CTagManager::TagDesc, 0x10);
VALIDATE_OFFSET(CTagManager::TagDesc, m_pEntity, 0x0);
VALIDATE_OFFSET(CTagManager::TagDesc, m_alpha, 0x8);
