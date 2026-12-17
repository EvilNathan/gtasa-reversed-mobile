#pragma once

#include "../HUD/Font.h" // CFont / CSprite2d (canonical)

// FontFree2 — the 2 game-scope symbols whose DWARF source file
// is exactly 'AndNSight/C:/Projects/GTASANew/Code/Renderer/font.cpp'
// in the ledger (filter on source_file_dwarf, exact match; this
// is a different ledger string from 'Renderer/font.cpp', whose
// free functions live in FontFree.h): the two compiler-generated
// __cxx_global_array_dtor bodies for CFont's static CSprite2d
// arrays. Reimplemented in FontFree2.cpp from the arm64
// disassembly + DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF line info / disassembly / relocations / symtab) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 3rd exact-match ledger row, _GLOBAL__sub_I_font.cpp
// (0x23915C, size 228, scope=library), is NOT defined here: it
// is the compiler-generated static initializer, reproduced by
// defining the globals (owned by HUD/Font.cpp in this repo).
// For the record, TERAMATI from its disassembly/relocations, it
// constructs CFont::Sprite[0..2] in forward order
// (CSprite2d::CSprite2d 0x6ECC84, stride 0x08) and registers
// the plain array dtor below with __cxa_atexit, then constructs
// CFont::PS2Sprite[0..14] forward and registers the .4 array
// dtor. No other global in this TU is dynamically initialised
// (TERAMATI: the initializer touches nothing else).
//
// Shared globals are NOT redefined here: Sprite / PS2Sprite are
// defined in HUD/Font.cpp; FontFree2.cpp only references them
// through Font.h.
//
// Integration note: the plain '__cxx_global_array_dtor' name is
// also emitted (as a global) by other *Free/*Free2 TUs in this
// repo (WorldFree2, PadFree, ScriptFree, Effect2dFree); in the
// original each TU had its own local symbol. Dedupe/localise
// when linking all of them into one binary.

// 0x239094, size 52, DWARF line font.cpp:53 (the Sprite
// definition). Destroys CFont::Sprite[2], then Sprite[1], then
// Sprite[0] (tail call) via CSprite2d::~CSprite2d (0x6ECC8C),
// stride 0x08, reverse order (unrolled in the original).
// Invented name bound to the original symbol.
extern "C" void FontFree2GlobalArrayDtor()
    asm("__cxx_global_array_dtor.FontFree2");

// 0x2390C8, size 148, DWARF line font.cpp:54 (the PS2Sprite
// definition). Destroys CFont::PS2Sprite[14] down to
// PS2Sprite[0] (last one a tail call) via
// CSprite2d::~CSprite2d (0x6ECC8C), stride 0x08, reverse order
// (unrolled in the original; quirk: PS2Sprite[0], which no
// CFont function ever touches, is still constructed and
// destroyed like the rest).
extern "C" void FontFree2GlobalArrayDtor4()
    asm("__cxx_global_array_dtor.4.FontFree2");
