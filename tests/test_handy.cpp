// Host tests for Handy (RwStuff/handy.cpp). No device, no game
// process. Build with Handy.cpp and Core/KeyGen.cpp (the real,
// already-reversed CKeyGen::GetUppercaseKey):
//   g++ -std=c++17 -O2 tests/test_handy.cpp
//       source/game/Renderer/Handy.cpp source/game/Core/KeyGen.cpp
// The RenderWare externals Handy.cpp calls are not reversed
// yet, so they get strong recording fakes with the original
// mangled names. CTimeCycle::m_CurrentColours storage is a
// weak definition (the strong one lives in TimeCycle.cpp).
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/Handy.h"

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Core/TimeCycle.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

__attribute__((weak)) CColourSet CTimeCycle::m_CurrentColours;
__attribute__((weak)) int32 g2dEffectPluginOffset = 0x40;

// ---- fake matrix: pos at 0x30, size 0x40 ----
struct FakeMatrix {
    float pad00[12];
    RwV3d pos; // 0x30
    float pad3C;
};
VALIDATE_SIZE(FakeMatrix, 0x40);
VALIDATE_OFFSET(FakeMatrix, pos, 0x30);
struct RwMatrixTag; // incomplete, as in Handy.cpp
static RwMatrixTag* AsMatrix(FakeMatrix* m) {
    return reinterpret_cast<RwMatrixTag*>(m);
}

// ---- recording state ----
static std::vector<std::pair<int32, uintptr_t>> g_states;
static std::vector<RpAtomic*> g_atomics;
static std::vector<RwObject*> g_objects;
static std::map<RwFrame*, std::vector<RwFrame*>> g_children;
static std::map<RwFrame*, RpHAnimHierarchy*> g_frameHierarchy;
static std::vector<RpMaterial*> g_materials;
static int32 g_numAtomics;
static int g_resyncs;
static int g_ltmCalls;
static int g_forAllChildrenCalls;
static FakeMatrix g_ltm;
static RpHAnimHierarchy* g_skinHierarchy;
static void* g_skin;
static int32 g_numBones;
static FakeMatrix g_skinToBone[8];
static FakeMatrix g_hierarchyMatrices[8];
static int g_lockCalls;
static int32 g_lockMode;
static int g_unlockCalls;
static int g_materialDestroyCalls;
static int g_animDestroyCalls;
static int g_im2dCalls;
static int32 g_im2dLastArg;

enum RwRenderState : int32;
int32 RwRenderStateSet(RwRenderState state, void* value) {
    g_states.push_back(
        {static_cast<int32>(state),
         reinterpret_cast<uintptr_t>(value)});
    return 1;
}
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*cb)(RpAtomic*, void*),
                              void* data) {
    for (RpAtomic* atomic : g_atomics)
        if (!cb(atomic, data))
            break;
    return clump;
}
RwFrame* RwFrameForAllObjects(RwFrame* frame,
                              RwObject* (*cb)(RwObject*, void*),
                              void* data) {
    for (RwObject* object : g_objects)
        if (!cb(object, data))
            break;
    return frame;
}
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*cb)(RwFrame*, void*),
                               void* data) {
    g_forAllChildrenCalls++;
    for (RwFrame* child : g_children[frame])
        if (!cb(child, data))
            break;
    return frame;
}
const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*cb)(RwTexture*, void*), void* data) {
    const RwLLLink* head = &dict->texturesInDict;
    for (const RwLLLink* node = head->next; node != head;
         node = node->next) {
        RwTexture* texture = reinterpret_cast<RwTexture*>(
            const_cast<char*>(reinterpret_cast<const char*>(node)) -
            0x10);
        if (!cb(texture, data))
            break;
    }
    return dict;
}
int32 RpClumpGetNumAtomics(RpClump*) { return g_numAtomics; }
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic) {
    g_resyncs++;
    return atomic;
}
RwMatrixTag* RwFrameGetLTM(RwFrame* frame) {
    g_ltmCalls++;
    g_ltm = At<FakeMatrix>(frame, 0x20);
    g_ltm.pos.x += 100.0f; // distinguishable from modelling
    return AsMatrix(&g_ltm);
}
RwMatrixTag* RwMatrixInvert(RwMatrixTag* out, const RwMatrixTag* in) {
    FakeMatrix* o = reinterpret_cast<FakeMatrix*>(out);
    const FakeMatrix* i = reinterpret_cast<const FakeMatrix*>(in);
    *o = *i;
    o->pos = {-i->pos.x, -i->pos.y, -i->pos.z};
    return out;
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 n,
                            const RwMatrixTag* matrix) {
    const FakeMatrix* m = reinterpret_cast<const FakeMatrix*>(matrix);
    for (int32 i = 0; i < n; i++)
        out[i] = {in[i].x + m->pos.x, in[i].y + m->pos.y,
                  in[i].z + m->pos.z};
    return out;
}
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame) {
    auto it = g_frameHierarchy.find(frame);
    return it == g_frameHierarchy.end() ? nullptr : it->second;
}
// Source Handy.cpp mendeklarasikan extern "C" (nama polos
// dynsym asli); stub mangled C++ tak pernah terpakai dan
// versi lib membaca plugin atomic -> hierarchy null -> SEGV.
extern "C" RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(RpAtomic*) {
    return g_skinHierarchy;
}
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*) {
    return AsMatrix(g_hierarchyMatrices);
}
RpGeometry* RpGeometryLock(RpGeometry* geometry, int32 mode) {
    g_lockCalls++;
    g_lockMode = mode;
    return geometry;
}
RpGeometry* RpGeometryUnlock(RpGeometry* geometry) {
    g_unlockCalls++;
    return geometry;
}
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data) {
    for (RpMaterial* material : g_materials)
        if (!cb(material, data))
            break;
    return geometry;
}
struct RpMaterialList;
int32 _rpMaterialListFindMaterialIndex(const RpMaterialList* matList,
                                       const RpMaterial* material) {
    // matList == &geometry->materials, geometry at -0x28.
    RpGeometry* geometry = reinterpret_cast<RpGeometry*>(
        const_cast<char*>(reinterpret_cast<const char*>(matList)) -
        0x28);
    for (int32 i = 0; i < geometry->numMaterials; i++)
        if (geometry->materials[i] == material)
            return i;
    return -1;
}
int32 RpMaterialDestroy(RpMaterial*) {
    g_materialDestroyCalls++;
    return 1;
}
struct RtAnimAnimation;
int32 RtAnimAnimationDestroy(RtAnimAnimation*) {
    g_animDestroyCalls++;
    return 1;
}
int32 RwIm2DRenderPrimitive(RwPrimitiveType, RwOpenGLVertex*,
                            int32 numVertices) {
    g_im2dCalls++;
    g_im2dLastArg = numVertices;
    return 42;
}
int32 RwIm2DRenderIndexedPrimitive(RwPrimitiveType, RwOpenGLVertex*,
                                   int32, uint16*, int32 numIndices) {
    g_im2dCalls++;
    g_im2dLastArg = numIndices;
    return 43;
}
int32 RwIm2DRenderTriangle(RwOpenGLVertex*, int32, int32, int32,
                           int32 vert4) {
    g_im2dCalls++;
    g_im2dLastArg = vert4;
    return 44;
}
int32 RwIm2DRenderLine(RwOpenGLVertex*, int32, int32, int32 vert3) {
    g_im2dCalls++;
    g_im2dLastArg = vert3;
    return 45;
}
extern "C" {
void* RpSkinGeometryGetSkin(RpGeometry*) { return g_skin; }
int32 RpSkinGetNumBones(void*) { return g_numBones; }
RwMatrixTag* RpSkinGetSkinToBoneMatrices(void*) {
    return AsMatrix(g_skinToBone);
}
}

// ---- fixtures ----
static RwFrame* MakeFrame(RwV3d modellingPos) {
    RwFrame* frame = new RwFrame{};
    At<FakeMatrix>(frame, 0x20).pos = modellingPos;
    return frame;
}
static RpClump* MakeClump(RwFrame* frame) {
    RpClump* clump = new RpClump{};
    clump->object.parent = frame;
    return clump;
}
static RpAtomic* MakeAtomic(RpClump* clump, RwV3d center,
                            float radius, int32 interpFlags = 0) {
    RpAtomic* atomic = new RpAtomic{};
    atomic->geometry = new RpGeometry{};
    At<RwSphere>(atomic, 0x38) = {center, radius};
    At<RpClump*>(atomic, 0x58) = clump;
    At<int32>(atomic, 0x78) = interpFlags;
    return atomic;
}
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
static bool VecNear(RwV3d v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

int main() {
    // Empty debug/Obrs functions: callable, no state change.
    CreateDebugFont();
    DestroyDebugFont();
    ObrsPrintfString("x", 1, 2);
    FlushObrsPrintfs();

    // DefinedState / DefinedState2d sequences + fog packing.
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 0x12;
    CTimeCycle::m_CurrentColours.m_nSkyBottomGreen = 0x34;
    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue = 0x56;
    DefinedState();
    const std::vector<std::pair<int32, uintptr_t>> wantState = {
        {2, 1}, {5, 1}, {6, 1}, {8, 1}, {7, 2}, {9, 2}, {12, 0},
        {10, 5}, {11, 6}, {13, 0xFF000000}, {14, 0},
        {15, 0xFF123456}, {16, 1}, {20, 1}, {29, 5}, {30, 2}};
    CHECK(g_states == wantState);
    g_states.clear();
    DefinedState2d();
    const std::vector<std::pair<int32, uintptr_t>> want2d = {
        {2, 1}, {5, 0}, {6, 0}, {8, 0}, {7, 2}, {9, 2}, {12, 0},
        {10, 5}, {11, 6}, {13, 0xFF000000}, {14, 0}, {20, 1},
        {29, 5}, {30, 2}};
    CHECK(g_states == want2d);

    // First/second searches.
    RwFrame* frame = MakeFrame({0, 0, 0});
    RpClump* clump = MakeClump(frame);
    RpAtomic* a1 = MakeAtomic(clump, {0, 0, 0}, 1);
    RpAtomic* a2 = MakeAtomic(clump, {2, 0, 0}, 1);
    g_atomics = {a1, a2};
    CHECK(GetFirstAtomic(clump) == a1);
    RwObject o1{}, o2{}, o3{};
    g_objects = {&o1, &o2, &o3};
    CHECK(GetFirstObject(frame) == &o1);
    CHECK(GetSecondObject(frame) == &o2);
    g_objects = {&o1};
    CHECK(GetSecondObject(frame) == &o1); // only one: it is stored
    RwFrame* child1 = MakeFrame({0, 0, 0});
    RwFrame* child2 = MakeFrame({0, 0, 0});
    g_children[frame] = {child1, child2};
    CHECK(GetFirstChild(frame) == child1);
    RwTexDictionary dict{};
    RwTexture tex1{}, tex2{};
    dict.texturesInDict = {&tex1.lInDictionary, &tex2.lInDictionary};
    tex1.lInDictionary = {&tex2.lInDictionary, &dict.texturesInDict};
    tex2.lInDictionary = {&dict.texturesInDict, &tex1.lInDictionary};
    std::strcpy(tex1.name, "alpha");
    std::strcpy(tex2.name, "beta");
    CHECK(GetFirstTexture(&dict) == &tex1);
    CHECK(RwTexDictionaryFindHashNamedTexture(
              &dict, CKeyGen::GetUppercaseKey("BETA")) == &tex2);
    CHECK(RwTexDictionaryFindHashNamedTexture(&dict, 0xDEADBEEF) ==
          nullptr);

    // Get2DEffectAtomic: plugin block at geometry+offset.
    g_atomics = {a1, a2};
    At<void*>(a1->geometry, g2dEffectPluginOffset) = nullptr;
    static int32 effectCount = 0;
    At<void*>(a2->geometry, g2dEffectPluginOffset) = &effectCount;
    CHECK(Get2DEffectAtomic(clump) == nullptr); // count 0: no match
    effectCount = 3;
    CHECK(Get2DEffectAtomic(clump) == a2);

    // Bounding sphere, modelling matrices (useLTM=false).
    At<FakeMatrix>(frame, 0x20).pos = {10, 0, 0};
    g_numAtomics = 2;
    RwSphere sphere{};
    CHECK(RpClumpGetBoundingSphere(nullptr, &sphere, false) ==
          nullptr);
    CHECK(RpClumpGetBoundingSphere(clump, nullptr, false) == nullptr);
    g_numAtomics = 0;
    CHECK(RpClumpGetBoundingSphere(clump, &sphere, false) == nullptr);
    CHECK(VecNear(sphere.center, 0, 0, 0) && sphere.radius == 0);
    g_numAtomics = 2;
    g_resyncs = 0;
    CHECK(RpClumpGetBoundingSphere(clump, &sphere, false) == clump);
    // Centers (10,0,0),(12,0,0) mean (11,0,0); radius covers
    // 1+1=2; back to local: (1,0,0).
    CHECK(VecNear(sphere.center, 1, 0, 0));
    CHECK(Near(sphere.radius, 2.0f));
    CHECK(g_resyncs == 0);
    // useLTM=true with interpolator flag bit1: center resyncs
    // once per atomic, radius twice per atomic.
    At<int32>(a1, 0x78) = 2;
    At<int32>(a2, 0x78) = 2;
    g_resyncs = 0;
    g_ltmCalls = 0;
    CHECK(RpClumpGetBoundingSphere(clump, &sphere, true) == clump);
    CHECK(g_resyncs == 2 * (1 + 2));
    CHECK(g_ltmCalls == 2 + 2 + 1);
    CHECK(VecNear(sphere.center, 1, 0, 0)); // LTM offset cancels
    CHECK(Near(sphere.radius, 2.0f));
    At<int32>(a1, 0x78) = 0;
    At<int32>(a2, 0x78) = 0;

    // Hierarchy searches: double child search quirk.
    RpHAnimHierarchy hierarchy{};
    g_forAllChildrenCalls = 0;
    CHECK(GetAnimHierarchyFromFrame(frame) == nullptr);
    CHECK(g_forAllChildrenCalls == 2 + 2 * 2); // 2 passes, 2 kids
    g_frameHierarchy[child2] = &hierarchy;
    CHECK(GetAnimHierarchyFromFrame(frame) == &hierarchy);
    CHECK(GetAnimHierarchyFromClump(clump) == &hierarchy);
    g_frameHierarchy[frame] = &hierarchy;
    g_forAllChildrenCalls = 0;
    CHECK(GetAnimHierarchyFromFrame(frame) == &hierarchy);
    CHECK(g_forAllChildrenCalls == 0);
    g_frameHierarchy.clear();
    g_skinHierarchy = &hierarchy;
    g_atomics = {a1, a2};
    CHECK(GetAnimHierarchyFromSkinClump(clump) == &hierarchy);

    // Skin bone positions.
    static int32 skinStorage;
    g_skin = &skinStorage;
    g_numBones = 4;
    for (auto& m : g_skinToBone)
        m = FakeMatrix{};
    g_skinToBone[1].pos = {1, 0, 0};
    g_skinToBone[2].pos = {0, 2, 0};
    g_skinToBone[3].pos = {0, 0, 3};
    RpHAnimNodeInfo nodes[4]{};
    nodes[1].flags = 2; // push parent
    nodes[2].flags = 1; // pop parent
    hierarchy.pNodeInfo = nodes;
    g_atomics = {a1};
    RwV3d table[4] = {{9, 9, 9}, {}, {}, {}};
    SkinGetBonePositionsToTable(clump, table);
    CHECK(VecNear(table[0], 0, 0, 0));
    CHECK(VecNear(table[1], -1, 0, 0)); // parent 0
    CHECK(VecNear(table[2], 1, -2, 0)); // parent 1
    CHECK(VecNear(table[3], 0, 0, -3)); // parent 0 after pop
    SkinGetBonePositionsToTable(clump, nullptr); // no crash
    // First SkinGetBonePositions fills the shared table...
    SkinGetBonePositions(clump);
    for (auto& m : g_hierarchyMatrices)
        m = FakeMatrix{};
    SkinSetBonePositions(clump);
    CHECK(VecNear(g_hierarchyMatrices[1].pos, -1, 0, 0));
    CHECK(VecNear(g_hierarchyMatrices[2].pos, 0, -2, 0));
    CHECK(VecNear(g_hierarchyMatrices[3].pos, 0, 0, -3));
    // ...and a second call is a no-op even with new data.
    g_skinToBone[1].pos = {50, 0, 0};
    SkinGetBonePositions(clump);
    for (auto& m : g_hierarchyMatrices)
        m = FakeMatrix{};
    SkinSetBonePositions(clump);
    CHECK(VecNear(g_hierarchyMatrices[1].pos, -1, 0, 0));
    g_skinToBone[1].pos = {1, 0, 0};

    // AtomicRemoveAnimFromSkinCB.
    struct FakeInterpolator {
        void* pAnim;
    };
    FakeInterpolator interpolator{&skinStorage};
    hierarchy.currentAnim = &interpolator;
    g_animDestroyCalls = 0;
    CHECK(AtomicRemoveAnimFromSkinCB(a1, nullptr) == a1);
    CHECK(g_animDestroyCalls == 1);
    CHECK(interpolator.pAnim == nullptr);
    CHECK(AtomicRemoveAnimFromSkinCB(a1, nullptr) == a1);
    CHECK(g_animDestroyCalls == 1); // already null: no destroy
    g_skin = nullptr;
    interpolator.pAnim = &skinStorage;
    AtomicRemoveAnimFromSkinCB(a1, nullptr);
    CHECK(g_animDestroyCalls == 1); // no skin: untouched
    g_skin = &skinStorage;

    // TL/TS conversion gates.
    RpGeometry* geo = a1->geometry;
    geo->flags = 1;
    g_lockCalls = g_unlockCalls = 0;
    CHECK(RpAtomicConvertGeometryToTL(a1));
    CHECK(geo->flags == 0);
    CHECK(g_lockCalls == 1 && g_lockMode == 0xFFF &&
          g_unlockCalls == 1);
    CHECK(!RpAtomicConvertGeometryToTL(a1)); // bit0 now clear
    CHECK(RpAtomicConvertGeometryToTS(a1));
    CHECK(geo->flags == 1);
    CHECK(!RpAtomicConvertGeometryToTS(a1)); // bit0 set
    geo->flags = 0x01000000;
    CHECK(!RpAtomicConvertGeometryToTL(a1)); // mask != 1
    CHECK(!RpAtomicConvertGeometryToTS(a1)); // mask != 0
    geo->flags = 0x01000001;
    CHECK(!RpAtomicConvertGeometryToTL(a1));
    // Clump variants: bool accumulates over atomics.
    a1->geometry->flags = 1;
    a2->geometry->flags = 1;
    g_atomics = {a1, a2};
    CHECK(RpClumpConvertGeometryToTL(clump));
    CHECK(a1->geometry->flags == 0 && a2->geometry->flags == 0);
    CHECK(!RpClumpConvertGeometryToTL(clump));
    CHECK(RpClumpConvertGeometryToTS(clump));
    CHECK(a1->geometry->flags == 1 && a2->geometry->flags == 1);

    // Filter mode: low byte into filterAddressing.
    RpMaterial mat1{}, mat2{};
    RwTexture texA{}, texB{};
    At<uint32>(&texA, 0x60) = 0xAABBCCDD;
    At<uint32>(&texB, 0x60) = 0x11223344;
    mat1.texture = &texA;
    mat2.texture = nullptr;
    g_materials = {&mat1, &mat2};
    CHECK(SetFilterModeOnAtomicsTextures(
        a1, static_cast<RwTextureFilterMode>(0x105)));
    CHECK(At<uint32>(&texA, 0x60) == 0xAABBCC05);
    mat2.texture = &texB;
    g_atomics = {a1};
    CHECK(SetFilterModeOnClumpsTextures(
        clump, static_cast<RwTextureFilterMode>(2)));
    CHECK(At<uint32>(&texA, 0x60) == 0xAABBCC02);
    CHECK(At<uint32>(&texB, 0x60) == 0x11223302);
    CHECK(forceLinearFilteringMatTexturesCB(
              &mat1, reinterpret_cast<void*>(uintptr_t(7))) == &mat1);
    CHECK(At<uint8>(&texA, 0x60) == 7);

    // Material replacement across meshes.
    RpGeometry geo2{};
    RpMaterial oldMat{}, newMat{}, otherMat{};
    RpMaterial* materials[2] = {&oldMat, &otherMat};
    geo2.materials = materials;
    geo2.numMaterials = 2;
    alignas(16) static char meshHeader[0x28 + 3 * 0x20];
    std::memset(meshHeader, 0, sizeof(meshHeader));
    At<uint16>(meshHeader, 0x04) = 3;
    At<RpMaterial*>(meshHeader, 0x28) = &oldMat;
    At<RpMaterial*>(meshHeader, 0x28 + 0x20) = &otherMat;
    At<RpMaterial*>(meshHeader, 0x28 + 0x40) = &oldMat;
    geo2.mesh = meshHeader;
    newMat.refCount = 5;
    g_materialDestroyCalls = 0;
    CHECK(RpGeometryReplaceOldMaterialWithNewMaterial(
        &geo2, &oldMat, &newMat));
    CHECK(materials[0] == &newMat && materials[1] == &otherMat);
    CHECK(At<RpMaterial*>(meshHeader, 0x28) == &newMat);
    CHECK(At<RpMaterial*>(meshHeader, 0x28 + 0x20) == &otherMat);
    CHECK(At<RpMaterial*>(meshHeader, 0x28 + 0x40) == &newMat);
    CHECK(newMat.refCount == 7); // once per replaced mesh
    CHECK(g_materialDestroyCalls == 2);
    CHECK(!RpGeometryReplaceOldMaterialWithNewMaterial(
        &geo2, &oldMat, &newMat));

    // BUGFIX wrappers pass through.
    CHECK(RwIm2DRenderPrimitive_BUGFIX(
              static_cast<RwPrimitiveType>(1), nullptr, 9) == 42);
    CHECK(g_im2dLastArg == 9);
    CHECK(RwIm2DRenderIndexedPrimitive_BUGFIX(
              static_cast<RwPrimitiveType>(1), nullptr, 9, nullptr,
              12) == 43);
    CHECK(g_im2dLastArg == 12);
    CHECK(RwIm2DRenderTriangle_BUGFIX(nullptr, 0, 1, 2, 3) == 44);
    CHECK(g_im2dLastArg == 3);
    CHECK(RwIm2DRenderLine_BUGFIX(nullptr, 0, 1, 2) == 45);
    CHECK(g_im2dLastArg == 2);
    CHECK(g_im2dCalls == 4);

    if (failures == 0)
        std::printf("test_handy: all checks passed\n");
    return failures ? 1 : 0;
}
