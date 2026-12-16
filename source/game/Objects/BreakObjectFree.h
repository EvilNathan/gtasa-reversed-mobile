#pragma once

#include "ProcObjects.h" // canonical BreakInfo_t / RwTexture

// BreakObjectFree — the 8 free functions of the original
// Objects/BreakObject.cpp not yet reversed (ledger
// source_file_dwarf='Objects/BreakObject.cpp', status !=
// reversed; BreakObject_c/BreakManager_c already live in
// ProcObjects.h/.cpp), reimplemented in BreakObjectFree.cpp
// from the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified; the copy read was the merged-jniLibs build output,
// as the jniLibs source copy no longer hashes to the lock).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI. Parameter
// names are INFERENSI (DWARF carries no formal parameters for
// these); signatures, return types, decl lines and layouts
// are TERAMATI (DWARF / disassembly / relocations).
//
// These are the RenderWare RpGeometry plugin callbacks for the
// breakable-object payload: an 8-byte slot at
// object + g_BreakablePlugin holding a BreakInfo_t*. Only the
// constructor/destructor guard the offset (>= 1); the stream
// callbacks and Transfer dereference it unchecked, so offset
// 0/-1 (unregistered / failed attach) is a wild access there
// (quirk TERAMATI).

struct RwStream; // RenderWare, incomplete here
struct RpAtomic; // RenderWare, incomplete here

using RwBool = int32; // bacore.h, DWARF return type below

// BreakObject.cpp:195, libGTASA+0xC326F0, RwInt32 (DWARF).
// Zero-initialised (.bss), NOT -1: before PluginAttach runs
// the offset is 0 and ctor/dtor skip their slot (TERAMATI).
extern int32 g_BreakablePlugin;

// 0x539370, size 28, decl BreakObject.cpp:202. If the plugin
// offset is >= 1, zero the slot; offsets 0 and negative leave
// the object untouched. Returns the object either way. The
// two int32 args (plugin id / size, INFERENSI) are ignored.
void* BreakableConstructor(void* object, int32, int32);

// 0x53938C, size 124, decl BreakObject.cpp:218. If offset
// >= 1 and the slot is non-null: RwTextureDestroy every
// non-null pTexture[i] for i < numGroups (numGroups and the
// pTexture array pointer are reloaded every iteration,
// TERAMATI), then operator delete (NOT delete[], although
// StreamRead allocated with new[] — mismatch quirk TERAMATI)
// the BreakInfo_t. The slot is NOT cleared. Returns object.
void* BreakableDestructor(void* object, int32, int32);

// 0x539408, size 256, decl BreakObject.cpp:258. Writes the
// slot itself first (8 bytes, the raw pointer), then, if
// non-null, the whole 0x60 BreakInfo_t (pointers and padding
// included) and the arrays in field order: verts (12/vert),
// texCoords (8/vert), preLitCols (4/vert), vtxIndices
// (6/tri), groupId (2/tri), texNames (32/group),
// texMaskNames (32/group), matCols (12/group). The pTexture
// array is not written. Every RwStreamWrite result is
// ignored; returns the stream. No offset guard.
RwStream* BreakableStreamWrite(RwStream* stream, int32,
                               const void* object, int32, int32);

// 0x539508, size 4, decl BreakObject.cpp:309. Empty body
// (single ret): endianness is not swapped on this build.
void SwapEndianness(BreakInfo_t* info);

// 0x53950C, size 600, decl BreakObject.cpp:331. Reads only
// 4 bytes into the 8-byte slot (32-bit-pointer legacy quirk,
// asymmetric with StreamWrite's 8; the slot's high bytes
// keep their previous value, so a stale high half makes the
// slot "non-null" even when the stream stored 0). If the
// slot is then non-null: reads a 0x34-byte 32-bit-layout
// header (version/numVerts/numTris/numGroups are the only
// fields used), allocates ONE operator new[] block —
// BreakInfo_t (0x60) followed by verts, texCoords,
// preLitCols, vtxIndices, groupId, texNames, texMaskNames,
// matCols and finally the pTexture array — points the slot
// and every array field into it, reads the arrays in that
// order (results ignored), then RwTextureRead(texNames[i],
// texMaskNames[i][0] ? texMaskNames[i] : nullptr) per group
// into pTexture[i]. BreakInfo_t padding stays uninitialised.
// Returns the stream. No offset guard.
RwStream* BreakableStreamRead(RwStream* stream, int32,
                              void* object, int32, int32);

// 0x539764, size 36, decl BreakObject.cpp:524. Returns 0x60
// if the slot is non-null, else 4 — the arrays StreamWrite
// actually emits are not counted (quirk TERAMATI). No
// offset guard.
int32 BreakableStreamGetSize(const void* object, int32, int32);

// 0x539788, size 32, decl BreakObject.cpp:537. Copies the
// slot from src's geometry (RpAtomic+0x30, TERAMATI) to
// dst's geometry; src keeps its pointer, so both atomics
// then own the same BreakInfo_t (double-destroy risk, quirk
// TERAMATI). No null or offset checks.
void BreakableTransfer(RpAtomic* src, RpAtomic* dst);

// 0x5397A8, size 156, decl BreakObject.cpp:548. Registers
// the 8-byte RpGeometry plugin 0x0253F2FD with the ctor/dtor
// above and a null copy callback, storing the offset in
// g_BreakablePlugin (no -1 preset, TERAMATI). Offset -1
// returns 0; a negative RpGeometryRegisterPluginStream
// result resets the offset to -1 and returns 0 (the plugin
// itself stays registered); otherwise returns
// g_BreakablePlugin != -1, so a valid offset of 0 reports
// success while ctor/dtor still skip the slot.
RwBool BreakablePluginAttach();
