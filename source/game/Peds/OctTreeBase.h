#pragma once

#include "OctTree.h"

// COctTreeBase — original in Clothes/OctTree.h:63 (DWARF),
// bodies in Clothes/OctTree.cpp 0x5472EC..0x54790C. All 7
// ledger rows (6 unique symbols; C1/C2 share 0x5472EC)
// reimplemented in OctTreeBase.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (DWARF byte_size 0x38): COctTree base 0x00..0x2C
// (its tail padding is reused), noOfColsLeft 0x2C,
// includeAlpha 0x30, tail padding 0x34..0x37. The ctor does
// not initialise noOfColsLeft/includeAlpha (quirk TERAMATI;
// Init does). Vtable 0x830560: slot 0 InsertTree, slot 1
// FillPalette (overrides); no virtual destructor.
// Conflict: Peds/ClothesBuilder.cpp and
// tests/test_clothes_builder.cpp carry local COctTree/
// COctTreeBase mirrors (m_includeAlpha at 0x30, no
// noOfColsLeft member); dedupe at integration, do not
// include both.
class COctTreeBase : public COctTree {
public:
    COctTreeBase(); // 0x5472EC

    void Init(int32 colors); // 0x54731C
    bool InsertTree(uint8 r, uint8 g, uint8 b) override; // 0x547408
    bool Insert(uint8 r, uint8 g, uint8 b);              // 0x547450
    void ReduceBranches(int32 colors);                   // 0x547754
    void FillPalette(uint8* palette) override;           // 0x5478E8

    int32 noOfColsLeft; // 0x2C, in the base tail padding
    int32 includeAlpha; // 0x30, any nonzero counts as true
};

VALIDATE_SIZE(COctTreeBase, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(COctTreeBase, noOfColsLeft, 0x2C);
VALIDATE_OFFSET(COctTreeBase, includeAlpha, 0x30);
#pragma GCC diagnostic pop
