// Host tests for RwAsync (basync.cpp). No device, no game
// process. The only external this TU calls is RwMatrixMultiply
// (reversed in RwMatrix.cpp); it gets a strong recording fake
// with the original mangled name. No libc/libm/std::/new/
// delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwAsync.h"

#include <cstdio>
#include <cstring>
#include <string>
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
static uint8& Pf(RwFrame* f) { return At<uint8>(f, 0x3); }
static RwFrame*& Parent(RwFrame* f) { return At<RwFrame*>(f, 0x8); }
static RwLLLink& DirtyLink(RwFrame* f) {
    return At<RwLLLink>(f, 0x10);
}
static unsigned char* Modelling(RwFrame* f) {
    return reinterpret_cast<unsigned char*>(f) + 0x20;
}
static unsigned char* Ltm(RwFrame* f) {
    return reinterpret_cast<unsigned char*>(f) + 0x60;
}
static RwLLLink& ObjectHead(RwFrame* f) {
    return At<RwLinkList>(f, 0xA0).link;
}
static RwFrame*& Child(RwFrame* f) { return At<RwFrame*>(f, 0xB0); }
static RwFrame*& Next(RwFrame* f) { return At<RwFrame*>(f, 0xB8); }

// ---- engine blocks ----
alignas(16) static unsigned char g_engine[0x400];
alignas(16) static unsigned char g_engine2[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;
static RwLLLink& DirtyHead(unsigned char* engine = g_engine) {
    return At<RwLinkList>(engine, 0x168).link;
}

// ---- recording fakes ----
struct MultiplyCall {
    RwMatrixTag* dst;
    const RwMatrixTag* src1;
    const RwMatrixTag* src2;
};
static std::vector<MultiplyCall> g_multiplies;
static void (*g_multiplyHook)(RwMatrixTag*);
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2) {
    g_multiplies.push_back({dst, src1, src2});
    if (g_multiplyHook)
        g_multiplyHook(dst);
    return dst;
}

static std::string g_syncOrder;
static void (*g_syncHook)(RwObjectHasFrame*);
static RwObjectHasFrame* RecordSync(RwObjectHasFrame* object) {
    g_syncOrder += static_cast<char>(object->object.type);
    if (g_syncHook)
        g_syncHook(object);
    return object;
}

// ---- fixtures ----
struct Frame {
    alignas(16) unsigned char storage[0xC8];
    RwFrame* f;
    explicit Frame(uint8 flags, unsigned char pattern) {
        std::memset(storage, 0, sizeof(storage));
        f = reinterpret_cast<RwFrame*>(storage);
        Pf(f) = flags;
        ObjectHead(f).next = &ObjectHead(f);
        ObjectHead(f).prev = &ObjectHead(f);
        for (int i = 0; i < 0x40; i++) {
            Modelling(f)[i] = static_cast<unsigned char>(pattern + i);
            Ltm(f)[i] = 0xEE;
        }
    }
};
struct Object {
    RwObjectHasFrame object;
    Object(Frame& frame, char id) {
        std::memset(&object, 0, sizeof(object));
        object.object.type = static_cast<uint8>(id);
        object.sync = &RecordSync;
        RwLLLink& head = ObjectHead(frame.f);
        object.lFrame.next = &head;
        object.lFrame.prev = head.prev;
        head.prev->next = &object.lFrame;
        head.prev = &object.lFrame;
    }
};
static void Link(Frame& parent, Frame& child, Frame* sibling) {
    Child(parent.f) = child.f;
    Parent(child.f) = parent.f;
    Next(child.f) = sibling ? sibling->f : nullptr;
    if (sibling)
        Parent(sibling->f) = parent.f;
}
static void QueueDirty(Frame& frame) { // append to dirty list
    RwLLLink& head = DirtyHead();
    RwLLLink& link = DirtyLink(frame.f);
    link.next = &head;
    link.prev = head.prev;
    head.prev->next = &link;
    head.prev = &link;
}
static bool Copied(Frame& frame) {
    return std::memcmp(Ltm(frame.f), Modelling(frame.f), 0x40) == 0;
}
static bool LtmUntouched(Frame& frame) {
    for (int i = 0; i < 0x40; i++)
        if (Ltm(frame.f)[i] != 0xEE)
            return false;
    return true;
}
static void Reset() {
    g_multiplies.clear();
    g_syncOrder.clear();
    g_syncHook = nullptr;
    g_multiplyHook = nullptr;
    RwEngineInstance = g_engine;
    DirtyHead().next = &DirtyHead();
    DirtyHead().prev = &DirtyHead();
    DirtyHead(g_engine2).next = &DirtyHead(g_engine2);
    DirtyHead(g_engine2).prev = &DirtyHead(g_engine2);
}

int main() {
    // Empty dirty list: returns TRUE, head reset self-linked.
    Reset();
    DirtyHead().prev = nullptr;
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(DirtyHead().next == &DirtyHead());
    CHECK(DirtyHead().prev == &DirtyHead());
    CHECK(g_multiplies.empty() && g_syncOrder.empty());

    // Root 0x15 (hierarchy+subtree LTM, static): LTM copy,
    // objects + children synced, dirty 0x04 passed down.
    // Root sync callback scribbles root flags (snapshot store
    // must overwrite); child A sync scribbles A flags (re-read
    // store must keep them except bits 0x0C).
    Reset();
    Frame root(0x15, 0x10), a(0x00, 0x20), g(0x00, 0x30),
        b(0x0A, 0x40);
    Link(root, a, &b);
    Link(a, g, nullptr);
    Object oRoot(root, 'R'), oA(a, 'A'), oG(g, 'G'), oB(b, 'B');
    g_syncHook = [](RwObjectHasFrame* object) {
        if (object->object.type == 'R')
            Pf(reinterpret_cast<RwFrame*>(
                reinterpret_cast<char*>(object->object.parent))) =
                0xFF;
    };
    oRoot.object.object.parent = root.f;
    QueueDirty(root);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(Copied(root));
    CHECK(g_syncOrder == "RAGB"); // preorder, child before sibling
    CHECK(g_multiplies.size() == 3); // A, G, B (combined & 0x04)
    CHECK(g_multiplies[0].dst ==
              reinterpret_cast<RwMatrixTag*>(Ltm(a.f)));
    CHECK(g_multiplies[0].src1 ==
              reinterpret_cast<RwMatrixTag*>(Modelling(a.f)));
    CHECK(g_multiplies[0].src2 ==
              reinterpret_cast<RwMatrixTag*>(Ltm(root.f)));
    CHECK(g_multiplies[1].dst ==
              reinterpret_cast<RwMatrixTag*>(Ltm(g.f)));
    CHECK(g_multiplies[1].src2 ==
              reinterpret_cast<RwMatrixTag*>(Ltm(a.f)));
    CHECK(g_multiplies[2].dst ==
              reinterpret_cast<RwMatrixTag*>(Ltm(b.f)));
    CHECK(g_multiplies[2].src2 ==
              reinterpret_cast<RwMatrixTag*>(Ltm(root.f)));
    CHECK(Pf(root.f) == 0x10); // 0x15 & 0xF0, snapshot wins
    CHECK(Pf(a.f) == 0x00);
    CHECK(Pf(g.f) == 0x00);
    CHECK(Pf(b.f) == 0x02); // 0x0A & 0xF3
    CHECK(DirtyHead().next == &DirtyHead());
    CHECK(DirtyHead().prev == &DirtyHead());

    // Child flag scribble survives the re-read clear (0xF3).
    Reset();
    Frame root2(0x11, 0x10), a2(0x00, 0x20);
    Link(root2, a2, nullptr);
    Object oA2(a2, 'A');
    oA2.object.object.parent = a2.f;
    g_syncHook = [](RwObjectHasFrame* object) {
        Pf(static_cast<RwFrame*>(object->object.parent)) = 0xFF;
    };
    QueueDirty(root2);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(Pf(a2.f) == 0xF3);
    CHECK(Pf(root2.f) == 0x10);

    // Root bit 0x01 clear: NoLTM walk even with 0x04 set —
    // no copy, no multiplies, subtree-obj bit cleared only.
    Reset();
    Frame root3(0x1C, 0x10), a3(0x0C, 0x20), b3(0x08, 0x30);
    Link(root3, a3, &b3);
    Object oRoot3(root3, 'R'), oA3(a3, 'A'), oB3(b3, 'B');
    QueueDirty(root3);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(LtmUntouched(root3));
    CHECK(g_multiplies.empty());
    CHECK(g_syncOrder == "RAB");
    CHECK(Pf(root3.f) == 0x10); // 0x1C & 0xF0
    CHECK(Pf(a3.f) == 0x04);    // 0x0C & 0xF7
    CHECK(Pf(b3.f) == 0x00);

    // Root 0x01 only: no copy, dirty 0 passed down; a frame's
    // own 0x04 still triggers its multiply.
    Reset();
    Frame root4(0x01, 0x10), a4(0x08, 0x20), g4(0x04, 0x30);
    Link(root4, a4, nullptr);
    Link(a4, g4, nullptr);
    Object oG4(g4, 'G');
    QueueDirty(root4);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(LtmUntouched(root4));
    CHECK(g_multiplies.size() == 1);
    CHECK(g_multiplies[0].dst ==
          reinterpret_cast<RwMatrixTag*>(Ltm(g4.f)));
    CHECK(g_multiplies[0].src2 ==
          reinterpret_cast<RwMatrixTag*>(Ltm(a4.f)));
    CHECK(Pf(root4.f) == 0x00);
    CHECK(Pf(a4.f) == 0x00); // 0x08 & 0xF3
    CHECK(Pf(g4.f) == 0x00); // 0x04 & 0xF3

    // Two queued roots walk in list order; head reset after.
    Reset();
    Frame root5(0x02, 0x10), root6(0x02, 0x20);
    Object o5(root5, '5'), o6(root6, '6');
    QueueDirty(root5);
    QueueDirty(root6);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(g_syncOrder == "56");
    CHECK(Pf(root5.f) == 0x00 && Pf(root6.f) == 0x00);
    CHECK(DirtyHead().next == &DirtyHead());

    // Engine swapped by a sync callback mid-walk: the reset
    // lands on the re-read engine, the old head is left alone.
    Reset();
    Frame root7(0x02, 0x10);
    Object o7(root7, '7');
    g_syncHook = [](RwObjectHasFrame*) {
        RwEngineInstance = g_engine2;
    };
    DirtyHead(g_engine2).next = nullptr;
    DirtyHead(g_engine2).prev = nullptr;
    QueueDirty(root7);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(DirtyHead(g_engine2).next == &DirtyHead(g_engine2));
    CHECK(DirtyHead(g_engine2).prev == &DirtyHead(g_engine2));
    CHECK(DirtyHead().next == &DirtyLink(root7.f)); // untouched

    // _rwFrameSyncHierarchyLTM, root 0xFF: copy, full byte
    // passed down, no object sync, bit 0x08 survives below,
    // root store is snapshot & 0xFA even if multiply scribbles.
    Reset();
    Frame root8(0xFF, 0x10), a8(0x00, 0x20), b8(0x08, 0x30);
    Link(root8, a8, &b8);
    Object oRoot8(root8, 'R'), oA8(a8, 'A');
    static RwFrame* scribbleRoot;
    scribbleRoot = root8.f;
    g_multiplyHook = [](RwMatrixTag*) { Pf(scribbleRoot) = 0x00; };
    _rwFrameSyncHierarchyLTM(root8.f);
    CHECK(Copied(root8));
    CHECK(g_syncOrder.empty());
    CHECK(g_multiplies.size() == 2); // A and B
    CHECK(Pf(root8.f) == 0xFA);
    CHECK(Pf(a8.f) == 0x00);
    CHECK(Pf(b8.f) == 0x08); // 0x08 & 0xFB

    // _rwFrameSyncHierarchyLTM, root 0x02: no copy, only a
    // frame's own 0x04 multiplies, root flags keep 0x02.
    Reset();
    Frame root9(0x02, 0x10), a9(0x00, 0x20), g9(0x04, 0x30);
    Link(root9, a9, nullptr);
    Link(a9, g9, nullptr);
    _rwFrameSyncHierarchyLTM(root9.f);
    CHECK(LtmUntouched(root9));
    CHECK(g_multiplies.size() == 1);
    CHECK(g_multiplies[0].dst ==
          reinterpret_cast<RwMatrixTag*>(Ltm(g9.f)));
    CHECK(Pf(root9.f) == 0x02);
    CHECK(Pf(a9.f) == 0x00);
    CHECK(Pf(g9.f) == 0x00); // 0x04 & 0xFB

    // Leaf root, no children/objects: both entry points.
    Reset();
    Frame leaf(0x05, 0x10);
    _rwFrameSyncHierarchyLTM(leaf.f);
    CHECK(Copied(leaf));
    CHECK(Pf(leaf.f) == 0x00); // 0x05 & 0xFA
    Frame leaf2(0x03, 0x20);
    QueueDirty(leaf2);
    CHECK(_rwFrameSyncDirty() == 1);
    CHECK(LtmUntouched(leaf2)); // 0x04 clear: no copy
    CHECK(Pf(leaf2.f) == 0x00);

    if (failures == 0)
        std::printf("test_rw_async: all checks passed\n");
    return failures ? 1 : 0;
}
