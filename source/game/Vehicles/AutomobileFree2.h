#pragma once

#include "Automobile.h" // canonical CAutomobile + RwObject/RpMaterial fwd

// AutomobileFree2 — the 2 free (non-member) ledger symbols whose
// DWARF source file is Vehicles/Automobile.cpp, left unmapped by
// the CAutomobile batch: GetCurrentAtomicObjectCB (declared in
// Automobile.h, where Automobile.cpp's call sites use it) and
// DisableMatFx. Reimplemented in AutomobileFree2.cpp from the
// arm64 disassembly + DWARF of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs arm64-v8a copy in samptest).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF line info / disassembly / relocations / symtab) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
// - GetCurrentAtomicObjectCB tests only bit 2 (0x04) of the byte
//   at RwObject+0x02 (the RenderWare flags byte; rpATOMICRENDER
//   INFERENSI — Automobile.cpp clears that same byte on the
//   object this callback finds). It always returns the object
//   itself, matched or not, and writes through data unchecked
//   on a match (data is never null-checked).
// - DisableMatFx ignores its void* data argument entirely and
//   returns the material, not RpMatFXMaterialSetEffects' result.

// 0x66E4F0, size 16, DWARF Automobile.cpp:167. Declared in
// Automobile.h: RwObject* GetCurrentAtomicObjectCB(RwObject*,
// void*). If (flags byte at +0x02) & 0x04, *(RwObject**)data =
// object; returns object either way.

// 0x673B6C, size 40, DWARF Automobile.cpp:3888.
// RpMatFXMaterialSetEffects(material, 0); return material.
RpMaterial* DisableMatFx(RpMaterial* material, void* data);
