// Host tests for COctTreeBase (reversed, NOT verified on
// device). COctTree is reversed too: the weak out-of-line
// stubs below only serve standalone linking and are
// overridden by the real OctTree.cpp in the full build.
// They mirror the real pool/tree semantics the base class
// relies on (depth-8 leaves, ms_bFailed on exhaustion,
// ReduceTree candidate in octReducible).
#undef NDEBUG
#include "../source/game/Peds/OctTreeBase.h"

#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// --- weak COctTree stubs (standalone link only) ---
__attribute__((weak)) COctTree* octReducible
    asm("_ZL12octReducible");
__attribute__((weak)) int32 COctTree::ms_level;
__attribute__((weak)) bool COctTree::ms_bFailed;

static COctTree* stubStorage;
static int32 stubCount;
static bool stubUsed[4096];
static int32 stubOctNumber;

static COctTree* StubAlloc(int32& index) {
    for (int32 i = 0; i < stubCount; i++)
        if (!stubUsed[i]) {
            stubUsed[i] = true;
            index = i;
            return ::new (&stubStorage[i]) COctTree;
        }
    return nullptr;
}

__attribute__((weak)) COctTree::COctTree()
    : cc(0), leaf(false),
      nextIndex{-1, -1, -1, -1, -1, -1, -1, -1}, red(0), green(0),
      blue(0) {}

__attribute__((weak)) COctTree::~COctTree() { empty(); }

__attribute__((weak)) void COctTree::empty() {
    cc = 0;
    red = green = blue = 0;
    RemoveChildren();
    leaf = false;
}

__attribute__((weak)) void COctTree::RemoveChildren() {
    for (int i = 0; i < 8; i++) {
        if (nextIndex[i] >= 0) {
            if (stubUsed[nextIndex[i]]) {
                stubUsed[nextIndex[i]] = false;
                stubStorage[nextIndex[i]].COctTree::~COctTree();
            }
            nextIndex[i] = -1;
        }
    }
}

__attribute__((weak)) int32 COctTree::NoOfChildren() {
    int32 count = 0;
    for (int i = 0; i < 8; i++)
        if (nextIndex[i] >= 0)
            count++;
    return count;
}

__attribute__((weak)) void COctTree::ReduceTree() {
    if (leaf)
        return;
    ms_level++;
    int32 count = 0;
    int32 sum = 0;
    for (int i = 0; i < 8; i++) {
        if (nextIndex[i] >= 0) {
            count++;
            COctTree* child = &stubStorage[nextIndex[i]];
            child->ReduceTree();
            sum += child->cc;
        }
    }
    if (count >= 2 && (sum < stubOctNumber || !octReducible)) {
        stubOctNumber = sum;
        octReducible = this;
    }
    ms_level--;
}

__attribute__((weak)) bool COctTree::InsertTree(uint8 r, uint8 g,
                                                uint8 b) {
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
    const uint32 shift = static_cast<uint32>(level) & 31;
    const int32 index =
        static_cast<int32>((((r << shift) >> 7) & 1) << 2 |
                           (((g << shift) >> 7) & 1) << 1 |
                           (((b << shift) >> 7) & 1));
    COctTree* child;
    if (nextIndex[index] >= 0) {
        child = &stubStorage[nextIndex[index]];
    } else {
        int32 slot;
        child = StubAlloc(slot);
        if (!child) {
            ms_bFailed = true;
            return false;
        }
        nextIndex[index] = static_cast<int16>(slot);
    }
    const bool result = child->InsertTree(r, g, b);
    if (ms_bFailed && child->cc <= 1) {
        stubUsed[nextIndex[index]] = false;
        child->COctTree::~COctTree();
        nextIndex[index] = -1;
        return false;
    }
    return result;
}

__attribute__((weak)) void COctTree::FillPalette(uint8* palette) {
    if (leaf) {
        uint8* entry = palette + ms_level * 4;
        entry[0] = static_cast<uint8>(red / cc);
        entry[1] = static_cast<uint8>(green / cc);
        entry[2] = static_cast<uint8>(blue / cc);
        entry[3] = 0x80;
        cc = ms_level;
        ms_level++;
        return;
    }
    for (int i = 0; i < 8; i++)
        if (nextIndex[i] >= 0)
            stubStorage[nextIndex[i]].FillPalette(palette);
}

__attribute__((weak)) int32 COctTree::FindNearestColour(uint8 r,
                                                        uint8 g,
                                                        uint8 b) {
    if (leaf)
        return cc;
    const int32 index = (((r >> 7) & 1) << 2) |
                        (((g >> 7) & 1) << 1) | ((b >> 7) & 1);
    return stubStorage[nextIndex[index]].FindNearestColour(
        static_cast<uint8>(r << 1), static_cast<uint8>(g << 1),
        static_cast<uint8>(b << 1));
}

__attribute__((weak)) void COctTree::InitPool(void* pool,
                                              int32 size) {
    stubCount = size / static_cast<int32>(sizeof(COctTree) + 1);
    if (stubCount > 4096)
        stubCount = 4096;
    stubStorage = static_cast<COctTree*>(pool);
    std::memset(stubUsed, 0, sizeof(stubUsed));
}

__attribute__((weak)) void COctTree::ShutdownPool() {
    stubStorage = nullptr;
    stubCount = 0;
}
// --- end weak stubs ---

alignas(COctTree) static uint8 poolMem[256 * (sizeof(COctTree) + 1)];

static void ResetPool() {
    COctTree::InitPool(poolMem, static_cast<int32>(sizeof(poolMem)));
    COctTree::ms_level = 0;
    COctTree::ms_bFailed = false;
}

int main() {
    // Init resets counts/level but not ms_bFailed (quirk).
    {
        ResetPool();
        COctTreeBase tree;
        COctTree::ms_level = 7;
        COctTree::ms_bFailed = true;
        tree.Init(16);
        CHECK(tree.noOfColsLeft == 16 && tree.includeAlpha == 0);
        CHECK(tree.cc == 0 && !tree.leaf);
        CHECK(tree.NoOfChildren() == 0);
        CHECK(COctTree::ms_level == 0);
        CHECK(COctTree::ms_bFailed); // not reset by Init
        COctTree::ms_bFailed = false;
    }

    // Insert spends a slot per new colour; duplicates fail
    // without reducing. FillPalette order/alpha from base.
    {
        ResetPool();
        COctTreeBase tree;
        tree.Init(16);
        CHECK(tree.Insert(255, 0, 0));
        CHECK(tree.noOfColsLeft == 15);
        CHECK(!tree.Insert(255, 0, 0));
        CHECK(tree.noOfColsLeft == 15 && tree.cc == 2);
        CHECK(tree.Insert(0, 255, 0));
        CHECK(tree.noOfColsLeft == 14);
        uint8 palette[8];
        std::memset(palette, 0xEE, sizeof(palette));
        tree.FillPalette(palette);
        CHECK(palette[0] == 0 && palette[1] == 255 &&
              palette[2] == 0 && palette[3] == 0x80);
        CHECK(palette[4] == 255 && palette[5] == 0 &&
              palette[6] == 0 && palette[7] == 0x80);
        CHECK(COctTree::ms_level == 2);
        CHECK(tree.FindNearestColour(0, 255, 0) == 0);
        CHECK(tree.FindNearestColour(255, 0, 0) == 1);
    }

    // InsertTree override (also via base pointer) decrements
    // only for a newly created leaf.
    {
        ResetPool();
        COctTreeBase tree;
        tree.Init(4);
        CHECK(tree.InsertTree(10, 20, 30));
        CHECK(tree.noOfColsLeft == 3);
        CHECK(!tree.InsertTree(10, 20, 30));
        CHECK(tree.noOfColsLeft == 3);
        COctTree* base = &tree;
        CHECK(base->InsertTree(200, 0, 0));
        CHECK(tree.noOfColsLeft == 2);
    }

    // includeAlpha: entry 0 zeroed, filling starts at 1.
    {
        ResetPool();
        COctTreeBase tree;
        tree.Init(16);
        tree.includeAlpha = 5; // any nonzero
        CHECK(tree.Insert(255, 0, 0));
        CHECK(tree.Insert(0, 255, 0));
        uint8 palette[12];
        std::memset(palette, 0xEE, sizeof(palette));
        tree.FillPalette(palette);
        CHECK(palette[0] == 0 && palette[1] == 0 &&
              palette[2] == 0 && palette[3] == 0);
        CHECK(palette[4] == 0 && palette[5] == 255 &&
              palette[7] == 0x80);
        CHECK(palette[8] == 255 && palette[11] == 0x80);
        CHECK(COctTree::ms_level == 3);
    }

    // Insert with the last slot spent reduces exactly once:
    // the root (2 children) becomes a leaf, one slot back.
    {
        ResetPool();
        COctTreeBase tree;
        tree.Init(2);
        CHECK(tree.Insert(255, 0, 0));
        CHECK(tree.noOfColsLeft == 1 && !tree.leaf);
        CHECK(tree.Insert(0, 255, 0));
        CHECK(tree.leaf && tree.NoOfChildren() == 0);
        CHECK(tree.noOfColsLeft == 1 && tree.cc == 2);
    }

    // ReduceBranches: no-op at/above target; includeAlpha
    // raises the target by one.
    {
        ResetPool();
        COctTreeBase tree;
        tree.Init(16);
        CHECK(tree.Insert(255, 0, 0));
        tree.ReduceBranches(4);
        CHECK(!tree.leaf && tree.NoOfChildren() == 1);
        CHECK(tree.noOfColsLeft == 15);
        CHECK(tree.Insert(0, 255, 0));
        tree.includeAlpha = 1;
        tree.ReduceBranches(14); // target 15 > 14: one merge
        CHECK(tree.leaf && tree.NoOfChildren() == 0);
        CHECK(tree.noOfColsLeft == 15);
    }

    // ReduceBranches loop over a wider tree.
    {
        ResetPool();
        COctTreeBase tree;
        tree.Init(256);
        const uint8 cols[8][3] = {{255, 0, 0},   {0, 255, 0},
                                  {0, 0, 255},   {255, 255, 0},
                                  {255, 0, 255}, {0, 255, 255},
                                  {255, 255, 255}, {0, 0, 0}};
        for (auto& c : cols)
            CHECK(tree.Insert(c[0], c[1], c[2]));
        CHECK(tree.noOfColsLeft == 248);
        tree.ReduceBranches(250);
        CHECK(tree.noOfColsLeft >= 250);
        uint8 palette[256 * 4];
        tree.FillPalette(palette);
        CHECK(COctTree::ms_level >= 1 && COctTree::ms_level <= 6);
    }

    // Pool exhaustion inside Insert: reduce once, retry.
    // 16-node pool; two colours sharing the red branch use
    // 13 nodes, a third branch needs 7 and fails, the merge
    // of the red branch frees its subtree, retry succeeds.
    {
        alignas(COctTree) static uint8 tiny[16 * (sizeof(COctTree) + 1)];
        COctTree::InitPool(tiny, static_cast<int32>(sizeof(tiny)));
        COctTree::ms_level = 0;
        COctTree::ms_bFailed = false;
        COctTreeBase tree;
        tree.Init(256);
        CHECK(tree.Insert(255, 0, 0));
        CHECK(tree.Insert(128, 0, 0));
        CHECK(tree.noOfColsLeft == 254);
        CHECK(tree.Insert(0, 255, 0));
        CHECK(!COctTree::ms_bFailed);
        // -1 spent on retry, +1 credited by the merge.
        CHECK(tree.noOfColsLeft == 254);
        CHECK(tree.NoOfChildren() == 2);
        CHECK(tree.cc == 4); // failed attempt not rolled back
    }

    COctTree::ShutdownPool();
    if (failures == 0)
        std::printf("test_oct_tree_base: all checks passed\n");
    return failures ? 1 : 0;
}
