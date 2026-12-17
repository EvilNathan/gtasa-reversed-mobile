#include "Handy.h"

#include "../Core/KeyGen.h"    // CKeyGen::GetUppercaseKey
#include "../Core/TimeCycle.h" // CTimeCycle::m_CurrentColours

#include <cstdint>

// Handy.cpp — see Handy.h. Reversed from the arm64 disassembly
// of the locked target, 0x6F4EB4..0x6F5DDC. Status: reversed,
// NOT verified on device.

// ---- external RenderWare / game functions (not this TU) ----
enum RwRenderState : int32; // baimmedi.h (Renderer/PostEffects.h)
struct RwMatrixTag;         // bamatrix.h, size 0x40, pos 0x30
struct RpSkin;              // rpskin.h, incomplete here
struct RpMaterialList;      // bamateri.h, incomplete here
struct RtAnimAnimation;     // rtanimin.h, incomplete here
struct RtAnimInterpolator { // hierarchy->currentAnim pointee;
    RtAnimAnimation* pAnim; // only the first field is touched
};

extern int32 g2dEffectPluginOffset; // 0xCC0A00

RwBool RwRenderStateSet(RwRenderState state, void* value);
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data);
RwFrame* RwFrameForAllObjects(RwFrame* frame,
                              RwObject* (*callback)(RwObject*, void*),
                              void* data);
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*callback)(RwFrame*, void*),
                               void* data);
const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data);
int32 RpClumpGetNumAtomics(RpClump* clump);
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwMatrixTag* RwMatrixInvert(RwMatrixTag* out, const RwMatrixTag* in);
RwV3d* RwV3dTransformPoints(RwV3d* pointsOut, const RwV3d* pointsIn,
                            int32 numPoints, const RwMatrixTag* matrix);
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
// RpSkin public entry points are unmangled C symbols in the
// binary (RpSkin.h extern "C" block, TERAMATI dynsym
// RpSkinAtomicGetHAnimHierarchy @0x25DE8C). A C++-linkage
// declaration here referenced the mangled name, which
// nothing provides: libdtrev got a bare-ret stub and
// GetAnimHierarchyFromSkinClump returned the atomic itself
// as the hierarchy (r12 fx AttachToBone rev crash in
// RpHAnimIDGetIndex walking a garbage numNodes).
extern "C" RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(
    RpAtomic* atomic);
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy* hierarchy);
RpGeometry* RpGeometryLock(RpGeometry* geometry, int32 lockMode);
RpGeometry* RpGeometryUnlock(RpGeometry* geometry);
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data);
int32 _rpMaterialListFindMaterialIndex(const RpMaterialList* matList,
                                       const RpMaterial* material);
RwBool RpMaterialDestroy(RpMaterial* material);
RwBool RtAnimAnimationDestroy(RtAnimAnimation* animation);
RwBool RwIm2DRenderPrimitive(RwPrimitiveType primType,
                             RwOpenGLVertex* vertices,
                             int32 numVertices);
RwBool RwIm2DRenderIndexedPrimitive(RwPrimitiveType primType,
                                    RwOpenGLVertex* vertices,
                                    int32 numVertices, uint16* indices,
                                    int32 numIndices);
RwBool RwIm2DRenderTriangle(RwOpenGLVertex* vertices, int32 vert1,
                            int32 vert2, int32 vert3, int32 vert4);
RwBool RwIm2DRenderLine(RwOpenGLVertex* vertices, int32 vert1,
                        int32 vert2, int32 vert3);

extern "C" {
RpSkin* RpSkinGeometryGetSkin(RpGeometry* geometry);
int32 RpSkinGetNumBones(RpSkin* skin);
RwMatrixTag* RpSkinGetSkinToBoneMatrices(RpSkin* skin);
}

// ---- offset accessors for layouts ClothesBuilder.h pads out ----
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

// RpAtomic fields (TERAMATI): boundingSphere 0x38, clump 0x58,
// interpolator.flags 0x78.
static RwSphere& AtomicBoundingSphere(RpAtomic* atomic) {
    return At<RwSphere>(atomic, 0x38);
}
static RpClump* AtomicClump(RpAtomic* atomic) {
    return At<RpClump*>(atomic, 0x58);
}
static int32 AtomicInterpolatorFlags(RpAtomic* atomic) {
    return At<int32>(atomic, 0x78);
}
static RwFrame* ClumpFrame(RpClump* clump) {
    return static_cast<RwFrame*>(clump->object.parent); // 0x08
}
// RwFrame::modelling (TERAMATI 0x20).
static RwMatrixTag* FrameModelling(RwFrame* frame) {
    return reinterpret_cast<RwMatrixTag*>(static_cast<char*>(
                                              static_cast<void*>(frame)) +
                                          0x20);
}
// RwMatrixTag::pos (TERAMATI 0x30); matrices stride 0x40.
static RwV3d* MatrixPos(RwMatrixTag* matrix) {
    return &At<RwV3d>(matrix, 0x30);
}
static RwMatrixTag* MatrixAt(RwMatrixTag* matrices, int32 index) {
    return reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<char*>(matrices) + index * 0x40);
}

// ---- debug font / ObrsPrintf: empty in this build (TERAMATI) ----
void CreateDebugFont() {}
void DestroyDebugFont() {}
void ObrsPrintfString(const char*, int16, int16) {}
void FlushObrsPrintfs() {}

// ---- DefinedState / DefinedState2d ----
// Raw RwRenderState values (TERAMATI); names for 5/13/15/16/
// 29/30 are BELUM TERBUKTI. Values ride in the void* slot.
static void SetState(int32 state, uintptr_t value) {
    RwRenderStateSet(static_cast<RwRenderState>(state),
                     reinterpret_cast<void*>(value));
}

void DefinedState() {
    SetState(2, 1);  // textureAddress
    SetState(5, 1);
    SetState(6, 1);  // zTestEnable
    SetState(8, 1);  // zWriteEnable
    SetState(7, 2);  // shadeMode
    SetState(9, 2);  // textureFilter
    SetState(12, 0); // vertexAlphaEnable
    SetState(10, 5); // srcBlend
    SetState(11, 6); // destBlend
    SetState(13, 0xFF000000);
    SetState(14, 0); // fogEnable
    // Fog colour from the uint16 sky-bottom fields, packed
    // (r << 16) | (g << 8) | b with alpha forced (TERAMATI).
    const CColourSet& colours = CTimeCycle::m_CurrentColours;
    SetState(15, (static_cast<uint32>(colours.m_nSkyBottomRed) << 16) |
                     (static_cast<uint32>(colours.m_nSkyBottomGreen)
                      << 8) |
                     colours.m_nSkyBottomBlue | 0xFF000000u);
    SetState(16, 1);
    SetState(20, 1); // cullMode
    SetState(29, 5);
    SetState(30, 2);
}

void DefinedState2d() {
    SetState(2, 1);
    SetState(5, 0);
    SetState(6, 0);
    SetState(8, 0);
    SetState(7, 2);
    SetState(9, 2);
    SetState(12, 0);
    SetState(10, 5);
    SetState(11, 6);
    SetState(13, 0xFF000000);
    SetState(14, 0);
    SetState(20, 1);
    SetState(29, 5);
    SetState(30, 2);
}

// ---- first/second object searches ----
// The callbacks store into *(void**)data and return nullptr to
// stop the iteration (TERAMATI).
RpAtomic* GetFirstAtomicCallback(RpAtomic* atomic, void* data) {
    *static_cast<RpAtomic**>(data) = atomic;
    return nullptr;
}

RpAtomic* GetFirstAtomic(RpClump* clump) {
    RpAtomic* result = nullptr;
    RpClumpForAllAtomics(clump, GetFirstAtomicCallback, &result);
    return result;
}

// Ledger assigns this callback to Renderer/2deffect.h; defined
// here because Get2DEffectAtomic needs it (see Handy.h note).
// Matches when the geometry's 2d-effect plugin block exists
// and its first int32 (effect count) is non-zero (TERAMATI).
RpAtomic* Get2DEffectAtomicCallback(RpAtomic* atomic, void* data) {
    void* plugin = At<void*>(atomic->geometry, g2dEffectPluginOffset);
    if (plugin && *static_cast<int32*>(plugin) != 0) {
        *static_cast<RpAtomic**>(data) = atomic;
        return nullptr;
    }
    return atomic;
}

RpAtomic* Get2DEffectAtomic(RpClump* clump) {
    RpAtomic* result = nullptr;
    RpClumpForAllAtomics(clump, Get2DEffectAtomicCallback, &result);
    return result;
}

RwObject* GetFirstObjectCallback(RwObject* object, void* data) {
    *static_cast<RwObject**>(data) = object;
    return nullptr;
}

RwObject* GetFirstObject(RwFrame* frame) {
    RwObject* result = nullptr;
    RwFrameForAllObjects(frame, GetFirstObjectCallback, &result);
    return result;
}

// Always stores; returns the object (continue) only when the
// previous stored value was nullptr, so iteration stops after
// the second object with that object stored (TERAMATI quirk).
RwObject* GetSecondObjectCallback(RwObject* object, void* data) {
    RwObject** slot = static_cast<RwObject**>(data);
    RwObject* previous = *slot;
    *slot = object;
    return previous == nullptr ? object : nullptr;
}

RwObject* GetSecondObject(RwFrame* frame) {
    RwObject* result = nullptr;
    RwFrameForAllObjects(frame, GetSecondObjectCallback, &result);
    return result;
}

RwFrame* GetFirstFrameCallback(RwFrame* frame, void* data) {
    *static_cast<RwFrame**>(data) = frame;
    return nullptr;
}

RwFrame* GetFirstChild(RwFrame* frame) {
    RwFrame* result = nullptr;
    RwFrameForAllChildren(frame, GetFirstFrameCallback, &result);
    return result;
}

RwTexture* GetFirstTextureCallback(RwTexture* texture, void* data) {
    *static_cast<RwTexture**>(data) = texture;
    return nullptr;
}

RwTexture* GetFirstTexture(RwTexDictionary* dict) {
    RwTexture* result = nullptr;
    RwTexDictionaryForAllTextures(dict, GetFirstTextureCallback,
                                  &result);
    return result;
}

// ---- RpClumpGetBoundingSphere ----
// File-static in the original (_ZL11b_cbsUseLTM, TERAMATI);
// written before the null checks and re-read after the
// callbacks (TERAMATI).
static bool b_cbsUseLTM;

// Transform the atomic's bounding-sphere center by its clump
// frame (LTM or modelling) and accumulate into *(RwV3d*)data.
static RpAtomic* cbsCalcMeanBSphereCenterCB(RpAtomic* atomic,
                                            void* data) {
    RpClump* clump = AtomicClump(atomic);
    RwFrame* frame = ClumpFrame(clump);
    RwMatrixTag* matrix;
    if (b_cbsUseLTM) {
        if (AtomicInterpolatorFlags(atomic) & 2)
            _rpAtomicResyncInterpolatedSphere(atomic);
        matrix = RwFrameGetLTM(frame);
    } else {
        if (AtomicInterpolatorFlags(atomic) & 2)
            _rpAtomicResyncInterpolatedSphere(atomic);
        matrix = FrameModelling(frame);
    }
    RwV3d transformed;
    RwV3dTransformPoints(&transformed,
                         &AtomicBoundingSphere(atomic).center, 1,
                         matrix);
    RwV3d& sum = *static_cast<RwV3d*>(data);
    sum.x += transformed.x;
    sum.y += transformed.y;
    sum.z += transformed.z;
    return atomic;
}

// Grow *(RwSphere*)data radius to cover this atomic. Unlike
// the center callback this resyncs once up front and again
// inside the branch, reloading the flags in between
// (TERAMATI quirk).
static RpAtomic* cbsCalcMeanBSphereRadiusCB(RpAtomic* atomic,
                                            void* data) {
    if (AtomicInterpolatorFlags(atomic) & 2)
        _rpAtomicResyncInterpolatedSphere(atomic);
    RwFrame* frame = ClumpFrame(AtomicClump(atomic));
    RwMatrixTag* matrix;
    if (b_cbsUseLTM) {
        if (AtomicInterpolatorFlags(atomic) & 2)
            _rpAtomicResyncInterpolatedSphere(atomic);
        matrix = RwFrameGetLTM(frame);
    } else {
        if (AtomicInterpolatorFlags(atomic) & 2)
            _rpAtomicResyncInterpolatedSphere(atomic);
        matrix = FrameModelling(frame);
    }
    RwV3d transformed;
    RwV3dTransformPoints(&transformed,
                         &AtomicBoundingSphere(atomic).center, 1,
                         matrix);
    RwSphere& sphere = *static_cast<RwSphere*>(data);
    float dx = transformed.x - sphere.center.x;
    float dy = transformed.y - sphere.center.y;
    float dz = transformed.z - sphere.center.z;
    float radius = AtomicBoundingSphere(atomic).radius +
                   __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    if (sphere.radius < radius)
        sphere.radius = radius;
    return atomic;
}

RpClump* RpClumpGetBoundingSphere(RpClump* clump, RwSphere* sphere,
                                  bool useLTM) {
    b_cbsUseLTM = useLTM;
    if (!clump || !sphere)
        return nullptr;
    *sphere = RwSphere{};
    int32 numAtomics = RpClumpGetNumAtomics(clump);
    if (numAtomics < 1)
        return nullptr;
    RwV3d center{};
    RpClumpForAllAtomics(clump, cbsCalcMeanBSphereCenterCB, &center);
    float recip = 1.0f / static_cast<float>(numAtomics);
    center.x *= recip;
    center.y *= recip;
    center.z *= recip;
    RwSphere result{};
    result.center = center;
    RpClumpForAllAtomics(clump, cbsCalcMeanBSphereRadiusCB, &result);
    // Back into clump-local space (TERAMATI).
    RwFrame* frame = ClumpFrame(clump);
    RwMatrixTag* matrix =
        b_cbsUseLTM ? RwFrameGetLTM(frame) : FrameModelling(frame);
    alignas(16) char inverseStorage[0x40];
    RwMatrixTag* inverse =
        reinterpret_cast<RwMatrixTag*>(inverseStorage);
    RwMatrixInvert(inverse, matrix);
    RwV3dTransformPoints(&result.center, &result.center, 1, inverse);
    *sphere = result;
    return clump;
}

// ---- anim hierarchy searches ----
static RpAtomic* GetSkinHierarchy(RpAtomic* atomic, void* data) {
    *static_cast<RpHAnimHierarchy**>(data) =
        RpSkinAtomicGetHAnimHierarchy(atomic);
    return nullptr;
}

RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump) {
    RpHAnimHierarchy* result = nullptr;
    RpClumpForAllAtomics(clump, GetSkinHierarchy, &result);
    return result;
}

// Returns nullptr (stop) only when this frame itself carries
// the hierarchy; a descendant match still returns the frame,
// so the parent's sibling iteration continues (TERAMATI
// quirk). The ForAllChildren result is discarded.
static RwFrame* GetChildFrameHierarchy(RwFrame* frame, void* data) {
    RpHAnimHierarchy* hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy) {
        *static_cast<RpHAnimHierarchy**>(data) = hierarchy;
        return nullptr;
    }
    RwFrameForAllChildren(frame, GetChildFrameHierarchy, data);
    return frame;
}

// The child search runs twice when the first pass finds
// nothing (TERAMATI quirk, both entry points).
static RpHAnimHierarchy* HierarchyFromFrame(RwFrame* frame) {
    RpHAnimHierarchy* result = RpHAnimFrameGetHierarchy(frame);
    if (result)
        return result;
    RwFrameForAllChildren(frame, GetChildFrameHierarchy, &result);
    if (result)
        return result;
    RwFrameForAllChildren(frame, GetChildFrameHierarchy, &result);
    return result;
}

RpHAnimHierarchy* GetAnimHierarchyFromFrame(RwFrame* frame) {
    return HierarchyFromFrame(frame);
}

RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump* clump) {
    return HierarchyFromFrame(ClumpFrame(clump));
}

// ---- skin bone positions ----
// File-static table shared by SkinGetBonePositions (writer,
// first call only) and SkinSetBonePositions (reader). Name
// and size BELUM TERBUKTI (no symbol in the binary); entry
// layout {parent, pos} size 0x10 is TERAMATI.
struct BonePosition {
    int32 parent; // 0x00
    RwV3d pos;    // 0x04
};
VALIDATE_SIZE(BonePosition, 0x10);
VALIDATE_OFFSET(BonePosition, pos, 0x4);
static BonePosition s_bonePositions[128];
static bool s_bonePositionsDone; // INFERENSI name

// Shared body of SkinGetBonePositions /
// SkinGetBonePositionsToTable (duplicated in the original):
// out[0] = origin; for i in 1..numBones-1, out[i] is the
// inverse skin-to-bone translation of bone i expressed in
// its parent bone's space. Parent tracking uses the
// hierarchy node flags: bit1 pushes the current parent,
// bit0 pops it back, otherwise bone i becomes the parent
// (TERAMATI). parents may be nullptr (ToTable).
static void CalcBonePositions(RpClump* clump, RwV3d* out,
                              int32 stride, int32* parents,
                              int32 parentStride) {
    RpAtomic* atomic = GetFirstAtomic(clump);
    RpSkin* skin = RpSkinGeometryGetSkin(atomic->geometry);
    RpHAnimHierarchy* hierarchy = GetAnimHierarchyFromSkinClump(clump);
    out[0] = RwV3d{};
    if (parents)
        parents[0] = -1;
    int32 numBones = RpSkinGetNumBones(skin);
    if (numBones < 2)
        return;
    int32 stack[48];
    int32 stackTop = 0;
    int32 parent = 0;
    for (int32 i = 1; i < numBones; i++) {
        alignas(16) char inverseStorage[0x40];
        RwMatrixTag* inverse =
            reinterpret_cast<RwMatrixTag*>(inverseStorage);
        alignas(16) char skinToBoneStorage[0x40];
        RwMatrixTag* skinToBoneI =
            reinterpret_cast<RwMatrixTag*>(skinToBoneStorage);
        // Copy skinToBone[i] (the original copies it to the
        // stack before inverting, TERAMATI).
        const char* src = reinterpret_cast<const char*>(
                              RpSkinGetSkinToBoneMatrices(skin)) +
                          i * 0x40;
        for (int32 b = 0; b < 0x40; b++)
            skinToBoneStorage[b] = src[b];
        RwMatrixInvert(inverse, skinToBoneI);
        RwV3d* dest = reinterpret_cast<RwV3d*>(
            reinterpret_cast<char*>(out) + i * stride);
        RwV3dTransformPoints(
            dest, MatrixPos(inverse), 1,
            MatrixAt(RpSkinGetSkinToBoneMatrices(skin), parent));
        if (parents)
            *reinterpret_cast<int32*>(
                reinterpret_cast<char*>(parents) + i * parentStride) =
                parent;
        int32 flags = hierarchy->pNodeInfo[i].flags;
        if (flags & 2)
            stack[++stackTop] = parent;
        if (flags & 1)
            parent = stack[stackTop--];
        else
            parent = i;
    }
}

void SkinGetBonePositions(RpClump* clump) {
    // Runs only on the first call ever (TERAMATI quirk).
    if (s_bonePositionsDone)
        return;
    s_bonePositionsDone = true;
    CalcBonePositions(clump, &s_bonePositions[0].pos, 0x10,
                      &s_bonePositions[0].parent, 0x10);
}

void SkinSetBonePositions(RpClump* clump) {
    RpAtomic* atomic = GetFirstAtomic(clump);
    RpSkin* skin = RpSkinGeometryGetSkin(atomic->geometry);
    RpHAnimHierarchy* hierarchy = GetAnimHierarchyFromSkinClump(clump);
    RwMatrixTag* matrices = RpHAnimHierarchyGetMatrixArray(hierarchy);
    int32 numBones = RpSkinGetNumBones(skin);
    if (numBones < 2)
        return;
    for (int32 i = 1; i < numBones; i++) {
        RwV3dTransformPoints(MatrixPos(MatrixAt(matrices, i)),
                             &s_bonePositions[i].pos, 1,
                             MatrixAt(matrices,
                                      s_bonePositions[i].parent));
    }
}

void SkinGetBonePositionsToTable(RpClump* clump, RwV3d* table) {
    if (!table)
        return;
    CalcBonePositions(clump, table, 0x0C, nullptr, 0);
}

RpAtomic* AtomicRemoveAnimFromSkinCB(RpAtomic* atomic, void* /*data*/) {
    if (RpSkinGeometryGetSkin(atomic->geometry)) {
        RpHAnimHierarchy* hierarchy =
            RpSkinAtomicGetHAnimHierarchy(atomic);
        if (hierarchy) {
            RtAnimInterpolator* interpolator =
                static_cast<RtAnimInterpolator*>(
                    hierarchy->currentAnim);
            if (interpolator->pAnim)
                RtAnimAnimationDestroy(interpolator->pAnim);
            // currentAnim is reloaded before the store
            // (TERAMATI).
            static_cast<RtAnimInterpolator*>(hierarchy->currentAnim)
                ->pAnim = nullptr;
        }
    }
    return atomic;
}

// ---- geometry TL/TS conversion ----
// Gated on geometry flags & 0x01000001 (TERAMATI): TL needs
// exactly bit0, TS needs neither bit. The flag word is read
// before the lock and written back modified after it.
static bool ConvertGeometryToTL(RpGeometry* geometry) {
    uint32 flags = geometry->flags;
    if ((flags & 0x01000001u) != 1)
        return false;
    RpGeometryLock(geometry, 0xFFF);
    geometry->flags = flags & ~1u;
    RpGeometryUnlock(geometry);
    return true;
}

static bool ConvertGeometryToTS(RpGeometry* geometry) {
    uint32 flags = geometry->flags;
    if ((flags & 0x01000001u) != 0)
        return false;
    RpGeometryLock(geometry, 0xFFF);
    geometry->flags = flags | 1u;
    RpGeometryUnlock(geometry);
    return true;
}

bool RpAtomicConvertGeometryToTL(RpAtomic* atomic) {
    return ConvertGeometryToTL(atomic->geometry);
}

bool RpAtomicConvertGeometryToTS(RpAtomic* atomic) {
    return ConvertGeometryToTS(atomic->geometry);
}

static RpAtomic* atomicConvertToTLcb(RpAtomic* atomic, void* data) {
    if (!ConvertGeometryToTL(atomic->geometry))
        *static_cast<bool*>(data) = false;
    return atomic;
}

bool RpClumpConvertGeometryToTL(RpClump* clump) {
    bool result = true;
    RpClumpForAllAtomics(clump, atomicConvertToTLcb, &result);
    return result;
}

static RpAtomic* atomicConvertToTScb(RpAtomic* atomic, void* data) {
    if (!ConvertGeometryToTS(atomic->geometry))
        *static_cast<bool*>(data) = false;
    return atomic;
}

bool RpClumpConvertGeometryToTS(RpClump* clump) {
    bool result = true;
    RpClumpForAllAtomics(clump, atomicConvertToTScb, &result);
    return result;
}

// ---- texture filter mode ----
// The mode rides in the void* data slot; only its low byte
// is stored, into RwTexture::filterAddressing (TERAMATI).
RpMaterial* forceLinearFilteringMatTexturesCB(RpMaterial* material,
                                              void* data) {
    if (material->texture) {
        At<uint8>(material->texture, 0x60) =
            static_cast<uint8>(reinterpret_cast<uintptr_t>(data));
    }
    return material;
}

bool SetFilterModeOnAtomicsTextures(RpAtomic* atomic,
                                    RwTextureFilterMode filterMode) {
    RpGeometryForAllMaterials(
        atomic->geometry, forceLinearFilteringMatTexturesCB,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(static_cast<int32>(filterMode))));
    return true;
}

RpAtomic* forceLinearFilteringAtomicsCB(RpAtomic* atomic, void* data) {
    RpGeometryForAllMaterials(atomic->geometry,
                              forceLinearFilteringMatTexturesCB,
                              data);
    return atomic;
}

bool SetFilterModeOnClumpsTextures(RpClump* clump,
                                   RwTextureFilterMode filterMode) {
    RpClumpForAllAtomics(
        clump, forceLinearFilteringAtomicsCB,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(static_cast<int32>(filterMode))));
    return true;
}

// ---- material replacement / texture lookup ----
// RpMeshHeader at geometry+0x90: numMeshes u16 0x04, meshes
// 0x28 stride 0x20 with material at +0x00 (TERAMATI).
bool RpGeometryReplaceOldMaterialWithNewMaterial(
    RpGeometry* geometry, RpMaterial* oldMaterial,
    RpMaterial* newMaterial) {
    void* meshHeader = geometry->mesh;
    uint16 numMeshes = At<uint16>(meshHeader, 0x04);
    bool replaced = false;
    for (uint16 i = 0; i < numMeshes; i++) {
        RpMaterial** meshMaterial = &At<RpMaterial*>(
            meshHeader, 0x28 + i * 0x20);
        if (*meshMaterial != oldMaterial)
            continue;
        int32 index = _rpMaterialListFindMaterialIndex(
            reinterpret_cast<const RpMaterialList*>(
                &geometry->materials),
            oldMaterial);
        RpMaterialDestroy(*meshMaterial);
        geometry->materials[index] = newMaterial;
        *meshMaterial = newMaterial;
        newMaterial->refCount++;
        replaced = true;
    }
    return replaced;
}

RwTexture* RwTexDictionaryFindHashNamedTexture(RwTexDictionary* dict,
                                               uint32 hash) {
    RwLLLink* head = &dict->texturesInDict;
    for (RwLLLink* node = head->next; node != head; node = node->next) {
        // Node is &texture->lInDictionary (texture+0x10), the
        // name follows at texture+0x20 (TERAMATI).
        RwTexture* texture = reinterpret_cast<RwTexture*>(
            reinterpret_cast<char*>(node) - 0x10);
        if (CKeyGen::GetUppercaseKey(texture->name) == hash)
            return texture;
    }
    return nullptr;
}

// ---- RwIm2D*_BUGFIX: plain tail-calls (TERAMATI) ----
RwBool RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType primType,
                                    RwOpenGLVertex* vertices,
                                    int32 numVertices) {
    return RwIm2DRenderPrimitive(primType, vertices, numVertices);
}

RwBool RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType primType,
                                           RwOpenGLVertex* vertices,
                                           int32 numVertices,
                                           uint16* indices,
                                           int32 numIndices) {
    return RwIm2DRenderIndexedPrimitive(primType, vertices,
                                        numVertices, indices,
                                        numIndices);
}

RwBool RwIm2DRenderTriangle_BUGFIX(RwOpenGLVertex* vertices,
                                   int32 vert1, int32 vert2,
                                   int32 vert3, int32 vert4) {
    return RwIm2DRenderTriangle(vertices, vert1, vert2, vert3, vert4);
}

RwBool RwIm2DRenderLine_BUGFIX(RwOpenGLVertex* vertices, int32 vert1,
                               int32 vert2, int32 vert3) {
    return RwIm2DRenderLine(vertices, vert1, vert2, vert3);
}
