#pragma once

#include "RtAnim.h" // RpHAnimHierarchy / RpHAnimNodeInfo /
                    // RwFrame (modelling) / RwMatrixTag /
                    // RtAnimInterpolator(Create/Destroy/Sub) /
                    // RtAnimRegisterInterpolationScheme /
                    // RwFreeList, via RpAnimBlend.h

// RWMBR/SDK/plugin/hanim/rphanim.cpp free functions (27 ledger
// symbols, 0x254B18..0x256440) reimplemented in RpHAnim.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (see ledger). Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The frame plugin slot at (char*)frame + RpHAnimAtomicGlobals
// .offset holds { int32 id; RpHAnimHierarchy* hierarchy; }
// (0x10 bytes, TERAMATI). RwFrame fields beyond modelling are
// reached by byte offset in the .cpp (canonical RwFrame in
// RpAnimBlend.h is pad-only): privateFlags byte 0x03, parent
// 0x08, inDirtyListLink 0x10, ltm 0x60, root 0xC0.
// RpHAnimHierarchy fields are the canonical ones; rootParent
// Offset (0x30) is the parent node index for sub-hierarchies,
// -1 when there is none (TERAMATI). Node flags bits 0/1 are
// pop/push for the UpdateMatrices parent-matrix stack
// (TERAMATI); value 3 keeps the current parent (quirk).
// Interpolated keyframes are { void* prev; void* next;
// RtQuat q; RwV3d t; } (TERAMATI offsets 0x10 / 0x20).
//
// Integration conflicts (do not edit those files from here):
// - Renderer/RwFrame.h (ClothesBuilder RwFrame) cannot be
//   included next to this header (duplicate RwFrame); the
//   RwFrame* externals are declared in RpHAnim.cpp instead.
// - PedWeaponTimeModelInfo.h / Bike.h declare
//   RpHAnimHierarchyGetMatrixArray / RpHAnimIDGetIndex with
//   the same signatures; compatible.

// Values TERAMATI from usage; enumerator names INFERENSI.
enum RpHAnimHierarchyFlag : int32 {
    rpHANIMHIERARCHY_SUBHIERARCHY = 0x0001,
    rpHANIMHIERARCHY_NOMATRICES = 0x0002,
    rpHANIMHIERARCHY_UPDATEMODELLINGMATRICES = 0x1000,
    rpHANIMHIERARCHY_UPDATEFRAMEMATRICES = 0x2000,
    rpHANIMHIERARCHY_LOCALSPACEMATRICES = 0x4000,
};

// Module globals (plain symbol @ 0x8944B0, size 0x10 TERAMATI;
// struct name INFERENSI).
struct RpHAnimGlobals {
    int32 offset;                 // 0x00 frame plugin offset
    uint32 pad0;                  // 0x04
    RwFreeList* hierarchyFreeList; // 0x08
};
VALIDATE_SIZE(RpHAnimGlobals, 0x10);
VALIDATE_OFFSET(RpHAnimGlobals, hierarchyFreeList, 0x8);
extern "C" RpHAnimGlobals RpHAnimAtomicGlobals; // 0x8944B0

VALIDATE_OFFSET(RpHAnimHierarchy, flags, 0x0);
VALIDATE_OFFSET(RpHAnimHierarchy, pMatrixArray, 0x8);
VALIDATE_OFFSET(RpHAnimHierarchy, pMatrixArrayUnaligned, 0x10);
VALIDATE_OFFSET(RpHAnimHierarchy, parentFrame, 0x20);
VALIDATE_OFFSET(RpHAnimHierarchy, parentHierarchy, 0x28);
VALIDATE_OFFSET(RpHAnimHierarchy, rootParentOffset, 0x30);
VALIDATE_OFFSET(RpHAnimNodeInfo, nodeID, 0x0);
VALIDATE_OFFSET(RpHAnimNodeInfo, nodeIndex, 0x4);
VALIDATE_OFFSET(RpHAnimNodeInfo, flags, 0x8);

// --- rphanim.cpp API (addresses TERAMATI) ------------------------
// Return type void is INFERENSI where the original leaves the
// argument in x0 (Detach, DetachFrameIndex, the setters).
void RpHAnimHierarchySetFreeListCreateParams(int32 blockSize,
                                             int32 preallocBlocks);
                                    // 0x254B18, defaults 128 / 1
RwBool RpHAnimPluginAttach();       // 0x254B2C, plugin 0x11E
RpHAnimHierarchy* RpHAnimHierarchyCreate(
    int32 numNodes, uint32* nodeFlags, int32* nodeIDs,
    RpHAnimHierarchyFlag flags, int32 maxInterpKeyFrameSize);
                                    // 0x255390
RwBool RpHAnimHierarchyDestroy(RpHAnimHierarchy* hierarchy);
                                    // 0x2554D4, always returns 0
RpHAnimHierarchy* RpHAnimHierarchyCreateSubHierarchy(
    RpHAnimHierarchy* hierarchy, int32 startNode,
    RpHAnimHierarchyFlag flags, int32 maxInterpKeyFrameSize);
                                    // 0x255580, flags |= SUBHIERARCHY
RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(
    RpHAnimHierarchy* hierarchy, RpHAnimHierarchyFlag flags,
    int32 maxInterpKeyFrameSize);   // 0x25570C
RpHAnimHierarchy* RpHAnimHierarchyAttach(
    RpHAnimHierarchy* hierarchy);   // 0x2558A0
void RpHAnimHierarchyDetach(RpHAnimHierarchy* hierarchy);
                                    // 0x2559C0, clears node pFrames
RpHAnimHierarchy* RpHAnimHierarchyAttachFrameIndex(
    RpHAnimHierarchy* hierarchy, int32 nodeIndex); // 0x2559F4
void RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy* hierarchy,
                                      int32 nodeIndex); // 0x255B54
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy);   // 0x255B68
RwBool RpHAnimFrameSetHierarchy(RwFrame* frame,
                                RpHAnimHierarchy* hierarchy);
                                    // 0x255B70, always 1
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
                                    // 0x255BA0
RwBool RpHAnimFrameSetID(RwFrame* frame, int32 id); // 0x255BB8, 1
int32 RpHAnimFrameGetID(RwFrame* frame);            // 0x255BD4
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id);
                                    // 0x255BE8, -1 when absent
RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy);
                                    // 0x255C20, always 1
