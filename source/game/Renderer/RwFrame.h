#pragma once

#include "../Peds/ClothesBuilder.h" // canonical (minimal) RwFrame /
                                    // RwObject / RwLLLink / RwV3d
                                    // layouts, reused as-is

// RwFrame — original RWMBR/SDK/src/baframe.cpp (baframe.h).
// All 35 ledger symbols of that TU (0x26F4E8..0x270488)
// reimplemented in RwFrame.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF baframe.h:48, size 0xC8): object
// 0x00 (RwObject; parent frame at 0x08, privateFlags byte at
// 0x03), inDirtyListLink 0x10 (RwLLLink), modelling 0x20
// (RwMatrixTag, 0x40), ltm 0x60 (RwMatrixTag, 0x40),
// objectList 0xA0 (RwLinkList), child 0xB0, next 0xB8,
// root 0xC0. ClothesBuilder.h pins only the 0xC8 size (opaque
// padding), so the remaining fields are reached by byte offset
// in RwFrame.cpp (same pattern as RwClump.cpp) until the
// canonical header grows the full layout. Do not include
// Animation/RpAnimBlend.h next to this header: it carries its
// own minimal RwFrame definition (dedupe at integration).
// RwClump.cpp also declares RwFrameUpdateObjects /
// _rwFramePurgeClone as void and RwFrameDirty as RwBool;
// TERAMATI (disassembly + DWARF) all three return RwFrame* /
// RwFrame* / int32 here — fix those declarations at integration.
//
// privateFlags bits (TERAMATI): 0x3 = in dirty list (set on
// the hierarchy root, which is linked into the engine dirty
// list at RwEngineInstance + 0x168), 0xC = modelling dirty
// (set on the touched frame), 0x10 = set by RwFrameInit only.
// RwFrameUpdateObjects is the inlined "mark dirty" body found
// at the tail of most mutators: link root into the dirty list
// head if root privateFlags & 0x3 is clear, then root |= 0x3
// and frame |= 0xC.
//
// Module state (TERAMATI): frameModule {globalsOffset,
// numInstances} (split .0/.1 in the binary); the globals block
// at RwEngineInstance + globalsOffset holds
// { RwFreeList* frameFreeList; }. frameTKList is an
// RwPluginRegistry static (sizeOfStruct = origSizeOfStruct =
// 0xC8, rest zero, TERAMATI from .data);
// _rwFrameFreeListBlockSize = 50, _rwFrameFreeListPreallocBlocks
// = 1 (TERAMATI from .data). Engine function pointers
// (TERAMATI offsets, INFERENSI names): +0x268 freeListAlloc,
// +0x270 freeListFree; dirty list head at +0x168.
//
// Quirks preserved (TERAMATI): clone copies modelling but not
// ltm or inDirtyListLink (left as freelist garbage); children
// are cloned in reverse order (head insertion); the source
// hierarchy's root pointers are overwritten with the clones
// until _rwFramePurgeClone / RwFrameCloneHierarchy restores
// them; matrix identity init leaves the RwMatrixTag pad words
// untouched and RwFrameSetIdentity ORs the 0x20003 flags word
// instead of assigning it; RwFrameValidatePlugins always
// returns 1; _rwFrameDeInit orphans children (parent = null)
// without destroying them or clearing child.
//
// BELUM TERBUKTI: exact source spellings of the inlined
// mark-dirty / remove-from-parent helpers and the RwGlobals
// field names at +0x168/+0x268/+0x270.

using RwBool = int32; // RenderWare boolean

struct RwMatrixTag;      // bamatrix.h, size 0x40 (Maths/Quaternion.h)
struct RwPluginRegistry; // batkreg.h, size 0x20 (Renderer/RwTexture.h)
struct RwFreeList;       // bamemory.h, size 0x38 (Renderer/RpMatFx.h)

// RwOpCombineType (bamatrix.h). Values INFERENSI (only passed
// through to the RwMatrix* externals in this TU).
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

using RwPluginObjectConstructor = void* (*)(void*, int32, int32);
using RwPluginObjectDestructor = void* (*)(void*, int32, int32);
using RwPluginObjectCopy = void* (*)(void*, const void*, int32, int32);
using RwFrameCallBack = RwFrame* (*)(RwFrame*, void*);
using RwObjectCallBack = RwObject* (*)(RwObject*, void*);

// --- baframe.cpp -----------------------------------------------------
void RwFrameSetFreeListCreateParams(int32 blockSize,
                                    int32 numBlocksToPrealloc);
                                                        // 0x26F4E8
void* _rwFrameOpen(void* instance, int32 offset,
                   int32 size);                         // 0x26F4FC
void* _rwFrameClose(void* instance, int32 offset,
                    int32 size);                        // 0x26F5A4
RwFrame* _rwFrameCloneAndLinkClones(RwFrame* frame);    // 0x26F60C
static RwFrame* rwFrameCloneRecurse(RwFrame* frame,
                                    RwFrame* root);     // 0x26F698
RwFrame* RwFrameUpdateObjects(RwFrame* frame);          // 0x26F7B4
RwFrame* _rwFramePurgeClone(RwFrame* frame);            // 0x26F81C
static void rwSetHierarchyRoot(RwFrame* frame,
                               RwFrame* root);          // 0x26F85C
RwFrame* RwFrameCloneHierarchy(RwFrame* frame);         // 0x26F898
int32 RwFrameDirty(const RwFrame* frame);               // 0x26F958
RwFrame* _rwFrameInit(RwFrame* frame);                  // 0x26F968
RwFrame* RwFrameCreate();                               // 0x26F9E0
RwBool RwFrameInit(RwFrame* frame);                     // 0x26FA9C
void _rwFrameDeInit(RwFrame* frame);                    // 0x26FB3C
RwFrame* RwFrameRemoveChild(RwFrame* child);            // 0x26FC48
RwBool RwFrameDestroy(RwFrame* frame);                  // 0x26FD08
RwBool RwFrameDeInit(RwFrame* frame);                   // 0x26FD50
RwBool RwFrameDestroyHierarchy(RwFrame* frame);         // 0x26FD68
static void rwFrameDestroyRecurse(RwFrame* frame);      // 0x26FD80
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);             // 0x26FE10
RwFrame* RwFrameGetRoot(const RwFrame* frame);          // 0x26FE40
RwFrame* RwFrameAddChild(RwFrame* parent,
                         RwFrame* child);               // 0x26FE48
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrameCallBack callBack,
                               void* data);             // 0x26FFCC
int32 RwFrameCount(RwFrame* frame);                     // 0x27001C
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* translation,
                          RwOpCombineType combineOp);   // 0x270060
RwFrame* RwFrameScale(RwFrame* frame, const RwV3d* scale,
                      RwOpCombineType combineOp);       // 0x2700EC
RwFrame* RwFrameTransform(RwFrame* frame,
                          const RwMatrixTag* transform,
                          RwOpCombineType combineOp);   // 0x270178
RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis,
                       float angle,
                       RwOpCombineType combineOp);      // 0x270204
RwFrame* RwFrameSetIdentity(RwFrame* frame);            // 0x270290
RwFrame* RwFrameOrthoNormalize(RwFrame* frame);         // 0x27032C
RwFrame* RwFrameForAllObjects(RwFrame* frame,
                              RwObjectCallBack callBack,
                              void* data);              // 0x2703BC
void RwFrameSetStaticPluginsSize(int32 size);           // 0x27041C
int32 RwFrameRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor constructCB,
                            RwPluginObjectDestructor destructCB,
                            RwPluginObjectCopy copyCB); // 0x270430
int32 RwFrameGetPluginOffset(uint32 pluginID);          // 0x270468
RwBool RwFrameValidatePlugins(const RwFrame* frame);    // 0x270480
