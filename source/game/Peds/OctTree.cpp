#include "OctTree.h"

#include "../Core/Pools.h"

#include <cstdlib>
#include <new>

// COctTree bodies from the arm64 disassembly of the locked
// target (0x5465DC..0x5472EC). Reversed, NOT verified.
// No external symbols beyond libc free: the pool, octNumber
// and octReducible are file statics of the original TU
// (0xC43638 / 0xC43658 / 0xC43660, TERAMATI nm).

static CPool<COctTree> gOctTreePool; // 0xC43638
static int32 octNumber;              // 0xC43658
static COctTree* octReducible;       // 0xC43660

int32 COctTree::ms_level;   // 0xC43630
bool COctTree::ms_bFailed;  // 0xC43634

namespace {

// CPool::GetAt inlined at every call site (TERAMATI): nullptr
// when the slot flag's free bit (0x80) is set. No bounds check;
// a stale index reads/writes out of the pool (quirk kept).
COctTree* PoolGet(int32 index) {
    if (gOctTreePool.m_aFlags[index] & 0x80)
        return nullptr;
    return &gOctTreePool.m_aStorage[index];
}

void DeleteChild(COctTree* child) {
    child->COctTree::~COctTree();
    COctTree::operator delete(child);
}

} // namespace

// 0x5465DC: cc/rgb zeroed, children -1, leaf false; padding
// bytes are left untouched (quirk TERAMATI).
COctTree::COctTree()
    : cc(0), leaf(false),
      nextIndex{-1, -1, -1, -1, -1, -1, -1, -1}, red(0), green(0),
      blue(0) {}

// 0x54660C: vptr reset (compiler), then empty() inlined.
COctTree::~COctTree() { empty(); }

// 0x5466F8: zero cc/rgb, delete children, leaf false. The
// vptr is not touched here (unlike the destructor).
void COctTree::empty() {
    cc = 0;
    red = green = blue = 0;
    RemoveChildren();
    leaf = false;
}

// 0x5467D4: scan from m_nFreeIndex+1, wrapping once; a full
// pool returns nullptr. Size argument ignored (quirk).
void* COctTree::operator new(std::size_t /*size*/) noexcept {
    bool wrapped = false;
    for (;;) {
        int32 index = gOctTreePool.m_nFreeIndex + 1;
        if (index == gOctTreePool.m_nSize) {
            gOctTreePool.m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        } else {
            gOctTreePool.m_nFreeIndex = index;
        }
        uint8& flag = gOctTreePool.m_aFlags[index];
        if (flag & 0x80) {
            flag &= 0x7F;
            // Generation bump in the low 7 bits (TERAMATI).
            flag = static_cast<uint8>((flag & 0x80) |
                                      ((flag + 1) & 0x7F));
            return &gOctTreePool.m_aStorage
                        [gOctTreePool.m_nFreeIndex];
        }
    }
}

// 0x546854: mark slot free, pull the free index back to it.
// The pointer is not checked (quirk kept).
void COctTree::operator delete(void* ptr) {
    const int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) -
         reinterpret_cast<char*>(gOctTreePool.m_aStorage)) /
        static_cast<int32>(sizeof(COctTree)));
    gOctTreePool.m_aFlags[index] |= 0x80;
    if (gOctTreePool.m_nFreeIndex > index)
        gOctTreePool.m_nFreeIndex = index;
}

// 0x546898: carve `size` bytes into count nodes plus one flag
// byte each (count = size / 49); flags start free (0x80),
// owns-arrays false, deal-with-no-memory true even when
// count < 1 (quirk TERAMATI).
void COctTree::InitPool(void* pool, int32 size) {
    const int32 count =
        size / static_cast<int32>(sizeof(COctTree) + 1);
    gOctTreePool.m_aStorage = static_cast<COctTree*>(pool);
    gOctTreePool.m_aFlags =
        static_cast<uint8*>(pool) + count * sizeof(COctTree);
    gOctTreePool.m_nSize = count;
    gOctTreePool.m_nFreeIndex = -1;
    gOctTreePool.m_bOwnsArrays = false;
    for (int32 i = 0; i < count; i++)
        gOctTreePool.m_aFlags[i] = 0x80;
    gOctTreePool.m_bDealWithNoMemory = true;
}

// 0x546948: frees the arrays only when the pool owns them
// (never set by InitPool), then nulls storage/flags/size/
// free-index. With size < 1 it does nothing at all, and the
// owns/deal flags are never cleared (quirks TERAMATI).
void COctTree::ShutdownPool() {
    if (gOctTreePool.m_nSize < 1)
        return;
    if (gOctTreePool.m_bOwnsArrays) {
        std::free(gOctTreePool.m_aStorage);
        std::free(gOctTreePool.m_aFlags);
    }
    gOctTreePool.m_aFlags = nullptr;
    gOctTreePool.m_nSize = 0;
    gOctTreePool.m_nFreeIndex = 0;
    gOctTreePool.m_aStorage = nullptr;
}

// 0x5469A0: delete every occupied child slot, reset indices
// to -1. A negative index other than -1 is left as-is, and a
// child whose slot is already free is only unlinked (quirks
// TERAMATI). cc/rgb/leaf are not touched.
void COctTree::RemoveChildren() {
    for (int i = 0; i < 8; i++) {
        if (nextIndex[i] >= 0) {
            if (COctTree* child = PoolGet(nextIndex[i]))
                DeleteChild(child);
            nextIndex[i] = -1;
        }
    }
}

// 0x546A60: count of nextIndex[i] >= 0 (sign bit clear).
int32 COctTree::NoOfChildren() {
    int32 count = 0;
    for (int i = 0; i < 8; i++)
        if (nextIndex[i] >= 0)
            count++;
    return count;
}

// 0x546AE0: post-order; a non-leaf with >= 2 children whose
// summed child cc beats octNumber (or when octReducible is
// null) becomes the reduction candidate. ms_level is
// incremented on entry and decremented on exit, except the
// leaf early-return touches neither (TERAMATI). A stale child
// index makes PoolGet return nullptr and the recursive call
// dereferences it (quirk kept, as in the original).
void COctTree::ReduceTree() {
    if (leaf)
        return;
    ms_level++;
    int32 count = 0;
    int32 sum = 0;
    for (int i = 0; i < 8; i++) {
        if (nextIndex[i] >= 0) {
            count++;
            COctTree* child = PoolGet(nextIndex[i]);
            child->ReduceTree();
            sum += child->cc;
        }
    }
    if (count >= 2 && (sum < octNumber || !octReducible)) {
        octNumber = sum;
        octReducible = this;
    }
    ms_level--;
}

// 0x546D70: accumulate rgb/cc, descend by the colour bit at
// this depth (bit 7-ms_level before increment, TERAMATI).
// At depth 8 or on an existing leaf: Chop inlined —
// ms_level reset to 0 (not decremented, quirk), leaf set,
// children removed; returns cc == 1. ms_level is never
// decremented while unwinding (quirk; the caller resets it).
// On allocation failure ms_bFailed is set and false returned;
// unwinding parents delete a child whose cc <= 1 and unlink
// it. PENYIMPANGAN: the original constructs the child before
// its null check, so pool exhaustion crashes there instead
// of reaching the ms_bFailed store (TERAMATI disassembly);
// here the check comes first, matching the evident intent.
bool COctTree::InsertTree(uint8 r, uint8 g, uint8 b) {
    const int32 level = ms_level;
    ms_level = level + 1;
    red += r;
    green += g;
    blue += b;
    cc++;
    if (ms_level == 8 || leaf) {
        ms_level = 0;
        leaf = true;
        RemoveChildren();
        return cc == 1;
    }
    // Original extracts bit 7 of (value << level) with the
    // shift count taken modulo 32 (aarch64 lsl, TERAMATI).
    const uint32 shift = static_cast<uint32>(level) & 31;
    const int32 index =
        static_cast<int32>((((r << shift) >> 7) & 1) << 2 |
                           (((g << shift) >> 7) & 1) << 1 |
                           (((b << shift) >> 7) & 1));
    COctTree* child;
    if (nextIndex[index] >= 0) {
        child = PoolGet(nextIndex[index]);
    } else {
        void* mem = operator new(sizeof(COctTree));
        if (!mem) {
            ms_bFailed = true;
            return false;
        }
        child = ::new (mem) COctTree;
        // Truncated to int16: pools past 32767 slots wrap
        // negative (quirk kept).
        nextIndex[index] = static_cast<int16>(
            child - gOctTreePool.m_aStorage);
    }
    const bool result = child->InsertTree(r, g, b);
    if (ms_bFailed && child->cc <= 1) {
        DeleteChild(child);
        nextIndex[index] = -1;
        return false;
    }
    return result;
}

// 0x547074: leaf writes RGBA at palette[ms_level*4] —
// float average truncated toward zero, alpha fixed 0x80
// (quirk) — then stores the palette index back into cc and
// increments ms_level. Non-leaf recurses into children by
// raw pool index with NO free-flag check (quirk TERAMATI).
// cc == 0 on a leaf divides by zero in the original
// (BELUM TERBUKTI reachable; precondition cc > 0).
void COctTree::FillPalette(uint8* palette) {
    if (leaf) {
        uint8* entry = palette + ms_level * 4;
        entry[0] = static_cast<uint8>(
            static_cast<int32>(static_cast<float>(red) /
                               static_cast<float>(cc)));
        entry[1] = static_cast<uint8>(
            static_cast<int32>(static_cast<float>(green) /
                               static_cast<float>(cc)));
        entry[2] = static_cast<uint8>(
            static_cast<int32>(static_cast<float>(blue) /
                               static_cast<float>(cc)));
        entry[3] = 0x80;
        cc = ms_level;
        ms_level++;
        return;
    }
    for (int i = 0; i < 8; i++)
        if (nextIndex[i] >= 0)
            gOctTreePool.m_aStorage[nextIndex[i]].FillPalette(
                palette);
}

// 0x547278: descend by colour MSB each level (the original
// shifts r/g/b left in 32-bit registers; truncating to uint8
// per level keeps the same bit sequence) until a leaf, then
// return its cc — the palette index after FillPalette. A
// missing child dereferences pool slot -1 / nullptr in the
// original (quirk kept via PoolGet + direct call).
int32 COctTree::FindNearestColour(uint8 r, uint8 g, uint8 b) {
    if (leaf)
        return cc;
    const int32 index = (((r >> 7) & 1) << 2) |
                        (((g >> 7) & 1) << 1) | ((b >> 7) & 1);
    COctTree* child = PoolGet(nextIndex[index]);
    return child->FindNearestColour(
        static_cast<uint8>(r << 1), static_cast<uint8>(g << 1),
        static_cast<uint8>(b << 1));
}
