#pragma once

#include "RwTexture.h" // RwRGBA / RwImage / rwPalQuant (opaque 0x20) /
                       // RwFreeList (fwd) / RwBool / RwEngineInstance
                       // (canonical, DWARF layout; do not redefine)

// PalQuant free functions — original in
// RWMBR/SDK/driver/common/palquant.cpp (palquant.h).
// All 11 ledger symbols of that TU (0x23BBAC..0x23D72C) are
// reimplemented in PalQuant.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// rwPalQuant is only the opaque 0x20 pad in RwTexture.h, so its
// DWARF fields (palquant.h:70) are documented here and reached
// through a layout overlay in PalQuant.cpp (dedupe at
// integration by moving the fields into RwTexture.h):
//   box* Mcube          0x00  (rwcalloc(8, 256): 256 boxes)
//   float* Mvv          0x08  (rwcalloc(4, 256): 256 variances)
//   OctNode* root       0x10
//   RwFreeList* cubefreelist 0x18
// Engine function pointers used by this TU (TERAMATI offsets,
// INFERENSI names from RwMemory.h/Osw.h): +0x250 rwfree,
// +0x260 rwcalloc, +0x268 memoryAlloc (free-list alloc),
// +0x270 memoryFree (free-list free). RwFreeListCreate /
// RwFreeListDestroy are called through the PLT (TERAMATI);
// RwMemory.h cannot be included next to RwTexture.h
// (RwBool/RwLLLink redefinitions), so PalQuant.cpp declares
// them locally with the canonical signatures.
//
// The quantizer is a 16-ary tree ("octree" in name only): each
// level consumes one bit of r/g/b/a (r is the high bit of the
// 4-bit child index), 5 levels, so leaves hold colours quantized
// to 5 bits per channel. Leaf moments are accumulated in
// normalized (channel/255 * weight) space. ResolvePalette either
// extracts every leaf (uniquecols <= maxcols) or repeatedly
// splits the colour box with the largest variance along the
// channel/cut maximizing the split gain (nMaximize), then
// assigns palette indices to leaves inside each final box.
//
// Quirks preserved (TERAMATI, details in PalQuant.cpp):
// - _rwPalQuantInit always returns 1 and never checks any
//   allocation; it also (re)fills the file-static ColShift[32]
//   table every call, so AddImage/MatchImage before any Init
//   collapse every colour to child index 0 at every level.
// - AddImage/MatchImage treat depth-4 source pixels as whole
//   bytes indexing the palette (4bpp source is NOT unpacked);
//   MatchImage only packs nibbles on the destination side when
//   dstdepth == 4 and dstPacked != 0, and ignores dstdepth
//   otherwise. Unsupported depths are silent no-ops.
// - Height/width loops are do-while on int32 counters: height
//   or width 0 skips, negative values wrap around.
// - A fresh leaf only initializes weight/ac/m2/palIndex
//   (0x1C bytes); the rest of the 0x80 node is left as the
//   free list handed it out. Branch nodes are memset 0x80.
// - ResolvePalette's split path writes palette entries for all
//   maxcols boxes even if splitting stopped early (remaining
//   boxes are the calloc zeros, yielding black entries), and
//   its variance computation divides by the box weight with no
//   zero guard. Palette scaling uses 255.99989f / weight when
//   weight > 0, else 0, truncated toward zero into uint8.
// - _rwPalQuantTerm nulls only root; Mcube/Mvv/cubefreelist
//   keep dangling values. DeleteOctTree frees a node without
//   recursing when depth <= 0.
//
// BELUM TERBUKTI: exact source spellings of the inlined helpers
// (GetOctAdr/AllocateToLeaf/GetIndex/InitLeaf/InitBranch/
// CreateCube, DWARF abstract origins only); whether the
// rwcalloc argument order is (size, count) or (count, size)
// (product is identical either way).

// box (palquant.h:28, size 0x08, DWARF members TERAMATI).
// Colour-space region: col0 = low corner, col1 = high corner
// (exclusive in the region tests).
struct box {
    RwRGBA col0; // 0x00
    RwRGBA col1; // 0x04
};
VALIDATE_SIZE(box, 0x8);
VALIDATE_OFFSET(box, col1, 0x4);

// LeafNode (palquant.h:43, size 0x1C, DWARF members TERAMATI).
// ac is RwRGBAReal (bacolor.h:47, 4 floats r/g/b/a); spelled as
// float[4] here to avoid duplicating PostEffects.h's definition.
struct LeafNode {
    float weight;  // 0x00
    float ac[4];   // 0x04
    float m2;      // 0x14
    uint8 palIndex; // 0x18
    uint8 pad19[3];
};
VALIDATE_SIZE(LeafNode, 0x1C);
VALIDATE_OFFSET(LeafNode, ac, 0x4);
VALIDATE_OFFSET(LeafNode, m2, 0x14);
VALIDATE_OFFSET(LeafNode, palIndex, 0x18);

union OctNode;

// BranchNode (palquant.h:52, size 0x80, DWARF TERAMATI).
struct BranchNode {
    OctNode* dir[16]; // 0x00
};
VALIDATE_SIZE(BranchNode, 0x80);

// OctNode (palquant.h:40, union size 0x80, DWARF TERAMATI).
union OctNode {
    LeafNode Leaf;     // 0x00
    BranchNode Branch; // 0x00
};
VALIDATE_SIZE(OctNode, 0x80);

// ---- palquant.cpp API (addresses TERAMATI) ---------------------
// depth 4/8: pixels index img->palette; depth 32: RGBA pixels;
// anything else (or height 0) is a no-op.
void _rwPalQuantAddImage(rwPalQuant* pq, RwImage* img,
                         float weight); // 0x23BBAC
// Returns uniquecols when every leaf fits, else maxcols.
int32 _rwPalQuantResolvePalette(RwRGBA* palette, int32 maxcols,
                                rwPalQuant* pq); // 0x23C0D8
// Writes palIndex per source pixel; packed nibbles only when
// dstdepth == 4 && dstPacked != 0.
void _rwPalQuantMatchImage(uint8* dstpixels, int32 dststride,
                           int32 dstdepth, int32 dstPacked,
                           rwPalQuant* pq, RwImage* img); // 0x23C920
RwBool _rwPalQuantInit(rwPalQuant* pq);                   // 0x23CCA4, =1
void _rwPalQuantTerm(rwPalQuant* pq);                     // 0x23CDBC

// File-local in the original (internal linkage, TERAMATI),
// defined static in PalQuant.cpp:
//   int32 CountLeafs(OctNode* root, int32 depth)      0x23C58C
//   int32 ExtractNodes(OctNode* root, RwRGBA* palette,
//                      int32 nodeIndex, int32 depth)  0x23C700
//   void DeleteOctTree(rwPalQuant* pq, OctNode* root,
//                      int32 depth)                   0x23CE14
//   float nMaximize(OctNode* root, box* cube, int32 dir,
//                   int32* cut, LeafNode* whole)      0x23CF70
//     dir 1..4 = r/g/b/a; returns best split gain, *cut =
//     cut value or -1; other dirs return 0.
//   void assignindex(OctNode* root, RwRGBA* origin,
//                    int32 depth, box* region,
//                    int32 palIndex)                  0x23D39C
//   void addvolume(OctNode* root, RwRGBA* origin,
//                  int32 depth, box* region,
//                  LeafNode* volume)                  0x23D53C
