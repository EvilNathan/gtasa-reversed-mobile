#pragma once

#include "FileLoader.h" // canonical CFileLoader + RwTexDictionary fwd
#include "../ModelInfo/BaseModelInfo.h"  // CBase/CAtomicModelInfo
#include "../ModelInfo/ClumpModelInfo.h" // CClumpModelInfo

// FileLoaderOverlay — the 10 free functions of the original
// Core/FileLoader_overlay.cpp not yet reversed (ledger
// source_file_dwarf = Core/FileLoader_overlay.cpp,
// status != reversed), reimplemented in FileLoaderOverlay.cpp
// from the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). The CFileLoader/CObjectData/CStreaming/
// CVehicleModelInfo/CPopulation members of that TU are already
// reversed in their canonical files. Status: reversed, NOT
// verified on device. Claims are TERAMATI (disassembly/DWARF/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (coordinator's call, not done here):
//  - FileLoader.cpp already carries a file-static copy of
//    MoveTexturesCB (0x55469C) plus plain declarations of
//    MatchAllModelStrings and SetAtomicModelInfoFlags; drop the
//    copy / include this header there. The static copy and the
//    asm-labelled definition here do not collide at link time
//    (local vs global binding, same _ZL name).

struct RwTexture; // RenderWare, incomplete here

// 0x551C68, size 44, decl FileLoader_overlay.cpp:132 (DWARF
// return const char*). Basename after the last '\\'. Quirk
// (TERAMATI csinc): with no backslash it returns path + 1, i.e.
// the first character is dropped, not the whole string. A
// trailing backslash returns the empty string; '/' is not a
// separator here.
const char* GetFilename(const char* path);

// 0x551C94, size 84, decl :141. sprintf(gString, "Loading %s",
// basename) with the same path+1 quirk, then
// LoadingScreen("Loading the Game", gString, nullptr).
void LoadingScreenLoadingFile(const char* path);

// 0x551CE8, size 4, decl :150: bare ret, prints nothing.
void PrintGapsInModelInfoArray();

// 0x55295C, size 3408, decl :3632. 169 unrolled
// CModelInfo::GetModelInfoUInt16(name, &MI_*) calls in the
// original (return values discarded); the table in the .cpp
// preserves the exact order, including the duplicated
// "Money"/MI_MONEY pair and "trafficlight1"/"lamppost1" each
// resolving into two different MI_* globals (TERAMATI).
void MatchAllModelStrings();

// MoveTexturesCB (0x55469C, size 44, decl :486) is file-static
// in the original (_ZL14MoveTexturesCBP9RwTexturePv) and defined
// in FileLoaderOverlay.cpp only, with an asm label carrying the
// _ZL mangling but global binding (repo convention) so the host
// test can extern it. It adds `texture` to the RwTexDictionary
// in `data` and returns `texture` (TERAMATI). No null checks.

// 0x5564C0, size 112, decl :1050. Writes only m_flags (+0x2C,
// uint16) from the IDE flag word: bit1 <- flags&0xC, bit2 <-
// flags&0x8, bit3 <- flags&0x40, bit4 <- flags&0x80, and bit6
// INVERTED <- !(flags&0x200000) (TERAMATI csel conditions; bit
// names in BaseModelInfo.h). All other m_flags bits survive.
void SetBaseModelInfoFlags(CBaseModelInfo* modelInfo,
                           uint32 flags);

// 0x556530, size 300, decl :1063. The base mapping above, plus
// bit8 <- flags&0x1, bit10 <- flags&0x8000, and the type field
// bits 11..14: when several type flag bits are present the
// LAST writer in the original wins — priority 0x4000 (type 2) >
// 0x2000 (1) > 0x800 (7) > 0x400 (5) > 0x200 (4), then a second
// group 0x80000 (10) > 0x400000 (11) > 0x100000 (6) overriding
// the first. With no type flag bit set the type field is left
// unchanged (TERAMATI).
void SetAtomicModelInfoFlags(CAtomicModelInfo* modelInfo,
                             uint32 flags);

// 0x55665C, size 132, decl :1081. The base mapping plus
// bit10 <- flags&0x20 (TERAMATI).
void SetClumpModelInfoFlags(CClumpModelInfo* modelInfo,
                            uint32 flags);

// 0x5572F4, size 4, decl :3860: bare ret; both arguments are
// ignored and *id is NOT written (TERAMATI).
void MatchModelStringUint16(char* name, uint16* id);

// 0x5585FC, size 248, decl :5177 (DWARF return RwTexture*).
// Builds a 2x2 depth-32 RwImage whose 16-byte pixel block
// (CMemoryMgr::Malloc) is four identical RGBA pixels
// (r, g, b, 0xFF), stride 8, then RwImageFindRasterFormat(
// image, 4, &w, &h, &depth, &flags) -> RwRasterCreate(w, h,
// depth, flags) -> RwRasterSetFromImage -> RwImageDestroy ->
// CMemoryMgr::Free(pixels) -> RwTextureCreate(raster). No null
// checks anywhere; cpPixels is assigned without setting the
// image flags bit that would make RwImageDestroy free it, so
// the explicit Free is the only release (TERAMATI).
RwTexture* CreateCarColourTexture(uint8 r, uint8 g, uint8 b);

// Layout pins for the structs these functions touch (canonical
// headers pin them too; repeated here so this TU fails loudly
// if a canonical layout ever drifts).
VALIDATE_SIZE(CFileLoader, 0x1);
VALIDATE_SIZE(CBaseModelInfo, 0x48);
VALIDATE_SIZE(CAtomicModelInfo, 0x48);
VALIDATE_SIZE(CClumpModelInfo, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBaseModelInfo, m_flags, 0x2C);
#pragma GCC diagnostic pop
