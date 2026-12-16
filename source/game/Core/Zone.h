#pragma once

#include "Zones.h" // CZone (canonical)

// CZone::GetTranslatedName — Core/zones.cpp in the original
// (DWARF Core/zones.h:124, public, returns GxtChar*). Its one
// ledger symbol (0x512058, 16 bytes) is reimplemented in
// Zone.cpp from the arm64 disassembly of the locked target
// build (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only after Farhan's
// real-device A/B test).
//
// Layout (TERAMATI, DWARF + disassembly): the canonical CZone
// definition already lives in Zones.h (DWARF zones.h:103,
// byte_size 0x20, no vtable: InfoLabel uint64 +0x00,
// TextLabel uint64 +0x08, x1/y1/z1/x2/y2/z2 int16
// +0x10..+0x1A, ZoneInfoIndex uint16 +0x1C, ZoneType uint8
// +0x1E, Level uint8 +0x1F) and is reused here, not
// redefined. Zones.h declares no CZone methods, and C++
// cannot reopen the class, so GetTranslatedName is declared
// below as a free function with an explicit `self` and an
// asm label carrying the exact original mangled name.
// CONFLICT/integration note for the coordinator: GangWars.h
// carries a duplicate CZone/CZoneInfo definition (same
// layout, TERAMATI) — not merged here, and this header must
// not be included next to it. PlaceName.cpp reaches this
// function through an asm-labelled alias and
// tests/test_place_name.cpp still carries a strong stub for
// it; when Zones.h is deduped, move this declaration into
// CZone as a member (dropping `self`/asm label) and adjust
// the definition/callers/stub; the body does not change.
//
// GxtChar is uint16 in DWARF, spelled uint16 here (same as
// Core/Text.h). Quirks retained (TERAMATI, detail in
// Zone.cpp): the address of the 8-byte TextLabel field is
// passed to CText::Get as a plain char* key, so the label
// relies on NUL padding inside those 8 bytes; there is no
// null check on `this`.

// Full offset pinning (canonical header validates a subset).
VALIDATE_SIZE(CZone, 0x20);
VALIDATE_OFFSET(CZone, InfoLabel, 0x0);
VALIDATE_OFFSET(CZone, TextLabel, 0x8);
VALIDATE_OFFSET(CZone, x1, 0x10);
VALIDATE_OFFSET(CZone, y1, 0x12);
VALIDATE_OFFSET(CZone, z1, 0x14);
VALIDATE_OFFSET(CZone, x2, 0x16);
VALIDATE_OFFSET(CZone, y2, 0x18);
VALIDATE_OFFSET(CZone, z2, 0x1A);
VALIDATE_OFFSET(CZone, ZoneInfoIndex, 0x1C);
VALIDATE_OFFSET(CZone, ZoneType, 0x1E);
VALIDATE_OFFSET(CZone, Level, 0x1F);

// 0x512058, uint16* CZone::GetTranslatedName()
uint16* CZone_GetTranslatedName(CZone* self)
    asm("_ZN5CZone17GetTranslatedNameEv");
