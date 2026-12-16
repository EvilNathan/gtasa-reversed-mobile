#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (m_posn)

// C2dEffect -- original Renderer/2dEffect.cpp (DWARF decl
// Renderer/2dEffect.h:441, byte_size 0x40). The 4 ledger
// C2dEffect symbols are reimplemented in 2dEffect.cpp from the
// arm64 disassembly of the locked target build. Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF): m_posn CVector +0x00, m_type uint8 +0x0C,
// attr union +0x10 size 0x30 (members l/p/q/i/e/rs/t/c/es of
// types CLightAttr/CParticleAttr/CPedQueueAttr/CInteriorAttr/
// CEntryExitAttr/CRoadsignAttr/CTriggerPointAttr/
// CCoverPointAttr/CEscalatorAttr, TERAMATI names/offsets only).
// The attr member types are not defined here (none of the 4
// functions touches attr), so attr stays raw bytes; defining
// the union members is BELUM TERBUKTI work for whoever
// reverses a function that reads them. DWARF also declares
// C2dEffect::Shutdown() (2dEffect.h:444) but no such symbol
// exists in the binary (TERAMATI nm) -- not declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): ModelInfo/ModelInfo.h,
// Peds/PedAttractor.h, Peds/PedAttractorManager.h and
// Core/Entity.cpp each define a competing layout-identical
// C2dEffect (m_posn/m_type/attr[0x30]) without the methods
// below, and Entity.cpp defines CRoadsignAttrFlags as
// { uint16 flags; } aggregate-initialised from a raw uint16.
// This header is the canonical one for the class; those
// definitions must be replaced by including it (Entity.cpp's
// CRoadsignAttrFlags{flags} construction then needs the
// bitfields filled instead).

// CRoadsignAttrFlags (DWARF 2dEffect.h:326, byte_size 0x02):
// three 2-bit uint16 bitfields at bits 0-1 / 2-3 / 4-5
// (DWARF bit_offset 0x0E/0x0C/0x0A in old MSB-relative form,
// TERAMATI; confirmed by the flag helpers' shifts). Bits 6-15
// are padding and ignored by every helper (TERAMATI).
struct CRoadsignAttrFlags {
    uint16 nNumLines : 2;   // bits 0-1
    uint16 nNumLetters : 2; // bits 2-3
    uint16 nPaletteID : 2;  // bits 4-5
};

VALIDATE_SIZE(CRoadsignAttrFlags, 0x2);

class C2dEffect {
public:
    CVector m_posn;   // 0x00
    uint8 m_type;     // 0x0C
    char m_pad0D[3];  // 0x0D
    uint8 attr[0x30]; // 0x10, union l/p/q/i/e/rs/t/c/es (raw)

    // 0x6C0C68, bool (DWARF). Registers the RpGeometry plugin
    // (size 8, id 0x253F2F8) and its stream callbacks, stores
    // the plugin offset in g2dEffectPluginOffset, returns
    // offset != -1. Quirks TERAMATI: the stream registration
    // runs unconditionally (even when the offset is -1) and
    // its return value is ignored; the global is re-read for
    // the return value after the stream call.
    static bool PluginAttach();

    // 0x6C1354 / 0x6C1374 / 0x6C1398, uint16 (DWARF). Decode
    // one 2-bit field each; code 0 wraps to the maximum for
    // lines (4) and letters (16), palette is the identity
    // (all 4 inputs per field TERAMATI, exhaustive).
    static uint16 Roadsign_GetNumLinesFromFlags(
        CRoadsignAttrFlags flags);
    static uint16 Roadsign_GetNumLettersFromFlags(
        CRoadsignAttrFlags flags);
    static uint16 Roadsign_GetPaletteIDFromFlags(
        CRoadsignAttrFlags flags);
};

VALIDATE_SIZE(C2dEffect, 0x40);
VALIDATE_OFFSET(C2dEffect, m_posn, 0x0);
VALIDATE_OFFSET(C2dEffect, m_type, 0xC);
VALIDATE_OFFSET(C2dEffect, attr, 0x10);
