// Host tests for PedFightFree (4 free functions of
// Peds/PedFight.cpp). No device, no game process; the
// RenderWare/CVisibilityPlugins externals and pNastyClump
// are stubbed (weak, repo pattern) with an order log.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Peds/PedFightFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static std::string g_log;
static void Log(const char* s) { g_log += s; g_log += ';'; }

__attribute__((weak)) RpClump* g_pNastyClump
    asm("pNastyClump");

static RwFrame* g_forAllObjectsFrame = nullptr;
static RwObjectCallBack g_forAllObjectsCb = nullptr;
static void* g_forAllObjectsData = nullptr;
static RwObject* g_objectToVisit = nullptr;
__attribute__((weak)) RwFrame* RwFrameForAllObjects(
    RwFrame* frame, RwObjectCallBack callBack, void* data) {
    Log("objects");
    g_forAllObjectsFrame = frame;
    g_forAllObjectsCb = callBack;
    g_forAllObjectsData = data;
    if (g_objectToVisit) {
        RwObject* object = g_objectToVisit;
        g_objectToVisit = nullptr; // visit once, no recursion
        callBack(object, data);
    }
    return frame;
}

static RwFrame* g_forAllChildrenFrame = nullptr;
static RwFrameCallBack g_forAllChildrenCb = nullptr;
static void* g_forAllChildrenData = nullptr;
static RwFrame* g_childToVisit = nullptr;
__attribute__((weak)) RwFrame* RwFrameForAllChildren(
    RwFrame* frame, RwFrameCallBack callBack, void* data) {
    Log("children");
    g_forAllChildrenFrame = frame;
    g_forAllChildrenCb = callBack;
    g_forAllChildrenData = data;
    if (g_childToVisit) {
        RwFrame* child = g_childToVisit;
        g_childToVisit = nullptr; // visit once
        callBack(child, data);
    }
    return frame;
}

static RwFrame* g_createdFrame = nullptr;
__attribute__((weak)) RwFrame* RwFrameCreate() {
    Log("create");
    return g_createdFrame;
}

static RwFrame* g_addChildParent = nullptr;
static RwFrame* g_addChildChild = nullptr;
__attribute__((weak)) RwFrame* RwFrameAddChild(
    RwFrame* parent, RwFrame* child) {
    Log("addchild");
    g_addChildParent = parent;
    g_addChildChild = child;
    return parent;
}

static RwFrame* g_transformFrame = nullptr;
static const RwMatrixTag* g_transformMatrix = nullptr;
static RwOpCombineType g_transformOp = rwCOMBINEPOSTCONCAT;
__attribute__((weak)) RwFrame* RwFrameTransform(
    RwFrame* frame, const RwMatrixTag* transform,
    RwOpCombineType combineOp) {
    Log("transform");
    g_transformFrame = frame;
    g_transformMatrix = transform;
    g_transformOp = combineOp;
    return frame;
}

static RpAtomic* g_cloneSource = nullptr;
static RpAtomic* g_cloneResult = nullptr;
__attribute__((weak)) RpAtomic* RpAtomicClone(
    RpAtomic* atomic) {
    Log("clone");
    g_cloneSource = atomic;
    return g_cloneResult;
}

static RpAtomic* g_setFrameAtomic = nullptr;
static RwFrame* g_setFrameFrame = nullptr;
static void (*g_onSetFrame)() = nullptr;
__attribute__((weak)) RpAtomic* RpAtomicSetFrame(
    RpAtomic* atomic, RwFrame* frame) {
    Log("setframe");
    g_setFrameAtomic = atomic;
    g_setFrameFrame = frame;
    if (g_onSetFrame)
        g_onSetFrame();
    return atomic;
}

static RpClump* g_addAtomicClump = nullptr;
static RpAtomic* g_addAtomicAtomic = nullptr;
__attribute__((weak)) RpClump* RpClumpAddAtomic(
    RpClump* clump, RpAtomic* atomic) {
    Log("addatomic");
    g_addAtomicClump = clump;
    g_addAtomicAtomic = atomic;
    return clump;
}

static RpAtomic* g_renderAtomic = nullptr;
static void* g_renderCallback =
    reinterpret_cast<void*>(static_cast<uintptr_t>(1));
__attribute__((weak)) void StubSetAtomicRenderCallback(
    RpAtomic* atomic, RpAtomic* (*callback)(RpAtomic*))
    asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallback"
        "EP8RpAtomicPFS1_S1_E");
__attribute__((weak)) void StubSetAtomicRenderCallback(
    RpAtomic* atomic, RpAtomic* (*callback)(RpAtomic*)) {
    Log("setrender");
    g_renderAtomic = atomic;
    g_renderCallback = reinterpret_cast<void*>(callback);
}

// ---- fake objects (raw buffers; RW ctors live elsewhere) ----
alignas(16) static uint8 g_frameBuf[sizeof(RwFrame)];
alignas(16) static uint8 g_childBuf[sizeof(RwFrame)];
alignas(16) static uint8 g_newFrameBuf[sizeof(RwFrame)];
alignas(16) static uint8 g_parentBuf[sizeof(RwFrame)];
alignas(16) static uint8 g_atomicBuf[sizeof(RpAtomic)];
alignas(16) static uint8 g_cloneBuf[sizeof(RpAtomic)];
alignas(16) static uint8 g_clumpBuf[sizeof(RpClump)];
alignas(16) static uint8 g_clump2Buf[sizeof(RpClump)];

static RwFrame* Frame() {
    return reinterpret_cast<RwFrame*>(g_frameBuf);
}
static RwFrame* Child() {
    return reinterpret_cast<RwFrame*>(g_childBuf);
}
static RwFrame* NewFrame() {
    return reinterpret_cast<RwFrame*>(g_newFrameBuf);
}
static RwFrame* Parent() {
    return reinterpret_cast<RwFrame*>(g_parentBuf);
}
static RpAtomic* Atomic() {
    return reinterpret_cast<RpAtomic*>(g_atomicBuf);
}
static RpAtomic* Clone() {
    return reinterpret_cast<RpAtomic*>(g_cloneBuf);
}
static RpClump* Clump() {
    return reinterpret_cast<RpClump*>(g_clumpBuf);
}
static RpClump* Clump2() {
    return reinterpret_cast<RpClump*>(g_clump2Buf);
}

static void Reset() {
    g_log.clear();
    g_forAllObjectsFrame = nullptr;
    g_forAllObjectsCb = nullptr;
    g_forAllObjectsData = nullptr;
    g_objectToVisit = nullptr;
    g_forAllChildrenFrame = nullptr;
    g_forAllChildrenCb = nullptr;
    g_forAllChildrenData = nullptr;
    g_childToVisit = nullptr;
    g_createdFrame = NewFrame();
    g_addChildParent = nullptr;
    g_addChildChild = nullptr;
    g_transformFrame = nullptr;
    g_transformMatrix = nullptr;
    g_transformOp = rwCOMBINEPOSTCONCAT;
    g_cloneSource = nullptr;
    g_cloneResult = Clone();
    g_setFrameAtomic = nullptr;
    g_setFrameFrame = nullptr;
    g_onSetFrame = nullptr;
    g_addAtomicClump = nullptr;
    g_addAtomicAtomic = nullptr;
    g_renderAtomic = nullptr;
    g_renderCallback =
        reinterpret_cast<void*>(static_cast<uintptr_t>(1));
    g_pNastyClump = Clump();
    std::memset(g_frameBuf, 0xAA, sizeof(g_frameBuf));
    std::memset(g_atomicBuf, 0xBB, sizeof(g_atomicBuf));
}

int main() {
    // ---- SetPedAtomicVisibilityCB ----
    Reset();
    RwObject object{};
    object.type = 1;
    object.subType = 2;
    object.flags = 0xFF;
    object.privateFlags = 0x5A;
    // Non-zero data: nothing changes (hide-only quirk),
    // object returned.
    CHECK(SetPedAtomicVisibilityCB(
              &object,
              reinterpret_cast<void*>(
                  static_cast<uintptr_t>(1))) == &object);
    CHECK(object.flags == 0xFF);
    // Null data: only flags cleared.
    CHECK(SetPedAtomicVisibilityCB(&object, nullptr) ==
          &object);
    CHECK(object.flags == 0);
    CHECK(object.type == 1 && object.subType == 2 &&
          object.privateFlags == 0x5A);
    // Low-32-bit test (cbz w1): high bits alone count as
    // zero on a 64-bit host.
    object.flags = 0xFF;
    SetPedAtomicVisibilityCB(
        &object,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(0x100000000ull)));
    CHECK(object.flags == 0);
    object.flags = 0xFF;
    SetPedAtomicVisibilityCB(
        &object,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(0x100000001ull)));
    CHECK(object.flags == 0xFF);

    // ---- RecurseFrameChildrenVisibilityCB ----
    Reset();
    void* data =
        reinterpret_cast<void*>(static_cast<uintptr_t>(7));
    CHECK(RecurseFrameChildrenVisibilityCB(Frame(), data) ==
          Frame());
    CHECK(g_log == "objects;children;");
    CHECK(g_forAllObjectsFrame == Frame());
    CHECK(g_forAllObjectsCb == SetPedAtomicVisibilityCB);
    CHECK(g_forAllObjectsData == data);
    CHECK(g_forAllChildrenFrame == Frame());
    CHECK(g_forAllChildrenCb ==
          RecurseFrameChildrenVisibilityCB);
    // Quirk: data is not propagated to children.
    CHECK(g_forAllChildrenData == nullptr);

    // End to end: root object keeps flags with non-zero
    // data, the child frame's object is always cleared.
    Reset();
    RwObject rootObject{};
    rootObject.flags = 0xFF;
    RwObject childObject{};
    childObject.flags = 0xFF;
    g_objectToVisit = &rootObject;
    g_childToVisit = Child();
    // The child visit re-enters ForAllObjects; point it at
    // the child object by swapping after the root visit is
    // impossible from here, so check the root half plus the
    // recorded nullptr above, then the child half directly:
    RecurseFrameChildrenVisibilityCB(Frame(), data);
    CHECK(rootObject.flags == 0xFF);
    Reset();
    g_objectToVisit = &childObject;
    RecurseFrameChildrenVisibilityCB(Child(), nullptr);
    CHECK(childObject.flags == 0);

    // ---- CloneAtomicToFrameCB ----
    Reset();
    RwObject* atomicObject =
        reinterpret_cast<RwObject*>(Atomic());
    CHECK(CloneAtomicToFrameCB(atomicObject, NewFrame()) ==
          atomicObject); // original, not the clone
    CHECK(g_log == "clone;setframe;addatomic;setrender;");
    CHECK(g_cloneSource == Atomic());
    CHECK(g_setFrameAtomic == Clone());
    CHECK(g_setFrameFrame == NewFrame());
    CHECK(g_addAtomicClump == Clump()); // pNastyClump
    CHECK(g_addAtomicAtomic == Clone());
    CHECK(g_renderAtomic == Clone());
    CHECK(g_renderCallback == nullptr);

    // pNastyClump is loaded after RpAtomicSetFrame: swapping
    // it mid-call changes the clump used.
    Reset();
    g_onSetFrame = [] { g_pNastyClump = Clump2(); };
    CloneAtomicToFrameCB(atomicObject, NewFrame());
    CHECK(g_addAtomicClump == Clump2());

    // Null clone flows straight through (no null checks).
    Reset();
    g_cloneResult = nullptr;
    CHECK(CloneAtomicToFrameCB(atomicObject, NewFrame()) ==
          atomicObject);
    CHECK(g_log == "clone;setframe;addatomic;setrender;");
    CHECK(g_setFrameAtomic == nullptr &&
          g_addAtomicAtomic == nullptr &&
          g_renderAtomic == nullptr);

    // ---- RecurseFrameChildrenToCloneCB ----
    Reset();
    CHECK(RecurseFrameChildrenToCloneCB(Frame(), Parent()) ==
          NewFrame()); // the new frame, not the source
    CHECK(g_log ==
          "create;addchild;transform;objects;children;");
    CHECK(g_addChildParent == Parent());
    CHECK(g_addChildChild == NewFrame());
    CHECK(g_transformFrame == NewFrame());
    // Modelling matrix of the source frame, at +0x20.
    CHECK(g_transformMatrix ==
          reinterpret_cast<const RwMatrixTag*>(g_frameBuf +
                                               0x20));
    CHECK(g_transformOp == rwCOMBINEREPLACE);
    CHECK(g_forAllObjectsFrame == Frame());
    CHECK(g_forAllObjectsCb == CloneAtomicToFrameCB);
    CHECK(g_forAllObjectsData == NewFrame());
    CHECK(g_forAllChildrenFrame == Frame());
    CHECK(g_forAllChildrenCb ==
          RecurseFrameChildrenToCloneCB);
    CHECK(g_forAllChildrenData == NewFrame());

    // Null RwFrameCreate result flows straight through.
    Reset();
    g_createdFrame = nullptr;
    CHECK(RecurseFrameChildrenToCloneCB(Frame(), Parent()) ==
          nullptr);
    CHECK(g_log ==
          "create;addchild;transform;objects;children;");
    CHECK(g_addChildChild == nullptr);
    CHECK(g_transformFrame == nullptr);
    CHECK(g_forAllObjectsData == nullptr);
    CHECK(g_forAllChildrenData == nullptr);

    if (failures == 0)
        std::printf(
            "test_ped_fight_free: all checks passed\n");
    return failures ? 1 : 0;
}
