#pragma once

#include "../../core/Types.h"

#include <cstddef>

// COctTree — original in Clothes/OctTree.h:19 (DWARF), bodies in
// Clothes/OctTree.cpp 0x5465DC..0x5472EC. All 15 ledger symbols
// reimplemented in OctTree.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF byte_size 0x30): vptr 0x00, cc 0x08, leaf 0x0C,
// nextIndex[8] 0x0E (pool indices, -1 = none), red 0x20,
// green 0x24, blue 0x28. Padding 0x0D, 0x1E..0x1F, 0x2C..0x2F
// is not written by the ctor (quirk TERAMATI; 0x2C is
// COctTreeBase::noOfColsLeft in the derived class).
// Vtable 0x830540: slot 0 InsertTree, slot 1 FillPalette; the
// destructor is NOT virtual (TERAMATI, DWARF + relocations).
// FindNearestColour returns int32 (DWARF), not uint8 as declared
// in Peds/ClothesBuilder.cpp's local COctTree mirror — that
// mirror (and tests/test_clothes_builder.cpp's stub class)
// conflicts with this header; dedupe at integration, do not
// include both. COctTreeBase (derived, 0x38) is a separate
// class, not reversed here; it owns the ms_level reset before
// Insert/FillPalette (INFERENSI from its call sites).
class COctTree {
public:
    COctTree();  // 0x5465DC
    ~COctTree(); // 0x54660C, non-virtual

    // Pool allocation (file-static gOctTreePool, 0xC43638);
    // the size argument is ignored (quirk TERAMATI).
    static void* operator new(std::size_t size) noexcept; // 0x5467D4
    static void operator delete(void* ptr);      // 0x546854

    int32 ColourCount();   // declared DWARF, no symbol (inlined)
    int32 NoOfChildren();  // 0x546A60
    virtual bool InsertTree(uint8 r, uint8 g, uint8 b); // 0x546D70
    void empty();          // 0x5466F8
    void RemoveChildren(); // 0x5469A0
    void ReduceTree();     // 0x546AE0
    void Chop();           // declared DWARF, no symbol (inlined)
    virtual void FillPalette(uint8* palette); // 0x547074
    int32 FindNearestColour(uint8 r, uint8 g, uint8 b); // 0x547278
    static void InitPool(void* pool, int32 size); // 0x546898
    static void ShutdownPool();                   // 0x546948

    int32 cc;            // 0x08 colour count; after FillPalette
                         // on a leaf it holds the palette index
    bool leaf;           // 0x0C
    int16 nextIndex[8];  // 0x0E
    uint32 red;          // 0x20 accumulated sums, not averages
    uint32 green;        // 0x24
    uint32 blue;         // 0x28

    // Protected in the original (DWARF); public here for tests
    // (layout/symbols unchanged). 0xC43630 / 0xC43634.
    static int32 ms_level;
    static bool ms_bFailed;
};

VALIDATE_SIZE(COctTree, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(COctTree, cc, 0x08);
VALIDATE_OFFSET(COctTree, leaf, 0x0C);
VALIDATE_OFFSET(COctTree, nextIndex, 0x0E);
VALIDATE_OFFSET(COctTree, red, 0x20);
VALIDATE_OFFSET(COctTree, green, 0x24);
VALIDATE_OFFSET(COctTree, blue, 0x28);
#pragma GCC diagnostic pop
