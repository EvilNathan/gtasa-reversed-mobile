#include "OctTreeBase.h"

// COctTreeBase bodies from the arm64 disassembly of the
// locked target (0x5472EC..0x54790C). Reversed, NOT verified.
// Externals: COctTree (ctor/InsertTree/ReduceTree/
// RemoveChildren/NoOfChildren/FillPalette, ms_level,
// ms_bFailed) and octReducible, a file static of the
// original Clothes/OctTree.cpp TU (0xC43660, _ZL12octReducible)
// shared with COctTree::ReduceTree. CONFLICT: OctTree.cpp
// currently defines it `static`, so this extern cannot bind
// to it; integration must drop that `static` and give the
// definition asm("_ZL12octReducible") (or merge the TUs).

extern COctTree* octReducible asm("_ZL12octReducible");

namespace {

// Inlined verbatim at all three call sites (TERAMATI):
// pick the reduction candidate, credit its freed slots,
// turn it into a leaf and delete its children.
// octReducible is dereferenced unchecked; a tree with no
// candidate (e.g. a single chain/leaf) crashes here in the
// original (quirk kept).
void ReduceOnce(COctTreeBase* self) {
    octReducible = nullptr;
    self->ReduceTree();
    COctTree* node = octReducible;
    self->noOfColsLeft += node->NoOfChildren() - 1;
    node->leaf = true;
    node->RemoveChildren();
}

} // namespace

// 0x5472EC: base ctor inlined, vptr set to the COctTreeBase
// vtable; noOfColsLeft/includeAlpha and padding are left
// uninitialised (quirk TERAMATI).
COctTreeBase::COctTreeBase() {}

// 0x54731C: reset level/counts, drop children, leaf false.
// ms_bFailed is NOT reset (quirk TERAMATI).
void COctTreeBase::Init(int32 colors) {
    ms_level = 0;
    noOfColsLeft = colors;
    includeAlpha = 0;
    cc = red = green = blue = 0;
    RemoveChildren();
    leaf = false;
}

// 0x547408: reset ms_level, run the base insert; a newly
// created leaf (base returns true) spends one colour slot.
bool COctTreeBase::InsertTree(uint8 r, uint8 g, uint8 b) {
    ms_level = 0;
    if (!COctTree::InsertTree(r, g, b))
        return false;
    noOfColsLeft--;
    return true;
}

// 0x547450: virtual InsertTree (vtable slot 0) in a retry
// loop. On pool failure (ms_bFailed) reduce once and retry;
// the post-reduction ms_bFailed re-check is kept although
// nothing on that path clears it (quirk TERAMATI). On
// success with no slots left, reduce exactly once — even
// if noOfColsLeft is still <= 0 afterwards (quirk) — and
// return true. A plain failure (duplicate colour, no pool
// failure) returns false without reducing.
bool COctTreeBase::Insert(uint8 r, uint8 g, uint8 b) {
    for (;;) {
        ms_bFailed = false;
        if (InsertTree(r, g, b)) {
            if (noOfColsLeft > 0)
                return true;
            ReduceOnce(this);
            return true;
        }
        if (!ms_bFailed)
            return false;
        ReduceOnce(this);
        if (!ms_bFailed)
            return false;
    }
}

// 0x547754: reduce until noOfColsLeft reaches colors
// (+1 when includeAlpha is nonzero, reserving palette
// entry 0). No-op when already at/above the target.
void COctTreeBase::ReduceBranches(int32 colors) {
    const int32 target = colors + (includeAlpha ? 1 : 0);
    while (noOfColsLeft < target)
        ReduceOnce(this);
}

// 0x5478E8: reset ms_level; with includeAlpha, palette
// entry 0 is zeroed (alpha 0, unlike leaf alpha 0x80) and
// filling starts at entry 1. Tail-calls the base fill.
void COctTreeBase::FillPalette(uint8* palette) {
    ms_level = 0;
    if (includeAlpha) {
        palette[0] = palette[1] = palette[2] = palette[3] = 0;
        ms_level = 1;
    }
    COctTree::FillPalette(palette);
}
