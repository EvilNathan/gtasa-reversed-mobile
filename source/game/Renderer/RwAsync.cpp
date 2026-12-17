// RwAsync.cpp — see RwAsync.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/basync.cpp in the locked
// target (0x273758..0x273A1C). Status: reversed, NOT verified.

#include "RwAsync.h"

#include <cstring>

// --- externals (exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2); // 0x27E230

namespace {
// Mirror of the DWARF RwFrame layout, pinning the offsets the
// accessors below use (ClothesBuilder.h keeps RwFrame opaque).
struct RwFrameLayout {
    RwObject object;          // 0x00
    RwLLLink inDirtyListLink; // 0x10
    uint8 modelling[0x40];    // 0x20 (RwMatrixTag)
    uint8 ltm[0x40];          // 0x60 (RwMatrixTag)
    RwLinkList objectList;    // 0xA0
    RwFrame* child;           // 0xB0
    RwFrame* next;            // 0xB8
    RwFrame* root;            // 0xC0
};
VALIDATE_SIZE(RwFrameLayout, 0xC8);
VALIDATE_OFFSET(RwFrameLayout, inDirtyListLink, 0x10);
VALIDATE_OFFSET(RwFrameLayout, modelling, 0x20);
VALIDATE_OFFSET(RwFrameLayout, ltm, 0x60);
VALIDATE_OFFSET(RwFrameLayout, objectList, 0xA0);
VALIDATE_OFFSET(RwFrameLayout, child, 0xB0);
VALIDATE_OFFSET(RwFrameLayout, next, 0xB8);
VALIDATE_OFFSET(RwFrameLayout, root, 0xC0);
} // namespace

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static uint8& PrivateFlags(RwFrame* f) { return At<uint8>(f, 0x3); }
static RwFrame* Parent(RwFrame* f) { return At<RwFrame*>(f, 0x8); }
static RwMatrixTag* Modelling(RwFrame* f) {
    return reinterpret_cast<RwMatrixTag*>(
        static_cast<char*>(static_cast<void*>(f)) + 0x20);
}
static RwMatrixTag* Ltm(RwFrame* f) {
    return reinterpret_cast<RwMatrixTag*>(
        static_cast<char*>(static_cast<void*>(f)) + 0x60);
}
static RwFrame*& Child(RwFrame* f) { return At<RwFrame*>(f, 0xB0); }
static RwFrame*& Next(RwFrame* f) { return At<RwFrame*>(f, 0xB8); }

// Inlined in the original at all three call sites: walk the
// frame's objectList, calling each object's sync callback.
// The next node is fetched after the callback (TERAMATI).
static void SyncObjects(RwFrame* frame) {
    RwLLLink& head = At<RwLinkList>(frame, 0xA0).link;
    for (RwLLLink* node = head.next; node != &head;
         node = node->next) {
        auto* object = reinterpret_cast<RwObjectHasFrame*>(
            reinterpret_cast<char*>(node) - 0x10); // lFrame
        object->sync(object);
    }
}

// 0x27390C
static void FrameSyncHierarchyRecurse(RwFrame* frame, int32 dirty) {
    while (frame) {
        int32 combined = PrivateFlags(frame) | dirty;
        if (combined & 0x4)
            RwMatrixMultiply(Ltm(frame), Modelling(frame),
                             Ltm(Parent(frame)));
        SyncObjects(frame);
        uint8 flags = PrivateFlags(frame); // re-read (TERAMATI)
        RwFrame* child = Child(frame);
        PrivateFlags(frame) = flags & 0xF3;
        FrameSyncHierarchyRecurse(child, combined);
        frame = Next(frame);
    }
}

// 0x2739AC
static void FrameSyncHierarchyRecurseNoLTM(RwFrame* frame) {
    while (frame) {
        SyncObjects(frame);
        uint8 flags = PrivateFlags(frame); // re-read (TERAMATI)
        RwFrame* child = Child(frame);
        PrivateFlags(frame) = flags & 0xF7;
        FrameSyncHierarchyRecurseNoLTM(child);
        frame = Next(frame);
    }
}

// 0x273758
RwBool _rwFrameSyncDirty() {
    char* engine = static_cast<char*>(RwEngineInstance);
    RwLLLink& head = At<RwLinkList>(engine, 0x168).link;
    bool walked = false;
    for (RwLLLink* node = head.next; node != &head;
         node = node->next) {
        walked = true;
        auto* frame = reinterpret_cast<RwFrame*>(
            reinterpret_cast<char*>(node) - 0x10); // inDirtyListLink
        uint8 flags = PrivateFlags(frame);         // snapshot
        if (!(flags & 0x1)) {
            SyncObjects(frame);
            FrameSyncHierarchyRecurseNoLTM(Child(frame));
        } else {
            if (flags & 0x4)
                std::memcpy(Ltm(frame), Modelling(frame), 0x40);
            SyncObjects(frame);
            FrameSyncHierarchyRecurse(Child(frame), flags & 0x4);
        }
        // Snapshot store: overwrites callback flag changes.
        PrivateFlags(frame) = flags & 0xF0;
    }
    if (walked) // engine re-read only after a walk (TERAMATI)
        engine = static_cast<char*>(RwEngineInstance);
    RwLLLink& dirtyHead = At<RwLinkList>(engine, 0x168).link;
    dirtyHead.next = &dirtyHead;
    dirtyHead.prev = &dirtyHead;
    return 1;
}

// 0x27389C
static void FrameSyncHierarchyLTMRecurse(RwFrame* frame,
                                         int32 dirty) {
    while (frame) {
        int32 combined = PrivateFlags(frame) | dirty;
        if (combined & 0x4) {
            RwMatrixMultiply(Ltm(frame), Modelling(frame),
                             Ltm(Parent(frame)));
            PrivateFlags(frame) &= 0xFB; // re-read (TERAMATI)
        }
        RwFrame* child = Child(frame);
        FrameSyncHierarchyLTMRecurse(child, combined);
        frame = Next(frame);
    }
}

// 0x273850
void _rwFrameSyncHierarchyLTM(RwFrame* frame) {
    uint8 flags = PrivateFlags(frame); // snapshot, no null check
    if (flags & 0x4)
        std::memcpy(Ltm(frame), Modelling(frame), 0x40);
    FrameSyncHierarchyLTMRecurse(Child(frame), flags);
    // Snapshot store: overwrites callback flag changes.
    PrivateFlags(frame) = flags & 0xFA;
}
