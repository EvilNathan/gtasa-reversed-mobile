#pragma once

#include <cstddef>

#include "../Core/Range.h" // CVector2D (DWARF Maths/Vector2D.h:15)
#include "ColModel.h"

// CColStore + CTempColModels + CCollisionPlugin — originals in
// Collision/ColStore.cpp, Collision/TempColModels.cpp and
// Collision/CollisionPlugin.cpp (CTempColModels::Initialise lives in
// Core/Init_overlay.cpp in this build). Layouts are DWARF
// byte_size/member offsets from the locked target build; bodies are
// reimplemented in ColStore.cpp from the arm64 disassembly.
// Status: reversed, NOT yet verified on device (see ledger).
//
// All three classes are static-only (DWARF byte_size 0x1, no data
// members): ColStore.h:35, TempColModels.h:11, CollisionPlugin.h:11.

// CRect (Maths/Rect.h:12, size 0x10). Only the layout is pinned here;
// its methods are a separate ledger class, not implemented in this
// batch. Note the field order: top is the larger y, bottom the
// smaller (TERAMATI in the SetIf*Required comparisons).
class CRect {
public:
    float left;    // 0x00
    float top;     // 0x04
    float right;   // 0x08
    float bottom;  // 0x0C
};

VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// ColDef (ColStore.h:31, anonymous struct typedef, size 0x2C).
struct ColDef {
    CRect bb;             // 0x00
    char name[18];        // 0x10
    int16 firstModel;     // 0x22
    int16 lastModel;      // 0x24
    int16 refCount;       // 0x26
    bool loaded;          // 0x28
    bool required;        // 0x29
    bool inMemoryAlways;  // 0x2A
    bool interior;        // 0x2B
};

VALIDATE_SIZE(ColDef, 0x2C);
VALIDATE_OFFSET(ColDef, bb, 0x0);
VALIDATE_OFFSET(ColDef, name, 0x10);
VALIDATE_OFFSET(ColDef, firstModel, 0x22);
VALIDATE_OFFSET(ColDef, lastModel, 0x24);
VALIDATE_OFFSET(ColDef, refCount, 0x26);
VALIDATE_OFFSET(ColDef, loaded, 0x28);
VALIDATE_OFFSET(ColDef, required, 0x29);
VALIDATE_OFFSET(ColDef, inMemoryAlways, 0x2A);
VALIDATE_OFFSET(ColDef, interior, 0x2B);

// CPool<ColDef, ColDef> (Core/Pools.h in DWARF); only the fields the
// inlined pool operations in ColStore.cpp touch are pinned
// (TERAMATI): objects, flag bytes (bit 7 = free, low 7 bits =
// generation counter), pool size, scan start index, owns-allocations
// flag (names INFERENSI, same convention as CColModelPool).
struct CColPool {
    ColDef* m_pObjects;         // 0x00
    int8* m_byteMap;            // 0x08
    int32 m_nSize;              // 0x10
    int32 m_nFirstFree;         // 0x14
    bool m_bOwnsAllocations;    // 0x18
};

VALIDATE_OFFSET(CColPool, m_pObjects, 0x0);
VALIDATE_OFFSET(CColPool, m_byteMap, 0x8);
VALIDATE_OFFSET(CColPool, m_nSize, 0x10);
VALIDATE_OFFSET(CColPool, m_nFirstFree, 0x14);
VALIDATE_OFFSET(CColPool, m_bOwnsAllocations, 0x18);

// CQuadTreeNode (Core/QuadTree.h:14, size 0x40). Layout + the
// methods ColStore calls; bodies are a separate ledger class.
//   ctor(CRect const&, int)  _ZN13CQuadTreeNodeC1ERK5CRecti @ 0x4F2C68
//   dtor                     _ZN13CQuadTreeNodeD1Ev        @ 0x4F2C88
//   operator new             _ZN13CQuadTreeNodenwEm        @ 0x4F2BAC
//   operator delete          _ZN13CQuadTreeNodedlEPv       @ 0x4F2C2C
//   AddItem(void*, CRect const&)
//                            _ZN13CQuadTreeNode7AddItemEPvRK5CRect @ 0x4F3430
//   DeleteItem(void*)        _ZN13CQuadTreeNode10DeleteItemEPv     @ 0x4F36B0
//   ForAllMatching(CVector2D const&, void (*)(CVector2D const&, void*))
//     _ZN13CQuadTreeNode14ForAllMatchingERK9CVector2DPFvS2_PvE @ 0x4F32F0
class CQuadTreeNode {
public:
    CRect m_rect;                    // 0x00
    void* m_DataItems;               // 0x10 (CPtrListSingleLink, opaque)
    CQuadTreeNode* mp_Children[4];   // 0x18
    int32 m_Depth;                   // 0x38 (DWARF Int32)
    int32 m_pad;                     // 0x3C

    CQuadTreeNode(const CRect& rect, int32 depth);
    ~CQuadTreeNode();
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    void AddItem(void* item, const CRect& rect);
    void DeleteItem(void* item);
    void ForAllMatching(const CVector2D& point,
                        void (*callback)(const CVector2D&, void*));
};

VALIDATE_SIZE(CQuadTreeNode, 0x40);
VALIDATE_OFFSET(CQuadTreeNode, m_rect, 0x0);
VALIDATE_OFFSET(CQuadTreeNode, m_DataItems, 0x10);
VALIDATE_OFFSET(CQuadTreeNode, mp_Children, 0x18);
VALIDATE_OFFSET(CQuadTreeNode, m_Depth, 0x38);

// CBaseModelInfo / CClumpModelInfo: only the two fields ColStore and
// the collision plugin touch are pinned (TERAMATI offsets; names
// INFERENSI). The full classes are separate ledger classes.
//   SetColModel(CColModel*, bool)
//     _ZN14CBaseModelInfo11SetColModelEP9CColModelb @ 0x45B550
class CBaseModelInfo {
public:
    uint8 m_pad00[0x2C];
    uint16 m_flags;          // 0x2C (plugin sets bit 0x800; ColStore
                             // tests byte 0x2C bit 7 before unloading)
    uint8 m_pad2E[2];
    CColModel* m_pColModel;  // 0x30

    void SetColModel(CColModel* colModel, bool deleteOld);
};

VALIDATE_OFFSET(CBaseModelInfo, m_flags, 0x2C);
VALIDATE_OFFSET(CBaseModelInfo, m_pColModel, 0x30);

class CClumpModelInfo : public CBaseModelInfo {};

// CColStore (ColStore.h:35). All 22 ledger symbols reimplemented in
// ColStore.cpp. GetSize/IsValidSlot/GetColName/GetFirstModel/
// GetLastModel (ColStore.h:41-55) have no symbol (inlined in the
// original); the inline bodies below are INFERENSI from the DWARF
// declarations and the inlined pool access pattern (TERAMATI).
class CColStore {
public:
    static CColPool* ms_pColPool;      // 0x976090
    static CQuadTreeNode* ms_pQuadTree;  // 0x9760A0
    static bool m_onlyBB;              // 0x976098; never touched by
                                       // any function in this batch

    static void Initialise();  // 0x3A50C8
    static void Shutdown();    // 0x3A544C

    static int32 GetSize() { return ms_pColPool->m_nSize; }
    // Allocates a pool slot (255 max). Quirks TERAMATI: the name is
    // NOT copied into ColDef::name, and a full pool dereferences
    // the null slot instead of failing cleanly.
    static int32 AddColSlot(const char* name);  // 0x3A51C4
    static void RemoveColSlot(int32 slot);      // 0x3A552C
    static bool IsValidSlot(int32 slot) {
        return !(ms_pColPool->m_byteMap[slot] & 0x80);
    }
    static const char* GetColName(int32 slot) {
        return IsValidSlot(slot) ? ms_pColPool->m_pObjects[slot].name
                                 : nullptr;
    }
    // Always returns -1 in this build (TERAMATI 0x3A5734: the whole
    // body is `mov w0, #-1; ret`).
    static int32 FindColSlot(const char* name);  // 0x3A5734
    static void AddRef(int32 slot);              // 0x3A5824
    static void RemoveRef(int32 slot);           // 0x3A5850
    static void LoadCol(int32 slot, const char* name);        // 0x3A573C
    static bool LoadCol(int32 slot, uint8* buffer, int32 size);  // 0x3A579C
    static void RemoveCol(int32 slot);           // 0x3A5688
    static void IncludeModelIndex(int32 slot, int32 modelIndex);  // 0x3A58B0
    static int32 GetFirstModel(int32 slot) {
        return IsValidSlot(slot) ? ms_pColPool->m_pObjects[slot].firstModel
                                 : 0;
    }
    static int32 GetLastModel(int32 slot) {
        return IsValidSlot(slot) ? ms_pColPool->m_pObjects[slot].lastModel
                                 : 0;
    }
    static CRect& GetBoundingBox(int32 slot);  // 0x3A587C

    static void SetCollisionRequired(const CVector& posn,
                                     int32 area);  // 0x3A5A54
    static void LoadCollision(CVector posn, bool arg2);  // 0x3A5AFC
    static void EnsureCollisionIsInMemory(const CVector& posn);  // 0x3A5EA4
    static void AddCollisionNeededAtPosn(const CVector& posn);   // 0x3A5904
    static void RequestCollision(const CVector& posn, int32 area);  // 0x3A60E0
    static bool HasCollisionLoaded(const CVector& posn, int32 area);  // 0x3A625C
    static void LoadAllBoundingBoxes();       // 0x3A6480
    static void BoundingBoxesPostProcess();   // 0x3A6570
    static void RemoveAllCollision();         // 0x3A6408
    static void LoadAllCollision();           // 0x3A6504
};

VALIDATE_SIZE(CColStore, 0x1);

// Free functions from ColStore.cpp (quad-tree callbacks). The void*
// is the ColDef*; required is set when the point lies in the slot's
// bounding box (full, interior-only, or shrunk by 80 units).
void SetIfCollisionIsRequired(const CVector2D& point, void* data);        // 0x3A592C
void SetIfInteriorCollisionIsRequired(const CVector2D& point, void* data);  // 0x3A5988
void SetIfCollisionIsRequiredReducedBB(const CVector2D& point, void* data);  // 0x3A59D4

// CTempColModels (TempColModels.h:11). Both ledger symbols
// reimplemented in ColStore.cpp; the statics are defined there too.
class CTempColModels {
public:
    static CColModel ms_colModelBBox;       // 0x9760C8
    static CColModel ms_colModelCutObj[20];  // 0x976100
    static CColModel ms_colModelPed1;       // 0x976560
    static CColModel ms_colModelPed2;       // 0x976598
    static CColModel ms_colModelDoor1;      // 0x9765D0
    static CColModel ms_colModelBumper1;    // 0x976608
    static CColModel ms_colModelPanel1;     // 0x976640
    static CColModel ms_colModelBonnet1;    // 0x976678
    static CColModel ms_colModelBoot1;      // 0x9766B0
    static CColModel ms_colModelWheel1;     // 0x9766E8
    static CColModel ms_colModelBodyPart1;  // 0x976720
    static CColModel ms_colModelBodyPart2;  // 0x976758
    static CColModel ms_colModelWeapon;     // 0x976790

    static void Initialise();  // 0x55C464 (Init_overlay.cpp)
    static void Shutdown();    // 0x3A67A4
};

VALIDATE_SIZE(CTempColModels, 0x1);

// CCollisionPlugin (CollisionPlugin.h:11). Both ledger symbols plus
// the six free functions from CollisionPlugin.cpp reimplemented in
// ColStore.cpp.
class CCollisionPlugin {
public:
    static bool PluginAttach();  // 0x3A3C38
    static void SetModelInfo(CClumpModelInfo* modelInfo);  // 0x3A3DB4
};

VALIDATE_SIZE(CCollisionPlugin, 0x1);

class RwStream;

// The constructor/copy/destructor are bare `ret` in the original
// (TERAMATI): x0 passes through unchanged, so they return the object.
void* ClumpCollisionConstructor(void* object, int32 offset, int32 size);  // 0x3A3C2C
void* ClumpCollisionCopyConstructor(void* dst, const void* src,
                                    int32 offset, int32 size);  // 0x3A3C30
void* ClumpCollisionDestructor(void* object, int32 offset, int32 size);  // 0x3A3C34
