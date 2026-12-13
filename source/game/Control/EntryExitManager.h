#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h"  // CVector2D
#include "../Core/Vector.h" // CVector

// CEntryExit + CEntryExitManager — original in
// Control/entryexits.cpp / entryexits.h (DWARF decl
// entryexits.h:61 / :120; manager byte_size 0x1, all-static).
// All 27 ledger CEntryExitManager symbols are reimplemented in
// EntryExitManager.cpp from the arm64 disassembly of the locked
// target build (0x3C9D1C..0x3CCDB0, Save 0x5815E0,
// Load 0x5817A4). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CRect below duplicates Collision/ColStore.h (and others);
//   CQuadTreeNode is only forward-declared here (layout lives in
//   ColStore.h, bodies are a separate unmapped ledger class).
// - Core/Entity.cpp, HUD/Radar.cpp, Core/FileLoader.cpp and
//   Core/GameLogic.cpp carry their own minimal
//   CEntryExit/CEntryExitManager declarations / asm labels for
//   AddOne, FindNearestEntryExit, DeleteOne, mp_poolEntryExits,
//   ms_entryExitStackPosn and ms_exitEnterState; the real
//   definitions here supersede them. FileLoader.cpp declares
//   mp_poolEntryExits as void* — DWARF type is CEntryExitPool*.
// - CEntryExit's own methods (TransitionStarted/Finished,
//   IsInArea, ...) are a separate unmapped ledger class; only
//   the three this manager calls are declared. Its statics
//   ms_spawnPoint/ms_pDoor/ms_bWarping are declared, not defined
//   here, so no duplicate definition appears when that class
//   lands (EntryExitManager.cpp reaches them by asm label).

class CEntity;
class CPed;
class CQuadTreeNode;
class CPtrList;
class CPtrListSingleLink;

// CRect (Maths/Rect.h:12, size 0x10, DWARF). Field order:
// top is the larger y, bottom the smaller (TERAMATI).
class CRect {
public:
    float left;   // 0x00
    float top;    // 0x04
    float right;  // 0x08
    float bottom; // 0x0C
};

VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CEntryExit (entryexits.h:61, size 0x40, DWARF). No vtable.
// Flag bits TERAMATI from the manager bodies; names for the low
// bits are INFERENSI: 0x0004 = wants linking to the same-title
// exit, 0x0400 = random open/shut hours, 0x1000 = burglary
// house, 0x4000 = enabled, 0x8000 = delete on restart.
class CEntryExit {
public:
    char cTitle[8];            // 0x00
    CRect rect;                // 0x08
    float pz;                  // 0x18
    float prot;                // 0x1C, radians (deg * pi / 180)
    float spawnx;              // 0x20
    float spawny;              // 0x24
    float spawnz;              // 0x28
    float spawnrot;            // 0x2C
    uint16 flags;              // 0x30
    uint8 areacode;            // 0x32
    uint8 extracol;            // 0x33
    uint8 openTime;            // 0x34
    uint8 shutTime;            // 0x35
    int8 NumRandomPedsToCreate; // 0x36
    // 0x37 padding
    CEntryExit* pLink;         // 0x38

    static CEntryExit* ms_spawnPoint; // 0x981F58, not defined here
    static CEntity* ms_pDoor;         // 0x981F60, not defined here
    static bool ms_bWarping;          // 0x981F68, not defined here

    // Bodies are the separate CEntryExit ledger class
    // (unmapped); declared so the manager can call them.
    bool IsInArea(const CVector& pos);        // 0x3CAED8
    bool TransitionStarted(CPed* ped);        // 0x3CB040
    bool TransitionFinished(CPed* ped);       // 0x3CA600
    void GetPositionRelativeToOutsideWorld(CVector& pos); // 0x3CC180
};

VALIDATE_SIZE(CEntryExit, 0x40);
VALIDATE_OFFSET(CEntryExit, cTitle, 0x0);
VALIDATE_OFFSET(CEntryExit, rect, 0x8);
VALIDATE_OFFSET(CEntryExit, pz, 0x18);
VALIDATE_OFFSET(CEntryExit, prot, 0x1C);
VALIDATE_OFFSET(CEntryExit, spawnx, 0x20);
VALIDATE_OFFSET(CEntryExit, spawny, 0x24);
VALIDATE_OFFSET(CEntryExit, spawnz, 0x28);
VALIDATE_OFFSET(CEntryExit, spawnrot, 0x2C);
VALIDATE_OFFSET(CEntryExit, flags, 0x30);
VALIDATE_OFFSET(CEntryExit, areacode, 0x32);
VALIDATE_OFFSET(CEntryExit, extracol, 0x33);
VALIDATE_OFFSET(CEntryExit, openTime, 0x34);
VALIDATE_OFFSET(CEntryExit, shutTime, 0x35);
VALIDATE_OFFSET(CEntryExit, NumRandomPedsToCreate, 0x36);
VALIDATE_OFFSET(CEntryExit, pLink, 0x38);

// CEntryExitPool = CPool<CEntryExit> (DWARF typedef; layout
// pool.h, size 0x20, TERAMATI in Init/Shutdown/AddOne): flag
// byte bit 7 = free, low 7 bits = generation counter. Pool
// capacity is 455 (0x1C7) in Init and hard-coded again in Save.
struct CEntryExitPool {
    CEntryExit* m_pObjects;   // 0x00
    int8* m_aFlags;           // 0x08
    int32 m_nSize;            // 0x10
    int32 m_nFreeIndex;       // 0x14, scan start, init -1
    bool m_bOwnsArrays;       // 0x18
    bool m_bDealWithNoMemory; // 0x19
    uint8 m_pad1A[6];         // 0x1A
};

VALIDATE_SIZE(CEntryExitPool, 0x20);
VALIDATE_OFFSET(CEntryExitPool, m_pObjects, 0x0);
VALIDATE_OFFSET(CEntryExitPool, m_aFlags, 0x8);
VALIDATE_OFFSET(CEntryExitPool, m_nSize, 0x10);
VALIDATE_OFFSET(CEntryExitPool, m_nFreeIndex, 0x14);
VALIDATE_OFFSET(CEntryExitPool, m_bOwnsArrays, 0x18);
VALIDATE_OFFSET(CEntryExitPool, m_bDealWithNoMemory, 0x19);

class CEntryExitManager {
public:
    static CQuadTreeNode* mp_QuadTree;        // 0x981F70
    static CEntryExit* mp_Active;             // 0x981F78
    static CEntryExitPool* mp_poolEntryExits; // 0x981F80
    static CEntity* ms_visibleEntityList[32]; // 0x981F88
    static int32 ms_numVisibleEntities;       // 0x982088
    static int32 ms_oldAreaCode;              // 0x98208C
    static int32 ms_exitEnterState;           // 0x982090
    static bool ms_bDisabled;                 // 0x982094
    static bool ms_bBurglaryHousesEnabled;    // 0x982095
    static CEntryExit* ms_entryExitStack[4];  // 0x982098
    static int32 ms_entryExitStackPosn;       // 0x9820B8
    // Declared in DWARF (entryexits.h:188) but with NO symbol in
    // the locked build and no reference in any of the 27 bodies
    // (TERAMATI); declared only, deliberately not defined.
    // BELUM TERBUKTI whether it was eliminated or aliased.
    static CEntryExit* mp_CurrentWarpEntryExit;

    static void Init();               // 0x3C9D1C
    static void Shutdown();           // 0x3C9E38
    static void ShutdownForRestart(); // 0x3C9F40
    static void DeleteOne(int32 index); // 0x3CA134
    static void EnableBurglaryHouses(bool enable); // 0x3CA1B4
    static void ResetAreaCodeForVisibleObjects();  // 0x3CA244
    static void Update();             // 0x3CA290
    static void SetEnabledByName(const char* name, bool enable); // 0x3CB434
    static void SetEntryExitFlag(const char* name, uint32 flag,
                                 bool set);       // 0x3CB4F8
    // No occupancy or bounds check (TERAMATI quirk).
    static void SetEnabled(int32 index, bool enable); // 0x3CB5C8
    // A free slot yields a null entry that is still dereferenced
    // (TERAMATI quirk, crashes like the original).
    static void SetEntryExitFlagWithIndex(int32 index, uint32 flag,
                                          bool set); // 0x3CB600
    // rectWidth/rectDepth size the rect around (x, y); the 7th
    // float is ignored, pz/spawnz are stored +1, rot is degrees
    // stored as prot radians (TERAMATI). Returns the pool index,
    // 0 when the pool is full (TERAMATI quirk).
    static int32 AddOne(float x, float y, float z, float rot,
                        float rectWidth, float rectDepth,
                        float ignored, float spawnX, float spawnY,
                        float spawnZ, float spawnRot, int32 areaCode,
                        int32 flags, int32 extraColour,
                        int32 openTime, int32 shutTime,
                        int32 numRandomPeds, const char* title); // 0x3CB650
    static void LinkEntryExit(CEntryExit* entryExit); // 0x3CBA48
    // Reverse scan; (flags & want) == want, (flags & reject) == 0
    // and title match, else -1 (TERAMATI).
    static int32 GetEntryExitIndex(const char* name, uint16 wantFlags,
                                   uint16 rejectFlags); // 0x3CBB44
    static void PostEntryExitsCreation(); // 0x3CBC14
    static void GotoEntryExit(CEntryExit* entryExit); // 0x3CBD4C
    static void GotoEntryExitVC(const char* name);    // 0x3CBE54
    // Both cycle forever when no linked flag-0x4 entry exists
    // (TERAMATI quirk).
    static void GotoNextEntryExit();     // 0x3CBF44
    static void GotoPreviousEntryExit(); // 0x3CBFD8
    static bool WeAreInInteriorTransition(); // 0x3CC064
    static void AddEntryExitToStack(CEntryExit* entryExit); // 0x3CC07C
    static void GetPositionRelativeToOutsideWorld(CVector& pos); // 0x3CC0E4
    static CEntity* FindNearestDoor(const CEntryExit& entryExit,
                                    float range); // 0x3CC1E8
    static void SetAreaCodeForVisibleObjects();   // 0x3CC3AC
    static int32 FindNearestEntryExit(const CVector2D& pos,
                                      float range,
                                      int32 areaCode); // 0x3CCDB0
    static bool Save(); // 0x5815E0
    static bool Load(); // 0x5817A4

    // Declared in DWARF (entryexits.h:128-172) but with NO symbol
    // in the locked build (inlined at call sites, TERAMATI);
    // declared only, deliberately not defined so no extra symbols
    // appear. BELUM TERBUKTI bodies.
    static void Render();
    static int32 GetEnterState();
    static CEntryExit* GetEntryExit(int32 index);
    static void DisableAllEntryExits(bool disable);
    static CEntryExit* GetActive();
    static void ClearEntryExitStack();
    static CEntryExitPool& GetEntryExitPool();
    static void FindNearestDoorSectorList(CPtrList& list,
                                          const CVector& pos,
                                          float* nearestDist,
                                          CEntity** nearest);
};

VALIDATE_SIZE(CEntryExitManager, 0x1);
