#pragma once

#include "RwClump.h" // canonical RwFrame (baframe.h, 0xC8) / RwObject /
                     // RwLLLink / RwLinkList / RwObjectHasFrame
                     // (batypehf.h, 0x28) layouts and RwBool, reused
                     // as-is; RwMatrixTag stays forward-declared there

// RwAsync — original RWMBR/SDK/src/basync.cpp (basync.h).
// All 5 ledger symbols of that TU (0x273758..0x273A1C)
// reimplemented in RwAsync.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI): RwFrame is opaque padding in
// ClothesBuilder.h, so the fields this TU touches are reached
// by byte offset in RwAsync.cpp (same pattern as RwFrame.cpp):
// object.privateFlags 0x03, object.parent 0x08,
// inDirtyListLink 0x10, modelling 0x20 (RwMatrixTag, 0x40),
// ltm 0x60 (RwMatrixTag, 0x40), objectList 0xA0 (RwLinkList),
// child 0xB0, next 0xB8. Attached objects are RwObjectHasFrame
// (RwClump.h): the objectList node is &object.lFrame (0x10) and
// the sync callback pointer is object.sync (0x20), called as
// sync(object) with the return value ignored. The engine dirty
// list head is the RwLinkList at RwEngineInstance + 0x168; its
// nodes are &root.inDirtyListLink, so the root frame is
// node - 0x10. Do not include RwFrame.h / RwMatrix.h next to
// this header: both redefine RwBool / RwOpCombineType
// (dedupe at integration).
//
// privateFlags bits (values TERAMATI, names INFERENSI from
// baframe.h): 0x01 hierarchy-sync-LTM, 0x02 hierarchy-sync-obj,
// 0x04 subtree-sync-LTM, 0x08 subtree-sync-obj, 0x10 static.
// The recurse helpers OR the inherited dirty mask with the
// frame's own privateFlags and pass the combined mask down to
// children (siblings each start from the parent's mask); the
// LTM of a frame is recomputed as
// RwMatrixMultiply(ltm, modelling, parent.ltm) iff the combined
// mask has bit 0x04. Roots copy modelling into ltm wholesale
// (all 0x40 bytes) iff their own bit 0x04 is set.
//
// Quirks preserved (TERAMATI): _rwFrameSyncDirty with root bit
// 0x01 clear syncs objects only (NoLTM walk) even when bit 0x04
// is set — no root LTM copy, no matrix work below; with bit
// 0x01 set it passes only (flags & 0x04) down, not the full
// byte, while _rwFrameSyncHierarchyLTM passes the full root
// privateFlags byte. Root flag stores in _rwFrameSyncDirty
// (flags & 0xF0) and _rwFrameSyncHierarchyLTM (flags & 0xFA)
// use the snapshot taken on entry, overwriting any privateFlags
// changes sync callbacks made to the root meanwhile; the
// recurse helpers instead re-read privateFlags before clearing
// (0xFB LTM-only, 0xF3 full, 0xF7 NoLTM), so callback changes
// there survive except the cleared bits. _rwFrameSyncDirty
// re-reads RwEngineInstance after a non-empty walk before
// resetting the dirty list head to self-linked, but uses the
// entry value when the list was already empty; it always
// returns TRUE. No null checks: _rwFrameSyncHierarchyLTM
// dereferences its frame, the matrix paths dereference
// object.parent, and object sync dereferences object.sync.
// List next pointers are fetched after each callback, so a
// callback that relinks the list changes the walk.
//
// Integration conflicts (do not edit those files from here):
// - RwCamera.cpp declares _rwFrameSyncDirty as void; TERAMATI
//   (DWARF) it returns RwBool here — fix there.
// - RwFrame.cpp declares _rwFrameSyncHierarchyLTM compatibly.
// - tests/collision_stubs.cpp may weak-stub functions here; the
//   strong definitions in RwAsync.cpp win.
//
// BELUM TERBUKTI: the exact privateFlags bit names and the
// RwGlobals field name at +0x168 (offsets/values TERAMATI).

// --- basync.cpp ------------------------------------------------------
// DWARF decl lines: Recurse 69, RecurseNoLTM 134,
// _rwFrameSyncDirty 274, LTMRecurse 313,
// _rwFrameSyncHierarchyLTM 360.
static void FrameSyncHierarchyRecurse(RwFrame* frame,
                                      int32 dirty);   // 0x27390C
static void FrameSyncHierarchyRecurseNoLTM(
    RwFrame* frame);                                 // 0x2739AC
RwBool _rwFrameSyncDirty();                          // 0x273758
static void FrameSyncHierarchyLTMRecurse(RwFrame* frame,
                                         int32 dirty); // 0x27389C
void _rwFrameSyncHierarchyLTM(RwFrame* frame);       // 0x273850
