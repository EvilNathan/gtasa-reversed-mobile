#pragma once

#include "Shadows.h" // CStaticShadow / CPolyBunch / CShadows (canonical)

// CStaticShadow — original in Renderer/Shadows.cpp (DWARF decl
// Renderer/Shadows.h:104, size 0x50; Free declared Shadows.h:129,
// defined Shadows.cpp:3902). The layout, CPolyBunch and the
// CShadows::pEmptyBunchList head are canonical in
// Renderer/Shadows.h and reused here, not redefined. This TU
// implements the single ledger CStaticShadow symbol from the
// arm64 disassembly of the locked target: Free (0x6DD96C,
// 48 bytes). Status: reversed, NOT verified on device. Claims
// are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Shadows.h still documents Free as "external 0x6DD96C";
//   it is defined in StaticShadow.cpp now.
// - Shadows.cpp declares ext_staticShadowFree with an
//   asm-label for _ZN13CStaticShadow4FreeEv (declaration only,
//   so no duplicate symbol) and carries a static freeBunches()
//   replica that splices in the opposite store order (walk to
//   the tail first, then store the head). Final list state is
//   the same for a well-formed acyclic chain; Free() itself
//   stores the head before walking (see below).
// - tests/collision_stubs.cpp has no stub for
//   _ZN13CStaticShadow4FreeEv (checked by mangled name).
//
// Quirks preserved (TERAMATI):
// - Free() splices the whole pFirstBunch chain onto the FRONT
//   of CShadows::pEmptyBunchList, chain order preserved, old
//   empty list appended after the chain's tail.
// - Store order: the old head is saved, pEmptyBunchList is
//   overwritten with pFirstBunch BEFORE the tail walk, and
//   only then is tail->pNext set to the saved old head.
// - Only ID (0x00) and pFirstBunch (0x08) are cleared (one
//   stp xzr,xzr), and that happens even when pFirstBunch was
//   already null. Every other field (TimeAdded, Coors,
//   Forward/Side, ShadowDepth, TextureScale, pTex, Brightness,
//   Type, Red/Green/Blue, UpdatedThisFrame, bRendered,
//   bFromTree, lightingMult) keeps its stale value.
// - ID is never tested: a shadow with ID == 0 but a non-null
//   chain still splices the chain. A second Free() is a list
//   no-op only because pFirstBunch is null by then.
// - No null-this check (first instruction dereferences
//   this+0x08) and no cycle/alias guard: a cyclic chain loops
//   forever, and if the old empty-list head already points
//   into the freed chain, tail->pNext = old head closes a
//   cycle in the empty list.

VALIDATE_SIZE(CStaticShadow, 0x50);
VALIDATE_OFFSET(CStaticShadow, ID, 0x0);
VALIDATE_OFFSET(CStaticShadow, pFirstBunch, 0x8);
VALIDATE_OFFSET(CStaticShadow, TimeAdded, 0x10);
VALIDATE_OFFSET(CStaticShadow, Coors, 0x14);
VALIDATE_OFFSET(CStaticShadow, ForwardX, 0x20);
VALIDATE_OFFSET(CStaticShadow, ForwardY, 0x24);
VALIDATE_OFFSET(CStaticShadow, SideX, 0x28);
VALIDATE_OFFSET(CStaticShadow, SideY, 0x2C);
VALIDATE_OFFSET(CStaticShadow, ShadowDepth, 0x30);
VALIDATE_OFFSET(CStaticShadow, TextureScale, 0x34);
VALIDATE_OFFSET(CStaticShadow, pTex, 0x38);
VALIDATE_OFFSET(CStaticShadow, Brightness, 0x40);
VALIDATE_OFFSET(CStaticShadow, Type, 0x42);
VALIDATE_OFFSET(CStaticShadow, Red, 0x43);
VALIDATE_OFFSET(CStaticShadow, Green, 0x44);
VALIDATE_OFFSET(CStaticShadow, Blue, 0x45);
VALIDATE_OFFSET(CStaticShadow, UpdatedThisFrame, 0x46);
VALIDATE_OFFSET(CStaticShadow, bRendered, 0x47);
VALIDATE_OFFSET(CStaticShadow, bFromTree, 0x48);
VALIDATE_OFFSET(CStaticShadow, lightingMult, 0x49);
VALIDATE_SIZE(CPolyBunch, 0x70);
VALIDATE_OFFSET(CPolyBunch, pNext, 0x58);
