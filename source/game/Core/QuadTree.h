#pragma once

#include <cstddef>

#include "../../core/Types.h"
#include "Pools.h" // CPool<T, U> (Templates/Pool.h:17, size 0x20)
#include "Range.h" // CVector2D (Maths/Vector2D.h:15, size 0x8)

// CQuadTreeNode — original in Core/QuadTree.cpp (DWARF decl
// Core/QuadTree.h:14, size 0x40). All 18 ledger symbols (16 unique
// functions; ctor/dtor C1/C2 and D1/D2 aliases counted separately)
// reimplemented in QuadTree.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11) at
// 0x4F2AF8..0x4F3918. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. No vtable (TERAMATI:
// no virtuals in DWARF, ctor stores no vptr).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/ColStore.h and Buildings/IplStore.h each define
//   their own partial CQuadTreeNode (same layout, subset of
//   methods) plus their own CRect; Core/Entity.h defines CRect
//   and Core/World.h defines CPtrNode/CPtrListSingleLink. The
//   minimal copies below cannot be included together with those
//   headers; this header is the full class and should replace
//   the partial copies.

// CRect (Maths/Rect.h:12, size 0x10, DWARF). top is the maximum
// y, bottom the minimum y (TERAMATI from the sector math in
// QuadTree.cpp). Only the layout is pinned here; CRect's own
// methods are a separate ledger class.
class CRect {
public:
    float left;   // 0x00
    float top;    // 0x04
    float right;  // 0x08
    float bottom; // 0x0C

    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};

VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CPtrNodeSingleLink (Core/PtrList.h:35, size 0x10, DWARF).
// operator new 0x4F27F0 / operator delete 0x4F2870 are external
// (PtrList.cpp, not yet reversed); QuadTree.cpp reaches them by
// asm label. Only the layout is needed here.
class CPtrNodeSingleLink {
public:
    void* m_pVoid;              // 0x00
    CPtrNodeSingleLink* m_pNext; // 0x08
};

VALIDATE_SIZE(CPtrNodeSingleLink, 0x10);
VALIDATE_OFFSET(CPtrNodeSingleLink, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNodeSingleLink, m_pNext, 0x8);

// CPtrListSingleLink (Core/PtrList.h:86, size 0x08, DWARF).
// Flush 0x4F2978 is external (not yet reversed); QuadTree.cpp
// reaches it by asm label.
class CPtrListSingleLink {
public:
    CPtrNodeSingleLink* m_pHead = nullptr; // 0x00

    void Flush(); // 0x4F2978, external
};

VALIDATE_SIZE(CPtrListSingleLink, 0x8);
VALIDATE_OFFSET(CPtrListSingleLink, m_pHead, 0x0);

class CQuadTreeNode {
public:
    // Anonymous enum (QuadTree.h:17, DWARF). TOP is the high-y
    // half (y >= midY), LEFT the low-x half (x < midX).
    enum {
        TOP_LEFT = 0,
        TOP_RIGHT = 1,
        BOTTOM_LEFT = 2,
        BOTTOM_RIGHT = 3,
        NUM_CHILDREN = 4,
    };

    CRect m_rect;                    // 0x00
    CPtrListSingleLink m_DataItems;  // 0x10
    CQuadTreeNode* mp_Children[4];   // 0x18
    int32 m_Depth;                   // 0x38 (DWARF Int32)
    int32 m_pad;                     // 0x3C, never written by the
                                     // ctor (TERAMATI 0x4F2C68)

    CQuadTreeNode(const CRect& rect, int32 depth); // 0x4F2C68
    ~CQuadTreeNode();                              // 0x4F2C88

    // Pool allocation (400 slots, see InitPool). The size
    // argument is ignored (TERAMATI 0x4F2BAC).
    static void* operator new(std::size_t size) noexcept; // 0x4F2BAC,
    // returns null when the pool is full (TERAMATI)
    static void operator delete(void* ptr);        // 0x4F2C2C

    // Items are stored only in depth-0 leaves; an item whose
    // rect overlaps several sectors is duplicated into each
    // (TERAMATI 0x4F3430). At depth != 0 an item matching no
    // sector is dropped silently.
    void AddItem(void* item, const CRect& rect);   // 0x4F3430
    // Removes at most one copy per node, but visits every node
    // in the tree even after a removal (TERAMATI 0x4F36B0).
    void DeleteItem(void* item);                   // 0x4F36B0
    // Like DeleteItem(void*) but only descends into sectors
    // overlapping rect. Quirk: no null check on the child, so
    // an overlapping sector with no child dereferences null
    // (TERAMATI 0x4F3790).
    void DeleteItem(void* item, const CRect& rect); // 0x4F3790

    // Copies item pointers into out by prepending, so each
    // node's items come out in reverse list order.
    void GetAll(CPtrListSingleLink& out);          // 0x4F2DC8
    void GetAllMatching(const CRect& rect,
                        CPtrListSingleLink& out);  // 0x4F2E68
    void GetAllMatching(const CVector2D& point,
                        CPtrListSingleLink& out);  // 0x4F30A0

    // The callback receives the query rect/point itself (not
    // an item rect) plus each matching item (TERAMATI
    // 0x4F31B8/0x4F32F0).
    void ForAllMatching(const CRect& rect,
                        void (*callback)(const CRect&, void*)); // 0x4F31B8
    void ForAllMatching(const CVector2D& point,
                        void (*callback)(const CVector2D&, void*)); // 0x4F32F0

    static void InitPool(); // 0x4F2AF8, idempotent

protected:
    // Sector rect (the child's quadrant of m_rect) overlaps
    // rect? False at depth 0. A sector outside 0..3 tests the
    // whole m_rect (TERAMATI 0x4F2FB0).
    bool InSector(const CRect& rect, int32 sector); // 0x4F2FB0
    // The single sector fully containing rect, or -1 at depth
    // 0 / when rect straddles or touches a midline.
    int32 FindSector(const CRect& rect);            // 0x4F3398
    int32 FindSector(const CVector2D& point);       // 0x4F3160

    // 0xBC3D10 (TERAMATI, nm). Protected in DWARF
    // (QuadTree.h:53).
    static CPool<CQuadTreeNode, CQuadTreeNode>* ms_pQuadTreeNodePool;
};

VALIDATE_SIZE(CQuadTreeNode, 0x40);
VALIDATE_OFFSET(CQuadTreeNode, m_rect, 0x0);
VALIDATE_OFFSET(CQuadTreeNode, m_DataItems, 0x10);
VALIDATE_OFFSET(CQuadTreeNode, mp_Children, 0x18);
VALIDATE_OFFSET(CQuadTreeNode, m_Depth, 0x38);
