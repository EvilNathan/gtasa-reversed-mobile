#pragma once

// FxPrimBP_c — original decl Effects/fxPrim.h:64 (DWARF size
// 0x70), bodies Effects/fxPrim.cpp + Effects/fxLoad.cpp.
// All 6 ledger FxPrimBP_c rows are reimplemented in
// FxPrimBP.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...af11,
// verified): ctor C2 0x43E9C8, dtor D1/D2 0x43EA08, D0
// 0x43EA70, GetRWMatrix 0x43EA74, Load 0x559FB8.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF
// bool8 is spelled uint8 here (same ABI/mangling `h`, not
// bool `b`).
//
// The class layout is NOT redefined here: Fx/FxEmitter.h is
// the canonical owner (it also carries FxInfoManager_c,
// FxPrim_c, FxName32_t) and Fx/FxList.h owns List_c.
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// m_type 0x08 (int8), m_srcBlendId 0x09, m_dstBlendId 0x0A,
// m_alphaOn 0x0B (bool8), m_matVals_i16 0x10 (int16*),
// m_texturePtr..m_texturePtr4 0x18/0x20/0x28/0x30,
// m_txdIndex 0x38, m_particleList 0x40 (List_c, 0x18),
// m_fxInfoMan 0x58 (FxInfoManager_c, 0x18); size 0x70.
//
// QUIRKS preserved (TERAMATI):
// - Abstract base: the vtable (_ZTV10FxPrimBP_c, 0x50) has
//   all 8 slots (dtor D1/D0, Load, LoadTextures,
//   CreateInstance, Update, Render, FreePrtFromPrim)
//   pointing at __cxa_pure_virtual, ctor is protected and
//   only the C2 (base) symbol exists, D0 is a bare
//   `brk #1` trap. Load and the dtor are pure virtuals
//   with out-of-line bodies (called qualified / from
//   derived dtors). See CONFLICTS: FxEmitter.h spells the
//   virtuals non-pure, so this build also emits a C1 alias
//   and a deleting D0 the original does not have.
// - Ctor only constructs m_particleList and nulls the 4
//   texture pointers; m_type/blend/alpha, m_matVals_i16,
//   m_txdIndex and m_fxInfoMan are left uninitialised.
// - Dtor destroys textures 1-3 only (m_texturePtr4 leaks),
//   nulling each destroyed slot, then runs the
//   FxInfoManager_c dtor and the List_c dtor.
//   m_matVals_i16 is never freed.
// - GetRWMatrix: with m_matVals_i16 set, writes the 12
//   int16 values / 32767.0f into right/up/at/pos (the
//   flags/pad words are untouched); with it null, writes
//   an identity rotation and zero pos (flags/pads also
//   untouched). DWARF shows no return type (void,
//   INFERENSI) and x0 is left holding `this`; the header
//   declaration returns RwMatrixTag*, so the body returns
//   `this` reinterpreted to preserve that register state.
// - Load always returns 1 and ignores every ReadLine /
//   sscanf result and the FxInfoManager_c::Load result.
//   The second line is sscanf'd "%s %s" into the SAME
//   label buffer for both conversions. An identity matrix
//   line (exact float equality, so NaN counts as
//   non-identity) sets m_matVals_i16 = nullptr; anything
//   else pool-allocates 0x18 bytes at align 2 from
//   g_fxMan's FxMemoryPool_c (+0x100) and stores
//   (int16)(int32)(value * 32767.0f) per component,
//   leaking any previous allocation. Texture names 2-4
//   are only read for version >= 102. m_alphaOn /
//   m_srcBlendId / m_dstBlendId are truncated from int32
//   sscanf temporaries, in that file order.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxEmitter.h (included here) declares the
// FxPrimBP_c virtuals non-pure and GetRWMatrix as
// returning RwMatrixTag* and FxInfoManager_c::Load as
// returning uint8; the original has them pure / void /
// void (TERAMATI above). Fx/FxSystem.h and Fx/FxSystemBP.h
// carry their own abstract FxPrimBP_c stand-ins
// (m_fxInfoMan as uint8[0x18] / void* textures), and
// Fx/FxEmitter_c.h carries a minimal one. FxPrim_c pad
// conflict: FxEmitter.h's FxPrim_c has m_pad19[7] after
// m_enabled (0x18), which blocks FxEmitter_c's
// m_particleCount at 0x1C in the tail padding —
// FxEmitter_c.h's copy omits the pad; whichever FxPrim_c
// wins at integration must drop m_pad19. This class does
// not touch FxPrim_c beyond the CreateInstance signature.

#include "FxEmitter.h" // FxPrimBP_c layout (canonical)
#include "FxList.h"    // List_c (canonical)

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxPrimBP_c, 0x70);
VALIDATE_OFFSET(FxPrimBP_c, m_type, 0x8);
VALIDATE_OFFSET(FxPrimBP_c, m_srcBlendId, 0x9);
VALIDATE_OFFSET(FxPrimBP_c, m_dstBlendId, 0xA);
VALIDATE_OFFSET(FxPrimBP_c, m_alphaOn, 0xB);
VALIDATE_OFFSET(FxPrimBP_c, m_matVals_i16, 0x10);
VALIDATE_OFFSET(FxPrimBP_c, m_texturePtr, 0x18);
VALIDATE_OFFSET(FxPrimBP_c, m_texturePtr2, 0x20);
VALIDATE_OFFSET(FxPrimBP_c, m_texturePtr3, 0x28);
VALIDATE_OFFSET(FxPrimBP_c, m_texturePtr4, 0x30);
VALIDATE_OFFSET(FxPrimBP_c, m_txdIndex, 0x38);
VALIDATE_OFFSET(FxPrimBP_c, m_particleList, 0x40);
VALIDATE_OFFSET(FxPrimBP_c, m_fxInfoMan, 0x58);
#pragma GCC diagnostic pop
