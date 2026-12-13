#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"   // CVector
#include "AnimManager.h"      // CAnimManager, CAnimBlendAssocGroup,
                              // CAnimBlendAssociation, RwStream
#include "RpAnimBlend.h"      // RpClump, RpAtomic, RwFrame,
                              // RpHAnimHierarchy, CAnimBlendClumpData

// Animation/CutsceneMgr.h in the original (DWARF decl line 73,
// size 0x01: empty class, all members static). Layouts from DWARF
// in the target build; bodies in CutsceneMgr.cpp from the arm64
// disassembly at 0x469AF4..0x46A154 (CutsceneMgr.cpp) and
// 0x54E688..0x550B34 (CutsceneMgr_overlay.cpp), plus the overlay
// global ctor at 0x23690C (constructs ms_cutsceneAssociations).
// Status: reversed, NOT yet verified on device (see ledger).
//
// Statics (TERAMATI addresses/sizes; all public here, ponytail,
// same convention as AnimManager.h):
//   ms_cutsceneName        0xC43680 char[8]
//   ms_cutsceneAssociations 0xC43688 CAnimBlendAssocGroup
//   ms_cutscenePlayStatus  0xC436A8 int32
//   ms_cutsceneTimer       0xC436AC float (seconds)
//   ms_cutsceneOffset      0xC436B0 CVector
//   ms_numCutsceneObjs     0xC436BC int32
//   ms_pCutsceneObjects    0xC436C0 CObject*[50]
//   ms_cLoadObjectName     0xC43854 char[50][32]
//   ms_cLoadAnimName       0xC43E94 char[50][32]
//   ms_iModelIndex         0xC444D4 int32[50]
//   ms_numTextOutput       0xC4459C int32
//   ms_currTextOutput      0xC445A0 int32
//   ms_cTextOutput         0xC445A4 char[64][8]
//   ms_iTextStartTime      0xC447A4 int32[64]
//   ms_iTextDuration       0xC448A4 int32[64]
//   ms_aUncompressedCutsceneAnims 0xC449A4 char[8][32]
//   ms_numUncompressedCutsceneAnims 0xC44AA4 int32
//   ms_iAttachObjectToBone 0xC44AA8 int32[50][3]
//   ms_bRepeatObject       0xC44D00 bool[50]
//   ms_numAttachObjectToBones 0xC44D34 int32
//   ms_pHiddenEntities     0xC44D38 CEntity*[50]
//   ms_iNumHiddenEntities  0xC44EC8 int32
//   ms_crToHideItems       0xC44ECC CutsceneRemove[50]
//   ms_pParticleEffects    0xC45768 CutscenePEffect[8]
//   ms_iNumParticleEffects 0xC45AE8 int32
//   m_PrevExtraColour      0xC45AEC int32
//   m_PrevExtraColourOn    0xC45AF0 bool
//   m_fPrevPedDensity      0xC45AF4 float
//   m_fPrevCarDensity      0xC45AF8 float
//   ms_cutsceneLoadStatus  0xBA8920 int32 (0 none, 1 loading,
//                          2 loaded; TERAMATI transitions)
//   ms_animLoaded          0xBA8924 bool
//   ms_running             0xBA8925 bool
//   ms_cutsceneProcessing  0xBA8926 bool
//   ms_useLodMultiplier    0xBA8927 bool
//   ms_wasCutsceneSkipped  0xBA8928 bool
//   ms_hasFileInfo         0xBA8929 bool (never written by these
//                          two files except Initialise=false)
//   IntroTextIsActiveHack  0xBA892A bool (untouched here)
//   ms_pCutsceneDir        0xBA8930 CDirectory*
//   ms_numAppendObjectNames 0xBA8938 int32
//   ms_cAppendObjectName   0xBA893C char[50][32]
//   ms_cAppendAnimName     0xBA8F7C char[50][32]
//   ms_numLoadObjectNames  0xC43850 int32
//   ms_useCutsceneShadows  0x867978 bool, initialised true
// File-local globals (TERAMATI): bEverythingRemoved 0xBA95BC,
// gNumPlayerWeapons 0xBA95C0, gPlayerWeapons 0xBA95C4 int32[13],
// gPlayerAmmo 0xBA95F8 int32[13], g_bCutSceneFinishing 0xC45AFC,
// bCameraAvailable 0xC45B00, musicNameIdAssoc 0x830580
// {const char*, int32}[152] (last entry null-terminated).

class CObject;    // Core/Object.h, not yet reversed; only pointed
class CEntity;    // to here (fields accessed by offset in the .cpp)
class CDirectory; // Core/Directory.h, not yet reversed
class FxSystem_c; // Fx/FxSystem.h, not yet reversed

// DWARF CutsceneMgr.h:48, size 0x2C.
struct CutsceneRemove {
    float m_fX;            // 0x00
    float m_fY;            // 0x04
    float m_fZ;            // 0x08
    char m_cObjectName[32]; // 0x0C
};
VALIDATE_SIZE(CutsceneRemove, 0x2C);
VALIDATE_OFFSET(CutsceneRemove, m_fX, 0x0);
VALIDATE_OFFSET(CutsceneRemove, m_cObjectName, 0xC);

// DWARF CutsceneMgr.h:56, size 0x70.
struct CutscenePEffect {
    char m_cEffectName[32];  // 0x00
    FxSystem_c* mp_fxSystem; // 0x20
    int32 m_iStartTime;      // 0x28 (ms)
    int32 m_iDuration;       // 0x2C (ms, -1 = no stop)
    int32 m_iObjectAttach;   // 0x30 (1-based object index)
    char m_cItemAttach[32];  // 0x34 (frame name or bone id)
    float m_fPosX;           // 0x54
    float m_fPosY;           // 0x58
    float m_fPosZ;           // 0x5C
    float m_fDirX;           // 0x60
    float m_fDirY;           // 0x64
    float m_fDirZ;           // 0x68
    bool m_bPlaying;         // 0x6C
    bool m_bPlayed;          // 0x6D
    uint8 pad0[2];           // 0x6E
};
VALIDATE_SIZE(CutscenePEffect, 0x70);
VALIDATE_OFFSET(CutscenePEffect, mp_fxSystem, 0x20);
VALIDATE_OFFSET(CutscenePEffect, m_iStartTime, 0x28);
VALIDATE_OFFSET(CutscenePEffect, m_cItemAttach, 0x34);
VALIDATE_OFFSET(CutscenePEffect, m_fPosX, 0x54);
VALIDATE_OFFSET(CutscenePEffect, m_bPlaying, 0x6C);
VALIDATE_OFFSET(CutscenePEffect, m_bPlayed, 0x6D);

// CutsceneMgr_overlay.cpp free functions.
// 0x54E688: case-insensitive scan of musicNameIdAssoc; returns
// the track id or 0xFFFF when absent (TERAMATI).
int32 FindCutsceneAudioTrackId(const char* name);
// 0x54E6D8: skips leading CR/LF, copies one line (without the
// terminator) into dst, returns a pointer to the terminator in
// src, or nullptr at end of input. The size argument is IGNORED
// in the original (quirk TERAMATI: unbounded copy).
const char* GetNextLine(const char* src, char* dst, uint32 size);
// 0x5500D8: RpClumpForAllAtomics callback; data is a float*
// radius, raised to max(radius, atomicRadius + |centre|).
RpAtomic* CalculateBoundingSphereRadiusCB(RpAtomic* atomic,
                                          void* data);
// 0x550190: recomputes the temp col model bounding sphere/box
// for special model `modelId` (300..319, unchecked) from clump.
void UpdateCutsceneObjectBoundingBox(RpClump* clump, int32 modelId);

class CCutsceneMgr {
public:
    static void Initialise(); // 0x469AF4
    static void Shutdown();   // 0x469B80

    // Header-inline in the original (DWARF decls, no symbols);
    // bodies INFERENSI from the member names.
    static bool IsCutsceneLoaded() { return ms_animLoaded; }
    static bool IsCutsceneRunning() { return ms_running; }
    static void SetProcessingCutscene() {
        ms_cutsceneProcessing = true;
    }
    static bool IsCutsceneProcessing() {
        return ms_cutsceneProcessing;
    }
    static void DisableCutsceneShadows() {
        ms_useCutsceneShadows = false;
    }
    static bool WasCutsceneSkipped() {
        return ms_wasCutsceneSkipped;
    }
    static void SetCutsceneOffset(const CVector& offset) {
        ms_cutsceneOffset = offset;
    }
    static CVector& GetCutsceneOffset() { return ms_cutsceneOffset; }
    static CObject* GetCutsceneObject(int32 index) {
        return ms_pCutsceneObjects[index];
    }
    static bool UsesLodMultiplier() { return ms_useLodMultiplier; }
    // DWARF decl only, no symbol and no recovered inline body;
    // declared only, not defined (BELUM TERBUKTI), same treatment
    // as CAnimBlendAssociation::CheckValidity.
    static void ProcessCutscene();

    static void LoadCutsceneData(const char* name); // 0x469C10
    static void AppendToNextCutscene(const char* objectName,
                                     const char* animName);
    // 0x46A0B8
    static void DeleteCutsceneData();               // 0x469CC4
    static CObject* CreateCutsceneObject(int32 modelId);
    // 0x54FA50
    static CObject* AddCutsceneHead(CObject* object, int32 modelId);
    // 0x55022C: stub, always returns nullptr (quirk TERAMATI)
    static void SetCutsceneAnim(const char* animName,
                                CObject* object); // 0x54FB68
    static void SetCutsceneAnimToLoop(const char* animName);
    // 0x550234, no null check on the association (quirk)
    static void SetHeadAnim(const char* animName, CObject* object);
    // 0x550264: empty stub (quirk TERAMATI)
    static void BuildCutscenePlayer();    // 0x469C80
    static void RemoveCutscenePlayer();   // 0x469CF8
    static void RemoveEverythingBecauseCutsceneDoesntFitInMemory();
    // 0x469E20
    static void LoadEverythingBecauseCutsceneDeletedAllOfIt();
    // 0x469D00
    static void StartCutscene();          // 0x5502AC
    static void SetupCutsceneToStart();   // 0x550340
    static void Update();                 // 0x469F70
    static void SkipCutscene();           // 0x5509AC
    static void FinishCutscene();         // 0x550A60
    static uint32 GetCutsceneTimeInMilleseconds(); // 0x55098C
    static bool HasCutsceneFinished();    // 0x550AF8
    static void AttachObjectToBone(CObject* object,
                                   CObject* parent, int32 boneId);
    // 0x54FC34
    static void AttachObjectToFrame(CObject* object,
                                    CEntity* parent,
                                    const char* frameName);
    // 0x550268
    static void AttachObjectToParent(CObject* object,
                                     CEntity* parent); // 0x55029C
    static void LoadAnimationUncompressed(const char* animName);
    // 0x469BC0
    static bool IsCutsceneSkipButtonBeingPressed(); // 0x469F88
    static void HideRequestedObjects();             // 0x54F63C

    // Overlay state machine (CutsceneMgr_overlay.cpp).
    static void LoadCutsceneData_loading();  // 0x54F780
    static void LoadCutsceneData_preload();  // 0x54E744
    static void LoadCutsceneData_postload(); // 0x54F3E8
    static void LoadCutsceneData_overlay(const char* name);
    // 0x54FC7C
    static void DeleteCutsceneData_overlay(); // 0x54FCF8
    static void Update_overlay();             // 0x550520

    static bool IntroTextIsActiveHack;
    static char ms_cutsceneName[8];
    static bool ms_hasFileInfo;
    static bool ms_animLoaded;
    static bool ms_running;
    static bool ms_cutsceneProcessing;
    static bool ms_useLodMultiplier;
    static bool ms_useCutsceneShadows;
    static bool ms_wasCutsceneSkipped;
    static int32 ms_cutscenePlayStatus;
    static int32 ms_cutsceneLoadStatus;
    static float ms_cutsceneTimer;
    static CAnimBlendAssocGroup ms_cutsceneAssociations;
    static bool ms_bRepeatObject[50];
    static int32 ms_numLoadObjectNames;
    static char ms_cLoadObjectName[50][32];
    static char ms_cLoadAnimName[50][32];
    static int32 ms_numAppendObjectNames;
    static char ms_cAppendObjectName[50][32];
    static char ms_cAppendAnimName[50][32];
    static int32 ms_iModelIndex[50];
    static int32 ms_numTextOutput;
    static int32 ms_currTextOutput;
    static char ms_cTextOutput[64][8];
    static int32 ms_iTextStartTime[64];
    static int32 ms_iTextDuration[64];
    static CutsceneRemove ms_crToHideItems[50];
    static CEntity* ms_pHiddenEntities[50];
    static int32 ms_iNumHiddenEntities;
    static CutscenePEffect ms_pParticleEffects[8];
    static int32 ms_iNumParticleEffects;
    static int32 ms_numCutsceneObjs;
    static CObject* ms_pCutsceneObjects[50];
    static CVector ms_cutsceneOffset;
    static CDirectory* ms_pCutsceneDir;
    static char ms_aUncompressedCutsceneAnims[8][32];
    static int32 ms_numUncompressedCutsceneAnims;
    static int32 ms_iAttachObjectToBone[50][3];
    static int32 ms_numAttachObjectToBones;
    static int32 m_PrevExtraColour;
    static bool m_PrevExtraColourOn;
    static float m_fPrevPedDensity;
    static float m_fPrevCarDensity;
};
VALIDATE_SIZE(CCutsceneMgr, 0x1);
