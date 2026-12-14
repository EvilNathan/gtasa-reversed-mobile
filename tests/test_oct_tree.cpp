// Host tests for COctTree (reversed, NOT verified on
// device). No stubs needed: the only external is libc free,
// and the pool/statics are defined in OctTree.cpp. The ctor
// leaves padding uninitialised (original quirk), so fixtures
// never memcmp whole objects.
#include "../source/game/Peds/OctTree.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// Pool storage: count nodes of 0x30 plus one flag byte each.
alignas(COctTree) static uint8 poolMem[64 * (sizeof(COctTree) + 1)];

static void ResetPool() {
    COctTree::InitPool(poolMem, static_cast<int32>(sizeof(poolMem)));
    COctTree::ms_level = 0;
    COctTree::ms_bFailed = false;
}

int main() {
    // Ctor defaults.
    {
        ResetPool();
        COctTree node;
        CHECK(node.cc == 0 && !node.leaf);
        CHECK(node.red == 0 && node.green == 0 && node.blue == 0);
        CHECK(node.NoOfChildren() == 0);
        for (int i = 0; i < 8; i++)
            CHECK(node.nextIndex[i] == -1);
        // Negative index other than -1: not a child, and
        // RemoveChildren leaves it alone (original quirk).
        node.nextIndex[3] = -5;
        CHECK(node.NoOfChildren() == 0);
        node.RemoveChildren();
        CHECK(node.nextIndex[3] == -5);
        node.nextIndex[3] = -1;
    }

    // Pool alloc/free: size ignored, exhaustion returns null.
    {
        alignas(COctTree) static uint8 small[3 * (sizeof(COctTree) + 1) + 10];
        COctTree::InitPool(small, static_cast<int32>(sizeof(small)));
        void* a = COctTree::operator new(1);
        void* b = COctTree::operator new(sizeof(COctTree));
        void* c = COctTree::operator new(999);
        CHECK(a && b && c && a != b && b != c && a != c);
        CHECK(COctTree::operator new(sizeof(COctTree)) == nullptr);
        COctTree::operator delete(b);
        CHECK(COctTree::operator new(sizeof(COctTree)) != nullptr);
        COctTree::ShutdownPool();
        // Re-init after shutdown works (owns-arrays was false,
        // so the stack buffer was not freed).
        ResetPool();
        CHECK(COctTree::operator new(sizeof(COctTree)) != nullptr);
    }

    // Insert two colours, fill palette, find nearest.
    {
        ResetPool();
        COctTree root;
        CHECK(root.InsertTree(255, 0, 0));   // new leaf, cc == 1
        CHECK(COctTree::ms_level == 0);      // leaf resets level
        CHECK(root.cc == 1 && root.red == 255 && !root.leaf);
        CHECK(root.NoOfChildren() == 1);
        CHECK(root.nextIndex[4] >= 0);       // r MSB -> index 4
        CHECK(root.InsertTree(0, 255, 0));
        CHECK(root.cc == 2 && root.green == 255);
        CHECK(root.NoOfChildren() == 2);
        CHECK(root.nextIndex[2] >= 0);       // g MSB -> index 2

        // Caller (COctTreeBase) resets ms_level before filling.
        COctTree::ms_level = 0;
        uint8 palette[8];
        std::memset(palette, 0xEE, sizeof(palette));
        root.FillPalette(palette);
        // Child order 2 (green) before 4 (red); alpha 0x80.
        CHECK(palette[0] == 0 && palette[1] == 255 &&
              palette[2] == 0 && palette[3] == 0x80);
        CHECK(palette[4] == 255 && palette[5] == 0 &&
              palette[6] == 0 && palette[7] == 0x80);
        CHECK(COctTree::ms_level == 2);
        // Leaf cc now holds the palette index.
        CHECK(root.FindNearestColour(0, 255, 0) == 0);
        CHECK(root.FindNearestColour(255, 0, 0) == 1);

        // ReduceTree: level balanced, tree untouched.
        COctTree::ms_level = 0;
        root.ReduceTree();
        CHECK(COctTree::ms_level == 0);
        CHECK(root.cc == 2 && root.NoOfChildren() == 2);

        // RemoveChildren keeps cc/rgb; empty() clears them.
        root.RemoveChildren();
        CHECK(root.NoOfChildren() == 0 && root.cc == 2);
        root.empty();
        CHECK(root.cc == 0 && root.red == 0 && !root.leaf);
    }

    // Duplicate colour: leaf cc grows, average in palette.
    {
        ResetPool();
        COctTree root;
        CHECK(root.InsertTree(10, 20, 30));
        CHECK(!root.InsertTree(10, 20, 30)); // leaf cc == 2
        CHECK(root.cc == 2 && root.red == 20 && root.blue == 60);
        COctTree::ms_level = 0;
        uint8 palette[4] = {};
        root.FillPalette(palette);
        CHECK(palette[0] == 10 && palette[1] == 20 &&
              palette[2] == 30 && palette[3] == 0x80);
        CHECK(root.FindNearestColour(10, 20, 30) == 0);
    }

    // Pool exhaustion: ms_bFailed set, false returned, the
    // half-built branch is deleted and unlinked on unwind.
    // (The original crashes here; see OctTree.cpp deviation.)
    {
        alignas(COctTree) static uint8 tiny[2 * (sizeof(COctTree) + 1)];
        COctTree::InitPool(tiny, static_cast<int32>(sizeof(tiny)));
        COctTree::ms_level = 0;
        COctTree::ms_bFailed = false;
        COctTree root;
        CHECK(!root.InsertTree(255, 255, 255));
        CHECK(COctTree::ms_bFailed);
        CHECK(root.NoOfChildren() == 0);
        CHECK(root.cc == 1); // accumulation is not rolled back
        COctTree::ms_level = 0; // failure leaves level nonzero
        COctTree::ms_bFailed = false;
    }

    COctTree::ShutdownPool();
    if (failures == 0)
        std::printf("test_oct_tree: all checks passed\n");
    return failures ? 1 : 0;
}
