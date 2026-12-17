#pragma once

#include "../Renderer/RwClump.h" // canonical RpClump/RpAtomic/
                                 // RwObject layouts +
                                 // RpAtomicClone/RpAtomicSetFrame/
                                 // RpClumpAddAtomic declarations
#include "../Renderer/RwFrame.h" // canonical RwFrame (size 0xC8,
                                 // modelling matrix at +0x20) +
                                 // RwFrameForAllObjects/Children,
                                 // RwFrameCreate/AddChild/Transform,
                                 // RwOpCombineType, callback types

// PedFightFree — the 4 free functions of the original
// Peds/PedFight.cpp (ledger source_file_dwarf=
// 'Peds/PedFight.cpp', class-less rows; the CPed methods of
// the same TU are already done in Ped.cpp), reimplemented in
// PedFightFree.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (disassembly/DWARF/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF carries no
// formal-parameter DIEs for these, so parameter names are
// INFERENSI from use; types are from the mangled names and
// the DWARF return types (RwObject* / RwFrame*).
//
// Shared TERAMATI facts: no direct BL and no GOT reference
// to any of the four from outside this group was found (only
// the sibling references below); whether they are dead in
// this build (CPed::SpawnFlyingComponent, their presumed
// original caller, is an empty stub at 0x5A6034) is
// BELUM TERBUKTI. pNastyClump (RpClump*, 0xC89C10, DWARF
// PedFight.cpp:177) is the clump cloned atomics are added
// to; it is reached via an asm-label extern in the .cpp
// because no header owns it yet.

VALIDATE_OFFSET(RwObject, flags, 0x2); // byte written below

// 0x5A5EB8, size 16, decl PedFight.cpp:206, RwObject*.
// If the low 32 bits of data are zero (cbz w1, TERAMATI:
// a data pointer with only high bits set also counts as
// zero), object->flags (+0x02) is cleared; a non-zero data
// changes nothing — it never sets flags back (TERAMATI
// quirk: hide-only, no show path). Returns object either
// way. No null check on object.
RwObject* SetPedAtomicVisibilityCB(RwObject* object, void* data);

// 0x5A5EC8, size 72, decl PedFight.cpp:213, RwFrame*.
// RwFrameForAllObjects(frame, SetPedAtomicVisibilityCB,
// data), then RwFrameForAllChildren(frame,
// RecurseFrameChildrenVisibilityCB, nullptr) — data is NOT
// propagated to children (TERAMATI quirk: descendant
// atomics always get nullptr, so their flags are always
// cleared whatever data the root got). Returns frame.
RwFrame* RecurseFrameChildrenVisibilityCB(RwFrame* frame,
                                          void* data);

// 0x5A5F10, size 92, decl PedFight.cpp:220, RwObject*.
// clone = RpAtomicClone((RpAtomic*)object);
// RpAtomicSetFrame(clone, (RwFrame*)data);
// RpClumpAddAtomic(pNastyClump, clone) — pNastyClump is
// loaded after RpAtomicSetFrame (TERAMATI order);
// CVisibilityPlugins::SetAtomicRenderCallback(clone,
// nullptr) (resets to the default render callback, per
// VisibilityPlugins.h). Returns the original object, not
// the clone. No null checks anywhere (TERAMATI quirk: a
// failed clone flows straight through).
RwObject* CloneAtomicToFrameCB(RwObject* object, void* data);

// 0x5A5F6C, size 120, decl PedFight.cpp:233, RwFrame*.
// newFrame = RwFrameCreate();
// RwFrameAddChild((RwFrame*)data, newFrame);
// RwFrameTransform(newFrame, &frame->modelling (+0x20),
// rwCOMBINEREPLACE);
// RwFrameForAllObjects(frame, CloneAtomicToFrameCB,
// newFrame);
// RwFrameForAllChildren(frame,
// RecurseFrameChildrenToCloneCB, newFrame).
// Returns newFrame (not frame). No null checks (TERAMATI
// quirk: a failed RwFrameCreate flows straight through).
RwFrame* RecurseFrameChildrenToCloneCB(RwFrame* frame,
                                       void* data);
