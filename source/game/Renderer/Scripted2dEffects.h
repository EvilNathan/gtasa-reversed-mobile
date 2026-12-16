#pragma once

#include "../../core/Types.h"
#include "../ModelInfo/ModelInfo.h" // C2dEffect (size 0x40)
#include "../Task/TaskComplexUseClosestFreeScriptedAttractor.h"
    // CEffectUserList (size 0x24)
#include "../Task/TaskComplexUsePairedAttractor.h"
    // CScriptedEffectPair/CScriptedEffectPairs (0x24/0x94)

// CScripted2dEffects -- original in Renderer/2dEffect.cpp
// (DWARF decl Renderer/2dEffect.h:760, byte_size 0x01:
// static-only). All 7 ledger symbols reimplemented in
// Scripted2dEffects.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...):
// Save 0x582958, Load 0x58295C, Init 0x6C08A4,
// AddScripted2DEffect 0x6C0A90, ReturnScripted2DEffect
// 0x6C0B64, GetEffectPairs 0x6C0BD8, GetIndex 0x6C0C18.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Statics (DWARF types; BSS addresses TERAMATI, contiguous
// in this order, which also confirms every element size):
//   ms_activated             bool[64]              0xCC0A04
//   ScriptReferenceIndex     UInt16[64]            0xCC0A44
//   ms_effectSequenceTaskIDs int[64]               0xCC0AC4
//   ms_userLists             CEffectUserList[64]   0xCC0BC4
//   ms_effects               C2dEffect[64]         0xCC14C8
//   ms_effectPairs           CScriptedEffectPairs[64]
//                                                  0xCC24C8
//   ms_useAgainFlags         bool[64]              0xCC49C8
//   ms_radii                 float[64]             0xCC4A08
// Note ms_activated/ms_useAgainFlags are bool[64], not
// uint8[64] (DWARF 2dEffect.h:773/780, TERAMATI).
//
// Quirks kept (TERAMATI):
// - Save/Load are bare `ret`: they save/load nothing.
// - Init sets ScriptReferenceIndex[i] = 1 (not 0) and
//   ms_radii[i] = -1.0f, flushes every user list / effect
//   pairs entry, zeroes ms_activated/ms_useAgainFlags and
//   memsets ms_effectSequenceTaskIDs to 0xFF (-1), but
//   never touches ms_effects (stale effects survive Init).
//   Pad bytes inside CEffectUserList/CScriptedEffectPair
//   are likewise untouched by the flushes.
// - AddScripted2DEffect takes the first inactive slot,
//   flushes its user list/pairs, sets its sequence task
//   id to -1, clears its use-again flag and stores the
//   radius; it does not touch ScriptReferenceIndex[i] or
//   ms_effects[i]. Returns -1 when all 64 are active.
// - ReturnScripted2DEffect has no bounds check: it clears
//   ms_activated[index] first, then tail-calls
//   GetPedAttractorManager()->RemoveEffect(
//       &ms_effects[index]) and discards the result.
// - GetIndex returns 0 -- not -1 -- for an effect that is
//   not in ms_effects (misaligned, out of range or
//   nullptr): the final csinc yields (-1)+1 on the
//   not-found path (0x6C0C44..0x6C0C4C, TERAMATI), so
//   "not scripted" is indistinguishable from index 0 and
//   callers testing `< 0` never take that branch.
// - GetEffectPairs likewise returns &ms_effectPairs[-1]
//   (0x94 bytes before the array), not nullptr, for a
//   non-scripted effect. Dereferencing it is the caller's
//   problem, exactly as in the original.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - C2dEffect/CEffectUserList/CScriptedEffectPairs are
//   reused from the headers above (their only current
//   definitions); in the original all three live in
//   Renderer/2dEffect.h, so they should eventually move
//   here and the Task headers include this header instead
//   of the other way round. Peds/PedAttractorManager.h
//   defines a competing C2dEffect and must not be
//   included in the same TU as ModelInfo/ModelInfo.h;
//   the .cpp therefore reaches CPedAttractorManager::
//   RemoveEffect / GetPedAttractorManager via asm labels.
// - Scripts/TheScripts.cpp has a local CScripted2dEffects
//   stub declaring ms_activated as uint8[64] (DWARF says
//   bool[64]); Peds/AttractorScanner.cpp and the Task
//   TUs reach the statics/methods via asm-labelled
//   aliases. Same symbols, so this links, but those
//   declarations must be replaced by this header.
// - Comments in Peds/PedAttractorManager.cpp and
//   Task/TaskComplexUseEffect.cpp assume GetIndex is
//   negative for non-scripted effects; the disassembly
//   above shows it returns 0 (see quirk note).

class CScripted2dEffects {
public:
    enum { MAX_NUM_SCRIPTED_EFFECTS = 64 }; // 2dEffect.h:764

    // Declared in DWARF (2dEffect.h:769/770) but no symbol
    // in the binary: declared only, NOT implemented.
    CScripted2dEffects();
    ~CScripted2dEffects();

    static bool ms_activated[MAX_NUM_SCRIPTED_EFFECTS];
    static uint16 ScriptReferenceIndex[MAX_NUM_SCRIPTED_EFFECTS];
    static int32 ms_effectSequenceTaskIDs[MAX_NUM_SCRIPTED_EFFECTS];
    static CEffectUserList ms_userLists[MAX_NUM_SCRIPTED_EFFECTS];
    static C2dEffect ms_effects[MAX_NUM_SCRIPTED_EFFECTS];
    static CScriptedEffectPairs
        ms_effectPairs[MAX_NUM_SCRIPTED_EFFECTS];
    static bool ms_useAgainFlags[MAX_NUM_SCRIPTED_EFFECTS];
    static float ms_radii[MAX_NUM_SCRIPTED_EFFECTS];

    // First inactive slot index, or -1 when full.
    static int32 AddScripted2DEffect(float radius); // 0x6C0A90
    static void ReturnScripted2DEffect(int32 index); // 0x6C0B64
    // &ms_effectPairs[-1] when not scripted (quirk above).
    static const CScriptedEffectPairs& GetEffectPairs(
        const C2dEffect* effect); // 0x6C0BD8
    // 0 when not scripted (quirk above), else 0..63.
    static int32 GetIndex(const C2dEffect* effect); // 0x6C0C18
    static void Init(); // 0x6C08A4
    static void Save(); // 0x582958, empty in the original
    static void Load(); // 0x58295C, empty in the original
};

VALIDATE_SIZE(CScripted2dEffects, 0x1);
