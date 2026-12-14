#pragma once

#include "../../core/Types.h"

// List_c / ListItem_c — canonical owner (original Effects/fxList.h,
// ListItem_c decl line 70, List_c decl line 102; bodies in
// Effects/fxList.cpp). All 16 ledger List_c symbols reimplemented in
// FxList.cpp from the arm64 disassembly at 0x43D7C4..0x43D9F4 of the
// locked target build (sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): neither class has a vtable.
// ListItem_c is 0x10 (m_prev 0x00, m_next 0x08); List_c is 0x18
// (m_head 0x00, m_tail 0x08, m_numItems 0x10, tail padding 0x14).
// ListItem_c ctor/dtor (0x43D7B8/0x43D7C0) are a separate ledger
// class, NOT part of this batch: declared here, bodies external
// (ctor zeroes both links, dtor is empty — TERAMATI at those
// addresses, for whoever reverses that class).
//
// QUIRKS preserved (TERAMATI):
// - AddItem/AppendItem/InsertAfterItem/InsertBeforeItem return the
//   OLD m_numItems; RemoveItem likewise. RemoveAll returns 0.
// - InsertAfterItem/InsertBeforeItem search from m_head for the
//   target; if it is not found (or is nullptr) nothing is inserted
//   but m_numItems is STILL incremented and the old count returned.
// - RemoveItem/RemoveHead/RemoveTail do not clear the removed
//   item's m_prev/m_next, and RemoveItem does not check membership.
// - RemoveAll only zeroes head/tail/count; items are untouched.
// - The destructor does nothing: items are neither unlinked nor
//   deleted.
// - RemoveTail dereferences the new tail unconditionally, so
//   removing the sole item dereferences nullptr (crash in the
//   original; preserved as written, not guarded).
// - RemoveHead on an inconsistent list (head != tail but
//   head->m_next == nullptr) leaves m_tail stale.
// - GetPrev ignores `this` and dereferences its argument.
// - GetItemOffset: nonzero first arg walks m_next from m_head,
//   zero walks m_prev from m_tail; offset < 1 returns head/tail
//   itself; walking past the end returns nullptr. The parameter
//   name/meaning is INFERENSI from that behaviour.
//
// CONFLICTS / DEDUPE for the coordinator (do not include together):
// - Duplicate List_c/ListItem_c definitions exist in
//   Core/Interior.h, Objects/ProcObjects.h, Fx/Fx.h,
//   Peds/IKChain.h and Peds/BoneNode.h.
//   This header is the canonical owner; replace those definitions
//   with an include of this file at integration.
// - Peds/BoneNode.h declares AddItem/RemoveAll as returning void;
//   the original returns the old count / 0 in w0 (TERAMATI), so
//   int32 here is correct and callers ignoring it are unaffected.

class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();  // 0x43D7B8, external (separate ledger class)
    ~ListItem_c(); // 0x43D7C0 (D1/D2), external
};
VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

class List_c {
public:
    ListItem_c* m_head;  // 0x00
    ListItem_c* m_tail;  // 0x08
    int32 m_numItems;    // 0x10
    // 0x14..0x17 tail padding

    List_c();  // 0x43D7C4 (C1/C2)
    ~List_c(); // 0x43D7D0 (D1/D2)

    int32 AddItem(ListItem_c* item);     // 0x43D7D4, prepends
    int32 RemoveItem(ListItem_c* item);  // 0x43D804
    ListItem_c* RemoveHead();            // 0x43D840
    int32 RemoveAll();                   // 0x43D884
    int32 GetNumItems();                 // 0x43D894
    int32 AppendItem(ListItem_c* item);  // 0x43D89C, appends
    // 0x43D8CC: insert item after target (searched from head)
    int32 InsertAfterItem(ListItem_c* item, ListItem_c* target);
    // 0x43D918: insert item before target (searched from head)
    int32 InsertBeforeItem(ListItem_c* item, ListItem_c* target);
    ListItem_c* RemoveTail();            // 0x43D964
    ListItem_c* GetTail();               // 0x43D98C
    ListItem_c* GetPrev(ListItem_c* item); // 0x43D994
    // 0x43D99C: walk `offset` links from head (fromHead != 0,
    // following m_next) or from tail (fromHead == 0, m_prev)
    ListItem_c* GetItemOffset(uint8 fromHead, int32 offset);
};
VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_head, 0x0);
VALIDATE_OFFSET(List_c, m_tail, 0x8);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);
