// Host tests for RwTypeHf (batypehf.cpp). No device, no game
// process. The only external this TU calls is
// RwFrameUpdateObjects (reversed in RwFrame.cpp); it gets a
// strong recording fake with the original mangled name. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs. A null
// object is deliberately NOT exercised — the original (and
// this port) dereferences object.parent unconditionally.
#undef NDEBUG
#include "../source/game/Renderer/RwTypeHf.h"

#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,    \
                        #cond);                                    \
            ++failures;                                            \
        }                                                          \
    } while (0)

// ---- recording fake ----
static std::vector<RwFrame*> g_updates;
static void (*g_updateHook)(RwFrame*);
RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    g_updates.push_back(frame);
    if (g_updateHook)
        g_updateHook(frame);
    return frame;
}

// ---- fixtures ----
// RwFrame is opaque padding; only objectList (+0xA0) is real
// here, the rest is a sentinel pattern that must survive.
struct Frame {
    alignas(16) unsigned char storage[0xC8];
    RwFrame* f;
    Frame() {
        std::memset(storage, 0xA5, sizeof(storage));
        f = reinterpret_cast<RwFrame*>(storage);
        Head().next = &Head();
        Head().prev = &Head();
    }
    RwLLLink& Head() {
        return *reinterpret_cast<RwLLLink*>(storage + 0xA0);
    }
    bool SentinelsIntact() const {
        for (int i = 0; i < 0xC8; i++) {
            if (i >= 0xA0 && i < 0xB0)
                continue;
            if (storage[i] != 0xA5)
                return false;
        }
        return true;
    }
};

static RwObjectHasFrame* RecordSync(RwObjectHasFrame* o) {
    return o;
}

struct Object {
    RwObjectHasFrame ohf;
    Object() {
        std::memset(&ohf, 0, sizeof(ohf));
        ohf.object.type = 7;
        ohf.object.privateFlags = 0x3C;
        ohf.sync = RecordSync;
    }
    RwLLLink* Link() { return &ohf.lFrame; }
    void* Parent() { return ohf.object.parent; }
};

// Walk frame's objectList both ways; expect exactly the given
// nodes in forward (head-first) order, head self-linked when
// empty.
static bool ListIs(Frame& frame, std::vector<RwLLLink*> want) {
    RwLLLink& head = frame.Head();
    std::vector<RwLLLink*> fwd;
    for (RwLLLink* n = head.next; n != &head; n = n->next) {
        fwd.push_back(n);
        if (fwd.size() > want.size())
            return false;
    }
    if (fwd != want)
        return false;
    std::vector<RwLLLink*> bwd;
    for (RwLLLink* n = head.prev; n != &head; n = n->prev) {
        bwd.push_back(n);
        if (bwd.size() > want.size())
            return false;
    }
    return bwd ==
           std::vector<RwLLLink*>(want.rbegin(), want.rend());
}

static Frame* g_hookFrame;
static Object* g_hookObject;
static bool g_sawAttached;
static void HookCheckAttached(RwFrame* f) {
    g_sawAttached = f == g_hookFrame->f &&
                    g_hookObject->Parent() == g_hookFrame->f &&
                    g_hookFrame->Head().next == g_hookObject->Link() &&
                    g_hookObject->ohf.lFrame.prev ==
                        &g_hookFrame->Head();
}

int main() {
    // ---- SetFrame on a fresh object: head insertion, parent
    // stored, UpdateObjects once, sync/type/flags untouched --
    {
        Frame frame;
        Object a;
        // Garbage lFrame must be overwritten, not unlinked
        // (parent is null, so no unlink happens).
        a.ohf.lFrame.next = reinterpret_cast<RwLLLink*>(0x10);
        a.ohf.lFrame.prev = reinterpret_cast<RwLLLink*>(0x20);
        g_updates.clear();
        _rwObjectHasFrameSetFrame(&a.ohf, frame.f);
        CHECK(a.Parent() == frame.f);
        CHECK(ListIs(frame, {a.Link()}));
        CHECK(a.ohf.lFrame.prev == &frame.Head());
        CHECK(a.ohf.lFrame.next == &frame.Head());
        CHECK(g_updates == std::vector<RwFrame*>{frame.f});
        CHECK(a.ohf.sync == RecordSync);
        CHECK(a.ohf.object.type == 7);
        CHECK(a.ohf.object.privateFlags == 0x3C);
        CHECK(frame.SentinelsIntact());
    }

    // ---- LIFO order + move between frames + same-frame move
    // to head ------------------------------------------------
    {
        Frame f1, f2;
        Object a, b, c;
        g_updates.clear();
        _rwObjectHasFrameSetFrame(&a.ohf, f1.f);
        _rwObjectHasFrameSetFrame(&b.ohf, f1.f);
        _rwObjectHasFrameSetFrame(&c.ohf, f1.f);
        CHECK(ListIs(f1, {c.Link(), b.Link(), a.Link()}));
        CHECK(g_updates.size() == 3);

        // Move the middle object to another frame: spliced out
        // of f1, head of f2, update only for f2.
        _rwObjectHasFrameSetFrame(&b.ohf, f2.f);
        CHECK(b.Parent() == f2.f);
        CHECK(ListIs(f1, {c.Link(), a.Link()}));
        CHECK(ListIs(f2, {b.Link()}));
        CHECK(g_updates.back() == f2.f);
        CHECK(g_updates.size() == 4);

        // SetFrame to the same frame moves it to the head.
        _rwObjectHasFrameSetFrame(&a.ohf, f1.f);
        CHECK(ListIs(f1, {a.Link(), c.Link()}));
        CHECK(a.Parent() == f1.f);
        CHECK(g_updates.back() == f1.f);
        CHECK(f1.SentinelsIntact() && f2.SentinelsIntact());
    }

    // ---- UpdateObjects runs after parent + insertion are
    // visible (tail call) ------------------------------------
    {
        Frame frame;
        Object a;
        g_hookFrame = &frame;
        g_hookObject = &a;
        g_sawAttached = false;
        g_updateHook = HookCheckAttached;
        _rwObjectHasFrameSetFrame(&a.ohf, frame.f);
        g_updateHook = nullptr;
        CHECK(g_sawAttached);
    }

    // ---- SetFrame(nullptr): detach, parent cleared, stale
    // lFrame kept, no update ---------------------------------
    {
        Frame frame;
        Object a, b;
        _rwObjectHasFrameSetFrame(&a.ohf, frame.f);
        _rwObjectHasFrameSetFrame(&b.ohf, frame.f);
        RwLLLink stale = a.ohf.lFrame;
        g_updates.clear();
        _rwObjectHasFrameSetFrame(&a.ohf, nullptr);
        CHECK(a.Parent() == nullptr);
        CHECK(ListIs(frame, {b.Link()}));
        CHECK(a.ohf.lFrame.next == stale.next);
        CHECK(a.ohf.lFrame.prev == stale.prev);
        CHECK(g_updates.empty());

        // Already detached: lFrame sentinel untouched.
        a.ohf.lFrame.next = reinterpret_cast<RwLLLink*>(0x10);
        a.ohf.lFrame.prev = reinterpret_cast<RwLLLink*>(0x20);
        _rwObjectHasFrameSetFrame(&a.ohf, nullptr);
        CHECK(a.Parent() == nullptr);
        CHECK(a.ohf.lFrame.next ==
              reinterpret_cast<RwLLLink*>(0x10));
        CHECK(a.ohf.lFrame.prev ==
              reinterpret_cast<RwLLLink*>(0x20));
        CHECK(g_updates.empty());
        CHECK(ListIs(frame, {b.Link()}));
    }

    // ---- ReleaseFrame: unlink only, parent + lFrame stale,
    // no update; parent-null release is a no-op --------------
    {
        Frame frame;
        Object a, b;
        _rwObjectHasFrameSetFrame(&a.ohf, frame.f);
        _rwObjectHasFrameSetFrame(&b.ohf, frame.f);
        RwLLLink stale = b.ohf.lFrame;
        g_updates.clear();
        _rwObjectHasFrameReleaseFrame(&b.ohf);
        CHECK(ListIs(frame, {a.Link()}));
        CHECK(b.Parent() == frame.f); // stale (quirk)
        CHECK(b.ohf.lFrame.next == stale.next);
        CHECK(b.ohf.lFrame.prev == stale.prev);
        CHECK(g_updates.empty());

        Object fresh;
        fresh.ohf.lFrame.next = reinterpret_cast<RwLLLink*>(0x10);
        fresh.ohf.lFrame.prev = reinterpret_cast<RwLLLink*>(0x20);
        _rwObjectHasFrameReleaseFrame(&fresh.ohf);
        CHECK(fresh.Parent() == nullptr);
        CHECK(fresh.ohf.lFrame.next ==
              reinterpret_cast<RwLLLink*>(0x10));
        CHECK(fresh.ohf.lFrame.prev ==
              reinterpret_cast<RwLLLink*>(0x20));
        CHECK(g_updates.empty());
    }

    // ---- Quirk: double ReleaseFrame unlinks the stale node
    // again and orphans an object attached meanwhile ---------
    {
        Frame frame;
        Object a, b;
        _rwObjectHasFrameSetFrame(&a.ohf, frame.f);
        _rwObjectHasFrameReleaseFrame(&a.ohf);
        CHECK(ListIs(frame, {}));
        _rwObjectHasFrameSetFrame(&b.ohf, frame.f);
        CHECK(ListIs(frame, {b.Link()}));
        // a's parent/lFrame are stale, so this writes through
        // the head again and splices b out.
        _rwObjectHasFrameReleaseFrame(&a.ohf);
        CHECK(ListIs(frame, {}));
        CHECK(b.Parent() == frame.f); // orphaned but attached
        CHECK(b.ohf.lFrame.next == &frame.Head());
        CHECK(b.ohf.lFrame.prev == &frame.Head());
    }

    // ---- Quirk: SetFrame after ReleaseFrame also re-unlinks
    // the stale node before attaching elsewhere --------------
    {
        Frame f1, f2;
        Object a, b;
        _rwObjectHasFrameSetFrame(&a.ohf, f1.f);
        _rwObjectHasFrameReleaseFrame(&a.ohf);
        _rwObjectHasFrameSetFrame(&b.ohf, f1.f);
        g_updates.clear();
        _rwObjectHasFrameSetFrame(&a.ohf, f2.f);
        CHECK(ListIs(f1, {})); // b orphaned by the stale unlink
        CHECK(b.Parent() == f1.f);
        CHECK(ListIs(f2, {a.Link()}));
        CHECK(a.Parent() == f2.f);
        CHECK(g_updates == std::vector<RwFrame*>{f2.f});
    }

    // ---- Removing the sole object self-links the head -------
    {
        Frame frame;
        Object a;
        _rwObjectHasFrameSetFrame(&a.ohf, frame.f);
        _rwObjectHasFrameReleaseFrame(&a.ohf);
        CHECK(frame.Head().next == &frame.Head());
        CHECK(frame.Head().prev == &frame.Head());
        CHECK(frame.SentinelsIntact());
    }

    if (failures == 0)
        std::printf("test_rw_type_hf: all checks passed\n");
    return failures ? 1 : 0;
}
