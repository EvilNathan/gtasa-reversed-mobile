#pragma once

#include <cstddef>

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D
#include "../Core/Vector.h"

// CIplStore + IplDef — original in Buildings/IplStore.cpp /
// IplStore.h:49 (DWARF), with Save/Load in
// SaveLoad/savegame_overlay.cpp. All 32 ledger CIplStore symbols
// are reimplemented in IplStore.cpp from the arm64 disassembly of
// the locked target build (0x33ADC8..0x33D350, 0x580CEC,
// 0x580D98), plus the three free quad-tree callbacks from the same
// TU (0x33C798/0x33C84C/0x33C8B8). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CIplStore is static-only (DWARF byte_size 0x1). IPL streaming
// model ids are slot + 25255 (TERAMATI at every Request/Remove
// call site); the pool holds 256 slots, slot 0 is "generic".
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/ColAccel.h defines its own CRect/IplDef/ColDef and
//   Collision/ColStore.h its own CRect/CQuadTreeNode; the copies
//   below are the same DWARF layouts and cannot be included
//   together with those headers. Core/Entity.h also defines
//   CRect. Dedupe into Maths/Rect.h + this header eventually.
// - Core/World.cpp, Buildings/Building.cpp and
//   Animation/CutsceneMgr.cpp declare placeholder CIplStore
//   subsets / asm-labelled ms_pPool; Core/Streaming.cpp and
//   Core/FileLoader.cpp reach CIplStore through asm aliases.
//   Note FileLoader.cpp's aliases for GetNewIplEntityIndexArray /
//   GetIplEntityIndexArray spell the name lengths 24/21 instead
//   of the real 25/22, so they do not bind to these symbols.
// - tests/collision_stubs.cpp weak-stubs several CIplStore
//   methods and ms_pPool; the strong definitions here win.

class CEntity;

// CRect (Maths/Rect.h:12, size 0x10, DWARF). top is the larger y,
// bottom the smaller. Default ctor values TERAMATI (AddIplSlot
// stores exactly these).
class CRect {
public:
    float left;    // 0x00
    float top;     // 0x04
    float right;   // 0x08
    float bottom;  // 0x0C

    CRect() : left(1000000.0f), top(-1000000.0f),
              right(-1000000.0f), bottom(1000000.0f) {}
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};

VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// IplDef (IplStore.h:21, size 0x34, DWARF). No user ctor; the
// artificial ctor runs CRect's only.
struct IplDef {
    CRect bb;                 // 0x00
    char name[18];            // 0x10
    int16 firstBuilding;      // 0x22
    int16 lastBuilding;       // 0x24
    int16 firstDummy;         // 0x26
    int16 lastDummy;          // 0x28
    int16 staticIplIndex;     // 0x2A
    bool interior;            // 0x2C
    bool loaded;              // 0x2D
    bool required;            // 0x2E
    bool ignore;              // 0x2F
    bool ignoreWhenDeleted;   // 0x30
    bool largeIpl;            // 0x31
    // 0x32..0x33 tail padding
};

VALIDATE_SIZE(IplDef, 0x34);
VALIDATE_OFFSET(IplDef, bb, 0x0);
VALIDATE_OFFSET(IplDef, name, 0x10);
VALIDATE_OFFSET(IplDef, firstBuilding, 0x22);
VALIDATE_OFFSET(IplDef, lastBuilding, 0x24);
VALIDATE_OFFSET(IplDef, firstDummy, 0x26);
VALIDATE_OFFSET(IplDef, lastDummy, 0x28);
VALIDATE_OFFSET(IplDef, staticIplIndex, 0x2A);
VALIDATE_OFFSET(IplDef, interior, 0x2C);
VALIDATE_OFFSET(IplDef, loaded, 0x2D);
VALIDATE_OFFSET(IplDef, required, 0x2E);
VALIDATE_OFFSET(IplDef, ignore, 0x2F);
VALIDATE_OFFSET(IplDef, ignoreWhenDeleted, 0x30);
VALIDATE_OFFSET(IplDef, largeIpl, 0x31);

// CPool<IplDef, IplDef> (Core/Pools.h in DWARF); only the fields
// the inlined pool operations touch are pinned (TERAMATI; names
// INFERENSI, same convention as CColPool in ColStore.h). Flag
// bytes: bit 7 = free, low 7 bits = generation counter.
struct CIplPool {
    IplDef* m_pObjects;         // 0x00
    int8* m_byteMap;            // 0x08
    int32 m_nSize;              // 0x10
    int32 m_nFirstFree;         // 0x14
    bool m_bOwnsAllocations;    // 0x18
};

VALIDATE_OFFSET(CIplPool, m_pObjects, 0x0);
VALIDATE_OFFSET(CIplPool, m_byteMap, 0x8);
VALIDATE_OFFSET(CIplPool, m_nSize, 0x10);
VALIDATE_OFFSET(CIplPool, m_nFirstFree, 0x14);
VALIDATE_OFFSET(CIplPool, m_bOwnsAllocations, 0x18);

// CQuadTreeNode (Core/QuadTree.h:14, size 0x40, DWARF). Layout +
// the methods CIplStore calls; bodies are a separate ledger
// class (unmapped). Same layout as the copy in ColStore.h.
class CQuadTreeNode {
public:
    CRect m_rect;                    // 0x00
    void* m_DataItems;               // 0x10 (CPtrListSingleLink, opaque)
    CQuadTreeNode* mp_Children[4];   // 0x18
    int32 m_Depth;                   // 0x38
    int32 m_pad;                     // 0x3C

    CQuadTreeNode(const CRect& rect, int32 depth);  // 0x4F2C68
    ~CQuadTreeNode();                               // 0x4F2C88
    static void* operator new(std::size_t size);    // 0x4F2BAC
    static void operator delete(void* ptr);         // 0x4F2C2C
    void AddItem(void* item, const CRect& rect);    // 0x4F3430
    void DeleteItem(void* item);                    // 0x4F36B0
    void ForAllMatching(const CVector2D& point,
                        void (*callback)(const CVector2D&,
                                         void*));   // 0x4F32F0
};

VALIDATE_SIZE(CQuadTreeNode, 0x40);
VALIDATE_OFFSET(CQuadTreeNode, m_rect, 0x0);
VALIDATE_OFFSET(CQuadTreeNode, m_DataItems, 0x10);
VALIDATE_OFFSET(CQuadTreeNode, mp_Children, 0x18);
VALIDATE_OFFSET(CQuadTreeNode, m_Depth, 0x38);

class CIplStore {
public:
    static CIplPool* ms_pPool;           // 0x8BE3A8
    static bool m_onlyBB;                // 0x8BE3B0; never read or
                                         // written by any of the
                                         // 32 functions (TERAMATI)
    static CQuadTreeNode* ms_pQuadTree;  // 0x8BE3B8

    static void Initialise();                    // 0x33ADC8
    // Name is strcpy'd into the 18-byte field, unbounded
    // (TERAMATI quirk); a full pool dereferences the null slot.
    // New slots start with ignore=true (TERAMATI).
    static int32 AddIplSlot(const char* name);   // 0x33AED8
    static void Shutdown();                      // 0x33AFC8
    static void RemoveAllIpls();                 // 0x33B1CC
    static void RemoveIplSlot(int32 slot);       // 0x33B244
    static void RemoveIpl(int32 slot);           // 0x33B320
    // Free slot returns address 0x10, not nullptr (TERAMATI).
    static const char* GetIplName(int32 slot);   // 0x33B504
    static void SetIsInterior(int32 slot, bool interior);  // 0x33B540
    static int32 FindIplSlot(const char* name);  // 0x33B568
    static bool LoadIpl(int32 slot, uint8* buffer,
                        int32 size);             // 0x33B5F4
    static bool LoadIplBoundingBox(int32 slot, uint8* buffer,
                                   int32 size);  // 0x33BB34
    static CEntity** GetIplEntityIndexArray(int32 index);  // 0x33C024
    static void IncludeEntity(int32 slot,
                              CEntity* entity);  // 0x33C034
    // Free slot returns a reference to address 0 (TERAMATI).
    static CRect& GetBoundingBox(int32 slot);    // 0x33C10C
    static void AddIplsNeededAtPosn(const CVector& posn);  // 0x33C140
    static void ClearIplsNeededAtPosn();         // 0x33C168
    static void EnableDynamicStreaming(int32 slot,
                                       bool enable);  // 0x33C174
    static int32 FindRelatedIplSlot(const char* name);  // 0x33C1A0
    static int32 SetupRelatedIpls(const char* name, int32 index,
                                  CEntity** entities);  // 0x33C328
    static void RemoveRelatedIpls(int32 index);  // 0x33C700
    static void SetIplsRequired(const CVector& posn,
                                int32 area);     // 0x33C938
    static void LoadIpls(CVector posn, bool arg2);  // 0x33CA20
    static void EnsureIplsAreInMemory(const CVector& posn);  // 0x33CD08
    static void RequestIpls(const CVector& posn,
                            int32 area);         // 0x33CEBC
    static bool HaveIplsLoaded(const CVector& posn,
                               int32 area);      // 0x33CFA8
    static void LoadAllRemainingIpls();          // 0x33D0DC
    static void RequestIplAndIgnore(int32 slot); // 0x33D20C
    static void RemoveIplAndIgnore(int32 slot);  // 0x33D26C
    static void RemoveIplWhenFarAway(int32 slot);  // 0x33D2C8
    static int32 GetNewIplEntityIndexArray(int32 count);  // 0x33D304
    static bool Save();                          // 0x580CEC
    static bool Load();                          // 0x580D98
};

VALIDATE_SIZE(CIplStore, 0x1);

// Free quad-tree callbacks from IplStore.cpp. The void* is the
// IplDef*; required is set when the point lies in the slot's
// bounding box (full for exterior, shrunk 140 for interior, or
// shrunk 160 with the interior flag matched against the current
// area). NaN points pass every comparison (TERAMATI branch
// senses), as in ColStore.
void SetIfIplIsRequired(const CVector2D& point, void* data);        // 0x33C798
void SetIfInteriorIplIsRequired(const CVector2D& point, void* data);  // 0x33C84C
void SetIfIplIsRequiredReducedBB(const CVector2D& point, void* data);  // 0x33C8B8
