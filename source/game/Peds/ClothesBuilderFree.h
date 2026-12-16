#pragma once

#include "ClothesBuilder.h" // canonical RW layouts (RwRaster,
                            // RwTexture, RpClump, RpAtomic, ...)

// ClothesBuilderFree — the 8 free functions of the original
// Clothes/ClothesBuilder.cpp not yet reversed (ledger
// source_file_dwarf='Clothes/ClothesBuilder.cpp', status !=
// reversed; the 28 CClothesBuilder methods are already done in
// ClothesBuilder.cpp), reimplemented in ClothesBuilderFree.cpp
// from the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (disassembly/DWARF/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF carries no formal-parameter
// DIEs for these, so parameter names are INFERENSI from use;
// types/returns are from the mangled names + DWARF return type
// (absent DW_AT_type = void).
//
// Integration note: ClothesBuilder.cpp keeps file-static copies
// of RemoveTexturesCB/FindAtomicFromNameCB/GetAtomicWithName/
// ResolveClothesIDs/AddPlayerTexture for its own calls; this TU
// defines the original symbols. The two static-linkage callbacks
// are declared with asm labels carrying the original _ZL
// mangling but global binding (repo pattern for _ZL symbols).

// Callback payload for FindAtomicFromNameCB/GetAtomicWithName
// (TERAMATI: name at +0x00 read, atomic at +0x08 written;
// GetAtomicWithName stack-inits {name, nullptr}). The original
// struct name is BELUM TERBUKTI.
struct FindAtomicData {
    const char* name;  // 0x00
    RpAtomic* atomic;  // 0x08
};
VALIDATE_SIZE(FindAtomicData, 0x10);
VALIDATE_OFFSET(FindAtomicData, name, 0x0);
VALIDATE_OFFSET(FindAtomicData, atomic, 0x8);

// 0x541AB4, size 92, decl ClothesBuilder.cpp:123, void.
// RwImageCreate(raster->width, raster->height, raster->depth),
// allocate pixels, copy raster in, RtPNGImageWrite(image, name),
// tail RwImageDestroy(image). No null checks anywhere
// (TERAMATI quirk: a failed create flows straight through).
void WriteRaster(RwRaster* raster, const char* name);

// 0x541BD0, size 300, decl ClothesBuilder.cpp:303, RpClump*.
// Pre-instances a clump by round-tripping it through the
// streaming buffer: FlushChannels, RwFrameScale(frame, {0,0,0},
// 0) (zero scale, TERAMATI quirk), camera begin/end update
// around RpClumpForAllAtomics(InstanceAtomicCB), write the
// clump to a memory stream over ms_pStreamingBuffer[0]
// (size ms_streamingBufferSize << 12; stream field +0x10
// zeroed first), RpClumpDestroy the original unconditionally,
// then read it back (RwStreamFindChunk 0x10) and return the
// new clump or nullptr. Stream open types are the raw enum
// values 3/3 (write) and 3/1 (read), TERAMATI; enum names
// INFERENSI (memory/write, memory/read).
RpClump* PreInstanceClump(RpClump* clump);

// 0x541CFC, size 36, decl ClothesBuilder.cpp:292, RpAtomic*,
// static in the original (_ZL16InstanceAtomicCBP8RpAtomicPv).
// RpAtomicInstance(atomic); returns atomic (not the instance
// result), data ignored (TERAMATI).
RpAtomic* InstanceAtomicCB(RpAtomic* atomic, void* data)
    asm("_ZL16InstanceAtomicCBP8RpAtomicPv");

// 0x542C6C, size 44, decl ClothesBuilder.cpp:376, RwTexture*,
// static in the original (_ZL16RemoveTexturesCBP9RwTexturePv).
// RwTexDictionaryRemoveTexture(texture), RwTextureDestroy(
// texture), returns the (destroyed) texture, data ignored
// (TERAMATI quirk).
RwTexture* RemoveTexturesCB(RwTexture* texture, void* data)
    asm("_ZL16RemoveTexturesCBP9RwTexturePv");

// 0x543770, size 4, decl ClothesBuilder.cpp:869, void.
// Bare tail jump to RwTexDictionaryAddTexture (TERAMATI); its
// RwTexture* return is discarded by the void signature.
void AddPlayerTexture(RwTexDictionary* dict, RwTexture* texture);

// 0x543E7C, size 80, decl ClothesBuilder.cpp:1225, RpAtomic*.
// If strcasecmp(data->name, GetFrameNodeName(atomic->frame))
// == 0: data->atomic = atomic and return nullptr (stops the
// RpClumpForAllAtomics walk); else return atomic (TERAMATI).
RpAtomic* FindAtomicFromNameCB(RpAtomic* atomic, void* data);

// 0x543ECC, size 48, decl ClothesBuilder.cpp:1239, RpAtomic*.
// RpClumpForAllAtomics(clump, FindAtomicFromNameCB,
// &{name, nullptr}); returns the found atomic or nullptr.
RpAtomic* GetAtomicWithName(RpClump* clump, const char* name);

// 0x546598, size 68, decl ClothesBuilder.cpp:3138, void.
// For each clothesIDs entry (0x889F38, stride 0x10, name at
// +0x00, hash at +0x08) until a null name: hash =
// CKeyGen::GetUppercaseKey(name). Re-running recomputes every
// hash (TERAMATI; no already-resolved guard here).
void ResolveClothesIDs();
