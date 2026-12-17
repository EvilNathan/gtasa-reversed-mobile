// RwTypeHf — RWMBR/SDK/src/batypehf.cpp, see RwTypeHf.h for
// layout and quirks. Status: reversed, NOT verified on device.
#include "RwTypeHf.h"

// --- externals (exact original mangling) ---
RwFrame* RwFrameUpdateObjects(RwFrame* frame); // 0x26F7B4

namespace {
// Mirror of the DWARF RwFrame layout (baframe.h, size 0xC8),
// pinning the objectList offset used below (ClothesBuilder.h
// keeps RwFrame opaque).
struct RwFrameLayout {
    RwObject object;          // 0x00
    RwLLLink inDirtyListLink; // 0x10
    uint8 modelling[0x40];    // 0x20 (RwMatrixTag)
    uint8 ltm[0x40];          // 0x60 (RwMatrixTag)
    RwLLLink objectListLink;  // 0xA0 (RwLinkList.link)
    RwFrame* child;           // 0xB0
    RwFrame* next;            // 0xB8
    RwFrame* root;            // 0xC0
};
VALIDATE_SIZE(RwFrameLayout, 0xC8);
VALIDATE_OFFSET(RwFrameLayout, objectListLink, 0xA0);
VALIDATE_OFFSET(RwFrameLayout, root, 0xC0);
} // namespace

// Inlined in the original at both call sites (the ldp/str/str
// sequence at 0x275CF8 and 0x275D40): splice lFrame out of its
// list. next/prev are re-read for the second store, as in the
// original reload; neither pointer is cleared afterwards.
static void UnlinkLFrame(RwObjectHasFrame* object) {
    object->lFrame.prev->next = object->lFrame.next;
    object->lFrame.next->prev = object->lFrame.prev;
}

// 0x275CF0. The parent check gates only the unlink; the new
// frame is stored unconditionally, and a null frame returns
// without touching RwFrameUpdateObjects. Insertion is at the
// objectList head, in the original store order (next, prev,
// old head's prev, head's next), then the tail call.
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame) {
    auto* ohf = static_cast<RwObjectHasFrame*>(object);
    if (ohf->object.parent)
        UnlinkLFrame(ohf);
    ohf->object.parent = frame;
    if (!frame)
        return;
    RwLLLink& head =
        reinterpret_cast<RwFrameLayout*>(frame)->objectListLink;
    ohf->lFrame.next = head.next;
    ohf->lFrame.prev = &head;
    head.next->prev = &ohf->lFrame;
    head.next = &ohf->lFrame;
    RwFrameUpdateObjects(frame);
}

// 0x275D38. Unlink only: object.parent and lFrame stay stale
// (quirk pinned by the host tests), and nothing is marked
// dirty.
void _rwObjectHasFrameReleaseFrame(void* object) {
    auto* ohf = static_cast<RwObjectHasFrame*>(object);
    if (ohf->object.parent)
        UnlinkLFrame(ohf);
}
