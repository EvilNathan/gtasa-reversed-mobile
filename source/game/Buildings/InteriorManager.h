#pragma once

#include "../../core/Types.h"
#include "../Core/Interior.h" // Interior_c, InteriorGroup_c, List_c,
                              // CRect, CVector, CEntity (fwd CPed,
                              // CEntryExit, Furniture_c)

// InteriorManager_c — original in Interiors/InteriorManager.cpp
// (+ InteriorInit_overlay.cpp for Init, DWARF decl
// InteriorManager.h:84, size 0x5340). All 25 ledger symbols
// reimplemented in InteriorManager.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x5338C0..0x534EEC + Init 0x561D00.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// No vtable. Only the C2/D2 ctor/dtor symbols exist in the
// binary (no C1/D1 aliases, TERAMATI symbol table), so the
// .cpp defines exactly those two via asm labels; declaring a
// plain InteriorManager_c variable will not link, matching
// the original (the global g_interiorMan is constructed
// through C2). The ctor constructs the 8 interiors, the three
// lists and the 8 groups' ListItem_c bases only, and sets
// m_entryExitRect to the empty rect; every other member is
// left uninitialised until Init.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Interior.cpp declares its own minimal
//   InteriorManager_c/FurnitureManager_c and reaches fields
//   by offset; this header supersedes the manager half.
// - tests/collision_stubs.cpp weak-stubs ReturnInteriorToPool,
//   FindStealableObjectId and HasInteriorHadStealDataSetup;
//   the strong definitions here win at link time.
// - C2dEffect/CBaseModelInfo/CModelInfo/CAnimManager/CWorld/
//   CGame/CTimer/CTaskManager/FurnitureManager_c are declared
//   minimally in the .cpp (their own batches own the layouts).

class C2dEffect;

// InteriorEffectInfo_t (InteriorManager.h:62, DWARF size 0x78).
struct InteriorEffectInfo_t {
    CEntity* pEntity;        // 0x00
    int32 numEffects;        // 0x08
    // 0x0C..0x0F padding
    C2dEffect* pEffects[8];  // 0x10
    int32 effectIds[8];      // 0x50
    float distSq;            // 0x70
    uint8 culled;            // 0x74, bool8
    // 0x75..0x77 tail padding
};

// StealableInfo_t (InteriorManager.h:73, DWARF size 0x20).
struct StealableInfo_t {
    CEntity* pEntity;   // 0x00
    int32 modelIndex;   // 0x08
    int32 interiorId;   // 0x0C
    CVector pos;        // 0x10
    uint8 isStolen;     // 0x1C, bool8
    // 0x1D..0x1F tail padding
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(InteriorEffectInfo_t, 0x78);
VALIDATE_OFFSET(InteriorEffectInfo_t, pEntity, 0x0);
VALIDATE_OFFSET(InteriorEffectInfo_t, numEffects, 0x8);
VALIDATE_OFFSET(InteriorEffectInfo_t, pEffects, 0x10);
VALIDATE_OFFSET(InteriorEffectInfo_t, effectIds, 0x50);
VALIDATE_OFFSET(InteriorEffectInfo_t, distSq, 0x70);
VALIDATE_OFFSET(InteriorEffectInfo_t, culled, 0x74);
VALIDATE_SIZE(StealableInfo_t, 0x20);
VALIDATE_OFFSET(StealableInfo_t, pEntity, 0x0);
VALIDATE_OFFSET(StealableInfo_t, modelIndex, 0x8);
VALIDATE_OFFSET(StealableInfo_t, interiorId, 0xC);
VALIDATE_OFFSET(StealableInfo_t, pos, 0x10);
VALIDATE_OFFSET(StealableInfo_t, isStolen, 0x1C);

class InteriorManager_c {
public:
    Interior_c m_interiors[8];            // 0x0000
    List_c m_interiorPool;                // 0x4200
    InteriorGroup_c m_interiorGroups[8];  // 0x4218
    List_c m_interiorGroupList;           // 0x4DD8
    List_c m_interiorGroupPool;           // 0x4DF0
    int32 m_numStealInfosIds;             // 0x4E08
    int32 m_stealInfoSetupIds[64];        // 0x4E0C
    int32 m_numStealableObjects;          // 0x4F0C
    StealableInfo_t m_stealableInfos[32]; // 0x4F10
    uint8 m_pedsAlive[16];                // 0x5310, bool8
    CEntryExit* m_pEntryExit;             // 0x5320
    CRect m_entryExitRect;                // 0x5328
    uint8 m_freeze;                       // 0x5338, bool8
    uint8 m_active;                       // 0x5339, bool8
    uint8 m_activePeds;                   // 0x533A, bool8
    // 0x533B padding
    int32 m_timeLastPickupsGenerated;     // 0x533C

    InteriorManager_c();  // C2 only, 0x534CF0 (see header note)
    ~InteriorManager_c(); // D2 only, 0x534DF4

    uint8 Init();   // 0x561D00, bool8, always returns 1
    void Exit();    // 0x5338C0
    bool Update();  // 0x53392C, true if a group was created

    void Freeze(uint8 freeze);           // 0x53422C
    void Activate(uint8 active);         // 0x534238
    void ActivatePeds(uint8 active);     // 0x534244
    uint8 GetBoundingBox(CEntity* entity,
                         CVector* corners); // 0x534250, bool8
    uint8 AreAnimsLoaded(int32 groupType);  // 0x534388, bool8
    void SetEntryExitPtr(CEntryExit* entryExit); // 0x5343CC
    InteriorGroup_c* GetPedsInteriorGroup(CPed* ped); // 0x534464
    Interior_c* GetPedsInterior(CPed* ped);           // 0x534624
    Interior_c* GetVectorsInterior(CVector* pos);     // 0x534834
    uint8 IsGroupActive(int32 groupType);             // 0x5344A4
    uint8 HasInteriorHadStealDataSetup(
        Interior_c* interior);                        // 0x5344D8
    int32 FindStealableObjectId(int32 interiorId,
                                int32 modelIndex,
                                CVector pos);         // 0x534528
    int32 FindStealableObjectId(CEntity* entity);     // 0x53459C
    void SetStealableObjectStolen(CEntity* entity,
                                  uint8 stolen);      // 0x5345E0
    Interior_c* GetInteriorFromPool();                // 0x534220
    void ReturnInteriorToPool(Interior_c* interior);  // 0x534CE4
    int32 GetVisibleEffects(InteriorEffectInfo_t* infos,
                            int32 maxInfos);          // 0x533C84
    uint8 IsInteriorEffectVisible(C2dEffect* effect,
                                  CEntity* entity);   // 0x5349B4
    void AddSameGroupEffectInfos(InteriorEffectInfo_t* info,
                                 int32 unused);       // 0x534C2C
    void PruneVisibleEffects(InteriorEffectInfo_t* infos,
                             int32 numInfos, int32 maxEffects,
                             float maxDist);          // 0x533F48
};

VALIDATE_SIZE(InteriorManager_c, 0x5340);
VALIDATE_OFFSET(InteriorManager_c, m_interiors, 0x0);
VALIDATE_OFFSET(InteriorManager_c, m_interiorPool, 0x4200);
VALIDATE_OFFSET(InteriorManager_c, m_interiorGroups, 0x4218);
VALIDATE_OFFSET(InteriorManager_c, m_interiorGroupList, 0x4DD8);
VALIDATE_OFFSET(InteriorManager_c, m_interiorGroupPool, 0x4DF0);
VALIDATE_OFFSET(InteriorManager_c, m_numStealInfosIds, 0x4E08);
VALIDATE_OFFSET(InteriorManager_c, m_stealInfoSetupIds, 0x4E0C);
VALIDATE_OFFSET(InteriorManager_c, m_numStealableObjects, 0x4F0C);
VALIDATE_OFFSET(InteriorManager_c, m_stealableInfos, 0x4F10);
VALIDATE_OFFSET(InteriorManager_c, m_pedsAlive, 0x5310);
VALIDATE_OFFSET(InteriorManager_c, m_pEntryExit, 0x5320);
VALIDATE_OFFSET(InteriorManager_c, m_entryExitRect, 0x5328);
VALIDATE_OFFSET(InteriorManager_c, m_freeze, 0x5338);
VALIDATE_OFFSET(InteriorManager_c, m_active, 0x5339);
VALIDATE_OFFSET(InteriorManager_c, m_activePeds, 0x533A);
VALIDATE_OFFSET(InteriorManager_c, m_timeLastPickupsGenerated,
                0x533C);
#pragma GCC diagnostic pop

extern InteriorManager_c g_interiorMan; // 0xC2C588, not defined here
