#pragma once

#include "ES2Shader.h" // canonical RQVector (reused)

// RQVectorTemplate — the 2 ledger rows whose DWARF source
// file is RWMBR/SDK/rq/RQVector.h, reimplemented in
// RQVectorTemplate.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...):
//   SetGlobalColor(float, float, float, float)
//       _Z14SetGlobalColorffff, 0x248260, 88 bytes
//   emu_SetAltRTContrast(float x6)
//       _Z20emu_SetAltRTContrastffffff, 0x24FC04, 164 bytes
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Why these two rows carry RQVector.h (TERAMATI, DWARF):
// both bodies inline RQVector::Set(float p0, float p1,
// float p2, float p3) -> bool (RQVector.h:59, line 60 in
// the line table), so the ledger attributes them to that
// header. Their own declarations live elsewhere:
// SetGlobalColor at gl2toes2/EmuImmRendering.cpp:40
// (params r, g, b, a; Set called at :41) and
// emu_SetAltRTContrast at gl2toes2/EmuRenderTarget.cpp:346
// (params multR, multG, multB, addR, addG, addB, GLfloat;
// Set called at :348 and :349 INFERENSI for the second).
// RQVector itself (RQVector.h:11, size 0x10, union arr[4] /
// {x,y,z,w} / {r,g,b,a} at 0x00) is already defined
// canonically in ES2Shader.h and reused, not duplicated.
// That canonical copy has no Set member, so the .cpp folds
// Set's body into a local helper instead of editing the
// shared header; adding Set to ES2Shader.h is a coordinator
// dedupe option.
//
// RQVector::Set semantics (TERAMATI, both inlined copies):
// if all four components compare equal (fcmp chain,
// short-circuit), nothing is written and it returns false;
// otherwise all four are stored and it returns true.
// Quirks kept exactly: NaN counts as changed (fcmp
// unordered takes the b.ne path), while -0.0f == +0.0f
// counts as unchanged, so the stored sign bit survives a
// same-magnitude zero write.
//
// Behaviour:
// - SetGlobalColor: if GlobalColor.Set(r, g, b, a) changed
//   the value, GlobalColorDirty = true. On no change the
//   dirty flag is left exactly as it was (quirk: a stale
//   true stays true, a false stays false).
// - emu_SetAltRTContrast: usingGrading = false
//   unconditionally (TERAMATI: the byte store is scheduled
//   before the first Set branch, so even a no-change call
//   clears it — quirk), then contrastMult.Set(multR,
//   multG, multB, 1.0f) and contrastAdd.Set(addR, addG,
//   addB, 0.0f); the Set results are discarded. The forced
//   w components (1.0f / 0.0f) take part in the equality
//   check, so a w-only difference rewrites the whole
//   vector. Source order of the usingGrading store versus
//   the Set calls is BELUM TERBUKTI (compiler scheduling);
//   only the unconditional clear is TERAMATI.
//
// Globals (TERAMATI, DWARF + symtab; declared extern here,
// defined by their owning TUs — do not define them here):
//   GlobalColor      RQVector 0x8902EC .bss (0,0,0,0)
//                    EmuImmRendering.cpp:35
//   GlobalColorDirty bool     0x852139 .data, starts true
//                    EmuImmRendering.cpp:36
//   contrastMult     RQVector 0x852154 .data (1,1,1,1)
//                    EmuRenderTarget.cpp:30
//   contrastAdd      RQVector 0x891030 .bss (0,0,0,0)
//                    EmuRenderTarget.cpp:31
//   usingGrading     bool     0x891040 .bss
//                    EmuRenderTarget.cpp:38
//
// CONFLICTS for the coordinator:
// - EmuImmRendering.cpp / EmuRenderTarget.cpp define
//   GlobalColor / contrastMult / contrastAdd as float[4]
//   under the same symbol names; the RQVector declarations
//   below are the DWARF types. Same size/ABI, so linking
//   is unaffected, but the declarations disagree.
// - EmuImmRendering.h and EmuRenderTarget.h note these two
//   functions as external/separate rows; with this TU they
//   are defined here. tests/test_post_effects.cpp carries
//   a strong emu_SetAltRTContrast stub and
//   tests/collision_stubs.cpp a weak one: do not link the
//   strong stub together with this TU.

VALIDATE_SIZE(RQVector, 0x10);
VALIDATE_OFFSET(RQVector, arr, 0x00);

extern RQVector GlobalColor;
extern bool GlobalColorDirty;
extern RQVector contrastMult;
extern RQVector contrastAdd;
extern bool usingGrading;

void SetGlobalColor(float r, float g, float b, float a);
void emu_SetAltRTContrast(float multR, float multG,
                          float multB, float addR,
                          float addG, float addB);
