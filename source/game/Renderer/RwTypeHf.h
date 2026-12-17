#pragma once

#include "../Peds/ClothesBuilder.h" // canonical (minimal) RwObject /
                                    // RwLLLink / RwFrame layouts,
                                    // reused as-is

// RwTypeHf — original RWMBR/SDK/src/batypehf.cpp (batypehf.h).
// Both ledger symbols of that TU (0x275CF0, 0x275D38) are
// reimplemented in RwTypeHf.cpp from the arm64 disassembly +
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4ed
// c6af11, verified on the merged_jni_libs arm64 copy; the
// jniLibs copy no longer matches that hash). Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (ledger/DWARF/
// disassembly/nm of the locked build) unless marked INFERENSI
// / BELUM TERBUKTI.
//
// This header is the canonical RwObjectHasFrame definition
// (batypehf.h:33, size 0x28, DWARF): object 0x00 (RwObject;
// the frame pointer is object.parent at +0x08), lFrame 0x10
// (RwLLLink, the node in the frame's objectList), sync 0x20
// (callback, untouched by this TU). RwClump.h and RwWorldObj.h
// carry identical copies — do not include them next to this
// header; dedupe at integration. RwFrame is opaque padding in
// ClothesBuilder.h, so its objectList link (RwLinkList at
// +0xA0, DWARF baframe.h via RwFrame.h) is reached by byte
// offset in RwTypeHf.cpp, pinned by a layout mirror there.
// Existing callers (RwClump.cpp, RwCamera.cpp, RpLight.cpp,
// InitOverlay.cpp) already declare both functions compatibly
// as void; tests/collision_stubs.cpp weak-stubs both symbols
// — the strong definitions here win.
//
// Behaviour (TERAMATI): SetFrame unlinks lFrame from its old
// frame's objectList iff object.parent is non-null, stores the
// new frame in object.parent, and iff that frame is non-null
// inserts lFrame at the HEAD of frame->objectList (so objects
// attach in LIFO order) and tail-calls RwFrameUpdateObjects
// (0x26F7B4, via PLT/GOT slot 0x842078) with the new frame;
// its RwFrame* result is discarded. ReleaseFrame only unlinks
// lFrame iff object.parent is non-null.
//
// Quirks preserved (TERAMATI):
// - ReleaseFrame does NOT clear object.parent or lFrame: both
//   stay stale. A second ReleaseFrame (or a SetFrame, whose
//   parent check also passes) therefore unlinks the stale node
//   again, writing through the old neighbours — if another
//   object was attached to that frame meanwhile, it is
//   orphaned from the list while its parent still names the
//   frame. The host tests pin this.
// - SetFrame with a null frame unlinks and clears the parent
//   but does not call RwFrameUpdateObjects; ReleaseFrame never
//   calls it either, so detaching does not mark anything dirty
//   here.
// - SetFrame to the frame the object is already on unlinks and
//   re-inserts it at the head (moves it to the front) and still
//   calls RwFrameUpdateObjects.
// - No null check on the object: object.parent is dereferenced
//   unconditionally in both functions. A non-null parent with
//   an unlinked/garbage lFrame is unlinked through garbage
//   next/prev pointers unchecked.
//
// BELUM TERBUKTI: exact DWARF parameter names (spelled
// object/frame here, INFERENSI; DWARF carries no parameter
// entries for either function, only the mangled types).

struct RwObjectHasFrame;
using RwObjectHasFrameSyncFunction =
    RwObjectHasFrame* (*)(RwObjectHasFrame*);

// RwObjectHasFrame (batypehf.h, size 0x28, DWARF). The frame
// pointer is object.parent (+0x08).
struct RwObjectHasFrame {
    RwObject object;                   // 0x00
    RwLLLink lFrame;                   // 0x10
    RwObjectHasFrameSyncFunction sync; // 0x20
};
VALIDATE_SIZE(RwObjectHasFrame, 0x28);
VALIDATE_OFFSET(RwObjectHasFrame, object, 0x00);
VALIDATE_OFFSET(RwObjectHasFrame, lFrame, 0x10);
VALIDATE_OFFSET(RwObjectHasFrame, sync, 0x20);

// ---- batypehf.cpp API (addresses/decl lines TERAMATI) --------
// Detach from the old frame (if any), attach to frame's
// objectList head and RwFrameUpdateObjects(frame); a null
// frame only detaches. Returns nothing (DWARF: no return type).
void _rwObjectHasFrameSetFrame(void* object,
                               RwFrame* frame); // 0x275CF0, batypehf.cpp:86
// Unlink lFrame iff a frame is attached; parent and lFrame are
// left stale (quirk above). Returns nothing.
void _rwObjectHasFrameReleaseFrame(void* object); // 0x275D38, batypehf.cpp:121
