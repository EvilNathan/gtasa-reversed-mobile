#include "QuadTree.h"

#include <cstddef>
#include <new>

// CQuadTreeNode — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11):
//   InitPool 0x4F2AF8, operator new 0x4F2BAC,
//   operator delete 0x4F2C2C, ctor 0x4F2C68, dtor 0x4F2C88,
//   GetAll 0x4F2DC8, GetAllMatching(CRect) 0x4F2E68,
//   InSector 0x4F2FB0, GetAllMatching(CVector2D) 0x4F30A0,
//   FindSector(CVector2D) 0x4F3160,
//   ForAllMatching(CRect) 0x4F31B8,
//   ForAllMatching(CVector2D) 0x4F32F0,
//   FindSector(CRect) 0x4F3398, AddItem 0x4F3430,
//   DeleteItem(void*) 0x4F36B0,
//   DeleteItem(void*, CRect) 0x4F3790.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI. Quirks of
// the original are kept and noted where they occur.
//
// Externals not yet reversed, reached by their original
// mangled names (TERAMATI via PLT/GOT relocations):
//   CPtrNodeSingleLink::operator new    0x4F27F0 (PLT 0x227400)
//   CPtrNodeSingleLink::operator delete 0x4F2870 (PLT 0x2310B0)
//   CPtrListSingleLink::Flush           0x4F2978 (PLT 0x22F930)
extern void* ext_PtrNodeSingleLinkNew(std::size_t size)
    asm("_ZN18CPtrNodeSingleLinknwEm");
extern void ext_PtrNodeSingleLinkDelete(void* ptr)
    asm("_ZN18CPtrNodeSingleLinkdlEPv");
extern void ext_PtrListSingleLinkFlush(void* list)
    asm("_ZN18CPtrListSingleLink5FlushEv");

CPool<CQuadTreeNode, CQuadTreeNode>*
    CQuadTreeNode::ms_pQuadTreeNodePool = nullptr; // 0xBC3D10

namespace {

// The quadrant of rect for a sector; a sector outside 0..3
// leaves the rect unchanged (TERAMATI: the switch in InSector
// and its inlined copies falls through with the full rect).
// Midpoints are (a + b) * 0.5f, in that order.
CRect SectorRect(const CRect& rect, int32 sector) {
    CRect out = rect;
    const float midX = (rect.left + rect.right) * 0.5f;
    const float midY = (rect.top + rect.bottom) * 0.5f;
    switch (sector) {
    case CQuadTreeNode::TOP_LEFT:
        out.right = midX;
        out.bottom = midY;
        break;
    case CQuadTreeNode::TOP_RIGHT:
        out.left = midX;
        out.bottom = midY;
        break;
    case CQuadTreeNode::BOTTOM_LEFT:
        out.right = midX;
        out.top = midY;
        break;
    case CQuadTreeNode::BOTTOM_RIGHT:
        out.left = midX;
        out.top = midY;
        break;
    default:
        break;
    }
    return out;
}

// Overlap test as inlined into GetAllMatching / ForAllMatching
// / AddItem / DeleteItem(CRect): four "skip if separated"
// branches, so touching edges count as overlapping and a NaN
// in sectorRect.top or rect.bottom also counts as overlapping
// (the b.lt skip is not taken for NaN; TERAMATI). The
// out-of-line InSector below differs on that NaN edge.
bool SectorOverlaps(const CRect& sectorRect, const CRect& rect) {
    return !(sectorRect.left > rect.right) &&
           !(sectorRect.right < rect.left) &&
           !(sectorRect.bottom > rect.top) &&
           !(sectorRect.top < rect.bottom);
}

// Prepend item to list in a fresh pool node. If the node pool
// is exhausted the external operator new returns null and the
// original writes through it (TERAMATI); kept as-is.
void Prepend(CPtrListSingleLink& list, void* item) {
    auto* node = static_cast<CPtrNodeSingleLink*>(
        ext_PtrNodeSingleLinkNew(sizeof(CPtrNodeSingleLink)));
    node->m_pVoid = item;
    node->m_pNext = list.m_pHead;
    list.m_pHead = node;
}

void CopyItems(const CPtrListSingleLink& from, CPtrListSingleLink& out) {
    for (CPtrNodeSingleLink* node = from.m_pHead; node;
         node = node->m_pNext)
        Prepend(out, node->m_pVoid);
}

// Remove the first node holding item, if any. The original
// scans twice (membership test, then removal; INFERENSI:
// CPtrList::IsMemberOfList + Remove inlined); the observable
// result is the same single removal.
void RemoveFirst(CPtrListSingleLink& list, void* item) {
    CPtrNodeSingleLink* prev = nullptr;
    for (CPtrNodeSingleLink* node = list.m_pHead; node;
         node = node->m_pNext) {
        if (node->m_pVoid == item) {
            if (prev)
                prev->m_pNext = node->m_pNext;
            else
                list.m_pHead = node->m_pNext;
            ext_PtrNodeSingleLinkDelete(node);
            return;
        }
        prev = node;
    }
}

// Sector containing point, as inlined into the point versions
// of GetAllMatching / ForAllMatching: x < midX picks the left
// half (so a NaN x goes right, unlike FindSector(CVector2D)).
// A point exactly on midY is in the top half; exactly on midX
// in the right half.
int32 PointSector(const CRect& rect, const CVector2D& point) {
    const float midX = (rect.left + rect.right) * 0.5f;
    const float midY = (rect.bottom + rect.top) * 0.5f;
    if (point.x < midX)
        return point.y >= midY ? CQuadTreeNode::TOP_LEFT
                               : CQuadTreeNode::BOTTOM_LEFT;
    return point.y < midY ? CQuadTreeNode::BOTTOM_RIGHT
                          : CQuadTreeNode::TOP_RIGHT;
}

} // namespace

void CQuadTreeNode::InitPool() { // 0x4F2AF8
    if (ms_pQuadTreeNodePool)
        return;
    // CPool ctor inlined: raw allocation, 400 slots of 0x40,
    // every flag byte 0x80 (free, generation 0), owns arrays,
    // free index -1 (unlike the CPools pools, which start at
    // 0). m_bDealWithNoMemory (0x19) is never written and keeps
    // whatever operator new returned (quirk TERAMATI). The
    // global is assigned last.
    auto* pool = static_cast<CPool<CQuadTreeNode, CQuadTreeNode>*>(
        ::operator new(sizeof(CPool<CQuadTreeNode, CQuadTreeNode>)));
    pool->m_aStorage = static_cast<CQuadTreeNode*>(
        ::operator new[](400 * sizeof(CQuadTreeNode)));
    pool->m_aFlags =
        static_cast<uint8*>(::operator new[](400));
    pool->m_nSize = 400;
    pool->m_nFreeIndex = -1;
    pool->m_bOwnsArrays = true;
    for (int32 i = 0; i < 400; ++i)
        pool->m_aFlags[i] = 0x80;
    ms_pQuadTreeNodePool = pool;
}

void* CQuadTreeNode::operator new(std::size_t) noexcept { // 0x4F2BAC
    // Scan from m_nFreeIndex + 1, wrapping once; returns null
    // when every slot is occupied (leaving m_nFreeIndex at 0).
    // A freed slot is therefore not reused until the scan
    // wraps back to it. Allocation clears the free bit and
    // bumps the 7-bit generation. No null check on the pool:
    // allocating before InitPool dereferences null (TERAMATI).
    auto* pool = ms_pQuadTreeNodePool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        pool->m_nFreeIndex = index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        if (static_cast<int8>(pool->m_aFlags[index]) < 0) {
            pool->m_aFlags[index] &= 0x7F;
            const uint8 flag = pool->m_aFlags[index];
            pool->m_aFlags[index] =
                static_cast<uint8>((flag & 0x80) | ((flag + 1) & 0x7F));
            return &pool->m_aStorage[index];
        }
    }
}

void CQuadTreeNode::operator delete(void* ptr) { // 0x4F2C2C
    // No null or range check (TERAMATI): the slot index is
    // (ptr - storage) >> 6, its free bit is set (generation
    // untouched), and the free index rewinds to it if it was
    // further along.
    auto* pool = ms_pQuadTreeNodePool;
    const auto diff = static_cast<const char*>(ptr) -
                      reinterpret_cast<const char*>(pool->m_aStorage);
    const int32 index = static_cast<int32>(diff >> 6);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

CQuadTreeNode::CQuadTreeNode(const CRect& rect, int32 depth) // 0x4F2C68
    : m_rect(rect), mp_Children{}, m_Depth(depth) {
    // m_DataItems head and mp_Children are zeroed; m_pad at
    // 0x3C is left uninitialized (TERAMATI).
}

CQuadTreeNode::~CQuadTreeNode() { // 0x4F2C88
    for (int32 i = 0; i < NUM_CHILDREN; ++i) {
        if (mp_Children[i]) {
            mp_Children[i]->~CQuadTreeNode();
            operator delete(mp_Children[i]);
        }
    }
    // Child pointers are not nulled (TERAMATI).
    ext_PtrListSingleLinkFlush(&m_DataItems);
}

void CQuadTreeNode::GetAll(CPtrListSingleLink& out) { // 0x4F2DC8
    CopyItems(m_DataItems, out);
    for (int32 i = 0; i < NUM_CHILDREN; ++i)
        if (mp_Children[i])
            mp_Children[i]->GetAll(out);
}

void CQuadTreeNode::GetAllMatching(const CRect& rect, // 0x4F2E68
                                   CPtrListSingleLink& out) {
    CopyItems(m_DataItems, out);
    for (int32 i = 0; i < NUM_CHILDREN; ++i) {
        if (!mp_Children[i] || m_Depth == 0)
            continue;
        if (SectorOverlaps(SectorRect(m_rect, i), rect))
            mp_Children[i]->GetAllMatching(rect, out);
    }
}

bool CQuadTreeNode::InSector(const CRect& rect, int32 sector) { // 0x4F2FB0
    if (m_Depth == 0)
        return false;
    const CRect sectorRect = SectorRect(m_rect, sector);
    // Same four comparisons as SectorOverlaps, but the last
    // one is a >= test here, so a NaN sectorRect.top or
    // rect.bottom makes the out-of-line version return false
    // where the inlined copies recurse (TERAMATI).
    return !(sectorRect.left > rect.right) &&
           !(sectorRect.right < rect.left) &&
           !(sectorRect.bottom > rect.top) &&
           (sectorRect.top >= rect.bottom);
}

void CQuadTreeNode::GetAllMatching(const CVector2D& point, // 0x4F30A0
                                   CPtrListSingleLink& out) {
    // Tail-recursive in the original: descend into the single
    // sector containing point until depth 0 or a missing
    // child. Own items are copied at every level.
    CQuadTreeNode* node = this;
    for (;;) {
        CopyItems(node->m_DataItems, out);
        if (node->m_Depth == 0)
            return;
        CQuadTreeNode* child =
            node->mp_Children[PointSector(node->m_rect, point)];
        if (!child)
            return;
        node = child;
    }
}

int32 CQuadTreeNode::FindSector(const CVector2D& point) { // 0x4F3160
    if (m_Depth == 0)
        return -1;
    const float midX = (m_rect.left + m_rect.right) * 0.5f;
    const float midY = (m_rect.bottom + m_rect.top) * 0.5f;
    // x >= midX picks the right half here, so a NaN x goes
    // left, unlike the inlined PointSector (TERAMATI).
    if (point.x >= midX)
        return point.y < midY ? BOTTOM_RIGHT : TOP_RIGHT;
    return point.y >= midY ? TOP_LEFT : BOTTOM_LEFT;
}

void CQuadTreeNode::ForAllMatching( // 0x4F31B8
    const CRect& rect, void (*callback)(const CRect&, void*)) {
    for (CPtrNodeSingleLink* node = m_DataItems.m_pHead; node;
         node = node->m_pNext)
        callback(rect, node->m_pVoid);
    for (int32 i = 0; i < NUM_CHILDREN; ++i) {
        if (!mp_Children[i] || m_Depth == 0)
            continue;
        if (SectorOverlaps(SectorRect(m_rect, i), rect))
            mp_Children[i]->ForAllMatching(rect, callback);
    }
}

void CQuadTreeNode::ForAllMatching( // 0x4F32F0
    const CVector2D& point,
    void (*callback)(const CVector2D&, void*)) {
    CQuadTreeNode* node = this;
    for (;;) {
        for (CPtrNodeSingleLink* item = node->m_DataItems.m_pHead;
             item; item = item->m_pNext)
            callback(point, item->m_pVoid);
        if (node->m_Depth == 0)
            return;
        CQuadTreeNode* child =
            node->mp_Children[PointSector(node->m_rect, point)];
        if (!child)
            return;
        node = child;
    }
}

int32 CQuadTreeNode::FindSector(const CRect& rect) { // 0x4F3398
    if (m_Depth == 0)
        return -1;
    const float midY = (m_rect.bottom + m_rect.top) * 0.5f;
    // topHalf: rect is entirely above midY. A rect touching
    // or straddling either midline belongs to no sector.
    bool topHalf;
    if (rect.top >= midY) {
        if (rect.bottom <= midY)
            return -1;
        topHalf = true;
    } else {
        topHalf = false;
    }
    const float midX = (m_rect.left + m_rect.right) * 0.5f;
    if (rect.right < midX)
        return topHalf ? TOP_LEFT : BOTTOM_LEFT;
    if (rect.left > midX)
        return topHalf ? TOP_RIGHT : BOTTOM_RIGHT;
    return -1;
}

void CQuadTreeNode::AddItem(void* item, const CRect& rect) { // 0x4F3430
    if (m_Depth == 0) {
        Prepend(m_DataItems, item);
        return;
    }
    // Depth is nonzero here, so the inlined InSector depth
    // check always passes; only the overlap test matters. A
    // negative depth never reaches the leaf case and keeps
    // creating children at depth - 1 (TERAMATI; BELUM
    // TERBUKTI what the original does once the pool runs dry
    // mid-recursion, beyond writing through the null slot).
    for (int32 i = 0; i < NUM_CHILDREN; ++i) {
        if (!SectorOverlaps(SectorRect(m_rect, i), rect))
            continue;
        if (!mp_Children[i]) {
            void* mem = operator new(sizeof(CQuadTreeNode));
            mp_Children[i] = ::new (mem) CQuadTreeNode(
                SectorRect(m_rect, i), m_Depth - 1);
        }
        mp_Children[i]->AddItem(item, rect);
    }
}

void CQuadTreeNode::DeleteItem(void* item) { // 0x4F36B0
    RemoveFirst(m_DataItems, item);
    for (int32 i = 0; i < NUM_CHILDREN; ++i)
        if (mp_Children[i])
            mp_Children[i]->DeleteItem(item);
}

void CQuadTreeNode::DeleteItem(void* item, const CRect& rect) { // 0x4F3790
    RemoveFirst(m_DataItems, item);
    for (int32 i = 0; i < NUM_CHILDREN; ++i) {
        if (m_Depth == 0)
            continue;
        if (SectorOverlaps(SectorRect(m_rect, i), rect))
            // Quirk TERAMATI: no null check on mp_Children[i],
            // unlike GetAllMatching/ForAllMatching.
            mp_Children[i]->DeleteItem(item, rect);
    }
}
