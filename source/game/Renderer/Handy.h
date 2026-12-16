#pragma once

#include "../Peds/ClothesBuilder.h" // canonical (minimal) RpClump /
                                    // RpAtomic / RpGeometry /
                                    // RpMaterial / RwFrame /
                                    // RwObject / RwTexture /
                                    // RwTexDictionary /
                                    // RpHAnimHierarchy / RwSphere /
                                    // RwV3d layouts, reused as-is

// Handy — original RwStuff/handy.cpp (handy.h). All 45 ledger
// symbols of that TU (0x6F4EB4..0x6F5DDC) reimplemented in
// Handy.cpp from the arm64 disassembly/DWARF of the locked
// target (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts reached by byte offset in Handy.cpp (TERAMATI):
// RpAtomic::boundingSphere 0x38 (center 0x38, radius 0x44),
// RpAtomic::clump 0x58, RpAtomic::interpolator.flags 0x78;
// RpGeometry::mesh 0x90 (RpMeshHeader: numMeshes u16 0x04,
// meshes 0x28, stride 0x20, material 0x00 of each RpMesh);
// RwFrame::modelling matrix 0x20; RwMatrixTag::pos 0x30
// (Maths/Quaternion.h, not included: its RwV3d duplicates
// ClothesBuilder.h's). Do not include Animation/RpAnimBlend.h,
// Renderer/RwTexture.h, Renderer/PostEffects.h or
// Maths/Quaternion.h next to this header until the duplicate
// minimal RenderWare definitions are deduped at integration.
//
// Quirks preserved (TERAMATI, see Handy.cpp): the four debug
// font / ObrsPrintf functions and the four RwIm2D*_BUGFIX
// wrappers are empty / plain tail-calls; DefinedState packs
// the fog colour from the uint16 sky-bottom fields;
// GetAnimHierarchyFromFrame/FromClump run the child search
// twice when the first pass finds nothing;
// GetChildFrameHierarchy returns the frame (not nullptr) when
// only a descendant matches, so sibling iteration continues;
// cbsCalcMeanBSphereRadiusCB resyncs the interpolated sphere
// up to twice, the center callback only once;
// SkinGetBonePositions runs only on its first call ever
// (file-static done flag + bone table shared with
// SkinSetBonePositions); geometry TL/TS conversion is gated
// on flags & 0x01000001; SetFilterMode* always return true
// and pass the filter mode through the void* data slot, of
// which the material callback stores only the low byte into
// RwTexture::filterAddressing.
//
// BELUM TERBUKTI: the bone table's original name/size (no
// symbol in the binary; 128 entries here), the RwRenderState
// enumerator names for states 5/13/15/16/29/30 (raw values
// used), and Get2DEffectAtomicCallback, which the ledger
// assigns to Renderer/2deffect.h — it is defined in Handy.cpp
// because Get2DEffectAtomic needs it; dedupe if the 2dEffect
// batch also defines it.

enum RwTextureFilterMode : int32; // baimmedi.h, size 0x04
enum RwPrimitiveType : int32;     // baimmedi.h, size 0x04
struct RwOpenGLVertex;            // drvmodel.h, size 0x1C
                                  // (Renderer/PostEffects.h)

using RwBool = int32; // RenderWare boolean

void CreateDebugFont();
void DestroyDebugFont();
void ObrsPrintfString(const char* string, int16 x, int16 y);
void FlushObrsPrintfs();
void DefinedState();
void DefinedState2d();

RpAtomic* GetFirstAtomicCallback(RpAtomic* atomic, void* data);
RpAtomic* GetFirstAtomic(RpClump* clump);
RpAtomic* Get2DEffectAtomic(RpClump* clump);
RwObject* GetFirstObjectCallback(RwObject* object, void* data);
RwObject* GetFirstObject(RwFrame* frame);
RwObject* GetSecondObjectCallback(RwObject* object, void* data);
RwObject* GetSecondObject(RwFrame* frame);
RwFrame* GetFirstFrameCallback(RwFrame* frame, void* data);
RwFrame* GetFirstChild(RwFrame* frame);
RwTexture* GetFirstTextureCallback(RwTexture* texture, void* data);
RwTexture* GetFirstTexture(RwTexDictionary* dict);

RpClump* RpClumpGetBoundingSphere(RpClump* clump, RwSphere* sphere,
                                  bool useLTM);

RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump);
RpHAnimHierarchy* GetAnimHierarchyFromFrame(RwFrame* frame);
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump* clump);

void SkinGetBonePositions(RpClump* clump);
void SkinSetBonePositions(RpClump* clump);
void SkinGetBonePositionsToTable(RpClump* clump, RwV3d* table);
RpAtomic* AtomicRemoveAnimFromSkinCB(RpAtomic* atomic, void* data);

bool RpAtomicConvertGeometryToTL(RpAtomic* atomic);
bool RpAtomicConvertGeometryToTS(RpAtomic* atomic);
bool RpClumpConvertGeometryToTL(RpClump* clump);
bool RpClumpConvertGeometryToTS(RpClump* clump);

RpMaterial* forceLinearFilteringMatTexturesCB(RpMaterial* material,
                                              void* data);
bool SetFilterModeOnAtomicsTextures(RpAtomic* atomic,
                                    RwTextureFilterMode filterMode);
RpAtomic* forceLinearFilteringAtomicsCB(RpAtomic* atomic, void* data);
bool SetFilterModeOnClumpsTextures(RpClump* clump,
                                   RwTextureFilterMode filterMode);

bool RpGeometryReplaceOldMaterialWithNewMaterial(RpGeometry* geometry,
                                                 RpMaterial* oldMaterial,
                                                 RpMaterial* newMaterial);
RwTexture* RwTexDictionaryFindHashNamedTexture(RwTexDictionary* dict,
                                               uint32 hash);

RwBool RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType primType,
                                    RwOpenGLVertex* vertices,
                                    int32 numVertices);
RwBool RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType primType,
                                           RwOpenGLVertex* vertices,
                                           int32 numVertices,
                                           uint16* indices,
                                           int32 numIndices);
RwBool RwIm2DRenderTriangle_BUGFIX(RwOpenGLVertex* vertices,
                                   int32 vert1, int32 vert2,
                                   int32 vert3, int32 vert4);
RwBool RwIm2DRenderLine_BUGFIX(RwOpenGLVertex* vertices, int32 vert1,
                               int32 vert2, int32 vert3);
