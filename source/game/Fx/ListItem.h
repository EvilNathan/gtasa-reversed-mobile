#pragma once

#include "FxList.h"

// ListItem_c — bodies in ListItem.cpp; declaration and layout are
// owned by Fx/FxList.h (canonical owner, original Effects/fxList.h
// line 70, ctor declared line 79 — TERAMATI, DWARF) and reused here,
// not redefined. All 4 ledger ListItem_c symbols (C1/C2 ctor at
// 0x43D7B8, D1/D2 dtor at 0x43D7C0) reimplemented from the arm64
// disassembly of the locked target build (sha256 12527bfd...af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF byte_size 0x10; no vtable):
// m_prev 0x00, m_next 0x08 — declared and validated in FxList.h,
// re-validated below so this header stands on its own.
//
// QUIRKS preserved (TERAMATI):
// - The ctor is a single `stp xzr, xzr, [x0]`: both links are
//   zeroed unconditionally, overwriting whatever was there (e.g.
//   re-constructing a linked item silently drops its links; the
//   neighbours are not fixed up).
// - The dtor is a bare `ret`: it does NOT unlink the item, clear
//   m_prev/m_next, or touch the neighbours. Destroying a linked
//   item leaves stale pointers in the list and in the item.
//
// CONFLICTS / DEDUPE for the coordinator (do not include together):
// - Duplicate ListItem_c/List_c definitions exist in
//   Core/Interior.h, Objects/ProcObjects.h, Fx/Fx.h,
//   Fx/FxSystem.h, Peds/IKChain.h and Peds/BoneNode.h (all with
//   the same 0x10 layout and ctor/dtor declarations — TERAMATI by
//   inspection). FxList.h is the canonical owner; replace those
//   definitions with an include of FxList.h (or this header) at
//   integration. They were deliberately not merged here.
// - FxList.h still comments the ctor/dtor as "external (separate
//   ledger class)"; that comment is stale once ListItem.cpp is
//   integrated — update it there, not here.

VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);
