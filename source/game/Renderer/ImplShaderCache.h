#pragma once

#include "../../core/Types.h"

// ImplShaderCache — original
// RWMBR/SDK/gl2toes2/ImplShaderCache.cpp. All 7 ledger game
// symbols of that TU (0x2547F8..0x2549B4) are reimplemented
// in ImplShaderCache.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// A flat registry of up to 1200 shader flag words, loaded
// at startup from "scache.txt" (one hex value per line).
// 0 is the empty-slot marker, so flag 0 can never register.
//
// CONFLICTS / DEDUPE for the coordinator (same mangling and
// ABI, so every TU still links against the definitions
// here; local declarations can be dropped for this header):
// - EmuShader.cpp declares InitShaderCache / RegisterShader
//   locally in namespace emuext (asm-labelled).
// - tests/test_emu_shader.cpp defines strong asm-labelled
//   stubs for InitShaderCache / RegisterShader; they will
//   duplicate-symbol once ImplShaderCache.cpp joins the
//   library and must become weak or be removed.
// - tests/collision_stubs.cpp has weak inert stubs for
//   RegisterShader / InitShaderCache; the strong
//   definitions here win.
//
// Quirks preserved (TERAMATI, see ImplShaderCache.cpp):
// RegisterShader and UpdateShaderCache are empty no-ops
// (single ret) — only InternalRegisterShader actually
// registers; InitShaderCache does not clear the registry
// or count first, so it appends to any existing entries;
// its sscanf result is ignored and flag is re-zeroed each
// line, so an unparseable line tries to register 0 (a
// no-op); a duplicate sitting behind an empty slot is
// inserted again, because the scan stops at the first
// empty slot; dirtyCache is set on every insert during
// load and cleared only after the file is closed (and
// left untouched when the file cannot be opened);
// ShaderSort is a wrapping unsigned subtraction cast to
// int, so it is not a valid total order for flag words
// more than 2^31 apart.

// TU globals (names/types/decl lines TERAMATI via DWARF;
// addresses/sizes TERAMATI from symtab; all .bss, so
// zero-initialised).
extern uint32 regShaders[1200]; // ImplShaderCache.cpp:24, 0x8919D8
extern bool dirtyCache;         // :25, 0x892C98
extern int32 curNumShaders;     // :26, 0x892C9C

static_assert(sizeof(regShaders) == 0x12C0, "regShaders size");
static_assert(sizeof(dirtyCache) == 1, "dirtyCache size");
static_assert(sizeof(curNumShaders) == 4, "curNumShaders size");

void InitShaderCache();                    // 0x2547F8 (:30)
void InternalRegisterShader(uint32 flags); // 0x254928 (:58)
void RegisterShader(uint32 flags);         // 0x254980 (:74)
uint32* GetRegisteredShaders();            // 0x254984 (:96)
int32 GetRegisteredShaderCount();          // 0x254990 (:100)
int32 ShaderSort(const void* A,
                 const void* B); // 0x2549A0 (:104)
void UpdateShaderCache();        // 0x2549B0 (:108)
