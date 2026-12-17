#pragma once

#include "EffectPipesMBR.h" // _rpMatFXOpenGLAllInOneRenderCB;
                            // RpMatFXAtomicQueryEffects via
                            // RpMatFx.h (canonical)
#include "SkinMBR.h"        // RpSkinType / SkinGlobals /
                            // _rpSkinGlobals /
                            // _rpSkinOpenGLPipelineCreate
                            // (canonical)

// SkinMBRMatFx — original
// RWMBR/SDK/plugin/skin2/mbr/skinmbrmatfx.cpp (2 ledger
// functions, 0x25CA20..0x25CAE4), reimplemented in
// SkinMBRMatFx.cpp from the arm64 disassembly + DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI): the pipelines live in
// _rpSkinGlobals.platform.pipelines[4] (SkinGlobals 0x70,
// platform at +0x38, pipelines at platform+0x00; canonical
// definition + VALIDATEs in RpSkin.h). Only pipelines[0]
// (generic) and pipelines[1] (MatFX) are ever filled here;
// [2]/[3] are zeroed and stay null, so a toon skin never
// gets a toon pipeline from this TU. RpAtomic's pipeline
// slot (RxPipeline* at +0xA0, size 0xA8) is reached by byte
// offset because the canonical RpAtomic (Peds/
// ClothesBuilder.h, via RpSkin.h) leaves it in padding.
//
// Quirks (TERAMATI, kept as-is):
// - _rpSkinPipelinesCreate never reads its flags argument.
//   It zeroes all four pipeline slots (without destroying
//   any previous pipelines), creates the generic pipeline
//   (rpSKINTYPEGENERIC, no render callback) and the MatFX
//   pipeline (rpSKINTYPEMATFX,
//   _rpMatFXOpenGLAllInOneRenderCB), stores both results
//   even when creation returned null, and always returns 1.
// - _rpSkinPipelinesAttach: rpSKINTYPEGENERIC attaches
//   pipelines[0] and rpSKINTYPEMATFX attaches pipelines[1]
//   directly, with no plugin/effects check at all. Every
//   other type value (rpNASKINTYPE, rpSKINTYPETOON, or
//   garbage) attaches pipelines[1] only when
//   RpAtomicGetPluginOffset(0x120) >= 1 (signed compare:
//   both -1 and 0 fall back, unlike the != -1 checks in
//   rpskin.cpp) AND RpMatFXAtomicQueryEffects(atomic) != 0
//   (short-circuit: the query is skipped when the offset
//   check fails); otherwise pipelines[0]. The chosen slot
//   is written to atomic+0xA0 even when null, and the
//   atomic itself is returned; no null checks anywhere.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RpSkin.cpp declares both functions compatibly
//   (RwBool(uint32), RpAtomic*(RpAtomic*, RpSkinType));
//   those declarations should be replaced by an include of
//   this header. RpAtomicGetPluginOffset is declared in
//   the .cpp; its canonical declaration is RwClump.h:277.
// - tests/collision_stubs.cpp weak-stubs both names; the
//   strong definitions here win where linked.
//
// BELUM TERBUKTI: the parameter name of the ignored flags
// argument (DWARF carries no parameter names for these two
// functions; "flags" is INFERENSI from the rpskin.cpp call
// site) and the exact source spelling of the type switch.

RwBool _rpSkinPipelinesCreate(uint32 flags); // 0x25CA20
RpAtomic* _rpSkinPipelinesAttach(RpAtomic* atomic,
                                 RpSkinType type); // 0x25CA78
